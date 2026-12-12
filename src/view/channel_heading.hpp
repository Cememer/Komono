#pragma once

#include <borealis.hpp>

#include <string>

namespace komono
{

// 局ロゴと、その右にチャンネル番号と局名を並べた見出し。ロゴが無いあいだは文字だけを出す
class ChannelHeading : public brls::Box
{
  public:
    ChannelHeading(float fontSize, NVGcolor textColor);

    // 空なら、ロゴも含めて見出しごと隠す
    void setText(const std::string& text);

    // image は画像 (PNG など) のバイト列
    void setLogo(const std::string& image);
    void clearLogo();

  private:
    brls::Image* logo_ = nullptr;
    brls::Label* text_ = nullptr;
};

}  // namespace komono
