cmake_minimum_required(VERSION 3.16)

# Komono: KonomiTV Client for Nintendo Switch
#
# ビルド対象は次のいずれかを ON にして選ぶ。
#   -DPLATFORM_DESKTOP=ON : PC (開発用)
#   -DPLATFORM_SWITCH=ON  : Switch 1 (NRO)
#   -DPLATFORM_SWITCH2=ON : Switch 2 (kaiHEN、NRO)

set(KOMONO_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(BOREALIS_ROOT ${KOMONO_ROOT}/library/borealis)
set(BOREALIS_LIBRARY ${BOREALIS_ROOT}/library)
set(JSON_ROOT ${KOMONO_ROOT}/library/json)

if (NOT EXISTS ${BOREALIS_LIBRARY}/CMakeLists.txt)
    message(FATAL_ERROR "Borealis が見つかりません。`git submodule update --init --recursive library/borealis` を実行してください")
endif ()
if (NOT EXISTS ${JSON_ROOT}/single_include/nlohmann/json.hpp)
    message(FATAL_ERROR "nlohmann/json が見つかりません。`git submodule update --init library/json` を実行してください")
endif ()

option(PLATFORM_SWITCH2 "build for Nintendo Switch 2 (kaiHEN)" OFF)
if (PLATFORM_SWITCH2)
    # libmpv の描画 API は OpenGL しかないので、Switch 2 でも Borealis を GL (EGL + Zink) で描く。
    # Borealis の既定は Vulkan なので、パッチ (patches/borealis/0001) で足したオプションで切り替える
    set(BOREALIS_SWITCH2_OPENGL ON CACHE BOOL "" FORCE)
endif ()

# Borealis (XITRIX 版) に Komono のパッチを当てる (patches/borealis/)
include(${KOMONO_ROOT}/cmake/KomonoPatches.cmake)
komono_apply_patches(${BOREALIS_ROOT} ${KOMONO_ROOT}/patches/borealis)

# Borealis のビルドオプションとツールチェーン(project() より前に読み込む必要がある)
include(${BOREALIS_LIBRARY}/cmake/commonOption.cmake)
include(${BOREALIS_LIBRARY}/cmake/toolchain.cmake)

project(Komono VERSION 0.1.0 LANGUAGES C CXX)

set(KOMONO_TITLE "Komono")
set(KOMONO_AUTHOR "Komono contributors")

list(APPEND CMAKE_MODULE_PATH ${KOMONO_ROOT}/cmake)
include(KomonoResources)
include(KomonoMpv)
include(KomonoCurl)
include(KomonoWebp)

add_subdirectory(${BOREALIS_LIBRARY} ${CMAKE_BINARY_DIR}/borealis EXCLUDE_FROM_ALL)

find_package(Threads REQUIRED)

# ソース
file(GLOB_RECURSE KOMONO_SRC CONFIGURE_DEPENDS ${KOMONO_ROOT}/src/*.cpp)
if (PLATFORM_SWITCH)
    # libnx の初期化(ネットワーク・romfs など)は Borealis 付属の実装を使う
    list(APPEND KOMONO_SRC ${BOREALIS_LIBRARY}/lib/platforms/switch/switch_wrapper.c)
endif ()

program_target(komono "${KOMONO_SRC}")
set_target_properties(komono PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)
target_include_directories(komono PRIVATE ${KOMONO_ROOT}/src)
# nlohmann/json はヘッダーだけのライブラリなので、インクルードパスを通すだけでよい
target_include_directories(komono SYSTEM PRIVATE ${JSON_ROOT}/single_include)
target_compile_definitions(komono PRIVATE
    KOMONO_VERSION="${PROJECT_VERSION}"
)
target_compile_options(komono PRIVATE -ffunction-sections -fdata-sections ${APP_PLATFORM_OPTION})
target_link_libraries(komono PRIVATE borealis ${CMAKE_THREAD_LIBS_INIT} ${APP_PLATFORM_LIB})
komono_link_mpv(komono)
komono_link_curl(komono)
komono_link_webp(komono)

# リソースとパッケージ
if (PLATFORM_DESKTOP)
    # 実行ファイルと同じ場所の resources/ を読む(作業ディレクトリをビルドディレクトリにして実行する)
    komono_add_resources(komono_resources ${CMAKE_BINARY_DIR}/resources)
    add_dependencies(komono komono_resources)
elseif (PLATFORM_SWITCH)
    include(KomonoSwitch)
    komono_add_resources(komono_resources ${CMAKE_BINARY_DIR}/romfs)
    komono_create_nro(komono komono_resources ${CMAKE_BINARY_DIR}/romfs)
endif ()
