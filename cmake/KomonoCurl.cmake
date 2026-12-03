# libcurl をリンクする。
#
#   Switch : devkitPro の switch-curl (静的ライブラリ)。TLS は Switch 本体の SSL サービスを使う
#            (libnx バックエンド)。curl のライセンスは MIT 系で、GPLv3 と両立する
#   PC     : システムの libcurl (共有ライブラリ)

include_guard(GLOBAL)

find_package(PkgConfig REQUIRED)

function(komono_link_curl target)
    if (PLATFORM_SWITCH)
        pkg_check_modules(CURL REQUIRED libcurl)
        target_include_directories(${target} PRIVATE ${CURL_STATIC_INCLUDE_DIRS})
        # -DCURL_STATICLIB など
        target_compile_options(${target} PRIVATE ${CURL_STATIC_CFLAGS_OTHER})
        target_link_libraries(${target} PRIVATE ${CURL_STATIC_LDFLAGS})
    else ()
        pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)
        target_link_libraries(${target} PRIVATE PkgConfig::CURL)
    endif ()
    message(STATUS "libcurl: ${CURL_VERSION}")
endfunction()
