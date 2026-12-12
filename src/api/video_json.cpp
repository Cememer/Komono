#include "api/video_json.hpp"

#include "api/datetime.hpp"
#include "api/json_util.hpp"

namespace komono::api
{

namespace
{

using nlohmann::json;

RecordingStatus parseStatus(const std::string& name)
{
    if (name == "Recording")
        return RecordingStatus::Recording;
    if (name == "AnalysisFailed")
        return RecordingStatus::AnalysisFailed;
    if (name == "Missing")
        return RecordingStatus::Missing;
    return RecordingStatus::Recorded;
}

RecordedProgram parseRecordedProgram(const json& object)
{
    RecordedProgram recorded;
    recorded.id = object.at("id").get<int>();

    const json& video = object.at("recorded_video");
    recorded.status   = parseStatus(valueOr<std::string>(video, "status", ""));
    recorded.duration = valueOr<double>(video, "duration", 0);

    Program& program    = recorded.program;
    program.title       = valueOr<std::string>(object, "title", "");
    program.description = valueOr<std::string>(object, "description", "");
    int endOffset       = 0;
    if (!parseIsoDateTime(valueOr<std::string>(object, "start_time", ""), program.startTime,
                          program.utcOffsetMinutes) ||
        !parseIsoDateTime(valueOr<std::string>(object, "end_time", ""), program.endTime, endOffset))
        program.startTime = program.endTime = 0;

    if (const auto it = object.find("channel"); it != object.end() && it->is_object())
    {
        recorded.displayChannelId = valueOr<std::string>(*it, "display_channel_id", "");
        recorded.channelNumber    = valueOr<std::string>(*it, "channel_number", "");
        recorded.channelName      = valueOr<std::string>(*it, "name", "");
    }
    return recorded;
}

}  // namespace

std::optional<RecordedProgramPage> parseRecordedProgramPage(const std::string& text, std::string& error)
{
    try
    {
        const json root = json::parse(text);
        RecordedProgramPage page;
        page.total = root.at("total").get<int>();
        for (const json& item : root.at("recorded_programs"))
            page.programs.push_back(parseRecordedProgram(item));
        return page;
    }
    catch (const json::exception& e)
    {
        error = e.what();
        return std::nullopt;
    }
}

}  // namespace komono::api
