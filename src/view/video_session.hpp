#pragma once

#include <borealis.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "api/konomitv_client.hpp"
#include "view/alive_token.hpp"

namespace komono
{

// 録画を 1 つの画質で見るあいだの、サーバーとのセッション。
// プレイリスト (セグメントの並び) を取得し、サーバーがセッションを破棄しないよう keep-alive を送り続ける。
// 画質を変えるときは新しく作り直す。UI のスレッドから使う
class VideoSession
{
  public:
    // 開き終わったときに UI のスレッドから呼ばれる。失敗したら error に理由が入る
    using OpenHandler = std::function<void(const api::ApiError* error)>;

    VideoSession(std::string serverUrl, int videoId, std::string quality);
    ~VideoSession();

    VideoSession(const VideoSession&)            = delete;
    VideoSession& operator=(const VideoSession&) = delete;

    void open(OpenHandler handler);

    // 以下は開き終わってから使う

    bool isOpen() const
    {
        return !segments_.empty();
    }

    // 録画の長さ (秒)
    double duration() const;

    // seconds の位置を含むセグメントの番号。範囲の外なら最初か最後にする
    size_t segmentAt(double seconds) const;
    double segmentStart(size_t index) const;
    // index から最後までのセグメントの URL
    std::vector<std::string> urlsFrom(size_t index) const;

  private:
    struct KeepAlive;

    void sendKeepAlive();

    const std::string serverUrl_;
    const int videoId_;
    const std::string quality_;
    const std::string sessionId_;

    std::vector<api::VideoSegment> segments_;
    std::shared_ptr<KeepAlive> keepAlive_;
    brls::RepeatingTimer keepAliveTimer_;
    AliveToken aliveToken_;
};

}  // namespace komono
