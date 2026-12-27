/* The robot */
#include <zgdk/anims.h>
#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include "game.h"

/* Positions and speeds count in sixteenths of a pixel */
#define PIXELS(n)    ((n) * 16)
#define TO_PIXELS(n) ((n) >> 4)

#define SPEED   28 /* 1.75 pixels a frame */
#define GRAVITY 4  /* a quarter of a pixel, every frame */
#define JUMP    (-86)
#define FLOOR_Y PIXELS(192)

static const uint8_t RUN[]  = { ROBOT_RUN1, ROBOT_RUN2, ROBOT_RUN3,
                                ROBOT_RUN4, ROBOT_RUN5, ROBOT_RUN6 };
static const uint8_t IDLE[] = { ROBOT_STAND, ROBOT_STAND, ROBOT_STAND,
                                ROBOT_BREATHE };

/* tiles, how many, frames for each, what to do at the end */
static const anim_def run      = { RUN, 6, 4, ANIM_LOOP };
static const anim_def idle     = { IDLE, 4, 24, ANIM_LOOP };
static const uint8_t JUMPING[] = { ROBOT_JUMP };
static const uint8_t FALLING[] = { ROBOT_FALL };
static const anim_def jump     = { JUMPING, 1, 1, ANIM_LOOP };
static const anim_def drop     = { FALLING, 1, 1, ANIM_LOOP };
static anim_t animation;

static gfx_sprite* robot;
static int16_t x, y;
static int16_t fall; /* how fast, down is positive */
static uint8_t on_ground;

zos_err_t player_init(void)
{
    gfx_sprite sprite = { 0 };

    robot = sprites_register(sprite);
    if (!robot)
        return ERR_NO_MORE_MEMORY;

    x = PIXELS(168);
    y = PIXELS(60);

    /* two tiles tall */
    robot->options = SPRITE_OPTION_32PX;
    return load_tiles(&screen, "robot.zts", ROBOT_TILES);
}

static void move(void)
{
    if (held & BUTTON_LEFT) {
        x            -= SPEED;
        robot->flags  = SPRITE_FLIP_X;
    }

    if (held & BUTTON_RIGHT) {
        x            += SPEED;
        robot->flags  = SPRITE_NONE;
    }

    if (on_ground && (pressed & BUTTON_B))
        fall = JUMP;
    on_ground  = 0;
    fall      += GRAVITY;
    y         += fall;
    if (y >= FLOOR_Y) {
        y         = FLOOR_Y;
        fall      = 0;
        on_ground = 1;
    }

    robot->x = TO_PIXELS(x);
    robot->y = TO_PIXELS(y);
}

static void animate(void)
{
    const anim_def* next = &idle;

    if (!on_ground)
        next = fall < 0 ? &jump : &drop;
    else if (held & (BUTTON_LEFT | BUTTON_RIGHT))
        next = &run;
    anim_play(&animation, next);
    robot->tile = anim_tick(&animation);
}

void player_update(void)
{
    move();
    animate();
}
