#include "home_day.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"expanded plans %u: %s\n",__LINE__,#e); exit(1); } } while(0)

static void prepared(HoofSlice *s,const HoofSlice *fixture,unsigned actor)
{
    *s=*fixture;
    if(actor) CHECK(hoof_slice_act(s,HOOF_ACT_SWITCH,s->world.campaign.serial+1u));
    s->world.home.funds=80; s->world.home.food=6;
    for(unsigned i=0;i<2;i++) {
        HoofHomeMember *m=&s->world.home.members[i];
        m->hunger=m->energy=m->social=m->health=80;
        m->wage_skill=(uint8_t)(i==actor?20:40);
    }
    CHECK(hoof_slice_valid(s));
}

static void walk(HoofSlice *s,int x,int y)
{
    while(s->x!=x) CHECK(hoof_slice_move(s,s->x<x?4:-4,0));
    while(s->y!=y) CHECK(hoof_slice_move(s,0,s->y<y?4:-4));
    CHECK(hoof_slice_valid(s));
}

static void round_trip(const HoofSlice *s,const HoofSlice *before)
{
    uint8_t wire[512],again[512];
    HoofSlice loaded;
    CHECK(hoof_slice_encode(s,3,wire,sizeof wire));
    CHECK(!memcmp(wire+460,"HFX5",4)&&!memcmp(wire+492,(uint8_t[16]){0},16));
    CHECK(hoof_slice_decode(&loaded,wire,sizeof wire));
    CHECK(!memcmp(&loaded.world.home,&s->world.home,sizeof s->world.home));
    CHECK(hoof_slice_encode(&loaded,3,again,sizeof again)&&!memcmp(wire,again,sizeof wire));
    CHECK(s->flags==before->flags&&!memcmp(&s->score,&before->score,sizeof s->score));
    CHECK(!memcmp(&s->relief,&before->relief,sizeof s->relief));
    CHECK(!memcmp(&s->world.campaign.life,&before->world.campaign.life,sizeof s->world.campaign.life));
    CHECK(!memcmp(&s->world.campaign.research,&before->world.campaign.research,sizeof s->world.campaign.research));
    CHECK(!memcmp(&s->world.campaign.skills,&before->world.campaign.skills,sizeof s->world.campaign.skills));
    CHECK(!memcmp(s->people,before->people,sizeof s->people));
}

