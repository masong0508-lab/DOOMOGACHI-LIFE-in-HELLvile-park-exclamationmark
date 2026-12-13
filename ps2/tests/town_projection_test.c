/* Black-box checks against the PS2 game's normal plat_overworld entry.
 * Use production map heights, palette and textures, including transparent
 * billboard texels. Viewport guards represent the rest of the HUD. */
#include "frame_ref.h"
#include "town_diagnostics.h"
#include "doomo/plat_ext.h"
#include <stdio.h>
#include <string.h>

enum { SIDE=32, CENTER=16*64+32, W=PS2_GAME_W, H=PS2_GAME_H };
uint8_t ps2_indexed_fb[W*H];
static uint8_t clean[W*H], first[W*H], a_pixels[16*24], b_pixels[16*24];
static const DoomoMapDef flat_def={.name="Town camera field",.w=SIDE,.h=SIDE};
static const DoomoMapDef raised_def={.name="Town camera wall",.w=SIDE,.h=SIDE};
static DoomoMap field;
static int failures, checks;

void plat_rect(int x, int y, int w, int h, uint8_t c)
{
    for (int j=DOOMO_MAX(0,y); j<DOOMO_MIN(y+h,H); ++j)
        for (int i=DOOMO_MAX(0,x); i<DOOMO_MIN(x+w,W); ++i)
            ps2_indexed_fb[j*W+i]=c;
}

static void check(int pass, const char *name)
{
    ++checks;
    if (!pass) { fprintf(stderr,"PS2 town: %s\n",name); ++failures; }
}

static void paint(DoomoOverworldView *v, const DoomoBillboard *figures, int count)
{
    v->sprites=figures;
    v->sprite_count=count;
    memset(ps2_indexed_fb,0xa5,sizeof ps2_indexed_fb);
    plat_overworld(v);
}

typedef struct { int height, width, area; } Footprint;
static Footprint changed(const uint8_t *background)
{
    int left=W,top=H,right=-1,bottom=-1,area=0;
    for (int y=0; y<H; ++y)
        for (int x=0; x<W; ++x) if (ps2_indexed_fb[y*W+x]!=background[y*W+x]) {
            left=DOOMO_MIN(left,x); right=DOOMO_MAX(right,x);
            top=DOOMO_MIN(top,y); bottom=DOOMO_MAX(bottom,y);
            ++area;
        }
    return (Footprint){area ? bottom-top+1 : 0,area ? right-left+1 : 0,area};
}

static fix16 pos(int units) { return (fix16)(units*65536); }

