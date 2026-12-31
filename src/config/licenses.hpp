#pragma once

#include <string>
#include <vector>

namespace komono
{

// アプリに組み込んだソフトウェア 1 件のライセンス
struct License
{
    std::string name;     // ソフトウェアの名前
    std::string license;  // ライセンスの種類
    std::string file;     // 原文のファイル名
};

// ビルド時に集めたライセンスの一覧 (cmake/KomonoLicenses.cmake)。読めなければ空
std::vector<License> loadLicenses();

// ライセンスの原文。読めなければ空
std::string loadLicenseText(const License& license);

}  // namespace komono
