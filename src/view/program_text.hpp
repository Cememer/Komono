#pragma once

#include <string>

#include "api/channel.hpp"
#include "api/video.hpp"

namespace komono
{

// 一覧とプレイヤーで共通の、チャンネルと番組の表示の文字列

// "Ch.011 局名"
std::string channelTitle(const api::Channel& channel);

// 放送時間。サーバーが返した時差のまま "14:00〜16:00" の形にする
std::string programTime(const api::Program& program);

// 放送時間と番組の長さ。"22:30〜23:00 (30分)"
std::string programTimeWithLength(const api::Program& program);

// 放送日。サーバーが返した時差のまま "2026/12/12" の形にする
std::string programDate(const api::Program& program);

// 録画したチャンネル。"Ch: 111 局名"。分からなければ空
std::string recordedChannelText(const api::RecordedProgram& recorded);

// 再生位置や長さ (秒)。"5:03" か "1:02:03" の形にする
std::string formatPosition(double seconds);

// 改行を空白に置き換え、1 行で出せるようにする
std::string singleLine(std::string text);

// maxChars 文字 (UTF-8 の文字数) を超えていたら切り、末尾に "…" を付ける
std::string truncateText(const std::string& text, size_t maxChars);

}  // namespace komono
