#include "control.h"
#include <string.h>

int hoof_control_candidate(const HoofResident *r, unsigned relation, unsigned transfer,
                           unsigned travel, int eligible, HoofCandidate *out)
{
    HoofCandidate t={0};uint8_t w[HOOF_RESIDENT_WIRE];
    if(!out||!eligible||relation>HOOF_CITIZEN||transfer>80||travel>100||
       !hoof_resident_encode(r,w,sizeof w)||!r->age.reserve||!r->health)return 0;
    t.id=r->traits.id;t.age=r->age.age;t.eligible=1;t.relation=(uint8_t)relation;
    t.transfer_pct=(uint8_t)transfer;t.travel=(uint8_t)travel;
    t.health=r->health;t.energy=r->energy;t.resilience=r->traits.value[HOOF_RESILIENCE];
    memcpy(t.skills,r->learned.skills,HOOF_SKILLS);*out=t;return 1;
}
static const HoofResident *actor(const HoofResident *r,size_t n,const HoofCampaign *c,
                                uint32_t event,int authorized)
{
    const HoofResident *p;uint8_t w[HOOF_CAMPAIGN_WIRE];
    if(!authorized||!hoof_campaign_encode(c,w,sizeof w)||event<=c->serial||
       !hoof_roster_valid(r,n))return NULL;
    p=hoof_roster_find(r,n,c->life.actor);
    if(!p||(c->life.pending ? p->age.reserve!=0 : p->age.reserve==0))return NULL;
    return p;
}
int hoof_control_select(HoofResident *r,size_t n,HoofCampaign *c,uint32_t id,uint32_t event,
                        unsigned relation,unsigned transfer,unsigned travel,int authorized)
{
    const HoofResident *old,*next;HoofResident a,b;HoofCampaign world;HoofCandidate k;
    old=actor(r,n,c,event,authorized);
    if(!old||id==old->traits.id)return 0;
    next=hoof_roster_find(r,n,id);
    if(!hoof_control_candidate(next,relation,transfer,travel,1,&k))return 0;
    a=*old;b=*next;world=*c;a.learned=c->skills;
    if(c->life.pending){if(!hoof_campaign_choose(&world,event,&k,1))return 0;}
    else if(!hoof_campaign_switch(&world,event,&k,1))return 0;
    b.learned=world.skills;
    r[old-r]=a;r[next-r]=b;*c=world;return 1;
}
int hoof_control_death(HoofResident *r,size_t n,HoofCampaign *c,uint32_t id,uint32_t event,int authorized)
{
    const HoofResident *old,*p;HoofResident t;HoofCampaign world;
    old=actor(r,n,c,event,authorized);
    if(!old||c->life.pending)return 0;
    p=hoof_roster_find(r,n,id);
    if(!p||!p->age.reserve)return 0;
    t=*p;world=*c;
    if(id==old->traits.id){
        t.learned=world.skills;
        if(hoof_campaign_death(&world,event,id,1)==HOOF_IGNORED)return 0;
    }else world.serial=event;
    t.age.reserve=0;t.health=0;
    r[p-r]=t;*c=world;return 1;
}
