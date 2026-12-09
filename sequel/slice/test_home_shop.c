/* Shopping is a real daily reservation paid from opening funds. These
 * explicit outcomes do not invoke a second planner as their oracle. */
#include "home_day.h"
#include <stdio.h>
#include <string.h>

static unsigned checks,failures;
#define CHECK(e) do { ++checks; if(!(e)) { ++failures; \
    if(failures<=20) fprintf(stderr,"line %d: %s\n",__LINE__,#e); } } while(0)

typedef struct { uint8_t full,energy,social,health; } Needs;
static const struct { Needs before,after; } cases[]={
    {{100,100,100,100},{88,85,92,100}},
    {{80,40,70,35},{68,25,62,35}},
    {{13,40,8,35},{1,25,0,35}},
    {{12,50,50,40},{0,35,42,35}},
    {{0,80,0,100},{0,65,0,95}}
};
static void needs(HoofHomeMember *m,Needs n)
{
    m->hunger=n.full; m->energy=n.energy; m->social=n.social; m->health=n.health;
}
static void choose_shop(HoofHomeScene *scene,const HoofSlice *s)
{
    CHECK(hoof_home_scene_begin(scene,s));
    CHECK(scene->choice==HOOF_HOME_CHOICE_SUPPER && scene->section==HOOF_HOME_TOGETHER);
    hoof_home_scene_page(scene,1);
    CHECK(scene->section==HOOF_HOME_PANTRY && scene->choice==0);
}
static void effects(const HoofSlice *fixture)
{
    for(unsigned actor=0;actor<2;actor++) for(unsigned n=0;n<sizeof cases/sizeof cases[0];n++) {
        HoofSlice s=*fixture,before,loaded;
        HoofHomeScene scene={0};
        uint8_t old[HOOF_SLICE_WIRE],wire[HOOF_SLICE_WIRE];
        if(actor) CHECK(hoof_slice_act(&s,HOOF_ACT_SWITCH,s.world.campaign.serial+1u));
        needs(&s.world.home.members[actor],cases[n].before);
        needs(&s.world.home.members[1u-actor],(Needs){80,80,80,80});
        s.world.home.funds=n&1?HOOF_HOME_FUNDS_MAX:12;
        s.world.home.food=n&1?97:0;
        before=s;
        CHECK(hoof_slice_encode(&s,s.world.generation,old,sizeof old));
        choose_shop(&scene,&s);
        CHECK(!memcmp(&s,&before,sizeof s));
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_SHOP);
        CHECK(hoof_slice_valid(&s));
        CHECK(s.world.home.day==1 && s.world.campaign.serial==before.world.campaign.serial+1u);
        CHECK(s.world.generation==before.world.generation && s.world.campaign.life.actor==actor);
        CHECK(s.world.home.funds==before.world.home.funds-12u+9u);
        CHECK(s.world.home.materials==before.world.home.materials);
        CHECK(hoof_slice_kitchen_return(&s)==1 && s.world.home.food==(before.world.home.food?99:4));
        const HoofHomeMember *a=&s.world.home.members[actor],*b=&s.world.home.members[1u-actor];
        Needs want=cases[n].after;
        CHECK(a->hunger==want.full && a->energy==want.energy && a->social==want.social && a->health==want.health);
        CHECK(a->action==HOOF_HOME_SHOP && a->peer==HOOF_NONE);
        CHECK(b->action==HOOF_HOME_WORK && b->peer==HOOF_NONE && b->hunger==68 &&
              b->energy==52 && b->social==72 && b->health==80);
        CHECK(!memcmp(&s.world.campaign.research,&before.world.campaign.research,sizeof s.world.campaign.research));
        before=s;
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NONE);
        CHECK(!hoof_slice_act(&s,HOOF_ACT_SHOP,s.world.campaign.serial));
        CHECK(!memcmp(&s,&before,sizeof s));
        CHECK(hoof_slice_encode(&s,s.world.generation+1u,wire,sizeof wire));
        CHECK(!memcmp(wire+436,old+436,72) && !memcmp(wire+460,"HFX5",4));
        for(unsigned i=492;i<508;i++) CHECK(!wire[i]);
        CHECK(hoof_slice_decode(&loaded,wire,sizeof wire));
        CHECK(!memcmp(&loaded.world.home,&s.world.home,sizeof s.world.home));
        CHECK(loaded.world.campaign.serial==s.world.campaign.serial);
        choose_shop(&scene,&loaded); hoof_home_scene_leave(&scene);
        CHECK(hoof_home_scene_commit(&scene,&loaded)==HOOF_HOME_SCENE_NONE);
        CHECK(!memcmp(&loaded.world.home,&s.world.home,sizeof s.world.home));
    }
}
static void refusals(const HoofSlice *fixture)
{
    for(unsigned reason=0;reason<7;reason++) {
        HoofSlice s=*fixture,before;
        HoofHomeScene scene={0};
        if(reason==0) s.world.home.funds=11;
        if(reason==1) s.world.home.food=98;
        if(reason==2) s.world.home.food=99;
        if(reason==3) s.world.home.members[0].energy=39;
        if(reason==4) s.world.home.members[0].health=34;
        if(reason==5) { s.world.home.members[0].hunger=12; s.world.home.members[0].health=39; }
        if(reason==6) s.world.campaign.serial=UINT32_MAX;
        CHECK(hoof_slice_valid(&s)); before=s;
        choose_shop(&scene,&s);
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NEEDS);
        CHECK(!memcmp(&s,&before,sizeof s));
    }
    /* Earned wages cannot retrospectively pay the opening shop bill. */
    HoofHome h=fixture->world.home,before;
    HoofCampaign c=fixture->world.campaign,prior=c;
    h.funds=11; before=h;
    CHECK(!hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_SHOP));
    CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));
    for(unsigned reason=0;reason<4;reason++) {
        h=fixture->world.home; c=fixture->world.campaign;
        if(reason==0) h.members[0].flags=HOOF_HOME_ADULT;
        if(reason==1) h.members[0].flags=HOOF_HOME_PRESENT;
        if(reason==2) c.life.actor=9;
        if(reason==3) h.day=UINT32_MAX;
        before=h; prior=c;
        CHECK(!hoof_home_day_plan(&h,&c,h.day+1u,HOOF_PROJECTS,HOOF_HOME_PLAN_SHOP));
        CHECK(!memcmp(&h,&before,sizeof h) && !memcmp(&c,&prior,sizeof c));
    }
}
static void scene_guards(const HoofSlice *fixture)
{
    HoofSlice s=*fixture,before;
    HoofHomeScene scene={0};
    for(unsigned direction=0;direction<2;direction++) {
        choose_shop(&scene,&s); before=s;
        hoof_home_scene_pick(&scene,direction?1:-1);
        CHECK(scene.choice==1);
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_CANCEL);
        CHECK(!memcmp(&s,&before,sizeof s));
    }
    choose_shop(&scene,&s); hoof_home_scene_page(&scene,-1);
    CHECK(scene.section==HOOF_HOME_TOGETHER && scene.choice==HOOF_HOME_CHOICE_SUPPER);
    hoof_home_scene_pick(&scene,-1);
    CHECK(scene.choice==HOOF_HOME_CHOICE_CANCEL);
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_CANCEL);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_shop(&scene,&s);
    CHECK(hoof_slice_act(&s,HOOF_ACT_SWITCH,s.world.campaign.serial+1u)); before=s;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_shop(&scene,&s); scene.choice=2;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_shop(&scene,&s); scene.section=HOOF_HOME_SECTIONS;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!memcmp(&s,&before,sizeof s));
    choose_shop(&scene,&s);
    for(unsigned i=0;i<18;i++) CHECK(hoof_slice_move(&s,4,0));
    before=s;
    CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_STALE);
    CHECK(!hoof_slice_act(&s,HOOF_ACT_SHOP,s.world.campaign.serial+1u));
    CHECK(!memcmp(&s,&before,sizeof s));
    hoof_slice_new(&s); before=s;
    CHECK(!hoof_home_scene_begin(&scene,&s));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_SHOP,1));
    CHECK(!memcmp(&s,&before,sizeof s));
}
static void other_needs(const HoofSlice *fixture)
{
    HoofHome h=fixture->world.home;
    HoofCampaign c=fixture->world.campaign,prior=c;
    /* A hungry housemate consumes a real purchased portion, not wages;
     * the shopper cannot take a research activity in the same day. */
    h.food=0; h.funds=12;
    needs(&h.members[0],(Needs){80,80,80,80});
    needs(&h.members[1],(Needs){40,80,80,80});
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_SURVEY,HOOF_HOME_PLAN_SHOP));
    CHECK(h.food==1 && h.funds==0 && h.members[1].action==HOOF_HOME_EAT && h.members[1].hunger==68);
    CHECK(h.members[0].action==HOOF_HOME_SHOP && !memcmp(&c,&prior,sizeof c));
    /* A larger home's urgent meals can consume both purchased portions.
     * Exactly one planned purchase is allowed even if other adults wait. */
    h=fixture->world.home; h.count=4; h.food=0; h.funds=60;
    for(unsigned i=0;i<4;i++) {
        if(i>1) { h.members[i]=h.members[1]; h.members[i].id=i; }
        needs(&h.members[i],(Needs){i?40:80,80,80,80});
    }
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_SHOP));
    CHECK(h.food==0 && h.funds==57);
    CHECK(h.members[0].action==HOOF_HOME_SHOP && h.members[1].action==HOOF_HOME_EAT &&
          h.members[2].action==HOOF_HOME_EAT && h.members[3].action==HOOF_HOME_WORK);
}
int main(int argc,char **argv)
{
    FILE *file=argc==2?fopen(argv[1],"rb"):NULL;
    uint8_t wire[HOOF_SLICE_WIRE]; HoofSlice fixture;
    if(!file) { fprintf(stderr,"Pass the existing home-plan HFS1 fixture.\n"); return 2; }
    CHECK(fread(wire,1,sizeof wire,file)==sizeof wire && fgetc(file)==EOF); fclose(file);
    CHECK(hoof_slice_decode(&fixture,wire,sizeof wire));
    CHECK(fixture.world.home.day==0 && fixture.relief.stage==HOOF_RELIEF_FILED);
    effects(&fixture); refusals(&fixture); scene_guards(&fixture); other_needs(&fixture);
    printf("Hoof Pantry shopping: %u checks, %u failures\n",checks,failures);
    return failures!=0;
}
