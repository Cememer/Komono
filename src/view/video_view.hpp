#pragma once

#include <borealis.hpp>

namespace komono
{

class MpvPlayer;

// mpv の映像を描く View。
// mpv で FBO のテクスチャに描き、そのテクスチャを nanovg の画像として表示する。
// Borealis の描画(nanovg)と同じ GL コンテキストを使うので、Switch と PC で同じ仕組みで動く。
class VideoView : public brls::View
{
  public:
    explicit VideoView(MpvPlayer& player);
    ~VideoView() override;

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

  private:
    // 描画先の大きさが変わったら FBO を作り直す。作り直したら true
    bool ensureFramebuffer(NVGcontext* vg, int width, int height);
    void releaseFramebuffer();

    MpvPlayer& player_;

    NVGcontext* vg_       = nullptr;
    unsigned int fbo_     = 0;
    unsigned int texture_ = 0;
    int image_            = 0;  // nanovg の画像 ID
    int fbWidth_          = 0;
    int fbHeight_         = 0;
};

}  // namespace komono
