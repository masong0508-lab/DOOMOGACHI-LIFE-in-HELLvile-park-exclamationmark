#ifndef DOOMO_VOICE_TUNING_H
#define DOOMO_VOICE_TUNING_H

#include "doomo/audio.h"

static inline uint32_t voice_hz_distance(int a, int b)
{
    return (uint32_t)(a > b ? a - b : b - a);
}

/* Pitch and accent each move frequency in one direction for a given vowel.
 * Search the allowed settings, retaining the lowest setting on an exact tie.
 * The caller receives its distance and a fresh zero in the searched field. */
static inline int voice_nearest_slider(uint8_t *voice, int field, char vowel, int hz,
                                       int direction, int stride, uint32_t *distance)
{
    const int count = 32 / stride;
    int lo = 0, hi = count, winner;
    int below_hz = 0;
    uint32_t below = UINT32_MAX, above = UINT32_MAX;

    while (lo < hi) {
        int mid = (lo + hi) / 2;
        voice[field] = (uint8_t)(mid * stride);
        int frequency = audio_voice_freq(voice, vowel);
        if (direction > 0 ? frequency >= hz : frequency <= hz)
            hi = mid;
        else
            lo = mid + 1;
    }

    /* Compare the two settings adjacent to the crossing. */
    if (lo > 0) {
        voice[field] = (uint8_t)((lo - 1) * stride);
        below_hz = audio_voice_freq(voice, vowel);
        below = voice_hz_distance(below_hz, hz);
    }
    if (lo < count) {
        voice[field] = (uint8_t)(lo * stride);
        above = voice_hz_distance(audio_voice_freq(voice, vowel), hz);
    }
    winner = lo;
    *distance = above;
    if (lo > 0 && below <= above) {
        winner = lo - 1;
        *distance = below;
        while (winner > 0) {
            voice[field] = (uint8_t)((winner - 1) * stride);
            if (audio_voice_freq(voice, vowel) != below_hz) break;
            winner--;
        }
    }
    voice[field] = 0;
    return winner * stride;
}

#endif
