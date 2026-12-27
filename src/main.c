/* Clockwork Tower */
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_video.h>
#include <zvb_gfx.h>
#include <zgdk/anims.h>
#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include "assets.h"

#define SPEED 2 /* pixels a frame */

static gfx_context screen;
static gfx_sprite sprites[1];
static gfx_sprite* robot;
static uint16_t buttons;

static const uint8_t RUN[]  = { ROBOT_RUN1, ROBOT_RUN2, ROBOT_RUN3,
                                ROBOT_RUN4, ROBOT_RUN5, ROBOT_RUN6 };
static const uint8_t IDLE[] = { ROBOT_STAND, ROBOT_STAND, ROBOT_STAND,
                                ROBOT_BREATHE };

/* tiles, how many, frames for each, what to do at the end */
static const anim_def run  = { RUN, 6, 4, ANIM_LOOP };
static const anim_def idle = { IDLE, 4, 24, ANIM_LOOP };
static anim_t animation;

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
    err = load_palette(&screen, "robot.ztp");
    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "robot.zts", ROBOT_TILES);
    if (err != ERR_SUCCESS)
        return err;

    sprites_register_arena(sprites, 1);
    robot       = sprites_register(sprites[0]);
    robot->x    = 168;
    robot->y    = 120;
    robot->tile = ROBOT_STAND;

    /* two tiles tall */
    robot->options = SPRITE_OPTION_32PX;
    gfx_enable_screen(1);
    return ERR_SUCCESS;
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

    if (buttons & BUTTON_UP)
        robot->y -= SPEED;
    if (buttons & BUTTON_DOWN)
        robot->y += SPEED;
}

static void animate(void)
{
    uint16_t moving = buttons & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP |
                                 BUTTON_DOWN);

    anim_play(&animation, moving ? &run : &idle);
    robot->tile = anim_tick(&animation);
}

/* Sprites change while the screen is not being drawn, so nothing tears */
static void draw(void)
{
    gfx_wait_vblank(&screen);
    sprites_render(&screen);
    gfx_wait_end_vblank(&screen);
}

/* Give the screen back to Zeal 8-bit OS */
static void leave(void)
{
    sprites_clear(&screen);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, NULL);
}

int main(void)
{
    zos_err_t err = init();

    if (err == ERR_SUCCESS) {
        do {
            buttons = input_read();
            move();
            animate();
            draw();
        } while (!(buttons & BUTTON_SELECT));
    }

    leave();
    return err;
}
