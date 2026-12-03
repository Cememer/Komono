#include "view/logo_cache.hpp"

namespace komono
{

LogoCache& LogoCache::shared()
{
    static LogoCache cache;
    return cache;
}

std::string LogoCache::key(const std::string& serverUrl, const std::string& displayChannelId)
{
    return serverUrl + "\n" + displayChannelId;
}

const std::string* LogoCache::find(const std::string& serverUrl, const std::string& displayChannelId) const
{
    const auto it = images_.find(key(serverUrl, displayChannelId));
    return it == images_.end() ? nullptr : &it->second;
}

void LogoCache::put(const std::string& serverUrl, const std::string& displayChannelId, std::string image)
{
    images_[key(serverUrl, displayChannelId)] = std::move(image);
}

}  // namespace komono
