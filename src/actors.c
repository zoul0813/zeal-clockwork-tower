/* Everything that moves besides the robot: pickups, beetles, lifts, steam and sparks */
#include "game.h"
#include <zgdk/input.h>

enum { GEAR, KEY, BEETLE, LIFT, STEAM, SPARK };

#define GEAR_WINDS   24
#define KEY_WINDS    96
#define LIFT_SPEED   8           /* half a pixel a frame */
#define LIFT_FRAMES  192         /* one way: six tiles */
#define LIFT_REST    45          /* then a stop, long enough to step on */
#define STEAM_CYCLE  200
#define STEAM_WARN   110
#define STEAM_BLOW   140

typedef struct {
    animated_physics_entity_t entity;
    uint8_t timer;
} actor_t;

#define VISUAL(a) ((a)->entity.physics.visual)
#define BODY(a)   ((a)->entity.physics.body)

static const uint8_t F_GEAR[] = { SPR_GEAR1, SPR_GEAR2, SPR_GEAR3, SPR_GEAR4 };
static const uint8_t F_KEY[] = { SPR_KEY1, SPR_KEY2, SPR_KEY3, SPR_KEY2 };
static const uint8_t F_BEETLE[] = { SPR_BEETLE1, SPR_BEETLE2, SPR_BEETLE3 };
static const uint8_t F_LIFT[] = { SPR_LIFT };
static const uint8_t F_STEAM[] = { SPR_STEAM, SPR_STEAM2 };
static const uint8_t F_PUFF[] = { SPR_PUFF1, SPR_PUFF2 };
static const uint8_t F_SPARK[] = { SPR_SPARK1, SPR_SPARK2, SPR_SPARK3 };
static const anim_def A_GEAR = { F_GEAR, 4, 6, ANIM_LOOP };
static const anim_def A_KEY = { F_KEY, 4, 8, ANIM_LOOP };
static const anim_def A_BEETLE = { F_BEETLE, 3, 1, ANIM_LOOP };
static const anim_def A_LIFT = { F_LIFT, 1, 1, ANIM_LOOP };
static const anim_def A_STEAM = { F_STEAM, 2, 4, ANIM_LOOP };
static const anim_def A_PUFF = { F_PUFF, 2, 6, ANIM_LOOP };
static const anim_def A_SPARK = { F_SPARK, 3, 5, 0 };

entity_pool_t actors;
static actor_t storage[ACTORS];
static uint8_t carried;
static uint8_t clock;            /* pickups share one clock, so they all turn together */
static uint8_t hero_column, hero_row;

/* Positions are 12.4 fixed point and tiles are 16 pixels, so the high byte of a
 * position is its tile number. Comparing those bytes costs almost nothing. */
#define TILE_OF(position) ((uint8_t)((uint16_t)(position) >> 8))
#define NEAR(b) ((uint8_t)(TILE_OF((b)->x) - hero_column + 2) < 5 && (uint8_t)(TILE_OF((b)->y) - hero_row + 2) < 6)

zos_err_t actors_init(void) {
    return sprite_entities_init(&actors, storage, ACTORS, sizeof(actor_t));
}

/* A body smaller than its picture: inset by `side` left and right, `top` above */
static actor_t *spawn(uint8_t type, int16_t x, int16_t y, uint8_t side, uint8_t top, uint8_t height, const anim_def *anim) {
    actor_t *a = physics_entities_spawn(&actors, type, x + side, y + top, 16 - 2 * side, height);
    if (!a) return a;
    VISUAL(a).ox = -(int8_t)side;
    VISUAL(a).oy = -(int8_t)top;
    animated_physics_entity_play(&a->entity, anim);
    return a;
}

void actor_spawn(uint8_t marker, int16_t x, int16_t y) {
    actor_t *a;
    switch (marker) {
        case TILE_MARK_GEAR:
            spawn(GEAR, x, y, 2, 2, 12, &A_GEAR);
            break;
        case TILE_MARK_KEY:
            spawn(KEY, x, y, 2, 1, 14, &A_KEY);
            break;
        case TILE_MARK_BEETLE:
            a = spawn(BEETLE, x, y, 1, 5, 11, &A_BEETLE);
            if (a) BODY(a).vx = -8;
            break;
        case TILE_MARK_LIFT_H:
            a = spawn(LIFT, x, y, 0, 0, 8, &A_LIFT);
            if (a) BODY(a).vx = LIFT_SPEED;
            break;
        case TILE_MARK_LIFT_V:
            a = spawn(LIFT, x, y, 0, 0, 8, &A_LIFT);
            if (a) BODY(a).vy = -LIFT_SPEED;
            break;
        case TILE_VENT:
            a = spawn(STEAM, x, y - 32, 4, 4, 28, &A_STEAM);
            if (a) {
                VISUAL(a).tall = 1;
                VISUAL(a).hidden = 1;
                a->timer = (uint8_t)x;           /* neighbours blow at different times */
                while (a->timer >= STEAM_WARN) a->timer -= STEAM_WARN;     /* and start quiet */
            }
            break;
    }
}

void spark_at(int16_t x, int16_t y) {
    spawn(SPARK, x, y, 0, 0, 16, &A_SPARK);
}

static void collect(actor_t *a, uint8_t winds, effect_t effect) {
    int16_t x = PHYSICS_FP_INT(BODY(a).x) - 2, y = PHYSICS_FP_INT(BODY(a).y) - 2;
    entity_pool_free(&actors, a);
    spring_add(winds);
    audio_effect(effect);
    spark_at(x, y);
}

