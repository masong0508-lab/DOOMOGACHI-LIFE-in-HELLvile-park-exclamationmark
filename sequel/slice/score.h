#ifndef HOOF_SCORE_H
#define HOOF_SCORE_H

#include <stdint.h>

enum { HOOF_LINES = 4, HOOF_TRACING_PHRASE = 8, HOOF_PHRASES = 9, HOOF_BEATS = 4,
       HOOF_BANDSTAND_X = 768, HOOF_BANDSTAND_Y = 864 };

/* The opening district has exactly two known people. cast[] is a stable
 * roster index (0 Riley, 1 Jules); the rehearsal resolves it to a 32-bit
 * person ID. A mask bit addresses a voice slot even if the cast changes.
 * All fields are canonical wire bytes, independent of C integer endian. */
typedef struct {
    uint8_t root[HOOF_LINES], lyric[HOOF_LINES], singers[HOOF_LINES];
    uint8_t tempo, backing, cast[2];
} HoofScore;

static inline void hoof_score_new(HoofScore *s)
{
    const HoofScore opening = {{0, 3, 4, 0}, {0, 1, 2, 3}, {1, 3, 2, 3},
                               2, 3, {0, 1}};
    *s = opening;
}

static inline unsigned hoof_score_phrase_count(int signed_trace)
{
    return signed_trace ? HOOF_PHRASES : HOOF_TRACING_PHRASE;
}

static inline int hoof_score_valid(const HoofScore *s, int signed_trace)
{
    if (s->tempo >= 4 || s->backing >= 4 || s->cast[0] > 1 ||
        s->cast[1] > 1 || s->cast[0] == s->cast[1]) return 0;
    for (unsigned i = 0; i < HOOF_LINES; i++)
        if (s->root[i] >= 7 || s->lyric[i] >= hoof_score_phrase_count(signed_trace) ||
            s->singers[i] >= 4) return 0;
    return 1;
}
typedef struct { uint16_t hz; uint8_t vol, wave; } HoofTone;
typedef struct { HoofTone tone[4]; unsigned singers; } HoofChord;
unsigned hoof_score_beat_ticks(const HoofScore *s);
const char *hoof_score_word(unsigned phrase, unsigned beat);
void hoof_score_chord(const HoofScore *s, unsigned line, unsigned beat,
                      unsigned tick, unsigned available, HoofChord *out);

#endif
