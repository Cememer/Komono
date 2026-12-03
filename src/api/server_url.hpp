#pragma once

#include <string>

namespace komono::api
{

// KonomiTV の既定のポート
constexpr int DEFAULT_PORT = 7000;

// 入力されたサーバーの URL を、API の呼び出しに使える形に整える。使えない入力なら空を返す。
//   - 前後の空白と末尾の / を取る
//   - スキームが無ければ https を付ける。http は https に置き換える (KonomiTV は HTTPS で使う)
//   - ホストが IPv4 アドレスなら、KonomiTV の証明書が使える x-x-x-x.local.konomi.tv の形にする
//   - *.local.konomi.tv でポートが無ければ 7000 を付ける
// 例: "192.168.1.10" -> "https://192-168-1-10.local.konomi.tv:7000"
std::string normalizeServerUrl(const std::string& input);

}  // namespace komono::api
