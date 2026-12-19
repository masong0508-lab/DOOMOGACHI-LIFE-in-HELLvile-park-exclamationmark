/* Run the real PS2 presenter against a recording GS command sink. */
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "game2d.h"
#include "indexed_present.h"
#include <dmaKit.h>
#include "doomo/platform.h"
#include "doomo/palette.h"
#include "doomo/font.h"

const uint16_t doomo_palette[256] = { [11] = 0x221F };
/* Deliberately distinct, hand-checked level-5 entries for the backgrounds
 * below. Other levels remain zero so using the wrong shade cannot pass. */
static const uint8_t test_colormap[DOOMO_LIGHT_LEVELS][256] = {
    [5] = { [1] = 1, [2] = 138, [6] = 161, [8] = 193 }
};
const uint8_t (*doomo_colormap)[256] = test_colormap;

static int failures, checks, uploads, clears, fills, pictures;
static unsigned image_cases, pixel_checks;
static uint16_t uploaded;
static uint32_t palette_ram[256];
static uint8_t index_ram[PS2_GAME_W*PS2_GAME_H];
static int palette_uploads, transfer_y, transfer_rows;
enum { IMAGE_AT=8192, PALETTE_AT=262144 };
static struct { int x0, y0, x1, y1; u64 color; } rects[4], picture;

#define CHECK(p) do { ++checks; if (!(p)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #p); failures++; } } while (0)

u32 gsKit_vram_alloc(GSGLOBAL *gs, u32 size, int type)
{
    (void)gs;
    CHECK(type == GSKIT_ALLOC_USERBUFFER);
    CHECK(size == PS2_GAME_W * PS2_GAME_H || size == 1024);
    return size == 1024 ? PALETTE_AT : IMAGE_AT;
}

u32 gsKit_texture_size(int w, int h, int psm)
{
    CHECK(psm == GS_PSM_T8 || psm == GS_PSM_CT32);
    return (u32)(w*h*(psm==GS_PSM_T8 ? 1 : 4));
}

void gsKit_set_clamp(GSGLOBAL *gs, int mode)
{
    (void)gs;
    CHECK(mode == GS_CMODE_CLAMP);
}

void gsKit_setup_tbw(GSTEXTURE *texture)
{
    texture->TBW = (u32)((texture->Width+127)/128)*2;
}

void gsKit_texture_send(u32 *mem,int width,int height,u32 address,u32 psm,u32 tbw,uint8_t kind)
{
    CHECK(((uintptr_t)mem & 15u)==0);
    CHECK(kind==GS_CLUT_PALLETE);
    CHECK(width==16 && height==16 && address==PALETTE_AT && psm==GS_PSM_CT32 && tbw==1);
    memcpy(palette_ram,mem,sizeof palette_ram);
    palette_uploads++;
}

static const uint8_t *sync_start, *sync_end;
static int waits;
void dmaKit_wait_fast(void) { ++waits; }
void SyncDCache(void *start,void *end)
{
    sync_start=start;
    sync_end=end;
}

/* Decode the chain independently. Reject any mismatch between TRXPOS,
 * texture pitch, REF length/address and the cache writeback range. */
