#pragma once

#include <borealis.hpp>

#include "view/alive_token.hpp"

namespace komono
{

// 設定タブ。サーバーの URL を入力して保存し、繋がるかを確かめる。テレビとビデオの画質と、開発用の設定も選ぶ。
// 一番下から、組み込んだソフトウェアのライセンスを開く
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
    void initDeveloperCells();

    BRLS_BIND(brls::DetailCell, serverUrlCell_, "settings/server_url");
    BRLS_BIND(brls::DetailCell, checkCell_, "settings/check");
    BRLS_BIND(brls::DetailCell, qualityCell_, "settings/default_quality");
    BRLS_BIND(brls::DetailCell, videoQualityCell_, "settings/video_quality");
    BRLS_BIND(brls::BooleanCell, statsCsvCell_, "settings/stats_csv");
    BRLS_BIND(brls::BooleanCell, debugServerCell_, "settings/debug_server");
    BRLS_BIND(brls::DetailCell, licensesCell_, "settings/licenses");

    AliveToken aliveToken_;
    bool checking_ = false;
};

}  // namespace komono
