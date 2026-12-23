#include "slice.h"
#include "home_day.h"
#include "test_slice_legacy.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    if (failures <= 20) fprintf(stderr, "line %d: %s\n", __LINE__, #e); } } while (0)

static void opening(void)
{
    HoofSlice s = {0};
    hoof_slice_new(&s);
    CHECK(hoof_slice_valid(&s));
    CHECK(s.world.home.materials == 20 && s.world.home.food == 6 && s.world.home.funds == 60);
    CHECK(s.world.campaign.research.stock == 0 && s.world.generation == 0);
    CHECK(s.x == 224 && s.y == 864 && hoof_slice_near(&s) == HOOF_PLACE_HOME);
    CHECK(hoof_slice_act(&s, HOOF_ACT_KIT, 1));
    CHECK(s.flags == 1 && s.world.home.materials == 6 && s.world.campaign.research.stock == 14);
    HoofHomeScene scene={0};
    CHECK(!hoof_home_scene_begin(&scene,&s));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_SUPPER,s.world.campaign.serial+1u));
}

static void reject_action(HoofSlice *s, HoofSliceAction action, uint32_t event)
{
    unsigned char before[sizeof *s];
    memcpy(before, s, sizeof before);
    CHECK(!hoof_slice_act(s, action, event));
    CHECK(!memcmp(s, before, sizeof before));
}

static void reject_move(HoofSlice *s, int dx, int dy)
{
    unsigned char before[sizeof *s];
    memcpy(before, s, sizeof before);
    CHECK(!hoof_slice_move(s, dx, dy));
    CHECK(!memcmp(s, before, sizeof before));
}

static void act(HoofSlice *s, HoofSliceAction action)
{
    uint32_t event = s->world.campaign.serial + 1;
    uint32_t generation = s->world.generation;
    CHECK(hoof_slice_act(s, action, event));
    CHECK(s->world.campaign.serial == event && s->world.generation == generation);
    CHECK(hoof_slice_valid(s));
}

/* Walk the real east road and field paths via public cardinal movement. */
static void walk(HoofSlice *s, int x, int y)
{
    if (x != s->x && y != s->y) { CHECK(0); return; }
    while (x != s->x || y != s->y) {
        int dx = x - s->x, dy = y - s->y;
        if (dx > 4) dx = 4;
        if (dx < -4) dx = -4;
        if (dy > 4) dy = 4;
        if (dy < -4) dy = -4;
        if (!hoof_slice_move(s, dx, dy)) { CHECK(0); return; }
    }
    CHECK(hoof_slice_valid(s));
}

static void progress(const HoofSlice *s, unsigned flags, unsigned survey, unsigned archive, unsigned stock)
{
    const HoofResearch *r = &s->world.campaign.research;
    unsigned i;
    CHECK(s->flags == flags);
    CHECK(r->work[HOOF_SURVEY] == survey && r->work[HOOF_ARCHIVE] == archive && r->stock == stock);
    for (i = HOOF_IMAGING; i < HOOF_PROJECTS; ++i) CHECK(r->work[i] == 0);
    CHECK(s->world.campaign.life.left == 100 && hoof_visible(&s->world.campaign.life) == -1);
}

static void restart(HoofSlice *s, uint8_t wire[HOOF_SLICE_WIRE])
{
    HoofSlice fresh = {0}, before;
    uint8_t again[HOOF_SLICE_WIRE], inner[432];
    uint32_t generation = s->world.generation + 1;
    memcpy(&before, s, sizeof before);
    CHECK(hoof_slice_encode(s, generation, wire, HOOF_SLICE_WIRE));
    CHECK(!memcmp(s, &before, sizeof before));
    before.world.generation = generation;
    CHECK(hoof_world_encode(&before.world, before.people, 2, inner, sizeof inner));
    CHECK(!memcmp(wire, "HFS1", 4) && !memcmp(wire + 4, inner, sizeof inner));
    CHECK(hoof_slice_decode(&fresh, wire, HOOF_SLICE_WIRE));
    CHECK(hoof_slice_encode(&fresh, generation, again, sizeof again) && !memcmp(again, wire, sizeof again));
    CHECK(fresh.world.generation == generation && fresh.world.campaign.serial == s->world.campaign.serial);
    CHECK(fresh.site == s->site && fresh.collector == s->collector && fresh.custodian == s->custodian);
    CHECK(fresh.x == s->x && fresh.y == s->y && fresh.flags == s->flags && fresh.analyst == s->analyst);
    *s = fresh;
}

static void tamper_id(const uint8_t *wire, unsigned offset, uint32_t id);
static void drum_wire(const HoofSlice *old, const uint8_t *old_wire);
static void checksum(uint8_t *wire);
static void reject_decode(const uint8_t *wire, size_t size);
static void reject_relief(HoofSlice *s, uint32_t event)
{
    unsigned char before[sizeof *s];
    memcpy(before, s, sizeof before);
    CHECK(!hoof_slice_relief_act(s,event));
    CHECK(!memcmp(s,before,sizeof before));
}

static void relief_journey(HoofSlice *s, uint8_t wire[HOOF_SLICE_WIRE])
{
    uint32_t event, funds;
    uint8_t bad[HOOF_SLICE_WIRE];
    reject_relief(s,UINT32_MAX); /* still at south peg */
    walk(s,1184,416); walk(s,1184,864); walk(s,1248,864);
    CHECK(hoof_slice_relief_here(s));
    CHECK(!strcmp(hoof_slice_relief_bearing(s),"HERE"));
    reject_relief(s,s->world.campaign.serial);
    event=s->world.campaign.serial+1;
    CHECK(hoof_slice_relief_act(s,event) && s->relief.stage==HOOF_RELIEF_ACCEPTED);
    CHECK(s->world.campaign.serial==event && hoof_slice_valid(s));
    reject_relief(s,UINT32_MAX);
    restart(s,wire);
    CHECK(!memcmp(wire+460,"HFX5",4) && wire[489]==1 && !wire[490] && !wire[491]);
    walk(s,224,864);
    CHECK(hoof_slice_relief_here(s));
    /* A different family member may take the delivery. */
    act(s,HOOF_ACT_SWITCH);
    CHECK(hoof_slice_relief_act(s,s->world.campaign.serial+1));
    CHECK(s->relief.stage==HOOF_RELIEF_CARRYING && s->relief.courier==s->world.campaign.life.actor+1);
    reject_action(s,HOOF_ACT_SWITCH,UINT32_MAX);
    reject_relief(s,UINT32_MAX);
    restart(s,wire);
    CHECK(wire[489]==2 && wire[490]==s->relief.courier);
    memcpy(bad,wire,sizeof bad); bad[490]=0; checksum(bad); reject_decode(bad,sizeof bad);
    walk(s,HOOF_BANDSTAND_X,864);
    CHECK(hoof_slice_relief_here(s));
    CHECK(hoof_slice_relief_act(s,s->world.campaign.serial+1) && s->relief.stage==HOOF_RELIEF_DELIVERED);
    reject_relief(s,UINT32_MAX);
    restart(s,wire);
    walk(s,224,864); act(s,HOOF_ACT_SWITCH); walk(s,1248,864);
    funds=s->world.home.funds;
    HoofSlice capped=*s;
    capped.world.home.funds=HOOF_HOME_FUNDS_MAX-1;
    CHECK(hoof_slice_relief_act(&capped,capped.world.campaign.serial+1));
    CHECK(capped.world.home.funds==HOOF_HOME_FUNDS_MAX && hoof_slice_valid(&capped));
    CHECK(hoof_slice_relief_act(s,s->world.campaign.serial+1));
    CHECK(s->relief.stage==HOOF_RELIEF_FILED && s->relief.filer==s->world.campaign.life.actor+1);
    CHECK(s->relief.filer!=s->relief.courier);
    CHECK(s->world.home.funds==funds+HOOF_RELIEF_REWARD);
    reject_relief(s,UINT32_MAX);
    progress(s,255,60,80,0);
    restart(s,wire);
    CHECK(!memcmp(wire+460,"HFX5",4) && wire[489]==4 && wire[490]==s->relief.courier && wire[491]==s->relief.filer);
    CHECK(s->world.home.funds==funds+HOOF_RELIEF_REWARD);
    memcpy(bad,wire,sizeof bad); bad[489]=5; checksum(bad); reject_decode(bad,sizeof bad);
    memcpy(bad,wire,sizeof bad); bad[488]=0; checksum(bad); reject_decode(bad,sizeof bad);
    memcpy(bad,wire,sizeof bad); bad[491]=0; checksum(bad); reject_decode(bad,sizeof bad);
    reject_relief(s,UINT32_MAX);
}

