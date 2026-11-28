#include "successors.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, fails;
#define C(x) do { ++checks; if (!(x)) { ++fails; fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
static HoofCandidate person(uint32_t id, unsigned rel, unsigned age, unsigned combat, unsigned research)
{
    HoofCandidate c = {0};
    c.id=id; c.relation=(uint8_t)rel; c.age=(uint16_t)age; c.eligible=1;
    c.skills[0]=(uint8_t)combat; c.skills[1]=(uint8_t)research; c.skills[2]=50; c.skills[3]=50;
    c.health=80; c.energy=80; c.resilience=80; c.travel=80; return c;
}
int main(void)
{
    HoofCandidate r[1000], snap[1000]; HoofLegacy legacy={{90,95,100,70}};
    uint8_t p[HOOF_SKILLS]; size_t page[16], i, n, cursor, seen_count=0;
    uint8_t seen[1000]={0}; HoofQuery q={HOOF_DEFENSE,HOOF_READY,HOOF_ALL};
    r[0]=person(20,HOOF_DESCENDANT,35,25,80); r[0].transfer_pct=70;
    r[1]=person(10,HOOF_CITIZEN,40,98,25);
    r[2]=person(30,HOOF_HOUSEHOLD,24,35,98);
    r[3]=person(5,HOOF_CITIZEN,19,100,100); r[3].eligible=0;
    r[4]=person(4,HOOF_CITIZEN,19,100,100); r[4].health=0;
    C(hoof_preview(&r[0],&legacy,p)); C(p[0]==63 && p[1]==80 && p[2]==70 && p[3]==50);
    C(hoof_preview(&r[1],&legacy,p)); C(p[0]==98 && p[1]==25);
    C(hoof_preview(&r[0],NULL,p)); C(p[0]==25 && p[1]==80);
    r[0].transfer_pct=81; C(!hoof_preview(&r[0],&legacy,p)); r[0].transfer_pct=70;
    C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3); C(page[0]==1);
    q.objective=HOOF_LAB; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3); C(page[0]==2);
    q.sort=HOOF_YOUNGEST; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3); C(page[0]==2 && page[1]==0 && page[2]==1);
    q.filter=HOOF_ONLY_DESCENDANTS; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==1 && page[0]==0);
    q.filter=HOOF_ONLY_HOUSEHOLD; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==1 && page[0]==2);
    q.filter=HOOF_ONLY_CITIZENS; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==1 && page[0]==1);
    q.filter=HOOF_ALL; q.sort=HOOF_FAMILY; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3 && page[0]==0 && page[1]==2);
    q.sort=HOOF_FIGHT; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3 && page[0]==1 && page[1]==0);
    q.sort=HOOF_SCIENCE; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3 && page[0]==2);
    q.sort=HOOF_HEALTH; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3 && page[0]==1 && page[1]==0);
    r[2].travel=100; q.sort=HOOF_TRAVEL; C(hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)==3 && page[0]==2);
    q.sort=HOOF_READY; C(!hoof_rank_page(r,5,&legacy,q,3,page,16)); C(!hoof_rank_page(r,5,&legacy,q,5,page,16));
    C(!hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,17)); C(!hoof_rank_page(NULL,5,&legacy,q,HOOF_NO_CURSOR,page,16));
    q.sort=HOOF_SORTS; C(!hoof_rank_page(r,5,&legacy,q,HOOF_NO_CURSOR,page,16)); q.sort=HOOF_READY;
    r[0].skills[0]=101; C(hoof_readiness(&r[0],&legacy,HOOF_DEFENSE)==-1); r[0].skills[0]=25;
    C(hoof_readiness(&r[0],&legacy,HOOF_OBJECTIVES)==-1);
    for(i=0;i<1000;i++) r[i]=person((uint32_t)(1000-i),HOOF_CITIZEN,40,50,50);
    memcpy(snap,r,sizeof r); cursor=HOOF_NO_CURSOR;
    while((n=hoof_rank_page(r,1000,&legacy,q,cursor,page,16))!=0){
        for(i=0;i<n;i++){ C(page[i]<1000); C(!seen[page[i]]); seen[page[i]]=1; C(r[page[i]].id==seen_count+1); ++seen_count; }
        cursor=page[n-1]; if(seen_count>1000) break;
    }
    C(seen_count==1000); C(!memcmp(snap,r,sizeof r));
    printf("Hoof successor roster: %u checks, %u failures\n",checks,fails);
    return fails!=0;
}
