#pragma once

#include <mutex>
#include <string>

struct mpv_handle;

namespace komono
{

// mpv に http / https の URL を、FFmpeg の通信ではなく libcurl (net::HttpStream) で読ませる。
// Switch の FFmpeg の通信 (mbedTLS) を使わずに済み、証明書も API と同じ方法で検証できる。
// mpv には「komono://<元の URL>」の形で渡し、mpv_stream_cb_add_ro() で登録した読み込み処理が受け取る。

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

// mpv_initialize() の後に 1 回呼ぶ。sink は mpv を破棄するまで残しておく。登録できたら true
bool registerCurlStreamProtocol(mpv_handle* mpv, StreamErrorSink* sink);

// http / https の URL を、libcurl で読む URL にする。それ以外 (ファイルなど) はそのまま返す
std::string toCurlStreamUrl(const std::string& url);

}  // namespace komono
