#include "player/curl_stream_protocol.hpp"

#include <mpv/client.h>
#include <mpv/stream_cb.h>

#include <borealis.hpp>

#include <memory>
#include <utility>

#include "net/http_stream.hpp"
#include "net/segment_stream.hpp"

namespace komono
{

namespace
{

constexpr const char* PROTOCOL = "komono";
constexpr const char* PREFIX   = "komono://";
// SegmentLists に預けた並びの URL は、PREFIX の後がこれで始まる
constexpr const char* SEGMENTS = "segments/";

bool startsWith(const std::string& text, const char* prefix)
{
    return text.rfind(prefix, 0) == 0;
}

// mpv の 1 つのストリームに対応する
struct Stream
{
    std::unique_ptr<net::ByteStream> source;
    std::string name;  // ログ用
    StreamErrorSink* sink = nullptr;
    bool failed           = false;  // mpv は失敗した後も読み直すので、理由は 1 回だけ残す
};

// 以下は mpv の読み込みスレッドから呼ばれる

int64_t readStream(void* cookie, char* buf, uint64_t nbytes)
{
    auto* stream       = static_cast<Stream*>(cookie);
    const int64_t read = stream->source->read(buf, static_cast<size_t>(nbytes));
    if (read < 0 && !stream->failed)
    {
        stream->failed           = true;
        const std::string error  = stream->source->error();
        const long status        = stream->source->httpStatus();
        brls::Logger::info("stream: stopped reading {}: {}", stream->name, error);
        if (error != "cancelled")
            stream->sink->set(status >= 400 ? "HTTP " + std::to_string(status) : error);
    }
    return read;
}

void closeStream(void* cookie)
{
    delete static_cast<Stream*>(cookie);
}

// mpv が読み込みを止めるとき (stop や別の URL の loadfile) に、別のスレッドから呼ばれる
void cancelStream(void* cookie)
{
    static_cast<Stream*>(cookie)->source->cancel();
}

int openStream(void* userData, char* uri, mpv_stream_cb_info* info)
{
    auto* context         = static_cast<StreamContext*>(userData);
    const std::string url = std::string(uri).substr(std::char_traits<char>::length(PREFIX));

    // 接続はここでは待たない。失敗は最初の read() で分かる
    std::unique_ptr<net::ByteStream> source;
    if (startsWith(url, SEGMENTS))
    {
        std::vector<std::string> urls = context->segments.take(url);
        if (urls.empty())
            return MPV_ERROR_LOADING_FAILED;
        source = std::make_unique<net::SegmentStream>(std::move(urls));
    }
    else if (startsWith(url, "http://") || startsWith(url, "https://"))
    {
        source = std::make_unique<net::HttpStream>(url);
    }
    else
    {
        return MPV_ERROR_LOADING_FAILED;
    }

    auto* stream    = new Stream{std::move(source), url, &context->errors};
    info->cookie    = stream;
    info->read_fn   = readStream;
    info->seek_fn   = nullptr;  // 前から順にしか読めない。シークは先読みした範囲か、読み込み直しで行う
    info->size_fn   = nullptr;
    info->close_fn  = closeStream;
    info->cancel_fn = cancelStream;
    return 0;
}

}  // namespace

void StreamErrorSink::set(std::string error)
{
    std::lock_guard lock(mutex_);
    error_ = std::move(error);
}

std::string StreamErrorSink::take()
{
    std::lock_guard lock(mutex_);
    return std::exchange(error_, {});
}

std::string SegmentLists::add(std::vector<std::string> urls)
{
    std::lock_guard lock(mutex_);
    const std::string id = SEGMENTS + std::to_string(++lastId_);
    lists_[id]           = std::move(urls);
    return PREFIX + id;
}

std::vector<std::string> SegmentLists::take(const std::string& id)
{
    std::lock_guard lock(mutex_);
    const auto it = lists_.find(id);
    if (it == lists_.end())
        return {};
    std::vector<std::string> urls = std::move(it->second);
    lists_.erase(it);
    return urls;
}

bool registerCurlStreamProtocol(mpv_handle* mpv, StreamContext* context)
{
    const int result = mpv_stream_cb_add_ro(mpv, PROTOCOL, context, openStream);
    if (result < 0)
    {
        brls::Logger::error("Failed to register {}:// stream: {}", PROTOCOL, mpv_error_string(result));
        return false;
    }
    return true;
}

std::string toCurlStreamUrl(const std::string& url)
{
    if (startsWith(url, "http://") || startsWith(url, "https://"))
        return PREFIX + url;
    return url;
}

}  // namespace komono
