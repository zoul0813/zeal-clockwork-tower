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
#define STEAM_TILES    170
#define GEAR_TILES     176
#define KEY_TILES      180
#define BEETLE_TILES   183
#define LIFT_TILES     186
#define SPARK_TILES    187
#define GAUGE_TILES    192
#define FONT_TILES     208

/* The tower's pieces that the robot can touch */
#define TILE_STONE      1 /* 15 of them, for every kind of edge */
#define TILE_BLOCK      16
#define TILE_PLANK      19 /* left, middle and right */
#define TILE_GIRDER     22 /* left, middle and right */
#define TILE_LADDER_TOP 25
#define TILE_SPIKES     26
#define TILE_VENT       27
#define TILE_LADDER     41
#define TILE_CRATE      32

/* Shut and open doors sit side by side in tower.gif: 2 tiles wide, 3
 * tall */
#define TILE_DOOR_SHUT 28
#define TILE_DOOR_OPEN 30

/* Markers in the map. They only show in Tiled: here these tiles are
 * see-through. */
#define MARK_START  122
#define MARK_GEAR   123
#define MARK_KEY    124
#define MARK_BEETLE 125
#define MARK_LIFT_H 126 /* a lift that goes across */
#define MARK_LIFT_V 127 /* a lift that goes up */
#define MARK_LAST   127

/* The background gears are painted with the last 64 colors. gears.gif has
 * those colors four times over, for four positions of the gears. */
#define GEAR_COLORS 192
#define GEAR_SHADES 64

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
#define ROBOT_OFF     168

/* Things to find, and things to avoid */
#define GEAR1       176 /* four tiles of a turning gear */
#define GEAR2       177
#define GEAR3       178
#define GEAR4       179
#define KEY1        180 /* and three of a key */
#define KEY2        181
#define KEY3        182
#define STEAM1      170 /* two tiles tall */
#define STEAM2      172
#define PUFF1       174
#define PUFF2       175
#define BEETLE1     183
#define BEETLE2     184
#define BEETLE3     185
#define LIFT1       186
#define SPARK1      187
#define SPARK2      188
#define SPARK3      189
#define GAUGE_EMPTY 192 /* then 1, 2, 3 and 4 coils */

/* Letters: 0 to 9, A to Z, then a few signs */
#define FONT_DIGITS  208
#define FONT_LETTERS 218
#define FONT_SLASH   244
#define FONT_COLON   245
#define FONT_BANG    246
#define FONT_SPACE   251

/* Read a whole file into memory */
zos_err_t load_file(const char* name, void* buffer, uint16_t size);

/* Copy colors (.ztp) and tiles (.tch) into video memory */
zos_err_t load_palette(gfx_context* screen, const char* name);
zos_err_t load_tiles(gfx_context* screen, const char* name,
                     uint8_t first_tile);

#endif
