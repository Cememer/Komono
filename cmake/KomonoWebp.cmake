# libwebp をリンクする。録画のサムネイル (WebP) のデコードに使う (Borealis の stb_image は WebP を読めない)。
#
#   Switch : devkitPro の switch-libwebp (静的ライブラリ)。ライセンスは BSD 3-Clause で、GPLv3 と両立する
#   PC     : システムの libwebp (共有ライブラリ)

include_guard(GLOBAL)

find_package(PkgConfig REQUIRED)

function(komono_link_webp target)
    if (PLATFORM_SWITCH)
        pkg_check_modules(WEBP REQUIRED libwebp)
        target_include_directories(${target} PRIVATE ${WEBP_STATIC_INCLUDE_DIRS})
        target_link_libraries(${target} PRIVATE ${WEBP_STATIC_LDFLAGS})
    else ()
        pkg_check_modules(WEBP REQUIRED IMPORTED_TARGET libwebp)
        target_link_libraries(${target} PRIVATE PkgConfig::WEBP)
    endif ()
    message(STATUS "libwebp: ${WEBP_VERSION}")
endfunction()
