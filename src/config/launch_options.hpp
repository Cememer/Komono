#pragma once

#include <string>

namespace komono
{

// 起動時の指定(開発・技術検証用)
struct LaunchOptions
{
    bool debugLog  = false;  // -d : デバッグログを出す
    bool debugView = false;  // -v : Borealis のデバッグ表示(レイアウト枠)を出す

    // 起動してすぐ再生する URL。-u <URL> か、データディレクトリの test-url.txt の 1 行目で指定する。
    // Switch では nxlink の引数 (nxlink komono.nro -u <URL>) か、SD カードのファイルで渡す
    std::string testStreamUrl;
};

LaunchOptions parseLaunchOptions(int argc, char* argv[]);

}  // namespace komono
