#pragma once

#include <borealis.hpp>

#include <memory>
#include <optional>
#include <string>

#include "api/live_stream_status.hpp"
#include "view/alive_token.hpp"

namespace komono
{

namespace net
{
class EventSource;
}

class LoadingOverlay;
class MpvPlayer;
class StatsRecorder;
struct PlayerStats;

// 再生するもの
struct PlaybackSource
{
    // テスト用の URL から作る。KonomiTV のライブ配信の URL なら、イベント API の URL も入れる
    static PlaybackSource fromTestUrl(const std::string& url);

    std::string streamUrl;
    // KonomiTV のライブ配信のイベント API の URL。あれば「チューナーを起動しています…」などの状態を
    // 読み込み中の画面に出し、配信できなかったときはサーバーが返した理由を出す。空なら出さない
    std::string eventsUrl;
};

// 1 つの配信を全画面で再生する画面。
// 再生が始まるまでは、読み込みの状況を画面の中央に出す。
// 技術検証用の統計 (HW デコードの有無や受信速度など) は Y で重ねて表示でき、CSV にも残す。
//   B: 戻る / Y: 統計の表示を切り替える
class PlayerActivity : public brls::Activity
{
  public:
    explicit PlayerActivity(PlaybackSource source);
    ~PlayerActivity() override;

    brls::View* createContentView() override;
    void onContentAvailable() override;

  private:
    void startLiveEvents();
    void onLiveStatus(const api::LiveStreamStatus& status, bool initial);
    void updateOverlay();
    std::string loadingText() const;

    void updateStats();
    std::string formatStats(const PlayerStats& stats) const;

    PlaybackSource source_;
    std::unique_ptr<MpvPlayer> player_;
    std::unique_ptr<StatsRecorder> recorder_;
    std::unique_ptr<net::EventSource> liveEvents_;

    // ライブ配信の最新の状態
    std::optional<api::LiveStreamStatus> liveStatus_;
    // Offline 以外の状態を一度でも受け取った (つまりサーバーが配信の準備を始めた)
    bool liveStarted_ = false;
    // サーバーが配信を止めた理由。空でなければエラーとして出す
    std::string liveError_;

    LoadingOverlay* overlay_ = nullptr;
    brls::Box* statsBox_     = nullptr;
    brls::Label* statsLabel_ = nullptr;
    brls::RepeatingTimer statsTimer_;
    bool showStats_ = false;

    AliveToken aliveToken_;
};

}  // namespace komono
