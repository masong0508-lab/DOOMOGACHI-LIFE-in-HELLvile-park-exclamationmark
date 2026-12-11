/* Find a contiguous run whose youngest victim is oldest. The owner's
 * blocks are contiguous by cache_alloc's contract; skip repeated checks
 * of the same allocation, including overlapping candidate windows.
 * Requires CacheEnt (stamp, tick, start, nblk, busy) and PC_FREE. */
#ifndef DOOMO_PORTRAIT_CLAIM_H
#define DOOMO_PORTRAIT_CLAIM_H
#include <stdint.h>

static inline int pc_claim_run(const uint8_t *owners, const CacheEnt *entries,
                               const uint32_t *pins, int batch, int blocks,
                               int n, uint32_t tick, int soft)
{
    int s = 0, best = -1;
    uint32_t best_cost = UINT32_MAX;
    if (n <= 0 || n > blocks) return -1;
    while (s <= blocks - n) {
        int k = s, next = s + 1;
        uint32_t cost = 0;
        while (k < s + n) {
            int o = owners[k], end;
            uint32_t c;
            const CacheEnt *e;
            if (o == PC_FREE) { ++k; continue; }
            e = &entries[o];
            end = e->start + e->nblk;
            if (e->busy || (batch && ((pins[o >> 5] >> (o & 31)) & 1u)) ||
                (soft && tick - e->tick < 2u)) c = UINT32_MAX;
            else c = e->stamp + 1u;
            /* Every candidate starting before this allocation ends still
             * intersects it. None can beat the best cost already found. */
            if (c >= best_cost) { cost = c; next = end; break; }
            if (c >= cost) { cost = c; next = end; }
            k = end;
        }
        if (cost < best_cost) {
            best_cost = cost;
            best = s;
            if (!cost) break; /* first free run, or exact legacy wrap */
        }
        s = next;
    }
    return best;
}
#endif
