#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace komono
{

// 1 画素 4 バイト (RGBA) の画像
struct RgbaImage
{
    int width  = 0;
    int height = 0;
    std::vector<uint8_t> pixels;
};

// WebP をデコードする。maxWidth x maxHeight より大きければ、縦横比を保って収まる大きさに縮める。
// 読めなければ std::nullopt。時間がかかるので、UI のスレッド以外から呼ぶ
std::optional<RgbaImage> decodeWebp(const std::string& data, int maxWidth, int maxHeight);

}  // namespace komono
