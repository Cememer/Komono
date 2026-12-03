#include "view/playback_source.hpp"

#include "api/konomitv_client.hpp"

namespace komono
{

PlaybackSource PlaybackSource::fromTestUrl(const std::string& url)
{
    return {url, api::KonomiTVClient::liveStreamEventsUrlFor(url)};
}

PlaybackSource PlaybackSource::fromLiveChannel(const std::string& serverUrl, const std::string& displayChannelId,
                                               const std::string& quality)
{
    return {
        api::KonomiTVClient::liveStreamUrl(serverUrl, displayChannelId, quality),
        api::KonomiTVClient::liveStreamEventsUrl(serverUrl, displayChannelId, quality),
    };
}

}  // namespace komono
