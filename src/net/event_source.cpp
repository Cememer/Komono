#include "net/event_source.hpp"

#include <borealis.hpp>

#include <chrono>

#include "net/http_stream.hpp"

namespace komono::net
{

namespace
{

// 接続が切れてから繋ぎ直すまでの間隔
constexpr std::chrono::seconds RECONNECT_DELAY{1};

}  // namespace

EventSource::EventSource(std::string url, Handler handler)
    : url_(std::move(url))
    , handler_(std::move(handler))
{
    thread_ = std::thread([this] { run(); });
}

EventSource::~EventSource()
{
    stop();
}

void EventSource::stop()
{
    {
        std::lock_guard lock(mutex_);
        stopped_ = true;
        if (stream_)
            stream_->cancel();
        cond_.notify_all();
    }
    if (thread_.joinable())
        thread_.join();
}

void EventSource::run()
{
    while (!stopped_)
    {
        if (!receive())
            return;

        std::unique_lock lock(mutex_);
        cond_.wait_for(lock, RECONNECT_DELAY, [this] { return stopped_.load(); });
    }
}

bool EventSource::receive()
{
    std::shared_ptr<HttpStream> stream;
    {
        std::lock_guard lock(mutex_);
        if (stopped_)
            return false;
        stream_ = stream = std::make_shared<HttpStream>(url_);
    }

    event_.clear();
    data_.clear();
    std::string line;
    bool afterCR = false;  // 直前の文字が CR だった
    char buf[4096];
    while (true)
    {
        const int64_t read = stream->read(buf, sizeof(buf));
        if (read <= 0)
        {
            if (read < 0 && !stopped_)
                brls::Logger::warning("events: {}: {}", url_, stream->error());
            break;
        }

        // 行は LF・CRLF・CR のどれかで終わる。CRLF の LF は、CR で区切った後なので読み飛ばす
        for (int64_t i = 0; i < read; i++)
        {
            const char c = buf[i];
            if (c == '\r' || (c == '\n' && !afterCR))
            {
                handleLine(line);
                line.clear();
            }
            else if (c != '\n')
            {
                line.push_back(c);
            }
            afterCR = (c == '\r');
        }
    }

    // 4xx (チャンネルや画質の指定が違う、など) は繋ぎ直しても同じなので、やめる
    const long status = stream->httpStatus();
    std::lock_guard lock(mutex_);
    stream_.reset();
    return status < 400 || status >= 500;
}

void EventSource::handleLine(const std::string& line)
{
    // 空行でイベントが 1 つ終わる
    if (line.empty())
    {
        if (!data_.empty())
        {
            data_.pop_back();  // 最後の data 行に付けた改行
            handler_(event_.empty() ? "message" : event_, data_);
        }
        event_.clear();
        data_.clear();
        return;
    }

    // ":" で始まる行はコメント (接続を保つための ping など)
    if (line[0] == ':')
        return;

    const size_t colon = line.find(':');
    const std::string field = line.substr(0, colon);
    std::string value       = colon == std::string::npos ? "" : line.substr(colon + 1);
    if (!value.empty() && value[0] == ' ')
        value.erase(0, 1);

    if (field == "event")
        event_ = value;
    else if (field == "data")
        data_ += value + "\n";
}

}  // namespace komono::net
