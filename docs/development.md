# 開発者向けの説明
ビルドの手順、内部の仕組み、実機での調べ方をまとめています。アプリの使い方は [README](../README.md) を参照してください。

## ビルド環境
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
docker compose run --rm switch aarch64-none-elf-gcc --version
```

コンパイラー (devkitA64) とportlibsは、ベースイメージに入っている版をそのまま使います。`pkg.devkitpro.org` がGitHub Actionsからの接続を断ることがあるため、`dkp-pacman` での更新はしません。版を変えたいときは、ベースイメージのタグを環境変数 `DEVKITA64_TAG` で指定してください。

## ビルド
UIライブラリの [Borealis](https://github.com/XITRIX/borealis) は `library/borealis`、JSONライブラリの [nlohmann/json](https://github.com/nlohmann/json) は `library/json` にサブモジュールとして置いています。クローン後に取得してください。ウィンドウと入力には、PCではBorealisに同梱のGLFW、Switch 1ではdevkitProの `switch-glfw`、Switch 2ではBorealisに同梱のSDL3を使います。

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

### リソースと証明書
Komonoの `resources/` に、Borealis付属のアイコン画像とMaterial Iconsを足してromfsに入れます(`cmake/KomonoResources.cmake`)。Switch版の文字は本体の共有フォントで表示します。

HTTPSの証明書を検証するため、Switch版はLet's Encryptのルート証明書(ISRG Root X1 / X2)をビルド環境の `ca-certificates` から取り出し、romfsの `cacerts/` に1ファイルずつ同梱します(Switchのlibcurlは1つのCAファイルに入った複数の証明書を取り込めないため)。PC版はシステムのCAを使います。

### ライセンスの表示
設定画面の一番下の「ライセンス」では、アプリに組み込んだソフトウェアの一覧と、ライセンスの原文を読めます。原文はconfigureのときに `cmake/KomonoLicenses.cmake` の一覧に従って集め、リソースの `licenses/` に入れます。一覧はSwitch 1版・Switch 2版・PC版で異なります。

原文は、サブモジュールやビルド環境に入っているものを使います。どちらにも付いていないものだけを、配布元から写してリポジトリの `licenses/` に置いています。原文のファイルが見つからないとconfigureが止まります。

リンクするライブラリを足したり外したりしたときは、`cmake/KomonoLicenses.cmake` の一覧も直してください。一覧に書き忘れても、エラーにはなりません。

## GitHub Actions
ブランチかタグをpushするたびに、Switch 1版とSwitch 2版のNROをビルドします(`.github/workflows/build.yml`)。ビルドしたNROは、GitHubの「Actions」で実行結果を開くと、下の「Artifacts」から7日間ダウンロードできます。

| ファイル | 対象 |
| --- | --- |
| `komono-switch1.nro` | Switch 1 |
| `komono-switch2.nro` | Switch 2 |

ビルド環境のイメージはGitHubのキャッシュに残し、次から使い回します。`docker/` を変えたときやキャッシュが消えたときは、FFmpegとlibmpvからビルドし直すので時間がかかります。

### リリース
タグをpushすると、ビルドが終わったあとに、タグ名を題名、タグの本文を説明文にしたリリースを作り、2つのNROを添付します。アプリに表示されるバージョンはタグと連動しないので、先に `CMakeLists.txt` の `project(Komono VERSION ...)` を変えておいてください。

```sh
git tag -a v0.1.0 --cleanup=whitespace   # エディタで本文を書く (Markdown が使える)
git push origin v0.1.0
```

`--cleanup=whitespace` を付けないと、`#` で始まる行(Markdownの見出し)がコメントとして消えます。付けたときは、エディタに最初から入っている `#` の案内文を自分で消してください。`-a` を付けずに作ったタグでは、コミットメッセージが説明文になります。

## FFmpeg / libmpv
Switch 1/2 向けの FFmpeg と libmpv は、`switch` イメージの作成時に `docker/switch/pkgbuild/` の PKGBUILD でビルドし、devkitPro 配布の `switch-ffmpeg` / `switch-libmpv` と入れ替えます。`switch2` イメージでは、さらに FFmpeg だけを `docker/switch2/pkgbuild/` のもの (同じ構成に h264_viddec を足したもの) に入れ替えます。ビルドオプションは各 PKGBUILD に記録しています。

