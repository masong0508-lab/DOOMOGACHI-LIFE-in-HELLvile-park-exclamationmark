/* A full ray may walk 96 cells; the test checks every depth, including
 * repeated quantized depths and the first wall beyond checkpoint 64. */
#include <stdio.h>
#include <stdint.h>
#include "doomo/depth_clip.h"
static unsigned checks;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)
static void oracle(const DoomoDepthClip *raw,int n,int64_t d,int *top,int *bot) {
    int i; *top=0; *bot=239;
    for(i=0;i<n;i++) { if(raw[i].d>d)break; *top=raw[i].top; *bot=raw[i].bot; }
}
int main(void) {
    DoomoDepthClip raw[96],compact[96];
    unsigned seed=0x12345678u,trial;
    int i,n,top,bot,rt,rb,d;
    /* The old 64-entry list cannot hide a wall after 64 open cells. */
    n=0;
    for(i=0;i<96;i++) {
        raw[i]=(DoomoDepthClip){i*16,0,239};
        if(i==90) raw[i].bot=0;
        if(i>90) raw[i].bot=0;
        n=doomo_depth_clip_note(compact,n,96,raw[i].d,raw[i].top,raw[i].bot,0,239);
    }
    CHECK(n==1);
    doomo_depth_clip_at(compact,n,1600,0,239,&top,&bot);
    CHECK(top==0 && bot==0);
    for(trial=0;trial<256;trial++) {
        int y0=0,y1=239;
        d=0;n=0;
        for(i=0;i<96;i++) {
            seed=seed*1664525u+1013904223u;d+=(int)((seed>>24)&7u);
            if(y0<=y1) {
                if(seed&1u)y0+=(int)((seed>>16)&3u);else y1-=(int)((seed>>16)&3u);
            }
            if(y0>y1){y0=1;y1=0;}
            raw[i]=(DoomoDepthClip){d,(int16_t)y0,(int16_t)y1};
            n=doomo_depth_clip_note(compact,n,96,d,y0,y1,0,239);
        }
        CHECK(n<=96);
        for(i=-1;i<=d+1;i++) {
            oracle(raw,96,i,&rt,&rb);
            doomo_depth_clip_at(compact,n,i,0,239,&top,&bot);
            CHECK(rt==top && rb==bot);
        }
        {
            uint8_t live=(uint8_t)n;
            for(i=d+1;i>=-1;i--) {
                int k,expected=n;
                oracle(raw,96,i,&rt,&rb);
                while(expected && compact[expected-1].d>i)--expected;
                for(k=0;k<2;k++) { /* shadow, then body at the same depth */
                    doomo_depth_clip_take(compact,&live,i,0,239,&top,&bot);
                    CHECK(rt==top && rb==bot && live==expected);
                }
            }
        }
    }
    {
        /* Nonzero viewport origin and a column touched only by sparse
         * sprites. A closed far window reopens correctly in the foreground. */
        uint8_t live=3;
        const DoomoDepthClip steps[3]={{4,21,99},{12,35,80},{30,1,0}};
        doomo_depth_clip_take(steps,&live,INT64_MAX,20,100,&top,&bot);
        CHECK(live==3 && top==1 && bot==0);
        doomo_depth_clip_take(steps,&live,12,20,100,&top,&bot);
        CHECK(live==2 && top==35 && bot==80);
        doomo_depth_clip_take(steps,&live,INT64_MIN,20,100,&top,&bot);
        CHECK(live==0 && top==20 && bot==100);
        doomo_depth_clip_take(steps,&live,INT64_MIN,20,100,&top,&bot);
        CHECK(live==0 && top==20 && bot==100);
    }
    printf("Reference ray depth clips: %u checks, 0 failures; 96-step rays, duplicate depths and late occlusion\n",checks);
    return 0;
}
