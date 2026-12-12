#pragma once

#include <optional>
#include <string>

#include "api/video.hpp"

namespace komono::api
{

// GET /api/videos の JSON を読む。形が合わなければ std::nullopt を返し、error に理由を入れる
std::optional<RecordedProgramPage> parseRecordedProgramPage(const std::string& json, std::string& error);

}  // namespace komono::api
