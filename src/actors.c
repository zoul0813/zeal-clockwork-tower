/* The things in the tower that are not the robot */
#include <zgdk/entities/animated_physics.h>
#include <zgdk/sprites.h>
#include "game.h"

typedef struct {
    /* a sprite, a body and an animation in one */
    animated_physics_entity_t entity;
    uint8_t timer;
} actor_t;

/* Shorter names for the parts we use most */
#define LOOK(a) ((a)->entity.physics.visual)
#define BODY(a) ((a)->entity.physics.body)
#define ANIM(a) ((a)->entity.anim)

/* the kinds of actor */
enum {
    GEAR,
    KEY,
    BEETLE,
    LIFT,
    STEAM,
    SPARK
};

#define GEAR_WINDS   24 /* how much spring each one gives back */
#define KEY_WINDS    96
#define BEETLE_SPEED 8 /* half a pixel each frame */

/* A lift goes six tiles one way, rests, then comes back */
#define LIFT_SPEED  8
#define LIFT_FRAMES 192
#define LIFT_REST   45

/* A vent's timer counts from 0 to STEAM_CYCLE, over and over */
#define STEAM_WARN  110
#define STEAM_BLOW  140
#define STEAM_CYCLE 200

static const uint8_t TURNING[]   = { GEAR1, GEAR2, GEAR3, GEAR4 };
static const uint8_t SHINING[]   = { KEY1, KEY2, KEY3, KEY2 };
static const anim_def turning    = { TURNING, 4, 6, ANIM_LOOP };
static const uint8_t SCUTTLING[] = { BEETLE1, BEETLE2, BEETLE3 };
static const anim_def shining    = { SHINING, 4, 8, ANIM_LOOP };
static const uint8_t FLASHING[]  = { SPARK1, SPARK2, SPARK3 };
/* ticked every 8 frames */
static const anim_def scuttling = { SCUTTLING, 3, 1, ANIM_LOOP };
static const uint8_t LIFTING[]  = { LIFT1 };
static const anim_def lifting   = { LIFTING, 1, 1, ANIM_LOOP };
static const uint8_t BLOWING[]  = { STEAM1, STEAM2 };
static const uint8_t PUFFING[]  = { PUFF1, PUFF2 };
static const anim_def blowing   = { BLOWING, 2, 4, ANIM_LOOP };
static const anim_def puffing   = { PUFFING, 2, 6, ANIM_LOOP };
/* once, then it is done */
static const anim_def flashing = { FLASHING, 3, 5, 0 };

static entity_pool_t actors;
static actor_t storage[ACTORS];
static uint8_t clock;       /* frames, for everything that moves in step */
static uint8_t column, row; /* the tile that the robot is in */
/* a lift has already moved the robot in this frame */
static uint8_t carried;

/* A position counts sixteenths of a pixel and a tile is 16 pixels wide, so
 * the high byte of a position is its tile. Comparing two bytes is much
 * cheaper than comparing boxes. */
#define TILE_OF(position) ((uint8_t)((uint16_t)(position) >> 8))

static uint8_t is_near(const body_t* b)
{
    /* 2 tiles left to 2 right */
    if ((uint8_t)(TILE_OF(b->x) - column + 2) > 4)
        return 0;

    /* 2 up to 3 down */
    return (uint8_t)(TILE_OF(b->y) - row + 2) < 6;
}

static uint8_t touches(const body_t* b)
{
    return is_near(b) && body_overlap(b, &body);
}

zos_err_t actors_init(void)
{
    zos_err_t err = sprite_entities_init(&actors, storage, ACTORS,
                                         sizeof(actor_t));

    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "gear.zts", GEAR_TILES);
    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "key.zts", KEY_TILES);
    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "beetle.zts", BEETLE_TILES);
    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "spark.zts", SPARK_TILES);
    if (err != ERR_SUCCESS)
        return err;

    err = load_tiles(&screen, "steam.zts", STEAM_TILES);
    if (err != ERR_SUCCESS)
        return err;
    return load_tiles(&screen, "lift.zts", LIFT_TILES);
}

void actors_clear(void)
{
    entity_pool_clear(&actors);
}

/* The body is smaller than the sprite: `side` in from the left and right,
 * `top` down */
static actor_t* spawn(uint8_t kind, int16_t x, int16_t y, uint8_t side,
                      uint8_t top, uint8_t height, const anim_def* anim)
{
    actor_t* a = physics_entities_spawn(&actors, kind, x + side, y + top,
                                        16 - 2 * side, height);

    /* the pool is full */
    if (!a)
        return 0;

    LOOK(a).ox = -side;
    LOOK(a).oy = -top;
    animated_physics_entity_play(&a->entity, anim);
    return a;
}

/* Turn a marker from the map into the thing it stands for */
void actor_place(uint8_t marker, int16_t x, int16_t y)
{
    actor_t* a;

    switch (marker) {
        case MARK_GEAR: spawn(GEAR, x, y, 2, 2, 12, &turning); break;
        case MARK_KEY: spawn(KEY, x, y, 2, 1, 14, &shining); break;
        case MARK_BEETLE:
            a = spawn(BEETLE, x, y, 1, 5, 11, &scuttling);
            if (a)
                BODY(a).vx = -BEETLE_SPEED;
            break;
        case MARK_LIFT_H:
            a = spawn(LIFT, x, y, 0, 0, 8, &lifting);
            if (a)
                BODY(a).vx = LIFT_SPEED;
            break;
        case MARK_LIFT_V:
            a = spawn(LIFT, x, y, 0, 0, 8, &lifting);
            if (a)
                BODY(a).vy = -LIFT_SPEED;
            break;

        /* the steam stands on top of its vent */
        case TILE_VENT:
            a = spawn(STEAM, x, y - 32, 4, 4, 28, &blowing);
            if (!a)
                break;

            LOOK(a).tall   = 1;
            LOOK(a).hidden = 1;

            /* neighbors blow at different times */
            a->timer = (uint8_t)x;

            /* and all start quiet */
            while (a->timer >= STEAM_WARN) a->timer -= STEAM_WARN;
            break;
    }
}