static void successful_days(const HoofSlice *fixture)
{
    static const struct { HoofSliceAction action; unsigned section,choice,result,funds,food,energy,activity; } plans[]={
        {HOOF_ACT_SHIFT,HOOF_HOME_DESK,0,HOOF_HOME_SCENE_SHIFT,99,8,52,HOOF_HOME_WORK},
        {HOOF_ACT_BULK_SHOP,HOOF_HOME_MARKET,1,HOOF_HOME_SCENE_BULK_SHOP,60,14,65,HOOF_HOME_SHOP},
        {HOOF_ACT_PERSONAL_CARE,HOOF_HOME_MORE,0,HOOF_HOME_SCENE_PERSONAL_CARE,90,7,100,HOOF_HOME_REST},
        {HOOF_ACT_LEARN,HOOF_HOME_MORE,1,HOOF_HOME_SCENE_LEARN,80,8,58,HOOF_HOME_RESEARCH},
        {HOOF_ACT_OUTING,HOOF_HOME_MORE,2,HOOF_HOME_SCENE_OUTING,80,8,56,HOOF_HOME_SOCIAL}
    };
    for(unsigned who=0;who<2;who++) for(unsigned p=0;p<sizeof plans/sizeof plans[0];p++) {
        HoofSlice s,before,preview;
        HoofHomeScene scene={0},selection;
        prepared(&s,fixture,who);
        if(plans[p].section==HOOF_HOME_MARKET) walk(&s,640,736);
        if(plans[p].section==HOOF_HOME_DESK) walk(&s,1248,864);
        CHECK(hoof_home_scene_begin_at(&scene,&s,plans[p].section));
        for(unsigned c=0;c<plans[p].choice;c++) hoof_home_scene_pick(&scene,1);
        CHECK(hoof_home_scene_action(&scene)==plans[p].action);
        before=s; preview=s; selection=scene;
        CHECK(hoof_home_scene_commit(&selection,&preview)==(int)plans[p].result);
        CHECK(!memcmp(&s,&before,sizeof s));
        CHECK(hoof_home_scene_commit(&scene,&s)==(int)plans[p].result);
        CHECK(!memcmp(&s,&preview,sizeof s));
        CHECK(s.world.home.day==1&&s.world.campaign.serial==before.world.campaign.serial+1u);
        CHECK(s.world.home.funds==plans[p].funds&&s.world.home.food==plans[p].food&&s.world.home.materials==6);
        HoofHomeMember *a=&s.world.home.members[who],*b=&s.world.home.members[1u-who];
        CHECK(a->energy==plans[p].energy&&a->action==plans[p].activity);
        CHECK(a->flags==before.world.home.members[who].flags&&b->flags==7);
        CHECK(a->hunger==(p==2?100:68)&&a->health==(p==2?84:80));
        CHECK(a->social==(p==3?84:p==4?100:72));
        CHECK(a->wage_skill==(p==3?30:20)&&b->wage_skill==40);
        CHECK(b->hunger==68&&b->health==80);
        CHECK(b->action==(p==3?HOOF_HOME_RESEARCH:p==4?HOOF_HOME_SOCIAL:HOOF_HOME_WORK));
        CHECK(b->energy==(p==3?58:p==4?56:52));
        CHECK(a->peer==(p==4?1u-who:HOOF_NONE)&&b->peer==(p==4?who:HOOF_NONE));
        round_trip(&s,&before);
        before=s;
        CHECK(hoof_home_scene_commit(&scene,&s)==HOOF_HOME_SCENE_NONE);
        CHECK(!hoof_slice_act(&s,plans[p].action,s.world.campaign.serial));
        CHECK(!memcmp(&s,&before,sizeof s));
    }
}

