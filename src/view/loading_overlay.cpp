#include "view/loading_overlay.hpp"

#include "view/channel_heading.hpp"
#include "view/label_text.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

LoadingOverlay::LoadingOverlay()
    : brls::Box(brls::Axis::COLUMN)
{
    // 親いっぱいに広げ、中身を中央に置く
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionTop(0);
    setPositionLeft(0);
    setWidthPercentage(100);
    setHeightPercentage(100);
    setJustifyContent(brls::JustifyContent::CENTER);
    setAlignItems(brls::AlignItems::CENTER);
    setBackgroundColor(nvgRGBA(0, 0, 0, 160));

    // 大きさを決めないと幅と高さが 0 になり、何も描かれない
    spinner_ = new brls::ProgressSpinner(brls::ProgressSpinnerSize::LARGE);
    spinner_->setDimensions(64, 64);
    spinner_->setMarginBottom(24);
    addView(spinner_);

    channel_ = new ChannelHeading(28, nvgRGB(255, 255, 255));
    channel_->setMaxWidth(960);
    channel_->setMarginBottom(12);
    addView(channel_);

    title_ = new brls::Label();
    title_->setFontSize(26);
    title_->setTextColor(nvgRGB(255, 255, 255));
    title_->setHorizontalAlign(brls::HorizontalAlign::CENTER);
    title_->setMaxWidth(960);
    title_->setMarginBottom(20);
    title_->setVisibility(brls::Visibility::GONE);
    addView(title_);

    message_ = new brls::Label();
    message_->setFontSize(24);
    message_->setTextColor(nvgRGB(255, 255, 255));
    message_->setHorizontalAlign(brls::HorizontalAlign::CENTER);
    message_->setMaxWidth(960);
    addView(message_);

    hint_ = new brls::Label();
    hint_->setFontSize(20);
    hint_->setTextColor(nvgRGB(200, 200, 200));
    hint_->setMarginTop(24);
    addView(hint_);
}

void LoadingOverlay::setChannel(const std::string& channel)
{
    channel_->setText(channel);
}

void LoadingOverlay::setLogo(const std::string& image)
{
    channel_->setLogo(image);
}

void LoadingOverlay::clearLogo()
{
    channel_->clearLogo();
}

void LoadingOverlay::setTitle(const std::string& title)
{
    setLabelText(title_, title);
}

void LoadingOverlay::showLoading(const std::string& text)
{
    message_->setText(text);
    spinner_->setVisibility(brls::Visibility::VISIBLE);
    hint_->setVisibility(brls::Visibility::GONE);
    setVisibility(brls::Visibility::VISIBLE);
}

void LoadingOverlay::showError(const std::string& text, const std::string& retryLabel)
{
    const auto hint = [](brls::ControllerButton button, const std::string& label) {
        return brls::Hint::getKeyIcon(button, true) + " " + label;
    };
    const std::string back = hint(brls::BUTTON_B, "komono/player/back"_i18n);
    hint_->setText(retryLabel.empty() ? back : hint(brls::BUTTON_A, retryLabel) + "    " + back);
    message_->setText(text);
    spinner_->setVisibility(brls::Visibility::GONE);
    hint_->setVisibility(brls::Visibility::VISIBLE);
    setVisibility(brls::Visibility::VISIBLE);
}

void LoadingOverlay::hide()
{
    setVisibility(brls::Visibility::GONE);
}

}  // namespace komono
