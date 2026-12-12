#include "view/player_info_panel.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <utility>

#include "view/label_text.hpp"
#include "view/program_text.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr float PANEL_WIDTH = 560;
// 番組概要が長くても画質の欄を押し出さないよう、この文字数で切る
constexpr size_t DESCRIPTION_MAX_CHARS = 160;

const NVGcolor TEXT_COLOR = nvgRGB(255, 255, 255);
const NVGcolor SUB_COLOR  = nvgRGB(190, 190, 190);

brls::Label* makeLabel(float fontSize, NVGcolor color)
{
    auto* label = new brls::Label();
    label->setFontSize(fontSize);
    label->setTextColor(color);
    return label;
}

}  // namespace

PlayerInfoPanel::PlayerInfoPanel(const std::vector<std::string>& qualities)
    : brls::Box(brls::Axis::COLUMN)
    , qualities_(qualities)
{
    // 画面の右端に、上から下まで重ねる
    setPositionType(brls::PositionType::ABSOLUTE);
    setPositionTop(0);
    setPositionRight(0);
    setWidth(PANEL_WIDTH);
    setHeightPercentage(100);
    setPadding(40, 32, 32, 32);
    setBackgroundColor(nvgRGBA(0, 0, 0, 210));
    setVisibility(brls::Visibility::GONE);

    channel_ = makeLabel(20, SUB_COLOR);
    channel_->setSingleLine(true);
    addView(channel_);

    time_ = makeLabel(18, SUB_COLOR);
    time_->setMarginTop(24);
    addView(time_);

    title_ = makeLabel(26, TEXT_COLOR);
    title_->setMarginTop(8);
    addView(title_);

    description_ = makeLabel(16, SUB_COLOR);
    description_->setMarginTop(12);
    addView(description_);

    following_ = new brls::Box(brls::Axis::COLUMN);
    following_->setMarginTop(28);
    auto* followingHeader = makeLabel(16, SUB_COLOR);
    followingHeader->setText("komono/player/info/following"_i18n);
    following_->addView(followingHeader);
    followingProgram_ = makeLabel(18, TEXT_COLOR);
    followingProgram_->setMarginTop(6);
    following_->addView(followingProgram_);
    addView(following_);

    // 画質の欄と案内は下に寄せる
    auto* spacer = new brls::Box();
    spacer->setGrow(1.0f);
    addView(spacer);

    if (qualities_.empty())
    {
        // フォーカスを置ける欄が無いので、B と + を受けられるようにこの欄自身に置く
        setFocusable(true);
        setHideHighlight(true);
    }
    else
    {
        addQualityCell();
    }

    auto* hint = makeLabel(18, SUB_COLOR);
    hint->setMarginTop(16);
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

void PlayerInfoPanel::addQualityCell()
{
    qualityCell_ = new brls::SelectorCell();
    // 選んだ時点では選択肢の画面がまだ開いていて、閉じるときにフォーカスをこの欄へ戻す。
    // 知らせた先で欄を閉じて映像にフォーカスを移せるよう、画面が閉じてから知らせる
    qualityCell_->init(
        "komono/player/info/quality"_i18n, qualities_, 0,
        [this](int index) {
            if (index >= 0 && static_cast<size_t>(index) < qualities_.size())
                selectedQuality_ = qualities_[index];
        },
        [this](int) {
            const std::string quality = std::exchange(selectedQuality_, {});
            if (!quality.empty() && onQualityChange_)
                onQualityChange_(quality);
        });
    addView(qualityCell_);
}

void PlayerInfoPanel::setChannel(const api::Channel& channel)
{
    channel_->setText(channelTitle(channel));

    if (channel.programPresent)
    {
        const api::Program& program = *channel.programPresent;
        setLabelText(time_, programTime(program));
        setLabelText(title_, program.title);
        setLabelText(description_, truncateText(program.description, DESCRIPTION_MAX_CHARS));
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
    setLabelText(channel_, recordedChannelText(recorded));
    setLabelText(time_, program.startTime == 0
                            ? ""
                            : fmt::format("{} {}", programDate(program), programTimeWithLength(program)));
    setLabelText(title_, program.title);
    setLabelText(description_, truncateText(program.description, DESCRIPTION_MAX_CHARS));
    following_->setVisibility(brls::Visibility::GONE);
}

void PlayerInfoPanel::setQuality(const std::string& quality)
{
    const auto it = std::find(qualities_.begin(), qualities_.end(), quality);
    if (qualityCell_ && it != qualities_.end())
        qualityCell_->setSelection(static_cast<int>(it - qualities_.begin()), true);
}

void PlayerInfoPanel::setOnQualityChange(std::function<void(const std::string&)> handler)
{
    onQualityChange_ = std::move(handler);
}

void PlayerInfoPanel::setOnClose(std::function<void()> handler)
{
    onClose_ = std::move(handler);
}

void PlayerInfoPanel::open()
{
    setVisibility(brls::Visibility::VISIBLE);
    brls::Application::giveFocus(qualityCell_ ? static_cast<brls::View*>(qualityCell_) : this);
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
