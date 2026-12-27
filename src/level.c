/* The room around the robot */
#include <zgdk/tilemap.h>
#include "game.h"

#define ROOM_W 20 /* tiles */
#define ROOM_H 15

static uint8_t map[ROOM_W * ROOM_H];
static Tilemap tilemap;

/* Bricks behind everything, in four kinds so the wall does not look
 * stamped */
static void draw_wall(void)
{
    uint8_t row[ROOM_W];
    uint8_t x, y;

    for (y = 0; y < ROOM_H; y++) {
        for (x = 0; x < ROOM_W; x++)
            row[x] = TILE_WALL + ((x * 5 + y * 3 + x * y) & 3);

        gfx_tilemap_load(&screen, row, ROOM_W, BACK_LAYER, 0, y);
    }
}

zos_err_t level_load(void)
{
    uint16_t i;
    zos_err_t err = load_tiles(&screen, "tower.zts", TOWER_TILES);

    if (err != ERR_SUCCESS)
        return err;

    draw_wall();
    err = load_file("room.ztm", map, sizeof(map));
    if (err != ERR_SUCCESS)
        return err;

    /* a cell left empty in Tiled is 255 here; our see-through tile is 0 */
    for (i = 0; i < sizeof(map); i++)
        if (map[i] == 255)
            map[i] = 0;

    return tilemap_load(&screen, &tilemap, map, ROOM_W, ROOM_H, FRONT_LAYER,
                        0, 0);
}
