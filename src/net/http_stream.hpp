#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>

namespace komono::net
{

// 終わりの無い応答 (ライブ配信の MPEG-TS や Server-Sent Events) を、届いた分から読む HTTP の GET。
// libcurl の転送は専用のスレッドで行い、受け取ったデータを決まった大きさのバッファに溜める。
// バッファが一杯のあいだは受信を止めるので、読む側が遅くてもメモリは増えない。
// read() は UI のスレッド以外から呼ぶ。cancel() と破棄はどのスレッドからでもよい。
// 破棄しても転送のスレッドの終了は待たない (libcurl が打ち切りに気づくまで最大 1 秒ほどかかるため)。
// 手放したスレッドは http_stream.cpp で預かり、終わったものから join する。
class HttpStream
{
  public:
    struct Options
    {
        long connectTimeoutSec = 10;
        // この秒数のあいだ 1 バイトも届かなければ失敗にする。
        // KonomiTV はチューナーとエンコーダーが起動するまで本文を送らないので、長めにしておく
        long stallTimeoutSec = 30;
        size_t bufferBytes   = 4 * 1024 * 1024;
    };

    explicit HttpStream(std::string url);
    HttpStream(std::string url, Options options);
    ~HttpStream();

    HttpStream(const HttpStream&)            = delete;
    HttpStream& operator=(const HttpStream&) = delete;

    // 最大 size バイトを buf に読む。データが届くまで待つ。
    // 読めたバイト数を返す。応答が終わったら 0、失敗したか cancel() されたら -1
    int64_t read(char* buf, size_t size);

    // 転送を打ち切り、待っている read() を戻す
    void cancel();

    // 失敗した理由 (libcurl のエラーなど)。read() が -1 を返した後に見る
    std::string error() const;

    // サーバーが返した HTTP のステータス。転送が終わるまでは 0
    long httpStatus() const;

    const std::string& url() const
    {
        return url_;
    }

  private:
    // 転送の状態。転送のスレッドと共有する (http_stream.cpp)
    struct Transfer;

    const std::string url_;
    std::shared_ptr<Transfer> transfer_;
    std::thread thread_;
};

// 打ち切った HttpStream の転送のスレッドが終わるのを、最大 timeoutMs ミリ秒待つ。
// globalCleanup() の前に呼び、転送中に libcurl の後始末をしないようにする
void waitForHttpStreams(int timeoutMs);

}  // namespace komono::net
