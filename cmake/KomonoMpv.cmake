# libmpv をリンクする。
#
#   Switch : docker/switch/pkgbuild で作った静的ライブラリ。FFmpeg・mbedTLS・libplacebo などの
#            依存も含めて静的にリンクするため、pkg-config の --static の結果を使う
#   PC     : システムの libmpv (共有ライブラリ)

include_guard(GLOBAL)

find_package(PkgConfig REQUIRED)

function(komono_link_mpv target)
    if (PLATFORM_SWITCH)
        pkg_check_modules(MPV REQUIRED mpv)
        target_include_directories(${target} PRIVATE ${MPV_STATIC_INCLUDE_DIRS})
        target_link_libraries(${target} PRIVATE ${MPV_STATIC_LDFLAGS})
    else ()
        pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv)
        target_link_libraries(${target} PRIVATE PkgConfig::MPV)
    endif ()
    message(STATUS "libmpv: ${MPV_VERSION}")
endfunction()
