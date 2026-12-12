// glad は他の GL ヘッダーより先に読む必要がある
#include <glad/glad.h>

// Borealis と同じ GL の版で nanovg の GL バックエンドの関数を使う
#if defined(USE_GL2)
#define NANOVG_GL2
#elif defined(USE_GLES2)
#define NANOVG_GLES2
#elif defined(USE_GLES3)
#define NANOVG_GLES3
#else
#define NANOVG_GL3
#endif
#include <nanovg.h>
#include <nanovg_gl.h>

#include "view/video_view.hpp"

#include "platform/platform.hpp"
#include "player/mpv_player.hpp"

namespace komono
{

namespace
{

int createImageFromTexture(NVGcontext* vg, GLuint texture, int width, int height)
{
    // テクスチャは VideoView が消すので、nanovg には消させない
    const int flags = NVG_IMAGE_NODELETE;
#if defined(NANOVG_GL2)
    return nvglCreateImageFromHandleGL2(vg, texture, width, height, flags);
#elif defined(NANOVG_GLES2)
    return nvglCreateImageFromHandleGLES2(vg, texture, width, height, flags);
#elif defined(NANOVG_GLES3)
    return nvglCreateImageFromHandleGLES3(vg, texture, width, height, flags);
#else
    return nvglCreateImageFromHandleGL3(vg, texture, width, height, flags);
#endif
}

// mpv の描画や FBO の作成で GL の状態が変わるので、Borealis (nanovg) が使っている状態を戻す。
// nanovg はバインド中のテクスチャなどを覚えていて、同じものなら再バインドを省くため、戻しておく必要がある
class GLStateGuard
{
  public:
    GLStateGuard()
    {
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer_);
        glGetIntegerv(GL_VIEWPORT, viewport_);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture_);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture_);
        glGetIntegerv(GL_CURRENT_PROGRAM, &program_);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBuffer_);
#if defined(NANOVG_GL3) || defined(NANOVG_GLES3)
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vertexArray_);
#endif
    }

    ~GLStateGuard()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        glViewport(viewport_[0], viewport_[1], viewport_[2], viewport_[3]);
        glActiveTexture(activeTexture_);
        glBindTexture(GL_TEXTURE_2D, texture_);
        glUseProgram(program_);
        glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer_);
#if defined(NANOVG_GL3) || defined(NANOVG_GLES3)
        glBindVertexArray(vertexArray_);
#endif
    }

  private:
    GLint framebuffer_ = 0;
    GLint viewport_[4] = {};
    GLint activeTexture_ = GL_TEXTURE0;
    GLint texture_       = 0;
    GLint program_       = 0;
    GLint arrayBuffer_   = 0;
    GLint vertexArray_   = 0;
};

}  // namespace

VideoView::VideoView(MpvPlayer& player)
    : player_(player)
{
    // 操作(戻る・統計の表示切り替え)を受けるためにフォーカスを持つ。枠は出さない
    setFocusable(true);
    setHideHighlight(true);
    setBackgroundColor(nvgRGB(0, 0, 0));
}

VideoView::~VideoView()
{
    releaseFramebuffer();
}

void VideoView::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style /*style*/,
                     brls::FrameContext* /*ctx*/)
{
    // mpv のイベント(状態の変化・ログ)はメインスレッドで毎フレーム処理する
    player_.processEvents();

    // 論理座標から実際の画素数に直す
    const float scale = brls::Application::windowScale *
                        brls::Application::getPlatform()->getVideoContext()->getScaleFactor();
    const int pixelWidth  = static_cast<int>(width * scale);
    const int pixelHeight = static_cast<int>(height * scale);
    if (pixelWidth <= 0 || pixelHeight <= 0)
        return;

    {
        GLStateGuard guard;
        const bool resized = ensureFramebuffer(vg, pixelWidth, pixelHeight);
        if (platform::needsGpuSyncBeforeVideo())
            glFinish();
        player_.render(fbo_, pixelWidth, pixelHeight, resized);
    }

    // 読み込み中やエラーのときは、FBO に残っている前の配信 (チャンネルを切り替える前) の映像を出さない
    if (!image_ || player_.state() != PlayerState::Playing)
        return;

    NVGpaint paint = nvgImagePattern(vg, x, y, width, height, 0, image_, 1.0f);
    nvgBeginPath(vg);
    nvgRect(vg, x, y, width, height);
    nvgFillPaint(vg, paint);
    nvgFill(vg);
}

bool VideoView::ensureFramebuffer(NVGcontext* vg, int width, int height)
{
    if (fbo_ && width == fbWidth_ && height == fbHeight_)
        return false;

    releaseFramebuffer();

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        brls::Logger::error("Video framebuffer is incomplete ({}x{})", width, height);

    vg_       = vg;
    image_    = createImageFromTexture(vg, texture_, width, height);
    fbWidth_  = width;
    fbHeight_ = height;
    brls::Logger::debug("Video framebuffer: {}x{}", width, height);
    return true;
}

void VideoView::releaseFramebuffer()
{
    if (image_ && vg_)
        nvgDeleteImage(vg_, image_);
    if (fbo_)
        glDeleteFramebuffers(1, &fbo_);
    if (texture_)
        glDeleteTextures(1, &texture_);

    image_    = 0;
    fbo_      = 0;
    texture_  = 0;
    fbWidth_  = 0;
    fbHeight_ = 0;
}

}  // namespace komono
