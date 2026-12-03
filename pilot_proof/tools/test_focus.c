/* Verify the opt-in head-turn rig keeps hands and planted feet independent
 * of head yaw, does not alter the legacy zero-weight image, and remains
 * deterministic even when we seek backward in the shot. */
#include "../rig.h"
#include "../wd.h"
#include "tk.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static unsigned char saved[TH][TW];
static void focus_pose(float t,Pose *p,void *ctx) {
    (void)ctx;pose_rest(p,0,12);p->plant=1;p->turn=0.25f;
    float e=k_ease(t,3,7),h=k_ease(t,5,14);
    act_focus(p,-0.8f+1.6f*h,-0.8f+1.6f*e,-0.3f+0.5f*h,1);
    p->armR=0.9f;rig_contact(p,1,4.2f,1.3f,1,-1);
}
int main(void) {
    Skin cast[]={sk_pip(),sk_sunny(),sk_nana(),sk_steamy(),sk_hattie(),sk_kevin()};
    unsigned count=0;
    wd_cam(0,-12,2.7f);rig_shadow=0;
    for(unsigned j=0;j<sizeof cast/sizeof cast[0];j++)for(int turn=-4;turn<=4;turn++) {
        Pose p;pose_rest(&p,0,12);p.plant=1;p.turn=turn/4.0f;p.armR=1.03f;
        rig_contact(&p,1,5,1,0.9f,-1);p.pawR=PW_HOLD;
        tk_clear(PAL_BLACK);rig_draw(&cast[j],&p,NULL,0);
        memcpy(saved,tk_fb,sizeof saved);
        float hx[2],hy[2],fx[2],fy[2];memcpy(hx,rig_hand_x,sizeof hx);memcpy(hy,rig_hand_y,sizeof hy);memcpy(fx,rig_foot_x,sizeof fx);memcpy(fy,rig_foot_y,sizeof fy);
        Pose same=p;same.head_yaw=1;same.face_weight=0;
        tk_clear(PAL_BLACK);rig_draw(&cast[j],&same,NULL,0);assert(!memcmp(saved,tk_fb,sizeof saved));
        for(int k=-12;k<=12;k++){
            Pose q=p;act_focus(&q,k/10.0f,k/8.0f,-k/8.0f,1);
            assert(fabsf(q.head_yaw)<=1&&fabsf(q.look_x)<=1&&fabsf(q.look_y)<=1);
            tk_clear(PAL_BLACK);rig_draw(&cast[j],&q,NULL,0);
            assert(!memcmp(hx,rig_hand_x,sizeof hx)&&!memcmp(hy,rig_hand_y,sizeof hy));
            assert(!memcmp(fx,rig_foot_x,sizeof fx)&&!memcmp(fy,rig_foot_y,sizeof fy));
            assert(isfinite(rig_head_x)&&isfinite(rig_head_y)&&isfinite(rig_mouth_x)&&isfinite(rig_mouth_y));
            count++;
        }
    }
    for(int i=0;i<32;i++) {
        tk_clear(PAL_BLACK);rig_play(&cast[0],focus_pose,NULL,(float)i,NULL);memcpy(saved,tk_fb,sizeof saved);
        tk_clear(PAL_BLACK);rig_play(&cast[0],focus_pose,NULL,(float)(31-i),NULL);
        tk_clear(PAL_BLACK);rig_play(&cast[0],focus_pose,NULL,(float)i,NULL);assert(!memcmp(saved,tk_fb,sizeof saved));
    }
    assert(rig_time(&cast[0],focus_pose,NULL,5)==5);
    printf("%u facing/anchor cases and 32 random-access draws passed\n",count);
    return 0;
}
