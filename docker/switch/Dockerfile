# Komono: Nintendo Switch 1/2 (HomeBrew) 向けビルド環境
#
# devkitPro公式のdevkitA64イメージ(Debian bookworm + devkitA64 + libnx)をベースに、
# Borealis(UI)やネットワーク処理では、イメージに入っているportlibsを使う。
#
# FFmpeg / libmpv は pkgbuild/ の PKGBUILD で独自にビルドし、devkitPro 配布の
# switch-ffmpeg / switch-libmpv と入れ替える。
#   - FFmpeg は GPL 構成 (--enable-gpl --enable-version3)、TLS は mbedTLS、nvtegra の HW デコード入り
#   - 静的リンクする NRO は全体が GPLv3 になる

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

# Switch向けportlibs。すべてベースイメージに入っているので、揃っているかだけを確かめる。
# pkg.devkitpro.org は GitHub Actions からの接続を 403 で断ることがあるため、dkp-pacman での取得や更新はしない。
# コンパイラーなどを新しくするときは、ベースイメージのタグ (DEVKITA64_TAG) を変える。
#   switch-glfw / switch-mesa / switch-libdrm_nouveau / switch-glm : Borealis(OpenGL描画)
#   switch-freetype / switch-harfbuzz / switch-libpng / switch-libjpeg-turbo / switch-libwebp : フォント・画像
#   switch-curl / switch-zlib : KonomiTVへのHTTPS通信 (curlのTLSは本体のSSLサービスを使う)
#   switch-mbedtls / switch-bzip2 : FFmpeg の TLS / 圧縮
RUN dkp-pacman -Q \
        libnx \
        switch-tools \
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
        switch-bzip2

# FFmpeg / libmpv のパッケージ作成に使うツール
#   fakeroot / file / zstd : dkp-makepkg
#   meson                  : mpv のビルド (1.3 以上が必要で、Debian 版では足りない)
ARG MESON_VERSION=1.12.1
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        fakeroot \
        file \
        zstd \
    && rm -rf /var/lib/apt/lists/* \
    && pip3 install --no-cache-dir --break-system-packages meson==${MESON_VERSION}

# FFmpeg / libmpv を独自にビルドして入れ替える。
# libmpv が使う switch-libass / switch-libplacebo はベースイメージに入っている。
# makepkg は root では動かないため、作業用のユーザーでビルドしてから root で入れる。
COPY pkgbuild /tmp/pkgbuild
RUN useradd --create-home pkgbuilder \
    && chown -R pkgbuilder /tmp/pkgbuild \
    && (dkp-pacman -Rdd --noconfirm switch-libmpv switch-ffmpeg || true) \
    && su pkgbuilder -c 'cd /tmp/pkgbuild/ffmpeg && dkp-makepkg --noconfirm' \
    && dkp-pacman -U --noconfirm /tmp/pkgbuild/ffmpeg/*.pkg.tar.zst \
    && su pkgbuilder -c 'cd /tmp/pkgbuild/libmpv && dkp-makepkg --noconfirm' \
    && dkp-pacman -U --noconfirm /tmp/pkgbuild/libmpv/*.pkg.tar.zst \
    && dkp-pacman -Q switch-ffmpeg-komono switch-libmpv-komono \
    && rm -rf /tmp/pkgbuild \
    && userdel -r pkgbuilder

ENV CCACHE_DIR=/ccache \
    PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitA64/bin:${PATH}

WORKDIR /workspace

CMD ["bash"]
