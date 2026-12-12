#include "view/seek_bar.hpp"

#include <fmt/format.h>

#include <algorithm>

#include "view/program_text.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float TRACK_HEIGHT = 6;
constexpr float ICON_SIZE    = 20;

const NVGcolor TEXT_COLOR  = nvgRGB(255, 255, 255);
const NVGcolor SUB_COLOR   = nvgRGB(190, 190, 190);
const NVGcolor TRACK_COLOR = nvgRGBA(255, 255, 255, 70);

brls::Label* makeLabel(float fontSize, NVGcolor color)
{
    auto* label = new brls::Label();
    label->setFontSize(fontSize);
    label->setTextColor(color);
    label->setSingleLine(true);
    return label;
}

std::string key(brls::ControllerButton button)
{
    return brls::Hint::getKeyIcon(button, true);
}

}  // namespace

// 再生中は三角、一時停止中は 2 本の縦棒を描く。
// Material Icons の同じ絵は、Switch の本体のフォントのボタンの絵と文字コードが重なっていて使えない
class SeekBar::StateIcon : public brls::View
{
  public:
    StateIcon()
    {
        setDimensions(ICON_SIZE, ICON_SIZE);
    }

    void setPaused(bool paused)
    {
        paused_ = paused;
    }

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style, brls::FrameContext*) override
    {
        nvgBeginPath(vg);
        if (paused_)
        {
            const float bar = width * 0.3f;
            nvgRect(vg, x + width * 0.1f, y, bar, height);
            nvgRect(vg, x + width * 0.9f - bar, y, bar, height);
        }
        else
        {
            nvgMoveTo(vg, x + width * 0.1f, y);
            nvgLineTo(vg, x + width, y + height / 2);
            nvgLineTo(vg, x + width * 0.1f, y + height);
            nvgClosePath(vg);
        }
        nvgFillColor(vg, a(TEXT_COLOR));
        nvgFill(vg);
    }

  private:
    bool paused_ = false;
};

SeekBar::SeekBar()
    : brls::Box(brls::Axis::COLUMN)
{
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionLeft(0);
    setPositionBottom(0);
    setWidthPercentage(100);
    setPadding(20, 48, 24, 48);
    setBackgroundColor(nvgRGBA(0, 0, 0, 180));
    setVisibility(brls::Visibility::GONE);

    title_ = makeLabel(22, TEXT_COLOR);
    addView(title_);

    auto* row = new brls::Box(brls::Axis::ROW);
    row->setAlignItems(brls::AlignItems::CENTER);
    row->setMarginTop(12);

    state_ = new StateIcon();
    row->addView(state_);

    position_ = makeLabel(18, TEXT_COLOR);
    position_->setMarginLeft(12);
    position_->setShrink(0.0f);
    row->addView(position_);

    auto* track = new brls::Box(brls::Axis::ROW);
    track->setGrow(1.0f);
    track->setShrink(1.0f);
    track->setHeight(TRACK_HEIGHT);
    track->setMarginLeft(16);
    track->setMarginRight(16);
    track->setBackgroundColor(TRACK_COLOR);
    elapsed_ = new brls::Rectangle(brls::Application::getTheme()["brls/sidebar/active_item"]);
    elapsed_->setHeight(TRACK_HEIGHT);
    elapsed_->setWidthPercentage(0);
    track->addView(elapsed_);
    row->addView(track);

    duration_ = makeLabel(18, TEXT_COLOR);
    duration_->setShrink(0.0f);
    row->addView(duration_);
    addView(row);

    hint_ = makeLabel(16, SUB_COLOR);
    hint_->setMarginTop(12);
    addView(hint_);

    setPaused(false);
    setProgress(0, 0);
}

void SeekBar::setTitle(const std::string& title)
{
    title_->setText(title);
}

void SeekBar::setPaused(bool paused)
{
    state_->setPaused(paused);
    hint_->setText(fmt::format("{} {}    {}{} {}    {}{} {}    {} {}    {} {}", key(brls::BUTTON_A),
                               paused ? "komono/player/video/resume"_i18n : "komono/player/video/pause"_i18n,
                               key(brls::BUTTON_LB), key(brls::BUTTON_RB), "komono/player/video/seek_short"_i18n,
                               key(brls::BUTTON_LEFT), key(brls::BUTTON_RIGHT), "komono/player/video/seek_long"_i18n,
                               key(brls::BUTTON_X), "komono/player/info/quality"_i18n, key(brls::BUTTON_START),
                               "komono/player/video/info"_i18n));
}

void SeekBar::setProgress(double position, double duration)
{
    position_->setText(formatPosition(position));
    duration_->setText(formatPosition(duration));
    const double ratio = duration > 0 ? std::clamp(position / duration, 0.0, 1.0) : 0.0;
    elapsed_->setWidthPercentage(static_cast<float>(ratio * 100));
}

}  // namespace komono
