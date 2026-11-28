/* PS2 TALK v6: explicit little-endian wire layout, independent of ABI padding. */
#ifndef DOOMO_TALK_MEM_WIRE_H
#define DOOMO_TALK_MEM_WIRE_H
#include <stdint.h>
#include <string.h>
#define PS2_TMW_VERSION 6u
#define PS2_TMW_PEOPLE 1021u
#define PS2_TMW_HEADER 8u
#define PS2_TMW_ROW 14u
#define PS2_TMW_TRAITS_MAX 145u
#define PS2_TMW_MEETS 11u
#define PS2_TMW_MAX_BYTES (PS2_TMW_HEADER + PS2_TMW_PEOPLE * PS2_TMW_ROW + PS2_TMW_TRAITS_MAX + PS2_TMW_MEETS)
typedef struct Ps2TalkWireEntry {
    uint16_t id;
    uint32_t day;
    uint16_t topic_a, topic_b;
    uint8_t flags, likes_known;
    uint16_t spare;
} Ps2TalkWireEntry;
typedef struct Ps2TalkWireHeader {
    uint32_t day, at, traits, meets;
    unsigned count;
} Ps2TalkWireHeader;
static inline void tmw_put16(uint8_t *p, unsigned v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static inline unsigned tmw_get16(const uint8_t *p) { return (unsigned)p[0] | ((unsigned)p[1]<<8); }
static inline void tmw_put32(uint8_t *p,uint32_t v) { tmw_put16(p,v); tmw_put16(p+2,v>>16); }
static inline uint32_t tmw_get32(const uint8_t *p) { return (uint32_t)tmw_get16(p) | ((uint32_t)tmw_get16(p+2)<<16); }
static inline int tmw_write_header(uint8_t *p,uint32_t cap,unsigned count,uint32_t day,uint32_t traits,uint32_t meets)
{
    if (!p || count>PS2_TMW_PEOPLE || traits>PS2_TMW_TRAITS_MAX || (traits && traits%6u!=1u) ||
        (meets && meets!=PS2_TMW_MEETS) || cap<PS2_TMW_HEADER+count*PS2_TMW_ROW+traits+meets) return 0;
    p[0]=PS2_TMW_VERSION; p[1]=(uint8_t)((traits?1u:0u)|(meets?2u:0u));
    tmw_put16(p+2,count); tmw_put32(p+4,day); return 1;
}
static inline void tmw_write_row(uint8_t *p,const Ps2TalkWireEntry *e)
{
    tmw_put16(p,e->id); tmw_put32(p+2,e->day); tmw_put16(p+6,e->topic_a);
    tmw_put16(p+8,e->topic_b); p[10]=e->flags; p[11]=e->likes_known; tmw_put16(p+12,e->spare);
}
static inline void tmw_read_row(const uint8_t *p,Ps2TalkWireEntry *e)
{
    memset(e,0,sizeof *e);
    e->id=(uint16_t)tmw_get16(p); e->day=tmw_get32(p+2); e->topic_a=(uint16_t)tmw_get16(p+6);
    e->topic_b=(uint16_t)tmw_get16(p+8); e->flags=p[10]; e->likes_known=p[11]; e->spare=(uint16_t)tmw_get16(p+12);
}
static inline int tmw_read_header(const uint8_t *p,uint32_t n,uint32_t today,Ps2TalkWireHeader *h)
{
    unsigned i, count, flags;
    uint32_t at, meets, traits, day;
    uint8_t seen[(PS2_TMW_PEOPLE+7u)/8u]={0};
    if (!p || !h || n<PS2_TMW_HEADER || n>PS2_TMW_MAX_BYTES || p[0]!=PS2_TMW_VERSION || (p[1]&~3u)) return 0;
    flags=p[1]; count=tmw_get16(p+2); day=tmw_get32(p+4);
    at=PS2_TMW_HEADER+count*PS2_TMW_ROW; meets=(flags&2u)?PS2_TMW_MEETS:0u;
    if (count>PS2_TMW_PEOPLE || day>today || n<at+meets) return 0;
    traits=n-at-meets;
    if (traits>PS2_TMW_TRAITS_MAX || (!!traits)!=!!(flags&1u) || (traits && traits%6u!=1u)) return 0;
    for(i=0;i<count;i++) {
        const uint8_t *q=p+PS2_TMW_HEADER+i*PS2_TMW_ROW;
        unsigned id=tmw_get16(q);
        if(id>=PS2_TMW_PEOPLE || (seen[id>>3]&(1u<<(id&7))) || tmw_get32(q+2)>day) return 0;
        seen[id>>3]|=(uint8_t)(1u<<(id&7));
    }
    h->day=day; h->at=at; h->traits=traits; h->meets=meets; h->count=count; return 1;
}
#endif
