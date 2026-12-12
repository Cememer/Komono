#include "view/player_info_panel.hpp"

#include <fmt/format.h>

#include <utility>

#include "view/channel_heading.hpp"
#include "view/label_text.hpp"
#include "view/program_text.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float PANEL_WIDTH = 560;
// 番組概要が長くても下の欄を押し出さないよう、この文字数で切る。テレビでは次の番組も出すので短くする
constexpr size_t LIVE_DESCRIPTION_MAX_CHARS     = 120;
constexpr size_t RECORDED_DESCRIPTION_MAX_CHARS = 160;

const NVGcolor TEXT_COLOR = nvgRGB(255, 255, 255);
const NVGcolor SUB_COLOR  = nvgRGB(190, 190, 190);

// 縦に並べる項目が多いので、行の間隔は項目ごとに詰める
brls::Label* makeLabel(float fontSize, NVGcolor color, float lineHeight)
{
    auto* label = new brls::Label();
    label->setFontSize(fontSize);
    label->setTextColor(color);
    label->setLineHeight(lineHeight);
    return label;
}

}  // namespace

PlayerInfoPanel::PlayerInfoPanel()
    : brls::Box(brls::Axis::COLUMN)
{
    // 画面の右端に、上から下まで重ねる
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionTop(0);
    setPositionRight(0);
    setWidth(PANEL_WIDTH);
    setHeightPercentage(100);
    setPadding(32, 32, 24, 32);
    setBackgroundColor(nvgRGBA(0, 0, 0, 210));
    setVisibility(brls::Visibility::GONE);
    // 中にフォーカスを置ける欄が無いので、B と + を受けられるようにこの欄自身に置く
    setFocusable(true);
    setHideHighlight(true);

    channel_ = new ChannelHeading(20, SUB_COLOR);
    addView(channel_);

    time_ = makeLabel(18, SUB_COLOR, 1.4f);
    time_->setMarginTop(14);
    addView(time_);

    title_ = makeLabel(24, TEXT_COLOR, 1.3f);
    title_->setMarginTop(6);
    addView(title_);

    // 番組名が長いときなど、それでも高さが足りなければ、概要を縮める
    description_ = makeLabel(16, SUB_COLOR, 1.45f);
    description_->setMarginTop(8);
    description_->setShrink(1.0f);
    addView(description_);

    following_ = new brls::Box(brls::Axis::COLUMN);
    following_->setMarginTop(16);
    auto* followingHeader = makeLabel(16, SUB_COLOR, 1.4f);
    followingHeader->setText("komono/player/info/following"_i18n);
    following_->addView(followingHeader);
    followingProgram_ = makeLabel(17, TEXT_COLOR, 1.4f);
    followingProgram_->setMarginTop(5);
    following_->addView(followingProgram_);
    addView(following_);

    // 統計と案内は下に寄せる
    auto* spacer = new brls::Box();
    spacer->setGrow(1.0f);
    addView(spacer);

    auto* statsHeader = makeLabel(16, SUB_COLOR, 1.4f);
    statsHeader->setMarginTop(16);
    statsHeader->setText("komono/player/stats"_i18n);
    addView(statsHeader);

    stats_ = makeLabel(14, TEXT_COLOR, 1.4f);
    stats_->setMarginTop(5);
    addView(stats_);

    auto* hint = makeLabel(18, SUB_COLOR, 1.4f);
    hint->setMarginTop(12);
    hint->setText(fmt::format("{} {}", brls::Hint::getKeyIcon(brls::BUTTON_B, true), "komono/player/info/close"_i18n));
    addView(hint);

    const auto closeAction = [this](brls::View*) {
        close();
        if (onClose_)
            onClose_();
        return true;
    };
    registerAction("komono/player/info/close"_i18n, brls::BUTTON_B, closeAction);
    registerAction("komono/player/info/close"_i18n, brls::BUTTON_START, closeAction);
}

void PlayerInfoPanel::setChannel(const api::Channel& channel)
{
    channel_->setText(channelTitle(channel));

    if (channel.programPresent)
    {
        const api::Program& program = *channel.programPresent;
        setLabelText(time_, programTime(program));
        setLabelText(title_, program.title);
        setLabelText(description_, truncateText(program.description, LIVE_DESCRIPTION_MAX_CHARS));
    }
    else
    {
        setLabelText(time_, "");
        setLabelText(title_, "komono/channels/no_program"_i18n);
        setLabelText(description_, "");
    }

    if (channel.programFollowing)
    {
        const api::Program& program = *channel.programFollowing;
        followingProgram_->setText(fmt::format("{}  {}", programTime(program), program.title));
        following_->setVisibility(brls::Visibility::VISIBLE);
    }
    else
    {
        following_->setVisibility(brls::Visibility::GONE);
    }
}

void PlayerInfoPanel::setRecorded(const api::RecordedProgram& recorded)
{
    const api::Program& program = recorded.program;
    channel_->setText(recordedChannelText(recorded));
    setLabelText(time_, program.startTime == 0
                            ? ""
                            : fmt::format("{} {}", programDate(program), programTimeWithLength(program)));
    setLabelText(title_, program.title);
    setLabelText(description_, truncateText(program.description, RECORDED_DESCRIPTION_MAX_CHARS));
    following_->setVisibility(brls::Visibility::GONE);
}

void PlayerInfoPanel::setLogo(const std::string& image)
{
    channel_->setLogo(image);
}

void PlayerInfoPanel::clearLogo()
{
    channel_->clearLogo();
}

void PlayerInfoPanel::setStats(const std::string& text)
{
    setLabelText(stats_, text);
}

void PlayerInfoPanel::setOnClose(std::function<void()> handler)
{
    onClose_ = std::move(handler);
}

void PlayerInfoPanel::open()
{
    setVisibility(brls::Visibility::VISIBLE);
    brls::Application::giveFocus(this);
}

void PlayerInfoPanel::close()
{
    setVisibility(brls::Visibility::GONE);
}

bool PlayerInfoPanel::isOpen()
{
    return getVisibility() == brls::Visibility::VISIBLE;
}

}  // namespace komono
