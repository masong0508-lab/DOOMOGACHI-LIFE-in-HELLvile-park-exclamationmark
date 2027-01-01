/* mingle.h - the Mingle, the creator's own melody (pad1.mid: 150 bpm, 3/4, C minor): midi note, length in quarter-beats.
 * The score plays it (music.c) and the Mayor hums it: at dawn he stops dead on note 19, and on Launch Hill he gets one note further (sc56.c). */
#ifndef MINGLE_H
#define MINGLE_H
#define MINGLE_BEAT 0.4   /* 150 bpm */
static const int MINGLE[][2] = {
    { 60, 4 }, { 58, 4 }, { 55, 4 }, { 60, 4 }, { 58, 4 }, { 55, 4 },
    { 58, 4 }, { 56, 4 }, { 53, 4 }, { 58, 4 }, { 56, 4 }, { 53, 4 },
    { 56, 4 }, { 55, 4 }, { 51, 4 }, { 48, 12 }, { 60, 4 }, { 58, 4 }, { 56, 4 }, { 51, 9 } };
#define MINGLE_N ((int)(sizeof MINGLE / sizeof MINGLE[0]))
#endif
