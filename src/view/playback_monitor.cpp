#include "view/playback_monitor.hpp"

#include "config/settings.hpp"
#include "debug/player_routes.hpp"
#include "platform/cpu_monitor.hpp"
#include "platform/display.hpp"
#include "platform/platform.hpp"
#include "player/mpv_player.hpp"
#include "player/stats_recorder.hpp"
#include "view/stats_overlay.hpp"

namespace komono
{

namespace
{

constexpr brls::Time STATS_INTERVAL_MS = 1000;

}  // namespace

PlaybackMonitor::PlaybackMonitor(MpvPlayer& player)
    : player_(player)
{
    if (SettingsStore::shared().get().statsCsv)
    {
        platform::ensureDataDir();
        recorder_ = std::make_unique<StatsRecorder>(platform::dataDir() + "/playback-stats.csv");
    }
    cpuMonitor_  = std::make_unique<platform::CpuMonitor>();
    debugRoutes_ = std::make_unique<debug::PlayerRoutes>(player_, [this] { return lastStats_; });
    timer_.setCallback([this] { update(); });
}

PlaybackMonitor::~PlaybackMonitor()
{
    timer_.stop();
}

StatsOverlay* PlaybackMonitor::createOverlay()
{
    overlay_ = new StatsOverlay();
    overlay_->setVisibility(brls::Visibility::INVISIBLE);
    return overlay_;
}

void PlaybackMonitor::toggleOverlay()
{
    if (!overlay_)
        return;
    showOverlay_ = !showOverlay_;
    overlay_->setVisibility(showOverlay_ ? brls::Visibility::VISIBLE : brls::Visibility::INVISIBLE);
    if (showOverlay_)
        update();
}

std::string PlaybackMonitor::statsText() const
{
    return playbackStatsText(player_.state(), player_.errorMessage(), lastStats_);
}

void PlaybackMonitor::setOnUpdate(std::function<void()> handler)
{
    onUpdate_ = std::move(handler);
}

void PlaybackMonitor::begin(const std::string& url)
{
    if (recorder_)
        recorder_->begin(url);
}

void PlaybackMonitor::start()
{
    timer_.start(STATS_INTERVAL_MS);
}

void PlaybackMonitor::update()
{
    PlayerStats stats               = player_.stats();
    const FrameCounter::Rates rates = player_.takeFrameRates();
    stats.drawnFps                  = rates.drawnFps;
    stats.uiFps                     = rates.uiFps;
    stats.lateFrames                = rates.late;
    stats.renderAvgMs               = rates.renderAvgMs;
    stats.renderMaxMs               = rates.renderMaxMs;
    stats.presentInterval           = platform::presentIntervalText();
    stats.cpuUsage                  = cpuMonitor_->usage();
    if (recorder_ && player_.state() == PlayerState::Playing)
        recorder_->record(stats);
    lastStats_ = stats;

    if (showOverlay_)
        overlay_->update(player_.state(), player_.errorMessage(), stats);
    if (onUpdate_)
        onUpdate_();
}

}  // namespace komono