static void plate_wire_checks(HoofSlice s)
{
    uint8_t wire[HOOF_SLICE_WIRE], bad[HOOF_SLICE_WIRE];
    CHECK(!hoof_case_act(&s,HOOF_CASE_BORROW,0,s.world.campaign.serial));
    CHECK(hoof_case_act(&s,HOOF_CASE_BORROW,0,s.world.campaign.serial+1));
    restart(&s,wire);
    CHECK(!memcmp(wire+460,"HFX6",4) && wire[492] == HOOF_PLATES_OPEN);
    for (unsigned i=493;i<508;++i) CHECK(wire[i] == 0);
    /* Checksummed but impossible records must not be committed. */
    const unsigned invalid[] = {492,493,495,497,498,499};
    for (unsigned i=0; i<sizeof invalid/sizeof invalid[0]; ++i) {
        memcpy(bad,wire,sizeof bad);
        bad[invalid[i]] = invalid[i] == 492 ? 0 : 1;
        checksum(bad);
        reject_decode(bad,sizeof bad);
    }
    memcpy(bad,wire,sizeof bad);
    bad[503] = 1;
    checksum(bad);
    CHECK(hoof_slice_read_record(&s,bad,sizeof bad) == HOOF_RECORD_UNKNOWN);
    memcpy(bad+460,"HFX8",4); /* An HFX7 stage under a bell tag. */
    checksum(bad);
    reject_decode(bad,sizeof bad);
    memcpy(bad+460,"HFX7",4);
    bad[503] = HOOF_BELL_WAITING;
    checksum(bad);
    reject_decode(bad,sizeof bad);
    memcpy(bad+460,"HFX8",4);
    bad[503] = HOOF_BELL_CLEAR+1;
    checksum(bad);
    CHECK(hoof_slice_read_record(&s,bad,sizeof bad) == HOOF_RECORD_UNKNOWN);
    memcpy(bad+460,"HFX9",4);
    checksum(bad);
    CHECK(hoof_slice_read_record(&s,bad,sizeof bad) == HOOF_RECORD_UNKNOWN);
}

static unsigned capped_need(unsigned value,unsigned add)
{
    return value+add>100u?100u:value+add;
}

static void home_day_journey(HoofSlice *s,uint8_t wire[HOOF_SLICE_WIRE])
{
    HoofHomeScene scene={0};
    HoofSlice before,after;
    unsigned gifts=0;
    walk(s,224,864);
    before=*s;
    CHECK(hoof_home_scene_begin(&scene,s));
    CHECK(hoof_home_scene_commit(&scene,s)==HOOF_HOME_SCENE_SUPPER);
    CHECK(s->world.home.day==before.world.home.day+1u);
    CHECK(s->world.campaign.serial==before.world.campaign.serial+1u);
    CHECK(s->world.home.funds==before.world.home.funds);
    CHECK(s->world.home.food==before.world.home.food-2u+2u*(unsigned)hoof_slice_kitchen_return(s));
    for(unsigned i=0;i<HOOF_SLICE_PEOPLE;i++) {
        const HoofHomeMember *m=&s->world.home.members[i],*old=&before.world.home.members[i];
        CHECK(m->action==HOOF_HOME_SOCIAL && m->peer==1u-i);
        CHECK(m->hunger==capped_need(old->hunger-12u,35));
        CHECK(m->social==capped_need(old->social-8u,25));
        CHECK(m->energy==old->energy-14u);
    }
    after=*s;
    CHECK(hoof_home_scene_commit(&scene,s)==HOOF_HOME_SCENE_NONE);
    CHECK(!memcmp(&after,s,sizeof after));
    HoofHome saved_home=s->world.home;
    restart(s,wire);
    CHECK(!memcmp(&saved_home,&s->world.home,sizeof saved_home));
    CHECK(!memcmp(wire+460,"HFX5",4));
    for(unsigned i=492;i<508;i++) CHECK(wire[i]==0);
    reject_action(s,HOOF_ACT_SUPPER,s->world.campaign.serial);

    /* A cancelled plan and an old confirmation cannot spend another day. */
    CHECK(hoof_home_scene_begin(&scene,s));
    hoof_home_scene_pick(&scene,-1);
    before=*s;
    CHECK(hoof_home_scene_commit(&scene,s)==HOOF_HOME_SCENE_CANCEL);
    CHECK(!memcmp(&before,s,sizeof before));
    CHECK(hoof_home_scene_begin(&scene,s));
    hoof_home_scene_leave(&scene);
    CHECK(!memcmp(&before,s,sizeof before));
    CHECK(hoof_home_scene_commit(&scene,s)==HOOF_HOME_SCENE_NONE);
    CHECK(hoof_home_scene_begin(&scene,s));
    act(s,HOOF_ACT_REST);                /* ordinary R Rest remains usable */
    before=*s;
    CHECK(hoof_home_scene_commit(&scene,s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&before,s,sizeof before));

    /* Refusal is atomic: neither food, clock nor either person's needs
     * changes when the cupboard is empty or somebody needs rest. */
    for(unsigned refusal=0;refusal<3;refusal++) {
        HoofSlice no=*s;
        no.world.home.food=refusal==0?1:6;
        no.world.home.members[0].energy=refusal==1?49:85;
        no.world.home.members[1].energy=85;
        no.world.home.members[0].health=refusal==2?34:85;
        before=no;
        CHECK(hoof_home_scene_begin(&scene,&no));
        CHECK(hoof_home_scene_commit(&scene,&no)==HOOF_HOME_SCENE_NEEDS);
        CHECK(!memcmp(&before,&no,sizeof no));
    }
    /* Compare actual routine days with the unchanged household simulator:
     * the only extra resource is a bounded, stable kitchen return. */
    for(unsigned day=0;day<32;day++) {
        HoofHome routine=s->world.home;
        HoofCampaign campaign=s->world.campaign;
        CHECK(hoof_home_day(&routine,&campaign,routine.day+1u,HOOF_PROJECTS));
        CHECK(hoof_home_scene_begin(&scene,s));
        hoof_home_scene_pick(&scene,1);
        CHECK(hoof_home_scene_commit(&scene,s)==HOOF_HOME_SCENE_ROUTINE);
        unsigned portions=hoof_slice_kitchen_return(s)?2u:0u;
        unsigned expected=routine.food+portions;
        if(expected>HOOF_HOME_FOOD_MAX) expected=HOOF_HOME_FOOD_MAX;
        CHECK(s->world.home.food==expected);
        CHECK(!memcmp(s->world.home.members,routine.members,sizeof routine.members));
        CHECK(s->world.home.funds==routine.funds);
        gifts+=portions!=0;
        saved_home=s->world.home;
        restart(s,wire);
        CHECK(!memcmp(&saved_home,&s->world.home,sizeof saved_home));
        CHECK(hoof_slice_kitchen_return(s)==(portions!=0));
        reject_action(s,HOOF_ACT_REST,s->world.campaign.serial);
    }
    CHECK(gifts>0 && gifts<32);
}

