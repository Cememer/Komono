#include "platform/platform.hpp"

#include <sys/stat.h>

#ifdef __SWITCH2__
#include <switch.h>
#endif

#if defined(__SDL3__)
#include <SDL3/SDL_video.h>
#else
#include <GLFW/glfw3.h>
#endif

namespace komono::platform
{

#ifdef __SWITCH__

const char* name()
{
#ifdef __SWITCH2__
    return "Switch 2";
#else
    return "Switch";
#endif
}

std::string dataDir()
{
    return "sdmc:/switch/komono";
}

std::string caCertsDir()
{
    // ビルド時に Let's Encrypt のルート証明書を romfs に置いている (cmake/KomonoCaCerts.cmake)
    return "romfs:/cacerts";
}

#ifdef __SWITCH2__

namespace
{

// このアプリが使えるコアの数
int usableCoreCount()
{
    u64 mask = 0;
    if (R_FAILED(svcGetInfo(&mask, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0)) || mask == 0)
        return 3;
    return __builtin_popcountll(mask);
}

}  // namespace

std::vector<std::pair<std::string, std::string>> mpvOptions()
{
    return {
        // Switch 2 では nvtegra (Switch 1 の NVDEC) を使えない。H.264 は本体のデコードサービスを使う
        // FFmpeg のデコーダー (ouncebrew の h264_viddec) でデコードする。出力は CPU 側のフレームなので、
        // mpv からはソフトウェアのデコーダーと同じに見える。HEVC と MPEG-2 はサービスが受け付けないので、
        // ソフトウェアでデコードする (vd に挙げたデコーダーが使えなければ、ほかのデコーダーに戻る)
        {"hwdec", "no"},
        {"vd", "h264_viddec"},
        // デコードは別のスレッドで先に進めておく (Switch 1 と同じ理由)
        // Switch 向けの FFmpeg はコア数を数えられず、mpv の自動 (0) では 1 コア分しか使わない。
        // 使えるコアの数だけ、フレーム単位で並べてデコードする
        {"vd-lavc-threads", std::to_string(usableCoreCount())},
        {"vd-queue-enable", "yes"},
        {"vd-queue-max-samples", "8"},
        {"profile", "fast"},
    };
}

#else

std::vector<std::pair<std::string, std::string>> mpvOptions()
{
    return {
        // nvtegra (NVDEC) でデコードし、フレームは CPU 側のメモリへ写してから GL で描く。
        // mpv の既定の対象コーデックには MPEG-2 が入らないため、original 画質用に加える
        {"hwdec", "nvtegra-copy"},
        {"hwdec-codecs", "h264,hevc,mpeg2video"},
        // デコード (NVDEC の完了待ちと CPU 側への写し) を別のスレッドで先に進めておく。
        // 既定ではインターレース解除 (bwdif) と同じスレッドで順に動くため、1920x1080 の
        // 60fps 出力では 1 フレームの持ち時間 (16.7ms) に収まらずに落ちることがあった。
        // 写したフレームは 1 枚 約 3MB なので、8 枚までにする
        {"vd-queue-enable", "yes"},
        {"vd-queue-max-samples", "8"},
        // GPU の負荷を抑える (スケーラーを bilinear にする、など)
        {"profile", "fast"},
    };
}

#endif  // __SWITCH2__

#else

const char* name()
{
    return "Desktop";
}

std::string dataDir()
{
    // PC 版は開発用なので、作業ディレクトリ(ビルドディレクトリ)に置く
    return ".";
}

std::string caCertsDir()
{
    return {};
}

std::vector<std::pair<std::string, std::string>> mpvOptions()
{
    return {
        {"hwdec", "auto-safe"},
    };
}

#endif

bool needsGpuSyncBeforeVideo()
{
#ifdef __SWITCH2__
    return true;
#else
    return false;
#endif
}

void ensureDataDir()
{
    // 既にあれば失敗するだけなので、結果は見ない
    mkdir(dataDir().c_str(), 0755);
}

// Borealis がウィンドウと GL コンテキストを作るライブラリから取る
// (PC と Switch 1 は GLFW、Switch 2 は SDL3)
void* getGLProcAddress(const char* name)
{
#if defined(__SDL3__)
    return reinterpret_cast<void*>(SDL_GL_GetProcAddress(name));
#else
    return reinterpret_cast<void*>(glfwGetProcAddress(name));
#endif
}

}  // namespace komono::platform
