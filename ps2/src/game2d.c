/* Shared indexed framebuffer. Both games upload their palette once, then
 * send changed rows of 8-bit indices to a resident nearest-filtered GS
 * texture. Held presentation fields reuse it without scanning game memory. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <gsKit.h>
#include <dmaKit.h>
#ifdef _EE
#include <kernel.h>
#endif
#include "game2d.h"
#include "indexed_blit.h"
#include "indexed_present.h"
#include "doomo/doomo.h"
#include "doomo/font.h"
#include "doomo/palette.h"
#ifdef HOOF_GS_FIELD
#include "hoof3d/h3_hook.h"
void ps2_h3_draw(GSGLOBAL *gs, int new_frame);
#endif
#if defined(PS2_TOWN_GS) && !defined(DOOMO_HOOF_SLICE)
#define TOWN_GS 1
#include "town3d/t3_hook.h"
void ps2_town_draw(GSGLOBAL *gs, int new_frame, unsigned hud_tbp, unsigned hud_tbw, unsigned keyed_cbp);
static u32 keyed_clut[256] __attribute__((aligned(64)));
static u32 keyed_clut_vram;
#endif

enum { W=PS2_GAME_W, H=PS2_GAME_H };
uint8_t ps2_indexed_fb[W*H] __attribute__((aligned(64)));
#define fb ps2_indexed_fb
static uint8_t previous[W*H] __attribute__((aligned(64)));
static u32 clut[256] __attribute__((aligned(64)));
static int resident;
static GSTEXTURE picture;
static int picture_left, picture_top, picture_right, picture_bottom;
static uint32_t frame_ticks;
static uint32_t gs_upload_count;
static uint8_t drawing;
#ifdef HOOF_PS2_NATIVE
#include "hoof_gs.inc"
void ps2_hoof_native_endpoint_begin(void) { hoof_gs_reset(); }
void ps2_hoof_native_endpoint_end(void) { hoof_gs_finish(); }
void ps2_hoof_index_span(int x,int y,int n) { hoof_gs_mark(x,y,n); }
#else
#define hoof_gs_mark(x,y,n) ((void)0)
#endif

int plat_screen_w(void){return W;}
int plat_screen_h(void){return H;}
void plat_begin_frame(void){
    drawing=1;
#ifdef HOOF_PS2_NATIVE
    hoof_gs_reset();
#endif
}
void plat_end_frame(void){
#ifdef HOOF_PS2_NATIVE
    hoof_gs_finish();
#endif
    drawing=0; frame_ticks++;
}
void plat_clear(uint8_t c){
    memset(fb,c,sizeof fb);
#ifdef HOOF_PS2_NATIVE
    hoof_gs_reset();
#endif
}
static void pix(int x,int y,uint8_t c)
{
    if((unsigned)x<(unsigned)W && (unsigned)y<(unsigned)H) {
        fb[y*W+x]=c;
        hoof_gs_mark(x,y,1);
    }
}
void plat_rect(int x,int y,int w,int h,uint8_t c)
{
    int row;
    if(x<0){w+=x;x=0;}
    if(y<0){h+=y;y=0;}
    if(w>W-x) w=W-x;
    if(h>H-y) h=H-y;
    if(w<=0 || h<=0) return;
    for(row=0;row<h;row++){
        memset(fb+(y+row)*W+x,c,(size_t)w);
        hoof_gs_mark(x,y+row,w);
    }
}
void plat_line(int x0,int y0,int x1,int y1,uint8_t c)
{
    int dx=x1>=x0?x1-x0:x0-x1;
    int dy=y1>=y0?y1-y0:y0-y1;
    int sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx-dy;
    int i;
    for(i=0;i<8192;i++){
        int twice;
        pix(x0,y0,c);
        if(x0==x1 && y0==y1)break;
        twice=err*2;
        if(twice>-dy){err-=dy;x0+=sx;}
        if(twice<dx){err+=dx;y0+=sy;}
    }
}
void plat_shade_rect(int x,int y,int w,int h,int level)
{
    int row,col;
    const uint8_t *map;
    if(level<0)level=0;
    if(level>=DOOMO_LIGHT_LEVELS)level=DOOMO_LIGHT_LEVELS-1;
    map=doomo_colormap[level];
#ifdef TOWN_GS
    /* Index 0 (the GS town showing through) stays 0; the GS darkens the
     * town under the same rectangle. */
    ps2_town_note_shade(x,y,w,h,level);
