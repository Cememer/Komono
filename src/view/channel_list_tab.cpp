#include "view/channel_list_tab.hpp"

#include <algorithm>

#include "api/konomitv_client.hpp"
#include "config/settings.hpp"
#include "view/api_error_text.hpp"
#include "view/channel_groups.hpp"
#include "view/channel_row.hpp"
#include "view/logo_cache.hpp"
#include "view/player_activity.hpp"
#include "view/tab_bar.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

// 番組が切り替わるため、チャンネル一覧はこの間隔で取得し直す
constexpr brls::Time REFRESH_INTERVAL_MS = 60 * 1000;

std::string typeLabel(api::ChannelType type)
{
    return brls::getStr(std::string("komono/channels/type/") + api::channelTypeName(type));
}

}  // namespace

ChannelListTab::ChannelListTab()
{
    inflateFromXMLRes("xml/tabs/channel_list.xml");

    types_->setOnSelect([this](size_t index) { showType(index); });

    serverUrl_ = SettingsStore::shared().get().serverUrl;
    if (serverUrl_.empty())
    {
        showMessage("komono/channels/no_server"_i18n);
        return;
    }

    showMessage("komono/channels/loading"_i18n);
    fetchChannels();

    // 最初の取得に失敗したときも、同じ間隔で取得し直す
    refreshTimer_.setCallback([this] { onRefreshTimer(); });
    refreshTimer_.start(REFRESH_INTERVAL_MS);
}

ChannelListTab::~ChannelListTab()
{
    // タブを切り替えて自分だけが消えるときは、親に付けた L / R の操作を外す。
    // 親ごと消えるときは、Box が先に子の親を外すため getParent() は nullptr になる
    if (actionOwner_ && getParent() == actionOwner_)
        for (brls::ActionIdentifier id : actionIds_)
            actionOwner_->unregisterAction(id);
}

brls::View* ChannelListTab::create()
{
    return new ChannelListTab();
}

void ChannelListTab::willAppear(bool resetState)
{
    brls::Box::willAppear(resetState);
    registerTypeSwitchActions();
}

void ChannelListTab::onChildFocusGained(brls::View* directChild, brls::View* focusedView)
{
    brls::Box::onChildFocusGained(directChild, focusedView);

    // プレイヤーから一覧に戻ってきた (閉じた画面が覚えていた行にフォーカスが戻った)
    if (refreshPending_)
        fetchChannels();
}

void ChannelListTab::registerTypeSwitchActions()
{
    // Borealis はフォーカスのある View から親へたどって操作を探す。サイドバーは一覧の親ではないため、
    // サイドバーと一覧の共通の親 (TabFrame) に付け、どちらにフォーカスがあっても L / R で種別を切り替える
    brls::View* owner = getParent();
    if (!owner || actionOwner_)
        return;

    actionOwner_ = owner;
    // 案内は下部に出さない
    actionIds_.push_back(owner->registerAction(
        "", brls::BUTTON_LB,
        [this](brls::View*) {
            types_->selectPrevious();
            return true;
        },
        true, false, brls::SOUND_FOCUS_SIDEBAR));
    actionIds_.push_back(owner->registerAction(
        "", brls::BUTTON_RB,
        [this](brls::View*) {
            types_->selectNext();
            return true;
        },
        true, false, brls::SOUND_FOCUS_SIDEBAR));
}

void ChannelListTab::showMessage(const std::string& text)
{
    message_->setText(text);
    message_->setVisibility(brls::Visibility::VISIBLE);
    content_->setVisibility(brls::Visibility::GONE);
}

void ChannelListTab::fetchChannels()
{
    refreshPending_ = false;
    // 前の取得が終わっていなければ、今回は取得しない
    if (fetching_)
        return;
    fetching_ = true;

    auto alive            = aliveToken_.watch();
    const std::string url = serverUrl_;
    brls::async([this, alive, url] {
        api::KonomiTVClient client(url);
        api::ApiResult<api::ChannelList> result = client.fetchChannels();

        brls::sync([this, alive, url, result] {
            if (!*alive)
                return;
            fetching_ = false;

            if (!result)
            {
                brls::Logger::warning("channels: failed to fetch from {}: {}", url, result.error.detail);
                // 一覧を出せているあいだは、取得し直しに失敗しても前の一覧を出したままにする
                if (groups_.empty())
                    showMessage(apiErrorTextWithDetail(result.error));
                return;
            }
            showChannels(visibleGroups(*result.value));
        });
    });
}

void ChannelListTab::onRefreshTimer()
{
    // プレイヤーを開いているあいだは、配信の受信と通信を取り合わないよう取得しない
    if (!isOnTop())
    {
        refreshPending_ = true;
        return;
    }
    fetchChannels();
}

bool ChannelListTab::isOnTop()
{
    const std::vector<brls::Activity*> stack = brls::Application::getActivitiesStack();
    return !stack.empty() && stack.back() == getParentActivity();
}

