#pragma once

#include <borealis.hpp>

#include <string>
#include <unordered_map>
#include <vector>

#include "api/channel.hpp"
#include "view/alive_token.hpp"

namespace komono
{

class ChannelRow;
class TabBar;

// 「テレビを見る」タブ。チャンネル一覧を取得し、上に放送種別のタブ、その下に選んだ種別のチャンネルを並べる。
// 種別は L / R で切り替え (一覧の行とサイドバーのどちらにフォーカスがあっても効く)、
// A で選んだチャンネルを既定の画質で再生する。
// 番組が切り替わるため、一覧は 1 分ごとに取得し直す。
// プレイヤーなどを開いているあいだは取得せず、一覧に戻ってきたときに取得し直す
class ChannelListTab : public brls::Box
{
  public:
    ChannelListTab();
    ~ChannelListTab() override;

    static brls::View* create();

    void willAppear(bool resetState = false) override;
    void onChildFocusGained(brls::View* directChild, brls::View* focusedView) override;

  private:
    void registerTypeSwitchActions();
    void showMessage(const std::string& text);
    void fetchChannels();
    void onRefreshTimer();
    bool isOnTop();
    void showChannels(std::vector<api::ChannelGroup> groups);
    void buildRows(size_t selected);
    void showType(size_t index);
    bool listHasFocus();
    void loadLogos(std::vector<std::string> displayChannelIds);
    void play(const std::string& displayChannelId);

    BRLS_BIND(brls::Label, message_, "channels/message");
    BRLS_BIND(brls::Box, content_, "channels/content");
    BRLS_BIND(TabBar, types_, "channels/types");
    BRLS_BIND(brls::ScrollingFrame, scroll_, "channels/scroll");
    BRLS_BIND(brls::Box, list_, "channels/list");

    std::string serverUrl_;
    std::vector<api::ChannelGroup> groups_;  // チャンネルがある種別だけ。タブと同じ順
    api::ChannelType selectedType_ = api::ChannelType::GR;
    std::vector<brls::Box*> pages_;                      // 種別ごとの行の入れ物。groups_ と同じ順
    std::unordered_map<std::string, ChannelRow*> rows_;  // display_channel_id -> 行
    brls::View* actionOwner_ = nullptr;  // L / R の操作を付けた親
    std::vector<brls::ActionIdentifier> actionIds_;
    brls::RepeatingTimer refreshTimer_;
    bool fetching_       = false;
    bool refreshPending_ = false;  // 別の画面を開いているあいだに、取得し直す時刻が来た
    AliveToken aliveToken_;
};

}  // namespace komono
