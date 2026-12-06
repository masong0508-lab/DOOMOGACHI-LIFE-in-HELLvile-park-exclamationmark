/* Four-beat phrases. The displayed word, melodic accent, vowel timbre,
 * visual cue and both singer attacks share one 30 Hz transport. */
#include "score.h"
#include "doomo/platform.h"

static const struct {
    const char *word[HOOF_BEATS];
    uint8_t melody[HOOF_BEATS];
} phrases[HOOF_PHRASES] = {
    {{"Meet","at","the","gate"},     {0,2,1,4}},
    {{"Hear","our","two","hearts"},  {2,3,4,2}},
    {{"Soft","on","this","soil"},    {4,2,1,0}},
    {{"Home","as","stars","rise"},   {2,1,4,0}},
    {{"Walk","past","the","reeds"},  {0,1,3,2}},
    {{"Rain","on","tin","roofs"},    {4,3,2,4}},
    {{"Watch","the","lights","glow"},{0,4,2,3}},
    {{"Hush","now","then","sing"},   {3,2,1,0}},
    [HOOF_TRACING_PHRASE] = {{"West","lifts","east","follows"}, {0,3,1,4}},
    {{"Cord","marks","two","prints"}, {0,1,4,2}},
    {{"Keep","the","pegs","safe"},    {3,1,2,0}},
    {{"Porch","holds","our","song"},  {2,4,3,1}},
    {{"Steps","wake","old","stone"},  {1,3,0,4}}
};
static const uint16_t scale[] = {
    262,294,330,349,392,440,494,523,587,659,698,784,880,988,1047,1175
};

unsigned hoof_score_beat_ticks(const HoofScore *s)
{
    static const uint8_t ticks[] = {20,18,15,12};
    return ticks[s->tempo];
}

const char *hoof_score_word(unsigned phrase, unsigned beat)
{
    return phrases[phrase].word[beat];
}

HoofTone hoof_score_drum_tone(unsigned hit, unsigned tick)
{
    if (hit == HOOF_DRUM_REST || tick >= 3) return (HoofTone){0};
    if (hit == HOOF_DRUM_HAT) {
        if (tick >= 2) return (HoofTone){0};
        return (HoofTone){3800, tick ? 2 : 5, WAVE_NOISE};
    }
    return (HoofTone){hit == HOOF_DRUM_KICK ? 160 : 1850, tick ? 3 : 7, WAVE_NOISE};
}

void hoof_score_chord(const HoofScore *s, unsigned line, unsigned beat,
                      unsigned tick, unsigned available, HoofChord *out)
{
    const unsigned length = hoof_score_beat_ticks(s);
    const unsigned phrase = s->lyric[line];
    const unsigned root = s->root[line];
    const unsigned degree = root + phrases[phrase].melody[beat];
    const unsigned gate = length - 2;
    *out = (HoofChord){0};
    if (tick < gate) {
        unsigned amplitude = tick == 0 ? 7 : tick < gate - 3 ? 11 : 6;
        out->singers = available & s->singers[line];
        for (unsigned slot = 0; slot < 2; slot++) {
            if (!(out->singers & (1u << slot))) continue;
            /* A solo takes the tune in either slot. A joining second voice
             * sings a lower diatonic third. Each singer keeps their timbre. */
            unsigned hz = slot && out->singers == 3
                              ? scale[degree + 5] / 2 : scale[degree];
            unsigned id = s->cast[slot];
            if (tick == 0) hz -= id ? 4 : 2;
            uint8_t wave = id ? WAVE_PULSE25 : WAVE_PULSE50;
            out->tone[slot] = (HoofTone){(uint16_t)hz, (uint8_t)(amplitude - slot), wave};
        }
    }
    if (!s->backing) return;
    if (s->backing == 1 || s->backing == 3) {
        /* Fingerpicked broken triad, with a rearticulation halfway through. */
        static const uint8_t arpeggio[] = {0,2,4,2};
        unsigned half = length / 2;
        unsigned phase = tick < half ? tick : tick - half;
        if (phase + 1 < half) {
            unsigned offset = arpeggio[(beat * 2 + (tick >= half)) & 3];
            out->tone[2] = (HoofTone){(uint16_t)(scale[root + offset] / 2),
                                      (uint8_t)(phase < 2 ? 7 : 4), WAVE_TRIANGLE};
        }
    } else if (tick < gate) {
        unsigned offset = beat & 1 ? 4 : 0;
        out->tone[2] = (HoofTone){(uint16_t)(scale[root + offset] / 4), 8, WAVE_TRIANGLE};
    }
    if (s->backing >= 2)
        out->tone[3] = hoof_score_drum_tone(hoof_score_drum(s, line, beat), tick);
}
