#pragma once

#include <string>
#include <vector>

#include "api/video.hpp"

namespace komono::api
{

// KonomiTV が返す録画の HLS のプレイリスト (M3U8) を読み、セグメントを順に返す。
// 相対 URL は playlistUrl をもとに絶対 URL に直す。セグメントが無ければ空を返す
std::vector<VideoSegment> parseHlsPlaylist(const std::string& text, const std::string& playlistUrl);

}  // namespace komono::api
