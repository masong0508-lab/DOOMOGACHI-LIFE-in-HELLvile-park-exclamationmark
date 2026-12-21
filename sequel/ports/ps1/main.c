/* The study draws in its 240x160 logical viewport. Upload the committed
 * CPU frame into the other VRAM page before exposing it to the display. */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <psxapi.h>
#include <psxgpu.h>
#include "doomo/font.h"
#include "doomo/palette.h"
#include "doomo/input.h"
#include "doomo/ui.h"
#include "../../slice/hoof_platform.h"
#include "../../slice/game.h"
#include "../../slice/park_camera.h"
#ifdef HOOF_PS1_GPU_FIELD
#include "field3d/p3.h"
#endif
#ifdef HOOF_PS1_TOUR
#include "../../slice/park_view.h"
#include "../../slice/slice.h"
#include "doomo/sprites.h"
#include "doomo/doomo.h"
#endif
#ifdef HOOF_PS1_FIELD_NATIVE
#include "field_gpu.h"
#endif

enum { W = 240, H = 160 };
/* The PS1 can copy or fill two RGB555 pixels per aligned RAM word. */
typedef uint32_t Pair __attribute__((may_alias));
static uint16_t frame[H][W] __attribute__((aligned(4)));
/* Read by the optional emulator observer. Retail input and timing stay on BIOS PAD. */
volatile uint32_t g_hoof_pad_sample;
#ifdef HOOF_PS1_FIELD_NATIVE
/* One list in flight: DrawSync completes before presentation or reuse.
 * Overruns are discarded and the same game state is drawn in software. */
enum { FIELD_GPU_WORDS=10240 };
static uint32_t field_words[FIELD_GPU_WORDS] __attribute__((aligned(4)));
static HoofPs1Gpu field_gpu;
static int field_capture, field_disable;
void hoof_ps1_field_begin(void)
{
    if (!field_disable) {
        hoof_ps1_gpu_begin(&field_gpu,field_words,FIELD_GPU_WORDS);
        field_capture=1;
    }
}
void hoof_ps1_field_end(void) { field_capture=0; }
int hoof_ps1_field_quad(const HoofPs1Vertex *v,uint8_t color,unsigned material)
{
    return field_capture && hoof_ps1_gpu_quad(&field_gpu,v,doomo_palette[color],material);
}

/* A blended span is a single native RGB555 tile. Emitting one command
 * per checker pixel can exhaust the list even on an ordinary wall. */
int hoof_ps1_field_blend(int x, int y, int w, int h, uint8_t a, uint8_t b)
{
    if (!field_capture) return 0;
    unsigned ca=doomo_palette[a], cb=doomo_palette[b];
    unsigned rgb=(ca & cb) + (((ca ^ cb) & 0x7bdeu) >> 1);
    hoof_ps1_gpu_rect(&field_gpu,x,y,w,h,(uint16_t)rgb);
    return 1;
}

static void field_upload_atlas(void)
{
    uint16_t atlas[HOOF_GPU_ATLAS_W*HOOF_GPU_ATLAS_H] __attribute__((aligned(4)));
    RECT dst={HOOF_GPU_ATLAS_X,0,HOOF_GPU_ATLAS_W,HOOF_GPU_ATLAS_H};
    hoof_ps1_gpu_atlas(atlas);
    LoadImage(&dst,(const uint32_t *)atlas);
    DrawSync(0);
}

static void field_present(int page_y)
{
    if (!field_gpu.used || field_gpu.overflow) return;
    DRAWENV draw;
    SetDefDrawEnv(&draw,40,page_y+HOOF_GPU_TOP,W,HOOF_GPU_END-HOOF_GPU_TOP);
    /* PSn00bSDK adds ofs to the clip origin. Keep the field scissor at
     * logical TOP but restore the actual frame origin for draw coordinates. */
    draw.ofs[1]=-HOOF_GPU_TOP;
    draw.dtd=0;
    draw.isbg=0;
    PutDrawEnv(&draw);
    DrawOTag(field_words);
    DrawSync(0);
}
#endif
volatile uint32_t g_loop_frames;
void pad_init(void);
void audio_hw_init(void);
uint32_t pad_read(void);
int pad_analog(int *lx, int *ly, int *rx, int *ry);

