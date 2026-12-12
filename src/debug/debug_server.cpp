#include "debug/debug_server.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>

#include <borealis.hpp>

#include "debug/routes.hpp"
#include "platform/display.hpp"
#include "platform/platform.hpp"

namespace komono::debug
{

namespace
{

constexpr auto MAIN_THREAD_TIMEOUT = std::chrono::seconds(5);

HttpResponse getStatus(const HttpRequest&)
{
    return jsonResponse({
        {"version", KOMONO_VERSION},
        {"platform", platform::name()},
        {"window", {brls::Application::windowWidth, brls::Application::windowHeight}},
        {"present_interval", platform::presentIntervalText()},
    });
}

HttpResponse setDisplay(const HttpRequest& request)
{
    unsigned at120 = 0, at60 = 0;
    if (std::sscanf(request.param("fps").c_str(), "%u,%u", &at120, &at60) != 2)
        return errorResponse(400, "fps=<at 120Hz>,<at 60Hz> is required");
    if (!platform::setFrameRates(at120, at60, request.param("vrr", "1") != "0"))
        return errorResponse(400, "failed to set the frame rates");
    return getStatus(request);
}

// メインスレッドで処理して、終わるまで待つ。画面や mpv はメインスレッドからしか触れないため
HttpResponse dispatchOnMainThread(const HttpRequest& request)
{
    struct Result
    {
        std::mutex mutex;
        std::condition_variable ready;
        bool done = false;
        HttpResponse response;
    };
    // 待つのを諦めた後に処理されることもあるので、共有して持つ
    auto result = std::make_shared<Result>();
    brls::sync([result, request] {
        HttpResponse response;
        try
        {
            response = dispatch(request);
        }
        catch (const std::exception& e)
        {
            response = errorResponse(500, e.what());
        }
        std::lock_guard<std::mutex> lock(result->mutex);
        result->response = std::move(response);
        result->done     = true;
        result->ready.notify_all();
    });

    std::unique_lock<std::mutex> lock(result->mutex);
    if (!result->ready.wait_for(lock, MAIN_THREAD_TIMEOUT, [&] { return result->done; }))
        return errorResponse(503, "the main thread did not respond");
    return result->response;
}

}  // namespace

std::unique_ptr<DebugServer> DebugServer::createFromEnv()
{
    const char* value = std::getenv("KOMONO_DEBUG_PORT");
    if (!value)
        return nullptr;
    const int port = std::atoi(value);
    if (port <= 0 || port > 65535)
    {
        brls::Logger::warning("debug: invalid KOMONO_DEBUG_PORT: {}", value);
        return nullptr;
    }
    return std::make_unique<DebugServer>(static_cast<uint16_t>(port));
}

DebugServer::DebugServer(uint16_t port)
    : port_(port)
    , log_(LogBuffer::start())
    , server_(port, [this](const HttpRequest& request) { return handle(request); })
{
    // 受け口の登録は、メインループが回り始めてから (dispatchOnMainThread) しか読まれない
    addRoute("GET", "/status", getStatus);
    addRoute("POST", "/display", setDisplay);
}

HttpResponse DebugServer::handle(const HttpRequest& request)
{
    // Web ページから勝手に操作されないように、ブラウザーが別のサイトへは付けられないヘッダーを求める
    if (request.method != "GET" && request.headers.count("x-komono-debug") == 0)
        return errorResponse(403, "X-Komono-Debug header is required");

    // ログはメインスレッドが止まっていても読めるように、ここで返す
    if (request.path == "/log")
    {
        if (request.method == "POST")
            brls::Logger::setLogLevel(request.param("level") == "debug" ? brls::LogLevel::LOG_DEBUG
                                                                        : brls::LogLevel::LOG_INFO);
        return {200, "text/plain", log_.textSince(std::strtoull(request.param("since", "0").c_str(), nullptr, 10))};
    }
    return dispatchOnMainThread(request);
}

}  // namespace komono::debug
