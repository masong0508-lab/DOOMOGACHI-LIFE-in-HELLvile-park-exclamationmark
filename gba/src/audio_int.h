/* audio_int.h - DirectSound mixer shared between audio.c and the
 * IWRAM mixer (owner: gba). mix.s and the harness (--check-mix) know
 * these numbers and layouts too. */
#ifndef GBA_AUDIO_INT_H
#define GBA_AUDIO_INT_H

#include "gba_plat.h"

#define MIX_RATE    10512u        /* Hz: 16777216 / 1596, 176 per frame */
#define MIX_SAMPLES 176           /* per vblank (multiple of 16)        */
#define MIX_VOICES  4

typedef struct MixVoice {
    const int8_t *pcm;
    uint32_t pos, step, len;      /* 20.12 sample positions             */
    uint32_t started;             /* vblank count at start (stealing)   */
    uint8_t  vol;                 /* 0..15                              */
    volatile uint8_t active;
    uint8_t  pad[2];
} MixVoice;

#define MIX_SUM0    0x08000800u   /* two sums before any voice (mix.s)  */

typedef struct GbaMixer {
    MixVoice voice[MIX_VOICES];
    uint32_t sum[MIX_SAMPLES / 2];        /* MIX_SUM0 between frames    */
    uint32_t buf[2 * MIX_SAMPLES / 4];    /* two frames of samples      */
    uint32_t playing;                     /* which plays: 1, 2; 0 = off */
} GbaMixer;

extern GbaMixer gba_mixer;
#define mix_voice gba_mixer.voice
void mixer_init(void) IWRAM_CALL;
void mix_frame(MixVoice *m, uint32_t *out) IWRAM_CALL;     /* mix.s */

#endif
