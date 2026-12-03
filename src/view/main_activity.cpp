#include "view/main_activity.hpp"

#include "view/player_activity.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

MainActivity::MainActivity(std::string testStreamUrl)
    : testStreamUrl_(std::move(testStreamUrl))
{
}

void MainActivity::onContentAvailable()
{
    if (testStreamUrl_.empty())
        return;

    registerAction("komono/main/test_play"_i18n, brls::BUTTON_X, [this](brls::View*) {
        brls::Application::pushActivity(new PlayerActivity(PlaybackSource::fromTestUrl(testStreamUrl_)));
        return true;
    });
}

}  // namespace komono
