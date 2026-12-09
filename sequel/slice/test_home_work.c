#include "home_day.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr,"work practice %u: %s\n",__LINE__,#x); exit(1); } } while (0)

static void ready_members(HoofHome *home)
{
    home->funds=60; home->food=5;
    for(unsigned i=0;i<home->count;i++) {
        HoofHomeMember *m=&home->members[i];
        m->hunger=m->energy=m->social=m->health=80;
    }
}

static void choose_work(HoofHomeScene *scene,const HoofSlice *s,int direction)
{
    CHECK(hoof_home_scene_begin(scene,s));
    hoof_home_scene_page(scene,direction);
    if(direction>0) {
        CHECK(scene->section==HOOF_HOME_PANTRY);
        hoof_home_scene_page(scene,1);
    }
    CHECK(scene->section==HOOF_HOME_WORK_PAGE && scene->choice==0);
}

static void slice_effects(const HoofSlice *fixture)
{
    static const struct { uint8_t before,after,wage; } proficiency[]={
        {0,10,8},{19,29,9},{20,30,9},{30,40,10},{39,49,10},
        {80,90,12},{90,100,13},{91,100,13},{99,100,13}
    };
    for(unsigned actor=0;actor<2;actor++) for(unsigned n=0;n<sizeof proficiency/sizeof proficiency[0];n++) {
        HoofSlice s=*fixture,before,loaded;
        HoofHomeScene scene={0};
        uint8_t wire[HOOF_SLICE_WIRE];
        if(actor) CHECK(hoof_slice_act(&s,HOOF_ACT_SWITCH,s.world.campaign.serial+1u));
        ready_members(&s.world.home);
        s.world.home.funds=6;
        s.world.home.members[actor].wage_skill=proficiency[n].before;
        before=s;
        choose_work(&scene,&s,n&1?1:-1);
        CHECK(!memcmp(&s,&before,sizeof s));
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_WORK_PRACTICE);
        CHECK(s.world.home.day==1 && s.world.campaign.serial==before.world.campaign.serial+1u);
        CHECK(s.world.home.funds==9 && s.world.home.food==7 && s.world.home.materials==6);
        const HoofHomeMember *a=&s.world.home.members[actor],*b=&s.world.home.members[1u-actor];
        CHECK(a->wage_skill==proficiency[n].after && a->action==HOOF_HOME_RESEARCH && a->peer==HOOF_NONE);
        CHECK(a->hunger==68 && a->energy==58 && a->social==72 && a->health==80);
        CHECK(b->wage_skill==before.world.home.members[1u-actor].wage_skill && b->action==HOOF_HOME_WORK);
        CHECK(b->hunger==68 && b->energy==52 && b->social==72 && b->health==80 && b->peer==HOOF_NONE);
        CHECK(!memcmp(&s.world.campaign.life,&before.world.campaign.life,sizeof s.world.campaign.life));
        CHECK(!memcmp(&s.world.campaign.research,&before.world.campaign.research,sizeof s.world.campaign.research));
        CHECK(!memcmp(&s.world.campaign.skills,&before.world.campaign.skills,sizeof s.world.campaign.skills));
        CHECK(!memcmp(s.people,before.people,sizeof s.people));
        CHECK(!memcmp(&s.score,&before.score,sizeof s.score) && !memcmp(&s.relief,&before.relief,sizeof s.relief));
        CHECK(s.flags==before.flags && s.watch_signature==before.watch_signature && s.watch_confirmed==before.watch_confirmed);
        CHECK(hoof_slice_encode(&s,s.world.generation,wire,sizeof wire));
        CHECK(!memcmp(wire+460,"HFX5",4) && !memcmp(wire+492,(uint8_t[16]){0},16));
        CHECK(hoof_slice_decode(&loaded,wire,sizeof wire));
        CHECK(!memcmp(&loaded.world.home,&s.world.home,sizeof s.world.home));
        before=s;
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NONE);
        CHECK(!hoof_slice_act(&s,HOOF_ACT_WORK_PRACTICE,s.world.campaign.serial));
        CHECK(!memcmp(&s,&before,sizeof s));
        /* Loading cannot add practice or wages. A later real routine uses
         * the saved proficiency, including no-raise and near-cap cases. */
        CHECK(hoof_slice_act(&loaded,HOOF_ACT_REST,loaded.world.campaign.serial+1u));
        CHECK(loaded.world.home.day==2 && loaded.world.home.funds==18u+proficiency[n].wage);
        CHECK(loaded.world.home.members[actor].action==HOOF_HOME_WORK);
        CHECK(loaded.world.home.members[actor].wage_skill==proficiency[n].after);
        CHECK(loaded.world.home.members[actor].energy==30 && loaded.world.home.members[1u-actor].energy==24);
    }
}

