/* What stays still on the screen. Both layers scroll, so it is made of
 * sprites. */
#include <zgdk/sprites.h>
#include "game.h"

/* sprites are placed 16 pixels right and down */
#define HUD_X (262 + 16)
#define HUD_Y (6 + 16)

static gfx_sprite* count; /* the digit that changes */

static gfx_sprite* place(uint16_t x, uint8_t tile)
{
    gfx_sprite sprite = { 0 };

    sprite.x    = x;
    sprite.y    = HUD_Y;
    sprite.tile = tile;
    return sprites_register(sprite);
}

zos_err_t hud_init(void)
{
    place(HUD_X, GEAR1);
    count = place(HUD_X + 18, FONT_DIGITS);
    place(HUD_X + 28, FONT_SLASH);
    if (!place(HUD_X + 38, (uint8_t)(FONT_DIGITS + GEARS)))
        return ERR_NO_MORE_MEMORY;
    return load_tiles(&screen, "font.zts", FONT_TILES);
}

void hud_update(void)
{
    count->tile = FONT_DIGITS + gears_found;
}
