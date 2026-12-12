#include "view/video_session.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <random>

namespace komono
{

namespace
{

// サーバーは 10 秒要求が無いとセッションを破棄する。ブラウザ版と同じ間隔で送る
constexpr brls::Time KEEP_ALIVE_INTERVAL_MS = 5000;

std::string makeSessionId()
{
    std::random_device random;
    const auto now = static_cast<long long>(std::chrono::system_clock::now().time_since_epoch().count());
    return fmt::format("komono-{:x}-{:08x}", now, static_cast<unsigned int>(random()));
}

}  // namespace

// 送信のスレッドと共有する。接続を使い回すため、クライアントを持ち続ける
struct VideoSession::KeepAlive
{
    explicit KeepAlive(std::string serverUrl)
        : client(std::move(serverUrl))
    {
    }

    api::KonomiTVClient client;
    std::atomic<bool> sending{false};
};

VideoSession::VideoSession(std::string serverUrl, int videoId, std::string quality)
    : serverUrl_(std::move(serverUrl))
    , videoId_(videoId)
    , quality_(std::move(quality))
    , sessionId_(makeSessionId())
    , keepAlive_(std::make_shared<KeepAlive>(serverUrl_))
{
    keepAliveTimer_.setCallback([this] { sendKeepAlive(); });
}

VideoSession::~VideoSession()
{
    keepAliveTimer_.stop();
}

void VideoSession::open(OpenHandler handler)
{
    auto alive = aliveToken_.watch();
    brls::async(
        [this, alive, handler = std::move(handler), serverUrl = serverUrl_, videoId = videoId_, quality = quality_,
         sessionId = sessionId_] {
            api::KonomiTVClient client(serverUrl);
            api::ApiResult<std::vector<api::VideoSegment>> result =
                client.fetchVideoSegments(videoId, quality, sessionId);

            brls::sync([this, alive, handler, result] {
                if (!*alive)
                    return;
                if (!result)
                {
                    handler(&result.error);
                    return;
                }
                segments_ = *result.value;
                keepAliveTimer_.start(KEEP_ALIVE_INTERVAL_MS);
                handler(nullptr);
            });
        },
        true);
}

void VideoSession::sendKeepAlive()
{
    // 前の送信が終わっていなければ、今回は送らない
    if (keepAlive_->sending.exchange(true))
        return;
    brls::async(
        [keepAlive = keepAlive_, videoId = videoId_, quality = quality_, sessionId = sessionId_] {
            const api::ApiResult<std::string> result = keepAlive->client.keepVideoAlive(videoId, quality, sessionId);
            if (!result)
                brls::Logger::warning("video: keep-alive failed: {}", result.error.detail);
            keepAlive->sending = false;
        },
        true);
}

double VideoSession::duration() const
{
    return segments_.empty() ? 0 : segments_.back().start + segments_.back().duration;
}

size_t VideoSession::segmentAt(double seconds) const
{
    const auto it = std::upper_bound(segments_.begin(), segments_.end(), seconds,
                                     [](double s, const api::VideoSegment& segment) { return s < segment.start; });
    return it == segments_.begin() ? 0 : static_cast<size_t>(it - segments_.begin()) - 1;
}

double VideoSession::segmentStart(size_t index) const
{
    return index < segments_.size() ? segments_[index].start : 0;
}

std::vector<std::string> VideoSession::urlsFrom(size_t index) const
{
    std::vector<std::string> urls;
    for (size_t i = index; i < segments_.size(); i++)
        urls.push_back(segments_[i].url);
    return urls;
}

}  // namespace komono
