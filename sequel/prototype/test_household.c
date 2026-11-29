#include "household.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, fails;
#define C(x) do { ++checks; if (!(x)) { ++fails; fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
static HoofHomeMember person(uint32_t id, unsigned flags, unsigned hunger, unsigned energy, unsigned social)
{
    HoofHomeMember m={0}; m.id=id; m.peer=HOOF_NONE; m.flags=(uint8_t)flags;
    m.hunger=(uint8_t)hunger; m.energy=(uint8_t)energy; m.social=(uint8_t)social;
    m.health=80; m.wage_skill=60; return m;
}
static int same(const HoofHome *a,const HoofCampaign *ac,const HoofHome *b,const HoofCampaign *bc)
{
    uint8_t x[HOOF_HOME_WIRE],y[HOOF_HOME_WIRE];
    return hoof_home_encode(a,ac,x,sizeof x) && hoof_home_encode(b,bc,y,sizeof y) && !memcmp(x,y,sizeof x);
}
static void empty_home(HoofHome *h,HoofCampaign *c)
{
    const HoofLegacy skills={{40,90,50,60}};
    memset(h,0,sizeof *h); memset(c,0,sizeof *c);
    C(hoof_campaign_new(c,1,&skills));
    h->count=1; h->funds=12;
    h->members[0]=person(1,HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,80,80);
}
static void test_empty_pantry(void)
{
    HoofHome h,loaded; HoofCampaign c,lc;
    uint8_t wire[HOOF_HOME_WIRE];
    empty_home(&h,&c);
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[0].action==HOOF_HOME_SHOP);
    C(h.funds==0 && h.food==2 && h.day==1);
    C(h.members[0].hunger==28 && h.members[0].energy==65 && h.members[0].health==80);
    C(c.serial==0 && c.life.actor==1);
    C(hoof_home_encode(&h,&c,wire,sizeof wire));
    C(!memcmp(wire,"HFH1",4));
    C(hoof_home_decode(&loaded,&lc,wire,sizeof wire));
    C(same(&h,&c,&loaded,&lc));
    C(hoof_home_day(&h,&c,2,HOOF_PROJECTS));
    C(hoof_home_day(&loaded,&lc,2,HOOF_PROJECTS));
    C(h.members[0].action==HOOF_HOME_EAT && h.members[0].hunger==56);
    C(h.food==1 && h.funds==0 && h.members[0].energy==55);
    C(same(&h,&c,&loaded,&lc));

    /* A well-fed adult retains the shopping action even when a capable
     * hungry adult comes first in need order. The latter receives a meal. */
    empty_home(&h,&c); h.count=2;
    h.members[1]=person(2,HOOF_HOME_PRESENT|HOOF_HOME_ADULT,90,80,80);
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[1].action==HOOF_HOME_SHOP && h.members[1].hunger==78);
    C(h.members[0].action==HOOF_HOME_EAT && h.members[0].hunger==68);
    C(h.food==1 && h.funds==0);

    /* A hungry parent can buy food for a hungry dependent, but cannot
     * also eat during the same featured daily activity. */
    empty_home(&h,&c); h.count=2;
    h.members[1]=person(2,HOOF_HOME_PRESENT,20,80,80);
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[0].action==HOOF_HOME_SHOP && h.members[0].hunger==28);
    C(h.members[1].action==HOOF_HOME_EAT && h.members[1].hunger==48);
    C(h.food==1 && h.funds==0);

    /* Equal-need adults use the existing person-ID order, not slot order. */
    empty_home(&h,&c); h.count=2;
    h.members[0].id=9;
    h.members[1]=person(3,HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,80,80);
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[1].action==HOOF_HOME_SHOP && h.members[0].action==HOOF_HOME_EAT);
    C(h.food==1 && h.funds==0);

    /* Existing food is eaten first; a satisfied household does not shop. */
    empty_home(&h,&c); h.food=1;
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[0].action==HOOF_HOME_EAT && h.food==0 && h.funds==12);
    empty_home(&h,&c); h.members[0].hunger=80;
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[0].action==HOOF_HOME_IDLE && h.food==0 && h.funds==12);
}
static void test_shopper_eligibility(void)
{
    const unsigned adult=HOOF_HOME_PRESENT|HOOF_HOME_ADULT;
    const struct { unsigned flags,hunger,energy,health,funds; int shops; } cases[]={
        { HOOF_HOME_PRESENT,40,80,80,12,0 },
        { HOOF_HOME_ADULT,40,80,80,12,0 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,80,80,11,0 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,39,80,12,0 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,40,80,12,1 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,80,34,12,0 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,80,35,12,1 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,12,80,39,12,0 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,12,80,40,12,1 },
        { HOOF_HOME_PRESENT|HOOF_HOME_ADULT,40,80,80,24,1 }
    };
    unsigned i;
    for(i=0;i<sizeof cases/sizeof cases[0];i++) {
        HoofHome h; HoofCampaign c;
        empty_home(&h,&c);
        h.members[0]=person(1,cases[i].flags,cases[i].hunger,cases[i].energy,80);
        h.members[0].health=(uint8_t)cases[i].health; h.funds=cases[i].funds;
        C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
        C((h.members[0].action==HOOF_HOME_SHOP)==cases[i].shops);
        C(h.funds==cases[i].funds-(cases[i].shops?12u:0u));
        C(h.food==(cases[i].shops?2u:0u));
        if(cases[i].shops) {
            C(h.members[0].flags==adult);
            C(h.members[0].energy==cases[i].energy-15u);
        }
    }
}
int main(void)
{
    HoofHome h={0},before,loaded={0}; HoofCampaign c={0},prior,lc={0};
    HoofLegacy skills={{40,90,50,60}}; HoofCandidate successor={0};
    uint8_t wire[HOOF_HOME_WIRE],bad[HOOF_HOME_WIRE]; unsigned i;
    C(hoof_campaign_new(&c,1,&skills));
    h.count=4; h.funds=12; h.food=1; h.materials=10;
    h.members[0]=person(1,HOOF_HOME_PRESENT|HOOF_HOME_ADULT|HOOF_HOME_JOB,90,90,90);
    h.members[1]=person(3,HOOF_HOME_PRESENT,30,90,90);
    h.members[2]=person(2,HOOF_HOME_PRESENT,20,90,90);
    h.members[3]=person(4,HOOF_HOME_ADULT|HOOF_HOME_JOB,60,60,60);
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[0].action==HOOF_HOME_SHOP && h.funds==0 && h.food==1);
    C(h.members[1].action==HOOF_HOME_EAT && h.members[2].action==HOOF_HOME_EAT);
    C(h.members[2].hunger>8 && h.members[1].hunger>18);
    C(h.members[3].action==HOOF_HOME_AWAY && h.members[3].hunger==60 && h.members[3].energy==60);
    before=h; prior=c;
    C(!hoof_home_day(&h,&c,1,HOOF_PROJECTS)); C(same(&h,&c,&before,&prior));
    C(!hoof_home_day(&h,&c,3,HOOF_PROJECTS)); C(same(&h,&c,&before,&prior));
    C(!hoof_home_supply(&h,&c,1,11,1)); C(!hoof_home_supply(&h,&c,1,5,0));
    C(hoof_home_supply(&h,&c,1,5,1)); C(h.materials==5 && c.research.stock==5);
    C(!hoof_home_supply(&h,&c,1,5,1)); C(h.materials==5 && c.research.stock==5);
    C(hoof_home_day(&h,&c,2,HOOF_SURVEY));
    C(h.members[0].action==HOOF_HOME_RESEARCH && c.research.work[HOOF_SURVEY]==14);
    C(c.research.stock==3 && c.serial==2);
    C(hoof_campaign_death(&c,3,1,1)==HOOF_LOST); before=h; prior=c;
    C(!hoof_home_day(&h,&c,3,HOOF_SURVEY)); C(same(&h,&c,&before,&prior));
    C(!hoof_home_supply(&h,&c,4,1,1));
    successor.id=4; successor.age=30; successor.eligible=1; successor.relation=HOOF_HOUSEHOLD;
    successor.health=80; successor.energy=80; successor.resilience=80; successor.travel=80;
    successor.transfer_pct=80; successor.skills[HOOF_RESEARCH]=60;
    C(hoof_campaign_choose(&c,4,&successor,1));
    /* The world roster removes the deceased actor and makes the successor present. */
    h.members[0]=person(4,HOOF_HOME_ADULT|HOOF_HOME_PRESENT|HOOF_HOME_JOB,90,90,90);
    --h.count;
    C(hoof_home_day(&h,&c,3,HOOF_SURVEY)); C(h.members[0].action==HOOF_HOME_RESEARCH);
    C(c.research.work[HOOF_SURVEY]==26 && c.life.left==99 && c.skills.skills[HOOF_RESEARCH]==72);
    C(hoof_home_encode(&h,&c,wire,sizeof wire)); C(hoof_home_decode(&loaded,&lc,wire,sizeof wire));
    C(same(&h,&c,&loaded,&lc));
    for(i=0;i<sizeof wire;i++) {
        memcpy(bad,wire,sizeof wire); bad[i]^=1;
        C(!hoof_home_decode(&loaded,&lc,bad,sizeof bad)); C(same(&h,&c,&loaded,&lc));
    }
    C(!hoof_home_decode(&loaded,&lc,wire,sizeof wire-1)); C(same(&h,&c,&loaded,&lc));
    before=h; prior=c; h.members[1].id=h.members[0].id;
    C(!hoof_home_encode(&h,&c,wire,sizeof wire)); C(!hoof_home_day(&h,&c,4,HOOF_PROJECTS)); h=before;
    C(same(&h,&c,&before,&prior));
    /* A child cannot earn wages. Social interaction has two real participants. */
    memset(&h,0,sizeof h); C(hoof_campaign_new(&c,10,&skills));
    h.count=4; h.members[0]=person(10,HOOF_HOME_PRESENT|HOOF_HOME_ADULT|HOOF_HOME_JOB,90,90,90);
    h.members[1]=person(11,HOOF_HOME_PRESENT,90,90,15);
    h.members[2]=person(12,HOOF_HOME_PRESENT,90,90,20);
    h.members[3]=person(13,HOOF_HOME_PRESENT,15,90,90);
    C(hoof_home_day(&h,&c,1,HOOF_PROJECTS));
    C(h.members[1].action==HOOF_HOME_SOCIAL && h.members[2].action==HOOF_HOME_SOCIAL);
    C(h.members[1].peer==12 && h.members[2].peer==11);
    C(h.members[3].action==HOOF_HOME_WAIT_FOOD);
    C(h.members[0].action==HOOF_HOME_WORK && h.funds==11);
    C(hoof_home_encode(&h,&c,wire,sizeof wire)); C(hoof_home_decode(&loaded,&lc,wire,sizeof wire));
    C(same(&h,&c,&loaded,&lc));
    h.members[1].flags|=HOOF_HOME_JOB;
    C(!hoof_home_encode(&h,&c,wire,sizeof wire)); h.members[1].flags=HOOF_HOME_PRESENT;
    h.members[0].energy=10; h.members[0].health=30;
    C(hoof_home_day(&h,&c,2,HOOF_PROJECTS)); C(h.members[0].action==HOOF_HOME_REST);
    C(h.members[0].energy>10 && h.funds==11);
    test_empty_pantry();
    test_shopper_eligibility();
    printf("Hoof resource-backed household: %u checks, %u failures\n",checks,fails);
    return fails!=0;
}