static void update_beetle(actor_t *a, body_t *hero) {
    body_t *b = &BODY(a);
    int16_t feet;

    b->x += b->vx;
    if (!(clock & 7)) {                          /* eight frames, four pixels: look where it is going */
        int16_t ahead = PHYSICS_FP_INT(b->x) + (b->vx < 0 ? -5 : b->w + 4);
        feet = PHYSICS_FP_INT(b->y) + b->h;
        /* turn at a wall, at an edge and at spikes */
        if ((tileflags_at(ahead, feet - 4) & (TF_SOLID | TF_USER1)) || !(tileflags_at(ahead, feet) & (TF_SOLID | TF_ONEWAY)))
            b->vx = -b->vx;
        VISUAL(a).flip = b->vx > 0 ? SPRITE_FLIP_X : 0;
        VISUAL(a).sprite->tile = anim_tick(&a->entity.anim);
    }
    if (!NEAR(b) || !body_overlap(b, hero)) return;
    feet = PHYSICS_FP_INT(b->y) + b->h;
    if (hero->vy > 0 && PHYSICS_FP_INT(hero->y) + hero->h < feet - 3) {
        spark_at(PHYSICS_FP_INT(b->x) - 1, PHYSICS_FP_INT(b->y) - 5);
        entity_pool_free(&actors, a);
        player_bounce();
        audio_effect(SFX_STOMP);
    } else {
        player_hurt(PHYSICS_FP_INT(b->x) + 7);
    }
}

static void update_lift(actor_t *a, body_t *hero) {
    body_t *b = &BODY(a);
    int16_t above;
    uint8_t moving = a->timer < LIFT_FRAMES;
    if (moving) {
        b->x += b->vx;
        b->y += b->vy;
    }
    if (++a->timer == LIFT_FRAMES + LIFT_REST) {
        a->timer = 0;
        b->vx = -b->vx;
        b->vy = -b->vy;
    }
    /* feet within a few pixels of the top, and not on the way up */
    if (!NEAR(b) || hero->vy < 0 || platformer_is_climbing(hero)) return;
    above = b->y - hero->y - PHYSICS_FP(26);
    if (above > PHYSICS_FP(1) || above < -PHYSICS_FP(8)) return;
    if (hero->x + PHYSICS_FP(hero->w) <= b->x || hero->x >= b->x + PHYSICS_FP(16)) return;
    if (!carried) {
        carried = 1;                             /* two segments, one push */
        if (moving) hero->x += b->vx;
    }
    player_ride(b);
}

static void update_steam(actor_t *a, body_t *hero) {
    switch (++a->timer) {
        case STEAM_WARN:                         /* a little puff at the nozzle */
            VISUAL(a).hidden = 0;
            VISUAL(a).tall = 0;
            VISUAL(a).oy = 12;
            animated_physics_entity_play(&a->entity, &A_PUFF);
            break;
        case STEAM_BLOW:
            VISUAL(a).tall = 1;
            VISUAL(a).oy = -4;
            animated_physics_entity_play(&a->entity, &A_STEAM);
            break;
        case STEAM_CYCLE:
            VISUAL(a).hidden = 1;
            a->timer = 0;
            break;
    }
    if (a->timer < STEAM_WARN) return;
    VISUAL(a).sprite->tile = anim_tick(&a->entity.anim);
    if (a->timer >= STEAM_BLOW && NEAR(&BODY(a)) && body_overlap(&BODY(a), hero)) player_hurt(PHYSICS_FP_INT(BODY(a).x) + 4);
}

/* Returns 1 when the actor was picked up */
static uint8_t update_pickup(actor_t *a, body_t *hero) {
    if (!NEAR(&BODY(a)) || !body_overlap(&BODY(a), hero)) return 0;
    if (VISUAL(a).type == KEY) {
        collect(a, KEY_WINDS, SFX_KEY);
        return 1;
    }
    collect(a, GEAR_WINDS, SFX_GEAR);
    if (--gears_left == 0) {
        level_open_door();
        audio_effect(SFX_DOOR);
    }
    return 1;
}

void actors_update(void) {
    actor_t *a;
    body_t *hero = &robot.physics.body;
    uint8_t gear_tile, key_tile;

    carried = 0;
    clock++;
    hero_column = TILE_OF(hero->x);
    hero_row = TILE_OF(hero->y);
    gear_tile = F_GEAR[(clock >> 3) & 3];
    key_tile = F_KEY[(clock >> 3) & 3];

    ENTITY_POOL_FOR_EACH(&actors, a, entity.physics.visual.type) {
        switch (VISUAL(a).type) {
            case GEAR:
                if (!update_pickup(a, hero)) VISUAL(a).sprite->tile = gear_tile;
                break;
            case KEY:
                if (!update_pickup(a, hero)) VISUAL(a).sprite->tile = key_tile;
                break;
            case BEETLE:
                update_beetle(a, hero);
                break;
            case LIFT:
                update_lift(a, hero);
                break;
            case STEAM:
                update_steam(a, hero);
                break;
            case SPARK:
                VISUAL(a).sprite->tile = anim_tick(&a->entity.anim);
                if (a->entity.anim.done) entity_pool_free(&actors, a);
                break;
        }
    }
}
