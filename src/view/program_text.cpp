#include "view/program_text.hpp"

#include <fmt/format.h>

#include <borealis.hpp>

#include <algorithm>
#include <ctime>

namespace komono
{

namespace
{

// サーバーが返した時差での日時にする
std::tm localTime(std::time_t time, int utcOffsetMinutes)
{
    const std::time_t local = time + static_cast<std::time_t>(utcOffsetMinutes) * 60;
    std::tm tm{};
    gmtime_r(&local, &tm);
    return tm;
}

std::string formatClock(std::time_t time, int utcOffsetMinutes)
{
    const std::tm tm = localTime(time, utcOffsetMinutes);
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

std::string programTimeWithLength(const api::Program& program)
{
    const long long minutes = (program.endTime - program.startTime + 30) / 60;
    return fmt::format("{} ({})", programTime(program), brls::getStr("komono/videos/minutes", minutes));
}

std::string programDate(const api::Program& program)
{
    const std::tm tm = localTime(program.startTime, program.utcOffsetMinutes);
    return fmt::format("{:04}/{:02}/{:02}", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

std::string recordedChannelText(const api::RecordedProgram& recorded)
{
    if (recorded.channelName.empty())
        return {};
    return fmt::format("Ch: {} {}", recorded.channelNumber, recorded.channelName);
}

std::string formatPosition(double seconds)
{
    const auto total = static_cast<long long>(std::max(0.0, seconds));
    if (total >= 3600)
        return fmt::format("{}:{:02}:{:02}", total / 3600, total / 60 % 60, total % 60);
    return fmt::format("{}:{:02}", total / 60, total % 60);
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
