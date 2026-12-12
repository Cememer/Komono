#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "net/byte_stream.hpp"

namespace komono::net
{

class HttpStream;

// 数秒ごとに区切られた MPEG-TS (HLS のセグメント) を順に受信し、1 本につなげて読ませる。
// 読む側が追いついてから次のセグメントを要求する。1 つのセグメントはまとめてメモリに受けるので、
// 一時停止で読むのを止めても、サーバーとの接続を開いたままにしない
class SegmentStream : public ByteStream
{
  public:
    explicit SegmentStream(std::vector<std::string> urls);
    ~SegmentStream() override;

    int64_t read(char* buf, size_t size) override;
    void cancel() override;
    std::string error() const override;
    long httpStatus() const override;

  private:
    // 今のセグメントの受信。無ければ始める。打ち切られたか、最後まで読んだら nullptr
    std::shared_ptr<HttpStream> current();
    // やり直しの前に少し待つ。打ち切られたら false
    bool waitForRetry();

    const std::vector<std::string> urls_;

    // read() を呼ぶスレッドだけが使う
    bool received_ = false;  // 今のセグメントを 1 バイトでも受け取った
    bool retried_  = false;  // 今のセグメントをやり直した

    mutable std::mutex mutex_;
    std::condition_variable cond_;
    size_t index_   = 0;
    bool cancelled_ = false;
    bool failed_    = false;
    std::string error_;
    long httpStatus_ = 0;
    std::shared_ptr<HttpStream> stream_;
};

}  // namespace komono::net
