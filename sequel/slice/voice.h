#ifndef HOOF_VOICE_H
#define HOOF_VOICE_H
#include "profile.h"
#include "score.h"
#include "doomo/platform.h"

/* Same performance parameters in the booth, live concert and receipt. */
static inline HoofTone hoof_voice(const HoofProfile *p,HoofTone t,unsigned tick)
{
    if (p->name[0] && t.hz && t.vol) {
        static const uint8_t wave[]={WAVE_PULSE50,WAVE_PULSE25,WAVE_TRIANGLE,WAVE_PULSE12};
        const uint8_t *v=p->v;
        int vibrato=(tick&2u ? 1 : -1)*(int)v[HP_lilt];
        t.hz=(uint16_t)((int)t.hz*(256+(v[HP_pitch]-16)*7+vibrato)/256);
        /* Deliberate speakers lean into the initial consonant. Quirk
         * varies the accent on alternate beats of a sustained phrase. */
        unsigned attack=1+(31-v[HP_speed])/6+(15-v[HP_speech])/5;
        if ((tick/4)&1u) t.hz=(uint16_t)(t.hz*(256+(int)v[HP_quirk]-8)/256);
        unsigned vol=(t.vol*(v[HP_volume]+1u)+15u)/16u;
        if (tick<attack) vol=(vol*(tick+1u)+attack-1u)/attack;
        t.vol=(uint8_t)vol;
        t.wave=wave[v[HP_timbre]];
    }
    return t;
}
#endif
