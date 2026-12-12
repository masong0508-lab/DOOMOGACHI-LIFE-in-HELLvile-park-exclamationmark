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
void ref_park_view(int,int,const DoomoImage *,int,unsigned,unsigned,int,int,const DoomoImage *);

static uint8_t reference[PS2_GAME_W*PS2_GAME_H];
static const uint8_t person[16*24]={[8]=5,[24]=6,[25]=7,[281]=8};
static const DoomoImage body={16,24,person,11};

static int check_view(int x, int y, unsigned step)
{
    int evening=(step&1u) ? HOOF_CALL_EN_ROUTE : 0;
    int supplied=!!(step&2u), facing=(int)(step&3u);
    hoof_park_phase(step&31u); ref_park_phase(step&31u);
    hoof_park_ps2_tick(); ref_park_ps2_tick();
    ref_park_view(x,y,&body,supplied,step%3,evening,!!evening,facing,&body);
    memcpy(reference,ps2_indexed_fb,sizeof reference);
    hoof_park_view(x,y,&body,supplied,step%3,evening,!!evening,facing,&body);
    if (!memcmp(reference,ps2_indexed_fb,sizeof reference)) return 1;
    fprintf(stderr,"PS2 field differs from portable spans at (%d,%d), phase %u\n",x,y,step);
    return 0;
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
    hoof_park_view(168,404,&body,0,0,0,0,0,NULL);
    memcpy(reference,ps2_indexed_fb,sizeof reference);
    for (unsigned t=0;t<5;++t) hoof_park_ps2_tick();
    hoof_park_view(168,404,&body,0,0,0,0,0,NULL);
    if (!memcmp(reference,ps2_indexed_fb,sizeof reference)) {
        fputs("Stationary camera did not see the waterwheel turn\n",stderr);
        return 1;
    }
    printf("Hoof PS2 field: %u indexed frames match, including moving paddles\n",frames);
    return 0;
}
