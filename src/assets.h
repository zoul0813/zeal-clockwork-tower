#ifndef ASSETS_H
#define ASSETS_H

#include <stdint.h>
#include <zos_errors.h>
#include <zvb_gfx.h>

/* Where each image's tiles start in video memory. One tile is 16 by 16
 * pixels. */
#define ROBOT_TILES 144

/* Read a whole file into memory */
zos_err_t load_file(const char* name, void* buffer, uint16_t size);

/* Copy colors (.ztp) and tiles (.zts) into video memory */
zos_err_t load_palette(gfx_context* screen, const char* name);
zos_err_t load_tiles(gfx_context* screen, const char* name,
                     uint8_t first_tile);

#endif
