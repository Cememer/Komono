#include "platform/cpu_monitor.hpp"

#include <algorithm>
#include <chrono>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace komono::platform
{

#ifdef __SWITCH__

namespace
{

constexpr auto SAMPLE_INTERVAL = std::chrono::seconds(1);

// 1 つのコアの、ある時点でのアイドル時間と時刻 (どちらもシステムティック)
struct CoreSample
{
    u64 idleTicks   = 0;
    u64 systemTicks = 0;
    bool valid      = false;
};

// 今のスレッドを core に移してから、そのコアのアイドル時間を読む。
// カーネルはアイドル時間を、呼んだスレッドがいるコアの分しか返さないため
CoreSample sampleCore(int core)
{
    CoreSample sample;
    if (R_FAILED(svcSetThreadCoreMask(CUR_THREAD_HANDLE, core, 1u << core)))
        return sample;
    // 移るのはスケジューラーが次に動いたとき。数回譲っても移れなければ、この回は諦める
    for (int i = 0; i < 4 && svcGetCurrentProcessorNumber() != static_cast<u32>(core); ++i)
        svcSleepThread(0);
    if (svcGetCurrentProcessorNumber() != static_cast<u32>(core))
        return sample;

    sample.valid = R_SUCCEEDED(svcGetInfo(&sample.idleTicks, InfoType_IdleTickCount, INVALID_HANDLE, -1));
    sample.systemTicks = armGetSystemTick();
    return sample;
}

std::vector<int> availableCores()
{
    u64 mask = 0;
    if (R_FAILED(svcGetInfo(&mask, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0)))
        return {};
    std::vector<int> cores;
    for (int core = 0; core < 64; ++core)
    {
        if (mask & (1ull << core))
            cores.push_back(core);
    }
    return cores;
}

}  // namespace

CpuMonitor::CpuMonitor()
{
    thread_ = std::thread([this] { run(); });
}

CpuMonitor::~CpuMonitor()
{
    {
        std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    wake_.notify_all();
    // libnx ではスレッドを detach できないので、必ず join する
    thread_.join();
}

void CpuMonitor::run()
{
    const std::vector<int> cores = availableCores();
    std::vector<CoreSample> previous(cores.size());

    std::unique_lock lock(mutex_);
    while (!stopping_)
    {
        lock.unlock();
        std::vector<double> usage(cores.size(), -1.0);
        for (size_t i = 0; i < cores.size(); ++i)
        {
            const CoreSample current = sampleCore(cores[i]);
            const CoreSample& last   = previous[i];
            if (current.valid && last.valid && current.systemTicks > last.systemTicks)
            {
                const double idle = static_cast<double>(current.idleTicks - last.idleTicks) /
                                    static_cast<double>(current.systemTicks - last.systemTicks);
                usage[i] = std::clamp(1.0 - idle, 0.0, 1.0);
            }
            previous[i] = current;
        }
        lock.lock();

        usage_ = std::move(usage);
        wake_.wait_for(lock, SAMPLE_INTERVAL, [this] { return stopping_; });
    }
}

#else

// PC 版は開発用なので測らない
CpuMonitor::CpuMonitor()  = default;
CpuMonitor::~CpuMonitor() = default;

void CpuMonitor::run() {}

#endif

std::vector<double> CpuMonitor::usage() const
{
    std::lock_guard lock(mutex_);
    return usage_;
}

}  // namespace komono::platform
