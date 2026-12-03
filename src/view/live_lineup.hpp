#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "api/channel.hpp"
#include "view/playback_source.hpp"

namespace komono
{

// プレイヤーで上下に切り替えるチャンネルの並び (一覧で選んでいた放送種別のチャンネル) と、
// 今見ているチャンネル・画質。画質はプレイヤーを閉じるまで、チャンネルを切り替えても引き継ぐ
class LiveLineup
{
  public:
    // channels は空にしない。index が範囲外なら先頭にする
    LiveLineup(std::string serverUrl, std::vector<api::Channel> channels, size_t index, std::string quality);

    const std::string& serverUrl() const
    {
        return serverUrl_;
    }

    const api::Channel& current() const
    {
        return channels_[index_];
    }

    const std::string& quality() const
    {
        return quality_;
    }

    size_t size() const
    {
        return channels_.size();
    }

    // delta だけ先のチャンネルに移る。端からは反対の端に回る
    void move(int delta);
    void setQuality(std::string quality);

    // 取得し直したチャンネルの情報 (番組など) で、並びの中の同じチャンネルを置き換える
    void updateChannel(const api::Channel& channel);

    PlaybackSource source() const;

  private:
    std::string serverUrl_;
    std::vector<api::Channel> channels_;
    size_t index_ = 0;
    std::string quality_;
};

}  // namespace komono
