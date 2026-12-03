#include "view/player_activity.hpp"

#include <fmt/format.h>

#include "api/konomitv_client.hpp"
#include "net/event_source.hpp"
#include "platform/platform.hpp"
#include "player/mpv_player.hpp"
#include "player/stats_recorder.hpp"
#include "view/loading_overlay.hpp"
#include "view/video_view.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr brls::Time STATS_INTERVAL_MS = 1000;

std::string stateText(PlayerState state)
{
    switch (state)
    {
        case PlayerState::Idle:
            return "komono/player/state/idle"_i18n;
        case PlayerState::Loading:
            return "komono/player/state/loading"_i18n;
        case PlayerState::Playing:
            return "komono/player/state/playing"_i18n;
        case PlayerState::Ended:
            return "komono/player/state/ended"_i18n;
        case PlayerState::Error:
            return "komono/player/state/error"_i18n;
    }
    return {};
}

const char* liveStateName(api::LiveStreamState state)
{
    switch (state)
    {
        case api::LiveStreamState::Offline:
            return "Offline";
        case api::LiveStreamState::Standby:
            return "Standby";
        case api::LiveStreamState::ONAir:
            return "ONAir";
        case api::LiveStreamState::Idling:
            return "Idling";
        case api::LiveStreamState::Restart:
            return "Restart";
    }
    return "";
}

// チューナーやエンコーダーの起動中・再起動中か
bool isPreparing(api::LiveStreamState state)
{
    return state == api::LiveStreamState::Standby || state == api::LiveStreamState::Restart;
}

}  // namespace

PlaybackSource PlaybackSource::fromTestUrl(const std::string& url)
{
    return {url, api::KonomiTVClient::liveStreamEventsUrlFor(url)};
}

PlayerActivity::PlayerActivity(PlaybackSource source)
    : source_(std::move(source))
    , player_(std::make_unique<MpvPlayer>())
{
    platform::ensureDataDir();
    recorder_ = std::make_unique<StatsRecorder>(platform::dataDir() + "/playback-stats.csv");
}

PlayerActivity::~PlayerActivity()
{
    statsTimer_.stop();
    // 状態の受信を先に止める。受信のスレッドが終わるまで待つが、打ち切ればすぐ戻る
    liveEvents_.reset();
    brls::Application::getPlatform()->disableScreenDimming(false);
}

brls::View* PlayerActivity::createContentView()
{
    auto* root = new brls::Box(brls::Axis::COLUMN);
    root->setBackgroundColor(nvgRGB(0, 0, 0));

    auto* video = new VideoView(*player_);
    video->setGrow(1.0f);
    root->addView(video);

    overlay_ = new LoadingOverlay();
    root->addView(overlay_);

    // 統計は映像の左上に、半透明の枠に入れて重ねる
    statsBox_ = new brls::Box(brls::Axis::COLUMN);
    statsBox_->setPositionType(brls::PositionType::ABSOLUTE);
    statsBox_->setPositionTop(16);
    statsBox_->setPositionLeft(16);
    statsBox_->setWidth(560);
    statsBox_->setPadding(8, 12, 8, 12);
    statsBox_->setBackgroundColor(nvgRGBA(0, 0, 0, 160));
    statsBox_->setVisibility(showStats_ ? brls::Visibility::VISIBLE : brls::Visibility::INVISIBLE);

    statsLabel_ = new brls::Label();
    statsLabel_->setFontSize(16);
    statsLabel_->setTextColor(nvgRGB(255, 255, 255));
    statsBox_->addView(statsLabel_);
    root->addView(statsBox_);

    return root;
}

void PlayerActivity::onContentAvailable()
{
    registerAction("komono/player/back"_i18n, brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity();
        return true;
    });
    registerAction("komono/player/stats"_i18n, brls::BUTTON_Y, [this](brls::View*) {
        showStats_ = !showStats_;
        statsBox_->setVisibility(showStats_ ? brls::Visibility::VISIBLE : brls::Visibility::INVISIBLE);
        if (showStats_)
            updateStats();
        return true;
    });

    // 再生中は画面が暗くならないようにする
    brls::Application::getPlatform()->disableScreenDimming(true, "Playing live stream", "Komono");

    if (!player_->isValid())
    {
        updateOverlay();
        return;
    }

    // 状態の変化は VideoView の描画の途中で届くので、画面の更新は次のフレームで行う
    auto alive = aliveToken_.watch();
    player_->setStateListener([this, alive](PlayerState) {
        brls::sync([this, alive] {
            if (*alive)
                updateOverlay();
        });
    });

    // KonomiTV は /mpegts への接続でチューナーとエンコーダーを起動する。
    // 状態のイベントは並行して受け取り、起動を待たせないよう配信の接続を先に始める
    recorder_->begin(source_.streamUrl);
    player_->load(source_.streamUrl);
    startLiveEvents();
    updateOverlay();

    statsTimer_.setCallback([this] { updateStats(); });
    statsTimer_.start(STATS_INTERVAL_MS);
}

