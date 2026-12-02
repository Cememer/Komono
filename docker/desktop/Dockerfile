# Komono: PC (Linux) 向け開発用ビルド環境
#
# UIやAPI通信の開発をPC上で行うためのイメージ。Borealis(GLFW + OpenGL)をビルドできるようにする。
# Windowsでは WSLg を通してウィンドウを表示する(compose.yaml の desktop サービスを参照)。
#
# NOTE: FFmpeg / libmpv はここでは導入しない。Switch 1/2向けはGPL構成でビルドする。
#   PC向けのビルド構成は別途決める。

FROM debian:bookworm-slim

# ビルドツール
#   libx11-dev ほか X11 / Wayland / GL のヘッダ : Borealis同梱のGLFWのビルド
#   libdbus-1-dev : Borealis(Linux)の画面スリープ抑止などで使用
# 実行時ライブラリ
#   libgl1-mesa-dri / libegl1 : WSLg等でOpenGLを描画する(ソフトウェアレンダリング含む)
#   dbus : コンテナにはセッションバスが無く、Borealisが接続失敗時に異常終了するため、
#          dbus-run-session で起動できるようにする
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        ccache \
        cmake \
        git \
        ninja-build \
        pkg-config \
        libx11-dev \
        libxrandr-dev \
        libxinerama-dev \
        libxcursor-dev \
        libxi-dev \
        libxkbcommon-dev \
        libwayland-dev \
        wayland-protocols \
        libgl-dev \
        libegl-dev \
        libdbus-1-dev \
        libgl1-mesa-dri \
        libegl1 \
        libglx-mesa0 \
        dbus \
    && rm -rf /var/lib/apt/lists/*

ENV CCACHE_DIR=/ccache

WORKDIR /workspace

CMD ["bash"]
