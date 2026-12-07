#include "player/curl_stream_protocol.hpp"

#include <mpv/client.h>
#include <mpv/stream_cb.h>

#include <borealis.hpp>

#include <memory>
#include <utility>

#include "net/http_stream.hpp"

namespace komono
{

namespace
{

constexpr const char* PROTOCOL = "komono";
constexpr const char* PREFIX   = "komono://";

bool startsWith(const std::string& text, const char* prefix)
{
    return text.rfind(prefix, 0) == 0;
}

// mpv の 1 つのストリームに対応する
struct Stream
{
    std::unique_ptr<net::HttpStream> http;
    StreamErrorSink* sink = nullptr;
    bool failed           = false;  // mpv は失敗した後も読み直すので、理由は 1 回だけ残す
};

// 以下は mpv の読み込みスレッドから呼ばれる

int64_t readStream(void* cookie, char* buf, uint64_t nbytes)
{
    auto* stream       = static_cast<Stream*>(cookie);
    const int64_t read = stream->http->read(buf, static_cast<size_t>(nbytes));
    if (read < 0 && !stream->failed)
    {
        stream->failed           = true;
        const std::string error  = stream->http->error();
        const long status        = stream->http->httpStatus();
        brls::Logger::info("stream: stopped reading {}: {}", stream->http->url(), error);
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
    static_cast<Stream*>(cookie)->http->cancel();
}

int openStream(void* userData, char* uri, mpv_stream_cb_info* info)
{
    const std::string url = std::string(uri).substr(std::char_traits<char>::length(PREFIX));
    if (!startsWith(url, "http://") && !startsWith(url, "https://"))
        return MPV_ERROR_LOADING_FAILED;

    // 接続はここでは待たず、別のスレッドで始める。失敗は最初の read() で分かる
    auto* stream = new Stream{std::make_unique<net::HttpStream>(url), static_cast<StreamErrorSink*>(userData)};
    info->cookie    = stream;
    info->read_fn   = readStream;
    info->seek_fn   = nullptr;  // ライブ配信なのでシークしない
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

bool registerCurlStreamProtocol(mpv_handle* mpv, StreamErrorSink* sink)
{
    const int result = mpv_stream_cb_add_ro(mpv, PROTOCOL, sink, openStream);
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
