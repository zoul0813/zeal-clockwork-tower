/* Clockwork Tower */
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_video.h>
#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include "game.h"

#define SPRITES (HUD_SPRITES + 1 + ACTORS)

gfx_context screen;
camera_t camera;
uint16_t held, pressed;
uint8_t floor_number, gears_found;
uint8_t spring;
state_t state;

static gfx_sprite sprites[SPRITES];
static uint16_t seconds; /* how long this climb has taken */
static uint8_t banner;   /* frames left to show the name of the floor */

static const char* const NAMES[FLOORS] = { "THE WORKSHOP", "THE GEARWORKS",
                                           "THE BELFRY" };

/* Every image in the tower, and the tile where each one starts. The title
 * covers them all. */
static const struct {
    const char* file;
    uint8_t first_tile;
} IMAGES[] = {
    { "tower.zts", TOWER_TILES },   { "backdrop.zts", BACKDROP_TILES },
    { "robot.zts", ROBOT_TILES },   { "steam.zts", STEAM_TILES },
    { "gear.zts", GEAR_TILES },     { "key.zts", KEY_TILES },
    { "beetle.zts", BEETLE_TILES }, { "lift.zts", LIFT_TILES },
    { "spark.zts", SPARK_TILES },   { "gauge.zts", GAUGE_TILES },
};
#define IMAGE_COUNT (sizeof(IMAGES) / sizeof(IMAGES[0]))

static zos_err_t load_images(void)
{
    uint8_t i;
    zos_err_t err = load_palette(&screen, "robot.ztp");

    for (i = 0; err == ERR_SUCCESS && i < IMAGE_COUNT; i++)
        err = load_tiles(&screen, IMAGES[i].file, IMAGES[i].first_tile);

    return err;
}

static zos_err_t init(void)
{
    zos_err_t err = input_init(1);

    if (err != ERR_SUCCESS)
        return err;

    gfx_enable_screen(0);
    err = gfx_initialize(ZVB_CTRL_VID_MODE_GFX_320_8BIT, &screen);
    if (err != GFX_SUCCESS)
        return err;

    sprites_clear(&screen);
    sprites_register_arena(sprites, SPRITES);

    /* the title needs letters before the tower is loaded, and nothing ever
     * covers them */
    err = load_tiles(&screen, "font.zts", FONT_TILES);
    if (err != ERR_SUCCESS)
        return err;

    /* sprites made first are drawn in front */
    err = hud_init();
    if (err != ERR_SUCCESS)
        return err;

    err = player_init();
    if (err != ERR_SUCCESS)
        return err;

    err = actors_init();
    if (err != ERR_SUCCESS)
        return err;

    err = level_init();
    if (err != ERR_SUCCESS)
        return err;

    audio_init();
    best_load();
    return camera_init_view(&camera, MAP_SIZE * 16, MAP_SIZE * 16, 320,
                            240);
}

void read_input(void)
{
    uint16_t before = held;

    held    = input_read();
    pressed = held & ~before;
}

/* Sprites change while the screen is not being drawn, so nothing tears */
void draw(void)
{
    player_draw();
    actors_draw();
    hud_update();
    gfx_wait_vblank(&screen);
    camera_scroll_layer(&camera, FRONT_LAYER, 0, 0);

    /* half speed looks further away */
    camera_scroll_layer(&camera, BACK_LAYER, 1, 1);

    /* The CPU copy turns interrupts off, and a key let go during it is
     * never heard. DMA leaves them on. */
    if (sprites_render_dma(&screen) != GFX_SUCCESS)
        sprites_render(&screen);
    level_turn_gears();
    gfx_wait_end_vblank(&screen);
    audio_tick();
}

static void follow_robot(void)
{
    camera_follow_target(&camera, body_px(&body), body_py(&body), body.w,
                         body.h, facing);
}

void spring_add(uint8_t steps)
{
    spring = spring > SPRING_MAX - steps ? SPRING_MAX : spring + steps;
}

void spring_lose(uint8_t steps)
{
    spring = spring > steps ? spring - steps : 0;
}

static void run_spring(void)
{
    static uint8_t timer;

    if (++timer < SPRING_RATE)
        return;

    timer = 0;
    spring_lose(1);
    if (spring < SPRING_LOW && !(spring & 3))
        audio_effect(SFX_TICK);
}

