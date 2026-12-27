/* The robot */
#include <zgdk/anims.h>
#include <zgdk/input.h>
#include <zgdk/physics/platformer.h>
#include <zgdk/sprites.h>
#include "game.h"

/* The part that touches things is smaller than the sprite */
#define BODY_W 10
#define BODY_H 26

#define CLIMB_SPEED 20
#define HURT_COST   40 /* of the 240 in a full spring */
/* flashing: nothing can hurt the robot again yet */
#define HURT_FRAMES 90
/* the first of those: thrown back, out of control */
#define STUN_FRAMES 16

/* How the robot moves, in sixteenths of a pixel each frame */
static const platformer_config_t feel = {
    .gravity  = 4,
    .max_fall = 80,
    /* jump_cut: let go early for a small jump */
    .jump_vel = -86,
    .jump_cut = -28,
    .accel    = 3,
    .decel    = 4,
    .max_run  = 28,
    /* frames of forgiveness at a ledge, and before landing */
    .coyote = 5,
    .buffer = 6,
};

static const uint8_t RUN[]  = { ROBOT_RUN1, ROBOT_RUN2, ROBOT_RUN3,
                                ROBOT_RUN4, ROBOT_RUN5, ROBOT_RUN6 };
static const uint8_t IDLE[] = { ROBOT_STAND, ROBOT_STAND, ROBOT_STAND,
                                ROBOT_BREATHE };

/* tiles, how many, frames for each, what to do at the end */
static const anim_def run       = { RUN, 6, 4, ANIM_LOOP };
static const anim_def idle      = { IDLE, 4, 24, ANIM_LOOP };
static const uint8_t JUMPING[]  = { ROBOT_JUMP };
static const uint8_t FALLING[]  = { ROBOT_FALL };
static const anim_def jump      = { JUMPING, 1, 1, ANIM_LOOP };
static const anim_def drop      = { FALLING, 1, 1, ANIM_LOOP };
static const uint8_t CLIMBING[] = { ROBOT_CLIMB1, ROBOT_CLIMB2 };
static const anim_def climbing  = { CLIMBING, 2, 8, ANIM_LOOP };
static anim_t animation;

static gfx_sprite* robot;
body_t body;
int8_t facing = 1;
static platformer_state_t control;
static uint8_t hurt; /* frames of flashing left */
static uint8_t hidden;

zos_err_t player_init(void)
{
    gfx_sprite sprite = { 0 };

    robot = sprites_register(sprite);
    if (!robot)
        return ERR_NO_MORE_MEMORY;

    /* two tiles tall */
    robot->options = SPRITE_OPTION_32PX;
    return load_tiles(&screen, "robot.zts", ROBOT_TILES);
}

/* x and y are the corner of the sprite */
void player_spawn(int16_t x, int16_t y)
{
    platformer_init(&body, &control, x + 3, y + 6, BODY_W, BODY_H);
    hurt = hidden = 0;
    facing        = 1;
}

/* Up or Down takes hold of a ladder. Left, Right or Jump lets go. */
static void climb(int8_t direction)
{
    uint8_t up   = (held & BUTTON_UP) != 0;
    uint8_t down = (held & BUTTON_DOWN) != 0;

    if (!platformer_ladder(&body, up, down, direction, CLIMB_SPEED))
        return;

    /* hold on to the middle of the ladder */
    if (!direction) {
        int16_t center = body_px(&body) + BODY_W / 2;
        body.x         = PHYSICS_FP((center & ~15) + 8 - BODY_W / 2);
    }

    /* over the top: stand on the last rung */
    if (body.vy < 0 && !(tileflags_at(body_px(&body) + BODY_W / 2,
                                      body_py(&body) + BODY_H - 2) &
                         TF_LADDER)) {
        body.y     = PHYSICS_FP(((body_py(&body) + BODY_H) & ~15) - BODY_H);
        body.vy    = 0;
        body.state = BODY_ON_GROUND;
    }
}

static void steer(void)
{
    int8_t direction = 0;

    if (held & BUTTON_LEFT)
        direction = -1;
    if (held & BUTTON_RIGHT)
        direction = 1;
    if (direction)
        facing = direction;
    robot->flags = facing < 0 ? SPRITE_FLIP_X : SPRITE_NONE;
    climb(direction);

    /* it says when a jump starts */
    if (platformer_update(&body, &feel, &control, direction,
                          (held & BUTTON_B) != 0,
                          (pressed & BUTTON_B) != 0))
        audio_effect(SFX_JUMP);
}

static void animate(void)
{
    const anim_def* next = &idle;

    if (platformer_is_climbing(&body))
        next = &climbing;
    else if (!(body.state & BODY_ON_GROUND))
        next = body.vy < 0 ? &jump : &drop;
    else if (held & (BUTTON_LEFT | BUTTON_RIGHT))
        next = &run;
    anim_play(&animation, next);

    /* holding still */
    if (next == &climbing && body.vy == 0)
        return;

    robot->tile = anim_tick(&animation);
}

/* from_x is where the danger is: the robot flies the other way */
void player_hurt(int16_t from_x)
{
    /* the floor is already over */
    if (state != PLAYING)
        return;
    if (hurt)
        return;

    hurt = HURT_FRAMES;

    /* let go of the ladder */
    body.state &= ~BODY_PASS_ONEWAY;
    body.vx     = body_px(&body) + BODY_W / 2 < from_x ? -28 : 28;
    body.vy     = -48;
    spring_lose(HURT_COST);
    audio_effect(SFX_HURT);
}

/* Off the back of a beetle: higher while Jump is held */
void player_bounce(void)
{
    body.vy = held & BUTTON_B ? feel.jump_vel : -56;
    audio_effect(SFX_STOMP);
}

/* Through the door */
void player_leave(void)
{
    hidden = 1;
}

/* Stand on a lift */
void player_ride(const body_t* lift)
{
    if (platformer_is_climbing(&body))
        return;

    body.y      = lift->y - PHYSICS_FP(BODY_H);
    body.vy     = 0;
    body.state |= BODY_ON_GROUND;
}

/* Look at the tile just above the robot's feet */
static void check_spikes(void)
{
    int16_t x = body_px(&body) + BODY_W / 2;

    if (!(tileflags_at(x, body_py(&body) + BODY_H - 5) & HAZARD))
        return;

    /* back the way it came */
    player_hurt(body.vx > 0 ? x + 1 : x - 1);
}

/* No spring left: stop listening, and drop to the ground */
static void wind_down(void)
{
    body.vx = 0;

    /* let go of the ladder */
    body.state &= ~BODY_PASS_ONEWAY;
    platformer_move(&body, &feel);
    robot->tile = ROBOT_OFF;
    hidden      = 0;
}

void player_update(void)
{
    if (state == WOUND_DOWN) {
        wind_down();
        return;
    }

    if (hurt)
        hurt--;
    if (hurt <= HURT_FRAMES - STUN_FRAMES)
        steer();
    platformer_move(&body, &feel);
    check_spikes();
    animate();

    /* four frames on, four frames off */
    hidden = hurt & 4;
}

/* From a place in the tower to a place on the screen. Sprites are placed 16
 * pixels right and down, and the body sits 3 in and 6 down inside the
 * sprite. */
void player_draw(void)
{
    robot->x = body_px(&body) - camera.x + 16 - 3;
    robot->y = body_py(&body) - camera.y + 16 - 6;

    /* off the left edge */
    if (hidden)
        robot->x = 0;
}