void dmaKit_send_chain(u16 channel,void *data,u32 count)
{
    const u64 (*c)[2]=data;
    CHECK(channel==DMA_CHANNEL_GIF && count==12 && ((uintptr_t)data&63)==0);
    CHECK(waits%2==1);
    CHECK(c[0][0]==0x10000005 && c[1][0]==0x1000000000000004ull && c[1][1]==14);
    CHECK(c[2][1]==0x50 && (u32)c[2][0]==0 && (u16)(c[2][0]>>32)==IMAGE_AT/256);
    CHECK(((c[2][0]>>48)&255)==2*((PS2_GAME_W+127)/128) && (c[2][0]>>56)==GS_PSM_T8);
    CHECK(c[3][1]==0x51 && !(c[3][0]&0xffffffffffffull));
    CHECK(c[4][1]==0x52 && (u32)c[4][0]==PS2_GAME_W);
    CHECK(c[5][1]==0x53 && c[5][0]==0 && c[6][0]==0x10000001);
    transfer_y=(int)(c[3][0]>>48);
    transfer_rows=(int)(c[4][0]>>32);
    CHECK(transfer_rows>0 && transfer_y+transfer_rows<=PS2_GAME_H);
    if(transfer_rows<=0 || transfer_rows>PS2_GAME_H-transfer_y)return;
    size_t bytes=(size_t)transfer_rows*PS2_GAME_W;
    const uint8_t *src=ps2_indexed_fb+transfer_y*PS2_GAME_W;
    CHECK(c[7][0]==((2ull<<58)|bytes/16));
    CHECK((u32)c[8][0]==(0x30000000|bytes/16) && (u32)(c[8][0]>>32)==(u32)(uintptr_t)src);
    CHECK(sync_start==src && sync_end==src+bytes && !((uintptr_t)src&15));
    CHECK(c[9][0]==0x70000002 && c[10][0]==0x1000000000008001ull && c[10][1]==14);
    CHECK(c[11][0]==0 && c[11][1]==0x3f);
    memcpy(index_ram+transfer_y*PS2_GAME_W,src,bytes);
    unsigned idx=index_ram[0];
    unsigned slot=(idx/32)*32+(idx%8)+((idx/16)%2)*8+((idx/8)%2)*16;
    u32 rgb=palette_ram[slot];
    CHECK((rgb>>24)==128);
    uploaded=(u16)(0x8000|((rgb>>3)&31)|((rgb>>6)&992)|((rgb>>9)&31744));
    uploads++;
}

void gsKit_clear(GSGLOBAL *gs, u64 color)
{
    (void)gs;
    (void)color;
    clears++;
}

void gsKit_prim_sprite(GSGLOBAL *gs, float x0, float y0, float x1, float y1, int z, u64 color)
{
    (void)gs;
    (void)z;
    if (fills < 4) {
        rects[fills].x0 = (int)x0;
        rects[fills].y0 = (int)y0;
        rects[fills].x1 = (int)x1;
        rects[fills].y1 = (int)y1;
        rects[fills].color = color;
    }
    fills++;
}

void gsKit_prim_sprite_texture(GSGLOBAL *gs, GSTEXTURE *texture,
                              float x0, float y0, float u0, float v0,
                              float x1, float y1, float u1, float v1, int z, u64 color)
{
    (void)gs;
    (void)z;
    CHECK(texture->PSM==GS_PSM_T8 && texture->ClutPSM==GS_PSM_CT32 && texture->ClutStorageMode==GS_CLUT_STORAGE_CSM1);
    CHECK(texture->Vram==IMAGE_AT && texture->VramClut==PALETTE_AT);
    CHECK(texture->Filter == GS_FILTER_NEAREST);
    CHECK(u0 == 0 && v0 == 0 && u1 == PS2_GAME_W && v1 == PS2_GAME_H);
    picture.x0 = (int)x0;
    picture.y0 = (int)y0;
    picture.x1 = (int)x1;
    picture.y1 = (int)y1;
    picture.color = color;
    pictures++;
}

/* Model GS nearest sampling of the presented sprite: a pixel at X takes
 * texel floor((X - x0) * W / (x1 - x0)). Every texel column and row must
 * cover exactly `scale` pixels, so no column or row is thinner. */
static void check_uniform(int scale)
{
    int count[PS2_GAME_W > PS2_GAME_H ? PS2_GAME_W : PS2_GAME_H];
    memset(count, 0, sizeof count);
    for (int x = picture.x0; x < picture.x1; ++x)
        count[(x - picture.x0) * PS2_GAME_W / (picture.x1 - picture.x0)]++;
    for (int i = 0; i < PS2_GAME_W; ++i) CHECK(count[i] == scale);
    memset(count, 0, sizeof count);
    for (int y = picture.y0; y < picture.y1; ++y)
        count[(y - picture.y0) * PS2_GAME_H / (picture.y1 - picture.y0)]++;
    for (int i = 0; i < PS2_GAME_H; ++i) CHECK(count[i] == scale);
}

/* Every frame pixel is covered exactly once: by the picture or by one
 * matte band. */