int main(void)
{
    field.def=&flat_def; field.w=field.h=SIDE; field.ambient=15;
    for (int i=0; i<SIDE*SIDE; ++i)
        field.cells[i]=(DoomoCell){.floor_tex=TEX_GRASS,.ceil_tex=DOOMO_TEX_SKY,.light=15};
    palette_init();
    DoomoOverworldView v={.map=&field,.cx=pos(CENTER),.cy=pos(CENTER),
                          .vx=9,.vy=13,.vw=W-23,.vh=H-36,.daylight=15};
    paint(&v,NULL,0);
    memcpy(clean,ps2_indexed_fb,sizeof clean);
    int guard_ok=1,covered=0;
    for (int y=0; y<H; ++y)
        for (int x=0; x<W; ++x) {
            int inside=x>=v.vx && x<v.vx+v.vw && y>=v.vy && y<v.vy+v.vh;
            if (inside) covered+=clean[y*W+x]!=0xa5;
            else if (clean[y*W+x]!=0xa5) guard_ok=0;
        }
    check(guard_ok && covered>v.vw*v.vh*9/10,"town must fill its inset viewport and preserve HUD guards");
    check(plat_overworld_edge_follow(),"the shipping polygon camera must follow the player to shore");

    for (int y=0; y<24; ++y)
        for (int x=0; x<16; ++x) {
            a_pixels[y*16+x]=x<3 ? 0 : PAL_RAMP(RAMP_CANDY,6);
            b_pixels[y*16+x]=x<3 ? 0 : PAL_RAMP(RAMP_VAPE,6);
        }
    DoomoImage a={16,24,a_pixels,41},b={16,24,b_pixels,42};
    DoomoBillboard walkers[2]={
        {.x=pos(CENTER),.y=pos(CENTER-3*64),.img=&a,.scale=512,.flags=BB_FULLBRIGHT},
        {.x=pos(CENTER),.y=pos(CENTER+2*64),.img=&b,.scale=512,.flags=BB_FULLBRIGHT}
    };
    /* Empty rows, holes, odd crop offsets and both flip directions must
     * preserve screen-space checkerboard parity, including the first texel. */
    for (int y=6; y<9; ++y) memset(b_pixels+y*16,0,16);
    for (int y=10; y<18; ++y) memset(b_pixels+y*16+8,0,3);
    for (int i=0; i<6; ++i) {
        DoomoBillboard crop=walkers[1];
        crop.x=pos(CENTER+(i/2-1)*94);
        if (i&1) crop.flags|=BB_FLIPX;
        paint(&v,&crop,1);
        check(changed(clean).area>0,"masked test needs visible pixels");
        memcpy(first,ps2_indexed_fb,sizeof first);
        crop.flags|=BB_TRANSLUCENT;
        paint(&v,&crop,1);
        int ok=1;
        for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
            int k=y*W+x;
            if (ps2_indexed_fb[k]!=(((x+y)&1) ? clean[k] : first[k])) ok=0;
        }
        check(ok,"clipped translucent pixels must match the full sprite on alternate squares");
    }
    paint(&v,walkers,1); Footprint far=changed(clean);
    paint(&v,walkers+1,1); Footprint near=changed(clean);
    check(far.area>0 && near.height>far.height && near.width>far.width,
          "an approaching upright sprite must grow in both dimensions");

    walkers[0].y=pos(CENTER-14); walkers[1].y=pos(CENTER+10);
    paint(&v,walkers,2); memcpy(first,ps2_indexed_fb,sizeof first);
    DoomoBillboard reverse[]={walkers[1],walkers[0]};
    paint(&v,reverse,2);
    check(!memcmp(ps2_indexed_fb,first,sizeof first),"overlapping residents must be independent of submission order");
    walkers[0].flags|=BB_FLIPX;
    paint(&v,walkers,1); memcpy(first,ps2_indexed_fb,sizeof first);
    walkers[0].flags&=(uint8_t)~BB_FLIPX;
    paint(&v,walkers,1);
    check(changed(first).area>0,"mirroring must move the asymmetric transparent edge");

    walkers[0].y=pos(CENTER-64);
    paint(&v,walkers,1);
    int exposed=changed(clean).area;
    check(exposed>0,"rear walker visible on the open lawn");
    field.def=&raised_def; /* same storage, new area */
    for (int x=14; x<=18; ++x) {
        DoomoCell *c=&field.cells[16*SIDE+x];
        c->wall=TEX_PASTEL_BRICK; c->floor_tex=TEX_COBBLE; c->ceil_h=48;
    }
    paint(&v,NULL,0);
    const Ps2TownDiagnostics *stats=ps2_town_diagnostics();
    check(stats->cells>0 && stats->cells<SIDE*SIDE && stats->ground_faces && stats->roof_faces &&
          stats->wall_faces && stats->spans && changed(clean).area>900,
          "building must submit visible roof and wall geometry within a culled footprint");
    memcpy(first,ps2_indexed_fb,sizeof first);
    paint(&v,walkers,1);
    check(changed(first).area==0,"front wall must occlude the rear walker");
    walkers[0].y=pos(CENTER+2*64);
    paint(&v,walkers,1);
    check(changed(first).area>0,"walker on the near path must appear in front of the wall");
    /* With a low roof, the same sprite's upper body should clear the
     * parapet while the lower body remains behind it. */
    for (int x=14; x<=18; ++x) field.cells[16*SIDE+x].ceil_h=12;
    ++field.time;
    walkers[0].y=pos(CENTER-64);
    paint(&v,NULL,0); memcpy(first,ps2_indexed_fb,sizeof first);
    paint(&v,walkers,1);
    int partial=changed(first).area;
    check(partial>0 && partial<exposed,"a low roof must occlude only part of the rear walker");
    v.vx=-7; v.vy=-5; v.vw=19; v.vh=17; v.daylight=0; v.tint=TINT_PURPLE; v.tint_level=8;
    for (int corner=0; corner<4; ++corner) {
        v.cx=pos((corner&1) ? SIDE*64-1 : 1); v.cy=pos((corner&2) ? SIDE*64-1 : 1);
        paint(&v,NULL,0);
        check(ps2_indexed_fb[W*H-1]==0xa5 && ps2_indexed_fb[W+1]!=0xa5 &&
              ps2_town_diagnostics()->focus_x==v.cx/65536.0f &&
              ps2_town_diagnostics()->focus_y==v.cy/65536.0f,"shore follow and cropped viewport");
    }
    printf("PS2 polygon town: %d checks, %d failures (far %dx%d, near %dx%d)\n",
           checks,failures,far.width,far.height,near.width,near.height);
    return failures!=0;
}
