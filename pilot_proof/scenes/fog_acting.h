/* Shared Act One/Two night staging. World-space fog and rig-anchored
 * light are local to these proofs; the title and daytime palette are untouched. */
#ifndef FOG_ACTING_H
#define FOG_ACTING_H
#include "fair_acting.h"
#include "mayor.h"

static inline void fog_night(float t){
    static const uint8_t sky[]={PAL_PAINT(PAINT_JET,0),PAL_PAINT(PAINT_NAVY,0),PAL_PAINT(PAINT_NAVY,1),PAL_PAINT(PAINT_GRAPE,0)};
    tk_vgrad(0,0,TW,TH,sky,4);
    for(int i=0;i<72;i++){
        uint32_t h=tk_hash(103u+i*117u);
        float x=-240.0f+(float)(h%480),y=-165.0f+(float)((h>>10)%86);
        tk_px((int)wd_sx(x),(int)wd_sy(y),i%9==0?PAL_UI_CREAM:PAL_PAINT(PAINT_LAVENDER,1));
    }
    set_wall(t*30);Banner b={0};set_bandstand(t*30,&b,0);
    /* Painted lantern shells cover the set's daytime flame. The same
     * stage geometry persists through the extinction and Act Two. */
    for(int i=0;i<9;i++){
        float x=70-i*18.0f,y=-70.0f;
        wd_line(x,-77,x,y-3,0.42f,PAL_PAINT(PAINT_CARAMEL,0));
        wd_blob_ol(x,y,2.55f,3.6f,0,PAL_PAINT(PAINT_CARAMEL,0),INK,WB_SHADE);
        wd_line(x-1.1f,y-2.8f,x-1.1f,y+2.8f,0.35f,PAL_GRAY_D);
        wd_line(x+1.1f,y-2.8f,x+1.1f,y+2.8f,0.35f,PAL_GRAY_D);
    }
    /* The underlying set also has a lantern at -84; mask its old light. */
    wd_blob_ol(-84,-71+1.5f*sinf(t*30*0.07f),3.3f,4.1f,0,PAL_PAINT(PAINT_CARAMEL,0),INK,0);
}
static inline void fog_lamps(float t,int lit){
    for(int i=0;i<9;i++){
        if(i<9-lit)continue;
        float x=70-i*18.0f,y=-70.0f,fl=0.25f+0.07f*sinf(t*9+i);
        wd_blob_ol(x,y,2.4f,3.2f,0,PAL_PAINT(PAINT_HONEY,1),PAL_PAINT(PAINT_CARAMEL,0),WB_SHADE);
        wd_blob(x+fl,y,1.25f,2.4f,fl,PAL_PAINT(PAINT_LEMON,2),0);
        wd_blob(x+0.25f,y-0.4f,0.65f,1.1f,0,PAL_UI_CREAM,0);
    }
}
/* Raster a continuous bank in palette colours. Its edge is a real
 * world-space boundary, not a row of independently floating circles.
 * Two overlapping, slowly changing curls are dithered into the set.
 * No pixel may cross the specified boundary, even at high zoom. */
static inline void fog_bank(float t,float edge,int dir,float ground,float height,float alpha){
    if(alpha<=0||height<=0)return;
    static const unsigned char bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    const uint8_t low=PAL_PAINT(PAINT_GRAPE,0),mid=PAL_PAINT(PAINT_GRAPE,1),hi=PAL_PAINT(PAINT_LAVENDER,0),rim=PAL_PAINT(PAINT_LAVENDER,1);
    for(int x=0;x<TW;x++){
        float wx=wd_cx+(x+0.5f-TW*0.5f)/wd_z,d=(wx-edge)*dir;
        if(d<0)continue;
        float nose=seg(d,0,13),rise=0.68f+0.20f*sinf(wx*0.115f+t*0.9f)+0.12f*sinf(wx*0.24f-t*1.2f);
        float top=ground-height*nose*rise, bottom=ground+2+2.4f*sinf(wx*.09f+t*.65f);
        int y0=(int)floorf(wd_sy(top)),y1=(int)ceilf(wd_sy(bottom));
        if(y0<0)y0=0;if(y1>TH)y1=TH;
        for(int y=y0;y<y1;y++){
            float wy=wd_cy+(y+0.5f-TH*0.5f)/wd_z,v=(wy-top)/fmaxf(1,bottom-top);
            float wisp=.5f+.5f*sinf(wx*.26f+t*1.35f+v*7.0f);
            float density=alpha*nose*fmaxf(0,fminf(1,fminf(v*4.6f,(1-v)*4.7f)))*(.67f+.33f*wisp);
            if(density*16<=bayer[y&3][x&3])continue;
            float curl=v+0.13f*sinf(wx*.13f+t*1.5f)+0.06f*sinf(wx*.25f-t*.9f);
            float grain=.5f+.5f*sinf(wx*.12f-t*.9f+v*13.0f);
            uint8_t col=curl<.20f&&grain>.55f?rim:curl<.53f+.12f*grain?hi:curl<.80f?mid:low;
            tk_fb[y][x]=col;
        }
    }
}
/* Woven basket and tea towel. Both actual palms support its rim; the
 * basket follows their solved positions, not an independent animation. */
