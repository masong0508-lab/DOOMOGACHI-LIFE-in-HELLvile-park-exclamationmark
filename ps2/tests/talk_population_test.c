/* Link the REAL shared Talk memory/save implementation, stub only other subsystems. */
#include <stdio.h>
#include "doomo/doomo.h"
#include "doomo/talk.h"
#include "doomo/talk_traits.h"
#include "doomo/family.h"
#include "doomo/save_ext.h"

DoomoTown doomo_town;
static FamilyMember member;
static uint8_t wire[PS2_TMW_MAX_BYTES];
static unsigned checks;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
DoomoResident *town_res(int id) {
    if(id==DOOMO_PLAYER_ID) return &doomo_town.player;
    return id>=0 && id<DOOMO_MAX_RESIDENTS ? &doomo_town.res[id] : NULL;
}
const FamilyMember *family_find(int id) {
    return id>=FAMILY_POOL_FIRST && id<=FAMILY_POOL_LAST ? &member : NULL;
}
void talk_trait_reset(void) {}
void talk_trait_forget(int id) { (void)id; }
void talk_quest_reset(void) {}
void talk_outcome_reset(void) {}
uint32_t talk_trait_save_size(void) { return 0; }
uint32_t talk_trait_save_write(uint8_t *p,uint32_t n) { (void)p;(void)n;return 0; }
int talk_trait_save_read(const uint8_t *p,uint32_t n) { (void)p;return n==0; }
uint32_t talk_outcome_meet_save(uint8_t *p) { (void)p;return 0; }
int talk_outcome_meet_load(const uint8_t *p) { (void)p;return 1; }
int main(void) {
    int i;
    uint32_t n;
    const DoomoSaveExt *ext=doomo_save_ext_talk;
    doomo_town.player.status=RES_ALIVE;
    for(i=0;i<DOOMO_MAX_RESIDENTS;i++) doomo_town.res[i].status=RES_ALIVE;
    ext->reset();
    CHECK(talk_mem_capacity()==1021);
    for(i=0;i<TALK_MEM_MAX;i++) {
        doomo_town.day=3360000u+(unsigned)i;
        talk_mem_note_topic(i,10);
        talk_mem_note_topic(i,(uint16_t)(i+100));
        talk_mem_know_like(i,0);
        talk_mem_note_shared(i,TALK_SHARED_PLAYED);
    }
    CHECK(talk_mem_count()==TALK_MEM_MAX);
    for(i=0;i<TALK_MEM_MAX;i++) {
        const TalkMem *m=talk_mem_find(i);
        CHECK(m && m->id==i && m->day==3360000u+(unsigned)i && m->topic_a==i+100 &&
              m->topic_b==10 && (m->likes_known&TALK_SHARED_PLAYED));
    }
    CHECK(talk_mem_at(0)->id==TALK_MEM_MAX-1);
    CHECK(talk_mem_touch(0) && talk_mem_at(0)->id==0);
    talk_mem_forget(777);
    CHECK(!talk_mem_find(777) && talk_mem_count()==TALK_MEM_MAX-1);
    CHECK(talk_mem_touch(777) && talk_mem_at(0)->id==777);
    CHECK(talk_mem_count()==TALK_MEM_MAX);
    talk_mem_set_flags(12,TMF_REFUSED_TODAY);
    CHECK(talk_mem_refused_today(12));
    n=ext->write(wire,sizeof wire);
    CHECK(n==TALK_MEM_HDR+TALK_MEM_MAX*TALK_MEM_ENTRY && wire[0]==PS2_TMW_VERSION);
    ext->reset();
    CHECK(!talk_mem_count());
    CHECK(ext->read(wire,n,1) && talk_mem_count()==TALK_MEM_MAX);
    CHECK(talk_mem_find(1020)->topic_a==1120 && talk_mem_find(1020)->day==3361020u);
    CHECK(talk_mem_find(0)->topic_a==100 && talk_mem_find(777)->topic_a==0);
    CHECK(talk_mem_refused_today(12));
    doomo_town.day+=65536u;
    CHECK(!talk_mem_refused_today(12));
    CHECK(talk_mem_find(1020)->day==3361020u);
    CHECK(!ext->read(wire,n-1,1) && !talk_mem_count());
    /* Exact legacy v3 record; preserve 16-bit day and factual topics. */
    memset(wire,0,16); wire[0]=3; wire[1]=1;
    tmw_put16(wire+2,90); tmw_put16(wire+4,20); tmw_put16(wire+6,89);
    tmw_put16(wire+8,123); tmw_put16(wire+10,124);
    CHECK(ext->read(wire,16,1) && talk_mem_count()==1);
    CHECK(talk_mem_find(20)->day==89 && talk_mem_find(20)->topic_a==123);
    CHECK(talk_mem_touch(1020) && talk_mem_count()==2);
    printf("PS2 actual Talk memory: %u checks, 0 failures; all IDs, legacy import, long dates and index maintenance\n",checks);
    return 0;
}
