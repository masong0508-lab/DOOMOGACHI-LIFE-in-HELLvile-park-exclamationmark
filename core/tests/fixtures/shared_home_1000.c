/* Make migration fixtures with the normal 1000-resident native core.
 * Usage: shared-home-fixture OUTPUT [without-homes|large-family]
 * without-homes removes only the four shared-home bits; large-family
 * adds a child's family graph around one shared pair.
 * Shared-pair IDs are outside the GBA's default/must resident sets. */
#include <stdio.h>
#include <string.h>
#include "native.h"
#include "doomo/family.h"
#include "doomo/res_live.h"

int main(int argc,char **argv)
{
    static uint8_t image[DOOMO_SAVE_SLOT1_MAX];
    static const int pairs[][2]={{304,305},{307,807},{308,309},{313,314}};
    static const int ids[]={304,305,306,307,807,308,309,310,312,313,314,808};
    NatOptions o={0};
    uint32_t n;
    FILE *f;
    int a,b,i;
    if(argc<2||argc>3||DOOMO_RES_SLOTS) return 2;
    o.w=240; o.h=160; o.seed=1; o.quiet=1; o.save_dir="/tmp";
    nat_init(&o); doomo_init();
    town_new(TOWN_FREEPLAY,777,TOWN_POP_PREMADE);
    sim_init();
    doomo_town.edge_count=0;
    for(i=0;i<DOOMO_MAX_RESIDENTS;i++) town_res(i)->level=0;
    for(i=0;i<(int)DOOMO_COUNTOF(ids);i++) {
        DoomoResident *r=town_res(ids[i]);
        if(res_live_default(ids[i])||res_live_must(ids[i])) return 3;
        r->status=RES_ALIVE; r->flags &= (uint8_t)~(RF_CUSTOM|RF_FAVORITE|RF_PLAYER);
        resident_set_stage(r,LIFE_ADULT);
        doomo_snprintf(r->name,sizeof r->name,"Home %d",ids[i]);
    }
    town_res(304)->level=90;
    town_res(307)->level=95;
    town_res(308)->level=90;
    town_res(310)->level=town_res(312)->level=85;
    for(i=0;i<(int)DOOMO_COUNTOF(pairs);i++) {
        DoomoEdge *e;
        rel_adjust(pairs[i][0],pairs[i][1],80);
        e=rel_find(pairs[i][0],pairs[i][1]);
        e->kind|=REL_SHARED_HOME;
    }
    rel_find(304,305)->kind|=REL_CRUSH_AB;
    rel_adjust(308,309,-80);       /* a home survives a faded casual bond */
    /* Advice belongs to an ordinary retained edge. Make this bond stronger
     * than the filler so the 2048->1024 edge budget does not discard it. */
    rel_adjust(310,312,100);
    rel_find(310,312)->kind|=REL_HOME_WAIT;
    if(argc==3&&!strcmp(argv[2],"large-family")) {
        /* A real shared pair can also belong to the larger relationship
         * graph around a child. That graph is too large to move as one,
         * but the shared home must still survive the smaller-port cut. */
        resident_set_stage(town_res(306),LIFE_CHILD);
        rel_set_kind(304,306,REL_FAMILY);
        for(i=0;i<16;i++) rel_set_kind(i,306,REL_FAMILY);
    }
    for(a=0;a<DOOMO_MAX_RESIDENTS&&doomo_town.edge_count<DOOMO_MAX_EDGES;a++) {
        if(!res_live_default(a)) continue;
        for(b=a+1;b<DOOMO_MAX_RESIDENTS&&doomo_town.edge_count<DOOMO_MAX_EDGES;b++) {
            if(res_live_default(b)) rel_adjust(a,b,80);
        }
    }
    if(doomo_town.edge_count!=DOOMO_MAX_EDGES) return 4;
    if(argc==3&&!strcmp(argv[2],"without-homes")) for(i=0;i<doomo_town.edge_count;i++)
        doomo_town.edges[i].kind&=(uint8_t)~REL_SHARED_HOME;
    n=save_serialize(image,sizeof image);
    if(!n) return 5;
    f=fopen(argv[1],"wb");
    if(!f||fwrite(image,1,n,f)!=n) return 6;
    fclose(f);
    printf("%s: %u bytes; 1000 residents, 2048 edges\n",argv[1],(unsigned)n);
    return 0;
}
