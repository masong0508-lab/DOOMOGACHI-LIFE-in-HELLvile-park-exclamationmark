/* Compare the PS2 field renderer's direct indexed spans with the portable
 * clipped scan converter, using identical PS2 scenery and camera settings. */
#include <stdio.h>
#include <string.h>
#include "game2d.h"
#include "../../sequel/slice/park_view.h"
#include "../../sequel/slice/slice.h"

void ref_park_prepare(void);
void ref_park_phase(unsigned stride);
void ref_park_ps2_tick(void);
void ref_park_view(int,int,const DoomoImage *,int,unsigned,unsigned,int,int,const DoomoImage *,const ParkPlay *,int);

static uint8_t reference[PS2_GAME_W*PS2_GAME_H];
static const uint8_t person[16*24]={[8]=5,[24]=6,[25]=7,[281]=8};
static const DoomoImage body={16,24,person,11};

static int compare_view(int x, int y, unsigned step, unsigned stage, const ParkPlay *play, int lift)
{
    int escorting=stage==HOOF_CALL_EN_ROUTE;
    int supplied=!!(step&2u), facing=(int)(step&3u);
    hoof_park_phase(step&31u); ref_park_phase(step&31u);
    hoof_park_ps2_tick(); ref_park_ps2_tick();
    ref_park_view(x,y,&body,supplied,step%3,stage,escorting,facing,&body,play,lift);
    memcpy(reference,ps2_indexed_fb,sizeof reference);
    hoof_park_view(x,y,&body,supplied,step%3,stage,escorting,facing,&body,play,lift);
    if (!memcmp(reference,ps2_indexed_fb,sizeof reference)) return 1;
    fprintf(stderr,"PS2 field differs from portable spans at (%d,%d), phase %u\n",x,y,step);
    return 0;
}

static int check_stage(int x, int y, unsigned step, unsigned stage)
{
    return compare_view(x,y,step,stage,NULL,0);
}

static int check_view(int x, int y, unsigned step)
{
    return check_stage(x,y,step,(step&1u) ? HOOF_CALL_EN_ROUTE : 0);
}

/* The PS2 lens is offset. A walk behind the south lamp must leave every
 * pixel of the 16x24 player visible, even off the centre line. */
static int check_sightline(void)
{
    uint8_t solid[16*24];
    memset(solid,211,sizeof solid);
    const DoomoImage marker={16,24,solid,12};
    for (int x=774;x<=794;x+=2) {
        /* The chase camera eases; let it settle on each step. */
        for (int settle=0; settle<8; ++settle)
            hoof_park_view(x,860,&marker,0,0,HOOF_BELL_CLEAR,0,0,NULL,NULL,0);
        for (int y=84;y<108;++y) for (int sx=97;sx<113;++sx) {
            if (ps2_indexed_fb[y*PS2_GAME_W+sx]!=211) {
                fprintf(stderr,"Lamp covered player at %d, screen %d,%d\n",x,sx,y);
                return 0;
            }
        }
    }
    return 1;
}

/* At this fixed camera the lower rim ends at row 83. Sample below
 * both the rim and the splash crests. Advance only the mill clock, so
 * any motion here must be the reflected arc. The near bank curves
 * inwards and must stay dry, even when the ripple shifts sideways. */
static int check_mill(int evening)
{
    unsigned moving=0;
    for (unsigned tick=0;tick<128;++tick) {
        hoof_park_ps2_tick();
        hoof_park_view(168,404,&body,0,0,evening,0,0,NULL,NULL,0);
        if (!tick) memcpy(reference,ps2_indexed_fb,sizeof reference);
        for (int y=93;y<124;++y) for (int x=0;x<PS2_GAME_W;++x) {
            int i=y*PS2_GAME_W+x;
            if (reference[i]==ps2_indexed_fb[i]) continue;
            if (y>=100 || x<89 || x>107-(y-93)) {
                fprintf(stderr,"Mill reflection escaped the inlet at %d,%d\n",x,y);
                return 0;
            }
            ++moving;
        }
    }
    if (!moving) fputs("No wheel reflection below the spray\n",stderr);
    return moving!=0;
}

int main(void)
{
    unsigned frames=0;
    hoof_park_prepare(); ref_park_prepare();
    for (int y=75;y<17*64;y+=33) {
        for (int x=73;x<23*64;x+=39) {
            char tile=hoof_slice_tile((unsigned)x/64,(unsigned)y/64);
            if (tile=='#' || tile=='~') continue;
            if (!check_view(x,y,++frames)) return 1;
        }
    }
    for (unsigned i=0;i<32;++i)
        if (!check_view(168,404,++frames)) return 1;
    for (unsigned stage=HOOF_BELL_WAITING;stage<=HOOF_BELL_CLEAR;++stage) {
        for (int dx=-96;dx<=96;dx+=4) {
            if (!check_stage(640+dx,736,++frames,stage) ||
                !check_stage(768+dx,864,++frames,stage)) return 1;
        }
    }
    for (int mode=SLALOM;mode<=STARFALL;++mode) {
        ParkPlay game={.mode=mode,.dash=1,.dx=8};
        int x=mode==FIREFLIES ? 610 : 1120;
        int y=mode==SLALOM ? 920 : mode==FIREFLIES ? 292 : 510;
        for (int t=0;t<48;++t) {
            game.ticks=t;
            game.trail=t/12;
            for (int i=0;i<4;++i) {
                int type=mode==SLALOM ? GATE : mode==FIREFLIES ? FLY : STAR;
                int h=mode==SLALOM ? 16 : mode==FIREFLIES ? 14+31*(i&1) : 105-2*t;
                game.targets[i]=(ParkTarget){x-99+66*i,y-85+t,h,type+(i&1),1};
            }
            if (!compare_view(x,y,++frames,0,&game,park_lift(t%24))) return 1;
        }
    }
    if (!check_sightline()) return 1;
    /* Stay in the avenue with the mill out of frame. The pennant is
     * the only moving surface above the counter in this view. */
    for (unsigned light=0;light<2;++light) {
        unsigned changes=0;
        for (unsigned t=0;t<128;t+=4) {
            for (int i=0;i<4;++i) hoof_park_ps2_tick();
            hoof_park_view(640,920,&body,0,0,light ? HOOF_CALL_EN_ROUTE : 0,0,0,NULL,NULL,0);
            if (!t) memcpy(reference,ps2_indexed_fb,sizeof reference);
            for (int y=15;y<40;++y) for (int x=120;x<147;++x) {
                int k=y*PS2_GAME_W+x;
                changes+=ps2_indexed_fb[k]!=reference[k];
            }
        }
        if (!changes) {
            fprintf(stderr,"Market pennant did not move (dusk=%u)\n",light);
            return 1;
        }
    }
    hoof_park_view(168,404,&body,0,0,0,0,0,NULL,NULL,0);
    memcpy(reference,ps2_indexed_fb,sizeof reference);
    for (unsigned t=0;t<5;++t) hoof_park_ps2_tick();
    hoof_park_view(168,404,&body,0,0,0,0,0,NULL,NULL,0);
    if (!memcmp(reference,ps2_indexed_fb,sizeof reference)) {
        fputs("Stationary camera did not see the waterwheel turn\n",stderr);
        return 1;
    }
    if (!check_mill(0) || !check_mill(HOOF_CALL_EN_ROUTE)) return 1;
    printf("Hoof PS2 field: %u indexed frames match, including moving paddles\n",frames);
    return 0;
}
