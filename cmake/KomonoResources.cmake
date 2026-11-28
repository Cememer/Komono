# アプリのリソース(XML・文言・画像)を1つのディレクトリにまとめるターゲットを作る。
#
# Komono 自身の resources/ に加え、Borealis 本体が実行時に読むファイル
# (システムアイコン画像・Material Icons、PC 版ではフォント)をコピーする。
# サードパーティのファイルはリポジトリに複製せず、ビルド時にサブモジュールから取り込む。

include_guard(GLOBAL)

function(komono_add_resources target dest)
    set(brls_res ${BOREALIS_ROOT}/resources)

    set(copy_commands
        COMMAND ${CMAKE_COMMAND} -E remove_directory ${dest}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${KOMONO_ROOT}/resources ${dest}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${brls_res}/img/sys ${dest}/img/sys
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${brls_res}/material ${dest}/material
    )
    if (PLATFORM_DESKTOP)
        # Switch では本体の共有フォントを使うため、PC 版だけフォントを入れる
        list(APPEND copy_commands
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${brls_res}/font ${dest}/font
        )
    endif ()

    add_custom_target(${target}
        ${copy_commands}
        COMMENT "Collecting resources into ${dest}"
        VERBATIM
    )
endfunction()
