#pragma once

#include <string>
#include <utility>
#include <vector>

// 機種ごとの差分(保存先、CA 証明書、HW デコードの設定、OpenGL の関数取得)をまとめる。
// 他の層はここを通して機種の違いを扱い、__SWITCH__ などを直接見ない。
namespace komono::platform
{

// 機種名(ログ用)
const char* name();

// 設定やログを置くディレクトリ。末尾に / は付けない
std::string dataDir();

// dataDir() が無ければ作る
void ensureDataDir();

// HTTPS の証明書の検証に足す CA 証明書 (PEM を 1 つずつ置いたディレクトリ) のパス。
// 空ならシステムの CA だけを使う
std::string caCertsDir();

// mpv に渡す機種ごとのオプション(HW デコードの方式・対象コーデックなど)
std::vector<std::pair<std::string, std::string>> mpvOptions();

// 映像を描く前に、前のフレームの GPU の処理が終わるのを毎回待つ必要があるか。
// Switch 2 の GL (Zink) は、UI が画面の表示より 4 フレームほど先まで進む。映像のテクスチャを更新するときに
// 溜まった分をまとめて待たされ、映像の間隔が UI の 1 フレームと 7 フレームの繰り返しになって、カクついて見える
bool needsGpuSyncBeforeVideo();

// OpenGL の関数のアドレスを返す。mpv の描画 API に渡す
void* getGLProcAddress(const char* name);

}  // namespace komono::platform
