#pragma once

#include <atomic>
#include <string>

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
    void stop();

    // mpv のイベントを処理する。毎フレーム呼ぶ
    void processEvents();

    // 新しいフレームがあれば fbo に描く。force なら変化がなくても描き直す。描いたら true
    bool render(unsigned int fbo, int width, int height, bool force);

    PlayerState state() const { return state_; }
    const std::string& errorMessage() const { return errorMessage_; }

    // 技術検証用の統計情報を mpv から読む
    PlayerStats stats() const;

  private:
    bool initialize();
    void handleEvent(const mpv_event& event);

    std::string getString(const char* name) const;
    long long getInt(const char* name) const;
    double getDouble(const char* name) const;

    static void onRenderUpdate(void* ctx);

    mpv_handle* mpv_            = nullptr;
    mpv_render_context* render_ = nullptr;
    std::atomic<bool> updatePending_{true};

    PlayerState state_ = PlayerState::Idle;
    std::string errorMessage_;
};

}  // namespace komono
