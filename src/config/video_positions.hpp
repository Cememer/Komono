#pragma once

#include <string>
#include <vector>

namespace komono
{

// 録画をどこまで見たか。続きから再生するために、データディレクトリの video-positions.json に保存する。
// 新しく見た順に並べ、古いものから消す。UI のスレッドからだけ使う
class VideoPositions
{
  public:
    static VideoPositions& shared();

    // 見ていた位置 (秒)。無ければ 0
    double find(const std::string& serverUrl, int videoId);
    void put(const std::string& serverUrl, int videoId, double seconds);
    void erase(const std::string& serverUrl, int videoId);

  private:
    struct Entry
    {
        std::string serverUrl;
        int videoId    = 0;
        double seconds = 0;
    };

    // 最初に使うときに 1 回だけ読む
    void load();
    void save() const;
    // 取り除いたら true
    bool remove(const std::string& serverUrl, int videoId);

    bool loaded_ = false;
    std::vector<Entry> entries_;  // 新しく見た順
};

}  // namespace komono
