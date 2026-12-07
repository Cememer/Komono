# サブモジュールに、Komono で持っているパッチを当てる。
#
# Borealis (XITRIX 版) の手直しはフォークを作らず、patches/borealis/*.patch に置いて
# configure のたびに当てる。Borealis の CMake のオプションも直すので、
# commonOption.cmake を読み込む前 (project() より前) に include する。
#
# - 当て済み (逆向きに当てられる) なら飛ばす
# - まだなら当てる
# - どちらでもなければ、サブモジュールが別のコミットにあるか手で変えられているので止める
#
# パッチを作り直すときは、サブモジュールで変更してから
#   git -C library/borealis diff > patches/borealis/0001-....patch
# を実行する。

include_guard(GLOBAL)

find_program(KOMONO_GIT_EXECUTABLE git REQUIRED)

# komono_apply_patches(<サブモジュールのディレクトリ> <パッチのディレクトリ>)
function(komono_apply_patches repo_dir patch_dir)
    file(GLOB _patches ${patch_dir}/*.patch)
    list(SORT _patches)

    foreach (_patch IN LISTS _patches)
        get_filename_component(_name ${_patch} NAME)
        # Docker ではリポジトリの持ち主とユーザーが違うので、safe.directory を緩める
        set(_git ${KOMONO_GIT_EXECUTABLE} -c safe.directory=* -C ${repo_dir} apply)

        execute_process(COMMAND ${_git} --reverse --check ${_patch}
            RESULT_VARIABLE _applied OUTPUT_QUIET ERROR_QUIET)
        if (_applied EQUAL 0)
            continue()
        endif ()

        execute_process(COMMAND ${_git} --check ${_patch}
            RESULT_VARIABLE _can_apply OUTPUT_QUIET ERROR_VARIABLE _check_error)
        if (NOT _can_apply EQUAL 0)
            message(FATAL_ERROR
                "パッチ ${_name} を ${repo_dir} に当てられません。\n"
                "サブモジュールを記録済みのコミットに戻してから、もう一度 configure してください:\n"
                "  git -C ${repo_dir} checkout -- . && git submodule update --init --recursive\n"
                "${_check_error}")
        endif ()

        execute_process(COMMAND ${_git} ${_patch} RESULT_VARIABLE _result ERROR_VARIABLE _error)
        if (NOT _result EQUAL 0)
            message(FATAL_ERROR "パッチ ${_name} を当てられませんでした:\n${_error}")
        endif ()
        message(STATUS "Applied ${_name}")
    endforeach ()

    # パッチが変わったら configure し直す
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_patches})
endfunction()
