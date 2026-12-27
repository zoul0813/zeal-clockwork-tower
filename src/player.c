/* The robot */
#include <zgdk/anims.h>
#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include "game.h"

#define SPEED   2 /* pixels a frame */
#define GRAVITY 1 /* added to the fall, every frame */
#define FLOOR_Y 192

static const uint8_t RUN[]  = { ROBOT_RUN1, ROBOT_RUN2, ROBOT_RUN3,
                                ROBOT_RUN4, ROBOT_RUN5, ROBOT_RUN6 };
static const uint8_t IDLE[] = { ROBOT_STAND, ROBOT_STAND, ROBOT_STAND,
                                ROBOT_BREATHE };

/* tiles, how many, frames for each, what to do at the end */
static const anim_def run  = { RUN, 6, 4, ANIM_LOOP };
static const anim_def idle = { IDLE, 4, 24, ANIM_LOOP };
static anim_t animation;

static gfx_sprite* robot;
static int16_t fall; /* pixels a frame, down is positive */

zos_err_t player_init(void)
{
    gfx_sprite sprite = { 0 };

    robot = sprites_register(sprite);
    if (!robot)
        return ERR_NO_MORE_MEMORY;

    robot->x = 168;
    robot->y = 60;

    /* two tiles tall */
    robot->options = SPRITE_OPTION_32PX;
    return load_tiles(&screen, "robot.zts", ROBOT_TILES);
}

static void move(void)
{
    if (buttons & BUTTON_LEFT) {
        robot->x     -= SPEED;
        robot->flags  = SPRITE_FLIP_X;
    }

    if (buttons & BUTTON_RIGHT) {
        robot->x     += SPEED;
        robot->flags  = SPRITE_NONE;
    }

    fall     += GRAVITY;
    robot->y += fall;
    if (robot->y >= FLOOR_Y) {
        robot->y = FLOOR_Y;
        fall     = 0;
    }
}

static void animate(void)
{
    uint16_t moving = buttons & (BUTTON_LEFT | BUTTON_RIGHT);

    anim_play(&animation, moving ? &run : &idle);
    robot->tile = anim_tick(&animation);
}

void player_update(void)
{
    move();
    animate();
}
