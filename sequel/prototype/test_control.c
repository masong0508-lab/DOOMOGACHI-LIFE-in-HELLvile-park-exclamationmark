#include "control.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, fails;
#define CHECK(x) do { ++checks; if (!(x)) { ++fails; if(fails<=10) fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while(0)
static void snapshot(const HoofResident *r,const HoofCampaign *c,uint8_t *w)
{
    unsigned i; for(i=0;i<3;i++)CHECK(hoof_resident_encode(r+i,w+i*HOOF_RESIDENT_WIRE,HOOF_RESIDENT_WIRE));
    CHECK(hoof_campaign_encode(c,w+3*HOOF_RESIDENT_WIRE,HOOF_CAMPAIGN_WIRE));
}
int main(void)
{
    HoofResident r[3]={0}; HoofCampaign c={0}; HoofLegacy s={{90,60,20,10}}; HoofCandidate k={0};
    uint8_t w[3*HOOF_RESIDENT_WIRE+HOOF_CAMPAIGN_WIRE]={0},v[sizeof w]={0};
    uint8_t before[HOOF_RESIDENT_WIRE],after[HOOF_RESIDENT_WIRE];size_t n=0;unsigned i;
    CHECK(hoof_roster_add(r,&n,3,1,10,30,40,7,HOOF_NONE,HOOF_NONE,1));
    CHECK(hoof_roster_add(r,&n,3,2,11,30,26,7,HOOF_NONE,HOOF_NONE,1));
    CHECK(hoof_roster_add(r,&n,3,3,12,30,35,8,HOOF_NONE,HOOF_NONE,1));
    CHECK(hoof_campaign_new(&c,1,&s));
    CHECK(hoof_campaign_supply(&c,1,1,10,1));
    CHECK(hoof_campaign_work(&c,2,1,HOOF_SURVEY,10,1)==HOOF_WORK_PROGRESS);
    r[1].learned.skills[0]=11;r[1].learned.skills[1]=80;r[1].vice.pressure=42;r[1].health=67;
    CHECK(hoof_control_candidate(r+1,HOOF_HOUSEHOLD,80,90,1,&k));
    CHECK(k.id==2 && k.age==26 && k.health==67 && k.skills[1]==80 && k.resilience==r[1].traits.value[HOOF_RESILIENCE]);
    CHECK(!hoof_control_candidate(r+1,HOOF_HOUSEHOLD,81,90,1,&k));
    CHECK(!hoof_control_candidate(r+1,HOOF_HOUSEHOLD,80,101,1,&k));
    CHECK(!hoof_control_candidate(r+1,HOOF_HOUSEHOLD,80,90,0,&k));
    CHECK(hoof_resident_encode(r+1,before,sizeof before));
    CHECK(hoof_control_select(r,n,&c,2,3,HOOF_HOUSEHOLD,80,90,1));
    CHECK(c.life.actor==2 && c.life.left==100 && c.skills.skills[0]==11 && c.skills.skills[1]==80);
    CHECK(r[0].learned.skills[0]==90 && r[0].learned.skills[1]==60);
    CHECK(hoof_resident_encode(r+1,after,sizeof after) && !memcmp(before,after,sizeof before));
    for(i=0;i<10;i++){
        CHECK(hoof_control_select(r,n,&c,1,c.serial+1,HOOF_HOUSEHOLD,80,90,1));
        CHECK(c.skills.skills[0]==90 && c.skills.skills[1]==60 && c.life.left==100);
        CHECK(hoof_control_select(r,n,&c,2,c.serial+1,HOOF_HOUSEHOLD,80,90,1));
        CHECK(c.skills.skills[0]==11 && c.skills.skills[1]==80 && c.life.left==100);
    }
    snapshot(r,&c,w);
    CHECK(!hoof_control_select(r,n,&c,99,c.serial+1,HOOF_CITIZEN,0,90,1));
    CHECK(!hoof_control_select(r,n,&c,2,c.serial+1,HOOF_HOUSEHOLD,80,90,1));
    CHECK(!hoof_control_select(r,n,&c,1,c.serial,HOOF_HOUSEHOLD,80,90,1));
    CHECK(!hoof_control_select(r,n,&c,1,c.serial+1,HOOF_HOUSEHOLD,80,90,0));
    CHECK(!hoof_control_death(r,n,&c,3,c.serial+1,0));
    snapshot(r,&c,v);CHECK(!memcmp(w,v,sizeof w));
    CHECK(hoof_control_death(r,n,&c,3,c.serial+1,1));
    CHECK(c.life.left==100 && !c.life.pending && !r[2].age.reserve && !r[2].health);
    CHECK(!hoof_control_death(r,n,&c,3,c.serial+1,1));
    CHECK(!hoof_control_candidate(r+2,HOOF_CITIZEN,0,90,1,&k));
    CHECK(!hoof_control_select(r,n,&c,3,c.serial+1,HOOF_CITIZEN,0,90,1));
    c.skills.skills[1]=100;
    CHECK(hoof_control_death(r,n,&c,2,c.serial+1,1));
    CHECK(c.life.left==99 && c.life.pending && !r[1].age.reserve && r[1].learned.skills[1]==100);
    CHECK(!hoof_control_death(r,n,&c,1,c.serial+1,1));
    CHECK(!hoof_control_select(r,n,&c,3,c.serial+1,HOOF_CITIZEN,80,90,1));
    CHECK(hoof_control_select(r,n,&c,1,c.serial+1,HOOF_HOUSEHOLD,80,90,1));
    CHECK(c.life.left==99 && !c.life.pending && c.life.actor==1 && c.skills.skills[0]==90 && c.skills.skills[1]==80);
    CHECK(r[0].learned.skills[1]==80 && r[0].age.age==40 && r[0].vice.pressure==0 && r[1].vice.pressure==42);
    CHECK(c.research.work[HOOF_SURVEY]==10 && hoof_roster_valid(r,n));
    CHECK(!hoof_control_select(r,n,&c,2,c.serial+1,HOOF_HOUSEHOLD,80,90,1));
    CHECK(hoof_control_death(r,n,&c,1,c.serial+1,1));
    CHECK(c.life.left==98 && c.life.pending);
    CHECK(!hoof_control_select(r,n,&c,2,c.serial+1,HOOF_HOUSEHOLD,80,90,1));
    printf("Control handoff: %u checks, %u failures\n",checks,fails);return fails!=0;
}
