#pragma once

#include <ctime>
#include <optional>
#include <string>
#include <vector>

namespace komono::api
{

// 番組 (KonomiTV の Program のうち、Komono で使う項目)
struct Program
{
    std::string id;           // 例: "NID32736-SID1024-EID12345"
    std::string title;
    std::string description;  // 番組概要
    std::time_t startTime = 0;  // UNIX 時間
    std::time_t endTime   = 0;
    int utcOffsetMinutes  = 0;  // サーバーが返した時刻の UTC との差 (JST なら 540)。表示に使う
};

// 放送種別。並びは KonomiTV のタブの順
enum class ChannelType
{
    GR,
    BS,
    CS,
    CATV,
    SKY,
    BS4K,
};

// API で使う名前 ("GR" など)
const char* channelTypeName(ChannelType type);
// channelTypeName() の逆。知らない名前なら std::nullopt
std::optional<ChannelType> channelTypeFromName(const std::string& name);
const std::vector<ChannelType>& allChannelTypes();

// チャンネル (KonomiTV の LiveChannel のうち、Komono で使う項目)
struct Channel
{
    std::string id;                // 例: "NID32736-SID1024"
    std::string displayChannelId;  // 例: "gr011"。ライブ配信とロゴの URL に使う
    std::string channelNumber;     // 例: "011"
    ChannelType type = ChannelType::GR;
    std::string name;
    bool isDisplay      = true;   // false ならサブチャンネルで、今は放送していない
    bool isSubchannel   = false;
    bool isRadiochannel = false;
    int viewerCount     = 0;
    std::optional<Program> programPresent;    // 放送中の番組
    std::optional<Program> programFollowing;  // 次の番組
};

// 放送種別ごとのチャンネル
struct ChannelGroup
{
    ChannelType type;
    std::vector<Channel> channels;
};

// GET /api/channels の結果。allChannelTypes() の順に、すべての種別を持つ (チャンネルが無い種別は空)
using ChannelList = std::vector<ChannelGroup>;

}  // namespace komono::api
