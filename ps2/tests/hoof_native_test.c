#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game2d.h"
#include <dmaKit.h>
#include "../../sequel/slice/park_view.h"
#include "../../sequel/slice/slice.h"
#include "doomo/palette.h"
#include "doomo/platform.h"

void ref_park_prepare(void);
void ref_park_view(int,int,const DoomoImage *,int,unsigned,unsigned,int,int,const DoomoImage *,const ParkPlay *,int);
/* Native composition holds the already-loaded software texture between fields. */
void dmaKit_wait_fast(void) { assert(0 && "unexpected DMA"); }
void SyncDCache(void *start,void *end) { (void)start; (void)end; assert(0 && "unexpected upload"); }
void dmaKit_send_chain(u16 channel,void *data,u32 count)
{ (void)channel;(void)data;(void)count; assert(0 && "unexpected DMA"); }
static int left,top,back,tri,over,phase,lit,protected_pixel;

void gsKit_prim_sprite(GSGLOBAL *g,float x,float y,float r,float b,int z,u64 col)
{ (void)g;(void)x;(void)y;(void)r;(void)b;(void)z;(void)col; }
void gsKit_prim_sprite_texture(GSGLOBAL *g,GSTEXTURE *t,float x,float y,float u,float v,
                               float r,float b,float s,float w,int z,u64 col)
{
    (void)g;(void)t;(void)z;(void)col;
    assert(x==left+u*2 && y==top+v*2 && r==left+s*2 && b==top+w*2);
    if (u==0 && v==0 && s==240 && w==160) {
        assert(phase==0); phase=1; back++;
    } else {
        assert(phase>=2); phase=3; over++;
        if (u<=30 && s>30 && v<=35 && w>35) protected_pixel=1;
    }
}
void gsKit_prim_triangle_gouraud_3d(GSGLOBAL *g,float x,float y,int z,
                                  float r,float s,int z1,float p,float q,int z2,
                                  u64 a,u64 b,u64 c)
{
    (void)g;(void)z;(void)z1;(void)z2;
    assert(phase==1 || phase==2); phase=2; tri++;
    assert(x>=left && x<=left+480 && r>=left && r<=left+480 && p>=left && p<=left+480);
    assert(y>=top+30 && y<=top+248 && s>=top+30 && s<=top+248 && q>=top+30 && q<=top+248);
    if (a!=b || b!=c) lit++;
}
static void verify_live_park(void)
{
    static uint8_t baseline[PS2_GAME_W*PS2_GAME_H];
    static const uint8_t body_pixels[16*24]={[8]=5,[24]=6,[25]=7,[281]=8};
    const DoomoImage body={16,24,body_pixels,11};
    const int cameras[][2]={{168,404},{640,920},{785,860},{712,930}};
    GSGLOBAL gs={640,480};
    left=80;top=80;
    ps2_hoof_test_fit(&gs);
    hoof_park_prepare();
    ref_park_prepare();
    unsigned crowns=0;
    for(unsigned i=0;i<sizeof cameras/sizeof *cameras;i++) for(int dusk=0;dusk<2;dusk++){
        int x=cameras[i][0],y=cameras[i][1];
        unsigned stage=dusk ? HOOF_CALL_EN_ROUTE : 0;
        ref_park_view(x,y,&body,1,1,stage,dusk,1,&body,NULL,0);
        memcpy(baseline,ps2_indexed_fb,sizeof baseline);
        plat_begin_frame();
        hoof_park_view(x,y,&body,1,1,stage,dusk,1,&body,NULL,0);
        plat_end_frame();
        assert(!memcmp(baseline,ps2_indexed_fb,sizeof baseline));
        back=tri=over=phase=lit=0;
        ps2_game2d_present(&gs,0);
        printf("Hoof live GS camera %u, dusk %d: %d triangles, %d overlays\n",i,dusk,tri,over);
        assert(back==1 && tri>=4 && over>=10 && lit);
        HoofPs2NativeStats stats=ps2_hoof_native_stats();
        assert(stats.status==HOOF_NATIVE_ACTIVE && stats.triangles==tri && stats.overlay_runs==over);
        crowns+=stats.crown_triangles;
    }
    assert(crowns>0);
    printf("Native crown facets across live cases: %u\n",crowns);
}

int main(void)
{
    const HoofParkPoint ground[]={{-40,5},{260,5},{200,130},{-30,130}};
    for (int mode=0;mode<2;mode++) {
        GSGLOBAL gs={640,mode ? 448 : 480};
        left=80; top=(gs.Height-320)/2;
        ps2_hoof_test_fit(&gs);
        plat_begin_frame();
        ps2_hoof_terrain_begin();
        ps2_hoof_terrain_polygon(ground,4,3,15,124);
        ps2_hoof_terrain_seal();
        plat_rect(28,34,5,4,6);
        plat_end_frame();
        for(int held=0;held<2;held++){
            back=tri=over=phase=lit=protected_pixel=0;
            ps2_game2d_present(&gs,0);
            assert(back==1 && tri>=2 && over>=1 && lit && protected_pixel);
            assert(ps2_indexed_fb[35*240+30]==6);
        }
        uint32_t ticks, after;
        ps2_game2d_probe(&ticks,0,0);
        ps2_hoof_native_endpoint_begin();
        ps2_hoof_terrain_begin();
        ps2_hoof_terrain_polygon(ground,4,3,15,124);
        ps2_hoof_terrain_seal();
        plat_rect(30,35,1,1,6);
        ps2_hoof_native_endpoint_end();
        ps2_game2d_probe(&after,0,0);
        assert(ticks==after);
        back=tri=over=phase=protected_pixel=0;
        ps2_game2d_present(&gs,0);
        assert(back==1 && tri && over && protected_pixel);
        plat_begin_frame();
        plat_end_frame();
        back=tri=over=phase=0;
        ps2_game2d_present(&gs,0);
        assert(back==1 && tri==0 && over==0);
        plat_begin_frame();
        ps2_hoof_terrain_begin();
        for(int i=0;i<1000;i++) ps2_hoof_terrain_polygon(ground,4,3,15,124);
        ps2_hoof_terrain_seal();
        plat_end_frame();
        back=tri=over=phase=0;
        ps2_game2d_present(&gs,0);
        assert(back==1 && tri==0 && over==0);
        assert(ps2_hoof_native_stats().status==HOOF_NATIVE_TERRAIN_LIMIT);
        plat_begin_frame();
        ps2_hoof_terrain_begin();
        ps2_hoof_terrain_polygon(ground,4,3,15,124);
        ps2_hoof_terrain_seal();
        for (int y=20;y<40;y++) for (int x=0;x<240;x+=2) plat_rect(x+(y&1),y,1,1,6);
        plat_end_frame();
        back=tri=over=phase=0;
        ps2_game2d_present(&gs,0);
        assert(back==1 && tri==0 && over==0);
        assert(ps2_hoof_native_stats().status==HOOF_NATIVE_OVERLAY_LIMIT);
    }
    verify_live_park();
    puts("Hoof native GS mock: clipped, lit and composited; held frames and fallback passed");
}