static void model_boundaries(const HoofSlice *fixture)
{
    static const unsigned plans[]={HOOF_HOME_PLAN_SHIFT,HOOF_HOME_PLAN_LEARN,HOOF_HOME_PLAN_PERSONAL_CARE,
        HOOF_HOME_PLAN_OUTING,HOOF_HOME_PLAN_BULK_SHOP};
    for(unsigned p=0;p<5;p++) for(unsigned reason=0;reason<8;reason++) {
        HoofSlice s; prepared(&s,fixture,0);
        HoofHome *h=&s.world.home; HoofCampaign *c=&s.world.campaign;
        if(reason==0) h->members[0].flags&=(uint8_t)~HOOF_HOME_PRESENT;
        if(reason==1) h->members[0].flags=HOOF_HOME_PRESENT;
        if(reason==2) c->life.actor=42;
        if(reason==3) h->day=UINT32_MAX;
        if(reason==4) CHECK(hoof_campaign_death(c,c->serial+1u,c->life.actor,1)!=HOOF_IGNORED);
        if(reason==5) {
            if(p==2) h->food=0;
            else if(p==4) h->funds=29;
            else h->members[0].energy=54;
        }
        if(reason==6) {
            if(p==0) h->funds=HOOF_HOME_FUNDS_MAX-8u;
            if(p==1) h->members[1].wage_skill=39;
            if(p==2) h->count=0;
            if(p==3) h->members[1].hunger=46;
            if(p==4) h->food=94;
        }
        if(reason==7) {
            if(p==0) h->members[0].hunger=56;
            if(p==1) h->members[0].wage_skill=40;
            if(p==2) h->members[0].id=42;
            if(p==3) h->members[1].energy=54;
            if(p==4) h->members[0].health=34;
        }
        HoofHome old=*h; HoofCampaign prior=*c;
        CHECK(!hoof_home_day_plan(h,c,h->day+1u,HOOF_PROJECTS,plans[p]));
        CHECK(!memcmp(h,&old,sizeof old)&&!memcmp(c,&prior,sizeof prior));
    }
    HoofSlice s; prepared(&s,fixture,0);
    HoofHome *h=&s.world.home; HoofCampaign *c=&s.world.campaign;
    h->funds=HOOF_HOME_FUNDS_MAX-9u; h->members[0].hunger=57; h->members[0].energy=55; h->members[0].health=35;
    CHECK(hoof_home_day_plan(h,c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_SHIFT));
    CHECK(h->funds==HOOF_HOME_FUNDS_MAX&&h->members[0].action==HOOF_HOME_WORK&&h->members[0].energy==27);
    CHECK(h->members[1].action==HOOF_HOME_IDLE); /* No truncated second wage. */
    prepared(&s,fixture,0); h->funds=30; h->food=93; h->members[0].energy=40; h->members[0].health=35;
    CHECK(hoof_home_day_plan(h,c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_BULK_SHOP));
    CHECK(h->food==99&&h->funds==10&&h->members[0].energy==25);
    prepared(&s,fixture,0); h->funds=30; h->food=0; h->members[1].hunger=40;
    CHECK(hoof_home_day_plan(h,c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_BULK_SHOP));
    CHECK(h->food==5&&h->funds==0&&h->members[1].action==HOOF_HOME_EAT);
    prepared(&s,fixture,0); h->food=1; h->members[0].hunger=h->members[0].energy=0; h->members[0].health=1;
    CHECK(hoof_home_day_plan(h,c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_PERSONAL_CARE));
    CHECK(h->food==0&&h->members[0].hunger==40&&h->members[0].energy==35&&h->members[0].health==4);
    CHECK(h->members[1].action==HOOF_HOME_WORK&&h->funds==90);
    prepared(&s,fixture,0); h->food=h->funds=0; h->members[0].hunger=h->members[1].hunger=47;
    h->members[0].energy=h->members[1].energy=55;
    CHECK(hoof_home_day_plan(h,c,1,HOOF_PROJECTS,HOOF_HOME_PLAN_OUTING));
    CHECK(h->food==0&&h->funds==0&&h->members[0].energy==31&&h->members[1].hunger==35);
    for(unsigned skill=30;skill<100;skill++) {
        prepared(&s,fixture,0); h->members[0].wage_skill=(uint8_t)skill;
        h->members[1].wage_skill=(uint8_t)(skill<40?40:skill+1);
        h->members[0].hunger=h->members[1].hunger=57;
        h->members[0].energy=h->members[1].energy=55;
        unsigned target=skill<40?40:skill+1;
        CHECK(hoof_home_day_plan(h,c,1,HOOF_SURVEY,HOOF_HOME_PLAN_LEARN));
        CHECK(h->members[0].wage_skill==target&&h->members[1].wage_skill==target);
        CHECK(h->funds==80&&h->members[0].energy==33&&h->members[1].energy==33);
        CHECK(!memcmp(&c->research,&fixture->world.campaign.research,sizeof c->research));
    }
}

