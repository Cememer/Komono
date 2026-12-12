#pragma once

#include <map>
#include <mutex>
#include <string>
#include <vector>

struct mpv_handle;

namespace komono
{

// mpv に http / https の URL を、FFmpeg の通信ではなく libcurl (net::HttpStream) で読ませる。
// Switch の FFmpeg の通信 (mbedTLS) を使わずに済み、証明書も API と同じ方法で検証できる。
// mpv には「komono://<元の URL>」の形で渡し、mpv_stream_cb_add_ro() で登録した読み込み処理が受け取る。
// 録画の配信は多数のセグメントに分かれているので、URL の並びを SegmentLists に預け、その番号を渡す。

// 受信に失敗した理由を、mpv の読み込みのスレッドから MpvPlayer に渡す入れ物。
// mpv はストリームの失敗を「ファイルの形式が分からない」などとしか伝えないため、こちらで理由を残す
class StreamErrorSink
{
  public:
    void set(std::string error);
    // 残っている理由を返し、空にする
    std::string take();

  private:
    std::mutex mutex_;
    std::string error_;
};

// これから読むセグメントの URL の並び。mpv が開くまで預かる
class SegmentLists
{
  public:
    // 並びを預け、mpv に渡す URL (komono://segments/<番号>) を返す
    std::string add(std::vector<std::string> urls);
    // 預けた並びを取り出す。無ければ空
    std::vector<std::string> take(const std::string& id);

  private:
    std::mutex mutex_;
    std::map<std::string, std::vector<std::string>> lists_;
    unsigned int lastId_ = 0;
};

// 読み込みの処理と MpvPlayer が共有するもの
struct StreamContext
{
    StreamErrorSink errors;
    SegmentLists segments;
};

// mpv_initialize() の後に 1 回呼ぶ。context は mpv を破棄するまで残しておく。登録できたら true
bool registerCurlStreamProtocol(mpv_handle* mpv, StreamContext* context);

// http / https の URL を、libcurl で読む URL にする。それ以外 (ファイルなど) はそのまま返す
std::string toCurlStreamUrl(const std::string& url);

}  // namespace komono
