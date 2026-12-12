#include "debug/log_buffer.hpp"

#include <ctime>

#include <borealis/core/logger.hpp>

namespace komono::debug
{

namespace
{

const char* levelName(brls::LogLevel level)
{
    switch (level)
    {
        case brls::LogLevel::LOG_ERROR:
            return "ERROR";
        case brls::LogLevel::LOG_WARNING:
            return "WARNING";
        case brls::LogLevel::LOG_INFO:
            return "INFO";
        case brls::LogLevel::LOG_DEBUG:
            return "DEBUG";
        case brls::LogLevel::LOG_VERBOSE:
            return "VERBOSE";
    }
    return "";
}

}  // namespace

LogBuffer& LogBuffer::shared()
{
    // 終了の途中までほかのスレッドがログを出すので、破棄も購読の解除もしない
    static LogBuffer* buffer = [] {
        auto* created = new LogBuffer();
        brls::Logger::getLogEvent()->subscribe(
            [created](brls::Logger::TimePoint time, brls::LogLevel level, std::string message) {
                // Logger がロックを持ったまま呼ぶので、localtime() の結果はほかのログと競合しない
                const std::time_t seconds = std::chrono::system_clock::to_time_t(time);
                const auto ms =
                    std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count() % 1000;
                created->add(fmt::format("{:%H:%M:%S}.{:03d} {} {}", *std::localtime(&seconds), ms, levelName(level),
                                         message));
            });
        return created;
    }();
    return *buffer;
}

void LogBuffer::add(std::string text)
{
    std::lock_guard<std::mutex> lock(mutex_);
    lines_.push_back({++lastNumber_, std::move(text)});
    if (lines_.size() > MAX_LINES)
        lines_.pop_front();
}

std::string LogBuffer::textSince(uint64_t since) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::string text;
    for (const Line& line : lines_)
    {
        if (line.number > since)
            text += std::to_string(line.number) + ' ' + line.text + '\n';
    }
    return text;
}

}  // namespace komono::debug
