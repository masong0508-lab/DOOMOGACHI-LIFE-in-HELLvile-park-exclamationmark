/* saturn/hello - phase S0 of docs/SATURN.md: the game's own 256-colour master palette (core/src/palette.c,
 * BGR555, copied into the Saturn's colour RAM as it is) and the game's 5x8 font (core/src/font.c), drawn by
 * the CPU into a VDP2 NBG0 8bpp frame buffer at 320x240 with Jo Engine 2026.13. */
#include <jo/jo.h>
#include "doomo/palette.h"
#include "doomo/font.h"

#define W 320
#define H 240

static jo_palette pal;
static unsigned char frame[W * H] __attribute__((aligned(4)));  /* drawn in work RAM, copied 32 bits at a time */
static unsigned char *vram;
static int pitch;

/* font.c translates through lang_tr(): no languages here */
const char *lang_tr(const char *s) { return s; }

static void rect(int x, int y, int w, int h, unsigned char c)
{
    int i, j;
    for (j = y; j < y + h; ++j)
        for (i = x; i < x + w; ++i)
            if ((unsigned)i < W && (unsigned)j < H)
                frame[j * W + i] = c;
}

static void text(int x, int y, const char *s, unsigned char c)
{
    for (; *s; ++s, x += FONT_ADVANCE) {
        unsigned ch = (unsigned char)*s;
        int col, row;
        if (ch < FONT_FIRST || ch > FONT_LAST)
            continue;
        for (col = 0; col < 5; ++col) {
            unsigned bits = doomo_font[ch - FONT_FIRST][col];
            for (row = 0; row < 8; ++row)
                if (bits & (1u << row))
                    rect(x + col, y + row, 1, 1, c);
        }
    }
}

static void present(void)
{
    int y, x;
    for (y = 0; y < H; ++y) {
        const unsigned int *src = (const unsigned int *)(frame + y * W);
        unsigned int *dst = (unsigned int *)(vram + y * pitch);
        for (x = 0; x < W / 4; ++x)
            dst[x] = src[x];
    }
}

static void draw(void)
{
    int i;
    rect(0, 0, W, H, 1);                        /* PAL_BLACK */
    for (i = 0; i < 256; ++i)                   /* the palette: 16 x 16 swatches */
        rect(32 + (i & 15) * 16, 40 + (i >> 4) * 9, 15, 8, (unsigned char)i);
    text(32, 12, "BOREagotchi TIME! in HELLVILE PARK...", 15);
    text(32, 24, "Sega Saturn S0: game palette + font", 15);
    text(32, 196, "Jo Engine " JO_ENGINE_VERSION_STRING "   " STR_ICON_HEART " " STR_ICON_SKULL " " STR_ICON_STAR, 15);
    present();
}

void jo_main(void)
{
    int i;
    jo_core_init(JO_COLOR_Black);
    jo_core_set_screen_resolution(W, H);
    jo_create_palette(&pal);
    for (i = 1; i < 256; ++i)                   /* data[k] is index k + 1; index 0 is the back screen */
        pal.data[i - 1] = doomo_palette[i];
    vram = (unsigned char *)jo_vdp2_start_framebuffer(false, pal.id, &pitch);
    jo_core_add_callback(draw);
    jo_core_run();
}
