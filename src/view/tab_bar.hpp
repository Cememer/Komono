#pragma once

#include <borealis.hpp>

#include <functional>
#include <string>
#include <vector>

namespace komono
{

// 横に並べたタブの見出し。両端に L / R のボタンアイコンを出し、選んでいるタブに下線を引く。
//   L  地デジ   BS   CS   CATV  R
//      ━━━━━━──────────────────
// 自分ではフォーカスを持たないため、L / R ボタンの操作は使う側で selectPrevious() / selectNext() を呼ぶ。
// タッチでは、タブや L / R のアイコンを押して切り替えられる
class TabBar : public brls::Box
{
  public:
    TabBar();

    static brls::View* create();

    // タブを並べ直す。selected が範囲外なら先頭を選ぶ。onSelect は呼ばない
    void setTabs(const std::vector<std::string>& labels, size_t selected);

    size_t selectedIndex() const
    {
        return selected_;
    }

    // 選んでいるタブを変え、変わったら onSelect を呼ぶ。端で止まり、折り返さない
    void select(size_t index);
    void selectPrevious();
    void selectNext();

    void setOnSelect(std::function<void(size_t)> onSelect)
    {
        onSelect_ = std::move(onSelect);
    }

  private:
    struct Item
    {
        brls::Label* label;
        brls::Rectangle* underline;
    };

    void updateStyle();

    brls::Label* previousIcon_ = nullptr;
    brls::Box* tabs_           = nullptr;
    brls::Label* nextIcon_     = nullptr;
    std::vector<Item> items_;
    size_t selected_ = 0;
    std::function<void(size_t)> onSelect_;
};

}  // namespace komono
