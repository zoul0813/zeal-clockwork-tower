/* Clockwork Tower: a wind-up robot climbs a stopped clock and starts it again */
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_video.h>
#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include <zgdk/tilemap/scroll.h>
#include "game.h"

#define ARENA (HUD_SPRITES + TEXT_LINES * TEXT_LENGTH + 1 + ACTORS)

gfx_context screen;
camera_t camera;
uint16_t held, pressed;
uint8_t spring, gears_left, floor_no;
uint16_t seconds;
outcome_t outcome;

static gfx_sprite arena[ARENA];
static uint8_t spring_timer, second_timer;

static const char *const NAMES[FLOORS] = { "THE WORKSHOP", "THE GEARWORKS", "THE BELFRY" };

void read_input(void) {
    uint16_t before = held;
    held = input_read();
    pressed = held & ~before;
}

/* Everything the player sees changes here, while the beam is off the screen */
void end_frame(void) {
    entity_view_set(camera.x, camera.y);
    physics_entities_sync(&actors);
    physics_entity_sync(&robot.physics);
    hud_update();
    gfx_wait_vblank(&screen);
    camera_scroll_layer(&camera, FRONT_LAYER, 0, 0);
    camera_scroll_layer(&camera, BACK_LAYER, 1, 1);
    sprites_render(&screen);
    level_turn_gears();
    gfx_wait_end_vblank(&screen);
    audio_tick();
}

void spring_add(uint8_t amount) {
    spring = spring > SPRING_MAX - amount ? SPRING_MAX : spring + amount;
}

void spring_lose(uint8_t amount) {
    spring = spring > amount ? spring - amount : 0;
}

static void follow_robot(void) {
    body_t *b = &robot.physics.body;
    camera_follow_target(&camera, PHYSICS_FP_INT(b->x), PHYSICS_FP_INT(b->y), b->w, b->h,
                         robot.physics.visual.flip ? -1 : 1);
}

static zos_err_t start_floor(void) {
    char number[] = "FLOOR 1";
    zos_err_t err;

    gfx_enable_screen(0);
    text_hide();
    entity_pool_clear(&actors);
    physics_entities_sync(&actors);
    err = level_load(floor_no);
    if (err != ERR_SUCCESS) return err;
    gears_left = 6;
    spring = SPRING_MAX;
    outcome = PLAYING;
    camera.max_step = 0;
    follow_robot();
    camera.lead = 40;
    camera.max_step = 5;
    hud_show(1);
    number[6] = '1' + floor_no;
    text_show(0, number, 90);
    text_show(1, NAMES[floor_no], 108);
    end_frame();
    gfx_enable_screen(1);
    return ERR_SUCCESS;
}

static void run_clocks(void) {
    if (++second_timer == 60) {
        second_timer = 0;
        if (seconds < 5999) seconds++;
    }
    if (++spring_timer == SPRING_RATE) {
        spring_timer = 0;
        spring_lose(1);
        if (spring < SPRING_LOW && !(spring & 3)) audio_effect(SFX_TICK);
    }
}

static void pause(void) {
    text_hide();
    text_show(0, "PAUSED", 100);
    do {
        read_input();
        end_frame();
        if (pressed & BUTTON_SELECT) break;
    } while (!(pressed & BUTTON_START));
    text_hide();
}

/* Returns when the robot winds down, reaches the open door, or the player gives up (0) */
static uint8_t play_floor(void) {
    uint8_t banner = 120;
    while (outcome == PLAYING) {
        read_input();
        if (pressed & BUTTON_START) pause();
        if (pressed & BUTTON_SELECT) return 0;
        run_clocks();
        player_update();
        actors_update();
        if (spring == 0) outcome = WOUND_DOWN;
        else if (level_at_door(&robot.physics.body)) outcome = CLIMBED;
        follow_robot();
        if (banner && --banner == 0) text_hide();
        end_frame();
    }
    return 1;
}

static void hold(uint8_t frames) {
    while (frames--) {
        read_input();
        if (outcome == WOUND_DOWN) player_update();
        actors_update();
        end_frame();
    }
}

static void play(void) {
    seconds = 0;
    floor_no = 0;
    gfx_enable_screen(0);
    audio_stop();
    load_tiles("tileset.tch", 0);
    load_palette("tileset.ztp");
    audio_play(SONG_TOWER);
    while (floor_no < FLOORS) {
        if (start_floor() != ERR_SUCCESS || !play_floor()) return;
        if (outcome == WOUND_DOWN) {
            audio_effect(SFX_STOP);
            text_show(0, "WOUND DOWN", 90);
            text_show(1, "TRY THIS FLOOR AGAIN", 108);
            hold(150);
        } else {
            robot.physics.visual.hidden = 1;
            audio_effect(SFX_DOOR);
            text_show(0, "UP WE GO!", 90);
            hold(90);
            floor_no++;
        }
    }
    ending_run();
}

static zos_err_t init(void) {
    zos_err_t err = input_init(1);
    if (err != ERR_SUCCESS) return err;
    err = assets_open();
    if (err != ERR_SUCCESS) return err;
    gfx_enable_screen(0);
    if (gfx_initialize(ZVB_CTRL_VID_MODE_GFX_320_8BIT, &screen) != GFX_SUCCESS) return ERR_FAILURE;
    sprites_clear(&screen);
    if (sprites_register_arena(arena, ARENA) != GFX_SUCCESS) return ERR_FAILURE;
    /* earlier sprites are drawn in front: words, then the robot, then the rest */
    if ((err = hud_init()) != ERR_SUCCESS) return err;
    if ((err = player_init()) != ERR_SUCCESS) return err;
    if ((err = actors_init()) != ERR_SUCCESS) return err;
    if ((err = level_init()) != ERR_SUCCESS) return err;
    if ((err = load_tiles("font.tch", FONT_FIRST)) != ERR_SUCCESS) return err;
    audio_init();
    return camera_init_view(&camera, MAP_SIZE * 16, MAP_SIZE * 16, 320, 240);
}

static void leave(void) {
    tilemap_scroll(FRONT_LAYER, 0, 0);
    tilemap_scroll(BACK_LAYER, 0, 0);
    sprites_clear(&screen);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, NULL);
}

int main(void) {
    zos_err_t err = init();
    if (err == ERR_SUCCESS) {
        while (title_run()) play();
        audio_close();
    }
    assets_close();
    leave();
    return err;
}