static void check_coverage(const GSGLOBAL *gs, u64 matte)
{
    static uint8_t cover[480][640];
    memset(cover, 0, sizeof cover);
    for (int k = 0; k <= fills && k < 5; ++k) {
        int x0, y0, x1, y1;
        if (k == fills) { x0 = picture.x0; y0 = picture.y0; x1 = picture.x1; y1 = picture.y1; }
        else {
            x0 = rects[k].x0; y0 = rects[k].y0; x1 = rects[k].x1; y1 = rects[k].y1;
            CHECK(rects[k].color == matte);
        }
        CHECK(x0 >= 0 && y0 >= 0 && x1 <= gs->Width && y1 <= gs->Height && x0 < x1 && y0 < y1);
        for (int y = y0; y < y1 && y < 480; ++y) for (int x = x0; x < x1 && x < 640; ++x) cover[y][x]++;
    }
    int ok = 1;
    for (int y = 0; y < gs->Height; ++y) for (int x = 0; x < gs->Width; ++x) if (cover[y][x] != 1) ok = 0;
    CHECK(ok);
}

static void present(GSGLOBAL *gs, int logic_frame, int scale)
{
    const u64 matte = GS_SETREG_RGBAQ(12, 9, 20, 0x80, 0);
    int width = PS2_GAME_W * scale, height = PS2_GAME_H * scale;
    int left = (gs->Width - width) / 2, top = (gs->Height - height) / 2;
    clears = fills = pictures = 0;
    ps2_game2d_present(gs, logic_frame);
    CHECK(clears == 0);
    CHECK(pictures == 1 && picture.x0 == left && picture.x1 == left + width);
    CHECK(picture.y0 == top && picture.y1 == top + height);
    CHECK(picture.color == GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0));
    CHECK(fills == (top > 0 ? 2 : 0) + (left > 0 ? 2 : 0));
    check_uniform(scale);
    check_coverage(gs, matte);
}

static void test_mode(int height, int scale)
{
    GSGLOBAL gs = { 640, height };
    uploads = palette_uploads = 0;
    CHECK(ps2_game2d_init(&gs));
    plat_begin_frame();
    plat_clear(11);
    plat_end_frame();
    present(&gs, 1, scale);
    CHECK(uploads == 1 && uploaded == 0xA21F && transfer_y==0 && transfer_rows==PS2_GAME_H);

    present(&gs, 1, scale);
    CHECK(uploads == 1);

    plat_clear(0);
    if (height == 480) {
        present(&gs, 0, scale);
        CHECK(uploads == 1 && uploaded == 0xA21F && transfer_y==0 && transfer_rows==PS2_GAME_H);
    }
    present(&gs, 1, scale);
    CHECK(uploads == 2 && uploaded == 0x8000);
    ps2_indexed_fb[(PS2_GAME_H-1)*PS2_GAME_W+22]=11;
    present(&gs,1,scale);
    CHECK(uploads==3 && index_ram[(PS2_GAME_H-1)*PS2_GAME_W+22]==11);
    CHECK(transfer_y==PS2_GAME_H-1 && transfer_rows==1);
    /* Check an aligned row followed by a deferred mid-page change. */
    ps2_indexed_fb[64*PS2_GAME_W+4]=11;
    present(&gs,1,scale);
    CHECK(uploads==4 && transfer_y==64 && transfer_rows==1);
    ps2_indexed_fb[67*PS2_GAME_W+4]=11;
    present(&gs,0,scale);
    CHECK(uploads==4 && index_ram[67*PS2_GAME_W+4]==0);
    present(&gs,1,scale);
    CHECK(uploads==5 && transfer_y==67 && transfer_rows==1);
    CHECK(index_ram[67*PS2_GAME_W+4]==11 && index_ram[(PS2_GAME_H-1)*PS2_GAME_W+22]==11);
    CHECK(palette_uploads==1);
}

static const uint8_t sprite_pixels[] = { 6, 0, 8, 0, 2, 0 };
static const DoomoImage sprite = { 3, 2, sprite_pixels, 1 };

static void test_shadow_samples(void)
{
    static const uint8_t backgrounds[] = { 1, 2, 6, 8 };
    static const uint8_t shaded[] = { 1, 138, 161, 193 };
    unsigned i;
    for (i = 0; i < sizeof backgrounds; ++i) {
        const uint8_t *fb;
        plat_clear(backgrounds[i]);
        plat_image(10, 10, &sprite, 1, IMG_SHADOW, 0);
        fb = ps2_indexed_fb;
        CHECK(fb[10 * PS2_GAME_W + 10] == 6);                 /* Foreground. */
        CHECK(fb[11 * PS2_GAME_W + 11] == 2);                 /* Foreground wins over shadow. */
        CHECK(fb[11 * PS2_GAME_W + 13] == shaded[i]);         /* Shadow shades the background. */
        CHECK(fb[12 * PS2_GAME_W + 12] == shaded[i]);
        CHECK(fb[11 * PS2_GAME_W + 12] == backgrounds[i]);    /* Transparent shadow texel. */
        CHECK(fb[12 * PS2_GAME_W + 11] == backgrounds[i]);
        CHECK(fb[10 * PS2_GAME_W + 11] == backgrounds[i]);    /* Transparent foreground. */
    }
}