static void scene_and_location_guards(const HoofSlice *fixture)
{
    static const unsigned sections[]={HOOF_HOME_MORE,HOOF_HOME_MARKET,HOOF_HOME_DESK,
        HOOF_HOME_KITCHEN,HOOF_HOME_JOBS};
    for(unsigned p=0;p<sizeof sections/sizeof sections[0];p++) for(unsigned reason=0;reason<6;reason++) {
        HoofSlice s; prepared(&s,fixture,0);
        if(hoof_home_scene_place(sections[p])==HOOF_PLACE_MARKET) walk(&s,640,736);
        if(hoof_home_scene_place(sections[p])==HOOF_PLACE_LAB) walk(&s,1248,864);
        HoofHomeScene scene={0};
        CHECK(hoof_home_scene_begin_at(&scene,&s,sections[p]));
        if(reason==0) hoof_home_scene_leave(&scene);
        if(reason==1) hoof_home_scene_pick(&scene,-1);
        if(reason==2) ++s.world.campaign.serial;
        if(reason==3) walk(&s,s.x+80,s.y);
        if(reason==4) scene.choice=99;
        if(reason==5) scene.section=HOOF_HOME_SECTIONS;
        HoofSlice before=s;
        int result=hoof_home_scene_commit(&scene,&s);
        if(result!=(reason==0?HOOF_HOME_SCENE_NONE:reason==1?HOOF_HOME_SCENE_CANCEL:HOOF_HOME_SCENE_STALE))
            fprintf(stderr,"scene section %u reason %u result %d place %u at %u,%u\n",sections[p],reason,result,(unsigned)hoof_slice_near(&s),s.x,s.y);
        CHECK(result==(reason==0?HOOF_HOME_SCENE_NONE:
              reason==1?HOOF_HOME_SCENE_CANCEL:HOOF_HOME_SCENE_STALE));
        CHECK(!memcmp(&s,&before,sizeof s));
    }
    HoofSlice s; prepared(&s,fixture,0);
    HoofSlice before=s;
    CHECK(!hoof_slice_act(&s,HOOF_ACT_SHIFT,s.world.campaign.serial+1u));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_BULK_SHOP,s.world.campaign.serial+1u));
    CHECK(!memcmp(&s,&before,sizeof s));
    walk(&s,640,736);
    before=s;
    CHECK(!hoof_slice_act(&s,HOOF_ACT_LEARN,s.world.campaign.serial+1u));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_PERSONAL_CARE,s.world.campaign.serial+1u));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_OUTING,s.world.campaign.serial+1u));
    CHECK(!memcmp(&s,&before,sizeof s));
    CHECK(hoof_slice_act(&s,HOOF_ACT_SHOP,s.world.campaign.serial+1u));
    CHECK(s.world.home.members[0].flags==6&&s.world.home.members[0].action==HOOF_HOME_SHOP);
    walk(&s,640,864); walk(&s,1248,864);
    for(unsigned i=0;i<2;i++) s.world.home.members[i].hunger=s.world.home.members[i].energy=80;
    CHECK(hoof_slice_act(&s,HOOF_ACT_WORK_PRACTICE,s.world.campaign.serial+1u));
    CHECK(s.world.home.members[0].flags==6&&s.world.home.members[0].action==HOOF_HOME_RESEARCH);
    CHECK(s.world.home.members[0].wage_skill==30&&hoof_slice_valid(&s));
    hoof_slice_new(&s); walk(&s,640,736); before=s;
    HoofHomeScene scene={0};
    CHECK(!hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_MARKET));
    CHECK(!hoof_slice_act(&s,HOOF_ACT_BULK_SHOP,s.world.campaign.serial+1u));
    CHECK(!memcmp(&s,&before,sizeof s));
}

