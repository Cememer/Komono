#pragma once

#include <optional>
#include <string>

#include "api/channel.hpp"

namespace komono::api
{

// GET /api/channels の JSON を読む。形が合わなければ std::nullopt を返し、error に理由を入れる
std::optional<ChannelList> parseChannelList(const std::string& json, std::string& error);

}  // namespace komono::api
