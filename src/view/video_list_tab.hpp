#pragma once

#include <borealis.hpp>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "api/video.hpp"
#include "view/alive_token.hpp"

namespace komono
{

struct RgbaImage;
class VideoRow;
class VideoThumbnails;

// 「ビデオを見る」タブ。録画番組を新しい順に並べ、A で選んだ録画を再生する。
// 一覧は 30 件ずつ取得し、末尾の近くまで進んだら続きを足す。
// サムネイルのテクスチャは、画面に出ている行とその前後だけに持たせる
class VideoListTab : public brls::Box
{
  public:
    VideoListTab();
    ~VideoListTab() override;

    static brls::View* create();

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
              brls::FrameContext* ctx) override;

  private:
    // 画面に出ている行の範囲 (begin 以上 end 未満)
    struct Range
    {
        size_t begin = 0;
        size_t end   = 0;
    };

    void showMessage(const std::string& text);
    void fetchNextPage();
    void appendRows(const api::RecordedProgramPage& page);
    void onVisibleRangeChanged(Range range);
    void updateThumbnails();
    void onThumbnail(int videoId, const RgbaImage* image);
    void play(size_t index);

    enum class ThumbnailState
    {
        None,     // 取得していないか、離れたので解放した
        Shown,
        Failed,   // 取得できなかった。タブを開き直すまで取得し直さない
    };

    struct Entry
    {
        api::RecordedProgram recorded;
        VideoRow* row            = nullptr;
        ThumbnailState thumbnail = ThumbnailState::None;
    };

    BRLS_BIND(brls::Label, message_, "videos/message");
    BRLS_BIND(brls::ScrollingFrame, scroll_, "videos/scroll");
    BRLS_BIND(brls::Box, list_, "videos/list");

    std::string serverUrl_;
    std::vector<Entry> entries_;                 // 並んでいる順
    std::unordered_map<int, size_t> indexById_;  // 録画の ID -> entries_ の添字
    Range visible_;
    int nextPage_      = 1;
    bool hasMore_      = true;
    bool fetching_     = false;
    bool rangePending_ = false;  // 表示の範囲が変わり、次のフレームで反映する
    std::unique_ptr<VideoThumbnails> thumbnails_;
    AliveToken aliveToken_;
};

}  // namespace komono