static void station_boundaries(const HoofSlice *fixture)
{
    HoofSlice s,before;
    for(unsigned a=HOOF_ACT_SOUP;a<=HOOF_ACT_LEAD;a++) {
        HoofSliceAction action=(HoofSliceAction)a;
        int lab=a>=HOOF_ACT_CATALOG;
        for(unsigned gate=0;gate<3;gate++) {
            if(gate==2) hoof_slice_new(&s);
            else prepared(&s,fixture,0);
            s.world.home.members[0].wage_skill=100;
            if(gate) {
                if((gate==2)==lab) walk(&s,1248,864);
                else walk(&s,640,736);
            }
            before=s;
            CHECK(!hoof_slice_act(&s,action,s.world.campaign.serial+1u));
            CHECK(!memcmp(&s,&before,sizeof s));
        }
    }

    /* Check every proficiency, including old saves with uneven skills. */
    for(unsigned j=0;j<3;j++) {
        static const unsigned wage[]={4,13,20},energy[]={55,65,75},cost[]={12,22,30};
        unsigned minimum=40u*j,cap=j==2?100u:minimum+40u;
        for(unsigned skill=0;skill<=100;skill++) {
            prepared(&s,fixture,0);
            HoofHome *h=&s.world.home;
            HoofHomeMember *m=&h->members[0];
            m->wage_skill=(uint8_t)skill;
            m->energy=(uint8_t)energy[j]; m->hunger=57; m->health=35;
            h->funds=HOOF_HOME_FUNDS_MAX-wage[j];
            before=s;
            int ok=hoof_home_day_plan(h,&s.world.campaign,1,HOOF_SURVEY,HOOF_HOME_PLAN_CATALOG+j);
            CHECK(ok==(skill>=minimum));
            if(!ok) { CHECK(!memcmp(&s,&before,sizeof s)); continue; }
            unsigned target=skill>=cap?skill:skill+5u>cap?cap:skill+5u;
            CHECK(m->wage_skill==target&&m->energy==energy[j]-10u-cost[j]);
            CHECK(h->funds==HOOF_HOME_FUNDS_MAX&&m->action==HOOF_HOME_WORK);
            CHECK(!memcmp(&s.world.campaign,&before.world.campaign,sizeof s.world.campaign));
        }
        for(unsigned reason=0;reason<5;reason++) {
            prepared(&s,fixture,0);
            HoofHome *h=&s.world.home;
            HoofHomeMember *m=&h->members[0];
            m->wage_skill=100;
            if(reason==0) m->energy=(uint8_t)(energy[j]-1);
            if(reason==1) m->hunger=56;
            if(reason==2) m->health=34;
            if(reason==3) h->funds=HOOF_HOME_FUNDS_MAX-wage[j]+1u;
            if(reason==4) m->flags=HOOF_HOME_ADULT|HOOF_HOME_PRESENT;
            before=s;
            CHECK(!hoof_home_day_plan(h,&s.world.campaign,1,HOOF_PROJECTS,HOOF_HOME_PLAN_CATALOG+j));
            CHECK(!memcmp(&s,&before,sizeof s));
        }
    }

    /* Neither empty pockets nor exhaustion prevent the shelter meal. */
    for(unsigned who=0;who<2;who++) {
        prepared(&s,fixture,who);
        walk(&s,640,736);
        HoofHome *h=&s.world.home;
        h->food=h->funds=0;
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&h->members[i];
            m->hunger=m->energy=m->health=m->social=0;
        }
        before=s;
        CHECK(hoof_slice_act(&s,HOOF_ACT_TWO_SOUPS,s.world.campaign.serial+1u));
        CHECK(!h->funds&&h->food==2&&h->day==1);
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&h->members[i];
            CHECK(m->hunger==50&&m->energy==20&&m->health==8&&m->social==15);
            CHECK(m->action==HOOF_HOME_EAT&&m->flags==(i==who?6:7));
        }
        round_trip(&s,&before);
    }
    prepared(&s,fixture,0);
    HoofHome *h=&s.world.home;
    h->funds=5; h->members[0].hunger=h->members[0].health=h->members[0].energy=0;
    CHECK(hoof_home_day_plan(h,&s.world.campaign,1,HOOF_PROJECTS,HOOF_HOME_PLAN_SOUP));
    CHECK(h->funds==10&&h->food==6&&h->members[0].health==8&&h->members[0].energy==20);
    prepared(&s,fixture,0);
    h->food=0; h->funds=9;
    CHECK(hoof_home_day_plan(h,&s.world.campaign,1,HOOF_PROJECTS,HOOF_HOME_PLAN_TWO_SOUPS));
    CHECK(!h->funds&&!h->food&&h->members[1].social==87);
    prepared(&s,fixture,0);
    h->funds=h->food=0; h->members[0].energy=40; h->members[1].hunger=30;
    CHECK(hoof_home_day_plan(h,&s.world.campaign,1,HOOF_PROJECTS,HOOF_HOME_PLAN_STOCK));
    CHECK(!h->funds&&h->food==1&&h->members[0].energy==12&&h->members[1].action==HOOF_HOME_EAT);
}

