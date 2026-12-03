#pragma once

#include <vector>

#include "api/channel.hpp"

namespace komono
{

// 一覧に出すチャンネルだけを残す。本家と同じく、チャンネルがある種別だけを残し、
// 今は放送していないサブチャンネルも出さない
std::vector<api::ChannelGroup> visibleGroups(const api::ChannelList& channels);

// 種別とチャンネルの並びが同じか (番組の中身は比べない)。同じなら、一覧の行を作り直さずに表示だけ差し替えられる
bool sameChannelLayout(const std::vector<api::ChannelGroup>& a, const std::vector<api::ChannelGroup>& b);

}  // namespace komono
