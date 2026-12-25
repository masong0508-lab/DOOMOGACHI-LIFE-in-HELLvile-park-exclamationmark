#ifndef HOOF_HOME_DAY_SCENE_H
#define HOOF_HOME_DAY_SCENE_H
#include "slice.h"

/* A small controller scene shared by every port. Its snapshot belongs to
 * this open menu, not the checkpoint: cancel and stale confirmation do
 * nothing, and an accepted result can never commit a second time. */
typedef struct {
    uint32_t serial;
    uint8_t open, choice, result, section;
    uint8_t desk, help;   /* the outer-district desk, and its card's extra pay */
} HoofHomeScene;
enum { HOOF_HOME_SCENE_NONE, HOOF_HOME_SCENE_SUPPER, HOOF_HOME_SCENE_ROUTINE,
       HOOF_HOME_SCENE_CANCEL, HOOF_HOME_SCENE_STALE, HOOF_HOME_SCENE_NEEDS,
       HOOF_HOME_SCENE_CARE, HOOF_HOME_SCENE_SHOP, HOOF_HOME_SCENE_WORK_PRACTICE,
       HOOF_HOME_SCENE_SHIFT, HOOF_HOME_SCENE_LEARN, HOOF_HOME_SCENE_PERSONAL_CARE,
       HOOF_HOME_SCENE_OUTING, HOOF_HOME_SCENE_BULK_SHOP, HOOF_HOME_SCENE_SOUP,
       HOOF_HOME_SCENE_TWO_SOUPS, HOOF_HOME_SCENE_STOCK, HOOF_HOME_SCENE_CATALOG,
       HOOF_HOME_SCENE_MAP, HOOF_HOME_SCENE_LEAD };
enum { HOOF_HOME_CHOICE_SUPPER, HOOF_HOME_CHOICE_ROUTINE, HOOF_HOME_CHOICE_CARE,
       HOOF_HOME_CHOICE_CANCEL, HOOF_HOME_CHOICES };
/* Keep the original three-tab cycle and its invalid sentinel. Extra plans
 * have a separate entry, so Left from Together still opens Work. */
enum { HOOF_HOME_TOGETHER, HOOF_HOME_PANTRY, HOOF_HOME_WORK_PAGE, HOOF_HOME_SECTIONS,
       HOOF_HOME_MORE, HOOF_HOME_MARKET, HOOF_HOME_DESK,
       HOOF_HOME_KITCHEN, HOOF_HOME_JOBS,
       HOOF_HOME_TOWN,      /* an outer district's desk; its list is the desk's */
       HOOF_HOME_PAGES };

static inline unsigned hoof_home_scene_choices(unsigned section)
{
    if(section==HOOF_HOME_TOGETHER||section==HOOF_HOME_MORE||
       section==HOOF_HOME_KITCHEN||section==HOOF_HOME_JOBS) return 4;
    if(section==HOOF_HOME_MARKET||section==HOOF_HOME_DESK) return 3;
    if(section==HOOF_HOME_TOWN) return HOOF_DESK_ACTIONS+1u;
    return section<HOOF_HOME_SECTIONS?2u:0u;
}
/* The open page's choices, cancel included: a town desk may offer fewer. */
static inline unsigned hoof_home_scene_count(const HoofHomeScene *scene)
{
    unsigned n=hoof_home_scene_choices(scene->section);
    if(scene->section==HOOF_HOME_TOWN)
        while(n>1&&hoof_desk_action(scene->desk,n-2u)==HOOF_ACT_SWITCH) --n;
    return n;
}

static inline HoofSlicePlace hoof_home_scene_place(unsigned section)
{
    if(section==HOOF_HOME_MARKET||section==HOOF_HOME_KITCHEN) return HOOF_PLACE_MARKET;
    if(section==HOOF_HOME_DESK||section==HOOF_HOME_JOBS) return HOOF_PLACE_LAB;
    return HOOF_PLACE_HOME;
}

/* Where a section's menu may open: its park station, or a town desk
 * (the grocer's provisions, the clinic's care day). */
