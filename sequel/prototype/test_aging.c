#include "aging.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define C(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"line %d: %s\n",__LINE__,#x);}}while(0)
static int same(const HoofAge *a,const HoofAge *b)
{
    return a->id==b->id&&a->seed==b->seed&&a->year==b->year&&a->age==b->age&&a->reserve==b->reserve;
}
static unsigned run(uint32_t seed,unsigned health,unsigned danger,unsigned medicine,unsigned rare)
{
    HoofAge a={0}; HoofCampaign c={0}; HoofLegacy skills={{50,50,50,50}}; unsigned i;
    C(hoof_campaign_new(&c,1,&skills)); C(hoof_age_init(&a,1,seed,0,20,50));
    for(i=1;i<=600;i++){
        HoofAgeResult r=hoof_age_year(&a,&c,i,i,health,danger,medicine,rare,1);
        if(r==HOOF_AGE_PASSED){C(c.life.pending&&c.life.left==99&&!a.reserve);return i;}
        if(r!=HOOF_AGE_LIVED){C(0);return 0;}
    }
    C(0); return 0;
}
int main(void)
{
    HoofAge a={0},b={0},before; HoofCampaign c={0}; HoofLegacy skills={{60,80,70,40}};
    HoofCandidate next={0}; uint8_t wire[HOOF_AGE_WIRE],bad[HOOF_AGE_WIRE];
    unsigned i,j,ordinary=0,exceptional=0;
    C(!hoof_age_init(&a,HOOF_NONE,1,0,20,50));
    C(!hoof_age_init(&a,1,1,0,151,50)); C(!hoof_age_init(&a,1,1,0,20,101));
    C(hoof_age_init(&a,1,7,0,20,50)); C(hoof_age_init(&b,1,7,0,20,50)); C(same(&a,&b));
    C(hoof_campaign_new(&c,1,&skills)); C(hoof_campaign_supply(&c,1,1,10,1));
    C(hoof_campaign_work(&c,2,1,HOOF_SURVEY,20,1)==HOOF_WORK_PROGRESS);
    before=a;
    C(!hoof_age_year(&a,&c,1,2,100,0,0,0,1)); C(!hoof_age_year(&a,&c,2,3,100,0,0,0,1));
    C(!hoof_age_year(&a,&c,1,3,101,0,0,0,1)); C(!hoof_age_year(&a,&c,1,3,100,0,4,0,1));
    C(!hoof_age_year(&a,&c,1,3,100,0,0,2,1)); C(!hoof_age_year(&a,&c,1,3,100,0,0,0,0));
    C(same(&a,&before)&&c.serial==2);
    C(hoof_age_year(&a,&c,1,3,100,0,0,0,1)==HOOF_AGE_LIVED);
    C(a.age==21&&a.year==1&&a.reserve<before.reserve&&c.serial==3);
    C(hoof_age_encode(&a,wire,sizeof wire)); C(hoof_age_decode(&b,wire,sizeof wire)); C(same(&a,&b));
    for(i=0;i<sizeof wire;i++)for(j=0;j<8;j++){
        memcpy(bad,wire,sizeof wire); bad[i]^=(uint8_t)(1u<<j);
        C(!hoof_age_decode(&b,bad,sizeof bad)); C(same(&a,&b));
    }
    C(!hoof_age_decode(&b,wire,sizeof wire-1)); C(same(&a,&b));
    a.reserve=1; C(hoof_age_year(&a,&c,2,4,100,0,3,1,1)==HOOF_AGE_PASSED);
    C(!a.reserve&&c.life.left==99&&c.life.pending&&c.research.work[HOOF_SURVEY]==20);
    C(!hoof_age_year(&a,&c,3,5,100,0,3,1,1)); C(c.life.left==99);
    next.id=2;next.age=30;next.eligible=1;next.health=80;next.energy=80;next.transfer_pct=80;
    C(hoof_campaign_choose(&c,5,&next,1)); C(c.life.actor==2&&c.skills.skills[HOOF_RESEARCH]==64);
    C(!hoof_age_year(&a,&c,3,6,100,0,0,0,1));
    C(hoof_age_init(&b,2,7,2,30,70)); C(hoof_age_year(&b,&c,3,6,90,0,0,0,1)==HOOF_AGE_LIVED);
    C(c.research.work[HOOF_SURVEY]==20&&c.life.left==99);
    for(i=0;i<128;i++){
        unsigned poor=run(i,45,70,0,0), good=run(i,95,10,1,0), rare=run(i,95,10,3,1);
        C(poor>0&&poor<good&&good<rare&&rare<=600);
        ordinary+=good; exceptional+=rare;
    }
    printf("Hoof aging: %u checks, %u failures; illustrative cohort years ordinary=%u exceptional=%u\n",checks,failures,ordinary/128,exceptional/128);
    return failures!=0;
}
