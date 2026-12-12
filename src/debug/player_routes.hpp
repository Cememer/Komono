#pragma once

#include <functional>

#include "player/player_stats.hpp"

namespace komono
{
class MpvPlayer;
}

namespace komono::debug
{

// 再生画面を開いているあいだだけ、デバッグサーバーに再生の情報を足す。
//
//   GET  /stats                      直近 1 秒の統計
//   GET  /frames                     UI の 1 フレームごとの記録 (CSV、直近 20 秒ほど)
//   GET  /mpv?names=avsync,video-sync  mpv のプロパティを読む
//   POST /mpv?name=...&value=...     mpv のプロパティを変える
class PlayerRoutes
{
  public:
    // player は PlayerRoutes より長く残すこと
    PlayerRoutes(MpvPlayer& player, std::function<PlayerStats()> latestStats);
    ~PlayerRoutes();

    PlayerRoutes(const PlayerRoutes&)            = delete;
    PlayerRoutes& operator=(const PlayerRoutes&) = delete;
};

}  // namespace komono::debug