static void journey(int switch_after_delivery)
{
    HoofSlice s;
    uint8_t wire[HOOF_SLICE_WIRE];
    hoof_slice_new(&s);
    progress(&s, 0, 0, 0, 0);
    CHECK(s.site == HOOF_NONE && s.collector == HOOF_NONE && s.custodian == HOOF_NONE && s.analyst == HOOF_NONE);
    reject_action(&s, HOOF_ACT_DELIVER, 4);
    reject_action(&s, HOOF_ACT_KIT, 0);
    act(&s, HOOF_ACT_KIT);
    reject_action(&s, HOOF_ACT_KIT, 2);
    act(&s, HOOF_ACT_REST);
    CHECK(s.world.home.day == 1 && s.world.home.funds > 60 && s.world.home.materials == 6);
    progress(&s, 1, 0, 0, 14);
    walk(&s,1056,864);
    CHECK(!(s.world.home.members[0].flags & HOOF_HOME_PRESENT));
    CHECK(s.world.home.members[1].flags & HOOF_HOME_PRESENT);
    reject_action(&s, HOOF_ACT_REST, 250);
    walk(&s,1056,352);
    CHECK(hoof_slice_near(&s) == HOOF_PLACE_EDGE);
    if (switch_after_delivery) {
        walk(&s,1184,352);
        act(&s, HOOF_ACT_SOIL);
        progress(&s, 5, 20, 0, 12);
        walk(&s,1056,352);
        act(&s, HOOF_ACT_EDGE);
    } else {
        act(&s, HOOF_ACT_EDGE);
        progress(&s, 3, 20, 0, 12);
        reject_action(&s, HOOF_ACT_EDGE, 250);
        walk(&s,1056,416);
        walk(&s,1120,416);
        reject_action(&s, HOOF_ACT_COLLECT, 250);
        walk(&s,1184,416);
        walk(&s,1184,352);
        act(&s, HOOF_ACT_SOIL);
    }
    progress(&s, 7, 40, 0, 10);
    walk(&s,s.x,416);
    walk(&s,1120,416);
    CHECK(hoof_slice_near(&s) == HOOF_PLACE_SAMPLE);
    act(&s, HOOF_ACT_COLLECT);
    progress(&s, 15, 60, 0, 8);
    CHECK(s.site == HOOF_PLACE_SAMPLE && s.collector == 0 && s.custodian == 0 && s.analyst == HOOF_NONE);
    restart(&s, wire);
    tamper_id(wire, 444, HOOF_PLACE_EDGE);
    tamper_id(wire, 448, 1);
    tamper_id(wire, 452, 1);
    tamper_id(wire, 456, 0);
    reject_action(&s, HOOF_ACT_COLLECT, 250);
    reject_action(&s, HOOF_ACT_WATCH, 250);
    walk(&s,1120,864);
    walk(&s,224,864);
    reject_action(&s, HOOF_ACT_SWITCH, 250);
    walk(&s,1248,864);
    reject_action(&s, HOOF_ACT_COMPARE, 250);
    CHECK(hoof_slice_near(&s) == HOOF_PLACE_LAB);
    act(&s, HOOF_ACT_DELIVER);
    progress(&s, 31, 60, 20, 6);
    CHECK(s.collector == 0 && s.custodian == HOOF_NONE && s.site == HOOF_PLACE_SAMPLE && s.analyst == HOOF_NONE);
    restart(&s, wire);
    tamper_id(wire, 452, 0);
    reject_action(&s, HOOF_ACT_DELIVER, 250);
    reject_action(&s, HOOF_ACT_SEAL, 250);
    if (switch_after_delivery) {
        reject_action(&s, HOOF_ACT_SWITCH, 250);
        walk(&s,224,864);
        act(&s, HOOF_ACT_SWITCH);
        CHECK(s.world.campaign.life.actor == 1);
        walk(&s,1248,864);
    }
    act(&s, HOOF_ACT_COMPARE);
    progress(&s, 63, 60, 40, 4);
    act(&s, HOOF_ACT_SEAL);
    progress(&s, 127, 60, 60, 2);
    act(&s, HOOF_ACT_REPORT);
    progress(&s, 255, 60, 80, 0);
    restart(&s, wire);
    tamper_id(wire, 456, HOOF_NONE);
    tamper_id(wire, 456, 2);
    CHECK(s.site == HOOF_PLACE_SAMPLE && s.collector == 0 && s.analyst == (unsigned)switch_after_delivery);
    reject_action(&s, HOOF_ACT_REPORT, UINT32_MAX);
    CHECK(!memcmp(wire + 460,"HFX1",4) && !s.watch_signature);
    drum_wire(&s, wire);
    reject_action(&s, HOOF_ACT_WATCH, UINT32_MAX);
    walk(&s,1184,864);
    walk(&s,1184,416);
    walk(&s,1120,416);
    CHECK(!strcmp(hoof_slice_bearing(&s, HOOF_ACT_WATCH), "HERE"));
    reject_action(&s, HOOF_ACT_WATCH, s.world.campaign.serial);
    act(&s, HOOF_ACT_WATCH);
    CHECK(s.watch_signature == 1u + switch_after_delivery);
    s.score.lyric[2] = HOOF_TRACING_PHRASE;
    progress(&s, 255, 60, 80, 0);
    restart(&s, wire);
    CHECK(!memcmp(wire + 460,"HFX2",4) && wire[467] == s.watch_signature);
    for (unsigned phrase = HOOF_TRACING_PHRASE + 1; phrase < HOOF_PHRASES; ++phrase) {
        s.score.lyric[2] = (uint8_t)phrase;
        restart(&s, wire);
        CHECK(s.score.lyric[2] == phrase && !memcmp(wire+460,"HFX4",4) && wire[488]==0);
        /* Builds before HFX4 wrote new lyric IDs under HFX2. Retain them. */
        HoofSlice legacy;
        uint8_t compat[HOOF_SLICE_WIRE];
        memcpy(compat,wire,sizeof compat);
        memcpy(compat+460,"HFX2",4);
        memset(compat+484,0,5);
        checksum(compat);
        CHECK(hoof_slice_decode(&legacy,compat,sizeof compat));
        CHECK(legacy.score.lyric[2]==phrase && !legacy.watch_confirmed);
    }
    s.score.lyric[2] = HOOF_TRACING_PHRASE;
    restart(&s, wire);
    drum_wire(&s, wire);
    reject_action(&s, HOOF_ACT_WATCH, UINT32_MAX);
    unsigned first = s.watch_signature;
    CHECK(hoof_slice_watch_signed_by(&s,first-1u));
    CHECK(!hoof_slice_watch_signed_by(&s,2u-first));
    walk(&s,1184,416);
    walk(&s,1184,864);
    walk(&s,224,864);
    act(&s,HOOF_ACT_SWITCH);
    reject_action(&s,HOOF_ACT_WATCH,UINT32_MAX);
    walk(&s,1184,864);
    walk(&s,1184,416);
    walk(&s,1120,416);
    reject_action(&s,HOOF_ACT_WATCH,s.world.campaign.serial);
    act(&s,HOOF_ACT_WATCH);
    CHECK(s.watch_signature==first && s.watch_confirmed==1);
    CHECK(hoof_slice_watch_signed_by(&s,0) && hoof_slice_watch_signed_by(&s,1));
    reject_action(&s,HOOF_ACT_WATCH,UINT32_MAX);
    progress(&s,255,60,80,0);
    restart(&s,wire);
    CHECK(!memcmp(wire+460,"HFX4",4) && wire[467]==first && wire[488]==1);
    CHECK(s.watch_confirmed==1 && s.watch_signature==first);
    uint8_t damaged[HOOF_SLICE_WIRE];
    memcpy(damaged,wire,sizeof damaged);
    damaged[488]=2; checksum(damaged); reject_decode(damaged,sizeof damaged);
    memcpy(damaged,wire,sizeof damaged);
    damaged[467]=0; checksum(damaged); reject_decode(damaged,sizeof damaged);
    relief_journey(&s,wire);
    plate_wire_checks(s);
    home_day_journey(&s,wire);
}

