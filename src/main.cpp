#include <borealis.hpp>

#include <cstdlib>

#include "config/launch_options.hpp"
#include "config/settings.hpp"
#include "debug/debug_server.hpp"
#include "debug/log_buffer.hpp"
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
    // デバッグ用サーバーは設定から途中で動かせるが、ログの購読はほかのスレッドが動く前にしかできない
    komono::debug::LogBuffer::shared();

    // データのディレクトリの env.txt に書いた環境変数を、ウィンドウ (GL) を作る前に設定する
    komono::platform::loadEnvFile(komono::platform::dataDir() + "/env.txt");

    komono::net::globalInit();
    komono::SettingsStore::shared().load();

    brls::Platform::APP_LOCALE_DEFAULT = brls::LOCALE_AUTO;

    if (!brls::Application::init())
    {
        brls::Logger::error("Unable to init Borealis application");
        return EXIT_FAILURE;
    }

    // 実機を PC から調べるためのサーバー。画面を作る途中で止まってもログを読めるように、先に動かす
    auto& debugServer           = komono::debug::DebugServer::shared();
    const bool startDebugServer = komono::SettingsStore::shared().get().debugServer;
    if (startDebugServer)
        debugServer.start();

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

    // 認証がないので、動いていることを起動のたびに知らせる
    if (startDebugServer)
        brls::Application::notify(brls::getStr("komono/settings/debug_server_started", debugServer.url()));

    while (brls::Application::mainLoop())
        ;

    debugServer.stop();

    komono::net::globalCleanup();
    return EXIT_SUCCESS;
}
