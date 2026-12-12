#pragma once

#include <string>
#include <vector>

#include "api/channel.hpp"

namespace komono::api
{

// 録画ファイルの状態
enum class RecordingStatus
{
    Recording,       // 録画中
    Recorded,        // 録画済み
    AnalysisFailed,  // ファイルを解析できず、再生できない
    Missing,         // ファイルが見つからない
};

// 録画番組 (KonomiTV の RecordedProgram のうち、Komono で使う項目)
struct RecordedProgram
{
    int id                 = 0;
    RecordingStatus status = RecordingStatus::Recorded;
    Program program;               // 番組名・概要・放送時間。放送時間が分からなければ startTime は 0
    double duration = 0;           // 録画ファイルの長さ (秒)。前後の余白も含む
    std::string displayChannelId;  // 例: "bs211"。ロゴの URL に使う。チャンネルが分からない録画では空
    std::string channelNumber;     // 例: "111"。チャンネルが分からない録画では空
    std::string channelName;

    bool isPlayable() const
    {
        return status == RecordingStatus::Recorded || status == RecordingStatus::Recording;
    }
};

// GET /api/videos の 1 ページ
struct RecordedProgramPage
{
    int total = 0;  // 全ページを合わせた件数
    std::vector<RecordedProgram> programs;
};

// 録画の配信のプレイリストに並ぶ、数秒ごとに区切った MPEG-TS
struct VideoSegment
{
    std::string url;
    double start    = 0;  // 録画の先頭からの秒数
    double duration = 0;
};

}  // namespace komono::api
