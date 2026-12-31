# Komono
Nintendo Switch 1 / 2 (HomeBrew) 向けの、[KonomiTV](https://github.com/tsukumijima/KonomiTV)クライアント。

LAN内のKonomiTVサーバーに接続し、Switchでテレビのライブ放送と録画を見られます。

Komono は個人が開発する非公式のアプリで、KonomiTV の開発者や任天堂とは関係ありません。

## できること
- 地デジ・BS・CS などのライブ放送の視聴
- 録画の再生。一時停止・早送り・巻き戻しができ、途中でやめた録画は続きから見られる
- HEVC/H.264/オリジナル画質での再生 (機種による)
  - MPEG-2はインターレース解除に対応
- 番組情報 (放送中と次の番組) の表示

### デコード対応形式
| 映像の形式 | Switch 1 | Switch 2 |
| --- | --- | --- |
| H.264 | ハードウェアデコード | ハードウェアデコード |
| HEVC | ハードウェアデコード | ソフトウェアデコード |
| MPEG-2 (original 画質) | ハードウェアデコード | ソフトウェアデコード |

### 今後の予定
録画の検索、番組表、字幕機能

現状ではSwitchのOS内ブラウザエンジンにアクセスできないため、データ放送への対応は未定です。

## 必要なもの
- HomeBrewを起動できる Nintendo Switch 1、または kaiHEN を導入した Switch 2
- 同じLANからHTTPSで接続できる KonomiTV サーバー

## 使い方
1. `komono.nro`を、SDカードの `/switch/` に置きます。Switch1用とSwitch2用は別のファイルです。
2. hbmenuから起動します。メモリを多く使うため、アルバムからではなく、**Rを押したまま**ゲームを起動する方法でhbmenuを開いてください (タイトルオーバーライド)。
3. 「設定」の「サーバーの URL」に、KonomiTV サーバーのアドレスを入力します。`192.168.1.10` のように IP アドレスだけを入力すると、`https://192-168-1-10.local.konomi.tv:7000` に自動修正されます。
4. 「テレビを見る」でチャンネルを、「ビデオを見る」で録画を選びます。

サーバーとの通信は本家同様HTTPSで、証明書は検証されます。

### チャンネル一覧
| 操作 | 内容 |
| --- | --- |
| L / R | 放送種別切り替え |
| 上下 / スティック | チャンネルを選ぶ |
| A | 選んだチャンネルを、設定の「テレビの画質」で再生する |
| B | サイドバーに戻る |
| + | アプリを終了する |

### テレビの再生中
| 操作 | 内容 |
| --- | --- |
| 上下 | チャンネルを切り替える (一覧で選んでいた放送種別の中で、一覧と同じ順に切り替わる。端まで行くと反対の端に回る) |
| X | 画質を選ぶ |
| A / + | 番組情報と[統計](docs/development.md#再生の統計)を出す。B か + で閉じる |
| Y | 統計だけを画面の左上に出す / 消す |
| B | 一覧に戻る |

画質を選ぶ画面では、L / R で映像の形式 (AVC / H.264、HEVC / H.265、Original) を切り替えます。再生中に選んだ画質は、一覧に戻るまで引き継ぎます。既定の画質は「設定」の「テレビの画質」で変えられます。

### 録画の一覧
新しい順に並びます。下へ進むと、古い録画を続けて読み込みます。

| 操作 | 内容 |
| --- | --- |
| 上下 / スティック | 録画を選ぶ |
| A | 選んだ録画を、設定の「ビデオの画質」で再生する。前に途中まで見ていれば続きから始まる |
| B | サイドバーに戻る |

### 録画の再生中
| 操作 | 内容 |
| --- | --- |
| A | 一時停止 / 再開 |
| L / R、スティックの左右 | 10 秒戻る / 進む |
| 十字ボタンの左右 | 30 秒戻る / 進む |
| X | 画質を選ぶ |
| + | 番組情報と[統計](docs/development.md#再生の統計)を出す。B か + で閉じる |
| Y | 統計だけを画面の左上に出す / 消す |
| B | 一覧に戻る |

離れた位置へ移ると、サーバーがそこから変換し直すため、数秒待ちます。移る先は、選んだ位置より最大 6 秒ほど手前になります。

＊録画ではオリジナル画質は選べません(本家側が非対応)

### 保存するファイル
設定や記録は `sdmc:/switch/komono/` に保存します。

| ファイル | 内容 |
| --- | --- |
| `settings.json` | サーバーの URL、テレビ・ビデオの画質、開発用設定 |
| `video-positions.json` | 録画を見ていた位置 (新しいものから 200 件)。消すと、すべて最初から始まる |
| `playback-stats.csv` | 再生の統計の記録。「開発用設定」でオンにしたときだけ作る。消しても構わない |

動作を調べるために、開発用のファイルもあります ([開発者向けの説明](docs/development.md#実機での調査))。

## 開発
ビルド環境は Docker で用意しています。手順や内部の仕組みは [docs/development.md](docs/development.md) を参照してください。

## ライセンス
コードベースは`MIT LICENCE`です。

ただし、Switch 版は、GPLv3でビルドしたFFmpegなどを静的にリンクするため、全体がGPLv3の条件に従います。

組み込んでいるソフトウェアの一覧とライセンスの原文は、アプリの「設定」の一番下にある「ライセンス」で読めます。

## 謝辞
- [tsukumijima/KonomiTV](https://github.com/tsukumijima/KonomiTV): 本家様。画面の文言や操作感も参考にしています
- [XITRIX/borealis](https://github.com/XITRIX/borealis) と、その元の [xfangfang/borealis](https://github.com/xfangfang/borealis)、[natinusala/borealis](https://github.com/natinusala/borealis): Switch Like な UIライブラリ
- [devkitPro](https://devkitpro.org/) と averne 氏: Switch 向けの開発環境と、FFmpeg / mpv の Switch 対応
- [ouncebrew](https://github.com/ouncebrew) と Souldbminer 氏: Switch 2 向けの開発環境と、H.264 のハードウェアデコード
- [dragonflylee/Switchfin](https://github.com/dragonflylee/switchfin): FFmpeg / libmpv を使った Switch アプリの参考
