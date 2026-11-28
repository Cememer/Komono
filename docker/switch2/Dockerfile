# Komono: Nintendo Switch 2 (kaiHEN) 向けビルド環境
#
# Switch 1向けイメージ(docker/switch)を土台に、ouncebrewのSwitch 2向け開発キット
# (https://github.com/ouncebrew/ounce-devkit) を追加する。
#   - libounce  : libnx互換のSwitch 2向けライブラリ ($DEVKITPRO/libounce)
#   - ouncevk   : Vulkan / EGL / OpenGL / OpenGL ES ($DEVKITPRO/portlibs/switch2)
#   - libkaihen : kaiHEN のhomebrew API ($DEVKITPRO/portlibs/switch2)
# 導入手順は ounce-devkit の install.sh と同じ。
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

# 署名鍵を登録し(フィンガープリントが一致しなければ失敗する)、[ounce]を追加して導入する。
# devkitA64はounceのパッケージが要求する版に合わせて最新へ更新する。
RUN curl -fsSL -o /tmp/ounce.gpg "${OUNCE_REPO_URL}/ounce.gpg" \
    && dkp-pacman-key --add /tmp/ounce.gpg \
    && dkp-pacman-key --lsign-key "${OUNCE_SIGNING_KEY}" \
    && rm /tmp/ounce.gpg \
    && printf '\n[ounce]\nServer = %s\n' "${OUNCE_REPO_URL}" >> /opt/devkitpro/pacman/etc/pacman.conf \
    && dkp-pacman -Syu --noconfirm \
    && dkp-pacman -S --needed --noconfirm libounce ouncevk libkaihen \
    && dkp-pacman -Q devkitA64 libounce ouncevk libkaihen \
    && yes | dkp-pacman -Scc

WORKDIR /workspace

CMD ["bash"]
