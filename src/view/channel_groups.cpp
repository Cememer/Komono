#include "view/channel_groups.hpp"

namespace komono
{

std::vector<api::ChannelGroup> visibleGroups(const api::ChannelList& channels)
{
    std::vector<api::ChannelGroup> groups;
    for (const api::ChannelGroup& group : channels)
    {
        api::ChannelGroup visible{group.type, {}};
        for (const api::Channel& channel : group.channels)
            if (channel.isDisplay)
                visible.channels.push_back(channel);
        if (!visible.channels.empty())
            groups.push_back(std::move(visible));
    }
    return groups;
}

bool sameChannelLayout(const std::vector<api::ChannelGroup>& a, const std::vector<api::ChannelGroup>& b)
{
    if (a.size() != b.size())
        return false;

    for (size_t i = 0; i < a.size(); i++)
    {
        if (a[i].type != b[i].type || a[i].channels.size() != b[i].channels.size())
            return false;
        for (size_t j = 0; j < a[i].channels.size(); j++)
            if (a[i].channels[j].displayChannelId != b[i].channels[j].displayChannelId)
                return false;
    }
    return true;
}

}  // namespace komono
