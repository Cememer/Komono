#include "view/channel_heading.hpp"

namespace komono
{

namespace
{

// ロゴの大きさは文字の大きさに合わせる
constexpr float LOGO_HEIGHT_RATIO = 1.8f;
constexpr float LOGO_ASPECT       = 16.0f / 9.0f;

}  // namespace

ChannelHeading::ChannelHeading(float fontSize, NVGcolor textColor)
    : brls::Box(brls::Axis::ROW)
{
    setAlignItems(brls::AlignItems::CENTER);

    logo_ = new brls::Image();
    logo_->setHeight(fontSize * LOGO_HEIGHT_RATIO);
    logo_->setWidth(fontSize * LOGO_HEIGHT_RATIO * LOGO_ASPECT);
    logo_->setScalingType(brls::ImageScalingType::FIT);
    logo_->setMarginRight(16);
    logo_->setShrink(0.0f);
    logo_->setVisibility(brls::Visibility::GONE);
    addView(logo_);

    text_ = new brls::Label();
    text_->setFontSize(fontSize);
    text_->setTextColor(textColor);
    text_->setSingleLine(true);
    text_->setShrink(1.0f);
    addView(text_);

    setText("");
}

void ChannelHeading::setText(const std::string& text)
{
    text_->setText(text);
    setVisibility(text.empty() ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
}

void ChannelHeading::setLogo(const std::string& image)
{
    logo_->setImageFromMem(reinterpret_cast<const unsigned char*>(image.data()), static_cast<int>(image.size()));
    logo_->setVisibility(brls::Visibility::VISIBLE);
}

void ChannelHeading::clearLogo()
{
    logo_->setVisibility(brls::Visibility::GONE);
}

}  // namespace komono
