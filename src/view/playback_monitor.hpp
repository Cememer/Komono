#pragma once

#include <borealis.hpp>

#include <functional>
#include <memory>
#include <string>

#include "player/player_stats.hpp"

namespace komono
{

namespace platform
{
class CpuMonitor;
}

namespace debug
{
class PlayerRoutes;
}

class MpvPlayer;
class StatsOverlay;
class StatsRecorder;

// 再生の統計を 1 秒ごとに取り、統計の表示とデバッグ用のサーバーに渡す。設定で選んでいれば CSV にも残す。
// テレビとビデオの再生画面で共通に使う
class PlaybackMonitor
{
  public:
    // player は、このインスタンスより後に破棄する
    explicit PlaybackMonitor(MpvPlayer& player);
    ~PlaybackMonitor();

    PlaybackMonitor(const PlaybackMonitor&)            = delete;
    PlaybackMonitor& operator=(const PlaybackMonitor&) = delete;

    // 統計の表示を作る。作った View は呼び出し側の画面に足す。最初は隠れている
    StatsOverlay* createOverlay();
    // 統計の表示を出す / 消す
    void toggleOverlay();

    // 直近 1 秒の統計の文
    std::string statsText() const;
    // 統計を取るたびに呼ばれる
    void setOnUpdate(std::function<void()> handler);

    // 再生を始めるたびに呼ぶ。url は CSV に残す
    void begin(const std::string& url);
    // 統計を取り始める
    void start();

  private:
    void update();

    MpvPlayer& player_;
    std::unique_ptr<StatsRecorder> recorder_;  // CSV に残さない設定なら空
    std::unique_ptr<platform::CpuMonitor> cpuMonitor_;
    std::unique_ptr<debug::PlayerRoutes> debugRoutes_;
    PlayerStats lastStats_;  // 直近 1 秒の統計
    StatsOverlay* overlay_ = nullptr;
    bool showOverlay_      = false;
    std::function<void()> onUpdate_;
    brls::RepeatingTimer timer_;
};

}  // namespace komono
