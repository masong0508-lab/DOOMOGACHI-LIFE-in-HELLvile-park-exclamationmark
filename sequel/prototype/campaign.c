#include "campaign.h"
#include <string.h>

/* Reuse the existing component validators at committed event boundaries,
 * not during per-frame simulation. All changes use a temporary checkpoint. */
static int valid_skills(const HoofLegacy *skills)
{
    unsigned i;
    if (!skills) return 0;
    for (i=0; i<HOOF_SKILLS; ++i) if (skills->skills[i]>100) return 0;
    return 1;
}
static int coherent(const HoofCampaign *s)
{
    return s && valid_skills(&s->skills) && s->serial>=s->life.event &&
        s->serial>=s->research.event && (!s->life.pending || s->serial==s->life.event);
}
static int valid(const HoofCampaign *s)
{
    uint8_t life[HOOF_WIRE], research[HOOF_RESEARCH_WIRE];
    return coherent(s) && hoof_encode(&s->life,life,sizeof life) &&
        hoof_research_encode(&s->research,research,sizeof research);
}
static int event_ok(const HoofCampaign *s,uint32_t event,int authorized)
{
    return authorized && valid(s) && event>s->serial;
}
static int active_ok(const HoofCampaign *s,uint32_t event,uint32_t actor,int authorized)
{
    return event_ok(s,event,authorized) && !s->life.pending && s->life.left && actor==s->life.actor;
}
int hoof_campaign_new(HoofCampaign *s,uint32_t founder,const HoofLegacy *skills)
{
    HoofCampaign tmp={0};
    if (!s || !valid_skills(skills) || !hoof_new(&tmp.life,founder)) return 0;
    tmp.skills=*skills; *s=tmp; return 1;
}
HoofDeath hoof_campaign_death(HoofCampaign *s,uint32_t event,uint32_t actor,int authorized)
{
    HoofCampaign tmp; HoofDeath result;
    if (!active_ok(s,event,actor,authorized)) return HOOF_IGNORED;
    tmp=*s; result=hoof_death(&tmp.life,actor,event);
    if (result!=HOOF_IGNORED) { tmp.serial=event; *s=tmp; }
    return result;
}
int hoof_campaign_choose(HoofCampaign *s,uint32_t event,const HoofCandidate *c,int authorized)
{
    HoofCampaign tmp;
    if (!event_ok(s,event,authorized) || !c || !c->eligible || !c->health) return 0;
    tmp=*s;
    if (!hoof_preview(c,&s->skills,tmp.skills.skills) || !hoof_choose(&tmp.life,c->id,c->eligible)) return 0;
    tmp.serial=event; *s=tmp; return 1;
}
int hoof_campaign_switch(HoofCampaign *s,uint32_t event,const HoofCandidate *c,int authorized)
{
    HoofCampaign tmp;
    if (!event_ok(s,event,authorized) || !c || !c->eligible || !c->health || c->id==s->life.actor) return 0;
    tmp=*s;
    if (!hoof_preview(c,NULL,tmp.skills.skills) || !hoof_switch(&tmp.life,c->id,c->eligible)) return 0;
    tmp.serial=event; *s=tmp; return 1;
}
int hoof_campaign_supply(HoofCampaign *s,uint32_t event,uint32_t actor,unsigned amount,int authorized)
{
    HoofCampaign tmp;
    if (!active_ok(s,event,actor,authorized)) return 0;
    tmp=*s;
    if (!hoof_research_supply(&tmp.research,event,amount,1)) return 0;
    tmp.serial=event; *s=tmp; return 1;
}
HoofWork hoof_campaign_work(HoofCampaign *s,uint32_t event,uint32_t actor,unsigned project,unsigned work,int authorized)
{
    HoofCampaign tmp; HoofWork result;
    if (!active_ok(s,event,actor,authorized)) return HOOF_WORK_REJECTED;
    tmp=*s; result=hoof_research_work(&tmp.research,event,project,work,1);
    if (result!=HOOF_WORK_REJECTED) { tmp.serial=event; *s=tmp; }
    return result;
}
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
int hoof_campaign_encode(const HoofCampaign *s,uint8_t *out,size_t n)
{
    uint8_t record[HOOF_CAMPAIGN_WIRE];
    if (!out || n!=sizeof record || !coherent(s) ||
        !hoof_encode(&s->life,record+8,HOOF_WIRE) ||
        !hoof_research_encode(&s->research,record+28,HOOF_RESEARCH_WIRE)) return 0;
    /* Header + event + 20-byte life + 32-byte research = 60 bytes.
     * Skills follow; an outer CRC binds all components to one snapshot. */
    memcpy(record,"HFC1",4); put32(record+4,s->serial);
    memcpy(record+60,s->skills.skills,HOOF_SKILLS);
    put32(record+64,crc(record,64)); memcpy(out,record,sizeof record); return 1;
}
int hoof_campaign_decode(HoofCampaign *s,const uint8_t *in,size_t n)
{
    HoofCampaign tmp={0};
    if (!s || !in || n!=HOOF_CAMPAIGN_WIRE || memcmp(in,"HFC1",4) ||
        get32(in+64)!=crc(in,64) || !hoof_decode(&tmp.life,in+8,HOOF_WIRE) ||
        !hoof_research_decode(&tmp.research,in+28,HOOF_RESEARCH_WIRE)) return 0;
    tmp.serial=get32(in+4); memcpy(tmp.skills.skills,in+60,HOOF_SKILLS);
    if (!coherent(&tmp)) return 0;
    *s=tmp; return 1;
}