static inline int hoof_home_scene_here(const HoofSlice *s,unsigned section)
{
    int desk=hoof_town_desk(s->x,s->y);
    if(section==HOOF_HOME_TOWN) return desk>=HOOF_DESK_TOWN_FIRST;
    return hoof_slice_near(s)==hoof_home_scene_place(section)||
           (section==HOOF_HOME_MARKET&&desk==HOOF_DESK_GROCER)||
           (section==HOOF_HOME_MORE&&desk==HOOF_DESK_CLINIC);
}

static inline int hoof_home_scene_begin_at(HoofHomeScene *scene,const HoofSlice *s,unsigned section)
{
    if(!scene||!s||!hoof_home_scene_choices(section)||s->relief.stage!=HOOF_RELIEF_FILED||
       !hoof_home_scene_here(s,section)) return 0;
    scene->serial=s->world.campaign.serial;
    scene->open=1; scene->choice=0; scene->result=HOOF_HOME_SCENE_NONE; scene->section=(uint8_t)section;
    scene->desk=(uint8_t)(section==HOOF_HOME_TOWN?hoof_town_desk(s->x,s->y):HOOF_DESK_NONE);
    scene->help=scene->desk&&scene->desk==hoof_slice_help(s)?HOOF_HELP_PAY:0;
    return 1;
}

