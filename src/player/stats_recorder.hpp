#pragma once

#include <chrono>
#include <cstdio>
#include <string>

#include "player/player_stats.hpp"

namespace komono
{

// 再生の統計情報を CSV に追記する。
// 無線 LAN で受信が間に合っているか、PC につながずに後から確かめるために使う。
class StatsRecorder
{
  public:
    explicit StatsRecorder(const std::string& path);
    ~StatsRecorder();

    StatsRecorder(const StatsRecorder&)            = delete;
    StatsRecorder& operator=(const StatsRecorder&) = delete;

    // 再生する URL の区切りを書く
    void begin(const std::string& url);
    void record(const PlayerStats& stats);

  private:
    std::FILE* file_ = nullptr;
    std::chrono::steady_clock::time_point start_;
};

}  // namespace komono