/* Town desks (town.h): the grocer sells the market's provisions, the
 * clinic hosts a personal care day; nothing else opens there. */
static void town_desks(const HoofSlice *fixture)
{
    HoofSlice s=*fixture;
    HoofHomeScene scene={0};
    CHECK(s.relief.stage==HOOF_RELIEF_FILED);
    walk(&s,s.x,864);
    walk(&s,2816,864);
    walk(&s,2816,800);
    CHECK(hoof_town_desk(s.x,s.y)==HOOF_DESK_GROCER&&hoof_slice_near(&s)==HOOF_PLACE_NONE);
    CHECK(hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_MARKET));
    CHECK(!hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_DESK)&&!hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_KITCHEN));
    HoofSlice t=s;
    CHECK(!hoof_slice_act(&t,HOOF_ACT_SOUP,t.world.campaign.serial+1u));
    CHECK(!hoof_slice_act(&t,HOOF_ACT_PERSONAL_CARE,t.world.campaign.serial+1u));
    CHECK(hoof_slice_act(&t,HOOF_ACT_SHOP,t.world.campaign.serial+1u)&&t.world.home.day==s.world.home.day+1u);
    walk(&s,2000,800);
    CHECK(hoof_town_desk(s.x,s.y)==HOOF_DESK_CLINIC);
    CHECK(hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_MORE)&&!hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_MARKET));
    t=s;
    CHECK(!hoof_slice_act(&t,HOOF_ACT_SHOP,t.world.campaign.serial+1u));
    CHECK(hoof_slice_act(&t,HOOF_ACT_PERSONAL_CARE,t.world.campaign.serial+1u)&&t.world.home.day==s.world.home.day+1u);
}

/* Every outer district's desk is reachable on foot from home, opens only
 * its own page, and each listed job commits there and nowhere else. */
