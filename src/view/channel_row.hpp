#pragma once

#include <borealis.hpp>

#include <string>

#include "api/channel.hpp"

namespace komono
{

// チャンネル一覧の 1 行。左に局ロゴ、右に次の 3 行を出す
//   Ch.011 局名                 🕒 14:00〜16:00
//   番組名
//   番組概要 (1 行に収まるよう省略する)
class ChannelRow : public brls::Box
{
  public:
    explicit ChannelRow(const api::Channel& channel);

    // チャンネル名と放送中の番組の表示を、取得し直した内容に変える
    void update(const api::Channel& channel);

    // ロゴの画像 (PNG など) を設定する
    void setLogo(const std::string& image);

  private:
    brls::Image* logo_        = nullptr;
    brls::Label* name_        = nullptr;
    brls::Label* time_        = nullptr;
    brls::Label* title_       = nullptr;
    brls::Label* description_ = nullptr;
};

}  // namespace komono
