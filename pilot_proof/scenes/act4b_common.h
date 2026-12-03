/* Act Four bandstand continuation. Stage marks match SC46 (V17).
 * The adult freeze is a held pose and a stopped animation clock, not
 * a looping idle. Sunny, Pip and the pet remain free to act. */
#ifndef ACT4B_COMMON_H
#define ACT4B_COMMON_H
#include "clergy_acting.h"
#define X_BONES (-40.f)
#define X_FUZZ (-1.f)
#define Y_STAGE (-10.f)
#define X_SUNNY (19.f)
#define X_BLOOM (40.f)
#define X_PIP (58.f)
#define X_NANA (75.f)
#define X_MAYOR (99.f)
#define Y_GROUND (5.f)
static inline void a4_stage(float t,float drain,float gold,int mute){
    ca_stage(24.5f); /* keep lanterns, set and background still */
    for(int i=0;i<3;i++)wd_rect(20+i*7,-10+i*3.4f,40-i*7,3.4f,PAL_PAINT(PAINT_SILVER,1+(i&1)),PAL_PAINT(PAINT_CHARCOAL,1));
    Bones b;bones_default(&b,X_BONES,Y_STAGE,1,t*30);bones_lod=1;b.open=1;b.possess=1-drain;b.hitL=.12f;b.hitR=.16f;
    b.squash=1+.014f*(1-drain)*(mute?0:sinf(t*37));b.skull_tilt=.024f*(1-drain)*(mute?0:sinf(t*27));
    b.rib_gap=.04f;b.rib_dx=.06f*(1-drain)*(mute?0:sinf(t*37));bones_draw(&b);
    /* The overlay follows the rig; reveal the normal ribs from the top
     * down rather than letting a separate purple sprite drift away. */
    for(int i=0;i<6;i++){
        float on=1-seg(drain,i/6.f,(i+1)/6.f);if(on<.03f)continue;
        float ry=-(31-(2.5f+(i-2.5f)*(1+b.rib_gap))*2.6f)*b.s*b.squash;
        float rd=b.rib_dx*b.s*((i&1)?1:-.7f),w=(6.5f-fabsf(i-2.5f)*.6f)*b.s,x,y;
        fog_bone_point(&b,rd,ry,&x,&y);wd_blob(x,y,w*.9f,.70f*b.s*on,b.lean,PAL_PAINT(PAINT_LAVENDER,1),0);
        wd_blob(x,y-.2f,w*.6f,.3f*on,b.lean,PAL_PAINT(PAINT_LAVENDER,2),0);
    }
    if(drain<.90f)fog_red_eyes(&b,3);
    ca_tray();ca_candle(-7,-18,0,0,-1);ca_candle(0,-18,0,0,-1);ca_candle(7,-18,0,0,-1);
    wd_line(7,-23.2f,7,-24.1f,.34f,INK);
    float h=lerp(.6f,2.25f,gold),tilt=lerp(.13f,0,gold)+.05f*sinf(t*8)*gold;
    wd_blob_ol(7+.12f*(1-gold),-23.95f-h*.55f,lerp(.55f,1.20f,gold),h,tilt,gold>.55f?PAL_PAINT(PAINT_LEMON,2):PAL_PAINT(PAINT_SKY,1),gold>.55f?PAL_PAINT(PAINT_HONEY,0):PAL_PAINT(PAINT_NAVY,1),0);
}
/* Both bottom corners are actual solved palms. Sheet stays below eye
 * level. All geometry uses the same frame, even on random access. */
