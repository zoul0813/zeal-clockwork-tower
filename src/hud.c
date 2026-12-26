/* Both layers scroll, so everything that stays still on screen is made of sprites */
#include <zgdk/sprites.h>
#include "game.h"

#define GAUGE_TILES  6           /* 40 spring units each */
#define COILS        4
#define HUD_Y        (6 + 16)    /* sprites are positioned 16 px down and right */

static gfx_sprite *hud, *text;
static uint8_t shown, last_coils, last_gears, blink;

static uint8_t glyph(char c) {
    if (c >= '0' && c <= '9') return FONT_FIRST + c - '0';
    if (c >= 'A' && c <= 'Z') return FONT_FIRST + 10 + c - 'A';
    switch (c) {
        case '/': return FONT_FIRST + 36;
        case ':': return FONT_FIRST + 37;
        case '!': return FONT_FIRST + 38;
        case '.': return FONT_FIRST + 39;
        case '-': return FONT_FIRST + 40;
        case '\'': return FONT_FIRST + 41;
        case '?': return FONT_FIRST + 42;
    }
    return FONT_SPACE;
}

static gfx_sprite *reserve(uint8_t count) {
    gfx_sprite blank = { 0 };
    gfx_sprite *first = sprites_register(blank);
    while (--count) if (!sprites_register(blank)) return 0;
    return first;
}

zos_err_t hud_init(void) {
    hud = reserve(HUD_SPRITES);
    text = reserve(TEXT_LINES * TEXT_LENGTH);
    return hud && text ? ERR_SUCCESS : ERR_NO_MORE_MEMORY;
}

static void put(uint8_t i, uint16_t x, uint8_t tile) {
    hud[i].x = x + 16;
    hud[i].y = shown ? HUD_Y : 0;
    hud[i].tile = tile;
}

void hud_show(uint8_t on) {
    uint8_t i;
    shown = on;
    last_coils = last_gears = 0xFF;
    put(0, 6, SPR_KEY1);
    for (i = 0; i < GAUGE_TILES; i++) put(1 + i, 24 + i * 16, SPR_GAUGE);
    put(7, 262, SPR_GEAR1);
    put(8, 280, glyph('0'));
    put(9, 290, glyph('/'));
    put(10, 300, glyph('6'));
}

void hud_update(void) {
    uint8_t i, coils = (uint8_t)(spring + 9) / 10;
    if (!shown) return;
    if (spring < SPRING_LOW) {
        blink++;
        hud[0].y = blink & 16 ? 0 : HUD_Y;
    } else {
        hud[0].y = HUD_Y;
    }
    if (coils != last_coils) {
        uint8_t left = last_coils = coils;
        for (i = 0; i < GAUGE_TILES; i++) {
            uint8_t lit = left > COILS ? COILS : left;
            hud[1 + i].tile = SPR_GAUGE + lit;
            left -= lit;
        }
    }
    if (gears_left != last_gears) {
        last_gears = gears_left;
        hud[8].tile = glyph('0' + 6 - gears_left);
    }
}

void text_show(uint8_t line, const char *string, uint8_t y) {
    gfx_sprite *s = text + line * TEXT_LENGTH;
    uint8_t length = 0, i;
    uint16_t x;
    while (string[length]) length++;
    x = 160 - length * 5 + 16;                   /* 10 px a letter */
    for (i = 0; i < TEXT_LENGTH; i++, s++, x += 10) {
        s->y = 0;
        if (i >= length || string[i] == ' ') continue;
        s->x = x;
        s->y = y + 16;
        s->tile = glyph(string[i]);
    }
}

void text_hide(void) {
    uint8_t i;
    for (i = 0; i < TEXT_LINES * TEXT_LENGTH; i++) text[i].y = 0;
}

void text_number(char *out, uint16_t value, uint8_t digits) {
    while (digits--) {
        out[digits] = '0' + value % 10;
        value /= 10;
    }
}

void text_time(char *out, uint16_t value) {
    text_number(out, value / 60, 2);
    out[2] = ':';
    text_number(out + 3, value % 60, 2);
}
