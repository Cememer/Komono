# HTTPS の証明書の検証に使う CA 証明書を 1 つのファイル (cacert.pem) にまとめる。
#
# KonomiTV の https://<IP>.local.konomi.tv:7000/ は Let's Encrypt の証明書を使う。
# Switch 本体の SSL サービスが持つ CA は本体のバージョンによっては Let's Encrypt に対応していないため、
# ルート証明書 (ISRG Root X1 / X2) を romfs に同梱し、libcurl に渡す。
# 証明書はリポジトリに複製せず、ビルド環境 (Debian の ca-certificates) のものを使う。
# PC 版はシステムの CA を使うため同梱しない。

include_guard(GLOBAL)

if (PLATFORM_SWITCH)
    set(_komono_ca_dir /usr/share/ca-certificates/mozilla)
    set(_komono_ca_default ${_komono_ca_dir}/ISRG_Root_X1.crt ${_komono_ca_dir}/ISRG_Root_X2.crt)
else ()
    set(_komono_ca_default "")
endif ()
set(KOMONO_CA_CERTS "${_komono_ca_default}" CACHE STRING "CA certificates (PEM) bundled as cacert.pem")

# CA 証明書をつなげて <output> に書き出す。KOMONO_CA_CERTS が空なら何もしない
function(komono_generate_ca_bundle output)
    if (NOT KOMONO_CA_CERTS)
        return()
    endif ()

    set(bundle "")
    foreach (cert IN LISTS KOMONO_CA_CERTS)
        if (NOT EXISTS ${cert})
            message(FATAL_ERROR "CA 証明書が見つかりません: ${cert} (ca-certificates を導入するか、KOMONO_CA_CERTS を指定してください)")
        endif ()
        file(READ ${cert} pem)
        string(APPEND bundle "${pem}\n")
    endforeach ()

    # 中身が変わったときだけ書き換え、不要な再ビルドを避ける
    file(WRITE ${output}.tmp "${bundle}")
    file(COPY_FILE ${output}.tmp ${output} ONLY_IF_DIFFERENT)
    file(REMOVE ${output}.tmp)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${KOMONO_CA_CERTS})
endfunction()
