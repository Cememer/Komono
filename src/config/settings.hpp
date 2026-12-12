#pragma once

#include <string>

namespace komono
{

// ユーザーの設定。データディレクトリの settings.json に JSON で保存する
struct Settings
{
    std::string serverUrl;       // api::normalizeServerUrl() で整えたもの。未設定なら空
    std::string defaultQuality;  // テレビの再生に使う画質 (KonomiTV の画質名)
    std::string videoQuality;    // ビデオ (録画) の再生に使う画質。original は選べない

    // 開発用
    bool statsCsv    = false;  // 再生の統計を playback-stats.csv に残す
    bool debugServer = false;  // PC から調べるためのサーバー (debug::DebugServer) を動かす
};

// アプリ全体で共有する設定を持つ。UI のスレッドからだけ使う。
class SettingsStore
{
  public:
    static SettingsStore& shared();

    // 設定ファイルを読む。無い・読めないときは既定値にする
    void load();

    // 設定を置き換えてファイルに保存する。保存に失敗したら false を返す (メモリ上の値は置き換わる)
    bool update(const Settings& settings);

    const Settings& get() const
    {
        return settings_;
    }

  private:
    SettingsStore();

    Settings settings_;
};

}  // namespace komono
