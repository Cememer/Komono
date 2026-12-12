#include "config/settings.hpp"

#include <borealis/core/logger.hpp>

#include <fstream>
#include <nlohmann/json.hpp>

#include "api/quality.hpp"
#include "api/server_url.hpp"
#include "platform/atomic_file.hpp"
#include "platform/platform.hpp"

namespace komono
{

namespace
{

using nlohmann::json;

std::string settingsPath()
{
    return platform::dataDir() + "/settings.json";
}

Settings defaultSettings()
{
    return Settings{"", api::DEFAULT_QUALITY, api::DEFAULT_QUALITY};
}

}  // namespace

SettingsStore& SettingsStore::shared()
{
    static SettingsStore store;
    return store;
}

SettingsStore::SettingsStore()
    : settings_(defaultSettings())
{
}

void SettingsStore::load()
{
    settings_ = defaultSettings();

    std::ifstream file(settingsPath());
    if (!file)
        return;

    try
    {
        const json root = json::parse(file);
        settings_.serverUrl = api::normalizeServerUrl(root.value("server_url", ""));

        const std::string quality = root.value("default_quality", "");
        if (api::isLiveQuality(quality))
            settings_.defaultQuality = quality;

        const std::string videoQuality = root.value("video_quality", "");
        if (api::isVideoQuality(videoQuality))
            settings_.videoQuality = videoQuality;

        settings_.statsCsv    = root.value("stats_csv", false);
        settings_.debugServer = root.value("debug_server", false);
    }
    catch (const json::exception& e)
    {
        brls::Logger::warning("settings: failed to read {}: {}", settingsPath(), e.what());
        settings_ = defaultSettings();
    }
}

bool SettingsStore::update(const Settings& settings)
{
    settings_ = settings;

    const json root = {
        {"server_url", settings_.serverUrl},
        {"default_quality", settings_.defaultQuality},
        {"video_quality", settings_.videoQuality},
        {"stats_csv", settings_.statsCsv},
        {"debug_server", settings_.debugServer},
    };
    return platform::replaceFile(settingsPath(), root.dump(2) + "\n");
}

}  // namespace komono
