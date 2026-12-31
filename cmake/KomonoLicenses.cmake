# アプリに組み込んだライブラリなどのライセンス原文を集め、設定画面の「ライセンス」で読めるようにする。
#
# 出力 (リソースの licenses/ に入る):
#   index.json   : [{"name": 名前, "license": ライセンスの種類, "file": 原文のファイル名}, ...]。画面に出す順
#   <番号>.txt   : 原文。複数のファイルから成るものは、区切り線を挟んでつなげる
#
# 原文は、サブモジュールやビルド環境 (Docker) に入っているものを使う。
# どちらにも付いていないものだけを、配布元から写して licenses/ に置いている。
# ファイルが見つからなければ configure を止めるので、原文が抜けたまま配布されることはない。
#
# リンクするライブラリを足したり外したりしたら、このファイルの一覧も直すこと。

include_guard(GLOBAL)

set(_KOMONO_LICENSE_SEPARATOR "\n\n----------------------------------------\n\n")

# 一覧に 1 件足す。komono_generate_licenses() の中だけで使う
#   _komono_license(<名前> <ライセンスの種類> <原文のファイル>...)
macro(_komono_license name license)
    _komono_write_license(${_index} ${ARGN})
    if (_index GREATER 0)
        string(APPEND _json ",\n")
    endif ()
    string(APPEND _json "  {\"name\": \"${name}\", \"license\": \"${license}\", \"file\": \"${_index}.txt\"}")
    math(EXPR _index "${_index} + 1")
endmacro()

function(_komono_write_license index)
    set(text "")
    foreach (file IN LISTS ARGN)
        if (NOT EXISTS ${file})
            message(FATAL_ERROR "ライセンスの原文が見つかりません: ${file} (cmake/KomonoLicenses.cmake の一覧を直してください)")
        endif ()
        file(READ ${file} content)
        if (NOT text STREQUAL "")
            string(APPEND text "${_KOMONO_LICENSE_SEPARATOR}")
        endif ()
        string(APPEND text "${content}")
        set_property(DIRECTORY ${KOMONO_ROOT} APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${file})
    endforeach ()
    file(WRITE ${output_dir}/${index}.txt "${text}")
endfunction()

# ソースコードのコメントにしか原文が無いものを、begin から end の手前まで抜き出してファイルにする
function(_komono_license_excerpt out_var name source begin end)
    file(READ ${source} content)
    string(FIND "${content}" "${begin}" begin_pos)
    if (begin_pos EQUAL -1)
        message(FATAL_ERROR "ライセンスの原文の始まりが見つかりません: ${source}")
    endif ()
    string(SUBSTRING "${content}" ${begin_pos} -1 content)
    string(FIND "${content}" "${end}" end_pos)
    if (end_pos EQUAL -1)
        message(FATAL_ERROR "ライセンスの原文の終わりが見つかりません: ${source}")
    endif ()
    string(SUBSTRING "${content}" 0 ${end_pos} content)

    set(path ${CMAKE_BINARY_DIR}/license_excerpts/${name}.txt)
    file(WRITE ${path} "${content}")
    set_property(DIRECTORY ${KOMONO_ROOT} APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${source})
    set(${out_var} ${path} PARENT_SCOPE)
endfunction()

