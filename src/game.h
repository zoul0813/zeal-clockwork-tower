#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <zos_errors.h>
#include <zvb_gfx.h>
#include <zgdk/camera.h>
#include <zgdk/entities/animated_physics.h>
#include <zgdk/physics/platformer.h>
#include <zgdk/tilemap/flags.h>
#include "tiles.h"

#define BACK_LAYER   0
#define FRONT_LAYER  1

#define FLOORS       3
#define MAP_SIZE     40          /* tiles, both ways: a floor fits the hardware tilemap */
#define BACK_W       30          /* the backdrop scrolls at half speed, so it can be smaller */
#define BACK_H       28

/* The spring is the robot's health and its clock */
#define SPRING_MAX   240
#define SPRING_LOW   60
#define SPRING_RATE  15          /* frames per unit: a full spring runs for a minute */

typedef enum { PLAYING, WOUND_DOWN, CLIMBED } outcome_t;

/* main.c */
extern gfx_context screen;
extern camera_t camera;
extern uint16_t held, pressed;
extern uint8_t spring, gears_left, floor_no;
extern uint16_t seconds;
extern outcome_t outcome;
void read_input(void);
void end_frame(void);
void spring_add(uint8_t amount);
void spring_lose(uint8_t amount);

/* assets.c */
extern uint8_t work[];
#define WORK_SIZE    4096
zos_err_t assets_open(void);
void assets_close(void);
zos_err_t load_file(const char *name, void *buffer, uint16_t size);
zos_err_t load_tiles(const char *name, uint8_t first);
zos_err_t load_palette(const char *name);

/* level.c */
zos_err_t level_init(void);
zos_err_t level_load(uint8_t number);
void level_open_door(void);
void level_turn_gears(void);     /* in vblank */
uint8_t level_at_door(const body_t *body);

/* player.c */
extern animated_physics_entity_t robot;
zos_err_t player_init(void);
void player_spawn(int16_t x, int16_t y);
void player_update(void);
void player_hurt(int16_t from_x);
void player_bounce(void);
void player_ride(const body_t *lift);

/* actors.c */
#define ACTORS       28
extern entity_pool_t actors;
zos_err_t actors_init(void);
void actor_spawn(uint8_t marker, int16_t x, int16_t y);
void actors_update(void);
void spark_at(int16_t x, int16_t y);

/* hud.c */
#define HUD_SPRITES  12
#define TEXT_LINES   3
#define TEXT_LENGTH  20
zos_err_t hud_init(void);
void hud_show(uint8_t on);
void hud_update(void);
void text_show(uint8_t line, const char *text, uint8_t y);
void text_hide(void);
void text_number(char *out, uint16_t value, uint8_t digits);
void text_time(char *out, uint16_t value);   /* m:ss */

/* audio.c */
typedef enum { SONG_TITLE, SONG_TOWER, SONG_DAWN } song_t;
typedef enum { SFX_JUMP, SFX_GEAR, SFX_KEY, SFX_HURT, SFX_STOMP, SFX_DOOR, SFX_TICK, SFX_STOP, SFX_BELL } effect_t;
void audio_init(void);
void audio_play(song_t song);
void audio_stop(void);
void audio_effect(effect_t effect);
void audio_tick(void);
void audio_close(void);

/* title.c */
uint8_t title_run(void);         /* 0 to quit */
void ending_run(void);

#endif
