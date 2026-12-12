# Komono: Nintendo Switch 2 (kaiHEN) 向けビルド環境
#
# Switch 1向けイメージ(docker/switch)を土台に、ouncebrewのSwitch 2向け開発キット
# (https://github.com/ouncebrew/ounce-devkit) を追加する。
#   - libounce  : libnx互換のSwitch 2向けライブラリ ($DEVKITPRO/libounce)
#   - ouncevk   : Vulkan / EGL / OpenGL / OpenGL ES ($DEVKITPRO/portlibs/switch2)
#   - libkaihen : kaiHEN のhomebrew API ($DEVKITPRO/portlibs/switch2)
# 導入手順は ounce-devkit の install.sh と同じ。
#
# FFmpeg は、本体のデコードサービスを使う H.264 のデコーダー (h264_viddec) を足したものに入れ替える
# (pkgbuild/ffmpeg)。libmpv などのほかの portlibs は Switch 1 向けのものをそのまま使う。
#
# compose.yaml から switch サービスのイメージを "switch-base" として受け取る。
# 単体でビルドする場合:
#   docker build --build-context switch-base=docker-image://komono/switch-dev:latest docker/switch2

ARG BASE_IMAGE=switch-base
FROM ${BASE_IMAGE}

# [ounce] pacmanリポジトリと署名鍵のフィンガープリント
ARG OUNCE_REPO_URL=https://pkg.ouncebrew.org
ARG OUNCE_SIGNING_KEY=DFEAE7FA965D1E6C0D41D4D75DB9FDBFA4A4DE29

# glslang-tools: Vulkan向けシェーダのコンパイル
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        glslang-tools \
    && rm -rf /var/lib/apt/lists/*

# 署名鍵を登録し(フィンガープリントが一致しなければ失敗する)、[ounce]から導入する。
# pkg.devkitpro.org は GitHub Actions からの接続を 403 で断ることがあるので、[ounce]だけを書いた設定を使う。
# 依存する devkitPro のパッケージはベースイメージに入っている。
RUN curl -fsSL -o /tmp/ounce.gpg "${OUNCE_REPO_URL}/ounce.gpg" \
    && dkp-pacman-key --add /tmp/ounce.gpg \
    && dkp-pacman-key --lsign-key "${OUNCE_SIGNING_KEY}" \
    && rm /tmp/ounce.gpg \
    && printf '[options]\nArchitecture = auto\n\n[ounce]\nServer = %s\n' "${OUNCE_REPO_URL}" > /opt/devkitpro/pacman/etc/pacman-ounce.conf \
    && dkp-pacman --config /opt/devkitpro/pacman/etc/pacman-ounce.conf -Sy --needed --noconfirm libounce ouncevk libkaihen \
    && dkp-pacman -Q devkitA64 libounce ouncevk libkaihen \
    && yes | dkp-pacman -Scc

# makepkg は root では動かないため、作業用のユーザーでビルドしてから root で入れる。
# libmpv が依存しているので、依存を見ずに外してから入れ替える
COPY pkgbuild /tmp/pkgbuild
RUN useradd --create-home pkgbuilder \
    && chown -R pkgbuilder /tmp/pkgbuild \
    && su pkgbuilder -c 'cd /tmp/pkgbuild/ffmpeg && dkp-makepkg --noconfirm' \
    && dkp-pacman -Rdd --noconfirm switch-ffmpeg-komono \
    && dkp-pacman -U --noconfirm /tmp/pkgbuild/ffmpeg/*.pkg.tar.zst \
    && dkp-pacman -Q switch2-ffmpeg-komono switch-libmpv-komono \
    && rm -rf /tmp/pkgbuild \
    && userdel -r pkgbuilder

WORKDIR /workspace

CMD ["bash"]
