#pragma once

#include <string>

namespace komono::platform
{

// データのディレクトリの中のファイルを、text の内容に置き換える。
// 書き込みの途中で止まっても前の内容が壊れないよう、一時ファイルに書いてから置き換える。
// 失敗したらログに残して false を返す
bool replaceFile(const std::string& path, const std::string& text);

}  // namespace komono::platform