/* Tapered continuous stream above the witness. Drawn as a curved ribbon
 * with a feathered edge, rather than a chain of disconnected puffs. */
static inline void fog_stream(float t,float u){
    static const unsigned char bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    float edge=lerp(9,-40,u);
    for(int x=0;x<TW;x++){
        float wx=wd_cx+(x+.5f-TW*.5f)/wd_z;
        if(wx<edge||wx>91)continue;
        float q=(wx-edge)/(91-edge),tip=seg(q,0,.13f);
        float y=lerp(-35,-25,q)+sinf(q*5+t*1.8f)*2.3f;
        float r=(2.0f+5.8f*q)*tip*(1-.35f*u);
        for(int i=(int)floorf(wd_sy(y-r));i<(int)ceilf(wd_sy(y+r));i++){
            if(i<0||i>=TH)continue;
            float wy=wd_cy+(i+.5f-TH*.5f)/wd_z,dist=fabsf(wy-y)/fmaxf(.1f,r);
            float a=fmaxf(0,1-dist)*.87f*tip;
            if(a*16>bayer[i&3][x&3])tk_fb[i][x]=dist<.35f?PAL_PAINT(PAINT_LAVENDER,1):PAL_PAINT(PAINT_GRAPE,1);
        }
    }
}
static inline void fog_egg(float x,float y){
    wd_blob_ol(x,y+1,5.4f,3.5f,0,PAL_PAINT(PAINT_CARAMEL,1),INK,WB_SHADE);
    for(int j=-2;j<=2;j++)wd_line(x+j*1.8f,y-0.7f,x+j*1.5f,y+3.1f,0.32f,PAL_PAINT(PAINT_CARAMEL,0));
    wd_blob_ol(x,y-3.4f,3.1f,4.15f,0,PAL_PAINT(PAINT_BONE,2),INK,WB_SHADE);
    wd_blob(x-0.7f,y-4.7f,0.6f,0.6f,0,PAL_PAINT(PAINT_ROSE,2),0);
    wd_blob(x+1.0f,y-2.4f,0.6f,0.6f,0,PAL_PAINT(PAINT_MINT,2),0);
    wd_blob_ol(x,y-0.5f,4.8f,1.55f,0,PAL_WHITE,PAL_PAINT(PAINT_SKY,0),0);
}
static inline void fog_sunny(float t,float x,float y,float alarm,float down){
    rig_lod=1;rig_lod_z=0;rig_shadow=PAL_PAINT(PAINT_NAVY,0);rig_hug_layer=0;
    Skin k=sk_sunny();k.s=.87f;Pose p;pose_rest(&p,x,y);p.plant=1;
    p.turn=-0.38f-0.30f*alarm;p.lean=.025f*alarm;p.ears=1+0.16f*alarm-0.17f*down;
    act_focus(&p,-0.67f-0.14f*alarm+0.22f*down,-0.86f+0.63f*down,-0.25f+0.98f*down,1);
    p.browL=.24f+.21f*alarm;p.browR=.15f+.17f*alarm;p.head_dy=.5f*down;
    p.head_tilt=-.07f*alarm+.1f*down;p.eyes=EY_DOT;p.mshape=MO_FLAT;p.mouth=0;
    p.armL=.86f;p.armR=.86f;p.elbL=-.8f;p.elbR=-.8f;p.pawL=PW_HOLD;p.pawR=PW_HOLD;
    float cy=y-8.8f-2.6f*alarm,cx=x-.8f-0.7f*alarm;
    rig_contact(&p,0,cx-4.2f,cy,1,1);rig_contact(&p,1,cx+4.2f,cy,1,-1);
    rig_draw(&k,&p,NULL,t*30);
    fog_egg((rig_hand_x[0]+rig_hand_x[1])*.5f,(rig_hand_y[0]+rig_hand_y[1])*.5f);
    rig_grip(0,0,.85f);rig_grip(1,0,.85f);
    wd_rect(x+11,y-6,8,6,PAL_PAINT(PAINT_CARAMEL,1),INK);
    wd_line(x+13,y-6.8f,x+17,y-6.8f,.6f,PAL_PAINT(PAINT_CHOCOLATE,1));
}
/* Use the actual character roster of named adults only. No child is
 * introduced into a fog frame. The change from movement to held poses
 * depends on each adult's eyeline; freeze time is explicit and seekable. */