uint32_t hoof_platform_ticks(void) { return g_loop_frames; }
int plat_draw_skipped(void) { return 0; }
int plat_screen_w(void) { return W; }
int plat_screen_h(void) { return H; }
void hoof_platform_log(const char *s) { printf("%s\n",s); }
void hoof_platform_logf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap,fmt);
    char buffer[256];
    doomo_vsnprintf(buffer,sizeof(buffer),fmt,ap);
    va_end(ap);
    printf("%s\n",buffer);
}

/* The existing PS1 pad reports connection and analogue mode through dbg. */
void dbg(const char *fmt,...)
{
    char buffer[128];
    va_list ap;
    va_start(ap,fmt);
    doomo_vsnprintf(buffer,sizeof(buffer),fmt,ap);
    va_end(ap);
    printf("%s",buffer);
}

void plat_rect(int x,int y,int w,int h,uint8_t color)
{
#ifdef HOOF_PS1_FIELD_NATIVE
    if (field_capture) { hoof_ps1_gpu_rect(&field_gpu,x,y,w,h,doomo_palette[color]); return; }
#endif
    int left=DOOMO_MAX(x,0), right=DOOMO_MIN(x+w,W);
    int top=DOOMO_MAX(y,0), bottom=DOOMO_MIN(y+h,H);
    if (left>=right) return;
    uint16_t rgb=doomo_palette[color];
    Pair pair = rgb | ((Pair)rgb << 16);
    /* The same words on every row: an odd first pixel, whole pairs (four
     * a turn, then the rest) and an odd last pixel. Spans are most of a
     * field frame, so the row's shape is worked out once. */
    int head = left & 1;
    int pairs = (right - left - head) >> 1;
    int tail = (right - left - head) & 1;
    for (int row = top; row < bottom; row++) {
        uint16_t *p = frame[row] + left;
        if (head) *p++ = rgb;
        Pair *q = (Pair *)p;
        int n = pairs;
        for (; n >= 4; n -= 4, q += 4) { q[0] = pair; q[1] = pair; q[2] = pair; q[3] = pair; }
        for (; n; n--) *q++ = pair;
        if (tail) *(uint16_t *)q = rgb;
    }
}

void plat_clear(uint8_t color) { plat_rect(0,0,W,H,color); }

#ifndef HOOF_PS1_FIELD_NATIVE
/* park_view.c's ridge strips: eight 64x27 images, each converted to
 * RGB555 once (a new uid on every rebake) and copied a pixel pair at a
 * time; an image with a transparent pixel or another size takes plat_image. */
typedef struct { uint32_t uid; int w, h, opaque; uint16_t rgb[64 * 32]; } Ridge;
static Ridge ridges[8];

void hoof_ps1_ridge(int x, int y, const DoomoImage *im)
{
    if (!im || !im->pix || !im->uid || im->w > 64 || im->h > 32) { plat_image(x,y,im,1,0,0); return; }
    Ridge *r = &ridges[im->uid & 7];
    if (r->uid != im->uid) {
        r->uid = im->uid; r->w = im->w; r->h = im->h; r->opaque = 1;
        for (int i = 0; i < im->w * im->h; i++) {
            if (!im->pix[i]) r->opaque = 0;
            r->rgb[i] = doomo_palette[im->pix[i]];
        }
    }
    if (!r->opaque) { plat_image(x,y,im,1,0,0); return; }
    int left = DOOMO_MAX(0, -x), right = DOOMO_MIN(im->w, W - x);
    int top = DOOMO_MAX(0, -y), bottom = DOOMO_MIN(im->h, H - y);
    if (left >= right) return;
    for (int row = top; row < bottom; row++) {
        const uint16_t *src = r->rgb + row * im->w + left;
        uint16_t *dst = frame[y + row] + (x + left);
        int n = right - left;
        if (!(((unsigned long)src | (unsigned long)dst) & 2)) {
            const Pair *ps = (const Pair *)src;
            Pair *pd = (Pair *)dst;
            for (; n >= 2; n -= 2) *pd++ = *ps++;
            if (n) *(uint16_t *)pd = *(const uint16_t *)ps;
        } else {
            for (int i = 0; i < n; i++) dst[i] = src[i];
        }
    }
}

/* park_view.c's lawn row: plat_rect(0,y,W,1,a) then, when b differs,
 * plat_checker(y&1,y,W-(y&1),1,b), as one word per pixel pair (b sits on
 * the pixels whose x has y's parity). */
