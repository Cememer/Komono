#pragma once

#include <functional>
#include <string>
#include <unordered_map>

namespace komono
{

// 局ロゴの画像 (バイト列) をメモリに置いておく。タブを切り替えるたびに取得し直さないようにする。
// KonomiTV はロゴを 1 か月キャッシュしてよいとしているため、アプリの起動中は取得し直さない。
// UI のスレッドからだけ使う
class LogoCache
{
  public:
    static LogoCache& shared();

    // 見つからなければ nullptr
    const std::string* find(const std::string& serverUrl, const std::string& displayChannelId) const;
    // ロゴを取り出して handler に渡す。まだ無ければサーバーから取得し、後から UI のスレッドで呼ぶ。
    // 取得できなければ呼ばない
    void request(const std::string& serverUrl, const std::string& displayChannelId,
                 std::function<void(const std::string& image)> handler);
    void put(const std::string& serverUrl, const std::string& displayChannelId, std::string image);

  private:
    static std::string key(const std::string& serverUrl, const std::string& displayChannelId);

    std::unordered_map<std::string, std::string> images_;
};

}  // namespace komono
