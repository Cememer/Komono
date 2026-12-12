#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <vector>

#include "player/curl_stream_protocol.hpp"
#include "player/frame_counter.hpp"
#include "player/frame_trace.hpp"
#include "player/player_stats.hpp"

struct mpv_handle;
struct mpv_render_context;
struct mpv_event;

namespace komono
{

// 再生の状態
enum class PlayerState
{
    Idle,     // 何も再生していない
    Loading,  // 接続・バッファリング中
    Playing,  // 再生中
    Ended,    // 配信が終わった
    Error,    // 再生できなかった
};

// libmpv のラッパー。
// 映像は mpv の OpenGL 描画 API で、呼び出し側が用意した FBO に描く。
// 生成・描画・破棄はすべて GL コンテキストのあるメインスレッドで行う。
class MpvPlayer
{
  public:
    MpvPlayer();
    ~MpvPlayer();

    MpvPlayer(const MpvPlayer&)            = delete;
    MpvPlayer& operator=(const MpvPlayer&) = delete;

    // mpv と描画コンテキストの初期化に成功したか
    bool isValid() const { return render_ != nullptr; }

    void load(const std::string& url);
    // 区切られた MPEG-TS (録画の配信のセグメント) を、順につなげて再生する。再生位置は最初の URL の先頭が 0 になる
    void loadSegments(std::vector<std::string> urls);
    void stop();

    void setPaused(bool paused);

    // 再生位置 (秒)。再生中でなければ 0
    double position() const;

    // 先読みした範囲の中なら、読み込み直さずにその位置へ移って true を返す。外なら何もせずに false を返す
    bool seekInCache(double seconds);

    // mpv のイベントを処理する。毎フレーム呼ぶ
    void processEvents();

    // 新しいフレームがあれば fbo に描く。force なら変化がなくても描き直す。描いたら true
    bool render(unsigned int fbo, int width, int height, bool force);

    PlayerState state() const { return state_; }

    // 状態が変わったときに呼ぶ処理。processEvents() の中 (メインスレッド) から呼ばれる
    void setStateListener(std::function<void(PlayerState)> listener) { stateListener_ = std::move(listener); }
    const std::string& errorMessage() const { return errorMessage_; }

    // 技術検証用の統計情報を mpv から読む
    PlayerStats stats() const;

    // 前回呼んでからの、UI と実際に描いた映像のフレームレート
    FrameCounter::Rates takeFrameRates() { return frames_.take(); }

    // 調査用: UI の 1 フレームごとの記録
    std::vector<FrameRecord> frameTrace() const { return trace_.snapshot(); }

    // 調査用: mpv のプロパティを読み書きする。書くのに失敗したら理由を返す
    std::string property(const std::string& name) const { return mpv_ ? getString(name.c_str()) : std::string(); }
    std::string setProperty(const std::string& name, const std::string& value);

  private:
    bool initialize();
    // mpv が開ける URL を読み込む。name はログ用
    void loadTarget(const std::string& target, const std::string& name);
    void handleEvent(const mpv_event& event);

    void setState(PlayerState state);

    // 次に描くフレームの表示予定時刻が、今から何マイクロ秒後かを record に書く
    void readTarget(FrameRecord& record) const;

    // seconds の位置が先読みした範囲に入っているか
    bool isCached(double seconds) const;

    // load() からの経過秒数 (ログ用)
    double secondsSinceLoad() const;

    std::string getString(const char* name) const;
    long long getInt(const char* name) const;
    double getDouble(const char* name) const;
    bool getFlag(const char* name) const;

    static void onRenderUpdate(void* ctx);

    mpv_handle* mpv_            = nullptr;
    mpv_render_context* render_ = nullptr;
    std::atomic<bool> updatePending_{true};
    FrameCounter frames_;
    FrameTrace trace_;

    PlayerState state_ = PlayerState::Idle;
    std::string errorMessage_;
    // libcurl での受信と共有するもの。mpv より長く残す (mpv はデストラクターで先に破棄する)
    StreamContext streams_;
    std::chrono::steady_clock::time_point loadStart_;
    std::function<void(PlayerState)> stateListener_;
};

}  // namespace komono