void hoof_ps1_dither_row(int y,uint8_t a,uint8_t b)
{
    if ((unsigned)y>=H) return;
    Pair ca=doomo_palette[a], cb=doomo_palette[b];
    Pair word=(y&1) ? ca | cb<<16 : cb | ca<<16;
    Pair *q=(Pair *)frame[y];
    for (int n=W/2; n; n-=4, q+=4) { q[0]=word; q[1]=word; q[2]=word; q[3]=word; }
}
#endif

void plat_checker(int x,int y,int w,int h,uint8_t color)
{
#ifdef HOOF_PS1_FIELD_NATIVE
    if (field_capture) { hoof_ps1_gpu_blend(&field_gpu,x,y,w,h,doomo_palette[color]); return; }
#endif
    /* Every other pixel, the rect-relative phase as before ((x+y) of the
     * rect's own corner is even), clipped once per rect: the lawn and the
     * near/far blend band draw a checker row per field row, and a clipped
     * plat_rect per pixel cost thousands of calls a frame. */
    int left=DOOMO_MAX(x,0), right=DOOMO_MIN(x+w,W);
    int top=DOOMO_MAX(y,0), bottom=DOOMO_MIN(y+h,H);
    if (left>=right) return;
    uint16_t rgb=doomo_palette[color];
    for (int py=top;py<bottom;py++) {
        int c=left-x;
        if ((c^(py-y))&1) c++;
        uint16_t *p=frame[py];
        for (int px=x+c;px<right;px+=2) p[px]=rgb;
    }
}

void plat_text(int x,int y,const char *s,uint8_t color)
{
    for (;*s;s++,x+=FONT_ADVANCE) {
        unsigned c=(unsigned char)*s;
        if (c<FONT_FIRST || c>FONT_LAST) continue;
        for (int col=0;col<5;col++) {
            unsigned bits=doomo_font[c-FONT_FIRST][col];
            for (int row=0;bits;row++,bits>>=1)
                if ((bits&1) && (unsigned)(x+col)<W && (unsigned)(y+row)<H) {
#ifdef HOOF_PS1_FIELD_NATIVE
                    if (field_capture) hoof_ps1_gpu_rect(&field_gpu,x+col,y+row,1,1,doomo_palette[color]);
                    else
#endif
                    frame[y+row][x+col]=doomo_palette[color];
                }
        }
    }
}

/* Most overview cells are complete opaque 16x16 tiles. Reuse the RGB555
 * conversion across draws. Shared image UIDs change when pixels change. */
typedef struct {
    uint32_t uid;
    int opaque;
    uint16_t rgb[16][16];
} Tile;
static Tile tiles[32];

static int blit_tile(int x, int y, const DoomoImage *im)
{
    if (im->w != 16 || im->h != 16 || !im->uid || (x & 1) ||
        x < 0 || x > W - 16 || y < 0 || y > H - 16) return 0;
    Tile *t = &tiles[im->uid % 32];
    if (t->uid != im->uid) {
        t->uid = im->uid;
        t->opaque = 1;
        for (int row = 0; row < 16; row++) {
            for (int col = 0; col < 16; col++) {
                uint8_t color = im->pix[row * 16 + col];
                if (!color) t->opaque = 0;
                t->rgb[row][col] = doomo_palette[color];
            }
        }
    }
    if (!t->opaque) return 0;
    for (int row = 0; row < 16; row++) {
        Pair *dst = (Pair *)&frame[y + row][x];
        const Pair *src = (const Pair *)t->rgb[row];
        for (int i = 0; i < 8; i++) dst[i] = src[i];
    }
    return 1;
}

