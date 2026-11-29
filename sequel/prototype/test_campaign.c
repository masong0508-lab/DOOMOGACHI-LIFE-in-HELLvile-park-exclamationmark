#include "campaign.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, failures;
#define C(x) do { ++checks; if (!(x)) { ++failures; fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
static int same(const HoofCampaign *a,const HoofCampaign *b)
{
    uint8_t x[HOOF_CAMPAIGN_WIRE],y[HOOF_CAMPAIGN_WIRE];
    return hoof_campaign_encode(a,x,sizeof x) && hoof_campaign_encode(b,y,sizeof y) && !memcmp(x,y,sizeof x);
}
static HoofCandidate candidate(uint32_t id)
{
    HoofCandidate c={0}; c.id=id; c.age=30; c.eligible=1; c.relation=HOOF_DESCENDANT;
    c.transfer_pct=80; c.health=70; c.energy=60; c.resilience=65; c.travel=80;
    c.skills[HOOF_COMBAT]=15; c.skills[HOOF_RESEARCH]=90; return c;
}
int main(void)
{
    HoofCampaign s={0},before,loaded={0}; HoofLegacy skills={{100,80,60,40}};
    HoofCandidate child=candidate(2), other=candidate(3);
    uint8_t wire[HOOF_CAMPAIGN_WIRE],damaged[HOOF_CAMPAIGN_WIRE];
    uint32_t e=0; unsigned i,j,k;
    C(hoof_campaign_new(&s,1,&skills)); C(s.life.left==100 && s.serial==0);
    C(hoof_campaign_supply(&s,++e,1,500,1));
    C(hoof_campaign_work(&s,++e,1,HOOF_SURVEY,20,1)==HOOF_WORK_PROGRESS);
    before=s;
    C(!hoof_campaign_supply(&s,e,1,5,1));
    C(!hoof_campaign_work(&s,e+1,9,HOOF_SURVEY,20,1));
    C(!hoof_campaign_work(&s,e+1,1,HOOF_PARKSHIP,20,1));
    C(!hoof_campaign_work(&s,e+1,1,HOOF_SURVEY,20,0));
    C(hoof_campaign_death(&s,e,1,1)==HOOF_IGNORED);
    C(hoof_campaign_death(&s,e+1,1,0)==HOOF_IGNORED);
    C(same(&s,&before));
    C(hoof_campaign_death(&s,++e,1,1)==HOOF_LOST); C(s.life.pending && s.life.left==99);
    C(hoof_campaign_encode(&s,wire,sizeof wire)); C(hoof_campaign_decode(&loaded,wire,sizeof wire)); C(same(&s,&loaded));
    before=s;
    C(!hoof_campaign_supply(&s,e+1,1,100,1));
    C(!hoof_campaign_work(&s,e+1,1,HOOF_SURVEY,20,1));
    C(!hoof_campaign_switch(&s,e+1,&child,1));
    C(!hoof_campaign_choose(&s,e,&child,1));
    C(!hoof_campaign_choose(&s,e+1,&child,0));
    child.eligible=0; C(!hoof_campaign_choose(&s,e+1,&child,1)); child.eligible=1;
    child.health=0; C(!hoof_campaign_choose(&s,e+1,&child,1)); child.health=70;
    C(same(&s,&before));
    s=loaded; C(hoof_campaign_choose(&s,++e,&child,1));
    C(s.life.actor==2 && !s.life.pending && s.life.left==99);
    C(s.skills.skills[0]==80 && s.skills.skills[1]==90 && s.skills.skills[2]==48 && s.skills.skills[3]==32);
    C(child.skills[0]==15 && child.health==70);
    C(s.research.work[HOOF_SURVEY]==20 && s.research.stock==498);
    before=s; C(!hoof_campaign_choose(&s,e+1,&other,1)); C(!hoof_campaign_work(&s,e+1,1,HOOF_SURVEY,20,1)); C(same(&s,&before));
    C(hoof_campaign_switch(&s,++e,&other,1)); C(s.life.left==99 && s.skills.skills[0]==15);
    C(s.research.work[HOOF_SURVEY]==20);
    for(i=0;i<HOOF_PROJECTS;i++) {
        for(j=s.research.work[i];j<hoof_research_goal(i);j+=HOOF_RESEARCH_TASK) {
            C(hoof_campaign_work(&s,++e,3,i,HOOF_RESEARCH_TASK,1)!=HOOF_WORK_REJECTED);
            C(hoof_campaign_encode(&s,wire,sizeof wire)); C(hoof_campaign_decode(&loaded,wire,sizeof wire)); C(same(&s,&loaded));
            for(k=0;k<sizeof wire;k++) {
                memcpy(damaged,wire,sizeof wire); damaged[k]^=1;
                C(!hoof_campaign_decode(&loaded,damaged,sizeof damaged)); C(same(&loaded,&s));
            }
        }
        C(hoof_research_done(&s.research,i));
    }
    C(hoof_research_done(&s.research,HOOF_PARKSHIP));
    before=s; C(!hoof_campaign_decode(&s,wire,sizeof wire-1)); C(same(&s,&before));
    before=s; s.serial=0; C(!hoof_campaign_encode(&s,wire,sizeof wire)); s=before;
    before=s; skills.skills[0]=101; C(!hoof_campaign_new(&s,1,&skills)); C(same(&s,&before));
    printf("Hoof campaign checkpoint: %u checks, %u failures\n",checks,failures);
    return failures!=0;
}
