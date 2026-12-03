# HTTPS の証明書の検証に使う CA 証明書を、1 つの証明書につき 1 ファイルずつディレクトリに置く。
#
# KonomiTV の https://<IP>.local.konomi.tv:7000/ は Let's Encrypt の証明書を使う。
# Switch 本体の SSL サービスが持つ CA は本体のバージョンによっては Let's Encrypt に対応していないため、
# ルート証明書 (ISRG Root X1 / X2) を romfs に同梱し、libcurl に渡す。
# 証明書はリポジトリに複製せず、ビルド環境 (Debian の ca-certificates) のものを使う。
# PC 版はシステムの CA を使うため同梱しない。
#
# 1 ファイルに 1 つずつにするのは、switch-curl (libnx バックエンド) が CA ファイル (CURLOPT_CAINFO) を
# 本体の SSL サービスへ 1 回で取り込み、証明書が複数入っていると取り込みに失敗するため。
# CA ディレクトリ (CURLOPT_CAPATH) なら、ファイルを 1 つずつ取り込む。

include_guard(GLOBAL)

if (PLATFORM_SWITCH)
    set(_komono_ca_dir /usr/share/ca-certificates/mozilla)
    set(_komono_ca_default ${_komono_ca_dir}/ISRG_Root_X1.crt ${_komono_ca_dir}/ISRG_Root_X2.crt)
else ()
    set(_komono_ca_default "")
endif ()
set(KOMONO_CA_CERTS "${_komono_ca_default}" CACHE STRING "CA certificates (PEM, one certificate per file) bundled in cacerts/")

# CA 証明書を <output_dir>/<名前>.pem に書き出す。KOMONO_CA_CERTS が空なら何もしない
function(komono_generate_ca_dir output_dir)
    if (NOT KOMONO_CA_CERTS)
        return()
    endif ()

    file(REMOVE_RECURSE ${output_dir})
    file(MAKE_DIRECTORY ${output_dir})
    foreach (cert IN LISTS KOMONO_CA_CERTS)
        if (NOT EXISTS ${cert})
            message(FATAL_ERROR "CA 証明書が見つかりません: ${cert} (ca-certificates を導入するか、KOMONO_CA_CERTS を指定してください)")
        endif ()
        file(STRINGS ${cert} begin_lines REGEX "-----BEGIN CERTIFICATE-----")
        list(LENGTH begin_lines count)
        if (NOT count EQUAL 1)
            message(FATAL_ERROR "CA 証明書のファイルには証明書を 1 つだけ入れてください: ${cert}")
        endif ()
        get_filename_component(name ${cert} NAME_WE)
        configure_file(${cert} ${output_dir}/${name}.pem COPYONLY)
    endforeach ()
endfunction()
