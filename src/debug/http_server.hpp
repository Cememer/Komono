#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>

namespace komono::debug
{

struct HttpRequest
{
    std::string method;
    std::string path;
    std::map<std::string, std::string> query;    // URL デコード済み
    std::map<std::string, std::string> headers;  // 名前は小文字

    // 無ければ fallback を返す
    std::string param(const std::string& name, const std::string& fallback = {}) const;
};

struct HttpResponse
{
    int status              = 200;
    std::string contentType = "application/json";
    std::string body;
};

// デバッグ用の小さな HTTP サーバー。専用のスレッドで、リクエストを 1 つずつ処理する。
// 対応するのは本文のないリクエストだけで、応答ごとに接続を閉じる。
//
// Switch の bsd サービスは、待っている呼び出しごとにセッションを 1 つ占有し、アプレットモードでは 2 つしかない。
// 受信 (libcurl) の分を塞がないように、ソケットはすべてノンブロッキングで使い、待つときはスリープする。
class HttpServer
{
  public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    // handler はサーバーのスレッドから呼ばれる
    HttpServer(uint16_t port, Handler handler);
    ~HttpServer();

    HttpServer(const HttpServer&)            = delete;
    HttpServer& operator=(const HttpServer&) = delete;

    bool stopping() const { return stopping_; }

  private:
    using Deadline = std::chrono::steady_clock::time_point;

    void run();
    int openListener() const;
    void serve(int socket);
    bool receiveHeader(int socket, std::string& header);
    void sendAll(int socket, const std::string& data);

    // 止めるよう頼まれるか、時間が過ぎるまで待つ
    void sleepFor(std::chrono::milliseconds duration);
    bool expired(Deadline deadline) const;

    const uint16_t port_;
    const Handler handler_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::atomic<bool> stopping_{false};
    std::thread thread_;
};

}  // namespace komono::debug
