#include "view/video_player_activity.hpp"

#include <fmt/format.h>

#include <algorithm>

#include "api/quality.hpp"
#include "config/video_positions.hpp"
#include "player/mpv_player.hpp"
#include "view/api_error_text.hpp"
#include "view/loading_overlay.hpp"
#include "view/logo_cache.hpp"
#include "view/playback_monitor.hpp"
#include "view/player_info_panel.hpp"
#include "view/program_text.hpp"
#include "view/quality_menu.hpp"
#include "view/seek_bar.hpp"
#include "view/stats_overlay.hpp"
#include "view/video_session.hpp"
#include "view/video_view.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr double SEEK_SHORT_SEC = 10;  // L / R、スティック
constexpr double SEEK_LONG_SEC  = 30;  // 十字ボタン
// 最後に押してから移るまでの待ち。離れた位置へ移るとサーバーがエンコードをやり直すので、押した分をまとめる
constexpr long SEEK_DELAY_MS = 500;
// 終わりへ移りすぎて、すぐに再生が終わらないようにする
constexpr double SEEK_END_MARGIN_SEC = 5;

constexpr brls::Time TICK_INTERVAL_MS = 250;
constexpr int SEEK_BAR_TICKS          = 3000 / TICK_INTERVAL_MS;
constexpr int SAVE_TICKS              = 60 * 1000 / TICK_INTERVAL_MS;

// 始まってすぐの位置は保存せず、終わりの間際まで見たら見終わったことにする
constexpr double RESUME_MIN_SEC = 30;
constexpr double RESUME_END_SEC = 60;

// BUTTON_NAV_LEFT / RIGHT は、十字ボタンとスティックのどちらでも届く。
// dpad (十字ボタンの同じ向き) が押されていれば十字ボタンとみなし、移る秒数を決める
double navSeekSeconds(brls::ControllerButton dpad)
{
    return brls::Application::getControllerState().buttons[dpad] ? SEEK_LONG_SEC : SEEK_SHORT_SEC;
}

void disableScreenDimming(bool disable)
{
    brls::Application::getPlatform()->disableScreenDimming(disable, "Playing recorded video", "Komono");
}

}  // namespace

VideoPlayerActivity::VideoPlayerActivity(std::string serverUrl, api::RecordedProgram recorded, std::string quality)
    : serverUrl_(std::move(serverUrl))
    , recorded_(std::move(recorded))
    , quality_(std::move(quality))
    , player_(std::make_unique<MpvPlayer>())
    , monitor_(std::make_unique<PlaybackMonitor>(*player_))
{
}

VideoPlayerActivity::~VideoPlayerActivity()
{
    tickTimer_.stop();
    cancelSeekDelay();
    savePosition();
    disableScreenDimming(false);
}

brls::View* VideoPlayerActivity::createContentView()
{
    auto* root = new brls::Box(brls::Axis::COLUMN);
    root->setBackgroundColor(nvgRGB(0, 0, 0));

    video_ = new VideoView(*player_);
    video_->setGrow(1.0f);
    root->addView(video_);

    overlay_ = new LoadingOverlay();
    overlay_->setTitle(recorded_.program.title);
    root->addView(overlay_);

    seekBar_ = new SeekBar();
    seekBar_->setTitle(singleLine(recorded_.program.title));
    root->addView(seekBar_);

    root->addView(monitor_->createOverlay());

    info_ = new PlayerInfoPanel();
    info_->setRecorded(recorded_);
    info_->setOnClose([this] { closeInfo(); });
    root->addView(info_);
    monitor_->setOnUpdate([this] { updateInfoStats(); });

    return root;
}

void VideoPlayerActivity::onContentAvailable()
{
    registerActions();

    if (!player_->isValid())
    {
        updateOverlay();
        return;
    }

    disableScreenDimming(true);

    if (!recorded_.displayChannelId.empty())
    {
        auto alive = aliveToken_.watch();
        LogoCache::shared().request(serverUrl_, recorded_.displayChannelId, [this, alive](const std::string& image) {
            if (*alive)
                info_->setLogo(image);
        });
    }

    // 状態の変化は VideoView の描画の途中で届くので、画面の更新は次のフレームで行う
    auto alive = aliveToken_.watch();
    player_->setStateListener([this, alive](PlayerState) {
        brls::sync([this, alive] {
            if (*alive)
                onPlayerStateChanged();
        });
    });

    const double resume = VideoPositions::shared().find(serverUrl_, recorded_.id);
    if (resume > 0)
        brls::Application::notify(fmt::format("{} ({})", "komono/player/video/resumed"_i18n, formatPosition(resume)));
    openSession(resume);

    monitor_->start();
    tickTimer_.setCallback([this] { onTick(); });
    tickTimer_.start(TICK_INTERVAL_MS);
}

