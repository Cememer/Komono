#include <borealis.hpp>

#include <cstdlib>
#include <memory>

#include "config/launch_options.hpp"
#include "config/settings.hpp"
#include "debug/debug_server.hpp"
#include "net/http_client.hpp"
#include "platform/display.hpp"
#include "platform/env_file.hpp"
#include "platform/platform.hpp"
#include "view/channel_list_tab.hpp"
#include "view/main_activity.hpp"
#include "view/player_activity.hpp"
#include "view/settings_tab.hpp"
#include "view/tab_bar.hpp"
#include "view/video_list_tab.hpp"

using namespace brls::literals;  // "..."_i18n

int main(int argc, char* argv[])
{
    const komono::LaunchOptions options = komono::parseLaunchOptions(argc, argv);
    if (options.debugLog)
        brls::Logger::setLogLevel(brls::LogLevel::LOG_DEBUG);
    if (options.debugView)
        brls::Application::enableDebuggingView(true);
    // 通信や mpv の読み込みのスレッドからもログを出すため
    brls::Logger::setThreadSafeLogging(true);

    // データのディレクトリの env.txt に書いた環境変数を、ウィンドウ (GL) を作る前に設定する
    komono::platform::loadEnvFile(komono::platform::dataDir() + "/env.txt");

    // 実機を PC から調べるためのサーバー。KOMONO_DEBUG_PORT が無ければ動かさない
    std::unique_ptr<komono::debug::DebugServer> debugServer = komono::debug::DebugServer::createFromEnv();

    komono::net::globalInit();
    komono::SettingsStore::shared().load();

    brls::Platform::APP_LOCALE_DEFAULT = brls::LOCALE_AUTO;

    if (!brls::Application::init())
    {
        brls::Logger::error("Unable to init Borealis application");
        return EXIT_FAILURE;
    }

    brls::Application::registerXMLView("ChannelListTab", komono::ChannelListTab::create);
    brls::Application::registerXMLView("VideoListTab", komono::VideoListTab::create);
    brls::Application::registerXMLView("SettingsTab", komono::SettingsTab::create);
    brls::Application::registerXMLView("TabBar", komono::TabBar::create);

    brls::Application::createWindow("komono/app/title"_i18n);
    brls::Application::getPlatform()->setThemeVariant(brls::ThemeVariant::DARK);
    komono::platform::configureDisplay();

    // + ボタンでアプリを終了できるようにする
    brls::Application::setGlobalQuit(true);

    brls::Application::pushActivity(new komono::MainActivity(options.testStreamUrl));

    // テスト用の URL が指定されていれば、すぐに再生する (M1 の技術検証用)
    if (!options.testStreamUrl.empty())
        brls::Application::pushActivity(
            new komono::PlayerActivity(komono::PlaybackSource::fromTestUrl(options.testStreamUrl)));

    if (debugServer)
        brls::Application::notify(fmt::format("Debug: http://{}:{}/status",
                                              brls::Application::getPlatform()->getIpAddress(), debugServer->port()));

    while (brls::Application::mainLoop())
        ;

    debugServer.reset();

    komono::net::globalCleanup();
    return EXIT_SUCCESS;
}
