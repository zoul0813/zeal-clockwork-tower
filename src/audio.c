/* Music on the first three voices, sound effects on the last one.
 * The songs were made with Zeal Music Tracker. */
#include <zgdk/sound.h>
#include <zgdk/sound/tracker.h>
#include <zgdk/sound/sfx.h>
#include "game.h"

#define PATTERNS 4
#define SONG_MAX 900

static const char* const SONGS[] = { "title.zmt", "tower.zmt", "dawn.zmt" };

/* Each piece: the shape of the sound, where its pitch starts and ends, and
 * how many frames */
static const sfx_seg S_JUMP[]  = { SFX_SEG(WAV_SQUARE, 260, 620, 9),
                                   SFX_END };
static const sfx_seg S_GEAR[]  = { SFX_SEG(WAV_TRIANGLE, 1047, 1047, 4),
                                   SFX_SEG(WAV_TRIANGLE, 1568, 1568, 4),
                                   SFX_SEG(WAV_TRIANGLE, 2093, 2093, 8),
                                   SFX_END };
static const sfx_seg S_KEY[]   = { SFX_SEG(WAV_SAWTOOTH, 200, 420, 4),
                                   SFX_SEG(WAV_SAWTOOTH, 260, 540, 4),
                                   SFX_SEG(WAV_SAWTOOTH, 340, 700, 4),
                                   SFX_SEG(WAV_SAWTOOTH, 440, 900, 6),
                                   SFX_END };
static const sfx_seg S_HURT[]  = { SFX_SEG(WAV_NOISE, 2400, 800, 5),
                                   SFX_SEG(WAV_SQUARE, 330, 110, 14),
                                   SFX_END };
static const sfx_seg S_STOMP[] = { SFX_SEG(WAV_NOISE, 1400, 500, 4),
                                   SFX_SEG(WAV_SQUARE, 440, 880, 7),
                                   SFX_END };
static const sfx_seg S_DOOR[]  = { SFX_SEG(WAV_SQUARE, 523, 523, 6),
                                   SFX_SEG(WAV_SQUARE, 659, 659, 6),
                                   SFX_SEG(WAV_SQUARE, 784, 784, 6),
                                   SFX_SEG(WAV_SQUARE, 1047, 1047, 18),
                                   SFX_END };
static const sfx_seg S_TICK[]  = { SFX_SEG(WAV_NOISE, 6000, 5000, 2),
                                   SFX_END };
static const sfx_seg S_STOP[]  = { SFX_SEG(WAV_SAWTOOTH, 420, 60, 60),
                                   SFX_SEG(WAV_NOISE, 500, 200, 4),
                                   SFX_END };
static const sfx_seg S_BELL[]  = { SFX_SEG(WAV_NOISE, 3000, 1500, 1),
                                   SFX_SEG(WAV_TRIANGLE, 392, 390, 44),
                                   SFX_END };
static const sfx_seg* const EFFECTS[] = { S_JUMP, S_GEAR,  S_KEY,
                                          S_HURT, S_STOMP, S_DOOR,
                                          S_TICK, S_STOP,  S_BELL };
/* A louder moment cuts off a quieter one */
static const uint8_t PRIORITY[] = { 1, 2, 2, 3, 2, 4, 0, 5, 5 };

static pattern_t patterns[PATTERNS];
static track_t track;
static uint8_t playing;
static uint8_t song_data[SONG_MAX];

void audio_init(void)
{
    uint8_t i;

    sound_init_hardware();

    for (i = 0; i < PATTERNS; i++) track.patterns[i] = &patterns[i];
    zmt_reset(VOL_75);
    sfx_init(VOICE3, VOL_75);
}

void audio_stop(void)
{
    playing = 0;
    zmt_sound_off();

    /* that muted the effect too */
    sfx_restore();
}

void audio_play(song_t song)
{
    audio_stop();
    if (load_file(SONGS[song], song_data, SONG_MAX) != ERR_SUCCESS)
        return;
    if (zmt_rom_load(&track, song_data, SONG_MAX) != ERR_SUCCESS)
        return;

    zmt_track_reset(&track, 1);
    playing = 1;
}

void audio_effect(effect_t effect)
{
    sfx_play_prio(EFFECTS[effect], PRIORITY[effect]);
}

/* Once every frame */
void audio_tick(void)
{
    if (playing)
        zmt_tick(&track, 1);
    sfx_tick();
}

void audio_close(void)
{
    audio_stop();
    sound_deinit();
}
