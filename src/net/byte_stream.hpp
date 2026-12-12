#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace komono::net
{

// 届いた分から順に読む受信の共通の形。mpv にはこの形で渡す
class ByteStream
{
  public:
    virtual ~ByteStream() = default;

    // 最大 size バイトを buf に読む。データが届くまで待つ。
    // 読めたバイト数を返す。最後まで読んだら 0、失敗したか cancel() されたら -1
    virtual int64_t read(char* buf, size_t size) = 0;

    // 受信を打ち切り、待っている read() を戻す。別のスレッドから呼べる
    virtual void cancel() = 0;

    // 失敗した理由 (libcurl のエラーなど)。read() が -1 を返した後に見る
    virtual std::string error() const = 0;

    // サーバーが返した HTTP のステータス。分からなければ 0
    virtual long httpStatus() const = 0;
};

}  // namespace komono::net
