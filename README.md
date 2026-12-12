# Komono
Nintendo Switch 1 / 2 (HomeBrew) 向けの、[KonomiTV](https://github.com/tsukumijima/KonomiTV) クライアントです。LAN 内の KonomiTV サーバーに接続し、Switch でテレビのライブ放送を見られます。

開発中のため、ビルド済みのファイルはまだ配布していません。使うには[自分でビルド](docs/development.md)してください。

Komono は個人が開発する非公式のアプリで、KonomiTV の開発者や任天堂とは関係ありません。

## できること
- 地デジ・BS・CS などのライブ放送の視聴
- 上下ボタンでのチャンネル切り替えと、再生中の画質の切り替え
- 放送そのままの original 画質 (MPEG-2) の再生。インターレースを解除して 59.94fps で表示する
- 番組情報 (放送中と次の番組) の表示

| 映像の形式 | Switch 1 | Switch 2 |
| --- | --- | --- |
| H.264 | ハードウェアデコード | ハードウェアデコード |
| HEVC | ハードウェアデコード | ソフトウェアデコード |
| MPEG-2 (original 画質) | ハードウェアデコード | ソフトウェアデコード |

### 今後の予定
録画の再生、キャプチャ、番組表、実況コメント (弾幕)、ほかの機種への対応を予定しています。データ放送に対応するかは未定です。

## 必要なもの
- HomeBrew を起動できる Nintendo Switch 1、または kaiHEN を導入した Switch 2
- 同じ LAN から HTTPS で接続できる KonomiTV サーバー

## 使い方
1. [ビルド](docs/development.md#ビルド)した `komono.nro` を、SD カードの `/switch/` に置きます。Switch 1 用と Switch 2 用は別のファイルです。
2. hbmenu から起動します。メモリを多く使うため、Switch ではアルバムからではなく、R を押したままゲームを起動して hbmenu を開いてください (タイトルオーバーライド)。
3. 「設定」の「サーバーの URL」に、KonomiTV サーバーのアドレスを入力します。`192.168.1.10` のように IP アドレスだけを入力すると、`https://192-168-1-10.local.konomi.tv:7000` に直して保存します。
4. 「テレビを見る」でチャンネルを選びます。

サーバーとの通信は常に HTTPS で、証明書を検証します。

### チャンネル一覧
| 操作 | 内容 |
| --- | --- |
| L / R | 放送種別を切り替える (サイドバーと一覧のどちらを選んでいても効く。タッチではタブを押す) |
| 上下 / スティック | チャンネルを選ぶ |
| A | 選んだチャンネルを既定の画質で再生する |
| B | サイドバーに戻る |
| + | アプリを終了する |

### 再生中
| 操作 | 内容 |
| --- | --- |
| 上下 | チャンネルを切り替える (一覧で選んでいた放送種別の中で、一覧と同じ順に切り替わる。端まで行くと反対の端に回る) |
| A / + | 番組情報と画質の切り替えの欄を開く。B か + で閉じる |
| Y | [統計](docs/development.md#再生の統計)を出す / 消す |
| B | 一覧に戻る |

再生中に選んだ画質は、一覧に戻るまで引き継ぎます。既定の画質は「設定」で変えられます。

### 保存するファイル
設定や記録は `sdmc:/switch/komono/` に保存します。

| ファイル | 内容 |
| --- | --- |
| `settings.json` | サーバーの URL と既定の画質 |
| `playback-stats.csv` | 再生の統計の記録。消しても構わない |

動作を調べるために、自分で置けるファイルもあります ([開発者向けの説明](docs/development.md#実機での調査))。

## 開発
ビルド環境は Docker で用意しています。手順や内部の仕組みは [docs/development.md](docs/development.md) を参照してください。

## ライセンス
**Komono のソースコードのライセンスは、まだ決めていません。**

Switch 版の `komono.nro` は、GPLv3 でビルドした FFmpeg などを静的にリンクするため、全体が GPLv3 の条件に従います。

使っているライブラリと素材の一覧、配布するときの注意は [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) にまとめています。

## 謝辞
- [tsukumijima/KonomiTV](https://github.com/tsukumijima/KonomiTV): 接続先のサーバー。画面の文言や操作感も参考にしています
- [XITRIX/borealis](https://github.com/XITRIX/borealis) と、その元の [xfangfang/borealis](https://github.com/xfangfang/borealis)、[natinusala/borealis](https://github.com/natinusala/borealis): UI ライブラリ
- [devkitPro](https://devkitpro.org/) と averne 氏: Switch 向けの開発環境と、FFmpeg / mpv の Switch 対応
- [ouncebrew](https://github.com/ouncebrew) と Souldbminer 氏: Switch 2 向けの開発環境と、H.264 のハードウェアデコード
- [dragonflylee/Switchfin](https://github.com/dragonflylee/switchfin): FFmpeg / libmpv を使った Switch アプリの参考
