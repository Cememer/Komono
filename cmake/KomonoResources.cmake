# アプリのリソース(XML・文言・画像)を1つのディレクトリにまとめるターゲットを作る。
#
# Komono 自身の resources/ に加え、Borealis 本体が実行時に読むファイル
# (システムアイコン画像・Material Icons、PC 版ではフォント)をコピーする。
# サードパーティのファイルはリポジトリに複製せず、ビルド時にサブモジュールから取り込む。
# KomonoCaCerts で CA 証明書を用意した場合は、リソースの cacerts/ に置く。
# KomonoLicenses で集めたライセンスの原文は、リソースの licenses/ に置く。

include_guard(GLOBAL)

include(KomonoCaCerts)
include(KomonoLicenses)

function(komono_add_resources target dest)
    set(brls_res ${BOREALIS_ROOT}/resources)
    set(ca_dir ${CMAKE_BINARY_DIR}/cacerts)
    komono_generate_ca_dir(${ca_dir})
    set(licenses_dir ${CMAKE_BINARY_DIR}/licenses)
    komono_generate_licenses(${licenses_dir})

    set(copy_commands
        COMMAND ${CMAKE_COMMAND} -E remove_directory ${dest}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${KOMONO_ROOT}/resources ${dest}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${brls_res}/img/sys ${dest}/img/sys
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${brls_res}/material ${dest}/material
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${licenses_dir} ${dest}/licenses
    )
    if (PLATFORM_DESKTOP)
        # Switch では本体の共有フォントを使うため、PC 版だけフォントを入れる
        list(APPEND copy_commands
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${brls_res}/font ${dest}/font
        )
    endif ()

    if (KOMONO_CA_CERTS)
        list(APPEND copy_commands
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${ca_dir} ${dest}/cacerts
        )
    endif ()

    add_custom_target(${target}
        ${copy_commands}
        COMMENT "Collecting resources into ${dest}"
        VERBATIM
    )
endfunction()
