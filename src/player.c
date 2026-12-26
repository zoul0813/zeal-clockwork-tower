#include <zgdk/input.h>
#include <zgdk/sprites.h>
#include "game.h"

#define ROBOT_W      10
#define ROBOT_H      26
#define CLIMB_SPEED  20
#define HURT_COST    40
#define HURT_FRAMES  90          /* flashing, cannot be hurt again */
#define STUN_FRAMES  16          /* thrown back, no control */

static const platformer_config_t feel = {
    .gravity = 4, .max_fall = 80, .jump_vel = -86, .jump_cut = -28,
    .accel = 3, .decel = 4, .max_run = 28,
    .coyote = 5, .buffer = 6, .air_jumps = 0,
};

static const uint8_t F_IDLE[] = { SPR_IDLE1, SPR_IDLE1, SPR_IDLE1, SPR_IDLE2 };
static const uint8_t F_RUN[] = { SPR_RUN1, SPR_RUN2, SPR_RUN3, SPR_RUN4, SPR_RUN5, SPR_RUN6 };
static const uint8_t F_JUMP[] = { SPR_JUMP };
static const uint8_t F_FALL[] = { SPR_FALL };
static const uint8_t F_CLIMB[] = { SPR_CLIMB1, SPR_CLIMB2 };
static const uint8_t F_OFF[] = { SPR_OFF };
static const anim_def A_IDLE = { F_IDLE, 4, 24, ANIM_LOOP };
static const anim_def A_RUN = { F_RUN, 6, 4, ANIM_LOOP };
static const anim_def A_JUMP = { F_JUMP, 1, 1, ANIM_LOOP };
static const anim_def A_FALL = { F_FALL, 1, 1, ANIM_LOOP };
static const anim_def A_CLIMB = { F_CLIMB, 2, 8, ANIM_LOOP };
static const anim_def A_OFF = { F_OFF, 1, 1, ANIM_LOOP };

animated_physics_entity_t robot;
static platformer_state_t control;
static uint8_t hurt;

#define body (&robot.physics.body)
#define look (&robot.physics.visual)

zos_err_t player_init(void) {
    gfx_sprite blank = { 0 };
    gfx_sprite *sprite = sprites_register(blank);
    if (!sprite) return ERR_NO_MORE_MEMORY;
    return animated_physics_entity_init(&robot, sprite, 0, 0, ROBOT_W, ROBOT_H);
}

void player_spawn(int16_t x, int16_t y) {
    platformer_init(body, &control, x + 3, y + 32 - ROBOT_H, ROBOT_W, ROBOT_H);
    look->tall = 1;
    look->ox = -3;
    look->oy = ROBOT_H - 32;
    look->flip = 0;
    look->hidden = 0;
    hurt = 0;
    animated_physics_entity_restart(&robot, &A_IDLE);
}

void player_hurt(int16_t from_x) {
    if (hurt) return;
    hurt = HURT_FRAMES;
    body->state &= ~BODY_PASS_ONEWAY;            /* knocked off the ladder */
    body->vy = -48;
    body->vx = PHYSICS_FP_INT(body->x) < from_x ? -28 : 28;
    audio_effect(SFX_HURT);
    spring_lose(HURT_COST);
}

void player_bounce(void) {
    body->vy = held & BUTTON_B ? feel.jump_vel : -56;
}

/* Stand on a lift: called for every lift the robot's feet are on */
void player_ride(const body_t *lift) {
    body->y = lift->y - PHYSICS_FP(ROBOT_H);
    body->vy = 0;
    body->state |= BODY_ON_GROUND;
}

static void choose_animation(int8_t direction) {
    const anim_def *next;
    uint8_t moving = 1;
    if (platformer_is_climbing(body)) {
        next = &A_CLIMB;
        moving = body->vy != 0;
    } else if (!(body->state & BODY_ON_GROUND)) {
        next = body->vy < 0 ? &A_JUMP : &A_FALL;
    } else {
        next = direction ? &A_RUN : &A_IDLE;
    }
    animated_physics_entity_play(&robot, next);
    if (moving) look->sprite->tile = anim_tick(&robot.anim);
}

static void climb(int8_t direction) {
    int16_t center = PHYSICS_FP_INT(body->x) + ROBOT_W / 2;
    int16_t feet = PHYSICS_FP_INT(body->y) + ROBOT_H;
    if (!platformer_ladder(body, (held & BUTTON_UP) != 0, (held & BUTTON_DOWN) != 0, direction, CLIMB_SPEED)) return;
    if (!direction) body->x = PHYSICS_FP((center & ~15) + 8 - ROBOT_W / 2);      /* hold the middle */
    if (body->vy < 0 && !(tileflags_at(center, feet - 2) & TF_LADDER)) {
        /* over the top: stand on the last rung */
        body->y = PHYSICS_FP((feet & ~15) - ROBOT_H);
        body->vy = 0;
        body->state &= ~BODY_PASS_ONEWAY;
        body->state |= BODY_ON_GROUND;
    }
}

void player_update(void) {
    int8_t direction = 0;
    int16_t x, y;

    if (outcome == WOUND_DOWN) {
        body->vx = 0;
        body->state &= ~BODY_PASS_ONEWAY;
        platformer_move(body, &feel);
        animated_physics_entity_play(&robot, &A_OFF);
        look->sprite->tile = SPR_OFF;
        look->hidden = 0;
        return;
    }
    if (hurt) hurt--;
    if (hurt <= HURT_FRAMES - STUN_FRAMES) {
        if (held & BUTTON_LEFT) direction = -1;
        if (held & BUTTON_RIGHT) direction = 1;
        if (direction) look->flip = direction < 0 ? SPRITE_FLIP_X : 0;
        climb(direction);
        if (platformer_update(body, &feel, &control, direction, (held & BUTTON_B) != 0, (pressed & BUTTON_B) != 0))
            audio_effect(SFX_JUMP);
    }
    platformer_move(body, &feel);

    x = PHYSICS_FP_INT(body->x) + ROBOT_W / 2;
    y = PHYSICS_FP_INT(body->y) + ROBOT_H;
    if (tileflags_at(x, y - 5) & TF_USER1) player_hurt(x + (body->vx > 0 ? 1 : -1));

    choose_animation(direction);
    look->hidden = hurt & 4;
}
