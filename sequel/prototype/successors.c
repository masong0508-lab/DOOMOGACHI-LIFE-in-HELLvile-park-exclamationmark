#include "successors.h"

static int candidate_valid(const HoofCandidate *c)
{
    unsigned i;
    if (!c || c->id == UINT32_MAX || c->eligible > 1 || c->relation > HOOF_CITIZEN ||
        c->transfer_pct > 80 || c->health > 100 || c->energy > 100 ||
        c->resilience > 100 || c->travel > 100) return 0;
    for (i=0;i<HOOF_SKILLS;i++) if (c->skills[i]>100) return 0;
    return 1;
}
int hoof_preview(const HoofCandidate *c, const HoofLegacy *legacy, uint8_t out[HOOF_SKILLS])
{
    unsigned i;
    if (!candidate_valid(c) || !out) return 0;
    if (legacy) for (i=0;i<HOOF_SKILLS;i++) if (legacy->skills[i]>100) return 0;
    for (i=0;i<HOOF_SKILLS;i++) {
        unsigned inherited=legacy ? (unsigned)legacy->skills[i]*c->transfer_pct/100u : 0;
        out[i]=(uint8_t)(inherited>c->skills[i]?inherited:c->skills[i]);
    }
    return 1;
}
static int readiness(const HoofCandidate *c, const uint8_t p[HOOF_SKILLS], unsigned objective)
{
    switch (objective) {
    case HOOF_DEFENSE: return (4*p[HOOF_COMBAT]+p[HOOF_ENGINEERING]+2*c->health+c->energy+2*c->resilience)/10;
    case HOOF_LAB: return (5*p[HOOF_RESEARCH]+2*p[HOOF_ENGINEERING]+c->health+c->energy+p[HOOF_SOCIAL])/10;
    case HOOF_EXPEDITION: return (2*p[HOOF_COMBAT]+2*p[HOOF_ENGINEERING]+p[HOOF_RESEARCH]+2*c->health+c->energy+2*c->travel)/10;
    default: return -1;
    }
}
int hoof_readiness(const HoofCandidate *c, const HoofLegacy *legacy, unsigned objective)
{
    uint8_t p[HOOF_SKILLS];
    if (!hoof_preview(c,legacy,p) || !c->eligible || !c->health) return -1;
    return readiness(c,p,objective);
}
static int score(const HoofCandidate *c,const HoofLegacy *legacy,HoofQuery q)
{
    uint8_t p[HOOF_SKILLS];
    if (!hoof_preview(c,legacy,p) || !c->eligible || !c->health ||
        (q.filter!=HOOF_ALL && q.filter!=(unsigned)c->relation+1u)) return -1;
    switch (q.sort) {
    case HOOF_READY: return readiness(c,p,q.objective);
    case HOOF_FIGHT: return p[HOOF_COMBAT];
    case HOOF_SCIENCE: return p[HOOF_RESEARCH];
    case HOOF_HEALTH: return c->health;
    case HOOF_YOUNGEST: return (int)(UINT16_MAX-c->age);
    case HOOF_FAMILY: return HOOF_CITIZEN-c->relation;
    case HOOF_TRAVEL: return c->travel;
    default: return -1;
    }
}
static int ahead(int a,uint32_t aid,int b,uint32_t bid)
{
    return a>b || (a==b && aid<bid);
}
size_t hoof_rank_page(const HoofCandidate *roster, size_t count, const HoofLegacy *legacy,
                      HoofQuery q, size_t after, size_t *out, size_t cap)
{
    size_t n=0,i,j,k;
    int scores[HOOF_PAGE_MAX], cutoff=-1;
    uint32_t cutoff_id=0;
    if (!roster || !out || !cap || cap>HOOF_PAGE_MAX || q.objective>=HOOF_OBJECTIVES ||
        q.sort>=HOOF_SORTS || q.filter>=HOOF_FILTERS) return 0;
    if (after!=HOOF_NO_CURSOR) {
        if (after>=count || (cutoff=score(&roster[after],legacy,q))<0) return 0;
        cutoff_id=roster[after].id;
    }
    for(i=0;i<count;i++) {
        int s=score(&roster[i],legacy,q);
        if(s<0 || (after!=HOOF_NO_CURSOR && !ahead(cutoff,cutoff_id,s,roster[i].id))) continue;
        for(j=0;j<n;j++) if(ahead(s,roster[i].id,scores[j],roster[out[j]].id)) break;
        if(j==cap) continue;
        if(n<cap) n++;
        for(k=n-1;k>j;k--) { out[k]=out[k-1]; scores[k]=scores[k-1]; }
        out[j]=i; scores[j]=s;
    }
    return n;
}
