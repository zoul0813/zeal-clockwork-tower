/* The best time, kept in a small file next to the game */
#include <zos_vfs.h>
#include "game.h"

#define SAVE_FILE "clockwork.sav"

uint16_t best = NO_TIME;

/* The first time there is no file, and that is fine */
void best_load(void)
{
    uint16_t size  = sizeof(best);
    zos_dev_t file = open(SAVE_FILE, O_RDONLY);

    if (file < 0)
        return;
    if (read(file, &best, &size) != ERR_SUCCESS || size != sizeof(best))
        best = NO_TIME;
    close(file);
}

void best_save(void)
{
    uint16_t size  = sizeof(best);
    zos_dev_t file = open(SAVE_FILE, O_WRONLY | O_CREAT | O_TRUNC);

    /* a disk we cannot write to only loses the record */
    if (file < 0)
        return;

    write(file, &best, &size);
    close(file);
}