#endif
    if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
    if(w>W-x)w=W-x;
    if(h>H-y)h=H-y;
    if(w<=0||h<=0)return;
    for(row=0;row<h;row++){
        uint8_t *p=fb+(y+row)*W+x;
        for(col=0;col<w;col++)p[col]=map[p[col]];
        hoof_gs_mark(x,y+row,w);
    }
}
/* The HUD repeats every field. Cache just the ink offsets of each
 * 5x8 mask once per process. The framebuffer pitch is fixed per game. */
typedef struct {
    uint16_t offset[5*8];
    uint8_t count, ready;
} GlyphInk;
static GlyphInk glyph_ink[FONT_LAST-FONT_FIRST+1];

void plat_text(int x,int y,const char *s,uint8_t c)
{
    int bx=x;
    if(!s)return;
    while(*s){
        unsigned ch=(unsigned char)*s++;
        int col,row;
        if(ch=='\n'){x=bx;y+=FONT_LINE;continue;}
        if(ch<FONT_FIRST||ch>FONT_LAST)ch='?';
        /* Match padmap.c for both UI keycaps and single-ink captions.
         * Ordinary A and B are still letters, including in translated text. */
        static const uint8_t cross[5]={34,20,8,20,34};
        static const uint8_t circle[5]={28,34,34,34,28};
        const uint8_t *glyph=ch==ICON_BTN_A ? cross : ch==ICON_BTN_B ? circle : doomo_font[ch-FONT_FIRST];
        if ((unsigned)x<=W-5 && (unsigned)y<=H-8) {
            GlyphInk *ink=&glyph_ink[ch-FONT_FIRST];
            if (!ink->ready) {
                for(row=0;row<8;row++)for(col=0;col<5;col++)
                    if(glyph[col]&(1u<<row))ink->offset[ink->count++]=(uint16_t)(row*W+col);
                ink->ready=1;
            }
            uint8_t *dst=fb+y*W+x;
            for(int k=0;k<ink->count;++k){
                unsigned off=ink->offset[k];
                dst[off]=c;
                hoof_gs_mark(x+(int)(off%W),y+(int)(off/W),1);
            }
        } else if (x>-5 && y>-8 && x<W && y<H) {
            for(col=0;col<5;col++){
                uint8_t bits=glyph[col];
                for(row=0;row<8;row++)if(bits&(1u<<row))pix(x+col,y+row,c);
            }
        }
        x+=FONT_ADVANCE;
    }
}
/* Clip in source space once per pass. A negative origin can leave
 * part of the first scaled texel on screen. Keep that texel and trim
 * its destination rectangle. Shadow and foreground have distinct clips. */
static void blit_pass(int x,int y,const DoomoImage *img,int scale,int flags,
                      uint8_t color,const uint8_t *shade)
{
    if(x>=W || y>=H || x<=-img->w*scale || y<=-img->h*scale)return;
    int left=x<0 ? -x/scale : 0;
    int top=y<0 ? -y/scale : 0;
    int right=x+img->w*scale>W ? (W-x+scale-1)/scale : img->w;
    int bottom=y+img->h*scale>H ? (H-y+scale-1)/scale : img->h;
    int step=(flags&IMG_FLIPX) ? -1 : 1;
    int start=step<0 ? img->w-1-left : left;
    for(int iy=top;iy<bottom;iy++){
        const uint8_t *row=img->pix+(size_t)iy*img->w;
        int y0=y+iy*scale, y1=y0+scale;
        if(y0<0)y0=0;
        if(y1>H)y1=H;
        int sx=start, dx=x+left*scale;
        for(int ix=left;ix<right;ix++,sx+=step,dx+=scale){
            uint8_t c=row[sx];
            if(!c)continue;
            int x0=dx<0 ? 0 : dx;
            int x1=dx+scale>W ? W : dx+scale;
            if(flags&IMG_SILHOUETTE)c=color;
            for(int dy=y0;dy<y1;dy++){
                uint8_t *dst=fb+dy*W+x0;
                hoof_gs_mark(x0,dy,x1-x0);
                if(shade){
                    for(int j=0;j<x1-x0;j++)dst[j]=shade[dst[j]];
                }else{
                    dst[0]=c;
                    if(x1-x0>=2)dst[1]=c;
                    if(x1-x0>=3)dst[2]=c;
                    if(x1-x0==4)dst[3]=c;
                }
            }
        }
    }
}

