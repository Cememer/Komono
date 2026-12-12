#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "debug/http_server.hpp"
#include "debug/log_buffer.hpp"

namespace komono::debug
{

// 実機の状態を、同じ LAN の PC から調べるためのサーバー (使い方は tools/komono_debug.py)。
// 認証はないので、環境変数 KOMONO_DEBUG_PORT (env.txt に書ける) でポートを指定したときだけ動かす。
//
//   GET  /status              アプリと画面の状態
//   GET  /log?since=N         番号 N より後のログ
//   POST /log?level=debug     ログの細かさ (info / debug)。mpv のログには、次に再生を始めたときから効く
//   POST /display?fps=120,60&vrr=1  表示の設定 (Switch 2 だけ)
// 再生中に使えるものは player_routes.hpp を参照
class DebugServer
{
  public:
    // KOMONO_DEBUG_PORT が無い、または正しくなければ nullptr
    static std::unique_ptr<DebugServer> createFromEnv();

    explicit DebugServer(uint16_t port);

    uint16_t port() const { return port_; }

  private:
    HttpResponse handle(const HttpRequest& request);

    const uint16_t port_;
    LogBuffer& log_;
    // スレッドがほかのメンバーを使うので、最後に作って最初に止める
    HttpServer server_;
};

}  // namespace komono::debug