/* Replace an actor with a spark */
static void burst(actor_t* a)
{
    int16_t x = body_px(&BODY(a)) + LOOK(a).ox;
    int16_t y = body_py(&BODY(a)) + LOOK(a).oy;

    entity_pool_free(&actors, a);
    spawn(SPARK, x, y, 0, 0, 16, &flashing);
}

static void collect(actor_t* a)
{
    if (LOOK(a).type == KEY) {
        spring_add(KEY_WINDS);
        audio_effect(SFX_KEY);
    } else {
        spring_add(GEAR_WINDS);
        audio_effect(SFX_GEAR);
        if (++gears_found == GEARS) {
            level_open_door();
            audio_effect(SFX_DOOR);
        }
    }

    burst(a);
}

/* Walk, and turn around at a wall, at an edge and at spikes */
static void update_beetle(actor_t* a)
{
    body_t* b = &BODY(a);
    int16_t ahead, feet;

    if (!(clock & 7))
        LOOK(a).sprite->tile = anim_tick(&ANIM(a));
    b->x  += b->vx;
    ahead  = body_px(b) + (b->vx < 0 ? -1 : b->w);
    feet   = body_py(b) + b->h;
    if ((tileflags_at(ahead, feet - 4) & (TF_SOLID | HAZARD)) ||
        !(tileflags_at(ahead, feet) & (TF_SOLID | TF_ONEWAY)))
        b->vx = -b->vx;
    LOOK(a).flip = b->vx > 0 ? SPRITE_FLIP_X : SPRITE_NONE;

    if (!touches(b))
        return;

    /* falling, and still above it */
    if (body.vy > 0 && body_py(&body) + body.h < feet - 3) {
        burst(a);
        player_bounce();
    } else {
        player_hurt(body_px(b) + (b->w >> 1));
    }
}

/* Feet a few pixels from the top of the lift, and not on the way up? */
static uint8_t is_on(const body_t* lift)
{
    int16_t gap = lift->y - body.y - PHYSICS_FP(body.h);

    if (body.vy < 0 || gap > PHYSICS_FP(1) || gap < -PHYSICS_FP(8))
        return 0;
    if (body.x + PHYSICS_FP(body.w) <= lift->x ||
        body.x >= lift->x + PHYSICS_FP(16))
        return 0;
    return 1;
}

static void update_lift(actor_t* a)
{
    body_t* b      = &BODY(a);
    uint8_t riding = is_near(b) && is_on(b);

    if (a->timer < LIFT_FRAMES) {
        b->x += b->vx;
        b->y += b->vy;
        if (riding && !carried) {
            /* standing on two at once is still one push */
            carried  = 1;
            body.x  += b->vx;
        }
    }

    if (riding)
        player_ride(b);
    if (++a->timer == LIFT_FRAMES + LIFT_REST) {
        a->timer = 0;
        b->vx    = -b->vx;
        b->vy    = -b->vy;
    }
}

/* Quiet, then a puff as a warning, then a column of steam */
static void update_steam(actor_t* a)
{
    switch (++a->timer) {
        case STEAM_WARN:
            LOOK(a).hidden = 0;
            LOOK(a).tall   = 0;

            /* down at the nozzle */
            LOOK(a).oy = 12;
            animated_physics_entity_play(&a->entity, &puffing);
            break;
        case STEAM_BLOW:
            LOOK(a).tall = 1;
            LOOK(a).oy   = -4;
            animated_physics_entity_play(&a->entity, &blowing);
            break;
        case STEAM_CYCLE:
            LOOK(a).hidden = 1;
            a->timer       = 0;
            break;
    }

    /* nothing to see */
    if (a->timer < STEAM_WARN)
        return;

    LOOK(a).sprite->tile = anim_tick(&ANIM(a));
    if (a->timer >= STEAM_BLOW && touches(&BODY(a)))
        player_hurt(body_px(&BODY(a)) + 4);
}

void actors_update(void)
{
    actor_t* a;
    uint8_t gear_tile, key_tile;

    carried = 0;
    clock++;
    column = TILE_OF(body.x);
    row    = TILE_OF(body.y);

    /* every gear shows the same tile */
    gear_tile = TURNING[(clock >> 3) & 3];
    key_tile  = SHINING[(clock >> 3) & 3];

    ENTITY_POOL_FOR_EACH(&actors, a, entity.physics.visual.type) {
        switch (LOOK(a).type) {
            case GEAR:
                LOOK(a).sprite->tile = gear_tile;
                if (touches(&BODY(a)))
                    collect(a);
                break;
            case KEY:
                LOOK(a).sprite->tile = key_tile;
                if (touches(&BODY(a)))
                    collect(a);
                break;
            case BEETLE: update_beetle(a); break;
            case LIFT: update_lift(a); break;
            case STEAM: update_steam(a); break;
            case SPARK:
                LOOK(a).sprite->tile = anim_tick(&ANIM(a));
                if (ANIM(a).done)
                    entity_pool_free(&actors, a);
                break;
        }
    }
}

void actors_draw(void)
{
    entity_view_set(camera.x, camera.y);
    physics_entities_sync(&actors);
}
