#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <zos_errors.h>
#include <zvb_gfx.h>
#include "assets.h"

/* main.c */
extern gfx_context screen;
extern uint16_t buttons;

/* player.c */
zos_err_t player_init(void);
void player_update(void);

#endif
