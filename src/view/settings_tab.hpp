#pragma once

#include <borealis.hpp>

#include "view/alive_token.hpp"

namespace komono
{

// 設定タブ。サーバーの URL を入力して保存し、繋がるかを確かめる。テレビとビデオの画質も選ぶ
class SettingsTab : public brls::Box
{
  public:
    SettingsTab();

    static brls::View* create();

  private:
    void editServerUrl();
    void applyServerUrl(const std::string& input);
    void checkConnection();
    void showServerUrl();

    BRLS_BIND(brls::DetailCell, serverUrlCell_, "settings/server_url");
    BRLS_BIND(brls::DetailCell, checkCell_, "settings/check");
    BRLS_BIND(brls::SelectorCell, qualityCell_, "settings/default_quality");
    BRLS_BIND(brls::SelectorCell, videoQualityCell_, "settings/video_quality");

    AliveToken aliveToken_;
    bool checking_ = false;
};

}  // namespace komono
