#pragma once

#include <string>

namespace komono
{

// 再生の統計情報。HW デコードが効いているか、無線 LAN で受信が間に合っているかを見る
struct PlayerStats
{
    std::string hwdec;          // 使っている HW デコードの方式。"no" や空ならソフトウェアデコード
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
};

}  // namespace komono