/* Inverse sampling is independent of plat_image's forward source-pixel
 * loops: each output pixel asks which (if any) texel covers it. */
static uint8_t sample(const DoomoImage *image, int screen_x, int screen_y, int x, int y, int scale, int flip)
{
    int dx = screen_x - x, dy = screen_y - y, sx;
    if (dx < 0 || dy < 0 || dx >= image->w * scale || dy >= image->h * scale) return 0;
    sx = dx / scale;
    return image->pix[(dy / scale) * image->w + (flip ? image->w - 1 - sx : sx)];
}

static uint8_t background(int x, int y)
{
    static const uint8_t colors[] = { 1, 2, 6, 8 };
    return colors[(x + y) % 4];
}

static uint8_t shade(uint8_t color)
{
    switch (color) {
    case 1: return 1;
    case 2: return 138;
    case 6: return 161;
    case 8: return 193;
    default: return 0;
    }
}

static void test_image_matrix(const DoomoImage *image, uint8_t ink)
{
    static const struct { int x, y; } positions[] = {
        { 13, 21 }, { 0, 0 }, { -2, 17 }, { 12, -1 },
        { PS2_GAME_W - 1, PS2_GAME_H - 1 }, { PS2_GAME_W - 5, PS2_GAME_H - 5 }, { -20, -20 }, { PS2_GAME_W, PS2_GAME_H }, { -4, -4 },
        { -17, -7 }, { 11, PS2_GAME_H - 13 }, { PS2_GAME_W - 23, -5 }
    };
    int requested_scale, bits, x, y;
    unsigned p;
    for (requested_scale = 0; requested_scale <= 5; ++requested_scale)
        for (bits = 0; bits < 8; ++bits) for (p = 0; p < sizeof positions / sizeof positions[0]; ++p) {
            int scale = requested_scale < 1 ? 1 : requested_scale > 4 ? 4 : requested_scale;
            int flags = (bits & 1 ? IMG_FLIPX : 0) | (bits & 2 ? IMG_SHADOW : 0) |
                        (bits & 4 ? IMG_SILHOUETTE : 0);
            int ok = 1;
            uint8_t *fb = ps2_indexed_fb;
            for (y = 0; y < PS2_GAME_H; ++y) for (x = 0; x < PS2_GAME_W; ++x)
                fb[y * PS2_GAME_W + x] = background(x, y);
            plat_image(positions[p].x, positions[p].y, image, requested_scale, flags, ink);
            for (y = 0; y < PS2_GAME_H && ok; ++y) for (x = 0; x < PS2_GAME_W; ++x) {
                uint8_t want = background(x, y);
                uint8_t foreground = sample(image, x, y, positions[p].x, positions[p].y, scale, bits & 1);
                if ((bits & 2) && sample(image, x, y, positions[p].x + scale,
                                        positions[p].y + scale, scale, bits & 1)) want = shade(want);
                if (foreground) want = bits & 4 ? ink : foreground;
                ++pixel_checks;
                if (fb[y * PS2_GAME_W + x] != want) {
                    fprintf(stderr, "image scale=%d flags=%d pos=%u pixel=%d,%d got=%u want=%u\n",
                            requested_scale, flags, p, x, y, fb[y * PS2_GAME_W + x], want);
                    ok = 0; break;
                }
            }
            ++image_cases;
            CHECK(ok);
        }
}