static void boundaries(void)
{
    HoofSlice s;
    uint32_t serial;
    hoof_slice_new(&s);
    act(&s, HOOF_ACT_SWITCH);
    CHECK(s.world.campaign.life.actor == 1);
    reject_action(&s, HOOF_ACT_SWITCH, s.world.campaign.serial);
    reject_action(&s, (HoofSliceAction)-1, 2);
    reject_action(&s, (HoofSliceAction)(HOOF_ACT_SHOP+1), 2);
    reject_move(&s,0,0); reject_move(&s,1,1); reject_move(&s,-5,0);
    reject_move(&s,INT_MIN,0); reject_move(&s,0,INT_MAX);
    serial = s.world.campaign.serial;
    walk(&s,264,864);
    CHECK(hoof_slice_near(&s) == HOOF_PLACE_HOME);
    walk(&s,265,864);
    CHECK(hoof_slice_near(&s) == HOOF_PLACE_NONE);
    walk(&s,288,864);
    CHECK(s.world.campaign.serial == serial);
    walk(&s,289,864);
    CHECK(s.world.campaign.serial == serial + 1 && !(s.world.home.members[1].flags & HOOF_HOME_PRESENT));
    walk(&s,288,864);
    CHECK(s.world.campaign.serial == serial + 2 && (s.world.home.members[1].flags & HOOF_HOME_PRESENT));
    s.world.campaign.serial = UINT32_MAX;
    reject_move(&s,1,0);
    walk(&s,224,864);
    reject_action(&s, HOOF_ACT_REST, 0);
    reject_action(&s, HOOF_ACT_KIT, UINT32_MAX);
    walk(&s,224,832);
    reject_move(&s,0,-1);
    CHECK(hoof_slice_tile(UINT_MAX,3) == '#' && hoof_slice_tile(2,HOOF_TOWN_H) == '#' && hoof_slice_tile(2,HOOF_SLICE_H-1) == '#');
    hoof_slice_new(&s);
    s.world.home.materials = 13;
    reject_action(&s, HOOF_ACT_KIT, 1);
    hoof_slice_new(&s);
    s.world.campaign.serial = s.world.campaign.research.event = 1;
    s.world.campaign.research.stock = HOOF_RESEARCH_STOCK;
    reject_action(&s, HOOF_ACT_KIT, 2);
    hoof_slice_new(&s);
    act(&s, HOOF_ACT_KIT);
    walk(&s,1056,864); walk(&s,1056,352);
    s.world.campaign.research.stock = 0;
    reject_action(&s, HOOF_ACT_EDGE, 250);
    CHECK(!hoof_slice_valid(NULL) && !hoof_slice_move(NULL,1,0));
    CHECK(hoof_slice_near(NULL) == HOOF_PLACE_NONE && !hoof_slice_act(NULL, HOOF_ACT_KIT, 1));
}
static void put32(uint8_t *p, uint32_t v)
{
    unsigned i;
    for (i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> (8*i));
}

static void checksum(uint8_t *wire)
{
    size_t i;
    unsigned bit;
    uint32_t crc = UINT32_MAX;
    for (i = 0; i < HOOF_SLICE_WIRE - 4; ++i) {
        crc ^= wire[i];
        for (bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? UINT32_C(0xedb88320) : 0);
    }
    put32(wire + HOOF_SLICE_WIRE - 4, ~crc);
}

static void reject_decode(const uint8_t *wire, size_t size)
{
    HoofSlice live, before;
    memset(&live, 0xa7, sizeof live);
    memcpy(&before, &live, sizeof live);
    CHECK(!hoof_slice_decode(&live, wire, size));
    CHECK(!memcmp(&live, &before, sizeof live));
}

static void drum_wire(const HoofSlice *old, const uint8_t *old_wire)
{
    /* Build the expected HFX3 bytes from an older score, independently
     * of the new encoder, and retain the old witness and lyric. */
    const uint8_t drums[4] = {0xe4, 0x00, 0xff, 0x99};
    const uint8_t padding[24] = {0};
    uint32_t generation = old->world.generation;
    HoofSlice s = *old;
    uint8_t wire[HOOF_SLICE_WIRE], encoded[HOOF_SLICE_WIRE];
    CHECK(!memcmp(old_wire + 484, padding, sizeof padding));
    for (unsigned line = 0; line < HOOF_LINES; ++line)
        CHECK(s.score.drums[line] == 0x99);
    memcpy(wire, old_wire, sizeof wire);
    memcpy(wire + 460, "HFX3", 4);
    memcpy(wire + 484, drums, sizeof drums);
    checksum(wire);
    CHECK(hoof_slice_read_record(&s, wire, sizeof wire) == HOOF_RECORD_VALID);
    CHECK(!memcmp(s.score.drums, drums, sizeof drums));
    CHECK(s.watch_signature == old->watch_signature);
    CHECK(hoof_score_drum(&s.score, 0, 0) == HOOF_DRUM_REST);
    CHECK(hoof_score_drum(&s.score, 0, 1) == HOOF_DRUM_KICK);
    CHECK(hoof_score_drum(&s.score, 0, 2) == HOOF_DRUM_SNARE);
    CHECK(hoof_score_drum(&s.score, 0, 3) == HOOF_DRUM_HAT);
    CHECK(hoof_slice_encode(&s, generation, encoded, sizeof encoded));
    CHECK(!memcmp(wire, encoded, sizeof wire));
    /* Reverting the last custom beat restores the exact HFX1/HFX2 record. */
    for (unsigned line = 0; line < HOOF_LINES; ++line)
        for (unsigned beat = 0; beat < HOOF_BEATS; ++beat)
            hoof_score_set_drum(&s.score, line, beat, beat & 1 ? HOOF_DRUM_SNARE : HOOF_DRUM_KICK);
    CHECK(hoof_slice_encode(&s, generation, encoded, sizeof encoded));
    CHECK(!memcmp(old_wire, encoded, sizeof encoded));
    /* Older tags reserve the would-be drum bytes. HFX3 reserves the tail. */
    encoded[484] = 1;
    checksum(encoded);
    CHECK(hoof_slice_read_record(&s, encoded, sizeof encoded) == HOOF_RECORD_UNKNOWN);
    wire[488] = 1;
    checksum(wire);
    CHECK(hoof_slice_read_record(&s, wire, sizeof wire) == HOOF_RECORD_UNKNOWN);
}

static void tamper_id(const uint8_t *wire, unsigned offset, uint32_t id)
{
    uint8_t bad[HOOF_SLICE_WIRE];
    memcpy(bad, wire, sizeof bad);
    put32(bad + offset, id);
    checksum(bad);
    reject_decode(bad, sizeof bad);
}

static void terrain(void)
{
    HoofSlice s;
    hoof_slice_new(&s);
    walk(&s, 480, 864);
    walk(&s, 480, 959);
    reject_move(&s, 0, 1); /* Pond at (7,15). */
    CHECK(hoof_slice_tile(7,15) == '~');
    s.x = 0; /* Invalid source cannot walk outside or back in from a wall. */
    reject_move(&s, -1, 0);
    s.x = 63;
    s.y = 864;
    reject_move(&s, 1, 0);
}

static void objective_bearings(void)
{
    static const struct { int dx, dy; const char *bearing; } cases[] = {
        {120, 4, "E"}, {-120, -4, "W"}, {4, 120, "S"}, {-4, -120, "N"},
        {100, 100, "SE"}, {-100, 100, "SW"}, {100, -100, "NE"}, {-100, -100, "NW"},
        {100, 41, "E"}, {100, 42, "SE"}, {41, -100, "N"}, {42, -100, "NE"},
        {24, -16, "HERE"}, {24, -17, "NE"}
    };
    HoofSlice s;
    int x, y;
    hoof_slice_new(&s);
    CHECK(hoof_slice_anchor(HOOF_PLACE_EDGE, &x, &y));
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        s.x = (uint16_t)(x - cases[i].dx);
        s.y = (uint16_t)(y - cases[i].dy);
        CHECK(!strcmp(hoof_slice_bearing(&s, HOOF_ACT_EDGE), cases[i].bearing));
    }
    CHECK(hoof_slice_anchor(HOOF_PLACE_LAB, &x, &y));
    s.x = (uint16_t)x;
    s.y = (uint16_t)y;
    for (int a = HOOF_ACT_DELIVER; a <= HOOF_ACT_REPORT; ++a)
        CHECK(!strcmp(hoof_slice_bearing(&s, (HoofSliceAction)a), "HERE"));
}

