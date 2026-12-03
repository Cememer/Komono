#include "view/channel_row.hpp"

#include <fmt/format.h>

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float ROW_HEIGHT  = 80;
constexpr float LOGO_WIDTH  = 96;
constexpr float LOGO_HEIGHT = 54;

// 番組の時刻を、サーバーが返した時差のまま "14:00" の形にする
std::string formatClock(std::time_t time, int utcOffsetMinutes)
{
    const std::time_t local = time + static_cast<std::time_t>(utcOffsetMinutes) * 60;
    std::tm tm{};
    gmtime_r(&local, &tm);
    return fmt::format("{:02}:{:02}", tm.tm_hour, tm.tm_min);
}

std::string programText(const api::Channel& channel)
{
    if (!channel.programPresent)
        return "komono/channels/no_program"_i18n;

    const api::Program& program = *channel.programPresent;
    return fmt::format("{}〜{}  {}", formatClock(program.startTime, program.utcOffsetMinutes),
                       formatClock(program.endTime, program.utcOffsetMinutes), program.title);
}

brls::Label* makeLabel(const std::string& text, float fontSize)
{
    auto* label = new brls::Label();
    label->setText(text);
    label->setFontSize(fontSize);
    label->setSingleLine(true);
    return label;
}

}  // namespace

ChannelRow::ChannelRow(const api::Channel& channel)
    : brls::Box(brls::Axis::ROW)
{
    setFocusable(true);
    setHeight(ROW_HEIGHT);
    setAlignItems(brls::AlignItems::CENTER);
    setPadding(0, 16, 0, 16);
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

    text->addView(makeLabel(fmt::format("Ch.{} {}", channel.channelNumber, channel.name), 20));

    auto* program = makeLabel(programText(channel), 16);
    program->setTextColor(brls::Application::getTheme()["brls/text_disabled"]);
    program->setMarginTop(6);
    text->addView(program);

    addView(text);
}

void ChannelRow::setLogo(const std::string& image)
{
    logo_->setImageFromMem(reinterpret_cast<const unsigned char*>(image.data()), static_cast<int>(image.size()));
}

}  // namespace komono
