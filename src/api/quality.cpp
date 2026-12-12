#include "api/quality.hpp"

#include <algorithm>

namespace komono::api
{

namespace
{

constexpr const char* ORIGINAL_QUALITY = "original";
const std::string HEVC_SUFFIX          = "-hevc";

}  // namespace

const std::vector<std::string>& liveQualities()
{
    static const std::vector<std::string> qualities = {
        "1080p-60fps",      "1080p",      "810p",      "720p",      "540p",      "480p",      "360p",      "240p",
        "1080p-60fps-hevc", "1080p-hevc", "810p-hevc", "720p-hevc", "540p-hevc", "480p-hevc", "360p-hevc", "240p-hevc",
        ORIGINAL_QUALITY,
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
        list.erase(std::remove(list.begin(), list.end(), ORIGINAL_QUALITY), list.end());
        return list;
    }();
    return qualities;
}

bool isVideoQuality(const std::string& quality)
{
    const auto& qualities = videoQualities();
    return std::find(qualities.begin(), qualities.end(), quality) != qualities.end();
}

const char* qualityFormatName(QualityFormat format)
{
    switch (format)
    {
        case QualityFormat::AVC:
            return "AVC / H.264";
        case QualityFormat::HEVC:
            return "HEVC / H.265";
        case QualityFormat::Original:
            return "Original";
    }
    return "";
}

QualityFormat qualityFormat(const std::string& quality)
{
    if (quality == ORIGINAL_QUALITY)
        return QualityFormat::Original;
    return qualityBaseName(quality) == quality ? QualityFormat::AVC : QualityFormat::HEVC;
}

std::string qualityBaseName(const std::string& quality)
{
    if (quality.size() > HEVC_SUFFIX.size() &&
        quality.compare(quality.size() - HEVC_SUFFIX.size(), HEVC_SUFFIX.size(), HEVC_SUFFIX) == 0)
        return quality.substr(0, quality.size() - HEVC_SUFFIX.size());
    return quality;
}

std::vector<QualityGroup> groupQualities(const std::vector<std::string>& qualities)
{
    std::vector<QualityGroup> groups;
    for (const std::string& quality : qualities)
    {
        const QualityFormat format = qualityFormat(quality);
        auto it = std::find_if(groups.begin(), groups.end(), [format](const QualityGroup& g) { return g.format == format; });
        if (it == groups.end())
            it = groups.insert(groups.end(), QualityGroup{format, {}});
        it->qualities.push_back(quality);
    }
    return groups;
}

}  // namespace komono::api
