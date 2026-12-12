/* Compact, depth-ordered sprite visibility windows for reference raycasters.
 * DDA depth is nondecreasing. Retain only changed windows and the last
 * window at equal integer depth, which is exactly what a linear query saw. */
#ifndef DOOMO_DEPTH_CLIP_H
#define DOOMO_DEPTH_CLIP_H
#include <stdint.h>
#include <string.h>
typedef struct { int32_t d; int16_t top, bot; } DoomoDepthClip;
static inline int doomo_depth_clip_note(DoomoDepthClip *a,int n,int cap,int32_t d,
                                        int top,int bot,int initial_top,int initial_bot)
{
    int old_top=n?a[n-1].top:initial_top, old_bot=n?a[n-1].bot:initial_bot;
    if(top>bot){top=1;bot=0;} /* closed window, before narrowing to int16 */
    if(top==old_top && bot==old_bot)return n;
    if(n && a[n-1].d==d){a[n-1].top=(int16_t)top;a[n-1].bot=(int16_t)bot;return n;}
    if(n<cap)a[n++]=(DoomoDepthClip){d,(int16_t)top,(int16_t)bot};
    return n;
}
static inline void doomo_depth_clip_at(const DoomoDepthClip *a,int n,int64_t d,
                                       int initial_top,int initial_bot,int *top,int *bot)
{
    int lo=0,hi=n;
    if(n && a[n-1].d<=d){*top=a[n-1].top;*bot=a[n-1].bot;return;}
    while(lo<hi){int mid=lo+(hi-lo)/2;if(a[mid].d<=d)lo=mid+1;else hi=mid;}
    *top=lo?a[lo-1].top:initial_top;
    *bot=lo?a[lo-1].bot:initial_bot;
}
/* Far-to-near drawing may retire the checkpoints past the current
 * sprite depth. Each ray walks its suffix only once per frame; equal
 * depths (including a shadow followed by its body) retain the window.
 * The caller must reset count before the next raycast. Use _at for
 * arbitrary-order queries. */
static inline void doomo_depth_clip_take(const DoomoDepthClip *a,uint8_t *count,int64_t d,
                                         int initial_top,int initial_bot,int *top,int *bot)
{
    int n=*count;
    while(n && a[n-1].d>d)--n;
    if(n!=*count)*count=(uint8_t)n;
    *top=n?a[n-1].top:initial_top;
    *bot=n?a[n-1].bot:initial_bot;
}
/* Insert a projected sprite into the existing far-to-near arrays.
 * Explicit source-index ties let the collector visit the usually
 * nearest-first input backwards without changing transparent layering.
 * Append fast; use binary search and bulk moves for a crowded span.
 * The caller owns capacity and supplies each original index once. */
static inline void doomo_sprite_insert(int64_t *depth,int16_t *order,int n,
                                       int64_t d,int16_t idx)
{
    int lo=0,hi=n;
    if(!n || depth[n-1]>d || (depth[n-1]==d && order[n-1]<idx))lo=n;
    while(lo<hi){
        int mid=lo+(hi-lo)/2;
        if(depth[mid]>d || (depth[mid]==d && order[mid]<idx))lo=mid+1;
        else hi=mid;
    }
    if(lo<n){
        memmove(depth+lo+1,depth+lo,(size_t)(n-lo)*sizeof(*depth));
        memmove(order+lo+1,order+lo,(size_t)(n-lo)*sizeof(*order));
    }
    depth[lo]=d;order[lo]=idx;
}
/* Exact nearest-neighbour texel stepping for clipped sprite spans.
 * start < span; source and span are nonzero and at most 65535.
 * The initial product fits uint32_t. After setup each sample uses
 * additions and one carry, including minification (step > 1). */
typedef struct { uint32_t texel,rem,step,inc,span; } DoomoSpriteAxis;
static inline DoomoSpriteAxis doomo_sprite_axis_init(uint32_t start,uint32_t source,uint32_t span)
{
    uint32_t num=start*source;
    DoomoSpriteAxis a={num/span,num%span,source/span,source%span,span};
    return a;
}
static inline uint32_t doomo_sprite_axis_next(DoomoSpriteAxis *a)
{
    uint32_t texel=a->texel;
    a->texel+=a->step;
    a->rem+=a->inc;
    if(a->rem>=a->span){a->rem-=a->span;++a->texel;}
    return texel;
}
#endif
