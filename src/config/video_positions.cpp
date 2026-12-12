#include "config/video_positions.hpp"

#include <borealis/core/logger.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <nlohmann/json.hpp>

#include "platform/atomic_file.hpp"
#include "platform/platform.hpp"

namespace komono
{

namespace
{

using nlohmann::json;

constexpr size_t MAX_ENTRIES = 200;

std::string positionsPath()
{
    return platform::dataDir() + "/video-positions.json";
}

}  // namespace

VideoPositions& VideoPositions::shared()
{
    static VideoPositions positions;
    return positions;
}

double VideoPositions::find(const std::string& serverUrl, int videoId)
{
    load();
    for (const Entry& entry : entries_)
        if (entry.videoId == videoId && entry.serverUrl == serverUrl)
            return entry.seconds;
    return 0;
}

void VideoPositions::put(const std::string& serverUrl, int videoId, double seconds)
{
    load();
    remove(serverUrl, videoId);
    entries_.insert(entries_.begin(), {serverUrl, videoId, seconds});
    if (entries_.size() > MAX_ENTRIES)
        entries_.resize(MAX_ENTRIES);
    save();
}

void VideoPositions::erase(const std::string& serverUrl, int videoId)
{
    load();
    if (remove(serverUrl, videoId))
        save();
}

bool VideoPositions::remove(const std::string& serverUrl, int videoId)
{
    const auto it = std::remove_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return entry.videoId == videoId && entry.serverUrl == serverUrl;
    });
    if (it == entries_.end())
        return false;
    entries_.erase(it, entries_.end());
    return true;
}

void VideoPositions::load()
{
    if (loaded_)
        return;
    loaded_ = true;

    std::ifstream file(positionsPath());
    if (!file)
        return;
    try
    {
        const json root = json::parse(file);
        for (const json& item : root.at("positions"))
            entries_.push_back({item.at("server_url").get<std::string>(), item.at("video_id").get<int>(),
                                item.at("seconds").get<double>()});
    }
    catch (const json::exception& e)
    {
        brls::Logger::warning("positions: failed to read {}: {}", positionsPath(), e.what());
        entries_.clear();
    }
}

void VideoPositions::save() const
{
    json positions = json::array();
    for (const Entry& entry : entries_)
        positions.push_back({{"server_url", entry.serverUrl},
                             {"video_id", entry.videoId},
                             {"seconds", std::floor(entry.seconds)}});
    const json root = {{"positions", positions}};
    platform::replaceFile(positionsPath(), root.dump(2) + "\n");
}

}  // namespace komono