void plat_image(int x,int y,const DoomoImage *image,int scale,int flags,uint8_t light)
{
    (void)light;
    if (!image || !image->pix || scale<1) return;
#ifdef HOOF_PS1_FIELD_NATIVE
    if (field_capture) {
        for (int row=0;row<image->h;row++) {
            int py=y+row*scale;
            if (py+scale<=HOOF_GPU_TOP || py>=HOOF_GPU_END) continue;
            const uint8_t *src=image->pix+row*image->w;
            for (int col=0,end;col<image->w;col=end) {
                uint8_t color=src[(flags&IMG_FLIPX) ? image->w-1-col : col];
                for (end=col+1;end<image->w;end++)
                    if (src[(flags&IMG_FLIPX) ? image->w-1-end : end]!=color) break;
                if (color) hoof_ps1_gpu_rect(&field_gpu,x+col*scale,py,(end-col)*scale,scale,
                                             doomo_palette[color]);
            }
        }
        return;
    }
#endif
    if (scale == 1 && !(flags & IMG_FLIPX)) {
        if (blit_tile(x, y, image)) return;
        int left = DOOMO_MAX(0, -x), right = DOOMO_MIN(image->w, W - x);
        int top = DOOMO_MAX(0, -y), bottom = DOOMO_MIN(image->h, H - y);
        if (left >= right) return;
        for (int row = top; row < bottom; row++) {
            const uint8_t *src = image->pix + row * image->w + left;
            uint16_t *dst = frame[y + row] + (x + left);
            for (int i = 0; i < right - left; i++) {
                uint8_t color = src[i];
                if (color) dst[i] = doomo_palette[color];
            }
        }
        return;
    }
    for (int row=0;row<image->h;row++) {
        int py=y+row*scale;
        if (py+scale<=0 || py>=H) continue;
        for (int col=0;col<image->w;col++) {
            int px=x+col*scale;
            int sx=(flags & IMG_FLIPX) ? image->w-1-col : col;
            uint8_t color=image->pix[row*image->w+sx];
            if (!color || px+scale<=0 || px>=W) continue;
            if (scale==1) frame[py][px]=doomo_palette[color];
            else plat_rect(px,py,scale,scale,color);
        }
    }
}

#ifdef HOOF_PS1_TOUR
/* A test build: hold each named field view for TOUR_FRAMES frames with a
 * fixed HUD so the emulator harness can capture and time it. The views
 * and HUD match ps2/tests/hoof3d_preview.c. */
enum { TOUR_FRAMES = 150 };
typedef struct { const char *name; int x, y, dusk, mode; } TourView;
static const TourView tour[] = {
    {"home", 224, 905, 0, FREE_WALK}, {"avenue", 470, 880, 0, FREE_WALK},
    {"bandstand", 768, 930, 0, FREE_WALK}, {"market", 640, 790, 0, FREE_WALK},
    {"lab", 1240, 905, 0, FREE_WALK}, {"basin", 1120, 470, 0, FREE_WALK},
    {"pond", 168, 404, 0, FREE_WALK}, {"dusk", 640, 900, 1, FREE_WALK},
    {"slalom", 1120, 920, 0, SLALOM}, {"fireflies", 610, 292, 1, FIREFLIES},
    {"starfall", 1120, 510, 0, STARFALL},
};
static void tour_frame(uint32_t frame_no)
{
    static ParkPlay game;
    unsigned n = (frame_no / TOUR_FRAMES) % (sizeof tour / sizeof tour[0]);
    const TourView *v = &tour[n];
    if (frame_no % TOUR_FRAMES == 0) printf("Hoof tour: %s\n", v->name);
    const DoomoImage *body = &doomo_art_frames[173];
    memset(&game, 0, sizeof game);
    game.mode = v->mode; game.dash = 1; game.dx = 8; game.ticks = frame_no;
    if (v->mode != FREE_WALK) for (int i = 0; i < 4; ++i) {
        int type = v->mode == SLALOM ? GATE : v->mode == FIREFLIES ? FLY : STAR;
        int h = v->mode == SLALOM ? 16 : v->mode == FIREFLIES ? 14 + 31*(i&1) : 80 - 15*i;
        game.targets[i] = (ParkTarget){v->x - 99 + 66*i, v->y - 85 - 60*i, h, type + (i&1), 1};
    }
    const ParkPlay *play = v->mode == FREE_WALK ? NULL : &game;
    unsigned stage = v->dusk && v->mode == FREE_WALK ? HOOF_CALL_EN_ROUTE : 0;
    hoof_park_phase(8);
    hoof_park_view(v->x, v->y, body, 0, 0, stage, 0, 0, v->x < 400 && v->y > 800 ? body : NULL, play, 0);
    plat_rect(0, 0, 240, 15, PAL_BLACK);
    plat_text(6, 4, v->name, PAL_RAMP(RAMP_MINT, 6));
    plat_text(122, 4, "Riley", PAL_UI_CREAM);
    plat_rect(0, 124, 240, 36, PAL_BLACK);
    plat_rect(0, 124, 240, 1, PAL_RAMP(RAMP_MINT, 6));
    plat_text(5, 129, "NEXT", PAL_RAMP(RAMP_CANDY, 7));
    plat_text(35, 129, "Walk the park", PAL_UI_CREAM);
}
#endif

