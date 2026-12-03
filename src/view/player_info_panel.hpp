#pragma once

#include <borealis.hpp>

#include <functional>
#include <string>

#include "api/channel.hpp"

namespace komono
{

// プレイヤーで A / + を押すと画面の右側に出す欄。
// 見ているチャンネルの放送中と次の番組を出し、画質を切り替えられる。
//   A: 画質を選ぶ / B・+: 閉じる
class PlayerInfoPanel : public brls::Box
{
  public:
    PlayerInfoPanel();

    void setChannel(const api::Channel& channel);
    // 画質の選択欄の表示を合わせる (切り替えの処理は呼ばない)
    void setQuality(const std::string& quality);

    // 画質を選んだとき
    void setOnQualityChange(std::function<void(const std::string&)> handler);
    // B か + で閉じたとき。フォーカスを戻すのは呼び出し側で行う
    void setOnClose(std::function<void()> handler);

    // 出して、画質の選択欄にフォーカスを置く
    void open();
    void close();
    bool isOpen();

  private:
    brls::Label* channel_            = nullptr;
    brls::Label* time_               = nullptr;
    brls::Label* title_              = nullptr;
    brls::Label* description_        = nullptr;
    brls::Box* following_            = nullptr;
    brls::Label* followingProgram_   = nullptr;
    brls::SelectorCell* qualityCell_ = nullptr;

    // 選んだ画質。選択肢の画面が閉じてから知らせる
    std::string selectedQuality_;
    std::function<void(const std::string&)> onQualityChange_;
    std::function<void()> onClose_;
};

}  // namespace komono