static void run_clock(void)
{
    static uint8_t timer;

    /* 60 frames in a second */
    if (++timer < 60)
        return;

    timer = 0;

    /* 99:59 is the most we can show */
    if (seconds < 5999)
        seconds++;
}

/* Nothing moves until Start is pressed again. Select gives up. */
static void pause(void)
{
    text_hide();
    text_show(0, "PAUSED", 100);

    do {
        read_input();
        draw();
    } while (!(pressed & (BUTTON_START | BUTTON_SELECT)));
    text_hide();
}

/* Put everything back to the start of the floor */
static zos_err_t start_floor(void)
{
    char title[] = "FLOOR 1";
    zos_err_t err;

    gfx_enable_screen(0);
    text_hide();
    actors_clear();

    /* the map says where everyone starts */
    err = level_load(floor_number);
    if (err != ERR_SUCCESS)
        return err;

    gears_found = 0;
    spring      = SPRING_MAX;
    state       = PLAYING;
    title[6]    = '1' + floor_number;
    text_show(0, title, 90);
    text_show(1, NAMES[floor_number], 108);
    banner = 120;

    /* go straight to the robot */
    camera.max_step = 0;
    follow_robot();
    hud_show(1);
    draw();

    /* then look 40 pixels ahead of it */
    camera.lead = 40;

    /* and never move faster than this */
    camera.max_step = 5;

    /* forget keys let go while loading */
    input_flush();
    gfx_enable_screen(1);
    return ERR_SUCCESS;
}

/* Out of the last door */
static void win(void)
{
    char time[]    = "TIME 00:00";
    char record[]  = "BEST 00:00";
    uint8_t frames = 250;

    write_time(time + 5, seconds);
    text_show(0, "YOU DID IT!", 90);
    text_show(1, time, 108);
    if (seconds < best) {
        best = seconds;
        best_save();
        text_show(2, "NEW BEST TIME", 126);
    } else {
        write_time(record + 5, best);
        text_show(2, record, 126);
    }

    while (frames--) {
        actors_update();
        draw();
    }
}

/* The floor is over: say why, wait a moment, then start the right floor */
static zos_err_t end_floor(void)
{
    uint8_t frames = 150;

    text_hide();
    if (state == WOUND_DOWN) {
        audio_effect(SFX_STOP);
        text_show(0, "WOUND DOWN", 90);
        text_show(1, "TRY THIS FLOOR AGAIN", 108);
    } else {
        audio_effect(SFX_DOOR);
        player_leave();
        if (++floor_number == FLOORS) {
            win();
            return ERR_SUCCESS;
        }

        text_show(0, "UP WE GO!", 90);
    }

    while (frames--) {
        if (state == WOUND_DOWN)
            player_update();

        /* the tower does not stop for us */
        actors_update();
        draw();
    }

    return start_floor();
}

/* One climb, from the first floor to the last door */
static zos_err_t play(void)
{
    zos_err_t err;

    gfx_enable_screen(0);
    err = load_images();
    if (err != ERR_SUCCESS)
        return err;

    floor_number = 0;
    seconds      = 0;
    err          = start_floor();
    audio_play(SONG_TOWER);

    while (err == ERR_SUCCESS && floor_number < FLOORS) {
        read_input();
        if (pressed & BUTTON_START)
            pause();
        if (pressed & BUTTON_SELECT)
            break;

        run_clock();
        run_spring();
        player_update();
        actors_update();
        if (spring == 0)
            state = WOUND_DOWN;
        else if (level_at_door())
            state = CLIMBED;
        follow_robot();
        if (banner && --banner == 0)
            text_hide();
        draw();
        if (state != PLAYING)
            err = end_floor();
    }

    return err;
}

/* Give the screen back to Zeal 8-bit OS */
static void leave(void)
{
    audio_close();
    camera_set(&camera, 0, 0);
    camera_scroll_layer(&camera, FRONT_LAYER, 0, 0);
    camera_scroll_layer(&camera, BACK_LAYER, 0, 0);
    sprites_clear(&screen);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, NULL);
}

int main(void)
{
    zos_err_t err = init();

    while (err == ERR_SUCCESS && title_run()) err = play();
    leave();
    return err;
}
