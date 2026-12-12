#include "view/video_row.hpp"

#include <fmt/format.h>

#include "view/label_text.hpp"
#include "view/program_text.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float MARGIN_BOTTOM    = 4;
constexpr float THUMBNAIL_WIDTH  = 192;
constexpr float THUMBNAIL_HEIGHT = 108;

// Material Icons の "event" (カレンダー) と "schedule" (時計)。
// Borealis が Material Icons をフォールバックのフォントに入れている
constexpr const char* CALENDAR_ICON = "\uE878";
constexpr const char* CLOCK_ICON    = "\uE8B5";

brls::Label* makeLabel(float fontSize)
{
    auto* label = new brls::Label();
    label->setFontSize(fontSize);
    label->setSingleLine(true);
    return label;
}

std::string statusText(api::RecordingStatus status)
{
    switch (status)
    {
        case api::RecordingStatus::Recording:
            return "komono/videos/recording"_i18n;
        case api::RecordingStatus::AnalysisFailed:
        case api::RecordingStatus::Missing:
            return "komono/videos/unavailable"_i18n;
        case api::RecordingStatus::Recorded:
            break;
    }
    return {};
}

}  // namespace

VideoRow::VideoRow(const api::RecordedProgram& recorded)
    : brls::Box(brls::Axis::ROW)
{
    const NVGcolor subColor = brls::Application::getTheme()["brls/header/subtitle"];

    setFocusable(true);
    setHeight(PITCH - MARGIN_BOTTOM);
    setAlignItems(brls::AlignItems::CENTER);
    setPadding(0, 16, 0, 8);
    setMarginBottom(MARGIN_BOTTOM);

    // 画像が届くまでは、サムネイルの場所を暗い枠で見せる
    auto* frame = new brls::Box();
    frame->setDimensions(THUMBNAIL_WIDTH, THUMBNAIL_HEIGHT);
    frame->setShrink(0.0f);
    frame->setBackgroundColor(nvgRGBA(0, 0, 0, 80));
    thumbnail_ = new brls::Image();
    thumbnail_->setDimensions(THUMBNAIL_WIDTH, THUMBNAIL_HEIGHT);
    thumbnail_->setScalingType(brls::ImageScalingType::FIT);
    frame->addView(thumbnail_);
    addView(frame);

    auto* text = new brls::Box(brls::Axis::COLUMN);
    text->setGrow(1.0f);
    text->setShrink(1.0f);
    text->setMarginLeft(16);

    // 1・2 行目: 番組名と局名。右端に放送日と時間
    auto* heading = new brls::Box(brls::Axis::ROW);

    auto* names = new brls::Box(brls::Axis::COLUMN);
    names->setGrow(1.0f);
    names->setShrink(1.0f);
    auto* title = makeLabel(22);
    setLabelText(title, singleLine(recorded.program.title));
    names->addView(title);
    auto* channel = makeLabel(17);
    channel->setMarginTop(8);
    setLabelText(channel, recordedChannelText(recorded));
    names->addView(channel);
    heading->addView(names);

    auto* times = new brls::Box(brls::Axis::COLUMN);
    times->setShrink(0.0f);
    times->setMarginLeft(16);
    times->setAlignItems(brls::AlignItems::FLEX_END);
    const bool hasTime = recorded.program.startTime != 0;
    auto* date         = makeLabel(15);
    date->setTextColor(subColor);
    date->setMarginTop(5);
    setLabelText(date, hasTime ? fmt::format("{} {}", CALENDAR_ICON, programDate(recorded.program)) : "");
    times->addView(date);
    auto* time = makeLabel(15);
    time->setTextColor(subColor);
    time->setMarginTop(6);
    setLabelText(time, hasTime ? fmt::format("{} {}", CLOCK_ICON, programTimeWithLength(recorded.program)) : "");
    times->addView(time);
    heading->addView(times);

    text->addView(heading);

    // 3 行目: 番組概要。再生できない録画などでは、その旨を前に付ける
    auto* description = makeLabel(14);
    description->setTextColor(subColor);
    description->setMarginTop(8);
    const std::string status = statusText(recorded.status);
    setLabelText(description, status + (status.empty() ? "" : " ") + singleLine(recorded.program.description));
    text->addView(description);

    addView(text);
}

void VideoRow::setThumbnail(const RgbaImage& image)
{
    thumbnail_->innerSetImage(nvgCreateImageRGBA(brls::Application::getNVGContext(), image.width, image.height, 0,
                                                 image.pixels.data()));
}

void VideoRow::clearThumbnail()
{
    thumbnail_->clear();
}

void VideoRow::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
                    brls::FrameContext* ctx)
{
    // 一覧には数百行が並ぶことがあるので、画面の外の行は中身を描かない
    if (y + height < 0 || y > brls::Application::contentHeight)
        return;
    brls::Box::draw(vg, x, y, width, height, style, ctx);
}

}  // namespace komono
