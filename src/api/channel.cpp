#include "api/channel.hpp"

namespace komono::api
{

const char* channelTypeName(ChannelType type)
{
    switch (type)
    {
        case ChannelType::GR:
            return "GR";
        case ChannelType::BS:
            return "BS";
        case ChannelType::CS:
            return "CS";
        case ChannelType::CATV:
            return "CATV";
        case ChannelType::SKY:
            return "SKY";
        case ChannelType::BS4K:
            return "BS4K";
    }
    return "";
}

std::optional<ChannelType> channelTypeFromName(const std::string& name)
{
    for (ChannelType type : allChannelTypes())
        if (name == channelTypeName(type))
            return type;
    return std::nullopt;
}

const std::vector<ChannelType>& allChannelTypes()
{
    static const std::vector<ChannelType> types = {
        ChannelType::GR, ChannelType::BS, ChannelType::CS, ChannelType::CATV, ChannelType::SKY, ChannelType::BS4K,
    };
    return types;
}

}  // namespace komono::api
