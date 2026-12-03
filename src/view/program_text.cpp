#include "view/program_text.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <ctime>

namespace komono
{

namespace
{

std::string formatClock(std::time_t time, int utcOffsetMinutes)
{
    const std::time_t local = time + static_cast<std::time_t>(utcOffsetMinutes) * 60;
    std::tm tm{};
    gmtime_r(&local, &tm);
    return fmt::format("{:02}:{:02}", tm.tm_hour, tm.tm_min);
}

}  // namespace

std::string channelTitle(const api::Channel& channel)
{
    return fmt::format("Ch.{} {}", channel.channelNumber, channel.name);
}

std::string programTime(const api::Program& program)
{
    return fmt::format("{}〜{}", formatClock(program.startTime, program.utcOffsetMinutes),
                       formatClock(program.endTime, program.utcOffsetMinutes));
}

std::string singleLine(std::string text)
{
    std::replace(text.begin(), text.end(), '\r', ' ');
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

std::string truncateText(const std::string& text, size_t maxChars)
{
    size_t chars = 0;
    for (size_t i = 0; i < text.size(); i++)
    {
        // UTF-8 の続きのバイト (10xxxxxx) は数えない
        if ((static_cast<unsigned char>(text[i]) & 0xC0) == 0x80)
            continue;
        if (chars == maxChars)
            return text.substr(0, i) + "…";
        chars++;
    }
    return text;
}

}  // namespace komono
