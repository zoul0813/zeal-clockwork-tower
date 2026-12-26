cmake_minimum_required(VERSION 3.16)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
file(MAKE_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
zos_use(zvb)
include($ENV{ZGDK_PATH}/cmake/zgdk_init.cmake)

project(clockwork C ASM)

add_executable(clockwork
    src/main.c
    src/assets.c
    src/level.c
    src/player.c
    src/actors.c
    src/hud.c
    src/audio.c
    src/title.c
)

find_package(ZVB_SDK REQUIRED CONFIG PATHS "$ENV{ZVB_SDK_PATH}/cmake" NO_DEFAULT_PATH)
find_package(ZGDK REQUIRED CONFIG PATHS "$ENV{ZGDK_PATH}/cmake" NO_DEFAULT_PATH)
find_package(ZAR REQUIRED CONFIG PATHS "$ENV{ZAR_PATH}/cmake" NO_DEFAULT_PATH)
target_link_libraries(clockwork PUBLIC zgdk zvb_gfx zvb_sound zvb_dma zar)

# -------------------------------
# Assets: GIF and TMX in, one clockwork.zar out
# -------------------------------
set(PACK ${CMAKE_BINARY_DIR}/pack)

# Pictures are cut into 4 KB pieces, so a small buffer can load them
tileset_chunks(clockwork GIF assets/tileset.gif MAX 4096 BUILD_DIR ${PACK})
tileset_chunks(clockwork GIF assets/font.gif MAX 4096 BUILD_DIR ${PACK})
tileset_chunks(clockwork GIF assets/title.gif MAX 4096 BUILD_DIR ${PACK} UNIQUE)

# The title also needs its tilemap; the ending and the gears only need their palettes
gif2zeal(clockwork FILES assets/title.gif assets/dawn.gif assets/gears.gif UNIQUE TILEMAP)

tiled2zeal(clockwork FILES
    assets/floor1.tmx assets/floor2.tmx assets/floor3.tmx
    assets/back1.tmx assets/back2.tmx assets/back3.tmx)

set(CONVERTED ${CMAKE_BINARY_DIR}/assets)
set(PACKED
    ${PACK}/tileset.tch ${PACK}/tileset.ztp ${PACK}/font.tch ${PACK}/title.tch
    ${CONVERTED}/title.ztp ${CONVERTED}/title.ztm ${CONVERTED}/dawn.ztp ${CONVERTED}/gears.ztp
    ${CONVERTED}/floor1.ztm ${CONVERTED}/floor2.ztm ${CONVERTED}/floor3.ztm
    ${CONVERTED}/back1.ztm ${CONVERTED}/back2.ztm ${CONVERTED}/back3.ztm
    ${CMAKE_SOURCE_DIR}/assets/title.zmt ${CMAKE_SOURCE_DIR}/assets/tower.zmt ${CMAKE_SOURCE_DIR}/assets/dawn.zmt)
set(ARCHIVE ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/clockwork.zar)
add_custom_target(clockwork_zar ALL
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_BINARY_DIR}/zar
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/zar
    COMMAND ${CMAKE_COMMAND} -E copy ${PACKED} ${CMAKE_BINARY_DIR}/zar
    COMMAND ${Python3_EXECUTABLE} $ENV{ZAR_PATH}/zar.py -i ${CMAKE_BINARY_DIR}/zar -o ${ARCHIVE}
    VERBATIM)
add_dependencies(clockwork_zar clockwork)

zos_add_outputs(clockwork)
