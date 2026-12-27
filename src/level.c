/* The floor of the tower that the robot is on */
#include <zgdk/tilemap.h>
#include "game.h"
#include "tints.h"

#define SOLID  TF_SOLID
#define PLANK  TF_ONEWAY /* stand on it, or jump up through it */
#define LADDER TF_LADDER

/* What the robot can do with each tile. Anything not listed is only
 * scenery. */
/* clang-format off */
static const uint8_t TILE_FLAGS[256] = {
    [TILE_STONE] = SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID,
                   SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID,
    [TILE_BLOCK] = SOLID, SOLID, SOLID,
    [TILE_PLANK] = PLANK, PLANK, PLANK,
    [TILE_GIRDER] = PLANK, PLANK, PLANK,
    [TILE_LADDER_TOP] = LADDER | PLANK, [TILE_LADDER] = LADDER,
    [TILE_CRATE] = SOLID, [TILE_VENT] = SOLID,
    [TILE_SPIKES] = HAZARD,
};
/* clang-format on */
TILEFLAGS_DEFINE_CACHE(MAP_SIZE);

static uint8_t map[MAP_SIZE * MAP_SIZE];
static Tilemap tilemap;
static uint8_t door_column, door_row, door_open;
static uint16_t gear_colors[4][GEAR_SHADES];
static uint8_t turn, turn_timer;

static zos_err_t load_map(const char* name, uint8_t width, uint8_t height,
                          uint8_t layer)
{
    uint16_t i, size = (uint16_t)width * height;
    zos_err_t err = load_file(name, map, size);

    if (err != ERR_SUCCESS)
        return err;

    /* a cell left empty in Tiled is 255 here; our see-through tile is 0 */
    for (i = 0; i < size; i++)
        if (map[i] == 255)
            map[i] = 0;

    return tilemap_load(&screen, &tilemap, map, width, height, layer, 0, 0);
}

/* Look through the map for markers and the door */
static void place_markers(void)
{
    const uint8_t* tile = map;
    uint8_t column, row;

    for (row = 0; row < MAP_SIZE; row++) {
        for (column = 0; column < MAP_SIZE; column++, tile++) {
            if (*tile == TILE_DOOR_SHUT) {
                door_column = column;
                door_row    = row;
            }

            if (*tile == MARK_START)
                player_spawn(column * 16, row * 16);
            else if ((*tile > MARK_START && *tile <= MARK_LAST) ||
                     *tile == TILE_VENT)
                actor_place(*tile, column * 16, row * 16);
        }
    }
}

/* Once, when the game starts */
zos_err_t level_init(void)
{
    zos_err_t err = load_tiles(&screen, "tower.zts", TOWER_TILES);

    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "backdrop.zts", BACKDROP_TILES);
    if (err != ERR_SUCCESS)
        return err;

    tileflags_register(TILE_FLAGS);
    return load_file("gears.ztp", gear_colors, sizeof(gear_colors));
}

/* Every time a floor starts */
zos_err_t level_load(uint8_t number)
{
    char back[]  = "back1.ztm";
    char floor[] = "floor1.ztm";
    zos_err_t err;

    /* the 1 becomes a 2 */
    back[4]  = '1' + number;
    floor[5] = '1' + number;

    /* the floor comes last: it stays in the map, and that is what the robot
     * stands on */
    err = load_map(back, BACK_W, BACK_H, BACK_LAYER);
    if (err != ERR_SUCCESS)
        return err;

    err = load_map(floor, MAP_SIZE, MAP_SIZE, FRONT_LAYER);
    if (err != ERR_SUCCESS)
        return err;

    place_markers();
    tileflags_refresh();
    gfx_palette_load(&screen, (void*)TINTS[number], sizeof(TINTS[number]),
                     TINT_FIRST);
    door_open = 0;
    return ERR_SUCCESS;
}

/* Draw the open door over the shut one */
void level_open_door(void)
{
    uint8_t tiles[2];
    uint8_t row;

    for (row = 0; row < 3; row++) {
        /* tower.gif has 16 tiles in a row */
        tiles[0] = TILE_DOOR_OPEN + row * 16;
        tiles[1] = tiles[0] + 1;
        gfx_tilemap_load(&screen, tiles, 2, FRONT_LAYER, door_column,
                         door_row + row);
    }

    door_open = 1;
}

/* 1 when the robot stands in the open door */
uint8_t level_at_door(void)
{
    int16_t across = body_px(&body) + (body.w >> 1) -
                     ((int16_t)door_column + 1) * 16;
    int16_t below  = body_py(&body) + body.h - (door_row + 3) * 16;

    if (!door_open)
        return 0;
    if (across <= -8 || across >= 8)
        return 0;
    if (below <= -24 || below > 0)
        return 0;
    return 1;
}

/* The gears turn without drawing a single tile: only their colors change */
void level_turn_gears(void)
{
    if (!door_open || ++turn_timer < 5)
        return;

    turn_timer = 0;
    turn       = (turn + 1) & 3;
    gfx_palette_load(&screen, gear_colors[turn], sizeof(gear_colors[turn]),
                     GEAR_COLORS);
}
