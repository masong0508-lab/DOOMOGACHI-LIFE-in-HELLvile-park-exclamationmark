/* Compare the production run search with the original exhaustive
 * per-block policy, including fragmented and heavily borrowed pools. */
#include "test.h"
#include <stdint.h>

#define PC_FREE 255
#define BLOCKS 72
/* The search depends only on this subset of CacheEnt's fields. */
typedef struct CacheEnt {
    uint32_t stamp, tick;
    uint8_t start, nblk, busy;
} CacheEnt;
#include "../src/portrait_claim.h"

static int claim_reference(const uint8_t *owner, const CacheEnt *ent,
                           const uint32_t *pins, int batch, int n,
                           uint32_t t, int soft)
{
    int s, k, best = -1;
    uint32_t best_cost = UINT32_MAX;
    for (s = 0; s + n <= BLOCKS; ++s) {
        uint32_t cost = 0;
        for (k = 0; k < n; ++k) {
            int o = owner[s + k];
            if (o == PC_FREE) continue;
            if (ent[o].busy || (batch && ((pins[o >> 5] >> (o & 31)) & 1u)) ||
                (soft && t - ent[o].tick < 2u)) { cost = UINT32_MAX; break; }
            if (ent[o].stamp + 1u > cost) cost = ent[o].stamp + 1u;
        }
        if (cost < best_cost) { best_cost = cost; best = s; if (!cost) break; }
    }
    return best;
}

static uint32_t claim_rand(uint32_t *s)
{
    *s = *s * UINT32_C(1664525) + UINT32_C(1013904223);
    return *s >> 8;
}

TEST(portrait_claim_preserves_first_fit_and_lru)
{
    uint8_t owner[BLOCKS];
    CacheEnt ent[BLOCKS] = {{0}};
    uint32_t pins[3] = {0};
    memset(owner, PC_FREE, sizeof owner);
    CHECK_EQ(pc_claim_run(owner,ent,pins,0,BLOCKS,7,100,0),0);
    memset(owner,0,sizeof owner);
    ent[0].start=0; ent[0].nblk=BLOCKS; ent[0].stamp=5; ent[0].tick=99;
    CHECK_EQ(pc_claim_run(owner,ent,pins,0,BLOCKS,7,100,0),0);
    CHECK_EQ(pc_claim_run(owner,ent,pins,0,BLOCKS,7,100,1),-1);
    pins[0]=1;
    CHECK_EQ(pc_claim_run(owner,ent,pins,1,BLOCKS,7,100,0),-1);
    pins[0]=0;
    ent[0].nblk=7;
    memset(owner+7,1,BLOCKS-7);
    ent[1].start=7; ent[1].nblk=BLOCKS-7; ent[1].stamp=2;
    CHECK_EQ(pc_claim_run(owner,ent,pins,0,BLOCKS,7,100,0),7);
    ent[0].stamp=2;
    CHECK_EQ(pc_claim_run(owner,ent,pins,0,BLOCKS,7,100,0),0);
}

TEST(portrait_claim_matches_exhaustive_fragmented_pool)
{
    static const int widths[] = {1,4,7,10};
    uint32_t rng = 7319;
    unsigned trial, i;
    for (trial = 0; trial < 30000; ++trial) {
        uint8_t owner[BLOCKS];
        CacheEnt ent[BLOCKS];
        uint32_t pins[3] = {0}, t = (trial & 1u) ? UINT32_MAX - 1u : 100;
        int s = 0, e = 0, soft, batch;
        memset(owner,PC_FREE,sizeof owner);
        memset(ent,0,sizeof ent);
        while (s < BLOCKS) {
            unsigned pick = claim_rand(&rng);
            int n = widths[pick & 3u];
            if (n > BLOCKS-s) n = BLOCKS-s;
            if (pick % 5u != 0) {
                int o = (e * 29 + 5) % BLOCKS;
                ent[o].start=(uint8_t)s; ent[o].nblk=(uint8_t)n;
                ent[o].stamp=claim_rand(&rng) % 50u;
                if (trial % 97u == 0 && e % 7 == 0) ent[o].stamp=UINT32_MAX;
                if (trial % 101u == 0 && e % 3 == 0) ent[o].stamp=UINT32_MAX-1u;
                ent[o].tick=t-claim_rand(&rng)%8u;
                ent[o].busy=(uint8_t)(claim_rand(&rng)%7u==0);
                if (claim_rand(&rng)%5u==0) pins[o>>5]|=1u<<(o&31);
                memset(owner+s,o,(size_t)n);
                ++e;
            }
            s+=n;
        }
        for (soft=0;soft<2;++soft) for (batch=0;batch<2;++batch)
            for(i=0;i<sizeof widths/sizeof *widths;++i) {
                int n=widths[i];
                int expected=claim_reference(owner,ent,pins,batch,n,t,soft);
                int got=pc_claim_run(owner,ent,pins,batch,BLOCKS,n,t,soft);
                CHECK_MSG(got==expected,"claim trial %u width %d soft %d batch %d: got %d want %d",
                          trial,n,soft,batch,got,expected);
            }
    }
}
