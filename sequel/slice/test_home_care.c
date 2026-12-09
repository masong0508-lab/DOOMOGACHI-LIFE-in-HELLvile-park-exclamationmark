/* Rest and eat uses the shipped relief checkpoint and existing household
 * record. Explicit outcomes cover tired/unwell adults and capped needs;
 * no expected result is obtained by running a second copy of the planner. */
#include "home_day.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    if (failures <= 20) fprintf(stderr,"line %d: %s\n",__LINE__,#e); } } while (0)

typedef struct { uint8_t full,energy,social,health; } Needs;
static const struct { Needs before,after; } outcomes[]={
    {{60,20,70,30},{88,45,62,34}},
    {{100,100,100,100},{100,100,92,100}},
    {{13,10,8,35},{41,35,0,39}},
    {{12,9,7,34},{40,35,0,33}},
    {{0,0,0,4},{40,35,0,4}},
    {{40,50,20,96},{68,75,12,100}},
    {{72,75,65,50},{100,100,57,54}},
    {{100,11,9,5},{100,36,1,9}}
};

static void set_needs(HoofHomeMember *m,Needs n)
{
    m->hunger=n.full; m->energy=n.energy; m->social=n.social; m->health=n.health;
}

static void choose_care(HoofHomeScene *scene,const HoofSlice *s)
{
    CHECK(hoof_home_scene_begin(scene,s));
    CHECK(scene->choice==HOOF_HOME_CHOICE_SUPPER);
    hoof_home_scene_pick(scene,1);
    CHECK(scene->choice==HOOF_HOME_CHOICE_ROUTINE);
    hoof_home_scene_pick(scene,1);
    CHECK(scene->choice==HOOF_HOME_CHOICE_CARE);
}

static void test_effects(const HoofSlice *fixture)
{
    for(unsigned actor=0;actor<2;actor++) for(unsigned n=0;n<sizeof outcomes/sizeof outcomes[0];n++) {
        HoofSlice s=*fixture,before,loaded;
        HoofHomeScene scene={0};
        uint8_t old_wire[HOOF_SLICE_WIRE],wire[HOOF_SLICE_WIRE];
        if(actor) CHECK(hoof_slice_act(&s,HOOF_ACT_SWITCH,s.world.campaign.serial+1u));
        for(unsigned i=0;i<2;i++) set_needs(&s.world.home.members[i],outcomes[(n+i)%8].before);
        s.world.home.food=n&1?99:2;
        s.world.home.funds=n&1?HOOF_HOME_FUNDS_MAX:0;
        CHECK(hoof_slice_valid(&s));
        before=s;
        CHECK(hoof_slice_encode(&s,s.world.generation,old_wire,sizeof old_wire));
        choose_care(&scene,&s);
        CHECK(!memcmp(&before,&s,sizeof s));
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_CARE);
        CHECK(hoof_slice_valid(&s));
        CHECK(s.world.home.day==1 && s.world.campaign.serial==before.world.campaign.serial+1u);
        CHECK(s.world.campaign.life.actor==actor && s.world.generation==before.world.generation);
        CHECK(s.world.home.funds==before.world.home.funds && s.world.home.materials==before.world.home.materials);
        /* Shipped seeds have a kitchen return on day one. These results
         * independently require it; a false query may not hide its loss. */
        CHECK(hoof_slice_kitchen_return(&s)==1 && s.world.home.food==before.world.home.food);
        CHECK(!memcmp(&s.world.campaign.research,&before.world.campaign.research,sizeof s.world.campaign.research));
        for(unsigned i=0;i<2;i++) {
            const HoofHomeMember *m=&s.world.home.members[i];
            Needs want=outcomes[(n+i)%8].after;
            CHECK(m->hunger==want.full && m->energy==want.energy && m->social==want.social && m->health==want.health);
            CHECK(m->action==HOOF_HOME_REST && m->peer==HOOF_NONE);
            CHECK(m->id==before.world.home.members[i].id && m->flags==before.world.home.members[i].flags);
        }
        before=s;
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NONE);
        CHECK(!hoof_slice_act(&s,HOOF_ACT_CARE,s.world.campaign.serial));
        CHECK(!memcmp(&before,&s,sizeof s));
        CHECK(hoof_slice_encode(&s,s.world.generation+1u,wire,sizeof wire));
        CHECK(!memcmp(wire+436,old_wire+436,72));
        CHECK(!memcmp(wire+460,"HFX5",4));
        for(unsigned i=492;i<508;i++) CHECK(wire[i]==0);
        CHECK(hoof_slice_decode(&loaded,wire,sizeof wire));
        CHECK(!memcmp(&loaded.world.home,&s.world.home,sizeof s.world.home));
        CHECK(loaded.world.campaign.serial==s.world.campaign.serial);
        CHECK(hoof_slice_kitchen_return(&loaded)==1 && loaded.world.home.food==s.world.home.food);
        choose_care(&scene,&loaded);
        hoof_home_scene_leave(&scene);
        CHECK(hoof_home_scene_commit(&scene,&loaded)==HOOF_HOME_SCENE_NONE);
        CHECK(!memcmp(&loaded.world.home,&s.world.home,sizeof s.world.home));
    }
}

