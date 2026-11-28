#include "research.h"
#include "life_ledger.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, failures;
#define C(x) do { ++checks; if (!(x)) { ++failures; fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
static int same(const HoofResearch *a,const HoofResearch *b)
{
    return a->event==b->event && a->stock==b->stock && !memcmp(a->work,b->work,sizeof a->work);
}
int main(void)
{
    HoofResearch s={0}, before, restored={0}; HoofLedger people={0};
    uint8_t wire[HOOF_RESEARCH_WIRE], damaged[HOOF_RESEARCH_WIRE];
    uint32_t event=0; unsigned i,j,completed=0;
    C(hoof_new(&people,17));
    C(!hoof_research_available(&s,HOOF_SURVEY));
    C(!hoof_research_supply(&s,1,0,1)); C(!hoof_research_supply(&s,1,20,0));
    C(!hoof_research_supply(&s,1,HOOF_RESEARCH_STOCK+1,1));
    C(hoof_research_supply(&s,++event,500,1));
    C(hoof_research_available(&s,HOOF_SURVEY));
    C(!hoof_research_available(&s,HOOF_ARCHIVE));
    before=s; C(!hoof_research_supply(&s,event,10,1));
    C(hoof_research_work(&s,event+1,HOOF_PARKSHIP,20,1)==HOOF_WORK_REJECTED);
    C(hoof_research_work(&s,event+1,HOOF_SURVEY,21,1)==HOOF_WORK_REJECTED);
    C(hoof_research_work(&s,event+1,HOOF_SURVEY,20,0)==HOOF_WORK_REJECTED);
    C(hoof_research_work(&s,event,HOOF_SURVEY,20,1)==HOOF_WORK_REJECTED);
    C(same(&s,&before));
    for (i=0;i<HOOF_PROJECTS;i++) {
        unsigned goal=hoof_research_goal(i);
        C(goal>0); C(hoof_research_available(&s,i));
        C(!hoof_research_done(&s,i));
        for (j=0;j<goal;) {
            unsigned amount=goal-j>HOOF_RESEARCH_TASK?HOOF_RESEARCH_TASK:goal-j;
            unsigned stock=s.stock;
            HoofWork r=hoof_research_work(&s,++event,i,amount,1);
            j+=amount;
            C(s.work[i]==j); C(s.stock==stock-(amount+9u)/10u);
            C(r==(j==goal?HOOF_WORK_COMPLETE:HOOF_WORK_PROGRESS));
            if(r==HOOF_WORK_COMPLETE) completed++;
            C(hoof_research_encode(&s,wire,sizeof wire));
            C(hoof_research_decode(&restored,wire,sizeof wire)); C(same(&s,&restored));
            before=s;
            C(hoof_research_work(&s,event,i,amount,1)==HOOF_WORK_REJECTED);
            C(same(&s,&before));
            for (unsigned k=0;k<sizeof wire;k++) {
                memcpy(damaged,wire,sizeof wire); damaged[k]^=1;
                C(!hoof_research_decode(&restored,damaged,sizeof damaged)); C(same(&s,&restored));
            }
            if(i==HOOF_PROBE && j==20) {
                C(hoof_death(&people,17,1)==HOOF_LOST);
                C(hoof_choose(&people,18,1)); C(people.actor==18);
                C(hoof_research_decode(&restored,wire,sizeof wire)); C(same(&s,&restored));
                s=restored;
            }
        }
        C(hoof_research_done(&s,i)); C(!hoof_research_available(&s,i));
        C(!hoof_research_work(&s,event+1,i,1,1));
        if(i<HOOF_PROJECT_ENGINEERING) C(!hoof_research_available(&s,HOOF_PARKSHIP));
    }
    C(completed==HOOF_PROJECTS); C(hoof_research_done(&s,HOOF_PARKSHIP));
    C(!hoof_research_goal(HOOF_PROJECTS)); C(!hoof_research_done(&s,HOOF_PROJECTS));
    C(!hoof_research_decode(&restored,wire,sizeof wire-1)); C(same(&s,&restored));
    before=s; s.work[HOOF_SURVEY]=0; C(!hoof_research_encode(&s,wire,sizeof wire)); s=before;
    memset(&s,0,sizeof s); C(hoof_research_supply(&s,1,1,1));
    C(!hoof_research_work(&s,2,HOOF_SURVEY,20,1)); C(s.stock==1 && s.event==1);
    C(hoof_research_work(&s,2,HOOF_SURVEY,10,1)==HOOF_WORK_PROGRESS);
    C(!hoof_research_available(&s,HOOF_SURVEY));
    C(!hoof_research_supply(&s,3,HOOF_RESEARCH_STOCK+1,1));
    C(hoof_research_supply(&s,3,HOOF_RESEARCH_STOCK,1));
    C(!hoof_research_supply(&s,4,1,1));
    printf("Hoof research progression: %u checks, %u failures\n",checks,failures);
    return failures!=0;
}
