#include "score.h"
#include "doomo/platform.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    HoofScore score;
    HoofChord chord;
    hoof_score_new(&score);
    assert(sizeof score == 20 && hoof_score_valid(&score, 0));
    for (int signed_trace=0; signed_trace<=1; ++signed_trace) {
        const unsigned count=hoof_score_phrase_count(signed_trace);
        unsigned seen=0, phrase=0;
        for (unsigned i=0;i<count;++i) {
            assert(phrase<count && !(seen & (1u<<phrase)));
            seen |= 1u<<phrase;
            const unsigned next=hoof_score_cycle_phrase(phrase,1,signed_trace);
            assert(hoof_score_cycle_phrase(next,-1,signed_trace)==phrase);
            phrase=next;
        }
        assert(phrase==0 && seen==((1u<<count)-1));
        assert(hoof_score_cycle_phrase(0,-1,signed_trace)==(signed_trace?HOOF_TRACING_PHRASE:7));
    }
    for (unsigned hit = HOOF_DRUM_REST; hit <= HOOF_DRUM_HAT; ++hit) {
        hoof_score_set_drum(&score, 1, 2, hit);
        const unsigned pitch[] = {0, 160, 1850, 3800};
        const unsigned duration[] = {0, 3, 3, 2};
        for (unsigned tick = 0; tick < 15; ++tick) {
            hoof_score_chord(&score, 1, 2, tick, 3, &chord);
            assert(chord.tone[3].hz == (tick < duration[hit] ? pitch[hit] : 0u));
            assert((chord.tone[3].vol != 0) == (tick < duration[hit]));
        }
    }
    hoof_score_new(&score);
    hoof_score_chord(&score, 0, 0, 0, 3, &chord);
    assert(chord.tone[0].vol && !chord.tone[1].vol && chord.singers == 1);
    hoof_score_chord(&score, 1, 0, 0, 3, &chord);
    assert(chord.tone[0].vol && chord.tone[1].vol && chord.singers == 3);
    assert(chord.tone[0].hz != chord.tone[1].hz);
    hoof_score_chord(&score, 1, 0, 0, 1, &chord);
    assert(chord.singers == 1 && !chord.tone[1].vol);
    score.singers[1] = 0;
    hoof_score_chord(&score, 1, 0, 0, 3, &chord);
    assert(!chord.singers && !chord.tone[0].vol && !chord.tone[1].vol);
    score.backing = 0;
    hoof_score_chord(&score, 1, 0, 0, 3, &chord);
    assert(!chord.tone[2].vol && !chord.tone[3].vol);
    score.cast[0] = 1;
    assert(!hoof_score_valid(&score, 0));
    score.cast[1] = 0;
    assert(hoof_score_valid(&score, 0));
    /* Hit every pitch-table extremum, phrase, accompaniment and beat at all
     * four tempos. A new word gets a separate attack after the gate closes. */
    unsigned frames = 0;
    for (unsigned tempo = 0; tempo < 4; tempo++) {
        score.tempo = (uint8_t)tempo;
        for (unsigned band = 0; band < 4; band++) {
            score.backing = (uint8_t)band;
            for (unsigned root = 0; root < 7; root++) {
                score.root[2] = (uint8_t)root;
                for (unsigned phrase = 0; phrase < HOOF_PHRASES; phrase++) {
                    score.lyric[2] = (uint8_t)phrase;
                    score.singers[2] = 3;
                    assert(hoof_score_valid(&score, 1));
                    assert(hoof_score_valid(&score, 0) == (phrase < HOOF_TRACING_PHRASE));
                    for (unsigned beat = 0; beat < HOOF_BEATS; beat++) {
                        assert(hoof_score_word(phrase, beat)[0] && strlen(hoof_score_word(phrase, beat)) <= 7);
                        for (unsigned tick = 0; tick < hoof_score_beat_ticks(&score); tick++) {
                            hoof_score_chord(&score, 2, beat, tick, 3, &chord);
                            assert((chord.singers == 3) == (tick + 2 < hoof_score_beat_ticks(&score)));
                            assert(!chord.singers || (chord.tone[0].hz > chord.tone[1].hz));
                            for (unsigned ch = 0; ch < 4; ch++) {
                                assert(chord.tone[ch].wave < WAVE_COUNT && chord.tone[ch].vol <= 15);
                                assert(!chord.tone[ch].vol || (chord.tone[ch].hz >= 60 && chord.tone[ch].hz <= 2000));
                            }
                            frames++;
                        }
                    }
                }
            }
        }
    }
    printf("Hoof score: %u chord frames, four tempos, solo/duet/rest/cast passed\n", frames);
    return 0;
}
