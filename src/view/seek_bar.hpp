#pragma once

#include <borealis.hpp>

#include <string>

namespace komono
{

// 録画の再生画面の下に重ねる、番組名・再生位置・長さと操作の案内。
// 操作したときと一時停止中に出す (出し入れは呼び出し側で決める)
class SeekBar : public brls::Box
{
  public:
    SeekBar();

    void setTitle(const std::string& title);
    void setPaused(bool paused);
    void setProgress(double position, double duration);

  private:
    class StateIcon;

    brls::Label* title_       = nullptr;
    StateIcon* state_         = nullptr;
    brls::Label* position_    = nullptr;
    brls::Rectangle* elapsed_ = nullptr;
    brls::Label* duration_    = nullptr;
    brls::Label* hint_        = nullptr;
};

}  // namespace komono
