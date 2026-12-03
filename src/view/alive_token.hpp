#pragma once

#include <atomic>
#include <memory>

namespace komono
{

// 画面 (View) が消えたかを、別のスレッドの処理や後から届く結果の側で確かめるための印。
// View のメンバーに持ち、brls::async / brls::sync に渡す処理には watch() の結果を持たせる。
//   auto alive = aliveToken_.watch();
//   brls::sync([this, alive] { if (!*alive) return; ... });
class AliveToken
{
  public:
    AliveToken()
        : alive_(std::make_shared<std::atomic<bool>>(true))
    {
    }

    ~AliveToken()
    {
        *alive_ = false;
    }

    AliveToken(const AliveToken&)            = delete;
    AliveToken& operator=(const AliveToken&) = delete;

    std::shared_ptr<const std::atomic<bool>> watch() const
    {
        return alive_;
    }

  private:
    std::shared_ptr<std::atomic<bool>> alive_;
};

}  // namespace komono
