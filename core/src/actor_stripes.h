/* Mutable broad phase. Each occupied slot belongs to one X stripe and
 * one Y stripe. Keep the old placement so spawn, death, teleport and
 * slot reuse can repair just that entry instead of rebuilding 64 rows.
 * Counts keep the maximum radius exact when the last large actor dies. */
#ifndef DOOMO_ACTOR_STRIPES_H
#define DOOMO_ACTOR_STRIPES_H
#include <stdint.h>
#include <string.h>

#define ACTOR_STRIPE_N 32
#define ACTOR_STRIPE_WORDS ((ACTOR_MAX + 31) / 32)
typedef struct ActorStripes {
    uint32_t bits[2][ACTOR_STRIPE_N][ACTOR_STRIPE_WORDS];
    uint16_t place[ACTOR_MAX];   /* 0 absent; 1 + x + 32*y */
    uint8_t radius[ACTOR_MAX], count[256];
    unsigned largest;
} ActorStripes;

static inline void actor_stripes_reset(ActorStripes *s)
{
    memset(s, 0, sizeof(*s));
}

static inline int actor_stripe_coord(int coordinate)
{
    int n = coordinate >> 7;
    return n < 0 ? 0 : n >= ACTOR_STRIPE_N ? ACTOR_STRIPE_N - 1 : n;
}

static inline void actor_stripes_remove(ActorStripes *s, unsigned slot)
{
    unsigned old = s->place[slot], r;
    uint32_t bit = UINT32_C(1) << (slot & 31u);
    if (!old) return;
    --old;
    s->bits[0][old & 31u][slot >> 5] &= ~bit;
    s->bits[1][old >> 5][slot >> 5] &= ~bit;
    s->place[slot] = 0;
    r = s->radius[slot];
    --s->count[r];
    while (s->largest && !s->count[s->largest]) --s->largest;
}

static inline void actor_stripes_set(ActorStripes *s, unsigned slot,
                                     int x, int y, unsigned radius)
{
    unsigned sx = (unsigned)actor_stripe_coord(x);
    unsigned sy = (unsigned)actor_stripe_coord(y);
    unsigned p = 1u + sx + sy * 32u, old = s->place[slot];
    uint32_t bit = UINT32_C(1) << (slot & 31u);
    /* Movement never changes radius. Update only crossed axes and
     * preserve the radius histogram; no remove/reinsert on each walk. */
    if (old && s->radius[slot] == radius) {
        if (old == p) return;
        --old;
        if ((old & 31u) != sx) {
            s->bits[0][old & 31u][slot >> 5] &= ~bit;
            s->bits[0][sx][slot >> 5] |= bit;
        }
        if ((old >> 5) != sy) {
            s->bits[1][old >> 5][slot >> 5] &= ~bit;
            s->bits[1][sy][slot >> 5] |= bit;
        }
        s->place[slot] = (uint16_t)p;
        return;
    }
    actor_stripes_remove(s, slot);
    s->place[slot] = (uint16_t)p;
    s->radius[slot] = (uint8_t)radius;
    ++s->count[radius];
    if (radius > s->largest) s->largest = radius;
    s->bits[0][sx][slot >> 5] |= bit;
    s->bits[1][sy][slot >> 5] |= bit;
}
#endif
