#include "view/live_lineup.hpp"

namespace komono
{

LiveLineup::LiveLineup(std::string serverUrl, std::vector<api::Channel> channels, size_t index, std::string quality)
    : serverUrl_(std::move(serverUrl))
    , channels_(std::move(channels))
    , index_(index < channels_.size() ? index : 0)
    , quality_(std::move(quality))
{
}

void LiveLineup::move(int delta)
{
    const auto count = static_cast<long long>(channels_.size());
    if (count == 0)
        return;
    // 負の数の余りも 0〜count-1 に収める
    index_ = static_cast<size_t>(((static_cast<long long>(index_) + delta) % count + count) % count);
}

void LiveLineup::setQuality(std::string quality)
{
    quality_ = std::move(quality);
}

void LiveLineup::updateChannel(const api::Channel& channel)
{
    for (api::Channel& c : channels_)
        if (c.displayChannelId == channel.displayChannelId)
            c = channel;
}

PlaybackSource LiveLineup::source() const
{
    return PlaybackSource::fromLiveChannel(serverUrl_, current().displayChannelId, quality_);
}

}  // namespace komono