static void test_atomicity(const HoofSlice *fixture)
{
    HoofSlice s=*fixture,before;
    HoofHomeScene scene={0};
    for(unsigned food=0;food<2;food++) {
        s=*fixture; s.world.home.food=(uint16_t)food; before=s;
        choose_care(&scene,&s);
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NEEDS);
        CHECK(!memcmp(&s,&before,sizeof s));
    }
    s=*fixture;
    choose_care(&scene,&s); hoof_home_scene_pick(&scene,1); before=s;
    CHECK(scene.choice==HOOF_HOME_CHOICE_CANCEL);
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_CANCEL);
    CHECK(!memcmp(&s,&before,sizeof s));
    CHECK(hoof_home_scene_begin(&scene,&s)); hoof_home_scene_pick(&scene,-1);
    CHECK(scene.choice==HOOF_HOME_CHOICE_CANCEL);
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_CANCEL);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_care(&scene,&s); hoof_home_scene_leave(&scene);
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NONE);
    CHECK(!memcmp(&s,&before,sizeof s));

    choose_care(&scene,&s);
    CHECK(hoof_slice_act(&s,HOOF_ACT_SWITCH,s.world.campaign.serial+1u)); before=s;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_care(&scene,&s);
    CHECK(hoof_slice_act(&s,HOOF_ACT_REST,s.world.campaign.serial+1u)); before=s;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_care(&scene,&s); scene.choice=255;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&s,&before,sizeof s));

    s=*fixture; choose_care(&scene,&s);
    for(unsigned i=0;i<18;i++) CHECK(hoof_slice_move(&s,4,0));
    CHECK(hoof_slice_near(&s)!=HOOF_PLACE_HOME); before=s;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!hoof_slice_act(&s,HOOF_ACT_CARE,s.world.campaign.serial+1u));
    CHECK(!memcmp(&s,&before,sizeof s));
    hoof_slice_new(&s); before=s;
    CHECK(!hoof_home_scene_begin(&scene,&s));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_CARE,1));
    CHECK(!memcmp(&s,&before,sizeof s));
    s=*fixture; s.world.campaign.serial=UINT32_MAX; before=s;
    choose_care(&scene,&s);
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NEEDS);
    CHECK(!memcmp(&s,&before,sizeof s));
    s.world.home.day=UINT32_MAX; before=s;
    CHECK(!hoof_slice_act(&s,HOOF_ACT_CARE,0));
    CHECK(!memcmp(&s,&before,sizeof s));
}

static void test_participants(const HoofSlice *fixture)
{
    for(unsigned which=0;which<2;which++) for(unsigned refusal=0;refusal<2;refusal++) {
        HoofHome h=fixture->world.home,before;
        HoofCampaign c=fixture->world.campaign,prior=c;
        h.members[which].flags=refusal?HOOF_HOME_PRESENT:HOOF_HOME_ADULT;
        before=h;
        CHECK(!hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_CARE));
        CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));
    }
    HoofHome h=fixture->world.home,before;
    HoofCampaign c=fixture->world.campaign,prior;
    h.count=1; memset(&h.members[1],0,sizeof h.members[1]); before=h; prior=c;
    CHECK(!hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_CARE));
    CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));
    h=fixture->world.home; c.life.actor=9; before=h; prior=c;
    CHECK(!hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_CARE));
    CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));

    /* In a larger model household, the third person's real routine still
     * runs. The two planned adults cannot also work or take research. */
    h=fixture->world.home; c=fixture->world.campaign;
    h.count=3; h.food=2; h.members[2]=h.members[1]; h.members[2].id=2;
    set_needs(&h.members[2],(Needs){80,80,80,80}); before=h; prior=c;
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_SURVEY,HOOF_HOME_PLAN_CARE));
    CHECK(h.members[0].action==HOOF_HOME_REST && h.members[1].action==HOOF_HOME_REST);
    CHECK(h.members[2].action==HOOF_HOME_WORK && h.members[2].hunger==68 &&
          h.members[2].energy==52 && h.members[2].social==72);
    CHECK(h.food==0 && h.funds==before.funds+9 && !memcmp(&c,&prior,sizeof c));
    before=h; prior=c;
    CHECK(!hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_CARE));
    CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));
    h.day=UINT32_MAX; before=h;
    CHECK(!hoof_home_day_plan(&h,&c,0,HOOF_PROJECTS,HOOF_HOME_PLAN_CARE));
    CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));
}

int main(int argc,char **argv)
{
    FILE *file=argc==2?fopen(argv[1],"rb"):NULL;
    uint8_t wire[HOOF_SLICE_WIRE];
    HoofSlice fixture;
    if(!file) { fprintf(stderr,"Pass the existing home-plan HFS1 fixture.\n"); return 2; }
    CHECK(fread(wire,1,sizeof wire,file)==sizeof wire && fgetc(file)==EOF);
    fclose(file);
    CHECK(hoof_slice_decode(&fixture,wire,sizeof wire));
    CHECK(fixture.world.home.day==0 && fixture.relief.stage==HOOF_RELIEF_FILED);
    test_effects(&fixture); test_atomicity(&fixture); test_participants(&fixture);
    printf("Hoof Rest and eat: %u checks, %u failures\n",checks,failures);
    return failures!=0;
}
