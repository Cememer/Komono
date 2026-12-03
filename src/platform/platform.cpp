#include "platform/platform.hpp"

#include <sys/stat.h>

#include <GLFW/glfw3.h>

namespace komono::platform
{

#ifdef __SWITCH__

const char* name()
{
    return "Switch";
}

std::string dataDir()
{
    return "sdmc:/switch/komono";
}

std::string caBundlePath()
{
    // ビルド時に Let's Encrypt のルート証明書を romfs にまとめている (cmake/KomonoCaCerts.cmake)
    return "romfs:/cacert.pem";
}

std::vector<std::pair<std::string, std::string>> mpvOptions()
{
    return {
        // nvtegra (NVDEC) でデコードし、フレームは CPU 側のメモリへ写してから GL で描く。
        // mpv の既定の対象コーデックには MPEG-2 が入らないため、original 画質用に加える
        {"hwdec", "nvtegra-copy"},
        {"hwdec-codecs", "h264,hevc,mpeg2video"},
        // GPU の負荷を抑える (スケーラーを bilinear にする、など)
        {"profile", "fast"},
    };
}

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

std::string caBundlePath()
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

void ensureDataDir()
{
    // 既にあれば失敗するだけなので、結果は見ない
    mkdir(dataDir().c_str(), 0755);
}

// Switch・PC とも Borealis は GLFW でウィンドウと GL コンテキストを作る
void* getGLProcAddress(const char* name)
{
    return reinterpret_cast<void*>(glfwGetProcAddress(name));
}

}  // namespace komono::platform