static void survey_approach(void)
{
    static const char markers[] = "HEOSL";
    HoofSlice s;
    int x = 0, y = 0, prev, p;
    hoof_slice_new(&s);
    for (p = HOOF_PLACE_HOME; p < HOOF_PLACE_NONE; ++p) {
        CHECK(hoof_slice_anchor((HoofSlicePlace)p, &x, &y));
        CHECK(hoof_slice_tile((unsigned)x / HOOF_SLICE_CELL,
                              (unsigned)y / HOOF_SLICE_CELL) == markers[p]);
        CHECK(hoof_slice_ground(x, y) == ((p == HOOF_PLACE_HOME || p == HOOF_PLACE_LAB) ? 0 : -32));
    }
    CHECK(!hoof_slice_anchor(HOOF_PLACE_NONE, &x, &y));
    CHECK(!hoof_slice_anchor(HOOF_PLACE_HOME, NULL, &y));
    CHECK(hoof_slice_ground(INT_MIN, INT_MAX) == 0);
    /* The gravel loop branches off the avenue and returns to the survey path. */
    walk(&s, 416, 864);
    walk(&s, 416, 544);
    for (x = 6; x < 16; ++x) CHECK(hoof_slice_tile((unsigned)x, 8) == ':');
    walk(&s, 1056, 544);
    prev = hoof_slice_ground(s.x, s.y);
    while (s.y > 352) {
        CHECK(hoof_slice_move(&s, 0, -4));
        y = hoof_slice_ground(s.x, s.y);
        CHECK(y <= prev && y >= prev - 1);
        prev = y;
    }
    CHECK(hoof_slice_near(&s) == HOOF_PLACE_EDGE && prev == -32);
    walk(&s, 1056, 864);
    walk(&s, 224, 864);
    CHECK(hoof_slice_valid(&s));
}

static void second_collector(void)
{
    HoofSlice s;
    hoof_slice_new(&s);
    act(&s, HOOF_ACT_SWITCH);
    act(&s, HOOF_ACT_KIT);
    walk(&s,1056,864); walk(&s,1056,352);
    act(&s, HOOF_ACT_EDGE);
    walk(&s,1184,352); act(&s, HOOF_ACT_SOIL);
    walk(&s,1184,416); walk(&s,1120,416);
    act(&s, HOOF_ACT_COLLECT);
    CHECK(s.collector == 1 && s.custodian == 1);
    walk(&s,1120,864); walk(&s,1248,864);
    act(&s, HOOF_ACT_DELIVER); act(&s, HOOF_ACT_COMPARE);
    CHECK(s.collector == 1 && s.analyst == 1);
    walk(&s,224,864); act(&s, HOOF_ACT_SWITCH); walk(&s,1248,864);
    act(&s, HOOF_ACT_SEAL); act(&s, HOOF_ACT_REPORT);
    CHECK(s.collector == 1 && s.analyst == 0 && s.custodian == HOOF_NONE);
}

static void evidence_credits(void)
{
    HoofSlice s;
    uint8_t wire[HOOF_SLICE_WIRE];
    hoof_slice_new(&s);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_KIT) == HOOF_NONE);
    CHECK(hoof_slice_missing(&s, HOOF_ACT_EDGE) == 1);
    CHECK(hoof_slice_missing(&s, HOOF_ACT_COLLECT) == 6);
    act(&s, HOOF_ACT_KIT);
    act(&s, HOOF_ACT_SWITCH);
    walk(&s, 1056, 864); walk(&s, 1056, 352);
    act(&s, HOOF_ACT_EDGE);
    reject_action(&s, HOOF_ACT_EDGE, 250);
    CHECK(hoof_slice_missing(&s, HOOF_ACT_COLLECT) == 4);
    walk(&s, 1056, 864); walk(&s, 224, 864); act(&s, HOOF_ACT_SWITCH);
    walk(&s, 1184, 864); walk(&s, 1184, 352); act(&s, HOOF_ACT_SOIL);
    walk(&s, 1184, 416); walk(&s, 1120, 416); act(&s, HOOF_ACT_COLLECT);
    restart(&s, wire);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_KIT) == 0);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_EDGE) == 1);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_SOIL) == 0);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_COLLECT) == 0);
    progress(&s, 15, 60, 0, 8);

    CHECK(hoof_slice_decode(&s, legacy_carried, sizeof legacy_carried));
    HoofScore initial;
    hoof_score_new(&initial);
    CHECK(!memcmp(&s.score, &initial, sizeof initial));
    CHECK(s.world.generation == 3 && s.custodian == 0 && s.site == HOOF_PLACE_SAMPLE);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_KIT) == HOOF_NONE);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_EDGE) == HOOF_NONE);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_SOIL) == HOOF_NONE);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_COLLECT) == 0);
    reject_action(&s, HOOF_ACT_COLLECT, 250);
    walk(&s, 1120, 864); walk(&s, 1248, 864); act(&s, HOOF_ACT_DELIVER);
    restart(&s, wire);
    progress(&s, 31, 60, 20, 6);
    CHECK(hoof_slice_credit(&s, HOOF_ACT_EDGE) == HOOF_NONE && s.custodian == HOOF_NONE);
}

static void wardrobe_records(void)
{
    HoofSlice s, read;
    uint8_t wire[HOOF_SLICE_WIRE], copy[HOOF_SLICE_WIRE];
    hoof_slice_new(&s);
    for (unsigned a=0; a<64; ++a) for (unsigned b=0; b<64; ++b) {
        s.wardrobe[0] = (uint8_t)a;
        s.wardrobe[1] = (uint8_t)b;
        CHECK(hoof_slice_encode(&s,19,wire,sizeof wire));
        CHECK(wire[441] == (a>=16 || b>=16 ? 'F' : (a || b ? 'W' : 0)));
        CHECK(wire[442]==a && wire[443]==b);
        CHECK(hoof_slice_decode(&read,wire,sizeof wire));
        CHECK(read.wardrobe[0]==a && read.wardrobe[1]==b);
        CHECK(hoof_slice_encode(&read,19,copy,sizeof copy) && !memcmp(copy,wire,sizeof wire));
    }
    s.wardrobe[1]=64;
    CHECK(!hoof_slice_encode(&s,19,copy,sizeof copy));
    wire[441]='W'; checksum(wire);
    CHECK(hoof_slice_read_record(&read,wire,sizeof wire)==HOOF_RECORD_UNKNOWN);
    wire[441]='F'; wire[442]=64; checksum(wire);
    CHECK(hoof_slice_read_record(&read,wire,sizeof wire)==HOOF_RECORD_UNKNOWN);
    wire[442]=1; wire[443]=15; checksum(wire);
    CHECK(hoof_slice_read_record(&read,wire,sizeof wire)==HOOF_RECORD_DAMAGED);
    wire[441]='W'; wire[442]=wire[443]=0; checksum(wire);
    CHECK(hoof_slice_read_record(&read,wire,sizeof wire)==HOOF_RECORD_DAMAGED);
}

