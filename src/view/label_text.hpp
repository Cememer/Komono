#pragma once

#include <borealis.hpp>

#include <string>

namespace komono
{

// Label に文字を設定する。空なら隠す。
// Borealis の Label は文字が空だと、高さを使える分いっぱいに測るため、
// 行の中の他の表示を押し出してしまう (番組概要が無い番組など)
inline void setLabelText(brls::Label* label, const std::string& text)
{
    label->setText(text);
    label->setVisibility(text.empty() ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
}

}  // namespace komono
