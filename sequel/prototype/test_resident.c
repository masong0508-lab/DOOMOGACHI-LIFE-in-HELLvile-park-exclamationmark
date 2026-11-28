#include "resident.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, fails;
#define CHECK(x) do { ++checks; if (!(x)) { ++fails; if(fails<=8) fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while(0)
int main(void)
{
    HoofResident r[8]={0},d={0},before={0};
    HoofCampaign c={0}; HoofLegacy skills={{0,0,0,0}};
    uint8_t w[HOOF_RESIDENT_WIRE]={0},v[HOOF_RESIDENT_WIRE],cw[HOOF_CAMPAIGN_WIRE],cv[HOOF_CAMPAIGN_WIRE];
    size_t n=0,i,j; unsigned year=30;
    CHECK(hoof_roster_add(r,&n,8,1,100,year,24,7,HOOF_NONE,HOOF_NONE,1));
    CHECK(hoof_roster_add(r,&n,8,2,101,year,22,7,HOOF_NONE,HOOF_NONE,1));
    CHECK(hoof_roster_add(r,&n,8,3,102,year,0,7,2,1,1));
    CHECK(n==3 && hoof_roster_valid(r,n));
    CHECK(hoof_roster_find(r,n,2)==&r[1] && !hoof_roster_find(r,n,4));
    CHECK(r[2].traits.parent[0]==1 && r[2].traits.parent[1]==2 && r[2].age.id==3 && r[2].age.age==0);
    CHECK(!hoof_roster_add(r,&n,8,3,103,year,0,7,1,2,1));
    CHECK(!hoof_roster_add(r,&n,8,4,103,year,0,7,1,99,1));
    CHECK(!hoof_roster_add(r,&n,8,4,103,year,0,7,1,1,1));
    CHECK(!hoof_roster_add(r,&n,8,4,103,year,1,7,1,2,1));
    CHECK(!hoof_roster_add(r,&n,8,4,103,year,0,7,1,2,0));
    CHECK(!hoof_roster_add(r,&n,3,4,103,year,0,7,1,2,1) && n==3);
    before=r[2]; r[2].traits.parent[1]=4; CHECK(!hoof_roster_valid(r,n)); r[2]=before;
    r[2].age.seed++; CHECK(!hoof_roster_valid(r,n)); r[2]=before;
    r[1].learned.skills[0]=77; r[1].vice.pressure=52; r[1].vice.last_event=7; r[1].hunger=42;
    CHECK(hoof_resident_encode(&r[1],w,sizeof w));
    CHECK(hoof_resident_decode(&d,w,sizeof w));
    CHECK(d.learned.skills[0]==77 && d.vice.pressure==52 && d.hunger==42 && d.household==7);
    CHECK(hoof_resident_encode(&d,v,sizeof v) && !memcmp(w,v,sizeof w));
    before=d;
    for(i=0;i<sizeof w;i++)for(j=0;j<8;j++){
        memcpy(v,w,sizeof w);v[i]^=(uint8_t)(1u<<j);
        CHECK(!hoof_resident_decode(&d,v,sizeof v));
        CHECK(hoof_resident_encode(&d,v,sizeof v) && !memcmp(w,v,sizeof w));
    }
    d=before; d.age.id=5; CHECK(!hoof_resident_encode(&d,v,sizeof v));
    d=before; d.vice.impairment=101; CHECK(!hoof_resident_encode(&d,v,sizeof v));
    CHECK(hoof_campaign_new(&c,1,&skills));
    CHECK(hoof_campaign_supply(&c,1,1,10,1));
    CHECK(hoof_campaign_work(&c,2,1,HOOF_SURVEY,10,1)==HOOF_WORK_PROGRESS);
    r[1].age.reserve=1;
    CHECK(hoof_resident_year(&r[1],&c,31,3,0,0,0,1)==HOOF_AGE_PASSED);
    CHECK(c.life.left==100 && !c.life.pending && c.serial==3 && r[1].age.reserve==0 && r[1].health==0);
    CHECK(c.research.work[HOOF_SURVEY]==10 && r[1].learned.skills[0]==77);
    CHECK(!hoof_roster_add(r,&n,8,4,103,31,0,7,1,2,1));
    CHECK(hoof_campaign_encode(&c,cw,sizeof cw));
    CHECK(hoof_resident_year(&r[1],&c,32,4,0,0,0,1)==HOOF_AGE_REJECTED);
    CHECK(hoof_campaign_encode(&c,cv,sizeof cv) && !memcmp(cw,cv,sizeof cw));
    CHECK(hoof_resident_year(&r[2],&c,32,4,0,0,0,1)==HOOF_AGE_REJECTED);
    CHECK(hoof_resident_year(&r[2],&c,31,3,0,0,0,1)==HOOF_AGE_REJECTED);
    CHECK(hoof_resident_year(&r[2],&c,31,4,0,0,0,1)==HOOF_AGE_LIVED);
    CHECK(r[2].age.age==1 && c.life.left==100 && c.serial==4);
    r[0].age.reserve=1;
    CHECK(hoof_resident_year(&r[0],&c,31,5,0,0,0,1)==HOOF_AGE_PASSED);
    CHECK(c.life.left==99 && c.life.pending && r[0].health==0 && c.serial==5);
    CHECK(c.research.work[HOOF_SURVEY]==10 && hoof_roster_valid(r,n));
    CHECK(hoof_resident_year(&r[2],&c,32,6,0,0,0,1)==HOOF_AGE_REJECTED);
    CHECK(hoof_resident_encode(&r[0],w,sizeof w) && hoof_resident_decode(&d,w,sizeof w) && !d.age.reserve);
    printf("Resident roster: %u checks, %u failures\n",checks,fails);
    return fails!=0;
}
