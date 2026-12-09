#ifndef HOOF_HOME_DAY_SCENE_H
#define HOOF_HOME_DAY_SCENE_H
#include "slice.h"

/* A small controller scene shared by every port. Its snapshot belongs to
 * this open menu, not the checkpoint: cancel and stale confirmation do
 * nothing, and an accepted result can never commit a second time. */
typedef struct {
    uint32_t serial;
    uint8_t open, choice, result, section;
} HoofHomeScene;
enum { HOOF_HOME_SCENE_NONE, HOOF_HOME_SCENE_SUPPER, HOOF_HOME_SCENE_ROUTINE,
       HOOF_HOME_SCENE_CANCEL, HOOF_HOME_SCENE_STALE, HOOF_HOME_SCENE_NEEDS,
       HOOF_HOME_SCENE_CARE, HOOF_HOME_SCENE_SHOP, HOOF_HOME_SCENE_WORK_PRACTICE };
enum { HOOF_HOME_CHOICE_SUPPER, HOOF_HOME_CHOICE_ROUTINE, HOOF_HOME_CHOICE_CARE,
       HOOF_HOME_CHOICE_CANCEL, HOOF_HOME_CHOICES };
enum { HOOF_HOME_TOGETHER, HOOF_HOME_PANTRY, HOOF_HOME_WORK_PAGE, HOOF_HOME_SECTIONS };

static inline int hoof_home_scene_begin(HoofHomeScene *scene,const HoofSlice *s)
{
    if(!scene||!s||s->relief.stage!=HOOF_RELIEF_FILED||hoof_slice_near(s)!=HOOF_PLACE_HOME) return 0;
    scene->serial=s->world.campaign.serial;
    scene->open=1; scene->choice=0; scene->result=HOOF_HOME_SCENE_NONE; scene->section=HOOF_HOME_TOGETHER;
    return 1;
}
static inline void hoof_home_scene_leave(HoofHomeScene *scene)
{
    if(scene) { scene->open=0; scene->result=HOOF_HOME_SCENE_CANCEL; }
}
static inline void hoof_home_scene_pick(HoofHomeScene *scene,int direction)
{
    if(scene&&scene->open) {
        unsigned choices=scene->section?2u:HOOF_HOME_CHOICES;
        scene->choice=(uint8_t)((scene->choice+(direction<0?choices-1u:1u))%choices);
    }
}
static inline void hoof_home_scene_page(HoofHomeScene *scene,int direction)
{
    if(scene&&scene->open&&scene->section<HOOF_HOME_SECTIONS) {
        scene->section=(uint8_t)((scene->section+(direction<0?HOOF_HOME_SECTIONS-1u:1u))%HOOF_HOME_SECTIONS);
        scene->choice=0;
    }
}
static inline int hoof_home_scene_commit(HoofHomeScene *scene,HoofSlice *s)
{
    int result;
    static const HoofSliceAction actions[]={HOOF_ACT_SUPPER,HOOF_ACT_REST,HOOF_ACT_CARE};
    static const uint8_t results[]={HOOF_HOME_SCENE_SUPPER,HOOF_HOME_SCENE_ROUTINE,HOOF_HOME_SCENE_CARE};
    if(!scene||!scene->open||!s) return HOOF_HOME_SCENE_NONE;
    scene->open=0;
    if((!scene->section&&scene->choice==HOOF_HOME_CHOICE_CANCEL)||
       (scene->section>0&&scene->section<HOOF_HOME_SECTIONS&&scene->choice==1)) result=HOOF_HOME_SCENE_CANCEL;
    else if(scene->section>=HOOF_HOME_SECTIONS||scene->choice>=(scene->section?2u:HOOF_HOME_CHOICES)||scene->serial!=s->world.campaign.serial||
            s->relief.stage!=HOOF_RELIEF_FILED||
            hoof_slice_near(s)!=HOOF_PLACE_HOME) result=HOOF_HOME_SCENE_STALE;
    else if(!hoof_slice_act(s,scene->section==HOOF_HOME_WORK_PAGE?HOOF_ACT_WORK_PRACTICE:
            scene->section==HOOF_HOME_PANTRY?HOOF_ACT_SHOP:actions[scene->choice],scene->serial+1u))
        result=HOOF_HOME_SCENE_NEEDS;
    else result=scene->section==HOOF_HOME_WORK_PAGE?HOOF_HOME_SCENE_WORK_PRACTICE:
                scene->section==HOOF_HOME_PANTRY?HOOF_HOME_SCENE_SHOP:results[scene->choice];
    scene->result=(uint8_t)result;
    return result;
}
#endif
