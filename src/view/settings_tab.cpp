#include "view/settings_tab.hpp"

#include "api/konomitv_client.hpp"
#include "api/quality.hpp"
#include "api/server_url.hpp"
#include "config/settings.hpp"
#include "debug/debug_server.hpp"
#include "view/api_error_text.hpp"
#include "view/license_screen.hpp"
#include "view/quality_menu.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

// URL は長いので、Switch のキーボードで打てる長さに余裕を持たせる
constexpr int SERVER_URL_MAX_LENGTH = 256;

template <typename T>
void saveSetting(T Settings::*field, const T& value)
{
    Settings settings = SettingsStore::shared().get();
    settings.*field   = value;
    if (!SettingsStore::shared().update(settings))
        brls::Application::notify("komono/settings/save_failed"_i18n);
}

// 画質の欄。A で画質を選ぶ画面を開き、選んだ画質を設定の field に保存する。qualities は消えないものを渡す
void initQualityCell(brls::DetailCell* cell, const std::string& title, const std::vector<std::string>& qualities,
                     std::string Settings::*field)
{
    cell->setDetailText(qualityText(SettingsStore::shared().get().*field));
    cell->registerClickAction([cell, title, &qualities, field](brls::View*) {
        QualityMenu::open(title, qualities, SettingsStore::shared().get().*field,
                          [cell, field](const std::string& quality) {
                              saveSetting(field, quality);
                              cell->setDetailText(qualityText(quality));
                          });
        return true;
    });
}

}  // namespace

SettingsTab::SettingsTab()
{
    inflateFromXMLRes("xml/tabs/settings.xml");

    showServerUrl();
    serverUrlCell_->registerClickAction([this](brls::View*) {
        editServerUrl();
        return true;
    });

    checkCell_->registerClickAction([this](brls::View*) {
        checkConnection();
        return true;
    });

    initQualityCell(qualityCell_, "komono/settings/default_quality"_i18n, api::liveQualities(), &Settings::defaultQuality);
    initQualityCell(videoQualityCell_, "komono/settings/video_quality"_i18n, api::videoQualities(),
                    &Settings::videoQuality);
    initDeveloperCells();

    licensesCell_->registerClickAction([](brls::View*) {
        openLicenseScreen();
        return true;
    });
}

brls::View* SettingsTab::create()
{
    return new SettingsTab();
}

void SettingsTab::showServerUrl()
{
    const std::string& url = SettingsStore::shared().get().serverUrl;
    serverUrlCell_->setDetailText(url.empty() ? "komono/settings/not_set"_i18n : url);
    checkCell_->setDetailText("");
}

void SettingsTab::initDeveloperCells()
{
    const Settings& settings = SettingsStore::shared().get();

    // 次に再生画面を開いたときから効く
    statsCsvCell_->init("komono/settings/stats_csv"_i18n, settings.statsCsv,
                        [](bool on) { saveSetting(&Settings::statsCsv, on); });

    debugServerCell_->init("komono/settings/debug_server"_i18n, settings.debugServer, [](bool on) {
        saveSetting(&Settings::debugServer, on);

        auto& server = debug::DebugServer::shared();
        if (!on)
        {
            server.stop();
            return;
        }
        server.start();
        brls::Application::notify(brls::getStr("komono/settings/debug_server_started", server.url()));
    });
}

void SettingsTab::editServerUrl()
{
    brls::Application::getImeManager()->openForText(
        [this](std::string text) { applyServerUrl(text); }, "komono/settings/server_url"_i18n,
        "komono/settings/server_url_hint"_i18n, SERVER_URL_MAX_LENGTH, SettingsStore::shared().get().serverUrl);
}

void SettingsTab::applyServerUrl(const std::string& input)
{
    const std::string url = api::normalizeServerUrl(input);
    if (url.empty())
    {
        brls::Application::notify("komono/settings/invalid_url"_i18n);
        return;
    }

    saveSetting(&Settings::serverUrl, url);

    showServerUrl();
    checkConnection();
}

void SettingsTab::checkConnection()
{
    const std::string url = SettingsStore::shared().get().serverUrl;
    if (url.empty())
    {
        checkCell_->setDetailText("komono/settings/not_set"_i18n);
        return;
    }
    if (checking_)
        return;

    checking_ = true;
    checkCell_->setDetailText("komono/settings/checking"_i18n);

    auto alive = aliveToken_.watch();
    brls::async([this, alive, url] {
        api::KonomiTVClient client(url);
        api::ApiResult<api::ChannelList> result = client.fetchChannels();

        brls::sync([this, alive, url, result] {
            if (!*alive)
                return;
            checking_ = false;

            if (!result)
            {
                brls::Logger::warning("settings: connection check to {} failed: {}", url, result.error.detail);
                checkCell_->setDetailText(apiErrorText(result.error));

                // セルには収まらないので、詳細はダイアログで出す
                auto* dialog = new brls::Dialog(apiErrorTextWithDetail(result.error));
                dialog->addButton("hints/ok"_i18n, [] {});
                dialog->open();
                return;
            }

            size_t count = 0;
            for (const auto& group : *result.value)
                count += group.channels.size();
            checkCell_->setDetailText(brls::getStr("komono/settings/check_ok", count));
        });
    });
}

}  // namespace komono
