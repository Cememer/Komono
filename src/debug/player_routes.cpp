#include "debug/player_routes.hpp"

#include <sstream>

#include "debug/routes.hpp"
#include "player/mpv_player.hpp"

namespace komono::debug
{

namespace
{

nlohmann::json toJson(const PlayerStats& s)
{
    return {
        {"hwdec", s.hwdec},
        {"decoder", s.decoder},
        {"codec", s.videoCodec},
        {"width", s.width},
        {"height", s.height},
        {"fps", s.fps},
        {"deinterlace", s.deinterlace},
        {"frame_drops", s.frameDrops},
        {"decoder_drops", s.decoderDrops},
        {"receive_kbps", s.receiveBps / 1000.0},
        {"cached_s", s.cachedSeconds},
        {"video_kbps", s.videoBps / 1000.0},
        {"drawn_fps", s.drawnFps},
        {"ui_fps", s.uiFps},
        {"late_frames", s.lateFrames},
        {"render_avg_ms", s.renderAvgMs},
        {"render_max_ms", s.renderMaxMs},
        {"present_interval", s.presentInterval},
        {"cpu_usage", s.cpuUsage},
    };
}

HttpResponse getFrames(const MpvPlayer& player)
{
    std::string csv = "time_us,new,render_us,target_offset_us\n";
    for (const FrameRecord& f : player.frameTrace())
    {
        csv += std::to_string(f.timeUs) + (f.newFrame ? ",1," : ",0,") + std::to_string(f.renderUs) + ',';
        if (f.hasTarget)
            csv += std::to_string(f.targetOffsetUs);
        csv += '\n';
    }
    return {200, "text/csv", std::move(csv)};
}

HttpResponse getProperties(const MpvPlayer& player, const HttpRequest& request)
{
    nlohmann::json json = nlohmann::json::object();
    std::istringstream names(request.param("names"));
    std::string name;
    while (std::getline(names, name, ','))
        json[name] = player.property(name);
    return jsonResponse(json);
}

HttpResponse setProperty(MpvPlayer& player, const HttpRequest& request)
{
    const std::string name  = request.param("name");
    const std::string error = player.setProperty(name, request.param("value"));
    if (!error.empty())
        return errorResponse(400, error);
    return jsonResponse({{name, player.property(name)}});
}

}  // namespace

PlayerRoutes::PlayerRoutes(MpvPlayer& player, std::function<PlayerStats()> latestStats)
{
    addRoute("GET", "/stats", [latestStats](const HttpRequest&) { return jsonResponse(toJson(latestStats())); });
    addRoute("GET", "/frames", [&player](const HttpRequest&) { return getFrames(player); });
    addRoute("GET", "/mpv", [&player](const HttpRequest& request) { return getProperties(player, request); });
    addRoute("POST", "/mpv", [&player](const HttpRequest& request) { return setProperty(player, request); });
}

PlayerRoutes::~PlayerRoutes()
{
    removeRoute("GET", "/stats");
    removeRoute("GET", "/frames");
    removeRoute("GET", "/mpv");
    removeRoute("POST", "/mpv");
}

}  // namespace komono::debug
