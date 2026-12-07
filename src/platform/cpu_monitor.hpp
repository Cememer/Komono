#pragma once

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace komono::platform
{

// CPU のコアごとの使用率を 1 秒ごとに測る。
// 再生が重いとき、CPU (インターレース解除など) が足りないのか、描画が足りないのかを見分けるのに使う。
// 測れない機種 (今は PC 版) では usage() が空を返す。
class CpuMonitor
{
  public:
    CpuMonitor();
    ~CpuMonitor();

    CpuMonitor(const CpuMonitor&)            = delete;
    CpuMonitor& operator=(const CpuMonitor&) = delete;

    // 直近 1 秒の、コアごとの使用率 (0〜1)。アプリが使えるコアの順に並ぶ
    std::vector<double> usage() const;

  private:
    void run();

    mutable std::mutex mutex_;
    std::condition_variable wake_;
    bool stopping_ = false;
    std::vector<double> usage_;
    std::thread thread_;
};

}  // namespace komono::platform
