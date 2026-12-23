/* saturn/src/ground.c - the town's ground on the VDP2 (docs/SATURN.md S4, first step), a Saturn feature.
 *
 * The frame buffer is NBG0 (fb.c): a 512x256 bitmap of 256 colours in VRAM bank A. The town's ground goes to NBG1, a
 * second 512x512 bitmap of 256 colours that fills VRAM bank B, under NBG0 (priority 3 against 6), in the same palette.
 * Each 16x16 ground tile has a fixed place in it (world tile (tx, ty) at ((tx & 31) * 16, (ty & 31) * 16): the bitmap
 * wraps), redrawn only when what it shows changes (core/native/overworld.c's NAT_OW_GROUND_LAYER: the texture frame,
 * the light, the shadow corners), and NBG1's scroll registers follow the camera. The frame buffer keeps index 0 (see
 * through) where the ground shows, so the CPU no longer writes the ground's 76,800 pixels each frame.
 *
 * Jo Engine's frame buffer owns the VDP2 registers it set (through its register copy, applied at VBLANK) and has no
 * call for a second bitmap; the registers NBG1 needs are written here, in a VBLANK callback that runs after Jo
 * Engine's own copy (core.c: __jo_vdp2_vblank, then the VBLANK callbacks), with NBG0's values as fb.c set them.
 * Off (a frame without the town, or a night or tint, which overworld.c still draws in the frame): NBG1 hidden. */
#include <string.h>
#include <jo/jo.h>
#include "sat.h"
#include "native.h"

#define GW      512
#define GH      512
#define SLOTS_X (GW / 16)
#define SLOTS_Y (GH / 16)
#define VRAM_B  ((volatile uint8_t *)0x25E40000)    /* VDP2 VRAM bank B (not split): the bitmap, 256 KB */

static uint32_t key_a[SLOTS_Y][SLOTS_X] __attribute__((section(".sat_lwbss.ground")));   /* 8 KB in the low work RAM */
static uint32_t key_b[SLOTS_Y][SLOTS_X] __attribute__((section(".sat_lwbss.ground")));
static uint8_t  buf[16 * 16] __attribute__((aligned(4)));
static int      gx, gy;                               /* bitmap point at the view's top left corner, this frame */
static int      used;                                 /* the town drew its ground on the layer this frame */
static volatile int show, live;                       /* latched at the present / what the VDP2 shows */
static volatile int show_x, show_y;
static int      ready;

static void vblank(void)
{
    int32_t x0, y0, incx, incy;
    int pal;
    if (!show) {
        if (live) {                                   /* NBG0 alone again, as fb.c left it */
            JO_VDP2_BGON = 0x0001;
            JO_VDP2_CHCTLA = 0x0012;
            live = 0;
        }
        return;
    }
    pal = sat_fb_palette_id() & 7;
    sat_postfx_view(&x0, &y0, &incx, &incy);          /* the shake / zoom NBG0 has: the ground moves with it */
    x0 += (int32_t)show_x << 16;
    y0 += (int32_t)show_y << 16;
    JO_VDP2_CYCB0L = 0x55FF;                          /* bank B: NBG1's bitmap at T0 and T1, the rest for the CPUs */
    JO_VDP2_CYCB0U = 0xFFFF;
    JO_VDP2_CHCTLA = 0x0012 | 0x1600;                 /* NBG0: 256 colours, 512x256 bitmap; NBG1: the same, 512x512 */
    JO_VDP2_MPOFN = 0x0020;                           /* NBG1's bitmap at 0x40000 (bank B) */
    JO_VDP2_BMPNA = (unsigned short)(pal | (pal << 8));
    JO_VDP2_PRINA = (unsigned short)(6 | (3 << 8));   /* NBG0 over NBG1 */
    JO_VDP2_SCXIN1 = (unsigned short)((x0 >> 16) & 0x7FF);
    JO_VDP2_SCXDN1 = (unsigned short)(x0 & 0xFF00);
    JO_VDP2_SCYIN1 = (unsigned short)((y0 >> 16) & 0x7FF);
    JO_VDP2_SCYDN1 = (unsigned short)(y0 & 0xFF00);
    JO_VDP2_ZMXIN1 = (unsigned short)((incx >> 16) & 7);
    JO_VDP2_ZMXDN1 = (unsigned short)(incx & 0xFF00);
    JO_VDP2_ZMYIN1 = (unsigned short)((incy >> 16) & 7);
    JO_VDP2_ZMYDN1 = (unsigned short)(incy & 0xFF00);
    JO_VDP2_BGON = 0x0001 | 0x0002 | 0x0200;          /* NBG0 (index 0 see-through) and NBG1 (opaque) */
    live = 1;
}