void plat_image(int x,int y,const DoomoImage *img,int scale,int flags,uint8_t color)
{
    if(!img||!img->pix||!img->w||!img->h||x>=W||y>=H)return;
    if(scale<1)scale=1;
    if(scale>4)scale=4;
    if(flags&IMG_SHADOW)
        blit_pass(x+scale,y+scale,img,scale,flags,color,doomo_colormap[5]);
    if(scale==1 &&
#ifdef HOOF_PS2_NATIVE
       !gs_mask &&
#endif
       ps2_blit_visible_1x(fb,W,H,x,y,img->pix,img->w,img->h,
                                       (flags&IMG_FLIPX)!=0,(flags&IMG_SILHOUETTE)!=0,color))
        return;
    blit_pass(x,y,img,scale,flags,color,NULL);
}
void plat_checker(int x,int y,int w,int h,uint8_t c)
{
    int i,j;
    if(w<=0||h<=0)return;
    for(j=0;j<h;j++)for(i=0;i<w;i++)if(((x+i+y+j)&1)==0)pix(x+i,y+j,c);
}

/* The sampler and the transfer share the GS pitch. For indexed storage
 * TBW is rounded to an even number of 64-texel units (a full GS page).
 * The picture uses the largest whole-number scale that fits the frame,
 * so nearest sampling gives every texel the same number of GS pixels. */
static void fit_picture(GSGLOBAL *gs)
{
    Ps2Fit fit = ps2_integer_fit(gs->Width, gs->Height, W, H);
    picture_left = fit.left;
    picture_right = fit.left + fit.width;
    picture_top = fit.top;
    picture_bottom = fit.top + fit.height;
}
#ifdef HOOF_PS2_NATIVE_TEST
void ps2_hoof_test_fit(GSGLOBAL *gs) { fit_picture(gs); }
#endif
int ps2_game2d_init(GSGLOBAL *gs)
{
    unsigned i;
    fit_picture(gs);
    memset(&picture,0,sizeof picture);
    gs_upload_count=0;
    resident=0;
    picture.Width=W;picture.Height=H;
    picture.PSM=GS_PSM_T8;
    picture.Filter=GS_FILTER_NEAREST;
    picture.Mem=(u32 *)(void *)fb;
    picture.Clut=clut;
    picture.ClutPSM=GS_PSM_CT32;
    picture.ClutStorageMode=GS_CLUT_STORAGE_CSM1;
    gsKit_setup_tbw(&picture);
    picture.Vram=gsKit_vram_alloc(gs,gsKit_texture_size(W,H,picture.PSM),
                                  GSKIT_ALLOC_USERBUFFER);
    if(picture.Vram==GSKIT_ALLOC_ERROR)return 0;
    picture.VramClut=gsKit_vram_alloc(gs,gsKit_texture_size(16,16,picture.ClutPSM),
                                      GSKIT_ALLOC_USERBUFFER);
    if(picture.VramClut==GSKIT_ALLOC_ERROR)return 0;
    for(i=0;i<256;i++)clut[ps2_csm1_slot(i)]=ps2_clut_rgba(doomo_palette[i]);
    gsKit_texture_send(clut,16,16,picture.VramClut,picture.ClutPSM,1,GS_CLUT_PALLETE);
#ifdef TOWN_GS
    /* The same palette with index 0 clear: the HUD over the GS town. */
    keyed_clut_vram=gsKit_vram_alloc(gs,gsKit_texture_size(16,16,picture.ClutPSM),GSKIT_ALLOC_USERBUFFER);
    if(keyed_clut_vram==GSKIT_ALLOC_ERROR)return 0;
    for(i=0;i<256;i++)keyed_clut[i]=clut[i];
    keyed_clut[ps2_csm1_slot(0)]&=0x00ffffffu;
    gsKit_texture_send(keyed_clut,16,16,keyed_clut_vram,picture.ClutPSM,1,GS_CLUT_PALLETE);
#endif
    gsKit_set_clamp(gs,GS_CMODE_CLAMP);
    return 1;
}
/* A T8 row is a whole number of quadwords in both builds. Even the
 * larger full picture fits in one GIF IMAGE tag. Keep the texture base
 * fixed and use TRXPOS for the first row, including mid-page starts.
 * dmaKit syncs the chain itself; sync the referenced pixels separately. */
