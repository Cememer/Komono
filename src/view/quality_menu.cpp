#include "view/quality_menu.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <utility>

#include "view/tab_bar.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float TITLE_FONT_SIZE  = 24;
constexpr float ROW_FONT_SIZE    = 20;
constexpr float ROW_HEIGHT       = 52;
constexpr float PAGE_PADDING     = 16;
constexpr float TABS_SIDE_MARGIN = 160;
constexpr float ROWS_SIDE_MARGIN = 232;

std::string rowText(const std::string& quality)
{
    return api::qualityFormat(quality) == api::QualityFormat::Original ? "komono/player/quality_original"_i18n
                                                                       : api::qualityBaseName(quality);
}

}  // namespace

void QualityMenu::open(const std::string& title, const std::vector<std::string>& qualities, const std::string& current,
                       SelectHandler onSelect)
{
    brls::Application::pushActivity(
        new brls::Activity(new QualityMenu(title, qualities, current, std::move(onSelect))));
}

QualityMenu::QualityMenu(const std::string& title, const std::vector<std::string>& qualities,
                         const std::string& current, SelectHandler onSelect)
    : brls::Box(brls::Axis::COLUMN)
    , groups_(api::groupQualities(qualities))
    , onSelect_(std::move(onSelect))
    , baseName_(api::qualityBaseName(current))
{
    brls::Theme theme = brls::Application::getTheme();

    setWidthPercentage(100);
    setHeightPercentage(100);

    // 選択肢の上は、後ろの画面を暗くして見せる
    auto* backdrop = new brls::Box();
    backdrop->setGrow(1.0f);
    backdrop->setBackgroundColor(theme["brls/backdrop"]);
    addView(backdrop);

    auto* content = new brls::Box(brls::Axis::COLUMN);
    content->setAlignItems(brls::AlignItems::STRETCH);
    content->setBackgroundColor(theme["brls/background"]);
    addView(content);

    auto* titleLabel = new brls::Label();
    titleLabel->setText(title);
    titleLabel->setFontSize(TITLE_FONT_SIZE);
    titleLabel->setSingleLine(true);
    titleLabel->setMargins(12, 64, 8, 64);
    content->addView(titleLabel);

    tabs_ = new TabBar();
    tabs_->setMarginLeft(TABS_SIDE_MARGIN);
    tabs_->setMarginRight(TABS_SIDE_MARGIN);
    content->addView(tabs_);

    std::vector<std::string> labels;
    size_t maxRows = 0;
    for (size_t i = 0; i < groups_.size(); i++)
    {
        const std::vector<std::string>& items = groups_[i].qualities;
        labels.push_back(api::qualityFormatName(groups_[i].format));
        maxRows = std::max(maxRows, items.size());
        if (std::find(items.begin(), items.end(), current) != items.end())
            page_ = i;
    }

    // タブを切り替えても大きさが変わらないよう、行が一番多いタブに高さを合わせる
    auto* pages = new brls::Box(brls::Axis::COLUMN);
    pages->setAlignItems(brls::AlignItems::STRETCH);
    pages->setHeight(static_cast<float>(maxRows) * ROW_HEIGHT + PAGE_PADDING * 2);
    pages->setPadding(PAGE_PADDING, ROWS_SIDE_MARGIN, PAGE_PADDING, ROWS_SIDE_MARGIN);
    content->addView(pages);

    for (const api::QualityGroup& group : groups_)
    {
        pages_.push_back(buildPage(group, current));
        pages_.back().box->setVisibility(pages_.size() - 1 == page_ ? brls::Visibility::VISIBLE
                                                                    : brls::Visibility::GONE);
        pages->addView(pages_.back().box);
    }

    tabs_->setTabs(labels, page_);
    tabs_->setOnSelect([this](size_t index) { showPage(index); });

    auto* bottomBar = new brls::BottomBar();
    bottomBar->setBackgroundColor(theme["brls/background"]);
    addView(bottomBar);

    registerAction("hints/back"_i18n, brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity(brls::TransitionAnimation::FADE);
        return true;
    });
    // タブの両端に L / R の絵があるので、案内は下部に出さない
    const auto addTabAction = [this](brls::ControllerButton button, void (TabBar::*select)()) {
        registerAction(
            "", button,
            [this, select](brls::View*) {
                (tabs_->*select)();
                return true;
            },
            true, false, brls::SOUND_FOCUS_SIDEBAR);
    };
    addTabAction(brls::BUTTON_LB, &TabBar::selectPrevious);
    addTabAction(brls::BUTTON_RB, &TabBar::selectNext);
}

QualityMenu::Page QualityMenu::buildPage(const api::QualityGroup& group, const std::string& current)
{
    Page page{new brls::Box(brls::Axis::COLUMN), {}};
    page.box->setAlignItems(brls::AlignItems::STRETCH);

    for (const std::string& quality : group.qualities)
    {
        auto* row = new brls::RadioCell();
        row->setHeight(ROW_HEIGHT);
        row->title->setFontSize(ROW_FONT_SIZE);
        row->title->setText(rowText(quality));
        row->setSelected(quality == current);
        row->registerClickAction([this, quality](brls::View*) {
            // 閉じ終わるとこの画面は消えるので、呼ぶ相手を写しておく
            brls::Application::popActivity(brls::TransitionAnimation::FADE,
                                           [onSelect = onSelect_, quality] { onSelect(quality); });
            return true;
        });
        row->getFocusEvent()->subscribe([this, quality](brls::View*) {
            // Original には画質の段階が無いので、前の形式で選んでいた画質を覚えたままにする
            if (api::qualityFormat(quality) != api::QualityFormat::Original)
                baseName_ = api::qualityBaseName(quality);
        });
        page.box->addView(row);
        page.rows.push_back(row);
    }
    return page;
}

void QualityMenu::showPage(size_t index)
{
    page_ = index;
    for (size_t i = 0; i < pages_.size(); i++)
        pages_[i].box->setVisibility(i == index ? brls::Visibility::VISIBLE : brls::Visibility::GONE);
    brls::Application::giveFocus(initialRow(index));
}

brls::View* QualityMenu::initialRow(size_t page) const
{
    const std::vector<std::string>& qualities = groups_[page].qualities;
    for (size_t i = 0; i < qualities.size(); i++)
        if (api::qualityBaseName(qualities[i]) == baseName_)
            return pages_[page].rows[i];
    return pages_[page].rows.front();
}

brls::View* QualityMenu::getDefaultFocus()
{
    return pages_.empty() ? nullptr : initialRow(page_);
}

std::string qualityText(const std::string& quality)
{
    const api::QualityFormat format = api::qualityFormat(quality);
    if (format == api::QualityFormat::Original)
        return api::qualityFormatName(format);
    return fmt::format("{} ({})", api::qualityBaseName(quality), api::qualityFormatName(format));
}

}  // namespace komono
