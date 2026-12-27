/* Everything the game loads comes out of one file: clockwork.zar */
#include <zar.h>
#include <zgdk/tileset.h>
#include "assets.h"

#define PACK  "clockwork.zar"
#define PIECE 4096 /* the same as MAX in CMakeLists.txt */

/* files pass through here on their way to video memory */
static uint8_t work[PIECE];
static zar_file_t pack;

zos_err_t load_file(const char* name, void* buffer, uint16_t size)
{
    zos_err_t err = zar_file_open(PACK, &pack);

    if (err != ERR_SUCCESS)
        return err;

    err = zar_entry_load(&pack, name, buffer, &size);
    zar_file_close(&pack);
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

static zos_err_t read_piece(void* entry, void* buffer, uint16_t* size)
{
    return zar_entry_read(&pack, entry, buffer, size);
}

/* Read a piece, unpack it into video memory, and go on until there are no
 * more */
zos_err_t load_tiles(gfx_context* screen, const char* name,
                     uint8_t first_tile)
{
    gfx_tileset_options options = { 0 };
    zar_entry_t entry;
    zos_err_t err = zar_file_open(PACK, &pack);

    if (err != ERR_SUCCESS)
        return err;

    /* one tile is 256 bytes */
    options.from_byte = (uint16_t)first_tile << 8;
    err               = zar_entry_from_name(&pack, name, &entry);
    if (err == ERR_SUCCESS)
        err = tileset_load_chunks(screen, read_piece, &entry,
                                  gfx_tileset_load_lz, work, PIECE,
                                  &options);
    zar_file_close(&pack);
    return err;
}