static void send_indexed_rows(Ps2TextureRows rows)
{
    _Static_assert(W % 16 == 0 && W * H / 16 <= GS_GIF_BLOCKSIZE,
                   "indexed surface must fit one aligned IMAGE block");
    static u64 chain[12][2] __attribute__((aligned(64)));
    uint8_t *src = fb + rows.first_row * W;
    unsigned qwc = rows.rows * W / 16;

    chain[0][0] = DMA_TAG(5,0,DMA_CNT,0,0,0);
    chain[1][0] = GIF_TAG(4,0,0,0,GSKIT_GIF_FLG_PACKED,1);
    chain[1][1] = GIF_AD;
    chain[2][0] = GS_SETREG_BITBLTBUF(0,0,0,picture.Vram/256,picture.TBW,GS_PSM_T8);
    chain[2][1] = GS_BITBLTBUF;
    chain[3][0] = GS_SETREG_TRXPOS(0,0,0,rows.first_row,0);
    chain[3][1] = GS_TRXPOS;
    chain[4][0] = GS_SETREG_TRXREG(W,rows.rows);
    chain[4][1] = GS_TRXREG;
    chain[5][0] = GS_SETREG_TRXDIR(0);
    chain[5][1] = GS_TRXDIR;
    chain[6][0] = DMA_TAG(1,0,DMA_CNT,0,0,0);
    chain[7][0] = GIF_TAG(qwc,0,0,0,GSKIT_GIF_FLG_IMAGE,0);
    chain[8][0] = DMA_TAG(qwc,0,DMA_REF,0,(u32)(uintptr_t)src,0);
    chain[9][0] = DMA_TAG(2,0,DMA_END,0,0,0);
    chain[10][0] = GIF_TAG(1,1,0,0,GSKIT_GIF_FLG_PACKED,1);
    chain[10][1] = GIF_AD;
    chain[11][1] = GS_TEXFLUSH;

    dmaKit_wait_fast();
    SyncDCache(src, src + rows.rows * W);
    dmaKit_send_chain(DMA_CHANNEL_GIF, chain, 12);
    dmaKit_wait_fast();
}

