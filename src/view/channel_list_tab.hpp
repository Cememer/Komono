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

// 「テレビを見る」タブ。チャンネル一覧を取得して並べ、A で選んだチャンネルを既定の画質で再生する。
// 放送種別ごとに見出しを付けて縦に並べる (種別のタブと L / R での切り替えは M3 で作る)
class ChannelListTab : public brls::Box
{
  public:
    ChannelListTab();

    static brls::View* create();

  private:
    void load();
    void showMessage(const std::string& text);
    void showChannels(const api::ChannelList& channels);
    void loadLogos(std::vector<std::string> displayChannelIds);
    void play(const api::Channel& channel);

    BRLS_BIND(brls::Label, message_, "channels/message");
    BRLS_BIND(brls::ScrollingFrame, scroll_, "channels/scroll");
    BRLS_BIND(brls::Box, list_, "channels/list");

    std::string serverUrl_;
    std::unordered_map<std::string, ChannelRow*> rows_;  // display_channel_id -> 行
    AliveToken aliveToken_;
};

}  // namespace komono
