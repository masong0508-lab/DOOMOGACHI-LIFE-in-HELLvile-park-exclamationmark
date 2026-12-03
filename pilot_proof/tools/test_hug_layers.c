/* Actual renderer test: the contact pose's hand anchors must agree between
 * body and foreground passes. Foreground rendering must not alter head or
 * foot anchors, and an ordinary shot must still render as one full puppet. */
#include "../rig.h"
#include "../wd.h"
#include "tk.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    unsigned count=0;
    Skin cast[]={sk_nana(),sk_sunny(),sk_hattie(),sk_kevin(),sk_shade(81)};
    wd_cam(0,-15,2.5f);
    for(unsigned j=0;j<sizeof cast/sizeof cast[0];j++)
      for(int side=-1;side<=1;side+=2)
        for(int frame=0;frame<30;frame++) {
            Pose p;pose_rest(&p,-side*8,12);p.plant=1;p.turn=side*0.55f;
            p.hug_front=side>0?2:1;p.lean=side*0.05f;p.sq=1-0.04f*sinf(frame*0.2f);
            p.armL=0.6f;p.armR=1.1f;p.elbL=-0.6f;p.elbR=-0.8f;
            rig_contact(&p,p.hug_front-1,side*2.7f,0.2f,frame/29.0f,-side);
            rig_hug_layer=RIG_HUG_BODY;tk_clear(PAL_BLACK);rig_draw(&cast[j],&p,NULL,(float)frame);
            float hx[2],hy[2],fx[2],fy[2],headx=rig_head_x,heady=rig_head_y;
            memcpy(hx,rig_hand_x,sizeof hx);memcpy(hy,rig_hand_y,sizeof hy);
            memcpy(fx,rig_foot_x,sizeof fx);memcpy(fy,rig_foot_y,sizeof fy);
            rig_hug_layer=RIG_HUG_FORE;rig_draw(&cast[j],&p,NULL,(float)frame);
            assert(!memcmp(hx,rig_hand_x,sizeof hx)&&!memcmp(hy,rig_hand_y,sizeof hy));
            assert(!memcmp(fx,rig_foot_x,sizeof fx)&&!memcmp(fy,rig_foot_y,sizeof fy));
            assert(headx==rig_head_x&&heady==rig_head_y);
            rig_hug_layer=RIG_ALL;rig_draw(&cast[j],&p,NULL,(float)frame);
            assert(!memcmp(hx,rig_hand_x,sizeof hx)&&!memcmp(hy,rig_hand_y,sizeof hy));
            for(int i=0;i<2;i++)assert(isfinite(hx[i])&&isfinite(hy[i]));
            count++;
        }
    printf("%u body/foreground contact poses passed\n",count);
    return 0;
}
