#include "api/konomitv_client.hpp"

#include "api/channel_json.hpp"
#include "net/http_client.hpp"

namespace komono::api
{

KonomiTVClient::KonomiTVClient(std::string serverUrl)
    : serverUrl_(std::move(serverUrl))
    , http_(std::make_unique<net::HttpClient>())
{
}

KonomiTVClient::~KonomiTVClient() = default;

ApiResult<std::string> KonomiTVClient::get(const std::string& path)
{
    ApiResult<std::string> result;
    net::HttpResponse response = http_->get(serverUrl_ + path);

    if (!response.error.empty())
    {
        result.error = {ApiErrorKind::Network, 0, response.error};
        return result;
    }
    if (!response.ok())
    {
        result.error = {ApiErrorKind::Http, response.status, "HTTP " + std::to_string(response.status)};
        return result;
    }

    result.value = std::move(response.body);
    return result;
}

ApiResult<ChannelList> KonomiTVClient::fetchChannels()
{
    ApiResult<ChannelList> result;
    ApiResult<std::string> body = get("/api/channels");
    if (!body)
    {
        result.error = body.error;
        return result;
    }

    std::string parseError;
    result.value = parseChannelList(*body.value, parseError);
    if (!result.value)
        result.error = {ApiErrorKind::Parse, 0, parseError};
    return result;
}

ApiResult<Channel> KonomiTVClient::fetchChannel(const std::string& displayChannelId)
{
    ApiResult<Channel> result;
    ApiResult<std::string> body = get("/api/channels/" + displayChannelId);
    if (!body)
    {
        result.error = body.error;
        return result;
    }

    std::string parseError;
    result.value = parseChannel(*body.value, parseError);
    if (!result.value)
        result.error = {ApiErrorKind::Parse, 0, parseError};
    return result;
}

ApiResult<std::string> KonomiTVClient::fetchLogo(const std::string& displayChannelId)
{
    return get("/api/channels/" + displayChannelId + "/logo");
}

std::string KonomiTVClient::liveStreamUrl(const std::string& serverUrl, const std::string& displayChannelId,
                                          const std::string& quality)
{
    return serverUrl + "/api/streams/live/" + displayChannelId + "/" + quality + "/mpegts";
}

std::string KonomiTVClient::liveStreamEventsUrl(const std::string& serverUrl, const std::string& displayChannelId,
                                                const std::string& quality)
{
    return serverUrl + "/api/streams/live/" + displayChannelId + "/" + quality + "/events";
}

std::string KonomiTVClient::liveStreamEventsUrlFor(const std::string& liveStreamUrl)
{
    const std::string suffix = "/mpegts";
    if (liveStreamUrl.find("/api/streams/live/") == std::string::npos || liveStreamUrl.size() < suffix.size() ||
        liveStreamUrl.compare(liveStreamUrl.size() - suffix.size(), suffix.size(), suffix) != 0)
        return {};
    return liveStreamUrl.substr(0, liveStreamUrl.size() - suffix.size()) + "/events";
}

}  // namespace komono::api
