#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace komono
{

// UI の 1 フレームの記録。1 秒ごとの平均では見えない、映像を出す間隔の乱れを調べるのに使う
struct FrameRecord
{
    int64_t timeUs         = 0;      // 描き始めた時刻 (steady_clock、マイクロ秒)
    bool newFrame          = false;  // mpv が新しい映像のフレームを描いたか
    int32_t renderUs       = 0;      // mpv の描画にかかった時間
    bool hasTarget         = false;  // targetOffsetUs が分かるか
    int32_t targetOffsetUs = 0;      // mpv が決めた表示予定時刻 - 描き始めた時刻。負なら予定より遅れている
};

// 直近のフレームの記録。古いものから上書きする。メインスレッドだけで使う
class FrameTrace
{
  public:
    void add(const FrameRecord& record)
    {
        records_[next_] = record;
        next_           = (next_ + 1) % CAPACITY;
        if (size_ < CAPACITY)
            ++size_;
    }

    // 古い順に返す
    std::vector<FrameRecord> snapshot() const
    {
        std::vector<FrameRecord> result;
        result.reserve(size_);
        for (size_t i = 0; i < size_; ++i)
            result.push_back(records_[(next_ + CAPACITY - size_ + i) % CAPACITY]);
        return result;
    }

  private:
    // 120fps で 20 秒分
    static constexpr size_t CAPACITY = 2400;

    std::array<FrameRecord, CAPACITY> records_{};
    size_t next_ = 0;
    size_t size_ = 0;
};

}  // namespace komono
