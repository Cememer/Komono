#include "view/player_activity.hpp"

#include <fmt/format.h>

#include "api/konomitv_client.hpp"
#include "api/quality.hpp"
#include "net/event_source.hpp"
#include "player/mpv_player.hpp"
#include "view/loading_overlay.hpp"
#include "view/logo_cache.hpp"
#include "view/playback_monitor.hpp"
#include "view/player_info_panel.hpp"
#include "view/program_text.hpp"
#include "view/quality_menu.hpp"
#include "view/stats_overlay.hpp"
#include "view/video_view.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

// チャンネルを切り替えてから再生を始めるまでの待ち。続けて押したときに、途中のチャンネルのチューナーを起動しない
constexpr long SWITCH_DELAY_MS = 600;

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

PlayerActivity::PlayerActivity(LiveLineup lineup)
    : PlayerActivity(lineup.source())
{
    lineup_ = std::move(lineup);
}

PlayerActivity::PlayerActivity(PlaybackSource source)
    : source_(std::move(source))
    , player_(std::make_unique<MpvPlayer>())
    , monitor_(std::make_unique<PlaybackMonitor>(*player_))
{
}

PlayerActivity::~PlayerActivity()
{
    cancelPendingStart();
    // 状態の受信を先に止める。受信のスレッドが終わるまで待つが、打ち切ればすぐ戻る
    liveEvents_.reset();
    brls::Application::getPlatform()->disableScreenDimming(false);
}

brls::View* PlayerActivity::createContentView()
{
    auto* root = new brls::Box(brls::Axis::COLUMN);
    root->setBackgroundColor(nvgRGB(0, 0, 0));

    video_ = new VideoView(*player_);
    video_->setGrow(1.0f);
    root->addView(video_);

    overlay_ = new LoadingOverlay();
    root->addView(overlay_);

    root->addView(monitor_->createOverlay());

    info_ = new PlayerInfoPanel();
    info_->setOnClose([this] { closeInfo(); });
    root->addView(info_);
    monitor_->setOnUpdate([this] { updateInfoStats(); });

    return root;
}

void PlayerActivity::onContentAvailable()
{
    registerActions();
    showChannel();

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

    startPlayback();

    monitor_->start();
}

void PlayerActivity::registerActions()
{
    registerAction("komono/player/back"_i18n, brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity();
        return true;
    });
    registerAction("komono/player/stats"_i18n, brls::BUTTON_Y, [this](brls::View*) {
        monitor_->toggleOverlay();
        return true;
    });

    if (!lineup_)
        return;

    // 映像にフォーカスがあるときだけ効くよう、映像に付ける (番組情報の欄を開いているときは、欄の中を動く)。
    // + はアプリの終了より先にここで受ける
    const auto openInfoAction = [this](brls::View*) {
        openInfo();
        return true;
    };
    video_->registerAction("", brls::BUTTON_A, openInfoAction, true);
    video_->registerAction("", brls::BUTTON_START, openInfoAction, true);
    video_->registerAction(
        "", brls::BUTTON_X,
        [this](brls::View*) {
            openQualityMenu();
            return true;
        },
        true);
    video_->registerAction(
        "", brls::BUTTON_NAV_UP,
        [this](brls::View*) {
            switchChannel(-1);
            return true;
        },
        true, true);
    video_->registerAction(
        "", brls::BUTTON_NAV_DOWN,
        [this](brls::View*) {
            switchChannel(1);
            return true;
        },
        true, true);
}

void PlayerActivity::startPlayback()
{
    cancelPendingStart();
    stopPlayback();

    if (lineup_)
        source_ = lineup_->source();

    // KonomiTV は /mpegts への接続でチューナーとエンコーダーを起動する。
    // 状態のイベントは並行して受け取り、起動を待たせないよう配信の接続を先に始める
    monitor_->begin(source_.streamUrl);
    player_->load(source_.streamUrl);
    startLiveEvents();
    updateOverlay();
}

void PlayerActivity::stopPlayback()
{
    // 前の配信の状態は、後から届いても使わない
    playbackGeneration_++;
    liveEvents_.reset();
    liveStatus_.reset();
    liveStarted_ = false;
    liveError_.clear();
    player_->stop();
}

void PlayerActivity::switchChannel(int delta)
{
    if (!lineup_ || lineup_->size() < 2)
        return;

    lineup_->move(delta);
    brls::Logger::info("player: switch to {}", lineup_->current().displayChannelId);

    // 前の配信はすぐに止めてサーバーのチューナーを空け、続けて押されなくなってから次の配信を始める
    cancelPendingStart();
    stopPlayback();
    showChannel();

    auto alive    = aliveToken_.watch();
    pendingStart_ = brls::delay(SWITCH_DELAY_MS, [this, alive] {
        if (!*alive)
            return;
        pendingStart_ = 0;
        startPlayback();
        // 一覧を取得してから時間が経ち、番組が変わっているかもしれないので、取得し直す
        refreshChannelInfo();
    });
    updateOverlay();
}

