#include "view/channel_row.hpp"

#include <fmt/format.h>

#include "view/label_text.hpp"
#include "view/program_text.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float ROW_HEIGHT  = 100;
constexpr float LOGO_WIDTH  = 112;
constexpr float LOGO_HEIGHT = 63;

// Material Icons の "schedule" (時計)。Borealis が Material Icons をフォールバックのフォントに入れている
constexpr const char* CLOCK_ICON = "";

brls::Label* makeLabel(float fontSize)
{
    auto* label = new brls::Label();
    label->setFontSize(fontSize);
    label->setSingleLine(true);
    return label;
}

}  // namespace

ChannelRow::ChannelRow(const api::Channel& channel)
    : brls::Box(brls::Axis::ROW)
{
    const NVGcolor subColor = brls::Application::getTheme()["brls/header/subtitle"];

    setFocusable(true);
    setHeight(ROW_HEIGHT);
    setAlignItems(brls::AlignItems::CENTER);
    setPadding(0, 20, 0, 16);
    setMarginBottom(4);

    logo_ = new brls::Image();
    logo_->setWidth(LOGO_WIDTH);
    logo_->setHeight(LOGO_HEIGHT);
    logo_->setScalingType(brls::ImageScalingType::FIT);
    addView(logo_);

    auto* text = new brls::Box(brls::Axis::COLUMN);
    text->setGrow(1.0f);
    text->setShrink(1.0f);
    text->setMarginLeft(20);
    text->setJustifyContent(brls::JustifyContent::CENTER);

    // 1 行目: チャンネル名と、右端に放送時間
    auto* heading = new brls::Box(brls::Axis::ROW);
    heading->setAlignItems(brls::AlignItems::CENTER);

    name_ = makeLabel(20);
    name_->setGrow(1.0f);
    name_->setShrink(1.0f);
    heading->addView(name_);

    time_ = makeLabel(16);
    time_->setTextColor(subColor);
    time_->setMarginLeft(16);
    time_->setShrink(0.0f);
    heading->addView(time_);

    text->addView(heading);

    title_ = makeLabel(18);
    title_->setMarginTop(6);
    text->addView(title_);

    description_ = makeLabel(14);
    description_->setTextColor(subColor);
    description_->setMarginTop(6);
    text->addView(description_);

    addView(text);

    update(channel);
}

void ChannelRow::update(const api::Channel& channel)
{
    name_->setText(channelTitle(channel));

    if (!channel.programPresent)
    {
        setLabelText(time_, "");
        setLabelText(title_, "komono/channels/no_program"_i18n);
        setLabelText(description_, "");
        return;
    }

    const api::Program& program = *channel.programPresent;
    setLabelText(time_, fmt::format("{} {}", CLOCK_ICON, programTime(program)));
    setLabelText(title_, program.title);
    setLabelText(description_, singleLine(program.description));
}

void ChannelRow::setLogo(const std::string& image)
{
    logo_->setImageFromMem(reinterpret_cast<const unsigned char*>(image.data()), static_cast<int>(image.size()));
}

}  // namespace komono
