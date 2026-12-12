#include "platform/env_file.hpp"

#include <cstdlib>
#include <fstream>

#include <borealis/core/logger.hpp>

namespace komono::platform
{

namespace
{

std::string trim(const std::string& text)
{
    const size_t begin = text.find_first_not_of(" \t\r");
    if (begin == std::string::npos)
        return {};
    const size_t end = text.find_last_not_of(" \t\r");
    return text.substr(begin, end - begin + 1);
}

}  // namespace

void loadEnvFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file)
        return;

    std::string line;
    while (std::getline(file, line))
    {
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue;

        const size_t equal = line.find('=');
        if (equal == std::string::npos || equal == 0)
        {
            brls::Logger::warning("env: ignored line in {}: {}", path, line);
            continue;
        }
        const std::string key   = trim(line.substr(0, equal));
        const std::string value = trim(line.substr(equal + 1));
        setenv(key.c_str(), value.c_str(), 1);
        brls::Logger::info("env: {}={}", key, value);
    }
}

}  // namespace komono::platform
