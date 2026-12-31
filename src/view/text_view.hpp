#pragma once

#include <borealis.hpp>

#include <string>
#include <vector>

namespace komono
{

// 長い文章を出す欄。brls::ScrollingFrame の中に置いて使う。
// brls::Label は毎フレーム全文を描くので、数百行の文章では重い。こちらは画面に出ている行だけを描く。
// 行頭の空白は、字下げや中央寄せに使われているので残す
class TextView : public brls::View
{
  public:
    explicit TextView(const std::string& text);

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

    // 幅に合わせて行を折り返し、全体の高さを返す。レイアウトの計算から呼ぶ
    float layoutText(float width);

  private:
    void applyFont(NVGcontext* vg) const;

    std::vector<std::string> source_;  // 元の文章の行
    std::vector<std::string> lines_;   // 折り返したあとの行
    float layoutWidth_ = -1;           // lines_ を作ったときの幅
};

}  // namespace komono