static void malformed(void)
{
    HoofSlice s, bad;
    uint8_t wire[HOOF_SLICE_WIRE], edited[HOOF_SLICE_WIRE];
    unsigned i, bit, which;
    hoof_slice_new(&s);
    act(&s, HOOF_ACT_KIT);
    CHECK(hoof_slice_encode(&s, 19, wire, sizeof wire));
    for (i = 0; i < sizeof wire; ++i) {
        reject_decode(wire, i);
        for (bit = 0; bit < 8; ++bit) {
            wire[i] ^= (uint8_t)(1u << bit);
            reject_decode(wire, sizeof wire);
            wire[i] ^= (uint8_t)(1u << bit);
        }
    }
    reject_decode(wire, sizeof wire + 1);
    reject_decode(NULL, sizeof wire);
    CHECK(!hoof_slice_decode(NULL, wire, sizeof wire));
    /* Recompute the outer CRC to exercise the semantic checks themselves. */
    for (which = 0; which < 14; ++which) {
        memcpy(edited, wire, sizeof edited);
        bad = s;
        switch (which) {
        case 0: edited[436] = edited[437] = 0xff; break; /* Out of district */
        case 1: edited[436] = edited[437] = 0; break;    /* Wall */
        case 2: edited[440] |= 8; break;                 /* Premature collection */
        case 3: edited[440] |= 128; break;               /* Premature report */
        case 4: edited[441] = 1; break;
        case 5: edited[507] = 1; break;
        case 6: put32(edited + 444, HOOF_PLACE_SAMPLE); break;
        case 7: put32(edited + 448, 1000); break;
        case 8: put32(edited + 452, 0); break;
        case 9: put32(edited + 456, 0); break;
        case 10: bad.world.campaign.research.work[HOOF_SURVEY] = 20; break;
        case 11: bad.world.campaign.research.stock = 13; break;
        case 12: bad.world.home.members[0].flags &= (uint8_t)~HOOF_HOME_PRESENT; break;
        case 13: bad.world.home.members[1].flags &= (uint8_t)~HOOF_HOME_PRESENT; break;
        }
        if (which >= 10) {
            bad.world.generation = 19;
            CHECK(hoof_world_encode(&bad.world, bad.people, 2, edited + 4, 432));
            CHECK(!hoof_slice_valid(&bad));
        }
        checksum(edited);
        reject_decode(edited, sizeof edited);
    }
    /* The extension cannot credit an absent rubbing or a third resident. */
    memcpy(edited, wire, sizeof edited); edited[465] = 1; checksum(edited);
    reject_decode(edited, sizeof edited);
    memcpy(edited, wire, sizeof edited); edited[464] = 3; checksum(edited);
    reject_decode(edited, sizeof edited);
    /* A byline needs both a resident and a filed report. A new reader
     * also keeps the HFX1 padding reserved for older saves. */
    memcpy(edited, wire, sizeof edited);
    edited[467] = 1; checksum(edited);
    CHECK(hoof_slice_read_record(&bad,edited,sizeof edited) == HOOF_RECORD_UNKNOWN);
    memcpy(edited + 460, "HFX2", 4); checksum(edited);
    reject_decode(edited,sizeof edited);
    edited[467] = 0; checksum(edited); reject_decode(edited,sizeof edited);
    /* HFX3 has the same signed-tracing rules as HFX1/HFX2. */
    memcpy(edited + 460, "HFX3", 4);
    edited[484] = 0xe4;
    edited[467] = 1; checksum(edited); reject_decode(edited, sizeof edited);
    edited[467] = 3; checksum(edited); reject_decode(edited, sizeof edited);
    edited[467] = 0; edited[472] = HOOF_TRACING_PHRASE;
    checksum(edited); reject_decode(edited, sizeof edited);
    memcpy(edited, wire, sizeof edited); edited[472] = HOOF_TRACING_PHRASE; checksum(edited);
    reject_decode(edited,sizeof edited);
    bad = s; bad.score.lyric[0] = HOOF_TRACING_PHRASE;
    CHECK(!hoof_slice_valid(&bad) && !hoof_slice_encode(&bad,19,edited,sizeof edited));
    /* Check the encoded score independently from the stored signatures. */
    memcpy(edited, wire, sizeof edited); edited[468] = 7; checksum(edited);
    reject_decode(edited, sizeof edited);
    bad = s;
    bad.score.lyric[0] = HOOF_PHRASES;
    CHECK(!hoof_slice_valid(&bad));
    CHECK(!hoof_slice_encode(&bad, 19, edited, sizeof edited));
    memcpy(edited, wire, sizeof edited);
    CHECK(!hoof_slice_encode(&s, 0, edited, sizeof edited));
    CHECK(!hoof_slice_encode(&s, 19, edited, sizeof edited - 1));
    CHECK(!hoof_slice_encode(NULL, 19, edited, sizeof edited));
    CHECK(!hoof_slice_encode(&s, 19, NULL, sizeof edited));
    s.site = 0;
    CHECK(!hoof_slice_encode(&s, 19, edited, sizeof edited));
    CHECK(!memcmp(edited, wire, sizeof edited));
}

static void creators(void)
{
    HoofSlice s, decoded;
    uint8_t wire[HOOF_SLICE_WIRE], copy[HOOF_SLICE_WIRE];
    hoof_slice_new(&s);
    for (unsigned id=0;id<2;++id) {
        HoofProfile *p=&s.profile[id];
        strcpy(p->name,id ? "Pip" : "Town Fox-99");
        for (unsigned f=0;f<HOOF_PROFILE_FIELDS;++f) p->v[f]=id ? 0 : (uint8_t)(hoof_options(f)-1);
        for (unsigned i=0;i<3;++i) p->best[i]=(uint16_t)(1700+512*id+100*i+3);
        s.wardrobe[id]=id ? 1 : 63;
    }
    CHECK(hoof_slice_encode(&s,17,wire,sizeof wire));
    CHECK(wire[441]=='P' && !memcmp(wire+140,"Town Fox-99",11) && !memcmp(wire+204,"Pip",3));
    CHECK(hoof_slice_decode(&decoded,wire,sizeof wire));
    CHECK(!memcmp(s.profile,decoded.profile,sizeof s.profile));
    CHECK(!memcmp(s.wardrobe,decoded.wardrobe,2));
    CHECK(hoof_slice_encode(&decoded,17,copy,sizeof copy) && !memcmp(copy,wire,sizeof wire));
    memcpy(copy,wire,sizeof wire); copy[151]^=1; reject_decode(copy,sizeof copy);
    memcpy(copy,wire,sizeof wire); copy[140]='?'; checksum(copy); reject_decode(copy,sizeof copy);
    memcpy(copy,wire,sizeof wire); copy[267]|=128; checksum(copy); reject_decode(copy,sizeof copy);
    memcpy(copy,wire,sizeof wire); copy[441]='F'; checksum(copy); reject_decode(copy,sizeof copy);
    s.profile[0].best[2]=1599;
    CHECK(!hoof_slice_valid(&s));
    s.profile[0].best[2]=1600;
    CHECK(hoof_trail(&s.profile[0])==3);
    s.profile[0].v[HP_month]=1; /* February 31 */
    CHECK(!hoof_slice_valid(&s));
    s.profile[0].v[HP_day]=28;
    CHECK(hoof_slice_valid(&s));
    s.profile[0].v[HP_species]=(uint8_t)hoof_options(HP_species);
    CHECK(!hoof_slice_encode(&s,18,copy,sizeof copy));
    hoof_slice_new(&s);
    s.profile[1].best[2]=240;
    CHECK(hoof_slice_encode(&s,19,wire,sizeof wire));
    CHECK(hoof_slice_decode(&decoded,wire,sizeof wire));
    CHECK(!decoded.profile[1].name[0] && decoded.profile[1].best[2]==240);
}

/* The town around the park (town.h): the east gate leads onto Market Row,
 * the south gate over the Mere's footbridge to the promenade. Town
 * positions save in the old x, y fields. */
