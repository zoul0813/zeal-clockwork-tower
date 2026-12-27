#ifndef ASSETS_H
#define ASSETS_H

#include <stdint.h>
#include <zos_errors.h>
#include <zvb_gfx.h>

/* Where each image's tiles start in video memory. One tile is 16 by 16
 * pixels. */
#define TOWER_TILES    0
#define BACKDROP_TILES 64
#define ROBOT_TILES    144

/* The tower's pieces that the robot can touch */
#define TILE_STONE      1 /* 15 of them, for every kind of edge */
#define TILE_BLOCK      16
#define TILE_PLANK      19 /* left, middle and right */
#define TILE_GIRDER     22 /* left, middle and right */
#define TILE_LADDER_TOP 25
#define TILE_LADDER     41
#define TILE_CRATE      32

/* The robot's images: two tiles each, head first */
#define ROBOT_STAND   144
#define ROBOT_BREATHE 146
#define ROBOT_RUN1    148
#define ROBOT_RUN2    150
#define ROBOT_RUN3    152
#define ROBOT_RUN4    154
#define ROBOT_RUN5    156
#define ROBOT_RUN6    158
#define ROBOT_JUMP    160
#define ROBOT_FALL    162
#define ROBOT_CLIMB1  164
#define ROBOT_CLIMB2  166

/* Read a whole file into memory */
zos_err_t load_file(const char* name, void* buffer, uint16_t size);

/* Copy colors (.ztp) and tiles (.zts) into video memory */
zos_err_t load_palette(gfx_context* screen, const char* name);
zos_err_t load_tiles(gfx_context* screen, const char* name,
                     uint8_t first_tile);

#endif
