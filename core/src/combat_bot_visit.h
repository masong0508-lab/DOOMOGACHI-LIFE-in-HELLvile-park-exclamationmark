/* The target priority occupies three bits of each nibble (0..6).
 * Reuse the spare fourth bit for visitation; goal priorities are
 * immutable during the search. Preserve the old 4 KiB arena layout. */
#ifndef DOOMO_COMBAT_BOT_VISIT_H
#define DOOMO_COMBAT_BOT_VISIT_H
#include <stdint.h>
#include <string.h>

static inline unsigned bot_seen_mask(unsigned i)
{
    return 8u << ((i & 1u) * 4u);
}
static inline int bot_seen(const uint8_t *priorities, unsigned i)
{
    return (priorities[i >> 1] & bot_seen_mask(i)) != 0;
}
static inline unsigned bot_rank(const uint8_t *priorities, unsigned i)
{
    return (priorities[i >> 1] >> ((i & 1u) * 4u)) & 7u;
}
static inline void bot_visits_clear(uint8_t *priorities, unsigned bytes)
{
    unsigned i = 0;
    for (; i + 4 <= bytes; i += 4) {
        uint32_t word;
        memcpy(&word, priorities + i, sizeof word);
        word &= UINT32_C(0x77777777);
        memcpy(priorities + i, &word, sizeof word);
    }
    for (; i < bytes; ++i) priorities[i] &= 0x77u;
}
/* Pack four priority bytes into the legacy eight-cell bitmap, only
 * when the completed flood is saved for the next route search. */
static inline uint8_t bot_visits_pack(const uint8_t *p)
{
    uint32_t w = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                 ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    w = (w >> 3) & UINT32_C(0x11111111);
    w = (w | (w >> 3)) & UINT32_C(0x03030303);
    w = (w | (w >> 6)) & UINT32_C(0x000f000f);
    return (uint8_t)(w | (w >> 12));
}
#endif