static void refusal_and_other_activities(const HoofSlice *fixture)
{
    for(unsigned reason=0;reason<12;reason++) {
        HoofHome h=fixture->world.home,old;
        HoofCampaign c=fixture->world.campaign,prior;
        ready_members(&h);
        HoofHomeMember *a=&h.members[0];
        if(reason==0) h.funds=5; /* The other adult's later wage cannot pay the opening fee. */
        if(reason==1) a->wage_skill=100;
        if(reason==2) a->hunger=56;
        if(reason==3) a->energy=54;
        if(reason==4) a->health=34;
        if(reason==5) a->flags=HOOF_HOME_ADULT|HOOF_HOME_JOB;
        if(reason==6) a->flags=HOOF_HOME_PRESENT;
        if(reason==7) a->flags=HOOF_HOME_PRESENT|HOOF_HOME_ADULT;
        if(reason==8) c.life.actor=9;
        if(reason==9) CHECK(hoof_campaign_death(&c,c.serial+1u,c.life.actor,1)!=HOOF_IGNORED);
        if(reason==10) h.day=UINT32_MAX;
        if(reason==11) h.count=0;
        old=h; prior=c;
        CHECK(!hoof_home_day_plan(&h,&c,h.day+1u,HOOF_PROJECTS,HOOF_HOME_PLAN_WORK_PRACTICE));
        CHECK(!memcmp(&h,&old,sizeof h) && !memcmp(&c,&prior,sizeof c));
    }
    HoofHome h=fixture->world.home;
    HoofCampaign c=fixture->world.campaign,prior=c;
    ready_members(&h);
    h.members[0].hunger=57; h.members[0].energy=55; h.members[0].health=35;
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_SURVEY,HOOF_HOME_PLAN_WORK_PRACTICE));
    CHECK(h.members[0].hunger==45 && h.members[0].energy==33 && h.members[0].health==35);
    CHECK(h.members[0].action==HOOF_HOME_RESEARCH && h.members[0].wage_skill==30);
    CHECK(!memcmp(&c,&prior,sizeof c)); /* No institutional work or supplies credit. */
    h=fixture->world.home; ready_members(&h); h.funds=HOOF_HOME_FUNDS_MAX;
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_WORK_PRACTICE));
    CHECK(h.funds==HOOF_HOME_FUNDS_MAX-6u && h.members[1].action==HOOF_HOME_IDLE);
    /* Other members still use real food and their own featured activity. */
    h=fixture->world.home; ready_members(&h); h.members[1].hunger=40;
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_WORK_PRACTICE));
    CHECK(h.funds==54 && h.food==4 && h.members[1].action==HOOF_HOME_EAT && h.members[1].hunger==68);
    CHECK(h.members[0].wage_skill==30 && h.members[1].wage_skill==30);
    h=fixture->world.home; ready_members(&h); h.members[1].hunger=40; h.food=0;
    CHECK(hoof_home_day_plan(&h,&c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_WORK_PRACTICE));
    CHECK(h.funds==42 && h.food==2 && h.members[1].action==HOOF_HOME_SHOP);
    CHECK(h.members[0].action==HOOF_HOME_RESEARCH && h.members[0].wage_skill==30);
}

