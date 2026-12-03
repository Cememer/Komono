#pragma once

#include <optional>
#include <string>

#include "api/channel.hpp"

namespace komono::api
{

// GET /api/channels の JSON を読む。形が合わなければ std::nullopt を返し、error に理由を入れる
std::optional<ChannelList> parseChannelList(const std::string& json, std::string& error);

// GET /api/channels/{channel_id} の JSON (1 つのチャンネル) を読む。種別は "type" の値から決める
std::optional<Channel> parseChannel(const std::string& json, std::string& error);

}  // namespace komono::api
