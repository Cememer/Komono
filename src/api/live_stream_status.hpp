#pragma once

#include <optional>
#include <string>

namespace komono::api
{

// ライブストリームの状態。KonomiTV の LiveStreamStatus.status
enum class LiveStreamState
{
    Offline,  // 配信していない。視聴中に Offline になったら、detail に理由 (エラー) が入る
    Standby,  // チューナー・エンコーダーの起動中。detail に「チューナーを起動しています…」などが入る
    ONAir,    // 配信中
    Idling,   // 視聴者がいなくなり、しばらくしたら止まる
    Restart,  // エンコーダーを再起動している
};

// GET /api/streams/live/{display_channel_id}/{quality} と、そのイベント API が返す状態
struct LiveStreamStatus
{
    LiveStreamState state = LiveStreamState::Offline;
    std::string detail;  // サーバーが付ける説明。そのまま画面に出せる日本語の文
};

// LiveStreamStatus の JSON を読む。形が合わなければ std::nullopt
std::optional<LiveStreamStatus> parseLiveStreamStatus(const std::string& json);

}  // namespace komono::api
