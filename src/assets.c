/* Loads the files that sit next to clockwork.bin */
#include <zos_vfs.h>
#include <zgdk/file.h>
#include "assets.h"

#define PIECE 4096 /* 16 tiles at a time */

/* files pass through here on their way to video memory */
static uint8_t work[PIECE];

zos_err_t load_file(const char* name, void* buffer, uint16_t size)
{
    zos_err_t err;
    zos_dev_t file = open(name, O_RDONLY);

    if (file < 0)
        return -file;

    err = file_read_safe(file, buffer, &size);
    close(file);
    return err;
}

zos_err_t load_palette(gfx_context* screen, const char* name)
{
    /* 256 colors, two bytes each */
    zos_err_t err = load_file(name, work, 512);

    if (err != ERR_SUCCESS)
        return err;
    return gfx_palette_load(screen, work, 512, 0);
}

zos_err_t load_tiles(gfx_context* screen, const char* name,
                     uint8_t first_tile)
{
    gfx_tileset_options options = { 0 };
    uint16_t size               = PIECE;
    zos_err_t err               = ERR_SUCCESS;
    zos_dev_t file              = open(name, O_RDONLY);

    if (file < 0)
        return -file;

    /* one tile is 256 bytes */
    options.from_byte = (uint16_t)first_tile << 8;

    while (size == PIECE) {
        err = file_read_safe(file, work, &size);
        if (err != ERR_SUCCESS || size == 0)
            break;

        err = gfx_tileset_load(screen, work, size, &options);
        if (err != GFX_SUCCESS)
            break;

        options.from_byte += size;
    }

    close(file);
    return err;
}
