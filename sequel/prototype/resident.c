#include "resident.h"
#include <string.h>

static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *p){unsigned i;uint32_t v=0;for(i=0;i<4;i++)v|=(uint32_t)p[i]<<(8u*i);return v;}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t v=UINT32_MAX;unsigned i;
    while(n--){v^=*p++;for(i=0;i<8;i++)v=(v>>1)^((v&1u)?UINT32_C(0xedb88320):0);}
    return ~v;
}
static int fields(const HoofResident *r)
{
    unsigned i;
    if(!r||r->traits.id!=r->age.id||r->traits.seed!=r->age.seed||
       (!r->age.reserve&&r->health)||r->hunger>100||r->energy>100||r->social>100||r->health>100||
       r->vice.pressure>100||r->vice.impairment>100||r->vice.dependent>1||r->vice.incident>1)return 0;
    for(i=0;i<HOOF_SKILLS;i++)if(r->learned.skills[i]>100)return 0;
    for(i=0;i<2;i++)if(r->traits.parent[i]!=HOOF_NONE&&r->traits.parent[i]>=r->traits.id)return 0;
    return 1;
}
int hoof_resident_encode(const HoofResident *r,uint8_t *out,size_t n)
{
    uint8_t w[HOOF_RESIDENT_WIRE];
    if(!out||n!=sizeof w||!fields(r)||!hoof_traits_encode(&r->traits,w+4,HOOF_TRAIT_WIRE)||
       !hoof_age_encode(&r->age,w+32,HOOF_AGE_WIRE))return 0;
    memcpy(w,"HFP1",4);put32(w+56,r->household);memcpy(w+60,r->learned.skills,HOOF_SKILLS);
    w[64]=r->hunger;w[65]=r->energy;w[66]=r->social;w[67]=r->health;
    put32(w+68,r->vice.last_event);w[72]=r->vice.pressure;w[73]=r->vice.impairment;
    w[74]=r->vice.dependent;w[75]=r->vice.incident;put32(w+76,crc(w,76));
    memcpy(out,w,sizeof w);return 1;
}
int hoof_resident_decode(HoofResident *r,const uint8_t *in,size_t n)
{
    HoofResident t={0};
    if(!r||!in||n!=HOOF_RESIDENT_WIRE||memcmp(in,"HFP1",4)||get32(in+76)!=crc(in,76)||
       !hoof_traits_decode(&t.traits,in+4,HOOF_TRAIT_WIRE)||!hoof_age_decode(&t.age,in+32,HOOF_AGE_WIRE))return 0;
    t.household=get32(in+56);memcpy(t.learned.skills,in+60,HOOF_SKILLS);
    t.hunger=in[64];t.energy=in[65];t.social=in[66];t.health=in[67];
    t.vice.last_event=get32(in+68);t.vice.pressure=in[72];t.vice.impairment=in[73];
    t.vice.dependent=in[74];t.vice.incident=in[75];
    if(!fields(&t))return 0;
    *r=t;return 1;
}
const HoofResident *hoof_roster_find(const HoofResident *r,size_t n,uint32_t id)
{
    size_t lo=0,hi=n;
    if(!r||id==HOOF_NONE)return NULL;
    while(lo<hi){size_t m=lo+(hi-lo)/2;
        if(r[m].traits.id<id)lo=m+1;else hi=m;
    }
    return lo<n&&r[lo].traits.id==id?&r[lo]:NULL;
}
int hoof_roster_valid(const HoofResident *r,size_t n)
{
    size_t i;unsigned j;uint8_t w[HOOF_RESIDENT_WIRE];
    if(!r&&n)return 0;
    for(i=0;i<n;i++){
        if((i&&r[i-1].traits.id>=r[i].traits.id)||!hoof_resident_encode(&r[i],w,sizeof w))return 0;
        for(j=0;j<2;j++)if(r[i].traits.parent[j]!=HOOF_NONE&&
            !hoof_roster_find(r,i,r[i].traits.parent[j]))return 0;
    }
    return 1;
}
int hoof_roster_add(HoofResident *r,size_t *n,size_t cap,uint32_t id,uint32_t seed,
                    uint32_t year,unsigned age,uint32_t household,uint32_t parent_a,
                    uint32_t parent_b,int authorized)
{
    const HoofResident *a,*b;HoofResident t={0};
    if(!authorized||!r||!n||*n>=cap||id==HOOF_NONE||!hoof_roster_valid(r,*n)||
       (*n&&r[*n-1].traits.id>=id)||((parent_a!=HOOF_NONE||parent_b!=HOOF_NONE)&&age))return 0;
    a=hoof_roster_find(r,*n,parent_a);b=hoof_roster_find(r,*n,parent_b);
    if((parent_a!=HOOF_NONE&&(!a||!a->age.reserve||a->age.year!=year))||
       (parent_b!=HOOF_NONE&&(!b||!b->age.reserve||b->age.year!=year)))return 0;
    if(!hoof_traits_birth(&t.traits,id,seed,a?&a->traits:NULL,b?&b->traits:NULL,1)||
       !hoof_age_init(&t.age,id,seed,year,age,t.traits.value[HOOF_RESILIENCE]))return 0;
    t.household=household;t.hunger=80;t.energy=80;t.social=80;t.health=100;
    r[*n]=t;(*n)++;return 1;
}
HoofAgeResult hoof_resident_year(HoofResident *r,HoofCampaign *c,uint32_t year,uint32_t event,
                                 unsigned danger,unsigned medicine,unsigned rare,int authorized)
{
    HoofResident t;HoofCampaign world;HoofAgeResult result;uint8_t w[HOOF_RESIDENT_WIRE];
    if(!authorized||!c||!hoof_resident_encode(r,w,sizeof w))return HOOF_AGE_REJECTED;
    t=*r;world=*c;
    if(world.life.actor==t.traits.id){
        t.learned=world.skills;
        result=hoof_age_year(&t.age,&world,year,event,t.health,danger,medicine,rare,1);
    }else result=hoof_age_npc_year(&t.age,&world,year,event,t.health,danger,medicine,rare,1);
    if(result==HOOF_AGE_REJECTED)return result;
    if(result==HOOF_AGE_PASSED)t.health=0;
    *r=t;*c=world;return result;
}
