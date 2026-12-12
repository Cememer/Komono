#include "api/quality.hpp"

#include <algorithm>

namespace komono::api
{

const std::vector<std::string>& liveQualities()
{
    static const std::vector<std::string> qualities = {
        "1080p-60fps",      "1080p",      "810p",      "720p",      "540p",      "480p",      "360p",      "240p",
        "1080p-60fps-hevc", "1080p-hevc", "810p-hevc", "720p-hevc", "540p-hevc", "480p-hevc", "360p-hevc", "240p-hevc",
        "original",
    };
    return qualities;
}

bool isLiveQuality(const std::string& quality)
{
    const auto& qualities = liveQualities();
    return std::find(qualities.begin(), qualities.end(), quality) != qualities.end();
}

const std::vector<std::string>& videoQualities()
{
    static const std::vector<std::string> qualities = [] {
        std::vector<std::string> list = liveQualities();
        list.erase(std::remove(list.begin(), list.end(), "original"), list.end());
        return list;
    }();
    return qualities;
}

bool isVideoQuality(const std::string& quality)
{
    const auto& qualities = videoQualities();
    return std::find(qualities.begin(), qualities.end(), quality) != qualities.end();
}

}  // namespace komono::api
