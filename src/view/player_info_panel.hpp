#pragma once

#include <borealis.hpp>

#include <functional>
#include <string>
#include <vector>

#include "api/channel.hpp"
#include "api/video.hpp"

namespace komono
{

// プレイヤーで + (テレビでは A でも) を押すと画面の右側に出す欄。
// 見ているチャンネルの放送中と次の番組か、録画の番組情報を出す。画質の選択肢を渡すと、画質も切り替えられる。
//   A: 画質を選ぶ / B・+: 閉じる
class PlayerInfoPanel : public brls::Box
{
  public:
    // qualities は画質の選択肢。空なら画質の欄を出さない
    explicit PlayerInfoPanel(const std::vector<std::string>& qualities = {});

    void setChannel(const api::Channel& channel);
    void setRecorded(const api::RecordedProgram& recorded);
    // 画質の選択欄の表示を合わせる (切り替えの処理は呼ばない)
    void setQuality(const std::string& quality);

    // 画質を選んだとき
    void setOnQualityChange(std::function<void(const std::string&)> handler);
    // B か + で閉じたとき。フォーカスを戻すのは呼び出し側で行う
    void setOnClose(std::function<void()> handler);

    // 出して、画質の選択欄 (無ければこの欄) にフォーカスを置く
    void open();
    void close();
    bool isOpen();

  private:
    void addQualityCell();

    const std::vector<std::string> qualities_;

    brls::Label* channel_            = nullptr;
    brls::Label* time_               = nullptr;
    brls::Label* title_              = nullptr;
    brls::Label* description_        = nullptr;
    brls::Box* following_            = nullptr;
    brls::Label* followingProgram_   = nullptr;
    brls::SelectorCell* qualityCell_ = nullptr;  // 画質の選択肢が無ければ nullptr のまま

    // 選んだ画質。選択肢の画面が閉じてから知らせる
    std::string selectedQuality_;
    std::function<void(const std::string&)> onQualityChange_;
    std::function<void()> onClose_;
};

}  // namespace komono
