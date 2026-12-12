/* Byte-per-cell BFS state; one load/store replaces nibble shifts.
 * This state borrows the GBA clip arena during plan(), never during draw. */
#ifndef DOOMO_COMBAT_BOT_BYTE_H
#define DOOMO_COMBAT_BOT_BYTE_H
#include <stdint.h>
#include <string.h>
#define BOT_BYTE_SEEN 128u
static inline void bot_bytes_clear_visits(uint8_t *p, unsigned n)
{
    unsigned i = 0;
    for (; i + 4u <= n; i += 4u) {
        uint32_t w;
        memcpy(&w, p + i, sizeof w);
        w &= UINT32_C(0x7f7f7f7f);
        memcpy(p + i, &w, sizeof w);
    }
    for (; i < n; ++i) p[i] &= 127u;
}
static inline uint8_t bot_bytes_pack(const uint8_t *p)
{
    unsigned b = 0, i;
    for (i = 0; i < 8u; ++i) b |= (unsigned)(p[i] >> 7) << i;
    return (uint8_t)b;
}
#endif