void VideoPlayerActivity::registerActions()
{
    registerAction("komono/player/back"_i18n, brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity();
        return true;
    });
    registerAction("komono/player/stats"_i18n, brls::BUTTON_Y, [this](brls::View*) {
        monitor_->toggleOverlay();
        return true;
    });
    if (!player_->isValid())
        return;

    // 番組情報の欄を開いているときは効かないよう、映像に付ける。+ はアプリの終了より先にここで受ける
    const auto add = [this](brls::ControllerButton button, bool repeat, std::function<void()> handler) {
        video_->registerAction(
            "", button,
            [handler = std::move(handler)](brls::View*) {
                handler();
                return true;
            },
            true, repeat);
    };
    add(brls::BUTTON_A, false, [this] { togglePause(); });
    add(brls::BUTTON_X, false, [this] { openQualityMenu(); });
    add(brls::BUTTON_START, false, [this] { openInfo(); });
    add(brls::BUTTON_NAV_LEFT, true, [this] { seekBy(-navSeekSeconds(brls::BUTTON_LEFT)); });
    add(brls::BUTTON_NAV_RIGHT, true, [this] { seekBy(navSeekSeconds(brls::BUTTON_RIGHT)); });
    add(brls::BUTTON_LB, true, [this] { seekBy(-SEEK_SHORT_SEC); });
    add(brls::BUTTON_RB, true, [this] { seekBy(SEEK_SHORT_SEC); });
}

void VideoPlayerActivity::openSession(double position)
{
    cancelSeekDelay();
    error_.clear();
    pendingSeek_ = position;
    player_->stop();

    session_ = std::make_unique<VideoSession>(serverUrl_, recorded_.id, quality_);
    session_->open([this](const api::ApiError* error) {
        if (error)
        {
            brls::Logger::warning("video: failed to open {}: {}", recorded_.id, error->detail);
            error_ = apiErrorTextWithDetail(*error);
            updateOverlay();
            return;
        }
        // 開いているあいだに左右を押していたら、押し終えてから読み込む
        if (seekDelay_ == 0)
            loadFrom(pendingSeek_.value_or(0));
    });
    updateOverlay();
}

void VideoPlayerActivity::loadFrom(double position)
{
    const size_t index = session_->segmentAt(position);
    loadedStart_       = session_->segmentStart(index);
    lastPosition_      = loadedStart_;
    pendingSeek_.reset();

    std::vector<std::string> urls = session_->urlsFrom(index);
    monitor_->begin(urls.front());
    player_->loadSegments(std::move(urls));
    showSeekBar();
    updateOverlay();
}

void VideoPlayerActivity::togglePause()
{
    // 終わったか失敗した後は、最初か見ていた位置から再生し直す
    const PlayerState state = player_->state();
    if (!error_.empty() || state == PlayerState::Error)
    {
        openSession(position());
        return;
    }
    if (state == PlayerState::Ended)
    {
        seekTo(0);
        return;
    }

    setPaused(!paused_);
    if (paused_)
        savePosition();
}

void VideoPlayerActivity::setPaused(bool paused)
{
    paused_ = paused;
    player_->setPaused(paused);
    disableScreenDimming(!paused);
    seekBar_->setPaused(paused);
    showSeekBar();
}

void VideoPlayerActivity::seekBy(double delta)
{
    pendingSeek_ = std::clamp(position() + delta, 0.0, std::max(0.0, duration() - SEEK_END_MARGIN_SEC));

    cancelSeekDelay();
    auto alive = aliveToken_.watch();
    seekDelay_ = brls::delay(SEEK_DELAY_MS, [this, alive] {
        if (!*alive)
            return;
        seekDelay_ = 0;
        commitSeek();
    });
    showSeekBar();
}

void VideoPlayerActivity::seekTo(double position)
{
    cancelSeekDelay();
    pendingSeek_ = position;
    commitSeek();
    showSeekBar();
}

void VideoPlayerActivity::commitSeek()
{
    if (!pendingSeek_)
        return;

    const double target = *pendingSeek_;
    if (!error_.empty())
    {
        openSession(target);
        return;
    }
    // セッションを開いている途中なら、開き終わったときに pendingSeek_ から始まる
    if (!session_ || !session_->isOpen())
        return;

    if (player_->seekInCache(target - loadedStart_))
    {
        brls::Logger::info("video: seek to {:.1f} in the cache", target);
        pendingSeek_.reset();
        return;
    }
    brls::Logger::info("video: seek to {:.1f}", target);
    loadFrom(target);
}

