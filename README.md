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

## Credits (使用ライブラリ)
- [xfangfang/borealis](https://github.com/xfangfang/borealis) (Apache License 2.0)
  - SwitchライクのUIライブラリ

## Credits (参考アプリ)
ハードウェアデコードやUIの処理は、既存のSwitchメディアアプリを参考にしています。

- [dragonflylee/Switchfin](https://github.com/dragonflylee/switchfin)
  - JellyfinのSwitch版クライアント
  - FFmpeg/libmpvの実装

## 開発環境
Docker / Docker Composeでビルド環境を用意しています。ベースは [devkitpro/devkita64](https://hub.docker.com/r/devkitpro/devkita64) です。

| サービス | 対象 | 内容 |
| --- | --- | --- |
| `switch` | Switch 1 | devkitA64 + libnx + portlibs |
| `switch2` | Switch 2 (kaiHEN) | `switch` + [ounce-devkit](https://github.com/ouncebrew/ounce-devkit) (libounce / OunceVK / libkaihen) |
| `desktop` | PC (Linux) | Debian + GLFW / OpenGL。UI・API の開発用 |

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

### ビルド
UIライブラリの [Borealis](https://github.com/xfangfang/borealis) はサブモジュールとして `library/borealis` に置いています。クローン後に取得してください。PC版はBorealis内のGLFWも使います。

```sh
git submodule update --init library/borealis
git -C library/borealis submodule update --init library/lib/extern/glfw
```

CMakeのプリセットでビルドします。成果物は `build/<プリセット名>/` に出力されます。

```sh
# Switch 1: build/switch/komono.nro
docker compose run --rm switch bash -c "cmake --preset switch && cmake --build --preset switch"

# PC (Linux): build/desktop/komono
docker compose run --rm desktop bash -c "cmake --preset desktop && cmake --build --preset desktop"
```

PC版は、ビルドディレクトリを作業ディレクトリにして実行します。WindowsではDocker Desktop (WSL2) のWSLgを通してウィンドウが表示されます。コンテナにはD-Busのセッションバスが無いため、`dbus-run-session` 経由で起動します。

```sh
docker compose run --rm -w /workspace/build/desktop desktop dbus-run-session -- ./komono
```

Linuxホストで表示する場合は、`X11_UNIX_DIR=/tmp/.X11-unix` と、`WSLG_DIR` に空のディレクトリを指定してください。

### Switch 2向けのビルド
Switch 2では、libnxの代わりにlibnx互換の `libounce` にリンクします。Makefileでは `include` 行を次のように差し替えます。

```make
include $(DEVKITPRO)/libounce/switch2_rules
```

CMakeの場合は `source $DEVKITPRO/switch2vars.sh` を実行してから `aarch64-none-elf-cmake` を使います。

GPU周りはSwitch 1と異なり、OunceVKのVulkan / EGL / OpenGL ES (`$DEVKITPRO/portlibs/switch2`) を使います。Switch 1向けの `switch-glfw` / `switch-mesa` はSwitch 2では使えません。

FFmpeg / libmpvは、ハードウェアデコード(NVTEGRA)に対応させるため別途ビルドする予定で、現時点のイメージには含まれていません。Switch 1/2向けはGPL構成(`--enable-gpl --enable-version3`、TLSはmbedTLS)でビルドするため、Switch版のNROは全体がGPLv3になります。
