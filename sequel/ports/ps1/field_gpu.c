#include "field_gpu.h"
#include <stddef.h>

void hoof_ps1_gpu_begin(HoofPs1Gpu *g, uint32_t *words, unsigned cap)
{
    *g=(HoofPs1Gpu){words,NULL,0,cap,0,0};
}

/* Build a forward linked list, preserving the field painter's order.
 * The PS1 DMA tags keep the low 24 address bits and the payload length. */
static uint32_t *packet(HoofPs1Gpu *g, unsigned len)
{
    if (g->overflow || len+1>g->cap-g->used) {
        g->overflow=1;
        return NULL;
    }
    uint32_t *p=g->words+g->used;
    if (g->last) *g->last=(*g->last & 0xff000000u) | ((uintptr_t)p & 0xffffffu);
    g->used+=len+1;
    *p=(len<<24) | 0xffffffu;
    g->last=p;
    return p+1;
}

static uint32_t xy(int x,int y)
{
    return (uint16_t)x | ((uint32_t)(uint16_t)y<<16);
}

static uint32_t shade(uint16_t rgb,int scale)
{
    uint32_t out=0;
    for (int i=0;i<3;i++,rgb>>=5) {
        unsigned channel=(rgb&31u)*8u;
        channel=channel*(unsigned)scale/128u;
        out|=(channel>255u ? 255u : channel)<<(i*8);
    }
    return out;
}

void hoof_ps1_gpu_rect(HoofPs1Gpu *g,int x,int y,int w,int h,uint16_t rgb)
{
    hoof_ps1_gpu_rect_mode(g,x,y,w,h,rgb,0);
}

/* A checkered (dithered) pair paint becomes one 50/50 blended rectangle:
 * the same average colour as the software dither, in four words instead
 * of one tile per pixel. */
void hoof_ps1_gpu_blend(HoofPs1Gpu *g,int x,int y,int w,int h,uint16_t rgb)
{
    hoof_ps1_gpu_rect_mode(g,x,y,w,h,rgb,1);
}

void hoof_ps1_gpu_rect_mode(HoofPs1Gpu *g,int x,int y,int w,int h,uint16_t rgb,int blend)
{
    int r=x+w,b=y+h;
    if (x<0) x=0;
    if (y<HOOF_GPU_TOP) y=HOOF_GPU_TOP;
    if (r>HOOF_GPU_W) r=HOOF_GPU_W;
    if (b>HOOF_GPU_END) b=HOOF_GPU_END;
    if (r<=x || b<=y) return;
    uint32_t *p=packet(g,3);
    if (!p) return;
    p[0]=(blend ? 0x62000000u : 0x60000000u) | shade(rgb,128);
    p[1]=xy(x,y);
    p[2]=xy(r-x,b-y);
}

static void triangle(HoofPs1Gpu *g,const HoofPs1Vertex *v,const unsigned *idx,
                     uint16_t rgb,unsigned material)
{
    static const unsigned u[]={0,15,15,0},t[]={0,0,15,15};
    enum { TPAGE_15BPP=(2<<7) | (HOOF_GPU_ATLAS_X/64) };
    uint32_t *p=packet(g,9);
    if (!p) return;
    for (unsigned i=0;i<3;i++) {
        unsigned j=idx[i];
        int d=v[j].depth;
        if (d<68) d=68;
        if (d>850) d=850;
        /* Taper the lit ridge toward the eaves and let wall bases
         * sit in shadow. Shared corners use the same light on both faces. */
        int light=73-(d-68)/64;
        if (material==HOOF_GPU_ROOF) light+=j<2 ? 6 : -4;
        if (material==HOOF_GPU_SIDING) light+=j<2 ? 5 : -5;
        p[i*3]=shade(rgb,light) | (i==0 ? 0x34000000u : 0);
        p[i*3+1]=xy(v[j].x,v[j].y);
        p[i*3+2]=(material*16+u[j]) | (t[j]<<8) | (i==1 ? TPAGE_15BPP<<16 : 0);
    }
}

int hoof_ps1_gpu_quad(HoofPs1Gpu *g,const HoofPs1Vertex *v,uint16_t rgb,unsigned material)
{
    static const unsigned a[]={0,1,2}, b[]={0,2,3};
    int l=v[0].x,r=l,t=v[0].y,bottom=t;
    if (material>HOOF_GPU_SIDING) return 0;
    /* Big/foreshortened faces are kept on the original scan converter. */
    for (int i=0;i<4;i++) {
        if (v[i].x < -512 || v[i].x > 511 || v[i].y < -512 || v[i].y > 511) return 0;
        if (v[i].x<l) l=v[i].x;
        if (v[i].x>r) r=v[i].x;
        if (v[i].y<t) t=v[i].y;
        if (v[i].y>bottom) bottom=v[i].y;
    }
    if (r-l<3 || bottom-t<3) return 0;
    if (r<=0 || l>=HOOF_GPU_W || bottom<=HOOF_GPU_TOP || t>=HOOF_GPU_END) return 1;
    if (g->overflow || g->cap-g->used<20) { g->overflow=1; return 1; }
    triangle(g,v,a,rgb,material);
    triangle(g,v,b,rgb,material);
    ++g->quads;
    return 1;
}

void hoof_ps1_gpu_atlas(uint16_t *out)
{
    for (unsigned y=0;y<HOOF_GPU_ATLAS_H;y++) {
        for (unsigned x=0;x<HOOF_GPU_ATLAS_W;x++) {
            unsigned u=x&15u, n=(u*13+y*19+u*y*7)&3u, c;
            switch (x>>4) {
            case HOOF_GPU_STONE: {
                unsigned seam=(u+((y&8u)?4:0))&7u;
                c=(y&7u)==7 || seam==7 ? 23 : !(y&7u) || !seam ? 31 : 27+n;
                break;
            }
            case HOOF_GPU_WOOD: c=(y&3u)==3 ? 22 : 28+((y+u/5)&3u); break;
            case HOOF_GPU_GRASS: c=27+n; break;
            case HOOF_GPU_ROOF: {
                unsigned joint=(u+((y&4u)?1:0))&1u;
                c=(y&3u)==3 ? 21 : !joint && (y&3u)==2 ? 24 : 28+n;
                break;
            }
            default: c=(y&3u)==3 ? 25 : !(y&3u) ? 31 : 29; break;
            }
            out[y*HOOF_GPU_ATLAS_W+x]=(uint16_t)(c | c<<5 | c<<10);
        }
    }
}
