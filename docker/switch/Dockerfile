# Komono: Nintendo Switch 1/2 (HomeBrew) 向けビルド環境
#
# devkitPro公式のdevkitA64イメージ(Debian bookworm + devkitA64 + libnx)をベースに、
# Borealis(UI)やネットワーク処理で使用するportlibsを追加する。
#
# NOTE: FFmpeg / libmpv はここでは導入しない。
#   - devkitPro配布の switch-ffmpeg はハードウェアデコード(NVTEGRA)非対応のため、
#     Switchfin同様に独自ビルドする想定。
#   - Switch 1/2向けはGPL構成(--enable-gpl --enable-version3、TLSはmbedTLS)で
#     別途ビルドしてから追加する。静的リンクするNROは全体がGPLv3になる。

ARG DEVKITA64_TAG=latest
FROM devkitpro/devkita64:${DEVKITA64_TAG}

# ホスト側ツール(ビルド補助・デバッグ用)
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ccache \
        python3 \
        python3-pip \
        unzip \
        xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Switch向けportlibs
#   switch-glfw / switch-mesa / switch-libdrm_nouveau / switch-glm : Borealis(OpenGL描画)
#   switch-freetype / switch-harfbuzz / switch-libpng / switch-libjpeg-turbo / switch-libwebp : フォント・画像
#   switch-curl / switch-mbedtls / switch-zlib / switch-bzip2 : KonomiTVへのHTTPS通信
RUN dkp-pacman -Syu --noconfirm \
    && dkp-pacman -S --needed --noconfirm \
        switch-dev \
        switch-cmake \
        switch-pkg-config \
        switch-glfw \
        switch-mesa \
        switch-libdrm_nouveau \
        switch-glm \
        switch-freetype \
        switch-harfbuzz \
        switch-libpng \
        switch-libjpeg-turbo \
        switch-libwebp \
        switch-curl \
        switch-mbedtls \
        switch-zlib \
        switch-bzip2 \
    && yes | dkp-pacman -Scc

ENV CCACHE_DIR=/ccache \
    PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitA64/bin:${PATH}

WORKDIR /workspace

CMD ["bash"]
