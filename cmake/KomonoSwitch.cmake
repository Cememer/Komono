# Switch 1 向けの NRO を作る。
#
# ELF に NACP(アプリ名・作者・バージョン)、アイコン、romfs をまとめて <target>.nro を出力する。
# リソースの変更も反映されるよう、NRO の生成はビルドのたびに行う。

include_guard(GLOBAL)

# アプリ専用のアイコンができるまでは libnx の既定アイコンを使う
set(KOMONO_NRO_ICON "${NX_DEFAULT_ICON}" CACHE FILEPATH "NRO icon (256x256 JPEG)")

function(komono_create_nro target resources_target romfs_dir)
    if (NOT NX_NACPTOOL_EXE OR NOT NX_ELF2NRO_EXE)
        message(FATAL_ERROR "nacptool / elf2nro が見つかりません。switch-tools を導入してください")
    endif ()

    set(nacp ${CMAKE_BINARY_DIR}/${target}.nacp)
    set(nro ${CMAKE_BINARY_DIR}/${target}.nro)

    set(icon_arg)
    if (KOMONO_NRO_ICON)
        set(icon_arg "--icon=${KOMONO_NRO_ICON}")
    endif ()

    add_custom_target(${target}_nro ALL
        COMMAND ${NX_NACPTOOL_EXE} --create "${KOMONO_TITLE}" "${KOMONO_AUTHOR}" "${PROJECT_VERSION}" ${nacp}
        COMMAND ${NX_ELF2NRO_EXE} $<TARGET_FILE:${target}> ${nro} ${icon_arg} --nacp=${nacp} --romfsdir=${romfs_dir}
        BYPRODUCTS ${nacp} ${nro}
        COMMENT "Building ${nro}"
        VERBATIM
    )
    add_dependencies(${target}_nro ${target} ${resources_target})
endfunction()
