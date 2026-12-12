#include "player/stats_recorder.hpp"

#include <borealis.hpp>

namespace komono
{

StatsRecorder::StatsRecorder(const std::string& path)
{
    file_ = std::fopen(path.c_str(), "a");
    if (!file_)
        brls::Logger::warning("Cannot open stats file: {}", path);
}

StatsRecorder::~StatsRecorder()
{
    if (file_)
        std::fclose(file_);
}

void StatsRecorder::begin(const std::string& url)
{
    start_ = std::chrono::steady_clock::now();
    if (!file_)
        return;

    std::fprintf(file_, "# %s\n", url.c_str());
    std::fprintf(file_,
                 "elapsed_s,hwdec,decoder,codec,width,height,fps,deinterlace,frame_drops,decoder_drops,"
                 "receive_kbps,cached_s,video_kbps,drawn_fps,ui_fps,late_frames,render_avg_ms,render_max_ms,"
                 "present_interval,cpu_pct\n");
    std::fflush(file_);
}

void StatsRecorder::record(const PlayerStats& s)
{
    if (!file_)
        return;

    double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start_).count();
    std::fprintf(file_, "%.1f,%s,\"%s\",\"%s\",%lld,%lld,%.2f,%d,%lld,%lld,%.0f,%.2f,%.0f,%.2f,%.2f,%lld,%.2f,%.2f,%s,%s\n",
                 elapsed, s.hwdec.c_str(), s.decoder.c_str(), s.videoCodec.c_str(), s.width, s.height, s.fps,
                 s.deinterlace ? 1 : 0, s.frameDrops, s.decoderDrops, s.receiveBps / 1000.0, s.cachedSeconds,
                 s.videoBps / 1000.0, s.drawnFps, s.uiFps, s.lateFrames, s.renderAvgMs,
                 s.renderMaxMs, s.presentInterval.c_str(), cpuUsageText(s.cpuUsage).c_str());
    // 電源を切られても残るよう、1 行ごとに書き出す
    std::fflush(file_);
}

}  // namespace komono
