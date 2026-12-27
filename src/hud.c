/* What stays still on the screen. Both layers scroll, so it is made of
 * sprites. */
#include <string.h>
#include <zgdk/sprites.h>
#include "game.h"

/* Sprites are placed 16 pixels right and down */
#define HUD_Y   (6 + 16)
#define KEY_X   (6 + 16)
#define GAUGE_X (24 + 16)
#define GEAR_X  (262 + 16)

#define GAUGES 6 /* pieces of spring, with four coils in each */
#define COILS  4

static gfx_sprite* count; /* the digit that changes */
static gfx_sprite* key;
static gfx_sprite* gauge;
static uint8_t shown;
static gfx_sprite* text; /* TEXT_LINES rows of TEXT_LENGTH letters */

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
    gfx_sprite blank = { 0 };
    uint8_t i;

    text = sprites_register(blank);

    for (i = 1; i < TEXT_LINES * TEXT_LENGTH; i++) sprites_register(blank);

    key   = place(KEY_X, KEY1);
    gauge = place(GAUGE_X, GAUGE_EMPTY);

    for (i = 1; i < GAUGES; i++) place(GAUGE_X + i * 16, GAUGE_EMPTY);
    place(GEAR_X, GEAR1);
    count = place(GEAR_X + 18, FONT_DIGITS);
    place(GEAR_X + 28, FONT_SLASH);
    if (!place(GEAR_X + 38, (uint8_t)(FONT_DIGITS + GEARS)))
        return ERR_NO_MORE_MEMORY;
    return ERR_SUCCESS;
}

/* The gauge and the counter, 11 sprites in a row from the key on */
void hud_show(uint8_t on)
{
    uint8_t i;

    shown = on;

    for (i = 0; i < HUD_SPRITES - TEXT_LINES * TEXT_LENGTH; i++)
        key[i].y = on ? HUD_Y : 0;
}

void hud_update(void)
{
    static uint8_t blink;
    /* 10 steps of spring for each coil */
    uint8_t coils = (spring + 9) / 10;
    uint8_t i;

    if (!shown)
        return;

    for (i = 0; i < GAUGES; i++) {
        uint8_t lit    = coils > COILS ? COILS : coils;
        gauge[i].tile  = GAUGE_EMPTY + lit;
        coils         -= lit;
    }

    blink++;
    key->y      = spring < SPRING_LOW && (blink & 16) ? 0 : HUD_Y;
    count->tile = FONT_DIGITS + gears_found;
}

static uint8_t letter(char c)
{
    if (c >= '0' && c <= '9')
        return FONT_DIGITS + (c - '0');
    if (c >= 'A' && c <= 'Z')
        return FONT_LETTERS + (c - 'A');
    if (c == ':')
        return FONT_COLON;
    return FONT_BANG;
}

/* Capital letters and digits, in the middle of the screen. A sprite at y 0
 * is out of sight. */
void text_show(uint8_t line, const char* words, uint8_t y)
{
    gfx_sprite* sprite = text + line * TEXT_LENGTH;
    uint8_t length     = strlen(words);
    /* letters are 10 pixels apart */
    uint16_t x = 160 + 16 - length * 5;
    uint8_t i;

    for (i = 0; i < TEXT_LENGTH; i++, sprite++, x += 10) {
        sprite->y = 0;
        if (i >= length || words[i] == ' ')
            continue;

        sprite->x    = x;
        sprite->y    = y + 16;
        sprite->tile = letter(words[i]);
    }
}

void text_hide(void)
{
    uint8_t i;

    for (i = 0; i < TEXT_LINES * TEXT_LENGTH; i++) text[i].y = 0;
}

void write_time(char* out, uint16_t seconds)
{
    uint8_t minutes = seconds / 60;
    uint8_t rest    = seconds % 60;

    out[0] = '0' + minutes / 10;
    out[1] = '0' + minutes % 10;
    out[2] = ':';
    out[3] = '0' + rest / 10;
    out[4] = '0' + rest % 10;
}
