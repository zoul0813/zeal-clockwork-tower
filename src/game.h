#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <zos_errors.h>
#include <zvb_gfx.h>
#include <zgdk/camera.h>
#include <zgdk/physics/body.h>
#include <zgdk/tilemap/flags.h>
#include "assets.h"

#define BACK_LAYER  0
#define FRONT_LAYER 1

#define MAP_SIZE 40 /* tiles, both ways */
/* the backdrop moves at half speed, so it can be smaller */
#define BACK_W 30
#define BACK_H 28

/* main.c */
extern gfx_context screen;
extern camera_t camera;
/* buttons down now, and buttons that just went down */
extern uint16_t held, pressed;

#define FLOORS 3
#define GEARS  6 /* to find on each floor */
extern uint8_t floor_number, gears_found;

/* The spring makes the robot go, and it is always running down */
#define SPRING_MAX 240
#define SPRING_LOW 60 /* the key starts to blink */
/* frames for each step: a full spring runs for a minute */
#define SPRING_RATE 15
extern uint8_t spring;
void spring_add(uint8_t steps);
void spring_lose(uint8_t steps);

typedef enum {
    PLAYING,
    WOUND_DOWN,
    CLIMBED
} state_t;
extern state_t state;
extern uint16_t seconds; /* since the climb began */

void read_input(void);
void draw(void);

/* title.c */
uint8_t title_run(void);
zos_err_t ending_run(void);

/* level.c */
#define HAZARD TF_USER1 /* our own flag, for tiles that hurt */
zos_err_t level_init(void);
zos_err_t level_load(uint8_t number);
void level_leave(void);
void level_open_door(void);
uint8_t level_at_door(void);
void level_turn_gears(void); /* while the screen is not being drawn */

/* player.c */
zos_err_t player_init(void);
void player_spawn(int16_t x, int16_t y);
void player_update(void);
void player_draw(void);
void player_hurt(int16_t from_x);
void player_bounce(void);
void player_leave(void);
void player_ride(const body_t* lift);
extern body_t body;   /* the part of the robot that touches things */
extern int8_t facing; /* -1 left, 1 right */

/* actors.c */
#define ACTORS 28 /* the most that one floor can hold */
zos_err_t actors_init(void);
void actors_clear(void);
void actor_place(uint8_t marker, int16_t x, int16_t y);
void actors_update(void);
void actors_draw(void);

/* hud.c */
#define TEXT_LINES  3
#define TEXT_LENGTH 20
#define HUD_SPRITES (11 + TEXT_LINES * TEXT_LENGTH)
zos_err_t hud_init(void);
void hud_show(uint8_t on);
void hud_update(void);
void text_show(uint8_t line, const char* words, uint8_t y);
void text_hide(void);
void write_time(char* out, uint16_t seconds); /* as 00:00 */

/* audio.c */
typedef enum {
    SONG_TITLE,
    SONG_TOWER,
    SONG_DAWN
} song_t;
typedef enum {
    SFX_JUMP,
    SFX_GEAR,
    SFX_KEY,
    SFX_HURT,
    SFX_STOMP,
    SFX_DOOR,
    SFX_TICK,
    SFX_STOP,
    SFX_BELL
} effect_t;
void audio_init(void);
void audio_play(song_t song);
void audio_effect(effect_t effect);
void audio_tick(void);
void audio_stop(void);
void audio_close(void);

/* save.c */
#define NO_TIME 0xFFFF
extern uint16_t best; /* seconds */
void best_load(void);
void best_save(void);

#endif
