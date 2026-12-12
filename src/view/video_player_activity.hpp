#pragma once

#include <borealis.hpp>

#include <memory>
#include <optional>
#include <string>

#include "api/video.hpp"
#include "view/alive_token.hpp"

namespace komono
{

class LoadingOverlay;
class MpvPlayer;
class PlaybackMonitor;
class PlayerInfoPanel;
class SeekBar;
class VideoSession;
class VideoView;

// 録画を全画面で再生する画面。前に途中まで見た録画は、続きから始める。
//   A: 一時停止・再開 / L・R とスティックの左右: 10 秒戻る・進む / 十字ボタンの左右: 30 秒戻る・進む
//   X: 画質を選ぶ / +: 番組情報と統計 / Y: 統計の表示を切り替える / B: 戻る
class VideoPlayerActivity : public brls::Activity
{
  public:
    VideoPlayerActivity(std::string serverUrl, api::RecordedProgram recorded, std::string quality);
    ~VideoPlayerActivity() override;

    brls::View* createContentView() override;
    void onContentAvailable() override;

  private:
    void registerActions();

    // 今の画質でセッションを開き、position (秒) から再生する
    void openSession(double position);
    // position を含むセグメントから読み込み直す
    void loadFrom(double position);

    void togglePause();
    void setPaused(bool paused);
    // 続けて押した分をまとめ、押し終えてから移る
    void seekBy(double delta);
    void seekTo(double position);
    void commitSeek();
    void cancelSeekDelay();
    void openQualityMenu();
    void changeQuality(const std::string& quality);

    // 録画の先頭からの再生位置 (秒)。移る途中なら移る先
    double position() const;
    // 録画の長さ (秒)
    double duration() const;
    // 見ている位置を、次に続きから再生するために保存する
    void savePosition();

    void openInfo();
    void closeInfo();
    void updateInfoStats();
    void onPlayerStateChanged();
    void updateOverlay();
    // 再生位置の表示を出す。一時停止中でなければ、しばらくして消す
    void showFailure(const std::string& text);
    void showSeekBar();
    void onTick();

    const std::string serverUrl_;
    const api::RecordedProgram recorded_;
    std::string quality_;

    std::unique_ptr<MpvPlayer> player_;
    std::unique_ptr<PlaybackMonitor> monitor_;
    std::unique_ptr<VideoSession> session_;

    // mpv に読み込ませた最初のセグメントの開始位置。mpv の再生位置はここからの秒数になる
    double loadedStart_ = 0;
    // 最後に確かめた再生位置。通信の失敗などで止まった後は、ここから再開する
    double lastPosition_ = 0;
    // 移る先の位置。読み込みを始めるか、mpv が移るまで残す
    std::optional<double> pendingSeek_;
    size_t seekDelay_ = 0;  // 押し終わりを待つ brls::delay の ID。0 なら待っていない
    bool paused_      = false;
    bool hasPlayed_   = false;  // この画面で一度でも再生が始まった
    std::string error_;         // セッションを開けなかった理由。空でなければエラーとして出す

    brls::RepeatingTimer tickTimer_;
    int seekBarTicks_ = 0;  // 再生位置の表示を消すまでの残り
    int saveTicks_    = 0;  // 最後に位置を保存してからの回数

    VideoView* video_        = nullptr;
    LoadingOverlay* overlay_ = nullptr;
    SeekBar* seekBar_        = nullptr;
    PlayerInfoPanel* info_   = nullptr;

    AliveToken aliveToken_;
};

}  // namespace komono