static void town_walks(void)
{
    HoofSlice s, back;
    uint8_t wire[HOOF_SLICE_WIRE];
    hoof_slice_new(&s);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_PARK && !hoof_town_place(s.x, s.y));
    CHECK(hoof_slice_tile(23, 12) == '#' && hoof_slice_tile(23, 13) == '=' && hoof_slice_tile(24, 13) == '=');
    CHECK(hoof_slice_tile(13, 17) == '=' && hoof_slice_tile(12, 17) == '#');
    CHECK(hoof_slice_tile(50, 0) == '#' && hoof_slice_tile(80, 40) == '#' && hoof_town_tile(80, 40) == ' ');
    walk(&s, 1600, 864);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_MARKET_ROW);
    CHECK(!strcmp(hoof_town_place(s.x, s.y), "HIGH STREET"));
    CHECK(!strcmp(hoof_slice_bearing(&s, HOOF_ACT_KIT), "W"));
    walk(&s, 2336, 864);
    walk(&s, 2336, 480);
    CHECK(!strcmp(hoof_town_place(s.x, s.y), "CLOCK SQUARE"));
    CHECK(hoof_slice_encode(&s, 7, wire, sizeof wire) && hoof_slice_decode(&back, wire, sizeof wire));
    CHECK(back.x == 2336 && back.y == 480 && hoof_slice_valid(&back));
    {
        /* A seed rides HFXU with the packed IDs. */
        HoofSlice seeded = s, got;
        uint8_t w2[HOOF_SLICE_WIRE];
        seeded.terrain_seed = 0xC0FFEEu;
        CHECK(hoof_slice_encode(&seeded, 8, w2, sizeof w2) && hoof_slice_decode(&got, w2, sizeof w2));
        CHECK(got.terrain_seed == 0xC0FFEEu && got.site == seeded.site && got.collector == seeded.collector &&
              got.custodian == seeded.custodian && got.analyst == seeded.analyst && got.seen == seeded.seen);
        /* Before the first walk into the town the seed is not kept: the
         * record keeps its older tag, which older cartridges read. */
        HoofSlice park;
        hoof_slice_new(&park);
        park.terrain_seed = 0xC0FFEEu;
        CHECK(hoof_slice_encode(&park, 2, w2, sizeof w2) && memcmp(w2 + 460, "HFXU", 4) &&
              hoof_slice_decode(&got, w2, sizeof w2) && !got.terrain_seed);
    }
    /* Places seen ride the HFXU tag; a park-only record keeps its old tag. */
    CHECK(s.seen == (1u << HOOF_DISTRICT_MARKET_ROW) && back.seen == s.seen && !memcmp(wire + 460, "HFXU", 4));
    {
        HoofSlice park, park_back;
        uint8_t old[HOOF_SLICE_WIRE];
        hoof_slice_new(&park);
        CHECK(hoof_slice_encode(&park, 3, old, sizeof old) && memcmp(old + 460, "HFXU", 4));
        CHECK(hoof_slice_decode(&park_back, old, sizeof old) && !park_back.seen);
        CHECK(hoof_slice_read_record(&park_back, wire, sizeof wire) == HOOF_RECORD_VALID && park_back.seen == s.seen);
    }
    walk(&s, 2272, 480);
    while (s.y > 448 && hoof_slice_move(&s, 0, -4)) {}
    CHECK(s.y == 448);
    CHECK(!hoof_slice_move(&s, 0, -4));          /* the clock tower */
    walk(&s, 2272, 480);
    walk(&s, 2336, 480);
    walk(&s, 2336, 864);
    CHECK(!strcmp(hoof_town_place(2336, 864), "HIGH STREET"));
    CHECK(!strcmp(hoof_town_place(25*64+100, 12*64+20), "BAKERY"));
    walk(&s, 864, 864);
    walk(&s, 864, 1600);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_MERE);
    CHECK(!strcmp(hoof_town_place(s.x, s.y), "FOOTBRIDGE"));
    CHECK(hoof_town_lake_depth(s.x - 200, s.y) == HOOF_LAKE_BED && hoof_town_lake_depth(s.x, 19*64) == 0);
    while (s.x > 832 && hoof_slice_move(&s, -4, 0)) {}
    CHECK(s.x == 832);
    CHECK(!hoof_slice_move(&s, -4, 0));          /* the water */
    walk(&s, 864, 1600);
    walk(&s, 864, 2016);
    CHECK(!strcmp(hoof_town_place(s.x, s.y), "PROMENADE") && hoof_slice_valid(&s));
    CHECK(!strcmp(hoof_town_place(4*64+32, 2016), "LAUNDRY"));
    CHECK(!hoof_slice_move(&s, 0, 4) || s.y < 33*64);
    /* Phase 2: the promenade runs on east into Ferry Lane; a lane climbs
     * to Market Row; the high street leaves as the farm lane. */
    walk(&s, 864, 2016);
    walk(&s, 1600, 2016);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_FERRY_LANE);
    walk(&s, 2080, 2016);
    walk(&s, 2080, 864);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_MARKET_ROW);
    walk(&s, 3200, 864);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_EAST_FIELDS && !strcmp(hoof_town_place(s.x, s.y), "FARM LANE"));
    CHECK(s.seen == ((1u << HOOF_DISTRICT_MARKET_ROW) | (1u << HOOF_DISTRICT_MERE) |
                     (1u << HOOF_DISTRICT_FERRY_LANE) | (1u << HOOF_DISTRICT_EAST_FIELDS)));
    CHECK(hoof_slice_encode(&s, 9, wire, sizeof wire) && hoof_slice_decode(&back, wire, sizeof wire) && back.seen == s.seen);
    /* Phase 3: Survey Wood, from the fields' south gate. */
    walk(&s, 59*64+32, 864);
    walk(&s, 59*64+32, 20*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_SURVEY_WOOD && !strcmp(hoof_town_place(s.x, s.y), "WOOD PATH"));
    walk(&s, 59*64+32, 31*64+32);
    walk(&s, 46*64+32, 31*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_FERRY_LANE);
    /* Phase 4: the river row, through Ferry Lane's south gate. */
    walk(&s, 36*64+32, 31*64+32);
    walk(&s, 36*64+32, 40*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_MILL_BRIDGE && !strcmp(hoof_town_place(s.x, s.y), "RIVERSIDE"));
    walk(&s, 13*64+32, 40*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_RIVER);
    walk(&s, 13*64+32, 31*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_MERE && !strcmp(hoof_town_place(s.x, s.y), "PROMENADE"));
    walk(&s, 13*64+32, 40*64+32);
    walk(&s, 36*64+32, 40*64+32);
    walk(&s, 36*64+32, 44*64+32);
    CHECK(!strcmp(hoof_town_place(s.x, s.y), "MILL BRIDGE"));
    walk(&s, 36*64+32, 50*64+32);
    walk(&s, 59*64+32, 50*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_FAR_BANK && !strcmp(hoof_town_place(s.x, s.y), "BANK PATH"));
    walk(&s, 36*64+32, 50*64+32);
    walk(&s, 36*64+32, 40*64+32);
    walk(&s, 59*64+32, 40*64+32);
    walk(&s, 59*64+32, 31*64+32);
    CHECK(hoof_town_district(s.x, s.y) == HOOF_DISTRICT_SURVEY_WOOD);
    walk(&s, 46*64+32, 31*64+32);
    CHECK(!strcmp(hoof_town_place(2080, 1300), "FERRY LANE") && !strcmp(hoof_town_place(4*64+1536+20, 18*64+4*64+20), "ALLOTMENTS"));
    for (unsigned i = 0; i < hoof_town_kit_count(); ++i) {
        const HoofKit *k = hoof_town_kit(i);
        /* Every kit footprint is all 'B', its door opens onto walkable ground. */
        for (int r = k->row; r < k->row + k->d; ++r)
            for (int c = k->col; c < k->col + k->w; ++c) CHECK(hoof_town_tile(c, r) == 'B');
        int dx = (k->col * 64 + k->door * 32) / 64, dy = k->north ? k->row - 1 : k->row + k->d;
        char t = hoof_town_tile(dx, dy);
        CHECK(t == '=' || t == ':' || t == '.' || t == ',');
        CHECK(hoof_kit_rise(k) > 0 && hoof_kit_rise(k) <= HOOF_KIT_RISE_MAX);
    }
}

/* Town life (town.h): every errand route runs along rows and columns of
 * walkable ground; a walker stays on walkable ground at every tick; the
 * streets are busier at noon than at night; kids are out only by day,
 * beside a grown-up; the same clock always gives the same town. */
