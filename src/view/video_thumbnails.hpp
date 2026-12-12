#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "view/webp_image.hpp"

namespace komono
{

// 録画のサムネイルを別のスレッドで取得してデコードする。
// 取得した WebP はアプリの起動中メモリに残し、同じ録画は取得し直さない (1 枚 10 KB ほど)。
// UI のスレッドから使う
class VideoThumbnails
{
  public:
    // UI のスレッドから呼ばれる。取得やデコードに失敗したら image は nullptr
    using Handler = std::function<void(int videoId, const RgbaImage* image)>;

    VideoThumbnails(std::string serverUrl, Handler handler);
    ~VideoThumbnails();

    VideoThumbnails(const VideoThumbnails&)            = delete;
    VideoThumbnails& operator=(const VideoThumbnails&) = delete;

    // これから取得する録画を、先に欲しい順に渡す。まだ始めていない前の分は取りやめる
    void request(std::vector<int> videoIds);

  private:
    // 取得のスレッドと共有する (video_thumbnails.cpp)
    struct State;

    std::shared_ptr<State> state_;
};

}  // namespace komono
