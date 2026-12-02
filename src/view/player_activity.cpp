#include "view/player_activity.hpp"

#include <fmt/format.h>

#include "platform/platform.hpp"
#include "player/mpv_player.hpp"
#include "player/stats_recorder.hpp"
#include "view/video_view.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

constexpr brls::Time STATS_INTERVAL_MS = 1000;

std::string stateText(PlayerState state)
{
    switch (state)
    {
        case PlayerState::Idle:
            return "komono/player/state/idle"_i18n;
        case PlayerState::Loading:
            return "komono/player/state/loading"_i18n;
        case PlayerState::Playing:
            return "komono/player/state/playing"_i18n;
        case PlayerState::Ended:
            return "komono/player/state/ended"_i18n;
        case PlayerState::Error:
            return "komono/player/state/error"_i18n;
    }
    return {};
}

}  // namespace

PlayerActivity::PlayerActivity(std::string url)
    : url_(std::move(url))
    , player_(std::make_unique<MpvPlayer>())
{
    platform::ensureDataDir();
    recorder_ = std::make_unique<StatsRecorder>(platform::dataDir() + "/playback-stats.csv");
}

PlayerActivity::~PlayerActivity()
{
    statsTimer_.stop();
    brls::Application::getPlatform()->disableScreenDimming(false);
}

brls::View* PlayerActivity::createContentView()
{
    auto* root = new brls::Box(brls::Axis::COLUMN);
    root->setBackgroundColor(nvgRGB(0, 0, 0));

    auto* video = new VideoView(*player_);
    video->setGrow(1.0f);
    root->addView(video);

    // 統計は映像の左上に、半透明の枠に入れて重ねる
    statsBox_ = new brls::Box(brls::Axis::COLUMN);
    statsBox_->setPositionType(brls::PositionType::ABSOLUTE);
    statsBox_->setPositionTop(16);
    statsBox_->setPositionLeft(16);
    statsBox_->setWidth(560);
    statsBox_->setPadding(8, 12, 8, 12);
    statsBox_->setBackgroundColor(nvgRGBA(0, 0, 0, 160));

    statsLabel_ = new brls::Label();
    statsLabel_->setFontSize(16);
    statsLabel_->setTextColor(nvgRGB(255, 255, 255));
    statsBox_->addView(statsLabel_);
    root->addView(statsBox_);

    return root;
}

void PlayerActivity::onContentAvailable()
{
    registerAction("komono/player/back"_i18n, brls::BUTTON_B, [](brls::View*) {
        brls::Application::popActivity();
        return true;
    });
    registerAction("komono/player/stats"_i18n, brls::BUTTON_Y, [this](brls::View*) {
        showStats_ = !showStats_;
        statsBox_->setVisibility(showStats_ ? brls::Visibility::VISIBLE : brls::Visibility::INVISIBLE);
        return true;
    });

    // 再生中は画面が暗くならないようにする
    brls::Application::getPlatform()->disableScreenDimming(true, "Playing live stream", "Komono");

    if (!player_->isValid())
    {
        statsLabel_->setText(stateText(PlayerState::Error));
        return;
    }

    recorder_->begin(url_);
    player_->load(url_);

    statsTimer_.setCallback([this] { updateStats(); });
    statsTimer_.start(STATS_INTERVAL_MS);
    updateStats();
}

void PlayerActivity::updateStats()
{
    PlayerStats stats = player_->stats();
    if (player_->state() == PlayerState::Playing)
        recorder_->record(stats);

    if (showStats_)
        statsLabel_->setText(formatStats(stats));
}

std::string PlayerActivity::formatStats(const PlayerStats& s) const
{
    std::string text = stateText(player_->state());
    if (player_->state() == PlayerState::Error && !player_->errorMessage().empty())
        text += fmt::format(" ({})", player_->errorMessage());

    const std::string hwdec = (s.hwdec.empty() || s.hwdec == "no") ? "komono/player/stats_sw"_i18n : s.hwdec;
    text += fmt::format("\n{}: {}", "komono/player/stats_decoder"_i18n, hwdec);
    text += fmt::format("\n{}: {} {}x{} {:.2f}fps", "komono/player/stats_video"_i18n, s.videoCodec, s.width,
                        s.height, s.fps);
    text += fmt::format("\n{}: {} / {}", "komono/player/stats_drops"_i18n, s.frameDrops, s.decoderDrops);
    text += fmt::format("\n{}: {:.2f} Mbps ({}: {:.2f} Mbps)", "komono/player/stats_receive"_i18n,
                        s.receiveBps / 1e6, "komono/player/stats_bitrate"_i18n, s.videoBps / 1e6);
    text += fmt::format("\n{}: {:.1f}s", "komono/player/stats_cache"_i18n, s.cachedSeconds);
    return text;
}

}  // namespace komono
