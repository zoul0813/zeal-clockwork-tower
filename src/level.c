/* The room around the robot */
#include <zgdk/tilemap.h>
#include <zgdk/tilemap/flags.h>
#include "game.h"

#define ROOM_W 20 /* tiles */
#define ROOM_H 15

#define SOLID TF_SOLID
#define PLANK TF_ONEWAY /* stand on it, or jump up through it */

/* What the robot can do with each tile. Anything not listed is only
 * scenery. */
/* clang-format off */
static const uint8_t TILE_FLAGS[256] = {
    [TILE_STONE] = SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID,
                   SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID,
    [TILE_BLOCK] = SOLID, SOLID, SOLID,
    [TILE_PLANK] = PLANK, PLANK, PLANK,
    [TILE_GIRDER] = PLANK, PLANK, PLANK,
    [TILE_CRATE] = SOLID,
};
/* clang-format on */
TILEFLAGS_DEFINE_CACHE(ROOM_H);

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

    err = tilemap_load(&screen, &tilemap, map, ROOM_W, ROOM_H, FRONT_LAYER,
                       0, 0);
    if (err != ERR_SUCCESS)
        return err;

    tileflags_register(TILE_FLAGS);
    tileflags_refresh();
    return ERR_SUCCESS;
}
