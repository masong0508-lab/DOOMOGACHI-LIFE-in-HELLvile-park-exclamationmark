/* PS2 lifetime ledger: one compact summary per stable person ID.
 * All dates are absolute 32-bit island days, not the 16-bit visit dates.
 * Entries describe completed spoken sessions, never inferred transcripts. */
#ifndef DOOMO_TALK_LIFETIME_H
#define DOOMO_TALK_LIFETIME_H
#include <stdint.h>
#include <string.h>

#define TALK_LIFETIME_PEOPLE 1021u /* 1000 residents + hero + 20 household IDs */
#define TALK_LIFETIME_ROW 14u       /* u16 id, u32 first, u32 last, u32 sessions */
#define TALK_LIFETIME_WIRE_MAX (2u + TALK_LIFETIME_PEOPLE * TALK_LIFETIME_ROW)

typedef struct TalkLifetime {
    uint32_t first_day, last_day, sessions;
} TalkLifetime;
typedef struct TalkLifetimeLedger {
    TalkLifetime person[TALK_LIFETIME_PEOPLE];
    uint16_t count;
} TalkLifetimeLedger;

static inline int tl_valid_id(int id) { return id >= 0 && (unsigned)id < TALK_LIFETIME_PEOPLE; }
static inline void tl_reset(TalkLifetimeLedger *l) { memset(l, 0, sizeof *l); }
static inline void tl_note(TalkLifetimeLedger *l, int id, uint32_t day)
{
    TalkLifetime *p;
    if (!tl_valid_id(id)) return;
    p = &l->person[id];
    if (!p->sessions) { p->first_day = day; l->count++; }
    else if (day < p->last_day) return; /* never silently rewrite a timeline backwards */
    p->last_day = day;
    if (p->sessions != UINT32_MAX) p->sessions++;
}
static inline void tl_forget(TalkLifetimeLedger *l, int id)
{
    if (tl_valid_id(id) && l->person[id].sessions) {
        memset(&l->person[id], 0, sizeof l->person[id]);
        l->count--;
    }
}
static inline int tl_get(const TalkLifetimeLedger *l, int id, TalkLifetime *out)
{
    if (!tl_valid_id(id) || !l->person[id].sessions) return 0;
    if (out) *out = l->person[id];
    return 1;
}
static inline uint32_t tl_size(const TalkLifetimeLedger *l)
{ return l->count ? 2u + TALK_LIFETIME_ROW * l->count : 0u; }
static inline void tl_put16(uint8_t *p, unsigned v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static inline unsigned tl_get16(const uint8_t *p) { return (unsigned)p[0] | ((unsigned)p[1]<<8); }
static inline void tl_put32(uint8_t *p, uint32_t v) { tl_put16(p,v); tl_put16(p+2,v>>16); }
static inline uint32_t tl_get32(const uint8_t *p) { return (uint32_t)tl_get16(p) | ((uint32_t)tl_get16(p+2)<<16); }
static inline uint32_t tl_write(const TalkLifetimeLedger *l, uint8_t *dst, uint32_t cap)
{
    uint32_t n = tl_size(l), at = 2, i;
    if (!n || !dst || cap < n) return 0;
    tl_put16(dst,l->count);
    for (i=0;i<TALK_LIFETIME_PEOPLE;i++) {
        const TalkLifetime *p=&l->person[i];
        if (!p->sessions) continue;
        if (at > n - TALK_LIFETIME_ROW) return 0;
        tl_put16(dst+at,i);
        tl_put32(dst+at+2,p->first_day);
        tl_put32(dst+at+6,p->last_day);
        tl_put32(dst+at+10,p->sessions);
        at += TALK_LIFETIME_ROW;
    }
    return at == n ? n : 0;
}
static inline int tl_read(TalkLifetimeLedger *l, const uint8_t *src, uint32_t n, unsigned version)
{
    unsigned count, i, prev=0;
    tl_reset(l);
    if (version != 1u) return 0;
    if (!n) return 1;
    if (!src || n < 2) return 0;
    count=tl_get16(src);
    if (!count || count>TALK_LIFETIME_PEOPLE || n!=2u+count*TALK_LIFETIME_ROW) return 0;
    /* Validate the whole stream before applying any records. Sorted IDs
     * make duplicate and out-of-range records unambiguous. */
    for (i=0;i<count;i++) {
        const uint8_t *p=src+2u+i*TALK_LIFETIME_ROW;
        unsigned id=tl_get16(p);
        if (id>=TALK_LIFETIME_PEOPLE || (i && id<=prev) || !tl_get32(p+10) || tl_get32(p+2)>tl_get32(p+6)) return 0;
        prev=id;
    }
    for (i=0;i<count;i++) {
        const uint8_t *p=src+2u+i*TALK_LIFETIME_ROW;
        TalkLifetime *q=&l->person[tl_get16(p)];
        q->first_day=tl_get32(p+2); q->last_day=tl_get32(p+6); q->sessions=tl_get32(p+10);
    }
    l->count=(uint16_t)count;
    return 1;
}

/* PS2-only integration; callers record actual completed spoken sessions. */
void talk_lifetime_note(int id, uint32_t day);
void talk_lifetime_forget(int id);
int talk_lifetime_get(int id, TalkLifetime *out);
#endif
