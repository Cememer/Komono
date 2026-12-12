#pragma once

#include <borealis.hpp>

#include "api/video.hpp"
#include "view/webp_image.hpp"

namespace komono
{

// 録画の一覧の 1 行。左にサムネイル、右に番組の情報を出す
//   番組名                        📅 2026/12/12
//   Ch: 111 局名           🕒 22:30〜23:00 (30分)
//   番組概要 (1 行に収まるよう省略する)
class VideoRow : public brls::Box
{
  public:
    // 行の間隔も含めた高さ。どの行も同じ
    static constexpr float PITCH = 128;

    explicit VideoRow(const api::RecordedProgram& recorded);

    void setThumbnail(const RgbaImage& image);
    // サムネイルのテクスチャを解放する
    void clearThumbnail();

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

  private:
    brls::Image* thumbnail_ = nullptr;
};

}  // namespace komono
