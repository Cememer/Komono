#include "api/channel_json.hpp"

#include <nlohmann/json.hpp>

#include "api/datetime.hpp"

namespace komono::api
{

namespace
{

using nlohmann::json;

// null や欠けている項目は既定値にする。サーバーの版で項目が増減しても読めるようにする
template <typename T>
T valueOr(const json& object, const char* key, T fallback)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
        return fallback;
    return it->get<T>();
}

std::optional<Program> parseProgram(const json& object)
{
    if (!object.is_object())
        return std::nullopt;

    Program program;
    program.id          = valueOr<std::string>(object, "id", "");
    program.title       = valueOr<std::string>(object, "title", "");
    program.description = valueOr<std::string>(object, "description", "");

    int endOffset = 0;
    if (!parseIsoDateTime(valueOr<std::string>(object, "start_time", ""), program.startTime,
                          program.utcOffsetMinutes) ||
        !parseIsoDateTime(valueOr<std::string>(object, "end_time", ""), program.endTime, endOffset))
        return std::nullopt;

    return program;
}

Channel parseChannel(const json& object, ChannelType type)
{
    Channel channel;
    channel.id               = object.at("id").get<std::string>();
    channel.displayChannelId = object.at("display_channel_id").get<std::string>();
    channel.channelNumber    = valueOr<std::string>(object, "channel_number", "");
    channel.type             = type;
    channel.name             = valueOr<std::string>(object, "name", "");
    channel.isDisplay        = valueOr<bool>(object, "is_display", true);
    channel.isSubchannel     = valueOr<bool>(object, "is_subchannel", false);
    channel.isRadiochannel   = valueOr<bool>(object, "is_radiochannel", false);
    channel.viewerCount      = valueOr<int>(object, "viewer_count", 0);

    if (const auto it = object.find("program_present"); it != object.end())
        channel.programPresent = parseProgram(*it);
    if (const auto it = object.find("program_following"); it != object.end())
        channel.programFollowing = parseProgram(*it);

    return channel;
}

}  // namespace

std::optional<ChannelList> parseChannelList(const std::string& text, std::string& error)
{
    try
    {
        const json root = json::parse(text);
        if (!root.is_object())
        {
            error = "channel list is not an object";
            return std::nullopt;
        }

        ChannelList list;
        for (ChannelType type : allChannelTypes())
        {
            ChannelGroup group{type, {}};
            const auto it = root.find(channelTypeName(type));
            if (it != root.end() && it->is_array())
            {
                for (const json& item : *it)
                    group.channels.push_back(parseChannel(item, type));
            }
            list.push_back(std::move(group));
        }
        return list;
    }
    catch (const json::exception& e)
    {
        error = e.what();
        return std::nullopt;
    }
}

std::optional<Channel> parseChannel(const std::string& text, std::string& error)
{
    try
    {
        const json root = json::parse(text);
        if (!root.is_object())
        {
            error = "channel is not an object";
            return std::nullopt;
        }

        const std::string typeName           = valueOr<std::string>(root, "type", "");
        const std::optional<ChannelType> type = channelTypeFromName(typeName);
        if (!type)
        {
            error = "unknown channel type: " + typeName;
            return std::nullopt;
        }
        return parseChannel(root, *type);
    }
    catch (const json::exception& e)
    {
        error = e.what();
        return std::nullopt;
    }
}

}  // namespace komono::api
