#pragma once

#include <string>

namespace komono
{

// プレイヤーで再生するもの
struct PlaybackSource
{
    // テスト用の URL から作る。KonomiTV のライブ配信の URL なら、イベント API の URL も入れる
    static PlaybackSource fromTestUrl(const std::string& url);

    // KonomiTV のチャンネルのライブ配信
    static PlaybackSource fromLiveChannel(const std::string& serverUrl, const std::string& displayChannelId,
                                          const std::string& quality);

    std::string streamUrl;
    // KonomiTV のライブ配信のイベント API の URL。あれば「チューナーを起動しています…」などの状態を
    // 読み込み中の画面に出し、配信できなかったときはサーバーが返した理由を出す。空なら出さない
    std::string eventsUrl;
};

}  // namespace komono
