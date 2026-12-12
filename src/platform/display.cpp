#include "platform/display.hpp"

#include <cstdio>
#include <cstdlib>

#include <borealis/core/logger.hpp>

#ifdef __SWITCH2__
#include <switch.h>
#endif

namespace komono::platform
{

#ifdef __SWITCH2__

void configureDisplay()
{
    const char* vrr = std::getenv("KOMONO_VRR");
    // 画面の更新に合わせて描く (手持ちの 120Hz の画面では 120fps、60Hz の TV では 60fps)。
    // 既定 (1/60 秒ごと) のままだと、30fps の映像で新しいフレームを描くたびに mpv の描画が GPU を
    // 20〜60ms 待って止まり、UI のフレームが遅れて映像がカクつく
    unsigned at120 = 120, at60 = 60;
    if (const char* value = std::getenv("KOMONO_FPS"))
        std::sscanf(value, "%u,%u", &at120, &at60);
    setFrameRates(at120, at60, !vrr || std::atoi(vrr) != 0);
}

bool setFrameRates(unsigned at120Hz, unsigned at60Hz, bool vrr)
{
    const Result rc = nwindowSetFrameRates(nwindowGetDefault(), at120Hz, at60Hz, vrr);
    brls::Logger::info("display: frame rates {} / {}, VRR {} (rc=0x{:x}), present interval {}", at120Hz, at60Hz,
                       vrr ? "on" : "off", rc, presentIntervalText());
    return R_SUCCEEDED(rc);
}

std::string presentIntervalText()
{
    u16 numerator = 0, denominator = 0;
    if (R_FAILED(nwindowGetPresentInterval(nwindowGetDefault(), &numerator, &denominator)) || denominator == 0)
        return {};
    return std::to_string(numerator) + "/" + std::to_string(denominator);
}

#else

void configureDisplay() {}

bool setFrameRates(unsigned /*at120Hz*/, unsigned /*at60Hz*/, bool /*vrr*/)
{
    return false;
}

std::string presentIntervalText()
{
    return {};
}

#endif

}  // namespace komono::platform