void sat_ground_init(void)
{
    uint32_t i;
    if (ready) return;
    for (i = 0; i < (uint32_t)GW * GH; i += 4) *(volatile uint32_t *)(void *)(VRAM_B + i) = 0;
    memset(key_b, 0xFF, sizeof(key_b));               /* no slot shows anything yet */
    jo_core_add_vblank_callback(vblank);
    ready = 1;
}

void sat_ground_begin_frame(void) { used = 0; }

/* plat_end_frame, with the frame's copy to NBG0: the layer shows this frame's ground from the next VBLANK */
void sat_ground_present(void)
{
    show_x = gx;
    show_y = gy;
    show = used;
}

/* overworld.c's NAT_OW_GROUND_BEGIN: the view's rectangle in the frame is see-through, the bitmap follows the camera */
void sat_ground_view(int ox, int oy, int ow, int oh, int scrollx, int scrolly)
{
    int y;
    sat_dl_flush();
    if (!ready) sat_ground_init();
    for (y = oy; y < oy + oh; y++) memset(&nat_fb[y * nat_w + ox], 0, (size_t)ow);
    gx = (scrollx - ox) & (GW - 1);
    gy = (scrolly - oy) & (GH - 1);
    used = 1;
}

/* (S6b) The house's room shares NBG1 with the town: room_ref.c's shell (the background, the roof, the walls, the floor
 * and the lip, which read no clock) is copied from the frame to the bitmap's top left corner the frame it is drawn, and
 * while its hash and viewport stay the same the frame keeps the viewport see-through and NBG1 shows it. The town's
 * slots are forgotten when the room takes the bitmap and the room's copy when the town does. */
static int room_on;                                   /* the bitmap holds the room's shell (not town slots) */
static uint32_t room_h0, room_h1;                    /* what the bitmap holds */
static int room_x, room_y, room_w, room_h;
static uint32_t pend_h0, pend_h1;                    /* the shell being drawn in the frame now */
static int pend_x, pend_y, pend_w, pend_h, room_pend;

static int room_clip(int *x, int *y, int *w, int *h)
{
    int x0 = 0, y0 = 0, x1 = nat_w, y1 = nat_h;
    if (nat_clip_on) {
        if (nat_clipbox[0] > x0) x0 = nat_clipbox[0];
        if (nat_clipbox[1] > y0) y0 = nat_clipbox[1];
        if (nat_clipbox[2] < x1) x1 = nat_clipbox[2];
        if (nat_clipbox[3] < y1) y1 = nat_clipbox[3];
    }
    if (*x < x0) { *w -= x0 - *x; *x = x0; }
    if (*y < y0) { *h -= y0 - *y; *y = y0; }
    if (*x + *w > x1) *w = x1 - *x;
    if (*y + *h > y1) *h = y1 - *y;
    return *w > 0 && *h > 0;
}

#ifdef SAT_SPLIT_CHECK
/* a test build (make SAT_FPS=1 SAT_SPLIT_CHECK=1): a kept shell is drawn again in the frame and compared with the
 * bitmap's copy, pixel by pixel; the fps meter shows the views checked and the pixels that differed */
static int room_check;
unsigned sat_room_checks, sat_room_bad;
#endif

