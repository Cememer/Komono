#include "view/channel_list_tab.hpp"

#include "api/konomitv_client.hpp"
#include "config/settings.hpp"
#include "view/api_error_text.hpp"
#include "view/channel_row.hpp"
#include "view/logo_cache.hpp"
#include "view/player_activity.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

ChannelListTab::ChannelListTab()
{
    inflateFromXMLRes("xml/tabs/channel_list.xml");
    load();
}

brls::View* ChannelListTab::create()
{
    return new ChannelListTab();
}

void ChannelListTab::showMessage(const std::string& text)
{
    message_->setText(text);
    message_->setVisibility(brls::Visibility::VISIBLE);
    scroll_->setVisibility(brls::Visibility::GONE);
}

void ChannelListTab::load()
{
    serverUrl_ = SettingsStore::shared().get().serverUrl;
    if (serverUrl_.empty())
    {
        showMessage("komono/channels/no_server"_i18n);
        return;
    }

    showMessage("komono/channels/loading"_i18n);

    auto alive            = aliveToken_.watch();
    const std::string url = serverUrl_;
    brls::async([this, alive, url] {
        api::KonomiTVClient client(url);
        api::ApiResult<api::ChannelList> result = client.fetchChannels();

        brls::sync([this, alive, url, result] {
            if (!*alive)
                return;
            if (!result)
            {
                brls::Logger::warning("channels: failed to fetch from {}: {}", url, result.error.detail);
                showMessage(apiErrorTextWithDetail(result.error));
                return;
            }
            showChannels(*result.value);
        });
    });
}

void ChannelListTab::showChannels(const api::ChannelList& channels)
{
    list_->clearViews();
    rows_.clear();

    std::vector<std::string> logosToFetch;
    for (const api::ChannelGroup& group : channels)
    {
        // 今は放送していないサブチャンネルは、本家と同じく出さない
        std::vector<const api::Channel*> visible;
        for (const api::Channel& channel : group.channels)
            if (channel.isDisplay)
                visible.push_back(&channel);
        if (visible.empty())
            continue;

        auto* header = new brls::Header();
        header->setTitle(brls::getStr(std::string("komono/channels/type/") + api::channelTypeName(group.type)));
        list_->addView(header);

        for (const api::Channel* channel : visible)
        {
            auto* row = new ChannelRow(*channel);
            row->registerClickAction([this, channel = *channel](brls::View*) {
                play(channel);
                return true;
            });
            list_->addView(row);
            rows_[channel->displayChannelId] = row;

            if (const std::string* logo = LogoCache::shared().find(serverUrl_, channel->displayChannelId))
                row->setLogo(*logo);
            else
                logosToFetch.push_back(channel->displayChannelId);
        }
    }

    if (rows_.empty())
    {
        showMessage("komono/channels/empty"_i18n);
        return;
    }

    message_->setVisibility(brls::Visibility::GONE);
    scroll_->setVisibility(brls::Visibility::VISIBLE);
    loadLogos(std::move(logosToFetch));
}

void ChannelListTab::loadLogos(std::vector<std::string> displayChannelIds)
{
    if (displayChannelIds.empty())
        return;

    // 1 つのクライアントで続けて取得し、接続を使い回す
    auto alive            = aliveToken_.watch();
    const std::string url = serverUrl_;
    brls::async([this, alive, url, ids = std::move(displayChannelIds)] {
        api::KonomiTVClient client(url);
        for (const std::string& id : ids)
        {
            // タブが閉じられたら、残りは取得しない
            if (!*alive)
                return;

            api::ApiResult<std::string> logo = client.fetchLogo(id);
            if (!logo)
            {
                brls::Logger::warning("channels: failed to fetch logo of {}: {}", id, logo.error.detail);
                continue;
            }

            brls::sync([this, alive, url, id, image = std::move(*logo.value)] {
                LogoCache::shared().put(url, id, image);
                if (!*alive)
                    return;
                if (const auto it = rows_.find(id); it != rows_.end())
                    it->second->setLogo(image);
            });
        }
    });
}

void ChannelListTab::play(const api::Channel& channel)
{
    const Settings& settings = SettingsStore::shared().get();
    const std::string url =
        api::KonomiTVClient::liveStreamUrl(settings.serverUrl, channel.displayChannelId, settings.defaultQuality);
    brls::Application::pushActivity(new PlayerActivity(url));
}

}  // namespace komono
