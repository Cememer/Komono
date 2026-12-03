#pragma once

#include <borealis.hpp>

#include <string>

#include "player/mpv_player.hpp"
#include "player/player_stats.hpp"

namespace komono
{

// 映像の左上に重ねる、技術検証用の再生統計 (HW デコードの有無や受信速度など)
class StatsOverlay : public brls::Box
{
  public:
    StatsOverlay();

    void update(PlayerState state, const std::string& errorMessage, const PlayerStats& stats);

  private:
    brls::Label* label_ = nullptr;
};

// 再生の状態の短い表示 ("再生中" など)
std::string playerStateText(PlayerState state);

}  // namespace komono