void PlayerActivity::openQualityMenu()
{
    QualityMenu::open("komono/player/quality"_i18n, api::liveQualities(), lineup_->quality(),
                      [this](const std::string& quality) { changeQuality(quality); });
}

void PlayerActivity::changeQuality(const std::string& quality)
{
    if (!lineup_ || quality == lineup_->quality())
        return;

    brls::Logger::info("player: change quality to {}", quality);
    lineup_->setQuality(quality);
    startPlayback();
}

void PlayerActivity::cancelPendingStart()
{
    if (pendingStart_ != 0)
        brls::cancelDelay(pendingStart_);
    pendingStart_ = 0;
}

void PlayerActivity::showChannel()
{
    if (!lineup_)
        return;

    const api::Channel& channel = lineup_->current();
    overlay_->setChannel(channelTitle(channel));
    overlay_->setTitle(channel.programPresent ? channel.programPresent->title : "");

    overlay_->clearLogo();
    info_->clearLogo();
    auto alive = aliveToken_.watch();
    LogoCache::shared().request(lineup_->serverUrl(), channel.displayChannelId,
                                [this, alive, id = channel.displayChannelId](const std::string& image) {
                                    // 取得しているあいだにチャンネルを切り替えていたら使わない
                                    if (!*alive || lineup_->current().displayChannelId != id)
                                        return;
                                    overlay_->setLogo(image);
                                    info_->setLogo(image);
                                });
}

void PlayerActivity::openInfo()
{
    if (!lineup_)
        return;

    info_->setChannel(lineup_->current());
    info_->setStats(monitor_->statsText());
    info_->open();
    // 一覧を取得した後に番組が変わっているかもしれないので、取得し直す
    refreshChannelInfo();
}

void PlayerActivity::closeInfo()
{
    info_->close();
    brls::Application::giveFocus(video_);
}

void PlayerActivity::updateInfoStats()
{
    if (info_->isOpen())
        info_->setStats(monitor_->statsText());
}

void PlayerActivity::refreshChannelInfo()
{
    auto alive                  = aliveToken_.watch();
    const std::string serverUrl = lineup_->serverUrl();
    const std::string channelId = lineup_->current().displayChannelId;
    brls::async([this, alive, serverUrl, channelId] {
        api::KonomiTVClient client(serverUrl);
        api::ApiResult<api::Channel> result = client.fetchChannel(channelId);
        if (!result)
        {
            brls::Logger::warning("player: failed to fetch channel {}: {}", channelId, result.error.detail);
            return;
        }

        brls::sync([this, alive, channel = std::move(*result.value)] {
            if (!*alive)
                return;
            lineup_->updateChannel(channel);
            // 待っているあいだにチャンネルを切り替えていたら、表示はそのチャンネルのまま
            if (lineup_->current().displayChannelId != channel.displayChannelId)
                return;
            overlay_->setTitle(channel.programPresent ? channel.programPresent->title : "");
            if (info_->isOpen())
                info_->setChannel(channel);
        });
    });
}

void PlayerActivity::startLiveEvents()
{
    if (source_.eventsUrl.empty())
        return;

    auto alive                    = aliveToken_.watch();
    const unsigned int generation = playbackGeneration_;
    liveEvents_                   = std::make_unique<net::EventSource>(
        source_.eventsUrl, [this, alive, generation](const std::string& event, const std::string& data) {
            // 受信のスレッドから呼ばれるので、画面の更新はメインスレッドに回す
            std::optional<api::LiveStreamStatus> status = api::parseLiveStreamStatus(data);
            if (!status)
            {
                brls::Logger::warning("live: unknown event {}: {}", event, data);
                return;
            }
            const bool initial = event == "initial_update";
            brls::sync([this, alive, generation, status = *status, initial] {
                if (*alive && generation == playbackGeneration_)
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
    // チャンネルを切り替えて、再生を始めるのを待っている
    if (pendingStart_ != 0)
    {
        overlay_->showLoading(loadingText());
        return;
    }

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
                overlay_->showError(
                    fmt::format("{}\n({})", playerStateText(PlayerState::Error), player_->errorMessage()));
            else
                overlay_->showError(playerStateText(PlayerState::Error));
            break;
        }
        case PlayerState::Ended:
            overlay_->showError(playerStateText(PlayerState::Ended));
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
                overlay_->showError(playerStateText(PlayerState::Error));
            else
                overlay_->showLoading(loadingText());
            break;
    }
}

}  // namespace komono
