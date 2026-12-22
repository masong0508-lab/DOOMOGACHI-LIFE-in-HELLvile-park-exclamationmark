/* crowd_pick.h - which of Hoof's street residents a frame draws, and in what order (every port).
 *
 * The town may simulate more residents than a port can draw at 30 fps. Each frame the drawing code
 * hands the candidates near the camera to hoof_crowd_pick(), which returns at most `cap` of them:
 *   - nearest first (Chebyshev distance to the camera point, in world units);
 *   - with hysteresis: a resident drawn last frame counts `stay` units nearer, so two residents at
 *     nearly the same distance cannot swap in and out on alternate frames (the flicker of a cap);
 *   - ties broken by id, never by the order the candidates came in;
 * and in draw order: back to front by y, ties by id (the same order every frame for the same scene).
 * A candidate left out is counted in `HoofCrowdPick.dropped` (tests and harnesses read it).
 *
 * Caps a population stream can rely on (docs/design/held/status/SPRITES.md, "Hoof street crowd"):
 * HOOF_CROWD_CAP residents drawn a frame on the port being built, HOOF_CROWD_MAX candidates a call.
 * Header only, no allocation, O(candidates x cap). */
#ifndef HOOF_CROWD_PICK_H
#define HOOF_CROWD_PICK_H

#include <stdint.h>

#define HOOF_CROWD_MAX 64               /* candidates per call (more are ignored and counted) */
#if defined(DOOMO_PLATFORM_GBA)
#define HOOF_CROWD_CAP 6                /* software sprites in the 240x160 field */
#elif defined(DOOMO_PLATFORM_PS1)
#define HOOF_CROWD_CAP 10
#elif defined(DOOMO_PLATFORM_DC)
#define HOOF_CROWD_CAP 16
#else
#define HOOF_CROWD_CAP 16               /* PS2 and the native runner */
#endif
#define HOOF_CROWD_STAY 24              /* hysteresis, world units (a little under a cell) */

typedef struct { int16_t id; int32_t x, y; } HoofCrowdCand;
typedef struct {
    uint8_t n;                          /* residents drawn last frame */
    int16_t id[HOOF_CROWD_MAX];         /* their ids */
    uint32_t dropped;                   /* candidates left out, all calls */
} HoofCrowdPick;

static inline int32_t hoof_crowd_far(const HoofCrowdCand *c, int32_t cx, int32_t cy)
{
    int32_t dx = c->x - cx, dy = c->y - cy;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    return dx > dy ? dx : dy;
}

/* Fills out[] with indices into c[] (at most cap, back to front) and returns how many. */
static inline int hoof_crowd_pick(HoofCrowdPick *keep, const HoofCrowdCand *c, int n,
                                  int32_t cx, int32_t cy, int cap, int32_t stay, uint8_t *out)
{
    int32_t score[HOOF_CROWD_MAX];
    uint8_t used[HOOF_CROWD_MAX];
    int i, k, m = 0;
    if (n > HOOF_CROWD_MAX) { keep->dropped += (uint32_t)(n - HOOF_CROWD_MAX); n = HOOF_CROWD_MAX; }
    if (cap > HOOF_CROWD_MAX) cap = HOOF_CROWD_MAX;
    if (cap < 0) cap = 0;
    for (i = 0; i < n; i++) {
        int32_t s = hoof_crowd_far(&c[i], cx, cy);
        for (k = 0; k < keep->n; k++)
            if (keep->id[k] == c[i].id) { s -= stay; break; }
        score[i] = s;
        used[i] = 0;
    }
    /* the cap lowest scores, ties by id */
    while (m < cap && m < n) {
        int best = -1;
        for (i = 0; i < n; i++) {
            if (used[i]) continue;
            if (best < 0 || score[i] < score[best] || (score[i] == score[best] && c[i].id < c[best].id))
                best = i;
        }
        used[best] = 1;
        out[m++] = (uint8_t)best;
    }
    keep->dropped += (uint32_t)(n - m);
    /* back to front by y, ties by id (insertion sort: m is small) */
    for (i = 1; i < m; i++) {
        uint8_t v = out[i];
        int j = i;
        while (j > 0 && (c[out[j - 1]].y > c[v].y ||
                         (c[out[j - 1]].y == c[v].y && c[out[j - 1]].id > c[v].id))) {
            out[j] = out[j - 1];
            j--;
        }
        out[j] = v;
    }
    keep->n = (uint8_t)m;
    for (i = 0; i < m; i++) keep->id[i] = c[out[i]].id;
    return m;
}

#endif
