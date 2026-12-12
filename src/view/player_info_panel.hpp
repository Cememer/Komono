#pragma once

#include <borealis.hpp>

#include <functional>
#include <string>

#include "api/channel.hpp"
#include "api/video.hpp"

namespace komono
{

class ChannelHeading;

// プレイヤーで + (テレビでは A でも) を押すと画面の右側に出す欄。
// 見ているチャンネルの放送中と次の番組か、録画の番組情報と、再生の統計を出す。
//   B・+: 閉じる
class PlayerInfoPanel : public brls::Box
{
  public:
    PlayerInfoPanel();

    void setChannel(const api::Channel& channel);
    void setRecorded(const api::RecordedProgram& recorded);
    // チャンネル名の左に出す局ロゴ (画像のバイト列)
    void setLogo(const std::string& image);
    void clearLogo();
    // 再生の統計の文
    void setStats(const std::string& text);

    // B か + で閉じたとき。フォーカスを戻すのは呼び出し側で行う
    void setOnClose(std::function<void()> handler);

    // 出して、フォーカスを置く
    void open();
    void close();
    bool isOpen();

  private:
    ChannelHeading* channel_       = nullptr;
    brls::Label* time_             = nullptr;
    brls::Label* title_            = nullptr;
    brls::Label* description_      = nullptr;
    brls::Box* following_          = nullptr;
    brls::Label* followingProgram_ = nullptr;
    brls::Label* stats_            = nullptr;

    std::function<void()> onClose_;
};

}  // namespace komono
