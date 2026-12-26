/* Everything the game loads comes from clockwork.zar */
#include <zar.h>
#include <zgdk/tileset.h>
#include "game.h"

uint8_t work[WORK_SIZE];         /* tiles pass through here on their way to video memory */
static zar_file_t pack;

zos_err_t assets_open(void) {
    return zar_file_open("clockwork.zar", &pack);
}

void assets_close(void) {
    zar_file_close(&pack);
}

zos_err_t load_file(const char *name, void *buffer, uint16_t size) {
    return zar_entry_load(&pack, name, buffer, &size);
}

static zos_err_t read_chunk(void *entry, void *buffer, uint16_t *size) {
    return zar_entry_read(&pack, (zar_entry_t *)entry, buffer, size);
}

zos_err_t load_tiles(const char *name, uint8_t first) {
    zar_entry_t entry;
    gfx_tileset_options options = { 0 };
    zos_err_t err = zar_entry_from_name(&pack, name, &entry);
    if (err != ERR_SUCCESS) return err;
    options.from_byte = (uint16_t)first << 8;    /* 256 bytes a tile */
    return tileset_load_chunks(&screen, read_chunk, &entry, gfx_tileset_load_lz, work, WORK_SIZE, &options);
}

zos_err_t load_palette(const char *name) {
    zos_err_t err = load_file(name, work, 512);
    if (err == ERR_SUCCESS) gfx_palette_load(&screen, work, 512, 0);
    return err;
}