void ChannelListTab::showChannels(std::vector<api::ChannelGroup> groups)
{
    if (groups.empty())
    {
        showMessage("komono/channels/empty"_i18n);
        return;
    }

    // 種別とチャンネルの並びが前と同じなら、行はそのままで番組の表示だけを差し替える
    if (sameChannelLayout(groups_, groups))
    {
        groups_ = std::move(groups);
        for (const api::ChannelGroup& group : groups_)
            for (const api::Channel& channel : group.channels)
                rows_.at(channel.displayChannelId)->update(channel);
    }
    else
    {
        groups_ = std::move(groups);

        // 選んでいた種別が無くなっていたら、先頭の種別を選ぶ
        size_t selected = 0;
        std::vector<std::string> labels;
        for (size_t i = 0; i < groups_.size(); i++)
        {
            if (groups_[i].type == selectedType_)
                selected = i;
            labels.push_back(typeLabel(groups_[i].type));
        }
        selectedType_ = groups_[selected].type;
        types_->setTabs(labels, selected);

        buildRows(selected);
    }

    message_->setVisibility(brls::Visibility::GONE);
    content_->setVisibility(brls::Visibility::VISIBLE);
}

void ChannelListTab::buildRows(size_t selected)
{
    // フォーカスのある行を覚えておき、作り直した後も同じチャンネルの行にフォーカスを置く
    const bool hadFocus = listHasFocus();
    std::string focusedId;
    for (const auto& [id, row] : rows_)
        if (row == brls::Application::getCurrentFocus())
            focusedId = id;

    std::vector<brls::Box*> oldPages = std::move(pages_);
    pages_.clear();
    rows_.clear();

    std::vector<std::string> logosToFetch;
    for (size_t i = 0; i < groups_.size(); i++)
    {
        // 種別ごとに行を入れ物にまとめ、選んでいない種別は隠しておく
        auto* page = new brls::Box(brls::Axis::COLUMN);
        page->setAlignItems(brls::AlignItems::STRETCH);
        page->setVisibility(i == selected ? brls::Visibility::VISIBLE : brls::Visibility::GONE);

        for (const api::Channel& channel : groups_[i].channels)
        {
            auto* row = new ChannelRow(channel);
            row->registerClickAction([this, id = channel.displayChannelId](brls::View*) {
                play(id);
                return true;
            });
            page->addView(row);
            rows_[channel.displayChannelId] = row;

            if (const std::string* logo = LogoCache::shared().find(serverUrl_, channel.displayChannelId))
                row->setLogo(*logo);
            else
                logosToFetch.push_back(channel.displayChannelId);
        }

        list_->addView(page);
        pages_.push_back(page);
    }

    // Borealis はフォーカスのある View を消すと、消えた View をフォーカスとして持ち続ける。
    // そのため、古い行を消す前に新しい行へフォーカスを移す
    if (hadFocus)
    {
        const auto it = rows_.find(focusedId);
        if (it != rows_.end() && it->second->getParent() == pages_[selected])
            brls::Application::giveFocus(it->second);
        else
            brls::Application::giveFocus(pages_[selected]);
    }

    // 消した入れ物を「最後にフォーカスがあった子」として覚えたままにしない
    if (std::find(pages_.begin(), pages_.end(), list_->getLastFocusedView()) == pages_.end())
        list_->setLastFocusedView(nullptr);
    for (brls::Box* page : oldPages)
        list_->removeView(page);

    loadLogos(std::move(logosToFetch));
}

void ChannelListTab::showType(size_t index)
{
    if (index >= groups_.size())
        return;

    const bool hadFocus = listHasFocus();
    selectedType_       = groups_[index].type;
    for (size_t i = 0; i < pages_.size(); i++)
        pages_[i]->setVisibility(i == index ? brls::Visibility::VISIBLE : brls::Visibility::GONE);

    scroll_->setContentOffsetY(0, false);
    if (hadFocus)
        brls::Application::giveFocus(pages_[index]);
}

bool ChannelListTab::listHasFocus()
{
    for (brls::View* view = brls::Application::getCurrentFocus(); view; view = view->getParent())
        if (view == list_.getView())
            return true;
    return false;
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

void ChannelListTab::play(const std::string& displayChannelId)
{
    // プレイヤーでは、選んでいる種別のチャンネルを一覧と同じ順に上下で切り替える
    for (const api::ChannelGroup& group : groups_)
    {
        if (group.type != selectedType_)
            continue;

        for (size_t i = 0; i < group.channels.size(); i++)
        {
            if (group.channels[i].displayChannelId != displayChannelId)
                continue;

            const Settings& settings = SettingsStore::shared().get();
            brls::Application::pushActivity(
                new PlayerActivity(LiveLineup(settings.serverUrl, group.channels, i, settings.defaultQuality)));
            return;
        }
    }
}

}  // namespace komono
