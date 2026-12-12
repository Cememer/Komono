#pragma once

#include <cstdint>
#include <deque>
#include <mutex>
#include <string>

namespace komono::debug
{

// Borealis のログの直近の行を覚えておく。PC につながずに動かしたときのログを、後から読むために使う
class LogBuffer
{
  public:
    // 最初に呼んだときからログを溜める。ほかのスレッドがログを出す前に 1 回呼んでおく
    static LogBuffer& shared();

    // since より後の行を、1 行ずつ "番号 時刻 レベル 本文" の形で返す
    std::string textSince(uint64_t since) const;

  private:
    struct Line
    {
        uint64_t number;
        std::string text;
    };

    static constexpr size_t MAX_LINES = 2000;

    void add(std::string text);

    mutable std::mutex mutex_;
    std::deque<Line> lines_;
    uint64_t lastNumber_ = 0;
};

}  // namespace komono::debug