int main(void)
{
    DISPENV display[2];
    unsigned page=0;
    pad_init();
    InitCARD(1);
    StartPAD();
    StartCARD();
    ResetGraph(0);
    SetVideoMode(MODE_NTSC);
    /* Both display pages start as the matte border (RGB 12,9,20, as on
     * PS2); each frame then replaces only its 240x160 centre. The picture
     * stays 1:1: a 2x mode in 640x480 would cover the same screen area. */
    DRAWENV border;
    SetDefDrawEnv(&border,0,0,320,480);
    border.isbg=1;
    setRGB0(&border,12,9,20);
    PutDrawEnv(&border);
    DrawSync(0);
#ifdef HOOF_PS1_FIELD_NATIVE
    field_upload_atlas();
#endif
    for (int i=0;i<2;i++) SetDefDispEnv(&display[i],0,240*i,320,240);
    PutDispEnv(&display[0]);
    SetDispMask(1);
    ChangeClearPAD(0);
    _bu_init();
    audio_hw_init();
#ifdef HOOF_PS1_GPU_FIELD
    /* The GPU field draws straight into the page; frames without it get
     * the matte back before their 240x160 picture. */
    DRAWENV field_env[2], matte_env[2];
    for (int i=0;i<2;i++) {
        SetDefDrawEnv(&field_env[i],0,240*i,320,240);
        field_env[i].dtd=1;
        matte_env[i]=field_env[i];
        matte_env[i].isbg=1;
        setRGB0(&matte_env[i],12,9,20);
    }
    int was_field[2]={1,1}, shown_pending=0;
    p3_init();
    printf("Hoof PS1: GPU field ready, %u static polys, %u vertices, %u objects, %u skins%s\n",
           p3_poly_n,p3_vtx_n,p3_obj_n,p3_skin_n,p3_world_full?" (WORLD TABLES FULL)":"");
#endif
#ifdef HOOF_PS1_TOUR
    hoof_park_prepare();
#else
    hoof_game_init();
#endif
    for (;;) {
#ifdef HOOF_PS1_TOUR
        tour_frame(g_loop_frames);
#else
#ifdef HOOF_PS1_FIELD_NATIVE
        hoof_ps1_gpu_begin(&field_gpu,field_words,FIELD_GPU_WORDS);
#endif
        const uint32_t buttons = pad_read();
        g_hoof_pad_sample = buttons;
        {   /* the DualShock's right stick orbits the field camera */
            int lx, ly, rx, ry;
            int analog = pad_analog(&lx, &ly, &rx, &ry);
            hoof_camera_rx = analog ? rx : 0;
            hoof_camera_ry = analog ? ry : 0;
        }
        hoof_game_frame(buttons);
#ifdef HOOF_PS1_FIELD_NATIVE
        if (field_gpu.overflow) {
            field_disable=1;
            hoof_game_draw(0);
            field_disable=0;
        }
#endif
#endif
        page ^= 1;
#ifdef HOOF_PS1_GPU_FIELD
        /* Field frames overlap: the GPU draws this frame's ordering table
         * while the CPU runs the next game frame; the page is shown one
         * frame later, once DrawSync says it is complete. */
        if (p3_view_pending) {
            static P3Stats stats;
            static uint32_t last_report;
            p3_view_pending=0;
            uint32_t *ot=p3_build((int)page,&frame[0][0],&stats);
            DrawSync(0);
            VSync(2);
            if (shown_pending) PutDispEnv(&display[page^1]);
            PutDrawEnv(&field_env[page]);
            DrawOTag(ot);
            shown_pending=1;
            was_field[page]=1;
            if (g_loop_frames-last_report>=60) {
                last_report=g_loop_frames;
                printf("Hoof PS1 field: polys %u objects %u verts %u back %u bytes %u\n",
                       stats.polys,stats.objects,stats.verts,stats.culled_back,stats.bytes);
            }
        } else {
            DrawSync(0);
            if (shown_pending) { PutDispEnv(&display[page^1]); shown_pending=0; }
            if (was_field[page]) { PutDrawEnv(&matte_env[page]); was_field[page]=0; }
            RECT dst={40,40+240*page,W,H};
            LoadImage(&dst,(const uint32_t *)frame);
            DrawSync(0);
            VSync(2);
            PutDispEnv(&display[page]);
        }
#else
        RECT dst={40,40+240*page,W,H};
        LoadImage(&dst,(const uint32_t *)frame);
        DrawSync(0);
#ifdef HOOF_PS1_FIELD_NATIVE
        field_present(40+240*page);
#endif
        VSync(2);
        PutDispEnv(&display[page]);
#endif
        g_loop_frames++;
    }
}