int plat_room_shell_begin(uint32_t h0, uint32_t h1, int x, int y, int w, int h)
{
    int j;
    sat_dl_flush();                                   /* (the shell's pixels are read or cleared straight) */
    room_pend = 0;
    if (!room_clip(&x, &y, &w, &h)) return 0;
    if (!ready) sat_ground_init();
    if (room_on == 2 && h0 == room_h0 && h1 == room_h1 && x == room_x && y == room_y && w == room_w && h == room_h) {
#ifdef SAT_SPLIT_CHECK
        room_check = 1;
        return 0;
#endif
        for (j = y; j < y + h; j++) memset(&nat_fb[j * nat_w + x], 0, (size_t)w);
        gx = (-x) & (GW - 1);
        gy = (-y) & (GH - 1);
        used = 1;
        return 1;
    }
    pend_h0 = h0; pend_h1 = h1;
    pend_x = x; pend_y = y; pend_w = w; pend_h = h;
    room_pend = 1;
    return 0;
}

void plat_room_shell_end(void)
{
    int j, i;
    sat_dl_flush();
#ifdef SAT_SPLIT_CHECK
    if (room_check) {
        room_check = 0;
        sat_room_checks++;
        for (j = 0; j < room_h; j++)
            for (i = 0; i < room_w; i++)
                if (nat_fb[(room_y + j) * nat_w + room_x + i] != VRAM_B[j * GW + i]) sat_room_bad++;
        return;
    }
#endif
    if (!room_pend) return;
    room_pend = 0;
    if (show) {                                       /* NBG1 is on screen now: copy the next time, not under it */
        room_on = room_on ? 1 : 0;                    /* (1: the room's, but none that matches) */
        return;
    }
    room_h0 = pend_h0; room_h1 = pend_h1;
    room_x = pend_x; room_y = pend_y; room_w = pend_w; room_h = pend_h;
    for (j = 0; j < room_h; j++) {
        const uint8_t *s = &nat_fb[(room_y + j) * nat_w + room_x];
        volatile uint8_t *d = VRAM_B + j * GW;
        if (!(((uintptr_t)s) & 3)) {
            for (i = 0; i + 4 <= room_w; i += 4)
                *(volatile uint32_t *)(void *)(d + i) = *(const uint32_t *)(const void *)(s + i);
        } else {
            i = 0;
        }
        for (; i < room_w; i++) d[i] = s[i];
    }
    room_on = 2;
}

uint8_t *sat_ground_slot(int tx, int ty, uint32_t ka, uint32_t kb)
{
    int sx = tx & (SLOTS_X - 1), sy = ty & (SLOTS_Y - 1);
    if (room_on) {                                    /* the room's shell had the bitmap: every slot is stale */
        memset(key_b, 0xFF, sizeof(key_b));
        room_on = 0;
    }
    if (key_a[sy][sx] == ka && key_b[sy][sx] == kb) return NULL;
    key_a[sy][sx] = ka;
    key_b[sy][sx] = kb;
    return buf;
}

void sat_ground_put(int tx, int ty)
{
    int y, k;
    volatile uint32_t *d = (volatile uint32_t *)(void *)(VRAM_B + ((ty & (SLOTS_Y - 1)) * 16) * GW
                                                         + (tx & (SLOTS_X - 1)) * 16);
    const uint32_t *s = (const uint32_t *)(const void *)buf;
    for (y = 0; y < 16; y++, d += GW / 4, s += 4)
        for (k = 0; k < 4; k++) d[k] = s[k];          /* 32-bit writes: the VRAM is on the B bus */
}

/* the ground's colour under frame pixel p (for a pixel darkened over the see-through ground), or *p when it is not 0
 * or the layer is not in use this frame */
uint8_t sat_ground_under_xy(int sx, int sy)
{
    return used ? VRAM_B[((gy + sy) & (GH - 1)) * GW + ((gx + sx) & (GW - 1))] : 0;
}

int sat_ground_used(void) { return used; }

uint8_t sat_ground_under(const uint8_t *p)
{
    int off, sx, sy;
    if (*p || !used) return *p;
    off = (int)(p - nat_fb);
    sx = off % nat_w;
    sy = off / nat_w;
    return VRAM_B[((gy + sy) & (GH - 1)) * GW + ((gx + sx) & (GW - 1))];
}
