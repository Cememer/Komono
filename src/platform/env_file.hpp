#pragma once

#include <string>

namespace komono::platform
{

// path のファイルに 1 行ずつ書いた KEY=VALUE を環境変数に設定する。
// グラフィックスドライバー (Mesa) の設定などを、ビルドし直さずに実機で試すために使う。
// ドライバーは初期化のときに環境変数を読むので、ウィンドウを作る前に呼ぶ。
// ファイルが無ければ何もしない。空の行と # で始まる行は読み飛ばす
void loadEnvFile(const std::string& path);

}  // namespace komono::platform
