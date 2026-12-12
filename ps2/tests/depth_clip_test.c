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
    {
        /* Compare reverse collection against the original forward stable
         * insertion pass, including skipped entries and extreme depths. */
        int64_t src[256],expected[256],actual[256];
        int16_t want[256],got[256];
        uint8_t visible[256];
        unsigned entries=0;
        for(trial=0;trial<20000;trial++){
            int count=(int)(trial%257u),old_n=0,new_n=0;
            for(i=0;i<count;i++){
                int j;
                seed=seed*1664525u+1013904223u;
                visible[i]=(uint8_t)((seed>>24)%8u!=0);
                switch(trial%6u){
                case 0:src[i]=(int64_t)i*65536;break;
                case 1:src[i]=(int64_t)(256-i)*65536;break;
                case 2:src[i]=65536;break;
                case 3:src[i]=(int64_t)((seed>>16)%8u)*65536;break;
                case 4:src[i]=(seed&1u)?INT64_MAX:INT64_MIN;break;
                default:src[i]=(int64_t)seed-INT64_C(2147483648);break;
                }
                if(!visible[i])continue;
                j=old_n++;
                while(j>0 && expected[j-1]<src[i]){
                    expected[j]=expected[j-1];want[j]=want[j-1];--j;
                }
                expected[j]=src[i];want[j]=(int16_t)i;
            }
            for(i=count-1;i>=0;i--)if(visible[i]){
                doomo_sprite_insert(actual,got,new_n,src[i],(int16_t)i);
                new_n++;
            }
            CHECK(new_n==old_n);
            for(i=0;i<old_n;i++)CHECK(actual[i]==expected[i] && got[i]==want[i]);
            entries+=(unsigned)old_n;
        }
        printf("Reference sprite ordering: 20000 layouts, %u entries, 0 mismatches\n",entries);
    }
    {
        /* Exact texel coordinates for clipped spans, both orientations,
         * minification and magnification, including 16-bit image limits. */
        unsigned samples=0;
        for(trial=0;trial<50000;trial++){
            uint32_t source,span,start,len,k;
            DoomoSpriteAxis axis;
            seed=seed*1664525u+1013904223u;
            source=1u+((seed>>8)%65535u);
            seed=seed*1664525u+1013904223u;
            span=1u+((seed>>8)%65535u);
            if(trial%5u==0)source=1u;
            if(trial%5u==1)span=1u;
            if(trial%5u==2)source=span;
            if(trial%5u==3){source=65535u;span=65535u;}
            seed=seed*1664525u+1013904223u;
            start=(seed>>8)%span;
            if(trial%7u==0)start=0;
            if(trial%7u==1)start=span-1u;
            len=span-start;
            if(len>128u)len=128u;
            axis=doomo_sprite_axis_init(start,source,span);
            for(k=0;k<len;k++){
                uint32_t want=(uint32_t)(((uint64_t)(start+k)*source)/span);
                uint32_t got=doomo_sprite_axis_next(&axis);
                CHECK(got==want && got<source);
                CHECK(source-1u-got==source-1u-want);
                ++samples;
            }
        }
        printf("Reference sprite sampling: 50000 clipped spans, %u samples, 0 mismatches\n",samples);
    }
    printf("Reference ray depth clips: %u checks, 0 failures; 96-step rays, duplicate depths and late occlusion\n",checks);
    return 0;
}
