/* Clockwork Tower */
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_video.h>
#include <zvb_gfx.h>
#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include "assets.h"

static gfx_context screen;
static gfx_sprite sprites[1];
static gfx_sprite* robot;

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
    robot->tile = ROBOT_TILES;

    /* two tiles tall */
    robot->options = SPRITE_OPTION_32PX;
    gfx_enable_screen(1);
    return ERR_SUCCESS;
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
        while (!(input_read() & BUTTON_SELECT)) {
            gfx_wait_vblank(&screen);
            sprites_render(&screen);
            gfx_wait_end_vblank(&screen);
        }
    }

    leave();
    return err;
}
