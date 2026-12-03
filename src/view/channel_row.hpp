#pragma once

#include <borealis.hpp>

#include <string>

#include "api/channel.hpp"

namespace komono
{

// チャンネル一覧の 1 行。局ロゴ・「Ch.011 局名」・放送中の番組の時間と番組名を出す
class ChannelRow : public brls::Box
{
  public:
    explicit ChannelRow(const api::Channel& channel);

    // ロゴの画像 (PNG など) を設定する
    void setLogo(const std::string& image);

  private:
    brls::Image* logo_ = nullptr;
};

}  // namespace komono