static inline void fog_adults(float t,int frozen){
    Skin cast[]={sk_kevin(),sk_hattie(),sk_bloom(),sk_steamy(),sk_nana()};
    static const float xs[]={-74,-48,-22,-63,-6},ys[]={20,20,21,36,35};
    rig_lod=0;rig_lod_z=0;rig_shadow=PAL_PAINT(PAINT_NAVY,0);rig_hug_layer=0;
    for(int i=0;i<5;i++){
        Skin k=cast[i];k.s=.58f;float d=.14f*i,notice=frozen?1:seg(t,2.15f+d,2.78f+d),head=frozen?1:seg(t,2.32f+d,3.08f+d);
        float tt=frozen?3.4f+d:fminf(t,3.4f+d);Pose p;pose_rest(&p,xs[i],ys[i]);p.plant=1;
        p.turn=.13f+.43f*head;act_focus(&p,.15f+.69f*head,.25f+.65f*notice,-.12f+.23f*notice,1);
        p.head_tilt=.045f*head*(i%2?1:-1);p.lean=.024f*sinf(tt*5+i)*(1-notice)-.035f*head;
        p.sq=1-.024f*cosf(tt*5+i)*(1-notice);p.armL=.38f+.22f*(1-notice)*sinf(tt*4+i);p.armR=.42f+.19f*(1-notice)*cosf(tt*4+i);
        p.eyes=EY_DOT;p.browL=.2f*head;p.browR=.28f*head;p.mshape=notice>.7f?MO_FLAT:MO_SMILE;p.smile=.3f*(1-notice);p.mouth=0;
        if(i==0||i==1){p.armR=.9f;p.elbR=-.5f;p.pawR=PW_HOLD;}
        rig_draw(&k,&p,NULL,tt*30);
        if(i==0){float hx=rig_hand_x[1],hy=rig_hand_y[1];wd_line(hx,hy,hx+1.2f,hy-4.5f,.5f,PAL_PAINT(PAINT_HONEY,1));wd_blob_ol(hx+1.2f,hy-5.6f,1.1f,1.1f,0,0,PAL_PAINT(PAINT_SKY,2),0);rig_grip(1,0,.65f);}
        if(i==1){float hx=rig_hand_x[1],hy=rig_hand_y[1];wd_line(hx,hy,hx+2,hy-18,.32f,PAL_GRAY_L);wd_blob_ol(hx+2,hy-22,3.5f,4.5f,0,PAL_PAINT(PAINT_MINT,2),INK,WB_SHADE);rig_grip(1,0,.65f);}
    }
}
static inline void fog_bone_point(const Bones *b,float lx,float ly,float *x,float *y){
    float p=-15*b->s*b->squash,cs=cosf(b->lean),sn=sinf(b->lean);
    *x=b->x+lx*cs-(ly-p)*sn;*y=b->y+p+lx*sn+(ly-p)*cs+b->hip_dy*b->s;
}
/* The bright centre of each rib is redrawn at the same transform as
 * cast.c's actual rib. The rest of the skeleton remains in low light. */
static inline void fog_rib_light(const Bones *b,float pulse){
    for(int i=0;i<6;i++){
        float ring=fmaxf(0,fminf(1,b->ring[i]));
        float ry=-(31-(2.5f+(i-2.5f)*(1+b->rib_gap))*2.6f)*b->s*b->squash;
        float rd=b->rib_dx*b->s*((i&1)?1:-.7f)+ring*.35f*b->s*sinf(b->t*2.6f+i*2.f);
        float dy=ring*.3f*b->s*sinf(b->t*3.1f+i),w=(6.5f-fabsf(i-2.5f)*.6f)*b->s;
        float x,y;fog_bone_point(b,rd,ry+dy,&x,&y);
        wd_blob(x,y,w*.88f,(.64f+.24f*pulse)*b->s,b->lean,PAL_PAINT(PAINT_LAVENDER,pulse>.46f?2:1),0);
        wd_blob(x,y-.22f*b->s,w*.66f,.30f*b->s,b->lean,PAL_PAINT(PAINT_LAVENDER,2),0);
        if(pulse>.72f)wd_blob(x,y,w*.44f,.23f*b->s,b->lean,PAL_UI_CREAM,0);
    }
}
static inline void fog_red_eyes(const Bones *b,int mask){
    float hy=-41*b->s*b->squash,p=hy+5.5f*b->s,c=cosf(b->skull_tilt),s=sinf(b->skull_tilt);
    for(int i=0;i<2;i++)if(mask&(1<<i)){
        float lx=((i?2.4f:-2.4f)+.4f+b->look*1.3f)*b->s,ly=hy;
        float ax=lx*c-(ly-p)*s+b->skull_dx*b->s,ay=p+lx*s+(ly-p)*c+b->skull_dy*b->s,x,y;
        fog_bone_point(b,ax,ay,&x,&y);wd_blob(x,y,.78f*b->s,.83f*b->s,0,PAL_PAINT(PAINT_CHERRY,1),0);
        wd_blob(x-.14f*b->s,y-.17f*b->s,.32f*b->s,.35f*b->s,0,PAL_PAINT(PAINT_CHERRY,2),0);
    }
}
#endif
