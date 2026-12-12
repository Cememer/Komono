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

// 画質の映像の形式
enum class QualityFormat
{
    AVC,
    HEVC,
    Original,  // 放送そのままの無変換
};

// 画面に出す名前 ("AVC / H.264" など)
const char* qualityFormatName(QualityFormat format);
QualityFormat qualityFormat(const std::string& quality);

// 形式を除いた画質名。"1080p-hevc" なら "1080p"
std::string qualityBaseName(const std::string& quality);

// 同じ形式の画質のまとまり
struct QualityGroup
{
    QualityFormat format;
    std::vector<std::string> qualities;
};

// 画質を、並び順を保って形式ごとに分ける。画質が無い形式は入れない
std::vector<QualityGroup> groupQualities(const std::vector<std::string>& qualities);

}  // namespace komono::api
