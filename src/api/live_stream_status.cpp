#include "api/live_stream_status.hpp"

#include <nlohmann/json.hpp>

namespace komono::api
{

namespace
{

std::optional<LiveStreamState> parseState(const std::string& text)
{
    if (text == "Offline")
        return LiveStreamState::Offline;
    if (text == "Standby")
        return LiveStreamState::Standby;
    if (text == "ONAir")
        return LiveStreamState::ONAir;
    if (text == "Idling")
        return LiveStreamState::Idling;
    if (text == "Restart")
        return LiveStreamState::Restart;
    return std::nullopt;
}

}  // namespace

std::optional<LiveStreamStatus> parseLiveStreamStatus(const std::string& json)
{
    const nlohmann::json object = nlohmann::json::parse(json, nullptr, false);
    if (!object.is_object())
        return std::nullopt;

    const auto status = object.find("status");
    const auto detail = object.find("detail");
    if (status == object.end() || !status->is_string())
        return std::nullopt;

    const std::optional<LiveStreamState> state = parseState(status->get<std::string>());
    if (!state)
        return std::nullopt;

    LiveStreamStatus result;
    result.state = *state;
    if (detail != object.end() && detail->is_string())
        result.detail = detail->get<std::string>();
    return result;
}

}  // namespace komono::api
