/* The things in the tower that are not the robot */
#include <zgdk/entities/animated_physics.h>
#include <zgdk/sprites.h>
#include "game.h"

static const uint8_t TURNING[] = { GEAR1, GEAR2, GEAR3, GEAR4 };
static const anim_def turning  = { TURNING, 4, 6, ANIM_LOOP };

/* a sprite, a body and an animation in one */
static animated_physics_entity_t gear;

zos_err_t actors_init(void)
{
    gfx_sprite blank   = { 0 };
    gfx_sprite* sprite = sprites_register(blank);

    if (!sprite)
        return ERR_NO_MORE_MEMORY;

    /* the body is 12 by 12, in the middle of a 16 by 16 tile */
    animated_physics_entity_init(&gear, sprite, 7 * 16 + 2, 35 * 16 + 2, 12,
                                 12);
    gear.physics.visual.ox = gear.physics.visual.oy = -2;
    animated_physics_entity_play(&gear, &turning);
    return load_tiles(&screen, "gear.zts", GEAR_TILES);
}

void actors_update(void)
{
    gear.physics.visual.sprite->tile = anim_tick(&gear.anim);
    if (body_overlap(&gear.physics.body, &body))
        gear.physics.visual.hidden = 1;
}

void actors_draw(void)
{
    entity_view_set(camera.x, camera.y);
    physics_entity_sync(&gear.physics);
}
