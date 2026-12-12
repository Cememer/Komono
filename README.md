# Komono
Nintendo Switch 1/2 (HomeBrew)向け、KonomiTVクライアントアプリ。

## 初期バージョンで実装予定の機能
- 本家KonomiTVに似た操作感のある、SwitchライクのUI
  - UIライブラリにはBorealisを使用
- 各チャンネルのライブストリーミング
  - 端末で使用可能な場合、MPEG 2 / H.264 / HEVCのハードウェアデコードに対応する

### 今後実装機能の機能
- 録画ビデオ再生
- キャプチャ取得
- 番組表
- "弾幕"対応
- クロスプラットフォーム対応

### 実装するか未定の機能
- データ放送
  - Switchのブラウザアプレットの流用は困難なため、独自実装またはブラウザエンジンを移植する必要

## 技術スタック（仮）
- Borealis
  - SwitchライクのUIにする
- libmpv / FFmpeg (Switch対応)
  - Switch 1 では nvtegra (NVDEC) でハードウェアデコードする
  - Switch 2 では H.264 を本体のデコードサービス (h264_viddec) でデコードする。HEVC と MPEG-2 はソフトウェアデコード

## Credits (使用ライブラリ)
- [XITRIX/borealis](https://github.com/XITRIX/borealis) (Apache License 2.0)
  - SwitchライクのUIライブラリ。[xfangfang/borealis](https://github.com/xfangfang/borealis) をもとに Switch 2 に対応したもの。Komono で当てるパッチは `patches/borealis/` にある
- [nlohmann/json](https://github.com/nlohmann/json) 3.12.0 (MIT License)
  - KonomiTV API の JSON の読み込み、設定ファイルの読み書き
- [curl](https://curl.se/) (curl License)
  - KonomiTV API との HTTPS 通信と、ライブ配信の受信。Switch 版は devkitPro の switch-curl で、TLS は本体の SSL サービスを使う
- [FFmpeg](https://ffmpeg.org/) 7.1 (Switch 版は GPL version 3 or later の構成でビルド)
  - nvtegra のハードウェアデコードは averne 氏によるもので、[devkitPro/pacman-packages](https://github.com/devkitPro/pacman-packages/tree/master/switch/ffmpeg) のパッチを使う
  - Switch 2 の H.264 のハードウェアデコード (h264_viddec) は Souldbminer 氏によるもので、[ouncebrew/FFmpeg](https://github.com/ouncebrew/FFmpeg) のソース (Apache License 2.0) を使う
- [mpv](https://mpv.io/) 0.39.0 (libmpv、GPL 構成)
  - Switch 対応は [devkitPro/pacman-packages](https://github.com/devkitPro/pacman-packages/tree/master/switch/libmpv) のパッチを使う
- [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 2.28 (Apache License 2.0 / GPL-2.0-or-later)
- [libplacebo](https://code.videolan.org/videolan/libplacebo) (LGPL-2.1)、[libass](https://github.com/libass/libass) (ISC)

Switch 版の NRO は上記を静的にリンクするため、全体が GPLv3 になります。

## Credits (参考アプリ)
ハードウェアデコードやUIの処理は、既存のSwitchメディアアプリを参考にしています。

- [dragonflylee/Switchfin](https://github.com/dragonflylee/switchfin)
  - JellyfinのSwitch版クライアント
  - FFmpeg/libmpvの実装

## 開発環境
Docker / Docker Composeでビルド環境を用意しています。ベースは [devkitpro/devkita64](https://hub.docker.com/r/devkitpro/devkita64) です。

| サービス | 対象 | 内容 |
| --- | --- | --- |
| `switch` | Switch 1 | devkitA64 + libnx + portlibs + FFmpeg / libmpv (独自ビルド) |
| `switch2` | Switch 2 (kaiHEN) | `switch` + [ounce-devkit](https://github.com/ouncebrew/ounce-devkit) (libounce / OunceVK / libkaihen) + Switch 2 向けの FFmpeg (独自ビルド) |
| `desktop` | PC (Linux) | Debian + GLFW / OpenGL + libmpv (Debian のパッケージ)。UI・API の開発用 |

```sh
# ビルド環境の作成
docker compose build

# コンテナのシェルに入る (リポジトリは /workspace にマウントされる)
docker compose run --rm switch
docker compose run --rm switch2

# コマンドを直接実行する
docker compose run --rm switch make
```

ベースイメージのタグを固定したい場合は、環境変数 `DEVKITA64_TAG` で指定できます。

### FFmpeg / libmpv
Switch 1/2 向けの FFmpeg と libmpv は、`switch` イメージの作成時に `docker/switch/pkgbuild/` の PKGBUILD でビルドし、devkitPro 配布の `switch-ffmpeg` / `switch-libmpv` と入れ替えます。`switch2` イメージでは、さらに FFmpeg だけを `docker/switch2/pkgbuild/` のもの (同じ構成に h264_viddec を足したもの) に入れ替えます。ビルドオプションは各 PKGBUILD に記録しています。

PKGBUILD を変えたら `docker compose build switch switch2` でイメージを作り直してください。

| ライブラリ | 主な構成 |
| --- | --- |
| FFmpeg 7.1 | `--enable-gpl --enable-version3`、TLS は `--enable-mbedtls`、`--enable-nvtegra`。エンコーダ・マルチプレクサ・avdevice は外す |
| libmpv 0.39.0 | `-Dgpl=true`、OpenGL の描画 API (`-Dplain-gl`)、音声は ao_hos (audren)。SDL2・Lua・libarchive は外す |

外部のパッチやソースはリポジトリに置かず、devkitPro/pacman-packages と ouncebrew/FFmpeg の固定コミットから取得し、SHA-256 で検証します。Komono で足した修正だけを PKGBUILD と同じ場所に置きます。

### ビルド
UIライブラリの [Borealis](https://github.com/XITRIX/borealis) は `library/borealis`、JSONライブラリの [nlohmann/json](https://github.com/nlohmann/json) は `library/json` にサブモジュールとして置いています。クローン後に取得してください。Borealis内のGLFW (PC・Switch 1) とSDL3 (Switch 2) も使います。

```sh
git submodule update --init library/json
git submodule update --init --recursive library/borealis
```

Borealisへの手直しは `patches/borealis/*.patch` に置き、configure のときに自動で当てます (`cmake/KomonoPatches.cmake`)。そのためサブモジュールの作業ツリーは常に変更ありになりますが、`.gitmodules` の `ignore = dirty` で `git status` には出しません。パッチを足すときや作り直すときは、サブモジュールで変更してから `git -C library/borealis diff -- <ファイル> > patches/borealis/<番号>-<名前>.patch` で書き出します。当てられないと言われたら、`git -C library/borealis checkout -- .` でサブモジュールを戻してから configure し直してください。

CMakeのプリセットでビルドします。成果物は `build/<プリセット名>/` に出力されます。

```sh
# Switch 1: build/switch/komono.nro
docker compose run --rm switch bash -c "cmake --preset switch && cmake --build --preset switch"

# Switch 2: build/switch2/komono.nro (kaiHEN の hbmenu から起動する)
docker compose run --rm switch2 bash -c "cmake --preset switch2 && cmake --build --preset switch2"

# PC (Linux): build/desktop/komono
docker compose run --rm desktop bash -c "cmake --preset desktop && cmake --build --preset desktop"
```

PC版は、ビルドディレクトリを作業ディレクトリにして実行します。WindowsではDocker Desktop (WSL2) のWSLgを通してウィンドウが表示されます。コンテナにはD-Busのセッションバスが無いため、`dbus-run-session` 経由で起動します。

```sh
docker compose run --rm -w /workspace/build/desktop desktop dbus-run-session -- ./komono
```

Linuxホストで表示する場合は、`X11_UNIX_DIR=/tmp/.X11-unix` と、`WSLG_DIR` に空のディレクトリを指定してください。

### サーバーの設定
メイン画面の「設定」で、KonomiTVサーバーのURLを入力します。`192.168.1.10` のようにIPアドレスだけを入力すると、`https://192-168-1-10.local.konomi.tv:7000` に直して保存します。保存すると、チャンネル一覧を取得して繋がるかを確かめます。

設定は `sdmc:/switch/komono/settings.json`(PC版はビルドディレクトリ)に保存します。

HTTPSの証明書は常に検証します。Switch版はLet's Encryptのルート証明書(ISRG Root X1 / X2)をビルド環境の `ca-certificates` から取り出し、romfsの `cacerts/` に1ファイルずつ同梱します(Switchのlibcurlは1つのCAファイルに入った複数の証明書を取り込めないため)。PC版はシステムのCAを使います。

接続に失敗したときは、理由の詳細(libcurlのエラー)を画面に出します。

### チャンネル一覧
メイン画面の「テレビを見る」に、放送種別(地デジ・BS・CS など、チャンネルがある種別だけ)のタブとチャンネルの一覧を出します。

| 操作 | 内容 |
| --- | --- |
| L / R | 放送種別を切り替える(サイドバーと一覧のどちらを選んでいても効く。タッチではタブを押す) |
| 上下 / スティック | チャンネルを選ぶ |
| A | 選んだチャンネルを既定の画質で再生する |
| B | サイドバーに戻る |

番組が切り替わるため、一覧は1分ごとに取得し直します。再生中は取得せず、一覧に戻ったときに取得し直します。

### ライブ視聴
一覧でチャンネルを選ぶと、既定の画質で全画面再生します。

| 操作 | 内容 |
| --- | --- |
| 上下 | チャンネルを切り替える(一覧で選んでいた放送種別のチャンネルを、一覧と同じ順に。端からは反対の端に回る) |
| A / + | 番組情報(放送中と次の番組)と画質の切り替えの欄を開く。B か + で閉じる |
| Y | 統計を出す / 消す |
| B | 一覧に戻る |

続けて上下を押したときに途中のチャンネルのチューナーを起動しないよう、押し終えてから0.6秒待って再生を始めます。プレイヤーで選んだ画質は、プレイヤーを閉じるまでチャンネルを切り替えても引き継ぎます(既定の画質は「設定」で変えます)。

再生が始まるまでは、画面の中央に読み込みの状況を出します。KonomiTVのイベントAPI(`/api/streams/live/<チャンネルID>/<画質>/events`)で状態を受け取り、「チューナーを起動しています…」「エンコードを開始しています…」など、ブラウザ版と同じ文を出します。チューナーが足りないなどで配信できなかったときは、サーバーが返した理由を出します。

original画質(放送そのままのMPEG-2。地デジ・BSは1080iのインターレース)は、mpvの `deinterlace=auto` でインターレースを解除し、1フィールドを1フレームにして59.94fpsで再生します。解除するのはインターレースの印が付いたフレームだけで、KonomiTVが変換したH.264 / HEVCの画質(プログレッシブ)はそのままです。解除にはFFmpegの `bwdif`(`mode=send_field`)をCPUで使います(Switch 1ではnvtegraでデコードし、CPU側に写したフレームに使う)。`auto` はmpv 0.38からの値で、PC版のDockerイメージのmpv 0.35では効きません(ログに警告を出して、解除せずに再生します)。

ライブ配信(MPEG-TS)は、mpv(FFmpeg)の通信ではなくlibcurlで受信し、mpvの `stream_cb` で渡します。APIと同じく証明書を検証します。再生が始まるまでの秒数はログ(`Playback started (...s after load)`)に出します。

### テスト再生 (M1 の技術検証)
起動時にURLを指定すると、そのURLをすぐに全画面で再生します。KonomiTVのライブ配信は `https://<サーバー>/api/streams/live/<チャンネルID>/<画質>/mpegts` の形式です(例: `.../api/streams/live/gr011/1080p/mpegts`)。

- Switch: `sdmc:/switch/komono/test-url.txt` の1行目にURLを書くか、nxlinkの引数で渡す(`nxlink -s komono.nro -u <URL>`)
- PC: `./komono -u <URL>`。ビルドディレクトリの `test-url.txt` も読みます

再生中にYを押すと、左上に統計を出します(もう一度押すと消えます)。Bでメイン画面に戻ります。メイン画面ではXでもう一度再生できます。KonomiTVのライブ配信のURLなら、一覧から再生したときと同じく読み込みの状況も出します。

| 項目 | 見るところ |
| --- | --- |
| デコード | `nvtegra-copy` ならHWデコード、`ソフトウェア` ならCPUでのデコード |
| 映像 | コーデック・解像度・実際に出ているフレームレート。インターレースを解除しているときは「インターレース解除」と出て、original画質では59.94fpsになる |
| フレーム落ち | 表示・デコードで落ちたフレーム数。増え続けるならデコードか描画が間に合っていない |
| 受信速度 / 映像 | 受信速度が映像のビットレートを下回り続けるなら、無線LANの帯域が足りない |
| 先読み | 先読みできている秒数。0に近づくと止まる |
| 描画 | mpvが実際に描いた映像のフレームレートと、UIのフレームレート。遅れはUIの描画がvsyncに間に合わなかった回数(直近1秒) |
| CPU | コアごとのCPUの使用率(Switchのみ)。フレーム落ちが出るとき、どのコアも100%近いならCPU(インターレース解除など)が、余裕があるのにUIが遅れるなら描画が足りない |

統計は再生中1秒ごとに `sdmc:/switch/komono/playback-stats.csv`(PC版はビルドディレクトリ)にも追記します。

同じディレクトリに `mpv.conf` を置くと、mpvが起動時に読み、Komonoの再生の設定を上書きします。再生の設定をビルドし直さずに試すためのもので、書き方はmpvの `mpv.conf` と同じです(例: `deinterlace=no`)。メモリを多く使うため、Switchではアルバムからではなく、ゲームを起動するときにRを押したまま起動するタイトルオーバーライドでhbmenuを開いてください。

同じディレクトリに `env.txt` を置くと、1行ずつ書いた `KEY=VALUE` を起動時に環境変数へ設定します(`#` で始まる行は無視)。

### 実機をPCから調べる

`env.txt` に次のように書いて起動すると、デバッグ用のHTTPサーバーが動き、起動時の通知にアドレスが出ます。

```
KOMONO_DEBUG_PORT=8321
```

同じLANのPCから `tools/komono_debug.py` (Python 3) で、ログや再生の統計、映像を出す間隔の乱れを見たり、mpvの設定を再生したまま変えたりできます。

```bash
python tools/komono_debug.py --host <実機のIPアドレス> stats -w   # 統計を1秒ごとに出す
python tools/komono_debug.py --host <実機のIPアドレス> frames     # 映像を出す間隔を調べる
python tools/komono_debug.py --help                               # ほかのコマンド
```

認証がなく、同じLANの誰でも操作できるため、調べ終わったら `KOMONO_DEBUG_PORT` の行を消してください。

### Switch 2向けのビルド
Switch 2では、libnxの代わりにlibnx互換の `libounce` にリンクします。Makefileでは `include` 行を次のように差し替えます。

```make
include $(DEVKITPRO)/libounce/switch2_rules
```

CMakeの場合は `source $DEVKITPRO/switch2vars.sh` を実行してから `aarch64-none-elf-cmake` を使います。

GPU周りはSwitch 1と異なり、OunceVKのVulkan / EGL / OpenGL ES (`$DEVKITPRO/portlibs/switch2`) を使います。Switch 1向けの `switch-glfw` / `switch-mesa` はSwitch 2では使えません。

FFmpeg / libmpvは `switch` イメージでビルドしたもの(GPL構成、TLSはmbedTLS)を引き継ぎます。Switch 2でのハードウェアデコードは未確認で、初期版ではソフトウェアデコードでの再生確認までとします。