void VideoPlayerActivity::cancelSeekDelay()
{
    if (seekDelay_ != 0)
        brls::cancelDelay(seekDelay_);
    seekDelay_ = 0;
}

void VideoPlayerActivity::openQualityMenu()
{
    QualityMenu::open("komono/player/quality"_i18n, api::videoQualities(), quality_,
                      [this](const std::string& quality) { changeQuality(quality); });
}

void VideoPlayerActivity::changeQuality(const std::string& quality)
{
    if (quality == quality_)
        return;

    brls::Logger::info("video: change quality to {}", quality);
    const double current = position();
    quality_             = quality;
    openSession(current);
}

double VideoPlayerActivity::position() const
{
    if (pendingSeek_)
        return *pendingSeek_;
    return player_->state() == PlayerState::Playing ? loadedStart_ + player_->position() : lastPosition_;
}

double VideoPlayerActivity::duration() const
{
    return session_ && session_->isOpen() ? session_->duration() : recorded_.duration;
}

void VideoPlayerActivity::savePosition()
{
    saveTicks_ = 0;
    // 一度も再生できなかったときに、前に保存した位置を消さないようにする
    if (!hasPlayed_)
        return;

    const double current  = position();
    VideoPositions& store = VideoPositions::shared();
    if (player_->state() == PlayerState::Ended || current < RESUME_MIN_SEC || duration() - current < RESUME_END_SEC)
        store.erase(serverUrl_, recorded_.id);
    else
        store.put(serverUrl_, recorded_.id, current);
}

void VideoPlayerActivity::openInfo()
{
    info_->setStats(monitor_->statsText());
    info_->open();
}

void VideoPlayerActivity::updateInfoStats()
{
    if (info_->isOpen())
        info_->setStats(monitor_->statsText());
}

void VideoPlayerActivity::closeInfo()
{
    info_->close();
    brls::Application::giveFocus(video_);
}

void VideoPlayerActivity::onPlayerStateChanged()
{
    if (player_->state() == PlayerState::Playing)
        hasPlayed_ = true;
    else if (player_->state() == PlayerState::Ended)
        savePosition();
    updateOverlay();
}

void VideoPlayerActivity::updateOverlay()
{
    if (!error_.empty())
    {
        showFailure(error_);
        return;
    }
    if (!player_->isValid())
    {
        overlay_->showError(playerStateText(PlayerState::Error));
        return;
    }

    switch (player_->state())
    {
        case PlayerState::Playing:
            overlay_->hide();
            break;
        case PlayerState::Ended:
            overlay_->showError("komono/player/video/ended"_i18n, "komono/player/video/restart"_i18n);
            seekBar_->setVisibility(brls::Visibility::GONE);
            break;
        case PlayerState::Error:
            if (player_->errorMessage().empty())
                showFailure(playerStateText(PlayerState::Error));
            else
                showFailure(fmt::format("{}\n({})", playerStateText(PlayerState::Error), player_->errorMessage()));
            break;
        case PlayerState::Idle:
        case PlayerState::Loading:
            // サーバーはセグメントを要求されてからエンコードするので、数秒かかる
            overlay_->showLoading(session_ && session_->isOpen() ? "komono/player/video/preparing"_i18n
                                                                 : "komono/player/connecting"_i18n);
            break;
    }
}

void VideoPlayerActivity::showFailure(const std::string& text)
{
    // A の働きが「もう一度」に変わるので、一時停止の案内があるバーは隠す
    overlay_->showError(text, "komono/player/video/retry"_i18n);
    seekBar_->setVisibility(brls::Visibility::GONE);
}

void VideoPlayerActivity::showSeekBar()
{
    seekBarTicks_ = SEEK_BAR_TICKS;
    seekBar_->setProgress(position(), duration());
    seekBar_->setVisibility(brls::Visibility::VISIBLE);
}

void VideoPlayerActivity::onTick()
{
    const bool playing = player_->state() == PlayerState::Playing;
    if (playing)
        lastPosition_ = loadedStart_ + player_->position();

    if (seekBar_->getVisibility() == brls::Visibility::VISIBLE)
    {
        // 一時停止中・読み込み中・移る先を選んでいるあいだは出したままにする
        if (playing && !paused_ && !pendingSeek_)
            seekBarTicks_--;
        if (seekBarTicks_ <= 0)
            seekBar_->setVisibility(brls::Visibility::GONE);
        else
            seekBar_->setProgress(position(), duration());
    }

    if (playing && !paused_ && ++saveTicks_ >= SAVE_TICKS)
        savePosition();
}

}  // namespace komono
