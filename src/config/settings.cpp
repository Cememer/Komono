#include "config/settings.hpp"

#include <borealis/core/logger.hpp>

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>

#include "api/quality.hpp"
#include "api/server_url.hpp"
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
    return Settings{"", api::DEFAULT_QUALITY};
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

    platform::ensureDataDir();
    const json root = {
        {"server_url", settings_.serverUrl},
        {"default_quality", settings_.defaultQuality},
    };

    // 書き込みの途中で止まっても壊れないよう、一時ファイルに書いてから置き換える。
    // Switch の SD カード (FAT) では既存のファイルへ rename できないため、先に消す
    const std::string path    = settingsPath();
    const std::string tmpPath = path + ".tmp";
    {
        std::ofstream file(tmpPath, std::ios::trunc);
        file << root.dump(2) << '\n';
        if (!file)
        {
            brls::Logger::error("settings: failed to write {}", tmpPath);
            return false;
        }
    }
    std::remove(path.c_str());
    if (std::rename(tmpPath.c_str(), path.c_str()) != 0)
    {
        brls::Logger::error("settings: failed to rename {} to {}", tmpPath, path);
        return false;
    }
    return true;
}

}  // namespace komono
