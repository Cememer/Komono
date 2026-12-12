#pragma once

#include <string>
#include <vector>

namespace komono
{

// 再生の統計情報。HW デコードが効いているか、無線 LAN で受信が間に合っているかを見る
struct PlayerStats
{
    std::string hwdec;          // mpv が使っている HW デコードの方式。"no" や空なら使っていない
    std::string decoder;        // 使っている FFmpeg のデコーダー (例: h264、h264_viddec)
    std::string videoCodec;     // 映像のコーデック
    long long width  = 0;       // 映像の幅
    long long height = 0;       // 映像の高さ
    double fps       = 0;       // 実際に出ているフレームレート (estimated-vf-fps)。インターレース解除後の値
    bool deinterlace = false;   // インターレース解除が効いているか (deinterlace-active)
    long long frameDrops   = 0; // 表示で落ちたフレーム数 (frame-drop-count)
    long long decoderDrops = 0; // デコードで落ちたフレーム数 (decoder-frame-drop-count)
    double receiveBps    = 0;   // 受信速度 [bit/s] (cache-speed)
    double cachedSeconds = 0;   // 先読みできている秒数 (demuxer-cache-duration)
    double videoBps      = 0;   // 映像のビットレート [bit/s] (video-bitrate)

    // 再生が重いときに、CPU と描画のどちらが足りないかを見分けるための値
    double drawnFps        = 0; // mpv が実際に描いた映像のフレームレート
    double uiFps           = 0; // UI のフレームレート (60Hz の画面なら 60 前後)
    long long lateFrames   = 0; // UI の描画が vsync に間に合わなかった回数 (直近 1 秒)
    double renderAvgMs     = 0; // mpv が新しいフレームを描くのにかかった時間の平均 (直近 1 秒、ミリ秒)
    double renderMaxMs     = 0; // 同じく最大
    std::string presentInterval; // 画面に出す間隔 (例: 1/60)。分からない機種では空
    std::vector<double> cpuUsage; // コアごとの CPU の使用率 (0〜1)。測れなかったコアは負の値。PC 版は空
};

// デコードの方法
enum class DecodeMethod
{
    Software,
    MpvHwdec,         // mpv の hwdec を使う (nvtegra-copy など)
    HardwareDecoder,  // FFmpeg のデコーダー自体が HW を使う (Switch 2 の h264_viddec)。mpv の hwdec は "no" になる
};

inline DecodeMethod decodeMethod(const PlayerStats& stats)
{
    if (!stats.hwdec.empty() && stats.hwdec != "no")
        return DecodeMethod::MpvHwdec;
    return stats.decoder.find("_viddec") != std::string::npos ? DecodeMethod::HardwareDecoder : DecodeMethod::Software;
}

// CPU の使用率を、コアの順に "95/90/88" (%) の形にする。測れなかったコアは "-"
inline std::string cpuUsageText(const std::vector<double>& usage)
{
    std::string text;
    for (size_t i = 0; i < usage.size(); ++i)
    {
        if (i > 0)
            text += '/';
        text += usage[i] < 0 ? std::string("-") : std::to_string(static_cast<int>(usage[i] * 100.0 + 0.5));
    }
    return text;
}

}  // namespace komono
