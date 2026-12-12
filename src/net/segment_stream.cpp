#include "net/segment_stream.hpp"

#include <borealis/core/logger.hpp>

#include <chrono>

#include "net/http_stream.hpp"

namespace komono::net
{

namespace
{

// 1080p-60fps の 1 セグメント (約 6 秒、最大で 10 MB ほど) が丸ごと入る大きさ
constexpr size_t SEGMENT_BUFFER_BYTES = 16 * 1024 * 1024;
// サーバーは、要求されたセグメントのエンコードが終わるまで応答を返さない
constexpr long SEGMENT_STALL_TIMEOUT_SEC = 60;
constexpr std::chrono::seconds RETRY_DELAY{1};

}  // namespace

SegmentStream::SegmentStream(std::vector<std::string> urls)
    : urls_(std::move(urls))
{
}

SegmentStream::~SegmentStream() = default;

std::shared_ptr<HttpStream> SegmentStream::current()
{
    std::lock_guard lock(mutex_);
    if (cancelled_ || index_ >= urls_.size())
        return nullptr;
    if (!stream_)
    {
        HttpStream::Options options;
        options.bufferBytes     = SEGMENT_BUFFER_BYTES;
        options.stallTimeoutSec = SEGMENT_STALL_TIMEOUT_SEC;
        stream_                 = std::make_shared<HttpStream>(urls_[index_], options);
        received_               = false;
    }
    return stream_;
}

bool SegmentStream::waitForRetry()
{
    std::unique_lock lock(mutex_);
    stream_.reset();
    return !cond_.wait_for(lock, RETRY_DELAY, [this] { return cancelled_; });
}

int64_t SegmentStream::read(char* buf, size_t size)
{
    while (true)
    {
        const std::shared_ptr<HttpStream> stream = current();
        if (!stream)
        {
            std::lock_guard lock(mutex_);
            return cancelled_ ? -1 : 0;
        }
        if (failed_)
            return -1;

        const int64_t read = stream->read(buf, size);
        if (read > 0)
        {
            received_ = true;
            return read;
        }

        if (read == 0)
        {
            // 次のセグメントに移る
            std::lock_guard lock(mutex_);
            stream_.reset();
            index_++;
            retried_ = false;
            continue;
        }

        // 途中まで渡したセグメントは、やり直すとデータが重なるので諦める
        const std::string error = stream->error();
        if (!received_ && !retried_)
        {
            retried_ = true;
            if (!waitForRetry())
                return -1;
            brls::Logger::warning("segments: retrying {}: {}", stream->url(), error);
            continue;
        }

        std::lock_guard lock(mutex_);
        failed_     = true;
        error_      = error;
        httpStatus_ = stream->httpStatus();
        return -1;
    }
}

void SegmentStream::cancel()
{
    std::lock_guard lock(mutex_);
    cancelled_ = true;
    if (stream_)
        stream_->cancel();
    cond_.notify_all();
}

std::string SegmentStream::error() const
{
    std::lock_guard lock(mutex_);
    return cancelled_ ? "cancelled" : error_;
}

long SegmentStream::httpStatus() const
{
    std::lock_guard lock(mutex_);
    return httpStatus_;
}

}  // namespace komono::net
