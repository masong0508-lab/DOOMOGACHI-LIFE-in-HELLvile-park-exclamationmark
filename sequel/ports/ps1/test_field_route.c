/* Exercise the actual PS1 platform drawing and the real park entry point
 * without a MIPS runtime. SDK calls disappear with section garbage collection. */
#include <stdio.h>
#include <setjmp.h>
/* The BIOS header's file functions and seek enum belong to the console
 * libc; rename only the BIOS symbols in this host translation unit. */
#undef SEEK_SET
#undef SEEK_CUR
#undef SEEK_END
#define getc ps1_bios_getc
#define putc ps1_bios_putc
typedef jmp_buf JumpBuffer;
#include <psxapi.h>
#undef getc
#undef putc
#define main hoof_unused_ps1_main
#include "main.c"
#undef main
#include "../../slice/park_view.h"
#include "../../slice/slice.h"
#include <assert.h>

uint32_t doomo_image_new_uid(void) { static uint32_t uid=3; return ++uid; }

static void verify_stream(const HoofPs1Gpu *g)
{
    unsigned tris=0,tiles=0,start=0;
    while (start<g->used) {
        const uint32_t *p=g->words+start;
        unsigned len=p[0]>>24, op=p[1]>>24;
        assert((len==3 && (op==0x60 || op==0x62)) || (len==9 && op==0x34));
        assert(start+len<g->used);
        if (op==0x60 || op==0x62) {
            unsigned x=p[2]&65535,y=p[2]>>16,w=p[3]&65535,h=p[3]>>16;
            assert(w && h && x+w<=HOOF_GPU_W && y>=HOOF_GPU_TOP && y+h<=HOOF_GPU_END);
            ++tiles;
        } else {
            ++tris;
        }
        start+=len+1;
        assert((p[0]&0xffffffu)==(start==g->used ? 0xffffffu :
                                  ((uintptr_t)(g->words+start)&0xffffffu)));
    }
    assert(start==g->used && tris==2*g->quads && tiles);
}

int main(void)
{
    uint8_t art[16*24];
    for (unsigned i=0;i<sizeof art;i++) art[i]=(i%7==0 ? 0 : 136+(i%13));
    const DoomoImage resident={16,24,art,1}, housemate={16,24,art,2};
    unsigned maxwords=0,maxquads=0,views=0,overruns=0,empty=0;
    hoof_ps1_field_begin();
    assert(hoof_ps1_field_blend(4,24,210,40,140,157));
    assert(field_gpu.used==4 && !field_gpu.overflow);
    for (int k=0;k<3;k++) {
        unsigned a=(doomo_palette[140]>>(k*5))&31u;
        unsigned b=(doomo_palette[157]>>(k*5))&31u;
        assert(((field_words[1]>>(k*8))&255u)==((a+b)/2)*8u);
    }
    hoof_ps1_field_end();
    assert(!hoof_ps1_field_blend(4,24,210,40,140,157));
    hoof_park_prepare();
    for (int dusk=0;dusk<=1;dusk++) {
        for (int y=32;y<(int)HOOF_SLICE_H*HOOF_SLICE_CELL;y+=64)
            for (int x=32;x<(int)HOOF_SLICE_W*HOOF_SLICE_CELL;x+=64) {
                ParkPlay play={0};
                play.mode=dusk ? FIREFLIES : FREE_WALK;
                hoof_ps1_gpu_begin(&field_gpu,field_words,FIELD_GPU_WORDS);
                hoof_park_view(x,y,&resident,1,0,dusk ? HOOF_CALL_EN_ROUTE : HOOF_CALL_IDLE,
                               dusk,1,&housemate,&play,(x&64) ? 12 : 0);
                assert(!field_capture && field_gpu.used);
                if (field_gpu.used>maxwords) maxwords=field_gpu.used;
                if (field_gpu.quads>maxquads) maxquads=field_gpu.quads;
                if (!field_gpu.quads) ++empty;
                if (field_gpu.overflow) ++overruns;
                verify_stream(&field_gpu);
                ++views;
            }
    }
    printf("Hoof PS1 real park entry: %u camera/day-night views, max %u/%u GPU words and %u textured quads, %u overflows, %u untextured views\n",
           views,maxwords,FIELD_GPU_WORDS,maxquads,overruns,empty);
    assert(maxquads && !overruns && empty<views/10);

    /* A software fallback explicitly repaints the ground, geometry and
     * actors while leaving no native work queued. */
    hoof_ps1_gpu_begin(&field_gpu,field_words,FIELD_GPU_WORDS);
    field_disable=1;
    hoof_park_view(320,768,&resident,0,0,0,0,1,&housemate,NULL,0);
    assert(!field_capture && !field_gpu.used && frame[38][120]!=frame[80][120]);
    return 0;
}
