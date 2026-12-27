/* The first and the last thing the player sees: one image, by night and
 * by day */
#include <zgdk/input.h>
#include <zgdk/tilemap.h>
#include "game.h"

#define IMAGE_W 20 /* tiles: the whole screen */
#define IMAGE_H 15

static zos_err_t show_image(void)
{
    static uint8_t map[IMAGE_W * IMAGE_H];
    uint8_t y;
    zos_err_t err;

    gfx_enable_screen(0);

    audio_stop();
    level_leave();
    actors_clear();
    player_leave();
    hud_show(0);
    text_hide();
    camera_set(&camera, 0, 0);

    err = load_tiles(&screen, "title.tch", 0);
    if (err != ERR_SUCCESS)
        return err;

    err = load_file("title.ztm", map, sizeof(map));
    if (err != ERR_SUCCESS)
        return err;

    for (y = 0; y < IMAGE_H; y++)
        gfx_tilemap_load(&screen, map + (uint16_t)y * IMAGE_W, IMAGE_W,
                         BACK_LAYER, 0, y);

    err = load_palette(&screen, "title.ztp");
    if (err != ERR_SUCCESS)
        return err;

    /* tile 0 is a piece of sky now, so clear the front layer with the space
     * from the font */
    tilemap_fill(&screen, FRONT_LAYER, FONT_SPACE, 0, 0, 80, 40);
    draw();

    /* forget keys let go while loading */
    input_flush();
    gfx_enable_screen(1);
    return ERR_SUCCESS;
}

/* 1 to play, 0 to quit */
uint8_t title_run(void)
{
    char record[] = "BEST 00:00";
    uint8_t blink = 0;

    if (show_image() != ERR_SUCCESS)
        return 0;

    audio_play(SONG_TITLE);
    if (best != NO_TIME) {
        write_time(record + 5, best);
        text_show(1, record, 206);
    }

    while (1) {
        read_input();
        if (pressed & (BUTTON_START | BUTTON_B))
            break;
        if (pressed & BUTTON_SELECT)
            return 0;
        if ((blink & 63) == 0)
            text_show(0, blink & 64 ? "" : "PRESS START", 188);
        blink++;
        draw();
    }

    /* let go before we start loading */
    while (held) read_input();
    return 1;
}

static void wait(uint8_t frames)
{
    while (frames--) {
        read_input();
        draw();
    }
}

zos_err_t ending_run(void)
{
    char time[] = "TIME 00:00";
    uint8_t strike, record = seconds < best;
    zos_err_t err = show_image();

    if (err != ERR_SUCCESS)
        return err;

    wait(60);

    /* on the first stroke the hands jump to twelve and morning comes */
    err = load_palette(&screen, "dawn.ztp");
    if (err != ERR_SUCCESS)
        return err;

    for (strike = 0; strike < 12; strike++) {
        audio_effect(SFX_BELL);
        wait(strike < 3 ? 64 : 34);
    }

    audio_play(SONG_DAWN);
    if (record) {
        best = seconds;
        best_save();
    }

    write_time(time + 5, seconds);
    text_show(0, "THE CLOCK STRIKES!", 170);
    text_show(1, time, 188);
    if (record)
        text_show(2, "NEW BEST TIME", 206);

    do {
        read_input();
        draw();
    } while (!(pressed & (BUTTON_START | BUTTON_B)));
    return ERR_SUCCESS;
}