# ライセンスの一覧と原文を output_dir に書き出す
function(komono_generate_licenses output_dir)
    file(REMOVE_RECURSE ${output_dir})
    set(_index 0)
    set(_json "")

    set(own ${KOMONO_ROOT}/licenses)
    set(brls ${BOREALIS_LIBRARY}/lib/extern)
    set(brls_include ${BOREALIS_LIBRARY}/include/borealis/extern)
    # GPL などの全文は Debian の base-files のものを使う
    set(common /usr/share/common-licenses)
    set(portlibs $ENV{DEVKITPRO}/portlibs/switch/licenses)

    if (PLATFORM_SWITCH)
        _komono_license("Komono" "MIT (この NRO 全体は GPL-3.0-or-later)"
            ${own}/komono-switch.txt ${KOMONO_ROOT}/LICENCE ${common}/GPL-3)
    else ()
        _komono_license("Komono" "MIT" ${KOMONO_ROOT}/LICENCE)
    endif ()

    # 再生。PC 版はシステムの共有ライブラリを使い、組み込まない
    if (PLATFORM_SWITCH)
        _komono_license("FFmpeg" "GPL-3.0-or-later" ${own}/ffmpeg.md ${common}/GPL-3)
        if (PLATFORM_SWITCH2)
            _komono_license("h264_viddec (FFmpeg)" "Apache-2.0" ${own}/h264_viddec.txt ${common}/Apache-2.0)
        endif ()
        _komono_license("mpv (libmpv)" "GPL-2.0-or-later" ${own}/mpv.txt ${common}/GPL-2)
        _komono_license("libplacebo" "LGPL-2.1-or-later" ${common}/LGPL-2.1)
        _komono_license("libass" "ISC" ${portlibs}/switch-libass/COPYING)
    endif ()

    # UI
    _komono_license("Borealis" "Apache-2.0" ${BOREALIS_ROOT}/NOTICE ${BOREALIS_ROOT}/LICENSE)
    if (PLATFORM_SWITCH2)
        _komono_license_excerpt(sdl_libm sdl_libm ${brls}/SDL3/src/libm/e_atan2.c "Copyright (C) 1993" " * ====")
        _komono_license("SDL" "Zlib" ${brls}/SDL3/LICENSE.txt)
        _komono_license("HIDAPI (SDL)" "BSD-3-Clause" ${brls}/SDL3/src/hidapi/LICENSE-bsd.txt)
        _komono_license("yuv2rgb (SDL)" "BSD-3-Clause" ${brls}/SDL3/src/video/yuv2rgb/LICENSE)
        _komono_license("FDLIBM (SDL)" "SunPro" ${sdl_libm})
    else ()
        _komono_license("GLFW" "Zlib" ${brls}/glfw/LICENSE.md ${BOREALIS_LIBRARY}/lib/platforms/glfw/COPYING)
    endif ()
    _komono_license_excerpt(fontstash fontstash ${brls_include}/nanovg/fontstash.h "// Copyright" "#ifndef")
    _komono_license_excerpt(stb stb ${brls_include}/nanovg/stb_truetype_htcw.h
        "This software is available under 2 licenses" "*/")
    _komono_license_excerpt(tinyxml2 tinyxml2 ${brls_include}/tinyxml2/tinyxml2.h "Original code by" "*/")
    _komono_license_excerpt(libretro libretro ${brls}/libretro-common/encodings/encoding_utf.c "Copyright" "*/")
    _komono_license("NanoVG" "Zlib" ${brls_include}/nanovg/LICENSE.txt)
    _komono_license("Font Stash" "Zlib" ${fontstash})
    _komono_license("stb" "MIT / Public Domain" ${stb})
    _komono_license("Yoga" "MIT" ${brls}/yoga/LICENSE)
    _komono_license("{fmt}" "MIT" ${brls}/fmt/LICENSE)
    _komono_license("TinyXML-2" "Zlib" ${tinyxml2})
    _komono_license("Tweeny" "MIT" ${brls}/tweeny/LICENSE)
    _komono_license("libretro-common" "MIT" ${libretro})
    if (PLATFORM_SWITCH)
        _komono_license("libpulsar" "MIT" ${brls}/switch-libpulsar/LICENSE.md)
    endif ()
    _komono_license("Material Icons" "Apache-2.0" ${BOREALIS_ROOT}/resources/material/LICENSE.txt)

    # 通信・画像・文字
    _komono_license("nlohmann/json" "MIT" ${JSON_ROOT}/LICENSE.MIT)
    if (PLATFORM_SWITCH)
        _komono_license("curl (libcurl)" "curl" ${own}/curl.txt)
        _komono_license("Mbed TLS" "Apache-2.0 / GPL-2.0-or-later" ${portlibs}/switch-mbedtls/LICENSE)
        _komono_license("FreeType" "FTL" ${portlibs}/switch-freetype/LICENSE.TXT ${portlibs}/switch-freetype/FTL.TXT)
        _komono_license("HarfBuzz" "MIT-Modern-Variant" ${own}/harfbuzz.txt)
        _komono_license("FriBidi" "LGPL-2.1-or-later" ${common}/LGPL-2.1)
        _komono_license("libpng" "libpng" ${portlibs}/switch-libpng/LICENSE)
        _komono_license("libjpeg-turbo" "IJG / BSD-3-Clause / Zlib"
            ${portlibs}/switch-libjpeg-turbo/LICENSE.md ${own}/libjpeg-ijg.txt)
        _komono_license("libwebp" "BSD-3-Clause" ${own}/libwebp.txt)
        _komono_license("zlib" "Zlib" ${portlibs}/switch-zlib/LICENSE)
        _komono_license("bzip2" "bzip2" ${portlibs}/switch-bzip2/LICENSE)
    endif ()

    # 実行環境とドライバー
    if (PLATFORM_SWITCH2)
        set(ounce $ENV{DEVKITPRO}/libounce/licenses)
        set(ouncevk $ENV{DEVKITPRO}/portlibs/switch2/share/licenses/ouncevk)
        _komono_license("libounce" "ISC" ${ounce}/libounce-ISC.txt)
        _komono_license("libnx (libounce)" "ISC" ${ounce}/libnx-ISC.txt)
        _komono_license("mimalloc (libounce)" "MIT" ${ounce}/mimalloc-MIT.txt)
        # mesa-license.rst は MIT の本文を含まないので、Mesa の既定のライセンスの本文も付ける
        _komono_license("OunceVK (Mesa)" "MIT" ${ouncevk}/mesa-license.rst ${own}/mesa.txt ${ouncevk}/zlib-license.txt)
        _komono_license("Rust 標準ライブラリ (OunceVK)" "MIT / Apache-2.0" ${own}/rust-mit.txt ${common}/Apache-2.0)
    elseif (PLATFORM_SWITCH)
        _komono_license("libnx" "ISC" ${own}/libnx.md)
        _komono_license("Mesa" "MIT" ${own}/mesa.txt)
        _komono_license("libdrm_nouveau" "MIT" ${own}/libdrm_nouveau.txt)
    endif ()
    if (PLATFORM_SWITCH)
        _komono_license("newlib" "BSD など" ${own}/newlib.txt ${own}/libgloss.txt)
        _komono_license("GCC (libstdc++ / libgcc)" "GPL-3.0-or-later (GCC Runtime Library Exception)"
            ${own}/gcc-runtime-exception.txt ${common}/GPL-3)
    endif ()

    file(WRITE ${output_dir}/index.json "[\n${_json}\n]\n")
    message(STATUS "Licenses: ${_index} components")
endfunction()