void PlayerActivity::startLiveEvents()
{
    if (source_.eventsUrl.empty())
        return;

    auto alive  = aliveToken_.watch();
    liveEvents_ = std::make_unique<net::EventSource>(
        source_.eventsUrl, [this, alive](const std::string& event, const std::string& data) {
            // 受信のスレッドから呼ばれるので、画面の更新はメインスレッドに回す
            std::optional<api::LiveStreamStatus> status = api::parseLiveStreamStatus(data);
            if (!status)
            {
                brls::Logger::warning("live: unknown event {}: {}", event, data);
                return;
            }
            const bool initial = event == "initial_update";
            brls::sync([this, alive, status = *status, initial] {
                if (*alive)
                    onLiveStatus(status, initial);
            });
        });
}

void PlayerActivity::onLiveStatus(const api::LiveStreamStatus& status, bool initial)
{
    brls::Logger::info("live: {} {}", liveStateName(status.state), status.detail);
    liveStatus_ = status;

    if (status.state != api::LiveStreamState::Offline)
    {
        liveStarted_ = true;
    }
    else if (liveStarted_ && !initial)
    {
        // 準備を始めた後に Offline になったら、配信できなかったか、配信が止まった。detail に理由が入る
        liveError_ = status.detail.empty() ? "komono/player/state/ended"_i18n : status.detail;
        player_->stop();
    }
    // 繋いだ時点の Offline は、配信の接続がまだサーバーに届いていないだけなので、待つ

    updateOverlay();
}

std::string PlayerActivity::loadingText() const
{
    if (!liveStatus_)
        return source_.eventsUrl.empty() ? "komono/player/state/loading"_i18n : "komono/player/connecting"_i18n;

    switch (liveStatus_->state)
    {
        case api::LiveStreamState::Standby:
        case api::LiveStreamState::Restart:
            // 「チューナーを起動しています…」などをそのまま出す
            return liveStatus_->detail.empty() ? "komono/player/state/loading"_i18n : liveStatus_->detail;
        case api::LiveStreamState::ONAir:
        case api::LiveStreamState::Idling:
            return "komono/player/buffering"_i18n;
        case api::LiveStreamState::Offline:
            return "komono/player/connecting"_i18n;
    }
    return "komono/player/state/loading"_i18n;
}

void PlayerActivity::updateOverlay()
{
    if (!liveError_.empty())
    {
        overlay_->showError(liveError_);
        return;
    }

    switch (player_->state())
    {
        case PlayerState::Error:
        {
            // サーバーが理由を返していれば、そちらを出す (チューナーが足りない、など)
            if (liveStatus_ && liveStatus_->state == api::LiveStreamState::Offline && liveStarted_ &&
                !liveStatus_->detail.empty())
                overlay_->showError(liveStatus_->detail);
            else if (!player_->errorMessage().empty())
                overlay_->showError(fmt::format("{}\n({})", stateText(PlayerState::Error), player_->errorMessage()));
            else
                overlay_->showError(stateText(PlayerState::Error));
            break;
        }
        case PlayerState::Ended:
            overlay_->showError(stateText(PlayerState::Ended));
            break;
        case PlayerState::Playing:
            // 再生中でも、サーバーがエンコーダーを再起動しているあいだは状況を出す
            if (liveStatus_ && isPreparing(liveStatus_->state))
                overlay_->showLoading(loadingText());
            else
                overlay_->hide();
            break;
        case PlayerState::Idle:
        case PlayerState::Loading:
            if (!player_->isValid())
                overlay_->showError(stateText(PlayerState::Error));
            else
                overlay_->showLoading(loadingText());
            break;
    }
}

void PlayerActivity::updateStats()
{
    PlayerStats stats = player_->stats();
    if (player_->state() == PlayerState::Playing)
        recorder_->record(stats);

    if (showStats_)
        statsLabel_->setText(formatStats(stats));
}

std::string PlayerActivity::formatStats(const PlayerStats& s) const
{
    std::string text = stateText(player_->state());
    if (player_->state() == PlayerState::Error && !player_->errorMessage().empty())
        text += fmt::format(" ({})", player_->errorMessage());

    const std::string hwdec = (s.hwdec.empty() || s.hwdec == "no") ? "komono/player/stats_sw"_i18n : s.hwdec;
    text += fmt::format("\n{}: {}", "komono/player/stats_decoder"_i18n, hwdec);
    text += fmt::format("\n{}: {} {}x{} {:.2f}fps", "komono/player/stats_video"_i18n, s.videoCodec, s.width,
                        s.height, s.fps);
    text += fmt::format("\n{}: {} / {}", "komono/player/stats_drops"_i18n, s.frameDrops, s.decoderDrops);
    text += fmt::format("\n{}: {:.2f} Mbps ({}: {:.2f} Mbps)", "komono/player/stats_receive"_i18n,
                        s.receiveBps / 1e6, "komono/player/stats_bitrate"_i18n, s.videoBps / 1e6);
    text += fmt::format("\n{}: {:.1f}s", "komono/player/stats_cache"_i18n, s.cachedSeconds);
    return text;
}

}  // namespace komono