static inline void a4_sheet(float ax,float ay,float bx,float by,int read){
    float dx=bx-ax,dy=by-ay,L=sqrtf(dx*dx+dy*dy);if(L<.01f)return;
    float nx=dy/L*5.5f,ny=-dx/L*5.5f;
    if(ny>0){nx=-nx;ny=-ny;}
    wd_quad(ax,ay,bx,by,bx+nx,by+ny,ax+nx,ay+ny,PAL_UI_CREAM,PAL_PAINT(PAINT_CARAMEL,0));
    for(int i=1;i<=4;i++){float q=i*.19f;wd_line(ax+.12f*dx+nx*q,ay+.12f*dy+ny*q,ax+(i==1?.66f:.87f)*dx+nx*q,ay+(i==1?.66f:.87f)*dy+ny*q,.30f,read&&i==1?PAL_UI_RED:PAL_PAINT(PAINT_NAVY,1));}
}
static inline void a4_held_sheet(int read){a4_sheet(rig_hand_x[0],rig_hand_y[0],rig_hand_x[1],rig_hand_y[1],read);rig_grip(0,0,.62f);rig_grip(1,0,.62f);}
static inline void a4_fuzz(float t,float thaw,int has_sheet,float focus){
    float u=thaw<0?0:seg(t,thaw,thaw+.65f),v=thaw<0?0:seg(t,thaw+.35f,thaw+1.4f);
    Skin k=sk_fuzz();Pose p;ca_pose(&p,X_FUZZ,Y_STAGE,lerp(-.1f,.58f,v),lerp(0,.85f,v),lerp(.60f,-.05f,v));p.kneel=.68f;
    p.armL=lerp(.97f,.48f,u);p.armR=lerp(.95f,.52f,u);p.elbL=-.58f;p.elbR=-.61f;p.pawL=p.pawR=PW_HOLD;
    rig_contact(&p,0,-5,-18.5f,1-u,1);rig_contact(&p,1,3,-18.5f,1-u,-1);
    p.browL=.40f-.18f*u;p.browR=.27f-.12f*u;p.head_tilt=.07f-.12f*v;p.lid=.12f*(1-u);
    p.sq=1-.02f*u;if(thaw>=0&&t>thaw+.65f)act_idle(&p,(t-thaw)*30,17,.22f*v);p.mshape=u>.9f?MO_FLAT:MO_SAY;p.say=SAY_WIDE;p.mouth=.68f*(1-u);p.blink=thaw>=0&&t>=thaw+.28f&&t<thaw+.40f;
    if(v>0){p.armR+=.25f*focus*v;p.head_tilt-=.05f*focus*v;}
    rig_draw(&k,&p,NULL,thaw>=0?fmaxf(0,t-thaw)*30:0);if(has_sheet)a4_held_sheet(0);
}
static inline void a4_adults(float t,float thaw,float nana_eye,float mayor_up,float nana_mouth){
    float u=thaw<0?0:seg(t,thaw+.3f,thaw+.95f);
    Skin b=sk_bloom();Pose p;ca_pose(&p,X_BLOOM,-3.2f,lerp(-.72f,-.32f,u),-.85f,-.1f);p.armR=.6f-.16f*u;p.browL=.16f;if(u>.01f)act_idle(&p,(t-thaw-.3f)*30,21,.34f*u);p.blink=thaw>=0&&t>=thaw+.43f&&t<thaw+.54f;rig_draw(&b,&p,NULL,u*30);
    float n=thaw<0?0:seg(t,thaw+.9f,thaw+1.6f);
    Skin k=sk_nana();ca_pose(&p,X_NANA,Y_GROUND,-.65f+.24f*n,lerp(-.8f,.7f,nana_eye)*(1-n)-.8f*n,0);p.armL=.55f;p.armR=.61f;p.elbL=-.55f;p.elbR=-.6f;p.pawL=p.pawR=PW_PALM;p.browL=.19f;p.browR=.14f;p.mshape=n>.5f?MO_SMILE:MO_FLAT;if(n>.01f)act_idle(&p,(t-thaw-.9f)*30,4,.28f*n);if(nana_mouth>0)ca_talk(&p,nana_mouth);p.blink=thaw>=0&&t>=thaw+1.05f&&t<thaw+1.18f;rig_draw(&k,&p,NULL,n*30);
    float mth=thaw<0?0:seg(t,thaw+1.2f,thaw+2.0f);Mayor m;mayor_default(&m,X_MAYOR,4,.90f,mth>0?(t-thaw-1.2f)*30:0);m.squash=.84f+.04f*mth;m.look_y=lerp(.90f,-.93f,mayor_up)*(1-mth)+.2f*mth;m.look_x=-.2f-.25f*mth;m.head_tilt=-.13f*mayor_up*(1-mth);m.head_dy=-.8f*mayor_up*(1-mth);m.flip=-1;m.expr=mth>0?MX_WORRY:MX_BLANK;m.flutter=.14f*mth;m.fan=.18f;m.still=mth<=0;m.armL=m.armR=.8f;
    mayor_near_hand(&m,95,-10,NULL,NULL);mayor_far_hand(&m,102,-10,NULL,NULL);mayor_draw(&m);
    wd_rect(94,-12,10,7,PAL_PAINT(PAINT_CARAMEL,1),INK);wd_rect(95.5f,-11,7,5,PAL_UI_CREAM,0);
    /* Keep the frozen foreground identical across the cut. On thaw,
     * the crowd wakes sequentially; no per-frame random poses. */
    rig_lod=0;
    for(int i=0;i<10;i++){float g=thaw<0?0:seg(t,thaw+.22f+.09f*i,thaw+.8f+.09f*i);Skin q=pa_citizen(i);q.s=.58f;Pose z;ca_pose(&z,-85+19*i,36,-.12f,-.45f,-.4f);z.armL=.44f-.06f*g;z.armR=.55f-.1f*g;z.elbL=-.45f;z.elbR=-.44f;z.browL=.17f+.05f*(i%3);z.browR=.12f;z.sq=1+.018f*g;if(g>.01f)act_idle(&z,(t-thaw)*30,7+i*9,.30f*g);z.blink=thaw>=0&&fabsf(t-thaw-.4f-.09f*i)<.06f;rig_draw(&q,&z,NULL,g*30);}
    pa_reset();
}
/* The paper pose is shared across the SC49/50 cut; continuity is not
 * dependent on any state from the preceding render. */
static inline void a4_sunny_pose(Pose *p,float x,float y,float ready,float lower,float relief,float gaze){
    ca_pose(p,x,y,lerp(-.58f,.25f,lower),gaze,lerp(-.14f,.42f,lower));p->kneel=.35f*lower;p->ears=1+.10f*ready-.12f*lower;
    p->browL=.19f+.22f*ready-.14f*relief;p->browR=.16f+.13f*ready-.09f*relief;p->mshape=relief>.6f?MO_SMILE:MO_FLAT;
    p->armL=.60f;p->armR=.57f;p->elbL=-.59f;p->elbR=-.60f;p->pawL=p->pawR=PW_HOLD;
    if(ready>0){float cy=y-9.f+1.7f*lower+1.5f*relief;rig_contact(p,0,x-4.5f+5.0f*lower,cy,ready,1);rig_contact(p,1,x+4.5f+3.3f*lower,cy-.5f*lower,ready,-1);}
}
static inline void a4_pet(float t,float look,float lean,float relief){
    Pet p;rig_pet_rest(&p,rig_head_x+lean*1.3f,rig_top_y+1.35f,.72f,t*30);p.look_x=look;p.look_y=lean*.9f;p.horn=1;p.lean=.11f*lean;p.mouth=0;p.mood=relief>.7f?1:0;p.breath=.8f;
    rig_shadow=0;rig_pet_draw(&p);pa_reset();
}
#endif
