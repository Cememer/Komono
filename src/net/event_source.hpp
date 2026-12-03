#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace komono::net
{

class HttpStream;

// Server-Sent Events (text/event-stream) を受け取る。
// 受信は専用のスレッドで行い、接続が切れたら少し待って繋ぎ直す。止めるには stop() するか破棄する。
class EventSource
{
  public:
    // イベントを 1 つ受け取るたびに、受信のスレッドから呼ばれる。event は "event:" の値 (無ければ "message")
    using Handler = std::function<void(const std::string& event, const std::string& data)>;

    EventSource(std::string url, Handler handler);
    ~EventSource();

    EventSource(const EventSource&)            = delete;
    EventSource& operator=(const EventSource&) = delete;

    // 受信を止める。受信のスレッドが終わるまで待つので、Handler の中からは呼ばない
    void stop();

  private:
    void run();
    // 1 回接続し、切れるまで読む。繋ぎ直しても意味が無い (4xx が返った) ときは false
    bool receive();
    void handleLine(const std::string& line);

    const std::string url_;
    const Handler handler_;

    // 組み立て中のイベント
    std::string event_;
    std::string data_;

    std::mutex mutex_;
    std::condition_variable cond_;
    std::shared_ptr<HttpStream> stream_;  // 接続中のストリーム。stop() で打ち切る
    std::atomic<bool> stopped_{false};
    std::thread thread_;
};

}  // namespace komono::net