static void outer_desks(const HoofSlice *fixture)
{
    enum { STEP=16, W=HOOF_TOWN_W*HOOF_TOWN_CELL/STEP, H=HOOF_TOWN_H*HOOF_TOWN_CELL/STEP };
    static uint8_t seen[H][W];
    static uint16_t queue[W*H][2];
    unsigned head=0,tail=0,helped=0;
    HoofSlice s; prepared(&s,fixture,0);
    int ox=s.x%STEP,oy=s.y%STEP;
    queue[tail][0]=(uint16_t)(s.x/STEP); queue[tail++][1]=(uint16_t)(s.y/STEP);
    seen[s.y/STEP][s.x/STEP]=1;
    while(head<tail) {
        static const int way[4][2]={{4,0},{-4,0},{0,4},{0,-4}};
        int cx=queue[head][0],cy=queue[head][1]; ++head;
        for(unsigned d=0;d<4;d++) {
            int nx=cx+way[d][0]/4,ny=cy+way[d][1]/4,ok=1;
            if(nx<0||ny<0||nx>=W||ny>=H||seen[ny][nx]) continue;
            s.x=(uint16_t)(cx*STEP+ox); s.y=(uint16_t)(cy*STEP+oy);
            for(unsigned k=0;k<STEP/4&&ok;k++) ok=hoof_slice_move(&s,way[d][0],way[d][1]);
            if(!ok) continue;
            seen[ny][nx]=1; queue[tail][0]=(uint16_t)nx; queue[tail++][1]=(uint16_t)ny;
        }
    }
    unsigned districts=0;
    for(int desk=HOOF_DESK_TOWN_FIRST;desk<HOOF_DESKS;desk++) {
        int x,y,near=0;
        CHECK(hoof_town_desk_spot(desk,&x,&y)&&hoof_town_desk(x,y)==desk);
        districts|=1u<<hoof_town_district(x,y);
        for(int r=0;r<H;r++) for(int c=0;c<W;c++) if(seen[r][c]&&hoof_town_desk(c*STEP+ox,r*STEP+oy)==desk) ++near;
        CHECK(near>=8);
        for(unsigned choice=0;choice<HOOF_DESK_ACTIONS;choice++) for(unsigned day=0;day<12;day++) for(unsigned who=0;who<2;who++) {
            HoofSliceAction action=hoof_desk_action(desk,choice);
            HoofHomeScene scene={0};
            HoofSlice before,plain;
            if(action==HOOF_ACT_SWITCH) { CHECK(choice>1); continue; }
            prepared(&s,fixture,who);
            for(unsigned i=0;i<2;i++) s.world.home.members[i].wage_skill=90;
            s.world.home.day=day;
            s.x=(uint16_t)x; s.y=(uint16_t)y;
            s.world.home.members[who].flags&=(uint8_t)~HOOF_HOME_PRESENT; /* out walking */
            CHECK(hoof_slice_valid(&s));
            for(unsigned page=0;page<HOOF_HOME_PAGES;page++) if(page!=HOOF_HOME_TOWN)
                CHECK(!hoof_home_scene_begin_at(&scene,&s,page));
            CHECK(hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_TOWN)&&scene.desk==desk);
            hoof_home_scene_page(&scene,1); hoof_home_scene_more(&scene);
            CHECK(scene.section==HOOF_HOME_TOWN);
            unsigned count=hoof_home_scene_count(&scene);
            for(unsigned c=0;c<count;c++) hoof_home_scene_pick(&scene,1);
            CHECK(!scene.choice);
            hoof_home_scene_pick(&scene,-1);
            CHECK(hoof_home_scene_action(&scene)==HOOF_ACT_SWITCH);
            hoof_home_scene_pick(&scene,1);
            for(unsigned c=0;c<choice;c++) hoof_home_scene_pick(&scene,1);
            CHECK(hoof_home_scene_action(&scene)==action);
            /* Moved to another desk with the page open: nothing happens. */
            before=s;
            HoofHomeScene moved=scene;
            int fx,fy;
            CHECK(hoof_town_desk_spot(desk==HOOF_DESK_CHAPEL?HOOF_DESK_FERRY:HOOF_DESK_CHAPEL,&fx,&fy));
            s.x=(uint16_t)fx; s.y=(uint16_t)fy; plain=s;
            CHECK(hoof_home_scene_commit(&moved,&s)==HOOF_HOME_SCENE_STALE&&!memcmp(&s,&plain,sizeof s));
            s=before;
            /* The plan's own result, plus the card's pay and nothing else. */
            int help=hoof_slice_help(&s)==desk;
            CHECK(!!scene.help==help);
            plain=s;
            plain.world.home.members[who].flags|=HOOF_HOME_PRESENT;
            static const uint8_t plan[]={HOOF_HOME_PLAN_SHOP,HOOF_HOME_PLAN_WORK_PRACTICE,HOOF_HOME_PLAN_SHIFT,
                HOOF_HOME_PLAN_LEARN,HOOF_HOME_PLAN_PERSONAL_CARE,HOOF_HOME_PLAN_OUTING,HOOF_HOME_PLAN_BULK_SHOP,
                HOOF_HOME_PLAN_SOUP,HOOF_HOME_PLAN_TWO_SOUPS,HOOF_HOME_PLAN_STOCK,HOOF_HOME_PLAN_CATALOG,
                HOOF_HOME_PLAN_MAP,HOOF_HOME_PLAN_LEAD};
            CHECK(hoof_home_day_plan(&plain.world.home,&plain.world.campaign,day+1u,HOOF_PROJECTS,plan[action-HOOF_ACT_SHOP]));
            CHECK(hoof_home_scene_success(hoof_home_scene_commit(&scene,&s)));
            CHECK(s.world.home.funds==plain.world.home.funds+(help&&hoof_desk_works(action)?HOOF_HELP_PAY:0u));
            CHECK(s.world.home.food==plain.world.home.food+(hoof_slice_kitchen_return(&s)?2u:0u));
            CHECK(!(s.world.home.members[who].flags&HOOF_HOME_PRESENT)&&s.x==x&&s.y==y);
            CHECK(s.world.home.day==day+1u&&hoof_slice_valid(&s));
            helped+=help&&hoof_desk_works(action);
            round_trip(&s,&before);
            /* No room for the card's pay is a refusal, never a short payment. */
            if(help&&hoof_desk_works(action)) {
                s=before; s.world.home.funds=HOOF_HOME_FUNDS_MAX-HOOF_HELP_PAY+1u; before=s;
                CHECK(!hoof_slice_act(&s,action,s.world.campaign.serial+1u)&&!memcmp(&s,&before,sizeof s));
            }
        }
        /* Actions off this desk's list are refused here. */
        prepared(&s,fixture,0); s.x=(uint16_t)x; s.y=(uint16_t)y;
        for(unsigned a=HOOF_ACT_SHOP;a<=HOOF_ACT_LEAD;a++) {
            int listed=0;
            for(unsigned c=0;c<HOOF_DESK_ACTIONS;c++) listed|=hoof_desk_action(desk,c)==(HoofSliceAction)a;
            if(!listed) CHECK(!hoof_slice_act(&s,(HoofSliceAction)a,s.world.campaign.serial+1u));
        }
    }
    /* One desk in each district past Market Row. */
    CHECK(districts==((1u<<HOOF_DISTRICTS)-1u-(1u<<HOOF_DISTRICT_PARK)-(1u<<HOOF_DISTRICT_MARKET_ROW)));
    /* The card visits every desk over a season and waits for the order. */
    unsigned cards=0;
    prepared(&s,fixture,0);
    for(unsigned day=0;day<90;day++) { s.world.home.day=day; cards|=1u<<hoof_slice_help(&s); }
    CHECK(cards==(((1u<<HOOF_DESK_TOWN)-1u)<<HOOF_DESK_TOWN_FIRST)&&helped);
    hoof_slice_new(&s);
    CHECK(hoof_slice_help(&s)==HOOF_DESK_NONE&&!*hoof_slice_help_bearing(&s));
    HoofHomeScene scene={0}; int x,y;
    CHECK(hoof_town_desk_spot(HOOF_DESK_MILL,&x,&y)); s.x=(uint16_t)x; s.y=(uint16_t)y;
    CHECK(!hoof_home_scene_begin_at(&scene,&s,HOOF_HOME_TOWN));
}