static inline int hoof_home_scene_begin(HoofHomeScene *scene,const HoofSlice *s)
{
    return hoof_home_scene_begin_at(scene,s,HOOF_HOME_TOGETHER);
}
static inline void hoof_home_scene_leave(HoofHomeScene *scene)
{
    if(scene) { scene->open=0; scene->result=HOOF_HOME_SCENE_CANCEL; }
}
static inline void hoof_home_scene_pick(HoofHomeScene *scene,int direction)
{
    if(scene&&scene->open) {
        unsigned choices=hoof_home_scene_count(scene);
        if(choices) scene->choice=(uint8_t)((scene->choice+(direction<0?choices-1u:1u))%choices);
    }
}
static inline void hoof_home_scene_page(HoofHomeScene *scene,int direction)
{
    if(!scene||!scene->open) return;
    switch(scene->section) {
    case HOOF_HOME_MARKET: scene->section=HOOF_HOME_KITCHEN; break;
    case HOOF_HOME_KITCHEN: scene->section=HOOF_HOME_MARKET; break;
    case HOOF_HOME_DESK: scene->section=HOOF_HOME_JOBS; break;
    case HOOF_HOME_JOBS: scene->section=HOOF_HOME_DESK; break;
    default:
        if(scene->section>=HOOF_HOME_SECTIONS) return;
        scene->section=(uint8_t)((scene->section+(direction<0?HOOF_HOME_SECTIONS-1u:1u))%HOOF_HOME_SECTIONS);
    }
    scene->choice=0;
}
static inline void hoof_home_scene_more(HoofHomeScene *scene)
{
    if(scene&&scene->open&&(scene->section<HOOF_HOME_SECTIONS||scene->section==HOOF_HOME_MORE)) {
        scene->section=scene->section==HOOF_HOME_MORE?HOOF_HOME_TOGETHER:HOOF_HOME_MORE;
        scene->choice=0;
    }
}
static inline HoofSliceAction hoof_home_scene_action(const HoofHomeScene *scene)
{
    static const HoofSliceAction together[]={HOOF_ACT_SUPPER,HOOF_ACT_REST,HOOF_ACT_CARE};
    static const HoofSliceAction more[]={HOOF_ACT_PERSONAL_CARE,HOOF_ACT_LEARN,HOOF_ACT_OUTING};
    if(!scene||!hoof_home_scene_choices(scene->section)||
       scene->choice>=hoof_home_scene_count(scene)-1u) return HOOF_ACT_SWITCH;
    if(scene->section==HOOF_HOME_TOWN) return hoof_desk_action(scene->desk,scene->choice);
    static const HoofSliceAction kitchen[]={HOOF_ACT_SOUP,HOOF_ACT_TWO_SOUPS,HOOF_ACT_STOCK};
    static const HoofSliceAction jobs[]={HOOF_ACT_CATALOG,HOOF_ACT_MAP,HOOF_ACT_LEAD};
    if(scene->section==HOOF_HOME_KITCHEN) return kitchen[scene->choice];
    if(scene->section==HOOF_HOME_JOBS) return jobs[scene->choice];
    if(scene->section==HOOF_HOME_TOGETHER) return together[scene->choice];
    if(scene->section==HOOF_HOME_MORE) return more[scene->choice];
    if(scene->section==HOOF_HOME_MARKET) return scene->choice?HOOF_ACT_BULK_SHOP:HOOF_ACT_SHOP;
    if(scene->section==HOOF_HOME_DESK) return scene->choice?HOOF_ACT_WORK_PRACTICE:HOOF_ACT_SHIFT;
    return scene->section==HOOF_HOME_PANTRY?HOOF_ACT_SHOP:HOOF_ACT_WORK_PRACTICE;
}
static inline int hoof_home_scene_success(int result)
{
    return result==HOOF_HOME_SCENE_SUPPER||result==HOOF_HOME_SCENE_ROUTINE||
           (result>=HOOF_HOME_SCENE_CARE&&result<=HOOF_HOME_SCENE_LEAD);
}
static inline int hoof_home_scene_commit(HoofHomeScene *scene,HoofSlice *s)
{
    int result;
    if(!scene||!scene->open||!s) return HOOF_HOME_SCENE_NONE;
    scene->open=0;
    unsigned choices=hoof_home_scene_count(scene);
    HoofSliceAction action=hoof_home_scene_action(scene);
    if(choices&&scene->choice==choices-1u) result=HOOF_HOME_SCENE_CANCEL;
    else if(!choices||scene->choice>=choices||scene->serial!=s->world.campaign.serial||
            s->relief.stage!=HOOF_RELIEF_FILED||
            !hoof_home_scene_here(s,scene->section)||
            (scene->section==HOOF_HOME_TOWN&&hoof_town_desk(s->x,s->y)!=scene->desk)) result=HOOF_HOME_SCENE_STALE;
    else if(!hoof_slice_act(s,action,scene->serial+1u))
        result=HOOF_HOME_SCENE_NEEDS;
    else result=action==HOOF_ACT_SUPPER?HOOF_HOME_SCENE_SUPPER:
                action==HOOF_ACT_REST?HOOF_HOME_SCENE_ROUTINE:
                action==HOOF_ACT_CARE?HOOF_HOME_SCENE_CARE:
                action==HOOF_ACT_SHOP?HOOF_HOME_SCENE_SHOP:
                action==HOOF_ACT_WORK_PRACTICE?HOOF_HOME_SCENE_WORK_PRACTICE:
                action==HOOF_ACT_SHIFT?HOOF_HOME_SCENE_SHIFT:
                action==HOOF_ACT_LEARN?HOOF_HOME_SCENE_LEARN:
                action==HOOF_ACT_PERSONAL_CARE?HOOF_HOME_SCENE_PERSONAL_CARE:
                action==HOOF_ACT_OUTING?HOOF_HOME_SCENE_OUTING:
                action==HOOF_ACT_BULK_SHOP?HOOF_HOME_SCENE_BULK_SHOP:
                action==HOOF_ACT_SOUP?HOOF_HOME_SCENE_SOUP:
                action==HOOF_ACT_TWO_SOUPS?HOOF_HOME_SCENE_TWO_SOUPS:
                action==HOOF_ACT_STOCK?HOOF_HOME_SCENE_STOCK:
                action==HOOF_ACT_CATALOG?HOOF_HOME_SCENE_CATALOG:
                action==HOOF_ACT_MAP?HOOF_HOME_SCENE_MAP:HOOF_HOME_SCENE_LEAD;
    scene->result=(uint8_t)result;
    return result;
}
#endif
