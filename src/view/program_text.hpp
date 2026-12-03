#pragma once

#include <string>

#include "api/channel.hpp"

namespace komono
{

// チャンネル一覧とプレイヤーで共通の、チャンネルと番組の表示の文字列

// "Ch.011 局名"
std::string channelTitle(const api::Channel& channel);

// 放送時間。サーバーが返した時差のまま "14:00〜16:00" の形にする
std::string programTime(const api::Program& program);

// 改行を空白に置き換え、1 行で出せるようにする
std::string singleLine(std::string text);

// maxChars 文字 (UTF-8 の文字数) を超えていたら切り、末尾に "…" を付ける
std::string truncateText(const std::string& text, size_t maxChars);

}  // namespace komono