static void scene_guards(const HoofSlice *fixture)
{
    for(unsigned mode=0;mode<7;mode++) {
        HoofSlice s=*fixture,before;
        HoofHomeScene scene={0};
        choose_work(&scene,&s,mode&1?1:-1);
        if(mode==0) hoof_home_scene_leave(&scene);
        if(mode==1) hoof_home_scene_pick(&scene,-1);
        if(mode==2) ++s.world.campaign.serial;
        if(mode==3) CHECK(hoof_slice_act(&s,HOOF_ACT_SWITCH,s.world.campaign.serial+1u));
        if(mode==4) s.world.home.funds=5;
        if(mode==5) scene.section=HOOF_HOME_SECTIONS;
        if(mode==6) scene.choice=2;
        before=s;
        int result=hoof_home_scene_commit(&scene,&s);
        CHECK(result==(mode==0?HOOF_HOME_SCENE_NONE:mode==1?HOOF_HOME_SCENE_CANCEL:
                       mode==4?HOOF_HOME_SCENE_NEEDS:HOOF_HOME_SCENE_STALE));
        CHECK(!memcmp(&s,&before,sizeof s));
    }
    HoofSlice s=*fixture,before;
    HoofHomeScene scene={0};
    choose_work(&scene,&s,-1);
    hoof_home_scene_page(&scene,1);
    CHECK(scene.section==HOOF_HOME_TOGETHER && scene.choice==HOOF_HOME_CHOICE_SUPPER);
    hoof_home_scene_page(&scene,1); hoof_home_scene_page(&scene,-1);
    CHECK(scene.section==HOOF_HOME_TOGETHER);
    s.world.campaign.serial=UINT32_MAX; before=s;
    CHECK(!hoof_slice_act(&s,HOOF_ACT_WORK_PRACTICE,0));
    CHECK(!memcmp(&s,&before,sizeof s));
    hoof_slice_new(&s); before=s;
    CHECK(!hoof_home_scene_begin(&scene,&s));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_WORK_PRACTICE,1));
    CHECK(!memcmp(&s,&before,sizeof s));
}

int main(int argc,char **argv)
{
    HoofHome home={0};
    HoofCampaign campaign, prior;
    HoofLegacy skills={{4,11,7,3}};
    CHECK(hoof_campaign_new(&campaign,1,&skills));
    prior=campaign;
    home.funds=60; home.food=5; home.materials=6; home.count=2;
    for(unsigned i=0;i<2;i++) {
        HoofHomeMember *m=&home.members[i];
        m->id=i; m->peer=HOOF_NONE;
        m->flags=HOOF_HOME_PRESENT|HOOF_HOME_ADULT|HOOF_HOME_JOB;
        m->hunger=m->energy=m->social=m->health=80;
        m->wage_skill=(uint8_t)(20+10*i);
    }
    /* A real work-practice day must replace the selected adult's wage,
     * spend its opening fee and improve that adult's later earned wage.
     * The fee cannot be paid by the other adult's later wage. */
    CHECK(hoof_home_day_plan(&home,&campaign,1,HOOF_PROJECTS,HOOF_HOME_PLAN_WORK_PRACTICE));
    CHECK(home.day==1 && home.funds==63 && home.food==5 && home.materials==6);
    CHECK(home.members[0].action==HOOF_HOME_WORK && home.members[0].wage_skill==20);
    CHECK(home.members[0].hunger==68 && home.members[0].energy==52 &&
          home.members[0].social==72 && home.members[0].health==80);
    CHECK(home.members[1].action==HOOF_HOME_RESEARCH && home.members[1].wage_skill==40);
    CHECK(home.members[1].hunger==68 && home.members[1].energy==58 &&
          home.members[1].social==72 && home.members[1].health==80);
    CHECK(home.members[0].peer==HOOF_NONE && home.members[1].peer==HOOF_NONE);
    CHECK(!memcmp(&campaign,&prior,sizeof campaign));
    CHECK(hoof_home_day(&home,&campaign,2,HOOF_PROJECTS));
    CHECK(home.funds==82 && home.food==5 && home.day==2);
    CHECK(home.members[0].action==HOOF_HOME_WORK && home.members[1].action==HOOF_HOME_WORK);
    CHECK(home.members[0].energy==24 && home.members[1].energy==30);
    CHECK(home.members[1].wage_skill==40 && home.members[0].wage_skill==20);
    FILE *input=argc==2?fopen(argv[1],"rb"):NULL;
    uint8_t wire[HOOF_SLICE_WIRE];
    HoofSlice fixture;
    CHECK(input);
    CHECK(fread(wire,1,sizeof wire,input)==sizeof wire && fgetc(input)==EOF);
    fclose(input);
    CHECK(hoof_slice_decode(&fixture,wire,sizeof wire));
    CHECK(fixture.relief.stage==HOOF_RELIEF_FILED && fixture.world.home.day==0);
    slice_effects(&fixture);
    refusal_and_other_activities(&fixture);
    scene_guards(&fixture);
    printf("Hoof work practice: %u checks passed\n",checks);
    return 0;
}
