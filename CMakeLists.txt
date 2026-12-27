cmake_minimum_required(VERSION 3.16)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
file(MAKE_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

# Zeal 8-bit OS, the Video Board SDK, the Zeal Game Dev Kit and Zeal
# Archiver
set(ZOS_TOOLCHAIN sdcc)
include($ENV{ZOS_PATH}/cmake/zos_init.cmake)
zos_use(zvb)
zos_use(zgdk)
zos_use(zar)

project(clockwork C ASM)

find_package(ZVB_SDK REQUIRED)
find_package(ZGDK REQUIRED)
find_package(ZAR REQUIRED)

add_executable(clockwork
    src/main.c
    src/player.c
    src/level.c
    src/actors.c
    src/hud.c
    src/audio.c
    src/save.c
    src/title.c
    src/assets.c
)
target_link_libraries(clockwork PUBLIC zar zgdk zvb_gfx zvb_sound zvb_dma)

# Images: compressed, and cut into pieces that fit a 4096 byte buffer
# (.tch). They are all drawn with the same colors, so they share one
# palette.
tileset_chunks(clockwork MAX 4096 PALETTE assets/robot.ztp FILES
    assets/robot.gif
    assets/tower.gif
    assets/backdrop.gif
    assets/steam.gif
    assets/gear.gif
    assets/key.gif
    assets/beetle.gif
    assets/lift.gif
    assets/spark.gif
    assets/gauge.gif
    assets/font.gif
)

# A whole-screen image: keep each different tile once, and make the map
# that puts them back
tileset_chunks(clockwork MAX 4096 UNIQUE TILEMAP FILES assets/title.gif)

# Colors only: the lit gears, and dawn
gif2zeal(clockwork FILES
    assets/gears.gif
    assets/dawn.gif
)

# Maps: drawn in Tiled, turned into tile numbers (.ztm)
tiled2zeal(clockwork FILES
    assets/floor1.tmx
    assets/back1.tmx
    assets/floor2.tmx
    assets/back2.tmx
    assets/floor3.tmx
    assets/back3.tmx
)

# Songs: ready to use, so they are only copied
configure_file(assets/title.zmt assets/title.zmt COPYONLY)
configure_file(assets/tower.zmt assets/tower.zmt COPYONLY)
configure_file(assets/dawn.zmt assets/dawn.zmt COPYONLY)

# Writes bin/clockwork.bin
zos_add_outputs(clockwork)

# Everything in build/assets goes into bin/clockwork.zar. The archive needs
# a target of its own: zar_create makes its target wait for the archive, and
# the archive waits for clockwork.
add_custom_target(archive)
zar_create(archive INPUT assets OUTPUT clockwork.zar)
add_dependencies(archive_clockwork_zar clockwork)
