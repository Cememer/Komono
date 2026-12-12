#pragma once

#include <borealis.hpp>

#include <memory>
#include <optional>
#include <string>

#include "api/live_stream_status.hpp"
#include "view/alive_token.hpp"
#include "view/live_lineup.hpp"
#include "view/playback_source.hpp"

namespace komono
{

namespace net
{
class EventSource;
}

class LoadingOverlay;
class MpvPlayer;
class PlaybackMonitor;
class PlayerInfoPanel;
class VideoView;

// 配信を全画面で再生する画面。
// 再生が始まるまでは、チャンネル名・番組名と読み込みの状況を画面の中央に出す。
// 技術検証用の統計 (HW デコードの有無や受信速度など) は Y で重ねて表示でき、設定で選べば CSV にも残す。
//   B: 戻る / 上下: チャンネルを切り替える / X: 画質を選ぶ / A・+: 番組情報と統計 / Y: 統計の表示を切り替える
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
    void openQualityMenu();
    void changeQuality(const std::string& quality);
    void cancelPendingStart();

    // 読み込みの画面の見出し (局ロゴ・チャンネル名・番組名) と、番組情報の欄のロゴを、今のチャンネルに合わせる
    void showChannel();
    void openInfo();
    void closeInfo();
    void updateInfoStats();
    void refreshChannelInfo();

    void startLiveEvents();
    void onLiveStatus(const api::LiveStreamStatus& status, bool initial);
    void updateOverlay();
    std::string loadingText() const;

    std::optional<LiveLineup> lineup_;
    PlaybackSource source_;
    std::unique_ptr<MpvPlayer> player_;
    std::unique_ptr<PlaybackMonitor> monitor_;
    std::unique_ptr<net::EventSource> liveEvents_;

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

    AliveToken aliveToken_;
};

}  // namespace komono