static int walkable_tile(char t) { return t != '#' && t != '~' && t != 'B' && t != 'T' && t != ' '; }
static void town_life(void)
{
    for (unsigned r = 0; r < hoof_life_route_count(); ++r) {
        int c0, r0, c1, r1;
        CHECK(hoof_life_route_point(r, 0, &c0, &r0));
        CHECK(walkable_tile(hoof_town_tile(c0, r0)));
        for (unsigned k = 1; hoof_life_route_point(r, k, &c1, &r1); ++k) {
            CHECK(c0 == c1 || r0 == r1);
            int dc = c1 > c0 ? 1 : c1 < c0 ? -1 : 0, dr = r1 > r0 ? 1 : r1 < r0 ? -1 : 0;
            for (int c = c0, rr = r0;; c += dc, rr += dr) {
                if (!walkable_tile(hoof_town_tile(c, rr))) printf("route %u cell %d,%d '%c'\n", r, c, rr, hoof_town_tile(c, rr));
                CHECK(walkable_tile(hoof_town_tile(c, rr)));
                if (c == c1 && rr == r1) break;
            }
            c0 = c1; r0 = r1;
        }
    }
    uint32_t keep_tick = hoof_life_tick, keep_day = hoof_life_day;
    unsigned noon = 0, night = 0;
    hoof_life_day = 0;
    for (uint32_t t = 0; t < 24u * 60u * HOOF_LIFE_TICKS_PER_MIN; t += 97) {
        hoof_life_tick = t;
        int m = hoof_life_minute();
        for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) {
            HoofWalker w, again;
            if (!hoof_life_walker(i, &w)) continue;
            CHECK(hoof_life_walker(i, &again) && !memcmp(&w, &again, sizeof w));
            char tl = hoof_town_tile(w.x / 64, w.y / 64);
            if (!walkable_tile(tl)) printf("walker %u at %d,%d '%c' t=%u\n", i, w.x, w.y, tl, (unsigned)t);
            CHECK(walkable_tile(tl) && w.dir < 4 && w.phase < 4);
            if (w.kid) {
                HoofWalker lead;
                CHECK(m >= 9 * 60 && m < 17 * 60 && hoof_life_walker(i - 1, &lead) && !lead.kid);
                CHECK(abs(lead.x - w.x) + abs(lead.y - w.y) < 64);
            }
        }
        if (m / 60 == 12) noon = noon > hoof_life_out_count() ? noon : hoof_life_out_count();
        if (m / 60 == 2) night = night > hoof_life_out_count() ? night : hoof_life_out_count();
    }
    CHECK(noon >= 30 && night <= 4 && noon > 4 * night + 10);
    for (uint32_t d = 0; d < 64; ++d) {
        hoof_life_day = d;
        CHECK(hoof_life_weather() <= HOOF_WEATHER_WIND && (d >= 2 || hoof_life_weather() == HOOF_WEATHER_CLEAR));
    }
    hoof_life_tick = keep_tick; hoof_life_day = keep_day;
}

/* Per-save terrain (OPEN_WORLD.md 7.1): seed 0 is the authored ground; a
 * sweep of seeds keeps every rule: the park and every street, pad and
 * water corner at authored height, gentle slopes, hills in range, the
 * same heights for the same seed. Prints reference hashes for the ports. */
static void terrain_sweep(void)
{
    hoof_town_set_seed(0);
    uint32_t flat = hoof_town_height_hash();
    for (int y = 0; y < HOOF_TOWN_H * 64; y += 37) for (int x = 0; x < HOOF_TOWN_W * 64; x += 41)
        CHECK(hoof_town_relief(x, y) == 0);
    int worst_slope = 0, hilly = 0, top = 0;
    for (uint32_t seed = 1; seed <= 400; ++seed) {
        uint32_t sd = seed * 2654435761u;
        hoof_town_set_seed(sd);
        uint32_t h = hoof_town_height_hash();
        hoof_town_set_seed(0); hoof_town_set_seed(sd);
        CHECK(h == hoof_town_height_hash() && h != flat);
        int any = 0;
        for (int r = 0; r <= HOOF_TOWN_H; ++r) for (int c = 0; c <= HOOF_TOWN_W; ++c) {
            int v = hoof_town_relief(c * 64 < HOOF_TOWN_W * 64 ? c * 64 : c * 64 - 1, r * 64 < HOOF_TOWN_H * 64 ? r * 64 : r * 64 - 1);
            if (c == HOOF_TOWN_W || r == HOOF_TOWN_H) continue;
            CHECK(v >= 0 && v <= 124);
            if (v > top) top = v;
            if (v) any = 1;
            if (c + 1 < HOOF_TOWN_W) { int d = hoof_town_relief((c + 1) * 64, r * 64) - v; if (d < 0) d = -d; if (d > worst_slope) worst_slope = d; }
            if (r + 1 < HOOF_TOWN_H) { int d = hoof_town_relief(c * 64, (r + 1) * 64) - v; if (d < 0) d = -d; if (d > worst_slope) worst_slope = d; }
        }
        hilly += any;
        /* Streets, paving, pads, water and the park hold their ground. */
        for (int r = 0; r < HOOF_TOWN_H; ++r) for (int c = 0; c < HOOF_TOWN_W; ++c) {
            char t = hoof_town_tile(c, r);
            int park = c < (int)HOOF_SLICE_W && r < (int)HOOF_SLICE_H;
            if (park || !(t == '.' || t == '#' || t == 'T' || t == ',')) {
                CHECK(hoof_town_relief(c * 64, r * 64) == 0 && hoof_town_relief(c * 64 + 63, r * 64 + 63) == 0 &&
                      hoof_town_relief(c * 64 + 32, r * 64 + 32) == 0);
            }
        }
        for (int p = HOOF_PLACE_HOME; p < HOOF_PLACES; ++p) {
            int x, y;
            if (hoof_slice_anchor((HoofSlicePlace)p, &x, &y)) CHECK(hoof_town_relief(x, y) == 0);
        }
    }
    printf("Hoof terrain: 400 seeds, worst corner step %d units, highest %d, %d hilly\n", worst_slope, top, hilly);
    CHECK(worst_slope <= 32 && hilly == 400);
    /* Corner heights for the views equal the ground at the corner. */
    hoof_town_set_seed(0x4B90D777u);
    for (int r = -1; r <= HOOF_TOWN_H + 1; ++r)
        for (int c = -1; c <= HOOF_TOWN_W + 1; ++c)
            if (hoof_slice_corner_ground(c, r) != hoof_slice_ground(c * 64, r * 64)) { CHECK(0); r = 1 << 20; break; }
    /* The staged build gives the same landform, flat until it is done. */
    hoof_town_set_seed(0xC0FFEEu);
    uint32_t whole = hoof_town_height_hash();
    hoof_town_set_seed(0);
    hoof_town_begin_seed(0xC0FFEEu);
    unsigned gen = hoof_town_terrain_generation(), calls = 0;
    while (!hoof_town_terrain_step(4)) {
        ++calls;
        CHECK(hoof_town_relief(40 * 64, 4 * 64) == 0 && hoof_town_terrain_generation() == gen);
    }
    CHECK(hoof_town_height_hash() == whole && hoof_town_terrain_generation() == gen + 1 && calls > 10);
    static const uint32_t refs[] = {1u, 0xC0FFEEu, 0x12345678u};
    for (unsigned i = 0; i < 3; ++i) {
        hoof_town_set_seed(refs[i]);
        printf("Hoof terrain: seed %08x hash %08x\n", (unsigned)refs[i], (unsigned)hoof_town_height_hash());
    }
    hoof_town_set_seed(0);
    CHECK(hoof_town_height_hash() == flat);
}

int main(void)
{
    creators();
    opening(); journey(0); journey(1); boundaries(); terrain(); objective_bearings(); survey_approach(); second_collector(); evidence_credits(); wardrobe_records(); malformed(); town_walks(); town_life(); terrain_sweep();
    printf("Hoof footprint journey: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