PKGBUILD を変えたら `docker compose build switch switch2` でイメージを作り直してください。

| ライブラリ | 主な構成 |
| --- | --- |
| FFmpeg 7.1 | `--enable-gpl --enable-version3`、TLS は `--enable-mbedtls`、`--enable-nvtegra`。エンコーダ・マルチプレクサ・avdevice は外す |
| libmpv 0.39.0 | `-Dgpl=true`、OpenGL の描画 API (`-Dplain-gl`)、音声は ao_hos (audren)。SDL2・Lua・libarchive は外す |

外部のパッチやソースはリポジトリに置かず、devkitPro/pacman-packages と ouncebrew/FFmpeg の固定コミットから取得し、SHA-256 で検証します。Komono で足した修正だけを PKGBUILD と同じ場所に置きます。

## Switch 2
libnxの代わりに、libnx互換の `libounce` にリンクします。描画にはOunceVK (`$DEVKITPRO/portlibs/switch2`) のEGL / OpenGLを使います。これはMesaのVulkanドライバーNVKの上で、ZinkがOpenGLを変換するものです。Switch 1向けの `switch-glfw` / `switch-mesa` は使えないので、ウィンドウと入力にはSDL3を使います。

FFmpeg以外のportlibs(libmpv、curl、mbedTLSなど)は、Switch 1向けにビルドしたものをそのままリンクします。

### 描画
XITRIX版BorealisはSwitch 2ではVulkanで描きますが、libmpvにはVulkanの描画APIがありません。そのため、パッチ(`patches/borealis/0001-switch2-opengl.patch`)でOpenGLに切り替えています。

ZinkのGLは、待たせないとUIの描画が表示より数フレーム先に進みます。すると映像のテクスチャを更新するときに溜まった分をまとめて待たされ、映像がカクつきます。これを防ぐため、映像を描く前に毎フレーム `glFinish()` でGPUを待ちます(`platform::needsGpuSyncBeforeVideo()`)。

表示のフレームレートは、手持ちの120Hzの画面では120fps、60HzのTVでは60fpsにします(`src/platform/display.cpp`)。

### デコード
H.264は、本体のデコードサービスを使うFFmpegのデコーダー `h264_viddec` でデコードします。いまの `h264_viddec` が対応するのはH.264だけなので、HEVCとMPEG-2はソフトウェアでデコードします。

## 内部の仕組み
### サーバーとの通信
APIの通信と、ライブ配信・録画の受信には、libcurlを使います。Switch版のlibcurl (devkitProの `switch-curl`) は、TLSに本体のSSLサービスを使います。Mbed TLSはFFmpegが使います。

設定画面でIPアドレスだけを入力すると、`https://<-でつないだIPアドレス>.local.konomi.tv:7000` に直します。接続に失敗したときは、理由の詳細(libcurlのエラー)を画面に出します。

番組が切り替わるため、チャンネル一覧は1分ごとに取得し直します。再生中は取得せず、一覧に戻ったときに取得し直します。

ライブ配信(MPEG-TS)は、mpv(FFmpeg)の通信ではなくlibcurlで受信し、mpvの `stream_cb` で渡します。APIと同じく証明書を検証します。再生が始まるまでの秒数はログ(`Playback started (...s after load)`)に出します。

### 再生の開始
続けて上下を押したときに途中のチャンネルのチューナーを起動しないよう、押し終えてから0.6秒待って再生を始めます。

再生が始まるまでは、画面の中央に局ロゴ・チャンネル名・番組名と、読み込みの状況を出します。番組名は、まず一覧で取得したものを出し、チャンネルを切り替えたときは取得し直して差し替えます。KonomiTVのイベントAPI(`/api/streams/live/<チャンネルID>/<画質>/events`)で状態を受け取り、「チューナーを起動しています…」「エンコードを開始しています…」など、ブラウザ版と同じ文を出します。チューナーが足りないなどで配信できなかったときは、サーバーが返した理由を出します。

