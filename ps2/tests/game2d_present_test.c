/* Run the real PS2 presenter against a recording GS command sink. */
#include <stdio.h>
#include <string.h>
#include "game2d.h"
#include "doomo/platform.h"
#include "doomo/palette.h"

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
static struct { int x0, y0, x1, y1; u64 color; } rects[2], picture;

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
    if (kind==GS_CLUT_PALLETE) {
        CHECK(width==16 && height==16 && address==PALETTE_AT && psm==GS_PSM_CT32 && tbw==1);
        memcpy(palette_ram,mem,sizeof palette_ram);
        palette_uploads++;
        return;
    }
    u32 pages_per_row=(PS2_GAME_W+127)/128;
    CHECK(kind==GS_CLUT_NONE && psm==GS_PSM_T8 && width==PS2_GAME_W && tbw==2*pages_per_row);
    CHECK(address>=IMAGE_AT && (address-IMAGE_AT)%(pages_per_row*8192)==0);
    transfer_y=(int)((address-IMAGE_AT)/(pages_per_row*8192))*64;
    transfer_rows=height;
    CHECK(transfer_y+height<=PS2_GAME_H);
    memcpy(index_ram+transfer_y*width,mem,(size_t)height*width);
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
    if (fills < 2) {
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

static void present(GSGLOBAL *gs, int logic_frame, int left, int right, int top)
{
    const u64 matte = GS_SETREG_RGBAQ(12, 9, 20, 0x80, 0);
    clears = fills = pictures = 0;
    ps2_game2d_present(gs, logic_frame);
    CHECK(clears == 0);
    CHECK(pictures == 1 && picture.x0 == left && picture.x1 == right);
    CHECK(picture.y0 == top && picture.y1 == gs->Height - top);
    CHECK(picture.color == GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0));
    if (left > 0) {
        CHECK(fills == 2);
        CHECK(rects[0].x0 == 0 && rects[0].x1 == left);
        CHECK(rects[1].x0 == right && rects[1].x1 == gs->Width);
        CHECK(rects[0].y0 == 0 && rects[0].y1 == gs->Height && rects[0].color == matte);
        CHECK(rects[1].y0 == 0 && rects[1].y1 == gs->Height && rects[1].color == matte);
    } else if (top > 0) {
        CHECK(fills == 2);
        CHECK(rects[0].y0 == 0 && rects[0].y1 == top);
        CHECK(rects[1].y0 == gs->Height - top && rects[1].y1 == gs->Height);
        CHECK(rects[0].x0 == 0 && rects[0].x1 == gs->Width && rects[0].color == matte);
        CHECK(rects[1].x0 == 0 && rects[1].x1 == gs->Width && rects[1].color == matte);
    } else CHECK(fills == 0);
}

static void test_mode(int height, int left, int right, int top)
{
    GSGLOBAL gs = { 640, height };
    uploads = palette_uploads = 0;
    CHECK(ps2_game2d_init(&gs));
    plat_begin_frame();
    plat_clear(11);
    plat_end_frame();
    present(&gs, 1, left, right, top);
    CHECK(uploads == 1 && uploaded == 0xA21F && transfer_y==0 && transfer_rows==PS2_GAME_H);

    present(&gs, 1, left, right, top);
    CHECK(uploads == 1);

    plat_clear(0);
    if (height == 448) {
        present(&gs, 0, left, right, top);
        CHECK(uploads == 1 && uploaded == 0xA21F && transfer_y==0 && transfer_rows==PS2_GAME_H);
    }
    present(&gs, 1, left, right, top);
    CHECK(uploads == 2 && uploaded == 0x8000);
    ps2_indexed_fb[(PS2_GAME_H-1)*PS2_GAME_W+22]=11;
    present(&gs,1,left,right,top);
    CHECK(uploads==3 && index_ram[(PS2_GAME_H-1)*PS2_GAME_W+22]==11);
    CHECK(transfer_y==(PS2_GAME_H-1)/64*64 && transfer_rows==PS2_GAME_H-transfer_y);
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
static uint8_t sample(int screen_x, int screen_y, int x, int y, int scale, int flip)
{
    int dx = screen_x - x, dy = screen_y - y, sx;
    if (dx < 0 || dy < 0 || dx >= 3 * scale || dy >= 2 * scale) return 0;
    sx = dx / scale;
    return sprite_pixels[(dy / scale) * 3 + (flip ? 2 - sx : sx)];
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

static void test_image_matrix(void)
{
    static const struct { int x, y; } positions[] = {
        { 13, 21 }, { 0, 0 }, { -2, 17 }, { 12, -1 },
        { PS2_GAME_W - 1, PS2_GAME_H - 1 }, { PS2_GAME_W - 5, PS2_GAME_H - 5 }, { -20, -20 }, { PS2_GAME_W, PS2_GAME_H }, { -4, -4 }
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
            plat_image(positions[p].x, positions[p].y, &sprite, requested_scale, flags, 11);
            for (y = 0; y < PS2_GAME_H && ok; ++y) for (x = 0; x < PS2_GAME_W; ++x) {
                uint8_t want = background(x, y);
                uint8_t foreground = sample(x, y, positions[p].x, positions[p].y, scale, bits & 1);
                if ((bits & 2) && sample(x, y, positions[p].x + scale,
                                        positions[p].y + scale, scale, bits & 1)) want = shade(want);
                if (foreground) want = bits & 4 ? 11 : foreground;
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

int main(void)
{
#ifdef DOOMO_HOOF_SLICE
    test_mode(448, 0, 640, 11);
    test_mode(480, 0, 640, 27);
#else
    test_mode(448, 22, 618, 0);
    test_mode(480, 0, 640, 0);
#endif
    test_shadow_samples();
    test_image_matrix();
    printf("PS2 presentation and images: %d checks, %u cases, %u pixels, %d failures\n",
           checks, image_cases, pixel_checks, failures);
    return failures != 0;
}
