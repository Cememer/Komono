#include "view/stats_overlay.hpp"

#include <fmt/format.h>

using namespace brls::literals;  // "..."_i18n

namespace komono
{

std::string playerStateText(PlayerState state)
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

namespace
{

std::string decodeMethodText(const PlayerStats& stats)
{
    switch (decodeMethod(stats))
    {
        case DecodeMethod::Software:
            return "komono/player/stats_sw"_i18n;
        case DecodeMethod::MpvHwdec:
            return stats.hwdec;
        case DecodeMethod::HardwareDecoder:
            return "komono/player/stats_hw"_i18n;
    }
    return {};
}

}  // namespace

std::string playbackStatsText(PlayerState state, const std::string& errorMessage, const PlayerStats& s)
{
    std::string text = playerStateText(state);
    if (state == PlayerState::Error && !errorMessage.empty())
        text += fmt::format(" ({})", errorMessage);

    std::string decoder = decodeMethodText(s);
    if (!s.decoder.empty())
        decoder += fmt::format(" ({})", s.decoder);
    text += fmt::format("\n{}: {}", "komono/player/stats_decoder"_i18n, decoder);
    text += fmt::format("\n{}: {} {}x{} {:.2f}fps", "komono/player/stats_video"_i18n, s.videoCodec, s.width,
                        s.height, s.fps);
    if (s.deinterlace)
        text += fmt::format(" ({})", "komono/player/stats_deinterlace"_i18n);
    text += fmt::format("\n{}: {} / {}", "komono/player/stats_drops"_i18n, s.frameDrops, s.decoderDrops);
    text += fmt::format("\n{}: {:.2f} Mbps ({}: {:.2f} Mbps)", "komono/player/stats_receive"_i18n,
                        s.receiveBps / 1e6, "komono/player/stats_bitrate"_i18n, s.videoBps / 1e6);
    text += fmt::format("\n{}: {:.1f}s", "komono/player/stats_cache"_i18n, s.cachedSeconds);
    text += fmt::format("\n{}: {} {:.1f}fps / UI {:.1f}fps ({}: {})", "komono/player/stats_render"_i18n,
                        "komono/player/stats_video"_i18n, s.drawnFps, s.uiFps, "komono/player/stats_late"_i18n,
                        s.lateFrames);
    text += fmt::format("\n{}: {:.1f} / {:.1f} ms", "komono/player/stats_mpv_render"_i18n, s.renderAvgMs,
                        s.renderMaxMs);
    if (!s.presentInterval.empty())
        text += fmt::format("\n{}: {} s", "komono/player/stats_present_interval"_i18n, s.presentInterval);
    if (!s.cpuUsage.empty())
        text += fmt::format("\nCPU: {} %", cpuUsageText(s.cpuUsage));
    return text;
}

StatsOverlay::StatsOverlay()
    : brls::Box(brls::Axis::COLUMN)
{
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionTop(16);
    setPositionLeft(16);
    setWidth(560);
    setPadding(8, 12, 8, 12);
    setBackgroundColor(nvgRGBA(0, 0, 0, 160));

    label_ = new brls::Label();
    label_->setFontSize(16);
    label_->setTextColor(nvgRGB(255, 255, 255));
    addView(label_);
}

void StatsOverlay::update(PlayerState state, const std::string& errorMessage, const PlayerStats& stats)
{
    label_->setText(playbackStatsText(state, errorMessage, stats));
}

}  // namespace komono
