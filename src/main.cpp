#include <borealis.hpp>

#include <cstdlib>
#include <cstring>

#include "view/main_activity.hpp"

using namespace brls::literals;  // "..."_i18n

namespace
{

// 開発用のコマンドライン引数を処理する(PC 版向け)
//   -d : デバッグログを出す
//   -v : Borealis のデバッグ表示(レイアウト枠)を出す
void parseArguments(int argc, char* argv[])
{
    for (int i = 1; i < argc; i++)
    {
        if (std::strcmp(argv[i], "-d") == 0)
            brls::Logger::setLogLevel(brls::LogLevel::LOG_DEBUG);
        else if (std::strcmp(argv[i], "-v") == 0)
            brls::Application::enableDebuggingView(true);
    }
}

}  // namespace

int main(int argc, char* argv[])
{
    parseArguments(argc, argv);

    brls::Platform::APP_LOCALE_DEFAULT = brls::LOCALE_AUTO;

    if (!brls::Application::init())
    {
        brls::Logger::error("Unable to init Borealis application");
        return EXIT_FAILURE;
    }

    brls::Application::createWindow("komono/app/title"_i18n);
    brls::Application::getPlatform()->setThemeVariant(brls::ThemeVariant::DARK);

    // + ボタンでアプリを終了できるようにする
    brls::Application::setGlobalQuit(true);

    brls::Application::pushActivity(new komono::MainActivity());

    while (brls::Application::mainLoop())
        ;

    return EXIT_SUCCESS;
}
