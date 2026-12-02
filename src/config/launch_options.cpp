#include "config/launch_options.hpp"

#include <cstring>
#include <fstream>

#include "platform/platform.hpp"

namespace komono
{

namespace
{

std::string trim(const std::string& s)
{
    const char* spaces = " \t\r\n";
    const auto begin   = s.find_first_not_of(spaces);
    if (begin == std::string::npos)
        return {};
    const auto end = s.find_last_not_of(spaces);
    return s.substr(begin, end - begin + 1);
}

// データディレクトリの test-url.txt の 1 行目を読む。無ければ空
std::string readTestUrlFile()
{
    std::ifstream file(platform::dataDir() + "/test-url.txt");
    std::string line;
    if (!file || !std::getline(file, line))
        return {};
    return trim(line);
}

}  // namespace

LaunchOptions parseLaunchOptions(int argc, char* argv[])
{
    LaunchOptions options;

    for (int i = 1; i < argc; i++)
    {
        if (std::strcmp(argv[i], "-d") == 0)
            options.debugLog = true;
        else if (std::strcmp(argv[i], "-v") == 0)
            options.debugView = true;
        else if (std::strcmp(argv[i], "-u") == 0 && i + 1 < argc)
            options.testStreamUrl = argv[++i];
    }

    if (options.testStreamUrl.empty())
        options.testStreamUrl = readTestUrlFile();

    return options;
}

}  // namespace komono