void ps2_game2d_present(GSGLOBAL *gs, int upload_frame)
{
    u64 tint=GS_SETREG_RGBAQ(0x80,0x80,0x80,0x80,0);
    if(upload_frame){
        Ps2TextureRows changed=ps2_indexed_changed_rows(fb,previous,W,H,doomo_palette,resident);
        if(changed.rows){
            send_indexed_rows(changed);
            resident=1;
            gs_upload_count++;
        }
    }
#ifdef HOOF_GS_FIELD
    /* A field frame: the GS draws the 3D field across the full width and
     * the two HUD bars of the indexed frame sit over full-width ink at
     * 2x, the top bar at y=16 and the bottom bar ending 16 lines above the
     * frame edge (H3_VIEW_TOP / H3_VIEW_BOTTOM in hoof3d/h3_gif.h). */
    static int field_mode;
    if (upload_frame) { field_mode = h3_view_pending; h3_view_pending = 0; }
    if (field_mode) {
        ps2_h3_draw(gs, upload_frame);
        uint16_t ink = doomo_palette[fb[0]];
        u64 strip = GS_SETREG_RGBAQ((ink & 31u) << 3, ((ink >> 5) & 31u) << 3, ((ink >> 10) & 31u) << 3, 0x80, 0);
        gsKit_prim_sprite(gs, 0.0f, 0.0f, (float)gs->Width, (float)H3_VIEW_TOP, 0, strip);
        gsKit_prim_sprite(gs, 0.0f, (float)H3_VIEW_BOTTOM, (float)gs->Width, (float)gs->Height, 0, strip);
        float left = (float)(gs->Width - 2 * W) / 2.0f;
        gsKit_prim_sprite_texture(gs, &picture, left, 16.0f, 0.0f, 0.0f, left + 2 * W, (float)H3_VIEW_TOP,
                                  (float)W, 15.0f, 1, tint);
        gsKit_prim_sprite_texture(gs, &picture, left, (float)H3_VIEW_BOTTOM, 0.0f, 124.0f, left + 2 * W,
                                  (float)H3_VIEW_BOTTOM + 72.0f, (float)W, (float)H, 1, tint);
        return;
    }
#endif
#ifdef TOWN_GS
    /* A town frame: the GS draws the town at 2x and the indexed HUD is
     * composited over it with index 0 clear (town3d/t3_ps2.c). */
    static int town_mode;
    if (upload_frame) { town_mode = ps2_town_pending; ps2_town_pending = 0; }
    if (town_mode) {
        ps2_town_draw(gs, upload_frame, picture.Vram / 256, picture.TBW, keyed_clut_vram / 256);
        return;
    }
#endif
    /* Both GS back buffers need a matte outside the fitted game surface:
     * full-width bands above and below, then the two sides between them. */
    const u64 matte = GS_SETREG_RGBAQ(12,9,20,0x80,0);
    const float fw = (float)gs->Width, fh = (float)gs->Height;
    const float l = (float)picture_left, r = (float)picture_right;
    const float t = (float)picture_top, b = (float)picture_bottom;
    if (picture_top > 0) {
        gsKit_prim_sprite(gs,0.0f,0.0f,fw,t,0,matte);
        gsKit_prim_sprite(gs,0.0f,b,fw,fh,0,matte);
    }
    if (picture_left > 0) {
        gsKit_prim_sprite(gs,0.0f,t,l,b,0,matte);
        gsKit_prim_sprite(gs,r,t,fw,b,0,matte);
    }
    gsKit_prim_sprite_texture(gs,&picture,l,t,0.0f,0.0f,r,b,(float)W,(float)H,1,tint);
#ifdef HOOF_PS2_NATIVE
    hoof_gs_draw(gs,l,t,(r-l)/W,(b-t)/H,tint);
#endif
}

/* Sparse emulator diagnostics: a framebuffer checksum plus the true
 * upload count distinguishes a progressing simulation from a static or
 * frozen rendering loop without a second 320x240 buffer. This is never
 * used to suppress uploads (exact comparisons do that). */
void ps2_game2d_probe(uint32_t *ticks,uint32_t *uploads,uint32_t *frame_hash)
{
    if(ticks)*ticks=frame_ticks;
    if(uploads)*uploads=gs_upload_count;
    if(frame_hash){
        uint32_t h=2166136261u;
        unsigned i;
        for(i=0;i<W*H;i++){
            h^=(uint32_t)fb[i];
            h*=16777619u;
        }
        *frame_hash=h;
    }
}

/* Real map/first-person geometry is rendered in ref_overworld.c and
 * ref_view3d.c, using the same pixel buffer. */
/* Real SPU2 plat_tone/plat_sample are supplied by audio.c. */
/* PS2-2: save transport is implemented in memcard.c. */
uint32_t plat_entropy(void){return 0xCE11A17u;}
uint32_t plat_ticks(void){return frame_ticks;}
void plat_log(const char *s){if(s)printf("[PS2 core] %s\n",s);}
const char *plat_name(void){return "PS2";}

#ifdef DOOMO_HOOF_SLICE
#include <stdarg.h>
#include "../../sequel/slice/hoof_platform.h"

uint32_t hoof_platform_ticks(void) { return plat_ticks(); }
void hoof_platform_log(const char *message) { plat_log(message); }
void hoof_platform_logf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    putchar('\n');
}
#endif
