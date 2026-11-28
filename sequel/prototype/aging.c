#include "aging.h"
#include <string.h>

static uint32_t mix(uint32_t x)
{
    x^=x>>16; x*=UINT32_C(0x7feb352d); x^=x>>15;
    x*=UINT32_C(0x846ca68b); return x^(x>>16);
}
static int valid(const HoofAge *a)
{
    return a&&a->id!=HOOF_NONE&&a->age<=750u&&a->reserve<=HOOF_AGE_MAX_RESERVE;
}
int hoof_age_init(HoofAge *a,uint32_t id,uint32_t seed,uint32_t year,unsigned age,unsigned resilience)
{
    HoofAge t={0}; unsigned capacity,spent;
    if(!a||id==HOOF_NONE||age>150u||resilience>100u)return 0;
    capacity=6000u+mix(seed^mix(id))%4001u+20u*resilience;
    spent=age*100u;
    t.id=id;t.seed=seed;t.year=year;t.age=(uint16_t)age;
    /* An imported living elder retains a positive reserve. */
    t.reserve=(uint16_t)(capacity>spent?capacity-spent:100u);
    *a=t;return 1;
}
/* Shared yearly burden: active and offscreen people use identical rules. */
static HoofAgeResult age_step(HoofAge *a,uint32_t year,unsigned health,unsigned danger,
                               unsigned medicine,unsigned rare)
{
    unsigned burden;
    if(!valid(a)||!a->reserve||a->age>=750u||a->year==UINT32_MAX||year!=a->year+1u||
       health>100u||danger>100u||medicine>3u||rare>1u)return HOOF_AGE_REJECTED;
    burden=100u+(100u-health)/2u+danger/2u+mix(a->seed^mix(a->id)^mix(year))%21u;
    burden-=15u*medicine+25u*rare;
    a->year=year;a->age++;
    if(burden>=a->reserve){a->reserve=0;return HOOF_AGE_PASSED;}
    a->reserve=(uint16_t)(a->reserve-burden);return HOOF_AGE_LIVED;
}
static int year_ok(const HoofCampaign *c,uint32_t event,int authorized)
{
    uint8_t wire[HOOF_CAMPAIGN_WIRE];
    return authorized&&hoof_campaign_encode(c,wire,sizeof wire)&&!c->life.pending&&
           c->life.left&&event>c->serial;
}
HoofAgeResult hoof_age_year(HoofAge *a,HoofCampaign *c,uint32_t year,uint32_t event,
                            unsigned health,unsigned danger,unsigned medicine,unsigned rare,int authorized)
{
    HoofAge t; HoofCampaign world; HoofAgeResult result;
    if(!a||!year_ok(c,event,authorized)||c->life.actor!=a->id)return HOOF_AGE_REJECTED;
    t=*a;world=*c;result=age_step(&t,year,health,danger,medicine,rare);
    if(result==HOOF_AGE_REJECTED)return result;
    if(result==HOOF_AGE_PASSED){
        if(hoof_campaign_death(&world,event,t.id,1)==HOOF_IGNORED)return HOOF_AGE_REJECTED;
    }else world.serial=event;
    *a=t;*c=world;return result;
}
HoofAgeResult hoof_age_npc_year(HoofAge *a,HoofCampaign *c,uint32_t year,uint32_t event,
                                unsigned health,unsigned danger,unsigned medicine,unsigned rare,int authorized)
{
    HoofAge t; HoofAgeResult result;
    if(!a||!year_ok(c,event,authorized)||c->life.actor==a->id)return HOOF_AGE_REJECTED;
    t=*a;result=age_step(&t,year,health,danger,medicine,rare);
    if(result==HOOF_AGE_REJECTED)return result;
    /* An inactive resident's death must not touch the life ledger. */
    *a=t;c->serial=event;return result;
}
static void put16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static uint16_t get16(const uint8_t *p){return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *p){unsigned i;uint32_t v=0;for(i=0;i<4;i++)v|=(uint32_t)p[i]<<(8u*i);return v;}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t v=UINT32_MAX;unsigned i;
    while(n--){v^=*p++;for(i=0;i<8;i++)v=(v>>1)^((v&1u)?UINT32_C(0xedb88320):0);}
    return ~v;
}
int hoof_age_encode(const HoofAge *a,uint8_t *out,size_t n)
{
    if(!valid(a)||!out||n!=HOOF_AGE_WIRE)return 0;
    memcpy(out,"HFA1",4);put32(out+4,a->id);put32(out+8,a->seed);put32(out+12,a->year);
    put16(out+16,a->age);put16(out+18,a->reserve);put32(out+20,crc(out,20));return 1;
}
int hoof_age_decode(HoofAge *a,const uint8_t *in,size_t n)
{
    HoofAge t={0};
    if(!a||!in||n!=HOOF_AGE_WIRE||memcmp(in,"HFA1",4)||get32(in+20)!=crc(in,20))return 0;
    t.id=get32(in+4);t.seed=get32(in+8);t.year=get32(in+12);t.age=get16(in+16);t.reserve=get16(in+18);
    if(!valid(&t))return 0;
    *a=t;return 1;
}