### original画質
original画質(放送そのままのMPEG-2。地デジ・BSは1080iのインターレース)は、mpvの `deinterlace=auto` でインターレースを解除し、1フィールドを1フレームにして59.94fpsで再生します。解除するのはインターレースの印が付いたフレームだけで、KonomiTVが変換したH.264 / HEVCの画質(プログレッシブ)はそのままです。解除にはFFmpegの `bwdif`(`mode=send_field`)をCPUで使います(Switch 1ではnvtegraでデコードし、CPU側に写したフレームに使う)。`auto` はmpv 0.38からの値で、PC版のDockerイメージのmpv 0.35では効きません(ログに警告を出して、解除せずに再生します)。

### 録画の再生
KonomiTVは録画をHLS(約6秒ごとのMPEG-TSのセグメント)で配信します。ライブ配信と同じくmpv(FFmpeg)の通信は使わず、Komonoがプレイリストを読み、libcurlで受けたセグメントを順につなげて、1本のMPEG-TSとしてmpvに渡します(`src/net/segment_stream.cpp`)。

- **セッション**: KonomiTVは、1つの `session_id` を1つの番組と画質に結び付け、10秒間要求が無いと破棄します。再生画面を開いているあいだは、5秒ごとに `keep-alive` を送ります。画質を変えるときは、新しいセッションを開きます(`src/view/video_session.cpp`)。
- **シーク**: mpvの先読みに入っている位置なら、mpvの中で移ります。入っていなければ、その位置を含むセグメントから読み込み直します。サーバーがそこからエンコードし直すので、数秒かかります。続けて押した分は、押し終えて0.5秒後にまとめて移ります。
- **先読み**: 10秒や30秒の移動をなるべく先読みの中で済ませるため、ライブ配信より多く溜めます(先が56MiB、後ろが48MiB)。
- **映像の大きさの解析**: セグメントは、約6秒ぶんの音声をまとめて映像より先に送ってきます。FFmpegの解析は、既定では7秒ぶん読むと打ち切られ、映像の大きさが分からないまま再生が始まることがあります。`h264_viddec` は大きさが無いとデコーダーを作れないので、録画では `demuxer-lavf-analyzeduration` を30秒に延ばしています。
- **続きから再生**: 位置は、一時停止したとき、画面を閉じるとき、再生中の1分ごとに `video-positions.json` へ保存します。30秒未満なら保存せず、残りが60秒を切ったら見終わったとみなして消します。

### 録画の一覧
一覧は30件ずつ取得し、末尾に近づくと次の30件を足します。サムネイルはWebPで、Borealis(stb_image)では読めないため、libwebpでデコードします(`src/view/webp_image.cpp`)。全件をテクスチャにするとメモリを使いすぎるので、選んでいる行の前後だけを載せます。

## 実機での調査
設定画面の「開発用設定」で、次の2つをオンにできます。どちらも既定ではオフです。

