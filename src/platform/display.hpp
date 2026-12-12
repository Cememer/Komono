#pragma once

#include <string>

// 画面の表示 (リフレッシュレート、VRR、表示の間隔) の設定と状態。いまは Switch 2 だけが対象
namespace komono::platform
{

// ウィンドウを作った後に呼ぶ。Switch 2 では画面の更新 (120Hz / 60Hz) ごとに表示するよう頼む。
// 調査用に、環境変数で設定を変えられる (env.txt で設定する)。
//   KOMONO_VRR=0|1        VRR (可変リフレッシュレート) を切る / 使う
//   KOMONO_FPS=<a>,<b>    120Hz のときに a fps、60Hz のときに b fps で表示する (既定は 120,60)
void configureDisplay();

// 画面が 120Hz のときと 60Hz のときの、表示のフレームレートを決める。対応していない機種では何もせず false を返す
bool setFrameRates(unsigned at120Hz, unsigned at60Hz, bool vrr);

// 表示の間隔 (例: "1/60")。分からない機種では空
std::string presentIntervalText();

}  // namespace komono::platform
