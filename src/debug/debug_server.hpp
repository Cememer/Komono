#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

#include "debug/http_server.hpp"

namespace komono::debug
{

// 実機の状態を、同じ LAN の PC から調べるためのサーバー (使い方は tools/komono_debug.py)。
// 認証はないので、設定で選んだときだけ動かす。ポートは環境変数 KOMONO_DEBUG_PORT (env.txt に書ける) で変えられる。
// メインスレッドから使う。
//
//   GET  /status              アプリと画面の状態
//   GET  /log?since=N         番号 N より後のログ
//   POST /log?level=debug     ログの細かさ (info / debug)。mpv のログには、次に再生を始めたときから効く
//   POST /display?fps=120,60&vrr=1  表示の設定 (Switch 2 だけ)
// 再生中に使えるものは player_routes.hpp を参照
class DebugServer
{
  public:
    static DebugServer& shared();

    // 動いていれば何もしない
    void start();
    // サーバーのスレッドが終わるまで待つ。アプリを終了する前に必ず呼ぶ
    void stop();

    // PC から開くアドレス
    std::string url() const;

  private:
    DebugServer() = default;

    HttpResponse handle(const HttpRequest& request);
    HttpResponse dispatchOnMainThread(const HttpRequest& request);

    uint16_t port_ = 0;
    std::atomic<bool> stopping_{false};
    std::unique_ptr<HttpServer> server_;
};

}  // namespace komono::debug
