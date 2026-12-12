#pragma once

#include <string>
#include <vector>

namespace komono::api
{

// 設定の既定の画質
constexpr const char* DEFAULT_QUALITY = "1080p";

// ライブ配信で選べる画質。KonomiTV の画質名で、高い順に並べる。
// H.264 版の後に HEVC 版 (-hevc) を並べ、最後に無変換の original を置く
const std::vector<std::string>& liveQualities();

bool isLiveQuality(const std::string& quality);

// 録画の配信 (HLS) で選べる画質。liveQualities() から、録画では使えない original を除いたもの
const std::vector<std::string>& videoQualities();

bool isVideoQuality(const std::string& quality);

}  // namespace komono::api
