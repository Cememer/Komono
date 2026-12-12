#pragma once

#include <borealis.hpp>

#include <memory>
#include <optional>
#include <string>

#include "api/live_stream_status.hpp"
#include "player/player_stats.hpp"
#include "view/alive_token.hpp"
#include "view/live_lineup.hpp"
#include "view/playback_source.hpp"

namespace komono
{

namespace net
{
class EventSource;
}

namespace platform
{
class CpuMonitor;
}

namespace debug
{
class PlayerRoutes;
}

class LoadingOverlay;
class MpvPlayer;
class PlayerInfoPanel;
class StatsOverlay;
class StatsRecorder;
class VideoView;

// 配信を全画面で再生する画面。
// 再生が始まるまでは、チャンネル名と読み込みの状況を画面の中央に出す。
// 技術検証用の統計 (HW デコードの有無や受信速度など) は Y で重ねて表示でき、CSV にも残す。
//   B: 戻る / 上下: チャンネルを切り替える / A・+: 番組情報と画質の切り替え / Y: 統計の表示を切り替える
// テスト用の URL を再生するときは、チャンネルと画質は切り替えられない。
class PlayerActivity : public brls::Activity
{
  public:
    // KonomiTV のチャンネルを見る
    explicit PlayerActivity(LiveLineup lineup);
    // テスト用の URL などを再生する
    explicit PlayerActivity(PlaybackSource source);
    ~PlayerActivity() override;

    brls::View* createContentView() override;
    void onContentAvailable() override;

  private:
    void registerActions();

    // source_ (チャンネルを見るときは lineup_ の今のチャンネル) の再生を始める
    void startPlayback();
    void stopPlayback();
    void switchChannel(int delta);
    void changeQuality(const std::string& quality);
    void cancelPendingStart();

    void openInfo();
    void closeInfo();
    void refreshChannelInfo();

    void startLiveEvents();
    void onLiveStatus(const api::LiveStreamStatus& status, bool initial);
    void updateOverlay();
    std::string loadingText() const;

    void updateStats();

    std::optional<LiveLineup> lineup_;
    PlaybackSource source_;
    std::unique_ptr<MpvPlayer> player_;
    std::unique_ptr<StatsRecorder> recorder_;
    std::unique_ptr<platform::CpuMonitor> cpuMonitor_;
    std::unique_ptr<net::EventSource> liveEvents_;
    std::unique_ptr<debug::PlayerRoutes> debugRoutes_;

    // 直近 1 秒の統計
    PlayerStats lastStats_;

    // 再生を始め直すたびに増やす。前の配信の状態が後から届いても無視するために使う
    unsigned int playbackGeneration_ = 0;
    // チャンネルを切り替えた後、再生を始めるまでの待ち (brls::delay の ID)。0 なら待っていない
    size_t pendingStart_ = 0;

    // ライブ配信の最新の状態
    std::optional<api::LiveStreamStatus> liveStatus_;
    // Offline 以外の状態を一度でも受け取った (つまりサーバーが配信の準備を始めた)
    bool liveStarted_ = false;
    // サーバーが配信を止めた理由。空でなければエラーとして出す
    std::string liveError_;

    VideoView* video_         = nullptr;
    LoadingOverlay* overlay_  = nullptr;
    PlayerInfoPanel* info_    = nullptr;
    StatsOverlay* stats_      = nullptr;
    brls::RepeatingTimer statsTimer_;
    bool showStats_ = false;

    AliveToken aliveToken_;
};

}  // namespace komono
