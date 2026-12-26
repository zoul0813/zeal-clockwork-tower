#include <zgdk/tilemap.h>
#include "game.h"

#define DOOR_W  2
#define DOOR_H  3
#define SHEET_W 16               /* tiles in a row of tileset.gif */

#define SOLID   TF_SOLID
#define HAZARD  TF_USER1

/* What the robot can do with each tile. Anything not listed is scenery. */
static const uint8_t TILE_FLAGS[256] = {
    [1] = SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID, SOLID,
    [TILE_STONE_BLOCK] = SOLID, [TILE_STONE_ALT] = SOLID, SOLID,
    [TILE_PLANK_L] = TF_ONEWAY, TF_ONEWAY, TF_ONEWAY, TF_ONEWAY, TF_ONEWAY, TF_ONEWAY,
    [TILE_LADDER_TOP] = TF_LADDER | TF_ONEWAY, [TILE_LADDER] = TF_LADDER,
    [TILE_SPIKES] = HAZARD, [TILE_VENT] = SOLID, [TILE_CRATE] = SOLID,
};
TILEFLAGS_DEFINE_CACHE(MAP_SIZE);

/* Each floor tints the stone and the back wall: 7 + 6 colours from palette slot 4 */
static const uint16_t TINTS[FLOORS][13] = {
#define C(r, g, b) RGB888_TO_RGB565(r##U, g##U, b##U)
    { C(25,22,38), C(48,36,60), C(74,54,80), C(104,78,104), C(140,112,132), C(182,156,166), C(222,206,204),
      C(22,17,26), C(31,23,35), C(42,31,46), C(54,40,58), C(68,51,72), C(86,66,90) },
    { C(14,26,32), C(24,46,54), C(38,70,74), C(58,98,98), C(90,132,126), C(138,174,160), C(196,216,198),
      C(10,18,24), C(14,26,33), C(20,36,44), C(27,48,56), C(35,61,68), C(48,78,84) },
    { C(16,18,42), C(32,36,74), C(50,56,106), C(74,84,140), C(108,122,176), C(156,172,212), C(212,222,240),
      C(11,13,30), C(16,19,42), C(22,26,56), C(29,35,71), C(38,46,88), C(52,62,110) },
#undef C
};

static uint8_t map[MAP_SIZE * MAP_SIZE];
static Tilemap tilemap;
static uint8_t gear_colors[4 * GEAR_SHADES * 2];     /* four positions of the big gears */
static uint8_t turn, turn_timer;
static uint8_t door_x, door_y, door_open;

zos_err_t level_init(void) {
    tileflags_register(TILE_FLAGS);
    return load_file("gears.ztp", gear_colors, sizeof(gear_colors));
}

/* The markers drawn in Tiled become actors, and their tiles become empty */
static void place_actors(void) {
    uint8_t *tile = map;
    uint8_t tx, ty;
    for (ty = 0; ty < MAP_SIZE; ty++) {
        for (tx = 0; tx < MAP_SIZE; tx++, tile++) {
            uint8_t t = *tile;
            if (t == 255) {
                *tile = TILE_EMPTY;              /* tiled2zeal's empty cell */
            } else if (t == TILE_DOOR_SHUT) {
                door_x = tx;
                door_y = ty;
            } else if (t >= TILE_MARK_START && t <= TILE_MARK_LIFT_V) {
                *tile = TILE_EMPTY;
                if (t == TILE_MARK_START) player_spawn((int16_t)tx << 4, (int16_t)ty << 4);
                else actor_spawn(t, (int16_t)tx << 4, (int16_t)ty << 4);
            } else if (t == TILE_VENT) {
                actor_spawn(t, (int16_t)tx << 4, (int16_t)ty << 4);
            }
        }
    }
}

zos_err_t level_load(uint8_t number) {
    char name[] = "floor1.ztm";
    char back[] = "back1.ztm";
    zos_err_t err;

    /* the backdrop only has to be drawn; the floor drawn after it is the one we stand on */
    back[4] = '1' + number;
    err = load_file(back, work, BACK_W * BACK_H);
    if (err != ERR_SUCCESS) return err;
    err = tilemap_load(&screen, &tilemap, work, BACK_W, BACK_H, BACK_LAYER, 0, 0);
    if (err != ERR_SUCCESS) return err;

    name[5] = '1' + number;
    err = load_file(name, map, sizeof(map));
    if (err != ERR_SUCCESS) return err;
    place_actors();
    err = tilemap_load(&screen, &tilemap, map, MAP_SIZE, MAP_SIZE, FRONT_LAYER, 0, 0);
    if (err != ERR_SUCCESS) return err;
    tileflags_refresh();

    gfx_palette_load(&screen, (void *)TINTS[number], sizeof(TINTS[number]), 4);
    gfx_palette_load(&screen, gear_colors, GEAR_SHADES * 2, GEAR_COLORS);
    door_open = 0;
    turn = turn_timer = 0;
    return camera_init_view(&camera, MAP_SIZE * 16, MAP_SIZE * 16, 320, 240);
}

/* Shut and open doors sit side by side in the tileset */
void level_open_door(void) {
    uint8_t row;
    for (row = 0; row < DOOR_H; row++) {
        uint8_t tiles[DOOR_W];
        tiles[0] = TILE_DOOR_OPEN + row * SHEET_W;
        tiles[1] = tiles[0] + 1;
        gfx_tilemap_load(&screen, tiles, DOOR_W, FRONT_LAYER, door_x, door_y + row);
    }
    door_open = 1;
}

uint8_t level_at_door(const body_t *body) {
    int16_t dx = PHYSICS_FP_INT(body->x) + (body->w >> 1) - ((int16_t)door_x + 1) * 16;
    int16_t bottom = PHYSICS_FP_INT(body->y) + body->h - ((int16_t)door_y + DOOR_H) * 16;
    return door_open && dx > -8 && dx < 8 && bottom <= 0 && bottom > -24;
}

/* The gears turn without drawing a single tile: only their colours move */
void level_turn_gears(void) {
    if (!door_open || ++turn_timer < 5) return;
    turn_timer = 0;
    turn = (turn + 1) & 3;
    gfx_palette_load(&screen, gear_colors + (uint16_t)turn * (GEAR_SHADES * 2), GEAR_SHADES * 2, GEAR_COLORS);
}
