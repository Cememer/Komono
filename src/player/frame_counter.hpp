#pragma once

#include <chrono>

namespace komono
{

// 描画の回数を数える。MpvPlayer::render() は UI の 1 フレームに 1 回呼ばれるので、
// 呼ばれた回数から UI のフレームレートを、mpv が新しいフレームを描いた回数から実際に出た映像のフレームレートを出す。
// 呼ばれる間隔が空いた回数 (UI の描画が vsync に間に合わなかった回数) も数える。
class FrameCounter
{
  public:
    struct Rates
    {
        double uiFps    = 0;  // UI のフレームレート
        double drawnFps = 0;  // mpv が実際に描いた映像のフレームレート
        long long late  = 0;  // 間隔が LATE_INTERVAL を超えた回数
    };

    // render() が呼ばれるたびに呼ぶ。drew は mpv が新しいフレームを描いたか
    void onRender(bool drew)
    {
        const auto now = Clock::now();
        if (hasLastCall_ && now - lastCall_ > LATE_INTERVAL)
            ++late_;
        lastCall_    = now;
        hasLastCall_ = true;
        ++calls_;
        if (drew)
            ++drawn_;
    }

    // 前回 take() を呼んでからの値を返し、数え直す
    Rates take()
    {
        const auto now       = Clock::now();
        const double seconds = std::chrono::duration<double>(now - windowStart_).count();
        Rates rates;
        if (seconds > 0)
        {
            rates.uiFps    = calls_ / seconds;
            rates.drawnFps = drawn_ / seconds;
        }
        rates.late = late_;

        // 間隔は区切りをまたいで測るので、lastCall_ は残す
        windowStart_ = now;
        calls_ = 0;
        drawn_ = 0;
        late_  = 0;
        return rates;
    }

  private:
    using Clock = std::chrono::steady_clock;

    // 60Hz の 1 フレーム (16.7ms) の 1.5 倍。これを超えたら vsync を 1 回逃している
    static constexpr auto LATE_INTERVAL = std::chrono::microseconds(25000);

    Clock::time_point windowStart_ = Clock::now();
    Clock::time_point lastCall_;
    bool hasLastCall_ = false;
    long long calls_ = 0;
    long long drawn_ = 0;
    long long late_  = 0;
};

}  // namespace komono
