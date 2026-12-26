/* The title and the ending are the same picture under two palettes */
#include <zos_vfs.h>
#include <zgdk/input.h>
#include <zgdk/tilemap.h>
#include <zgdk/tilemap/scroll.h>
#include "game.h"

#define SAVE_FILE "clockwork.sav"
#define NO_TIME   0xFFFF

static uint16_t best = NO_TIME;
static uint8_t best_loaded;

static void load_best(void) {
    uint16_t size = sizeof(best);
    zos_dev_t file;
    if (best_loaded) return;
    best_loaded = 1;
    file = open(SAVE_FILE, O_RDONLY);
    if (file < 0) return;
    if (read(file, &best, &size) != ERR_SUCCESS || size != sizeof(best)) best = NO_TIME;
    close(file);
}

static void save_best(void) {
    uint16_t size = sizeof(best);
    zos_dev_t file = open(SAVE_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (file < 0) return;                        /* a read-only disk only loses the record */
    write(file, &best, &size);
    close(file);
}

static void show_picture(const char *palette) {
    uint8_t y;
    gfx_enable_screen(0);
    audio_stop();
    entity_pool_clear(&actors);
    physics_entities_sync(&actors);
    robot.physics.visual.hidden = 1;
    hud_show(0);
    text_hide();
    camera_set(&camera, 0, 0);
    tilemap_fill(&screen, FRONT_LAYER, TILE_EMPTY, 0, 0, 80, 40);
    load_tiles("title.tch", 0);
    load_file("title.ztm", work, 300);
    for (y = 0; y < 15; y++) gfx_tilemap_load(&screen, work + (uint16_t)y * 20, 20, BACK_LAYER, 0, y);
    load_palette(palette);
    /* tile 0 is a piece of sky now, so the front layer needs a clear tile: the font's space */
    tilemap_fill(&screen, FRONT_LAYER, FONT_SPACE, 0, 0, 80, 40);
    end_frame();
    gfx_enable_screen(1);
}

uint8_t title_run(void) {
    char record[] = "BEST 00:00";
    uint8_t blink = 0;

    load_best();
    show_picture("title.ztp");
    audio_play(SONG_TITLE);
    if (best != NO_TIME) {
        text_time(record + 5, best);
        text_show(1, record, 206);
    }
    input_flush();
    while (1) {
        read_input();
        if (pressed & (BUTTON_START | BUTTON_B)) return 1;
        if (pressed & BUTTON_SELECT) return 0;
        if ((blink & 63) == 0) text_show(0, blink & 64 ? "" : "PRESS START", 188);
        blink++;
        end_frame();
    }
}

static void wait(uint8_t frames) {
    while (frames--) {
        read_input();
        end_frame();
    }
}

void ending_run(void) {
    char time[] = "TIME 00:00";
    uint8_t strike, record = seconds < best;

    show_picture("title.ztp");
    wait(60);
    /* on the first stroke the hands jump to twelve and morning comes */
    load_palette("dawn.ztp");
    for (strike = 0; strike < 12; strike++) {
        audio_effect(SFX_BELL);
        wait(strike < 3 ? 64 : 34);
    }
    audio_play(SONG_DAWN);
    if (record) {
        best = seconds;
        save_best();
    }
    text_time(time + 5, seconds);
    text_show(0, "THE CLOCK STRIKES!", 170);
    text_show(1, time, 188);
    if (record) text_show(2, "NEW BEST TIME", 206);
    input_flush();
    do {
        read_input();
        end_frame();
    } while (!(pressed & (BUTTON_START | BUTTON_B)));
}