| 項目 | 内容 |
| --- | --- |
| 再生の統計をCSVファイルに記録する | 再生中の統計を、1秒ごとに `playback-stats.csv` へ追記する。次に再生を始めたときから効く |
| デバッグ用のポートを開く | [PCから調べる](#実機をpcから調べる)ためのサーバーを動かす。切り替えるとすぐに効く |

Switchでは `sdmc:/switch/komono/`、PC版ではビルドディレクトリ(作業ディレクトリ)に次のファイルを置くと、起動時に読みます。

| ファイル | 内容 |
| --- | --- |
| `mpv.conf` | Komonoの再生の設定を上書きする。書き方はmpvの `mpv.conf` と同じ(例: `deinterlace=no`) |
| `env.txt` | 1行ずつ書いた `KEY=VALUE` を環境変数に設定する(`#` で始まる行は無視) |
| `test-url.txt` | 1行目のURLを、起動してすぐに再生する |

`env.txt` に書けるKomonoの設定は次のとおりです。Mesaなどのライブラリが読む環境変数も書けます。

| 名前 | 内容 |
| --- | --- |
| `KOMONO_DEBUG_PORT` | [PCから調べる](#実機をpcから調べる)ためのサーバーのポート(既定は `8321`)。サーバーを動かすかどうかは「開発用設定」で決める |
| `KOMONO_FPS` | 画面が120Hzのときと60Hzのときの表示のフレームレート(Switch 2のみ。既定は `120,60`) |
| `KOMONO_VRR` | `0` でVRRを切る(Switch 2のみ) |

### テスト再生
起動時にURLを指定すると、そのURLをすぐに全画面で再生します。KonomiTVのライブ配信は `https://<サーバー>/api/streams/live/<チャンネルID>/<画質>/mpegts` の形式です(例: `.../api/streams/live/gr011/1080p/mpegts`)。

- Switch: `test-url.txt` に書くか、nxlinkの引数で渡す(`nxlink -s komono.nro -u <URL>`)
- PC: `test-url.txt` に書くか、`./komono -u <URL>` で起動する

Bでメイン画面に戻り、メイン画面のXでもう一度再生できます。

### 再生の統計
再生中にYを押すと、左上に統計を出します。もう一度押すと消えます。番組情報の欄(+、テレビではAでも開く)の下にも同じ統計を出します。どちらも1秒ごとに更新します。「開発用設定」でオンにすると、再生中は1秒ごとに `playback-stats.csv` にも追記します。

| 項目 | 見るところ |
| --- | --- |
| デコード | `nvtegra-copy` (Switch 1) か `ハードウェア` (Switch 2の `h264_viddec`) ならHWデコード。括弧の中はFFmpegのデコーダー名。`h264_viddec` はmpvの `hwdec` を通さないので、`playback-stats.csv` とデバッグ用サーバーの `hwdec` は `no` のままになる。こちらでは `decoder` の値で見分ける |
| 映像 | コーデック・解像度・実際に出ているフレームレート。インターレースを解除しているときは「インターレース解除」と出て、original画質では59.94fpsになる |
| フレーム落ち | 表示・デコードで落ちたフレーム数。増え続けるならデコードか描画が間に合っていない |
| 受信速度 / 映像 | 受信速度が映像のビットレートを下回り続けるなら、無線LANの帯域が足りない |
| 先読み | 先読みできている秒数。0に近づくと止まる |
| 描画 | mpvが実際に描いた映像のフレームレートと、UIのフレームレート。遅れはUIの描画がvsyncに間に合わなかった回数(直近1秒) |
| 映像の描画時間 | mpvが新しいフレームを描くのにかかった時間の平均と最大(直近1秒)。画面の更新の間隔(60Hzで16.7ms、120Hzで8.3ms)に近いと遅れる |
| 表示の間隔 | 画面に出す間隔(Switch 2のみ)。手持ちの120Hzの画面では `1/120`、60HzのTVでは `1/60` |
| CPU | コアごとのCPUの使用率(Switchのみ)。フレーム落ちが出るとき、どのコアも100%近いならCPU(インターレース解除など)が、余裕があるのにUIが遅れるなら描画が足りない |

1秒ごとの平均が正常でも、フレームを出す間隔が乱れているとカクついて見えます。間隔は、次の `frames` で調べられます。

### 実機をPCから調べる
設定画面の「開発用設定」で「デバッグ用のポートを開く」をオンにすると、デバッグ用のHTTPサーバーが動き、通知にアドレスが出ます。オンのあいだは、次に起動したときも動きます。ポートは8321で、`env.txt` の `KOMONO_DEBUG_PORT` で変えられます。

同じLANのPCから `tools/komono_debug.py` (Python 3) で、ログや再生の統計、映像を出す間隔の乱れを見たり、mpvの設定を再生したまま変えたりできます。

```bash
python tools/komono_debug.py --host <実機のIPアドレス> stats -w   # 統計を1秒ごとに出す
python tools/komono_debug.py --host <実機のIPアドレス> frames     # 映像を出す間隔を調べる
python tools/komono_debug.py --help                               # ほかのコマンド
```

認証がなく、同じLANの誰でも操作できるため、調べ終わったらオフに戻してください。
