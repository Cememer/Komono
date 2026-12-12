#include "view/logo_cache.hpp"

#include <borealis.hpp>

#include "api/konomitv_client.hpp"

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

void LogoCache::request(const std::string& serverUrl, const std::string& displayChannelId,
                        std::function<void(const std::string& image)> handler)
{
    if (const std::string* image = find(serverUrl, displayChannelId))
    {
        handler(*image);
        return;
    }

    brls::async([serverUrl, displayChannelId, handler = std::move(handler)] {
        api::KonomiTVClient client(serverUrl);
        api::ApiResult<std::string> logo = client.fetchLogo(displayChannelId);
        if (!logo)
        {
            brls::Logger::warning("logo: failed to fetch {}: {}", displayChannelId, logo.error.detail);
            return;
        }
        brls::sync([serverUrl, displayChannelId, handler, image = std::move(*logo.value)] {
            LogoCache::shared().put(serverUrl, displayChannelId, image);
            handler(image);
        });
    });
}

void LogoCache::put(const std::string& serverUrl, const std::string& displayChannelId, std::string image)
{
    images_[key(serverUrl, displayChannelId)] = std::move(image);
}

}  // namespace komono