#ifdef DOOMO_PLATFORM_PS2
static void test_text_edges(void)
{
    const int origins[][2]={{0,0},{-2,-4},{PS2_GAME_W-3,PS2_GAME_H-7},
                            {PS2_GAME_W-5,PS2_GAME_H-8},{13,17}};
    for (int code=FONT_FIRST;code<=FONT_LAST;code++) {
        if (code==ICON_BTN_A || code==ICON_BTN_B) continue; /* checked separately */
        char line[]={(char)code,0};
        for (unsigned k=0;k<sizeof origins/sizeof *origins;++k) {
            int x=origins[k][0],y=origins[k][1];
            uint8_t color=(uint8_t)(37+k);
            plat_clear(8);
            plat_text(x,y,line,color);
            int ok=1;
            for (int j=-1;j<=8;j++) for (int i=-1;i<=5;i++) {
                if ((unsigned)(x+i)>=PS2_GAME_W || (unsigned)(y+j)>=PS2_GAME_H) continue;
                int ink=(unsigned)i<5 && (unsigned)j<8 && (doomo_font[code-FONT_FIRST][i]&(1u<<j));
                if (ps2_indexed_fb[(y+j)*PS2_GAME_W+x+i]!=(ink ? color : 8)) ok=0;
            }
            CHECK(ok);
        }
    }
}

static void test_pad_icons(void)
{
    /* Both the coloured keycaps and single-ink captions use this font. */
    static const char *const art[] = {
        "..... .....", "#...# .###.", ".#.#. #...#", "..#.. #...#",
        ".#.#. #...#", "#...# .###.", "..... .....", "..... ....."
    };
    plat_clear(0);
    plat_text(3,4,STR_ICON_A STR_ICON_B "AB",11);
    for (int row=0; row<8; ++row) for (int col=0; col<5; ++col) {
        int pos = (4+row)*PS2_GAME_W+3+col;
        CHECK(ps2_indexed_fb[pos] == (art[row][col]=='#' ? 11 : 0));
        CHECK(ps2_indexed_fb[pos+FONT_ADVANCE] == (art[row][col+6]=='#' ? 11 : 0));
        for (int i=0; i<2; ++i) {
            uint8_t bits=doomo_font['A'+i-FONT_FIRST][col];
            CHECK(ps2_indexed_fb[pos+(i+2)*FONT_ADVANCE]==(bits & (1u<<row) ? 11 : 0));
        }
    }
}

#endif

int main(void)
{
#ifdef DOOMO_PLATFORM_PS2
    test_text_edges();
    test_pad_icons();
#endif
    /* Both video modes now present a 640x480 frame: the original game
     * at exactly 2x, Hoof at 2x (480x320) centred in the matte. An older
     * 448-line frame would still get a whole-number scale (1x). */
#ifdef DOOMO_HOOF_SLICE
    test_mode(480, 2);
    test_mode(448, 2);
#else
    test_mode(480, 2);
    test_mode(448, 1);
#endif
    for (int fh = 160; fh <= 480; fh += 16) for (int fw = 240; fw <= 640; fw += 40) {
        Ps2Fit f = ps2_integer_fit(fw, fh, PS2_GAME_W, PS2_GAME_H);
        if (fw < PS2_GAME_W || fh < PS2_GAME_H) continue;
        CHECK(f.width == PS2_GAME_W * f.scale && f.height == PS2_GAME_H * f.scale);
        CHECK(f.width <= fw && f.height <= fh);
        CHECK(PS2_GAME_W * (f.scale + 1) > fw || PS2_GAME_H * (f.scale + 1) > fh);
        CHECK(f.left == (fw - f.width) / 2 && f.top == (fh - f.height) / 2);
    }
    test_shadow_samples();
    test_image_matrix(&sprite, 11);
    /* Large, asymmetric and partly transparent. A zero silhouette
     * must still paint opaque texels and leave holes untouched. */
    uint8_t pixels[37*23];
    DoomoImage portrait = {37, 23, pixels, 2};
    for(unsigned i=0; i<sizeof pixels; ++i)
        pixels[i] = i%5 ? (uint8_t)(i*17+3) : 0;
    test_image_matrix(&portrait, 0);
    plat_clear(8);
    plat_image(INT_MAX,INT_MAX,&portrait,4,IMG_SHADOW,11);
    plat_image(INT_MIN,INT_MIN,&portrait,4,IMG_SHADOW,11);
    for(int i=0;i<PS2_GAME_W*PS2_GAME_H;i++)
        if(ps2_indexed_fb[i]!=8){CHECK(0);break;}
    printf("PS2 presentation and images: %d checks, %u cases, %u pixels, %d failures\n",
           checks, image_cases, pixel_checks, failures);
    return failures != 0;
}
