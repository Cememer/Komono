#include "view/tab_bar.hpp"

namespace komono
{

namespace
{

constexpr float LABEL_FONT_SIZE  = 22;
constexpr float ICON_FONT_SIZE   = 26;
constexpr float UNDERLINE_HEIGHT = 4;

brls::Label* makeIcon(brls::ControllerButton button)
{
    auto* icon = new brls::Label();
    // L / R の絵は、キーの入れ替え設定に関係なく本体のボタンそのものを出す
    icon->setText(brls::Hint::getKeyIcon(button, true));
    icon->setFontSize(ICON_FONT_SIZE);
    icon->setSingleLine(true);
    icon->setMarginLeft(12);
    icon->setMarginRight(12);
    return icon;
}

}  // namespace

TabBar::TabBar()
    : brls::Box(brls::Axis::ROW)
{
    setAlignItems(brls::AlignItems::CENTER);

    previousIcon_ = makeIcon(brls::BUTTON_LB);
    previousIcon_->addGestureRecognizer(new brls::TapGestureRecognizer(previousIcon_, [this] { selectPrevious(); }));
    addView(previousIcon_);

    tabs_ = new brls::Box(brls::Axis::ROW);
    tabs_->setGrow(1.0f);
    tabs_->setShrink(1.0f);
    addView(tabs_);

    nextIcon_ = makeIcon(brls::BUTTON_RB);
    nextIcon_->addGestureRecognizer(new brls::TapGestureRecognizer(nextIcon_, [this] { selectNext(); }));
    addView(nextIcon_);
}

brls::View* TabBar::create()
{
    return new TabBar();
}

void TabBar::setTabs(const std::vector<std::string>& labels, size_t selected)
{
    tabs_->clearViews();
    items_.clear();

    for (size_t i = 0; i < labels.size(); i++)
    {
        // タブは同じ幅に分け、下線が端から端まで 1 本につながって見えるようにする
        auto* tab = new brls::Box(brls::Axis::COLUMN);
        tab->setGrow(1.0f);
        tab->setShrink(1.0f);
        tab->setAlignItems(brls::AlignItems::STRETCH);

        auto* label = new brls::Label();
        label->setText(labels[i]);
        label->setFontSize(LABEL_FONT_SIZE);
        label->setSingleLine(true);
        label->setHorizontalAlign(brls::HorizontalAlign::CENTER);
        label->setMarginBottom(8);
        tab->addView(label);

        auto* underline = new brls::Rectangle();
        underline->setHeight(UNDERLINE_HEIGHT);
        tab->addView(underline);

        tab->addGestureRecognizer(new brls::TapGestureRecognizer(tab, [this, i] { select(i); }));

        tabs_->addView(tab);
        items_.push_back({label, underline});
    }

    selected_ = selected < items_.size() ? selected : 0;
    updateStyle();
}

void TabBar::select(size_t index)
{
    if (index >= items_.size() || index == selected_)
        return;

    selected_ = index;
    updateStyle();
    if (onSelect_)
        onSelect_(index);
}

void TabBar::selectPrevious()
{
    if (selected_ > 0)
        select(selected_ - 1);
}

void TabBar::selectNext()
{
    select(selected_ + 1);
}

void TabBar::updateStyle()
{
    brls::Theme theme       = brls::Application::getTheme();
    const NVGcolor active   = theme["brls/sidebar/active_item"];
    const NVGcolor inactive = theme["brls/slider/line_empty"];
    const NVGcolor text     = theme["brls/text"];
    const NVGcolor subText  = theme["brls/header/subtitle"];
    const NVGcolor disabled = theme["brls/text_disabled"];

    for (size_t i = 0; i < items_.size(); i++)
    {
        const bool selected = i == selected_;
        items_[i].label->setTextColor(selected ? text : subText);
        items_[i].underline->setColor(selected ? active : inactive);
    }

    // これ以上進めない側のアイコンは薄くする
    previousIcon_->setTextColor(selected_ > 0 ? text : disabled);
    nextIcon_->setTextColor(selected_ + 1 < items_.size() ? text : disabled);
}

}  // namespace komono
