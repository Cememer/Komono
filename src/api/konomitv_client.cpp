#include "api/konomitv_client.hpp"

#include "api/channel_json.hpp"
#include "api/hls_playlist.hpp"
#include "api/video_json.hpp"
#include "net/http_client.hpp"

namespace komono::api
{

namespace
{

std::string videoStreamPath(int videoId, const std::string& quality, const char* name, const std::string& sessionId)
{
    return "/api/streams/video/" + std::to_string(videoId) + "/" + quality + "/" + name + "?session_id=" + sessionId;
}

}  // namespace

KonomiTVClient::KonomiTVClient(std::string serverUrl)
    : serverUrl_(std::move(serverUrl))
    , http_(std::make_unique<net::HttpClient>())
{
}

KonomiTVClient::~KonomiTVClient() = default;

ApiResult<std::string> KonomiTVClient::get(const std::string& path)
{
    return toResult(http_->get(serverUrl_ + path));
}

ApiResult<std::string> KonomiTVClient::toResult(net::HttpResponse response)
{
    ApiResult<std::string> result;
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

ApiResult<RecordedProgramPage> KonomiTVClient::fetchVideos(int page)
{
    ApiResult<RecordedProgramPage> result;
    ApiResult<std::string> body = get("/api/videos?order=desc&page=" + std::to_string(page));
    if (!body)
    {
        result.error = body.error;
        return result;
    }

    std::string parseError;
    result.value = parseRecordedProgramPage(*body.value, parseError);
    if (!result.value)
        result.error = {ApiErrorKind::Parse, 0, parseError};
    return result;
}

ApiResult<std::string> KonomiTVClient::fetchVideoThumbnail(int videoId)
{
    return get("/api/videos/" + std::to_string(videoId) + "/thumbnail");
}

ApiResult<std::vector<VideoSegment>> KonomiTVClient::fetchVideoSegments(int videoId, const std::string& quality,
                                                                        const std::string& sessionId)
{
    ApiResult<std::vector<VideoSegment>> result;
    const std::string path      = videoStreamPath(videoId, quality, "playlist", sessionId);
    ApiResult<std::string> body = get(path);
    if (!body)
    {
        result.error = body.error;
        return result;
    }

    std::vector<VideoSegment> segments = parseHlsPlaylist(*body.value, serverUrl_ + path);
    if (segments.empty())
        result.error = {ApiErrorKind::Parse, 0, "no segments in the playlist"};
    else
        result.value = std::move(segments);
    return result;
}

ApiResult<std::string> KonomiTVClient::keepVideoAlive(int videoId, const std::string& quality,
                                                      const std::string& sessionId)
{
    return toResult(http_->put(serverUrl_ + videoStreamPath(videoId, quality, "keep-alive", sessionId)));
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