int main(int argc,char **argv)
{
    FILE *input=argc==2?fopen(argv[1],"rb"):NULL;
    uint8_t wire[512]; HoofSlice fixture;
    CHECK(input);
    CHECK(fread(wire,1,sizeof wire,input)==sizeof wire&&fgetc(input)==EOF);
    fclose(input);
    CHECK(hoof_slice_decode(&fixture,wire,sizeof wire));
    {
        /* The late-game fixture (an older tag) loads; with a district seen
         * it saves as HFXU and every story field comes back unchanged. */
        HoofSlice town=fixture,back;
        uint8_t out[512],again[512];
        CHECK(!fixture.seen && memcmp(wire+460,"HFXU",4));
        town.seen=(uint16_t)(1u<<HOOF_DISTRICT_MARKET_ROW|1u<<HOOF_DISTRICT_MERE);
        CHECK(hoof_slice_encode(&town,fixture.world.generation+1u,out,sizeof out)&&!memcmp(out+460,"HFXU",4));
        CHECK(hoof_slice_decode(&back,out,sizeof out)&&back.seen==town.seen);
        CHECK(hoof_slice_encode(&back,fixture.world.generation+1u,again,sizeof again)&&!memcmp(out,again,sizeof out));
        back.seen=0;
        CHECK(hoof_slice_encode(&back,fixture.world.generation,again,sizeof again)&&!memcmp(again,wire,sizeof again));
    }
    town_desks(&fixture);
    outer_desks(&fixture);
    successful_days(&fixture);
    model_boundaries(&fixture);
    scene_and_location_guards(&fixture);
    station_boundaries(&fixture);
    printf("Hoof district jobs and household plans: %u checks passed\n",checks);
    return 0;
}
