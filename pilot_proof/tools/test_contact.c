/* Exercise the real implementation, including both stable elbow branches,
 * unreachable targets, zero reach and FK/IK transitions. Build as described
 * in docs/show/PILOT_TITLE_V6_HANDOFF.md. */
#include "../rig.c"
#include <assert.h>
#include <stdio.h>
static float distance(float ax,float ay,float bx,float by){return hypotf(ax-bx,ay-by);}
int main(void){
    unsigned tests=0;
    for(int bend=-1;bend<=1;bend+=2)for(int i=0;i<72;i++)for(int j=0;j<35;j++){
        float sx=2.25f,sy=-3.75f,angle=i*PI/36,r=j*0.32f;
        float tx=sx+cosf(angle)*r,ty=sy+sinf(angle)*r,E,F,H,J;
        contact_arm(sx,sy,tx,ty,bend,&E,&F,&H,&J);
        assert(isfinite(E)&&isfinite(F)&&isfinite(H)&&isfinite(J));
        assert(fabsf(distance(sx,sy,E,F)-3.7f)<0.001f);
        assert(fabsf(distance(E,F,H,J)-3.9f)<0.001f);
        assert(fabsf(distance(sx,sy,H,J)-clampf(r,0.24f,7.585f))<0.001f);
        if(r>=0.24f&&r<=7.585f)assert(distance(H,J,tx,ty)<0.001f);
        for(int k=0;k<=20;k++){
            float A=angle+0.8f,B=A-bend*1.15f;
            float ex=sx+3.7f*cosf(A),ey=sy+3.7f*sinf(A),hx=ex+3.9f*cosf(B),hy=ey+3.9f*sinf(B);
            float ox=hx,oy=hy;
            contact_blend(sx,sy,tx,ty,k/20.f,bend,&ex,&ey,&hx,&hy);
            assert(fabsf(distance(sx,sy,ex,ey)-3.7f)<0.001f);
            assert(fabsf(distance(ex,ey,hx,hy)-3.9f)<0.001f);
            if(k==0)assert(distance(hx,hy,ox,oy)==0);
            if(k==20)assert(distance(hx,hy,H,J)<0.001f);
            tests++;
        }
    }
    printf("%u contact and transition cases passed\n",tests);
    return 0;
}
