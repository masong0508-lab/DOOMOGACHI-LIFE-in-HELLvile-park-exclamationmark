#ifndef HOOF_HOME_DAY_SCENE_H
#define HOOF_HOME_DAY_SCENE_H
#include "slice.h"

/* A small controller scene shared by every port. Its snapshot belongs to
 * this open menu, not the checkpoint: cancel and stale confirmation do
 * nothing, and an accepted result can never commit a second time. */
typedef struct {
    uint32_t serial;
    uint8_t open, choice, result;
} HoofHomeScene;
enum { HOOF_HOME_SCENE_NONE, HOOF_HOME_SCENE_SUPPER, HOOF_HOME_SCENE_ROUTINE,
       HOOF_HOME_SCENE_CANCEL, HOOF_HOME_SCENE_STALE, HOOF_HOME_SCENE_NEEDS };

static inline int hoof_home_scene_begin(HoofHomeScene *scene,const HoofSlice *s)
{
    if(!scene||!s||s->relief.stage!=HOOF_RELIEF_FILED||hoof_slice_near(s)!=HOOF_PLACE_HOME) return 0;
    scene->serial=s->world.campaign.serial;
    scene->open=1; scene->choice=0; scene->result=HOOF_HOME_SCENE_NONE;
    return 1;
}
static inline void hoof_home_scene_leave(HoofHomeScene *scene)
{
    if(scene) { scene->open=0; scene->result=HOOF_HOME_SCENE_CANCEL; }
}
static inline void hoof_home_scene_pick(HoofHomeScene *scene,int direction)
{
    if(scene&&scene->open) scene->choice=(uint8_t)((scene->choice+(direction<0?2u:1u))%3u);
}
static inline int hoof_home_scene_commit(HoofHomeScene *scene,HoofSlice *s)
{
    int result;
    if(!scene||!scene->open||!s) return HOOF_HOME_SCENE_NONE;
    scene->open=0;
    if(scene->choice==2) result=HOOF_HOME_SCENE_CANCEL;
    else if(scene->serial!=s->world.campaign.serial||s->relief.stage!=HOOF_RELIEF_FILED||
            hoof_slice_near(s)!=HOOF_PLACE_HOME) result=HOOF_HOME_SCENE_STALE;
    else if(!hoof_slice_act(s,scene->choice==0?HOOF_ACT_SUPPER:HOOF_ACT_REST,scene->serial+1u))
        result=HOOF_HOME_SCENE_NEEDS;
    else result=scene->choice==0?HOOF_HOME_SCENE_SUPPER:HOOF_HOME_SCENE_ROUTINE;
    scene->result=(uint8_t)result;
    return result;
}
#endif
