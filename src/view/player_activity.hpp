#pragma once

#include <borealis.hpp>

#include <memory>
#include <string>

namespace komono
{

class MpvPlayer;
class StatsRecorder;
struct PlayerStats;

// 1 つの URL を全画面で再生する画面。
// M1 の技術検証用に、HW デコードの有無や受信速度などの統計を重ねて表示し、CSV にも残す。
//   B: 戻る / Y: 統計の表示を切り替える
class PlayerActivity : public brls::Activity
{
  public:
    explicit PlayerActivity(std::string url);
    ~PlayerActivity() override;

    brls::View* createContentView() override;
    void onContentAvailable() override;

  private:
    void updateStats();
    std::string formatStats(const PlayerStats& stats) const;

    std::string url_;
    std::unique_ptr<MpvPlayer> player_;
    std::unique_ptr<StatsRecorder> recorder_;

    brls::Box* statsBox_     = nullptr;
    brls::Label* statsLabel_ = nullptr;
    brls::RepeatingTimer statsTimer_;
    bool showStats_ = true;
};

}  // namespace komono
