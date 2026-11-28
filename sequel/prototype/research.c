#include "research.h"
#include <string.h>

/* A DAG: survey -> sample archive -> imaging -> deeper analysis -> code ->
 * coordinate validation. Engineering branches off from imaging; both paths
 * must finish before construction. Values are provisional gameplay points. */
static const uint16_t goals[HOOF_PROJECTS]={60,80,100,160,160,120,240,300};
static const uint8_t prereq[HOOF_PROJECTS]={0,1u<<HOOF_SURVEY,1u<<HOOF_ARCHIVE,
    1u<<HOOF_IMAGING,1u<<HOOF_PROBE,1u<<HOOF_CODE,1u<<HOOF_IMAGING,
    (1u<<HOOF_COORDINATES)|(1u<<HOOF_PROJECT_ENGINEERING)};
static unsigned completed(const HoofResearch *s)
{
    unsigned i, mask=0;
    for(i=0;i<HOOF_PROJECTS;i++) if(s->work[i]==goals[i]) mask|=1u<<i;
    return mask;
}
static int valid(const HoofResearch *s)
{
    unsigned i, mask;
    if(!s || s->stock>HOOF_RESEARCH_STOCK || (!s->event && s->stock)) return 0;
    mask=completed(s);
    for(i=0;i<HOOF_PROJECTS;i++)
        if(s->work[i]>goals[i] || (s->work[i] && (!s->event || (mask&prereq[i])!=prereq[i]))) return 0;
    return 1;
}
unsigned hoof_research_goal(unsigned project)
{
    return project<HOOF_PROJECTS?goals[project]:0;
}
int hoof_research_done(const HoofResearch *s,unsigned project)
{
    return valid(s) && project<HOOF_PROJECTS && s->work[project]==goals[project];
}
int hoof_research_available(const HoofResearch *s,unsigned project)
{
    unsigned mask;
    if(!valid(s) || project>=HOOF_PROJECTS || !s->stock || s->work[project]==goals[project]) return 0;
    mask=completed(s);
    return (mask&prereq[project])==prereq[project];
}
int hoof_research_supply(HoofResearch *s,uint32_t event,unsigned amount,int authorized)
{
    if(!valid(s) || !authorized || event<=s->event || !amount ||
       amount>HOOF_RESEARCH_STOCK-s->stock) return 0;
    s->stock=(uint16_t)(s->stock+amount); s->event=event;
    return 1;
}
HoofWork hoof_research_work(HoofResearch *s,uint32_t event,unsigned project,unsigned work,int authorized)
{
    unsigned remaining, cost;
    if(!authorized || !hoof_research_available(s,project) || event<=s->event || !work || work>HOOF_RESEARCH_TASK)
        return HOOF_WORK_REJECTED;
    remaining=(unsigned)goals[project]-s->work[project];
    if(work>remaining) work=remaining;
    cost=(work+9u)/10u;
    if(cost>s->stock) return HOOF_WORK_REJECTED;
    s->stock=(uint16_t)(s->stock-cost); s->work[project]=(uint16_t)(s->work[project]+work); s->event=event;
    return s->work[project]==goals[project]?HOOF_WORK_COMPLETE:HOOF_WORK_PROGRESS;
}
static void put16(uint8_t *p,uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static uint16_t get16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)); }
static void put32(uint8_t *p,uint32_t v)
{
    unsigned i; for(i=0;i<4;i++) p[i]=(uint8_t)(v>>(8u*i));
}
static uint32_t get32(const uint8_t *p)
{
    unsigned i; uint32_t v=0; for(i=0;i<4;i++) v|=(uint32_t)p[i]<<(8u*i); return v;
}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t v=UINT32_MAX; unsigned i;
    while(n--) { v^=*p++; for(i=0;i<8;i++) v=(v>>1)^((v&1u)?UINT32_C(0xedb88320):0); }
    return ~v;
}
int hoof_research_encode(const HoofResearch *s,uint8_t *out,size_t n)
{
    unsigned i;
    if(!valid(s)||!out||n!=HOOF_RESEARCH_WIRE) return 0;
    memcpy(out,"HFR1",4); put32(out+4,s->event); put16(out+8,s->stock);
    for(i=0;i<HOOF_PROJECTS;i++) put16(out+10+2*i,s->work[i]);
    out[26]=out[27]=0; put32(out+28,crc(out,28)); return 1;
}
int hoof_research_decode(HoofResearch *s,const uint8_t *in,size_t n)
{
    unsigned i; HoofResearch tmp={0};
    if(!s||!in||n!=HOOF_RESEARCH_WIRE||memcmp(in,"HFR1",4)||in[26]||in[27]||get32(in+28)!=crc(in,28)) return 0;
    tmp.event=get32(in+4); tmp.stock=get16(in+8);
    for(i=0;i<HOOF_PROJECTS;i++) tmp.work[i]=get16(in+10+2*i);
    if(!valid(&tmp)) return 0;
    *s=tmp; return 1;
}
