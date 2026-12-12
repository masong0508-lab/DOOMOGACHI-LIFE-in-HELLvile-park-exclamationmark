/* Byte-per-cell BFS state: priority in low bits, one visited flag per
 * route policy. A safe-to-lava retry needs no whole-map reset. */
#ifndef DOOMO_COMBAT_BOT_BYTE_H
#define DOOMO_COMBAT_BOT_BYTE_H
#include <stdint.h>
#define BOT_SAFE_SEEN 128u
#define BOT_LAVA_SEEN 64u
static inline unsigned bot_seen_bit(int allow_lava)
{
    return allow_lava ? BOT_LAVA_SEEN : BOT_SAFE_SEEN;
}
static inline uint8_t bot_bytes_pack(const uint8_t *p, unsigned seen)
{
    unsigned b = 0, i;
    for (i = 0; i < 8u; ++i) if (p[i] & seen) b |= 1u << i;
    return (uint8_t)b;
}
#endif
