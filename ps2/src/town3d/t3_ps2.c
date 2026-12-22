/* gsKit backend of the GS town.
 *
 * GS VRAM (4 MiB; both video modes draw a 640x480 frame):
 *   0x000000  frame buffer 0, CT16 640x480           600 KiB  (gsKit)
 *   0x096000  frame buffer 1, CT16                   600 KiB  (gsKit)
 *   0x12c000  Z buffer, Z16 640x480                  600 KiB  (gsKit)
 *   next      indexed HUD, T8 320x240 (TBW 6)         90 KiB  (game2d.c)
 *             its CLUT and the keyed CLUT (0 clear)    2 KiB  (game2d.c)
 *   next      town textures and sprite cache         976 KiB  (t3_tex.c)
 *   free      about 1.2 MiB
 * The frame's packet is built into one of two EE buffers while the GS
 * reads the other, then chained into gsKit's queue by DMA REF tags. */
#include <stdio.h>
#include <string.h>
#include <gsKit.h>
#include <dmaKit.h>
#ifdef _EE
#include <kernel.h>
#include <gsInline.h>
#endif
#include "indexed_present.h"
#include "t3_town.h"
#include "t3_int.h"
#include "t3_hook.h"
#include "game2d.h"

static H3Qword packets[2][T3_PACKET_QW] __attribute__((aligned(64)));
static unsigned current, last_used, built;
static H3Packet pk;
static uint64_t zbuf;
static u32 keyed_clut[256] __attribute__((aligned(64)));
static unsigned keyed_cbp;
static struct { int16_t x, y, w, h; int8_t level; } shades[16];
static unsigned shade_n;
static uint16_t texels16[128 * 128] __attribute__((aligned(64)));

void t3_upload(unsigned tbp, unsigned width, unsigned x, unsigned y, unsigned w, unsigned h,
               const uint32_t *rgba, int ct16)
{
    static u64 chain[12][2] __attribute__((aligned(64)));
    const void *src = rgba;
    unsigned bytes = w * h * (ct16 ? 2u : 4u);
    if (ct16) {
        for (unsigned i = 0; i < w * h; ++i) {
            uint32_t v = rgba[i];
            texels16[i] = (uint16_t)(((v >> 3) & 31u) | ((v >> 11) & 31u) << 5 | ((v >> 19) & 31u) << 10 |
                                     ((v >> 24) >= 0x40 ? 0x8000u : 0));
        }
        src = texels16;
    }
    unsigned qwc = bytes / 16;
    chain[0][0] = DMA_TAG(5, 0, DMA_CNT, 0, 0, 0);
    chain[0][1] = 0;
    chain[1][0] = GIF_TAG(4, 0, 0, 0, GSKIT_GIF_FLG_PACKED, 1);
    chain[1][1] = GIF_AD;
    chain[2][0] = GS_SETREG_BITBLTBUF(0, 0, 0, tbp, width / 64, ct16 ? GS_PSM_CT16 : GS_PSM_CT32);
    chain[2][1] = GS_BITBLTBUF;
    chain[3][0] = GS_SETREG_TRXPOS(0, 0, x, y, 0);
    chain[3][1] = GS_TRXPOS;
    chain[4][0] = GS_SETREG_TRXREG(w, h);
    chain[4][1] = GS_TRXREG;
    chain[5][0] = GS_SETREG_TRXDIR(0);
    chain[5][1] = GS_TRXDIR;
    chain[6][0] = DMA_TAG(1, 0, DMA_CNT, 0, 0, 0);
    chain[6][1] = 0;
    chain[7][0] = GIF_TAG(qwc, 0, 0, 0, GSKIT_GIF_FLG_IMAGE, 0);
    chain[7][1] = 0;
    chain[8][0] = DMA_TAG(qwc, 0, DMA_REF, 0, (u32)(uintptr_t)src, 0);
    chain[8][1] = 0;
    chain[9][0] = DMA_TAG(2, 0, DMA_END, 0, 0, 0);
    chain[9][1] = 0;
    chain[10][0] = GIF_TAG(1, 1, 0, 0, GSKIT_GIF_FLG_PACKED, 1);
    chain[10][1] = GIF_AD;
    chain[11][0] = 0;
    chain[11][1] = GS_TEXFLUSH;
    dmaKit_wait_fast();
    SyncDCache((void *)src, (void *)((const uint8_t *)src + bytes));
    dmaKit_send_chain(DMA_CHANNEL_GIF, chain, 12);
    dmaKit_wait_fast();
}

int ps2_town_init(GSGLOBAL *gs)
{
    ps2_town_ready = ps2_town_pending = 0;
    if (gs->ZBuffering != GS_SETTING_ON) return 0;
    /* Allocate the keyed HUD palette here so even a failed allocation
     * leaves the normal indexed presenter fully usable. */
    u32 clut = gsKit_vram_alloc(gs, gsKit_texture_size(16,16,GS_PSM_CT32), GSKIT_ALLOC_USERBUFFER);
    if (clut == GSKIT_ALLOC_ERROR) return 0;
    keyed_cbp = clut / 256;
    for (unsigned i = 1; i < 256; ++i) keyed_clut[ps2_csm1_slot(i)] = ps2_clut_rgba(doomo_palette[i]);
    gsKit_texture_send(keyed_clut,16,16,clut,GS_PSM_CT32,1,GS_CLUT_PALLETE);
    unsigned bytes = t3_vram_blocks() * 256u;
    u32 vram = gsKit_vram_alloc(gs, bytes, GSKIT_ALLOC_USERBUFFER);
    if (vram == GSKIT_ALLOC_ERROR) return 0;
    zbuf = (uint64_t)(gs->ZBuffer / 8192) | (uint64_t)gs->PSMZ << 24;
    unsigned end = t3_init(vram / 256, zbuf);
    printf("PS2 town: GS renderer ready, textures and sprite cache %u KiB at 0x%06x\n",
           (end - vram / 256) / 4, (unsigned)vram);
    ps2_town_ready = 1;
    return 1;
}

int ps2_town_build(const DoomoOverworldView *v)
{
    current ^= 1;
    h3_packet_reset(&pk, packets[current], T3_PACKET_QW);
    /* Anything outside the town's rectangle that the HUD leaves clear
     * shows black, as the indexed picture would. */
    h3_ad(&pk, H3_TEST, h3_test(0, 1, 0, 1));
    h3_ad(&pk, H3_ZBUF, zbuf);
    h3_begin(&pk, H3_SPRITE);
    H3Vert a = {0, 0, 0, 0, 1, 0, 0, 0, 0, 128, 255}, b = a;
    b.x = H3_W; b.y = H3_H;
    h3_vert(&pk, &a);
    h3_vert(&pk, &b);
    /* Match the simulation clock even during dialogue. Reserve space
     * for all 16 shade rectangles, HUD and gsKit state before accepting. */
    t3_frame(&pk, v, v->time, NULL);
    if (pk.overflow || pk.used > pk.cap - 512) return 0;
    shade_n = 0;
    built = 1;
    return 1;
}

void ps2_town_note_shade(int x, int y, int w, int h, int level)
{
    if (!ps2_town_pending || shade_n >= 16) return;
    shades[shade_n].x = (int16_t)x; shades[shade_n].y = (int16_t)y;
    shades[shade_n].w = (int16_t)w; shades[shade_n].h = (int16_t)h;
    shades[shade_n].level = (int8_t)level;
    ++shade_n;
}

/* Finish this tick's packet (fades, then the indexed HUD keyed on index 0)
 * or resend the last one on a repeated field, and chain it to gsKit. */
void ps2_town_draw(GSGLOBAL *gs, int new_frame, unsigned hud_tbp, unsigned hud_tbw)
{
    if (new_frame && built) {
        built = 0;
        for (unsigned i = 0; i < shade_n; ++i)
            t3_shade(&pk, shades[i].x, shades[i].y, shades[i].w, shades[i].h, shades[i].level);
        /* The HUD: T8 with the keyed CLUT (CT32, CSM1), alpha-tested. */
        uint64_t tex0 = (uint64_t)hud_tbp | (uint64_t)hud_tbw << 14 | (uint64_t)0x13 << 20 |
                        (uint64_t)9 << 26 | (uint64_t)8 << 30 | (uint64_t)1 << 34 |
                        (uint64_t)keyed_cbp << 37 | (uint64_t)1 << 61;
        h3_ad(&pk, H3_TEX0, tex0);
        h3_ad(&pk, H3_TEX1, 0);
        h3_ad(&pk, H3_CLAMP, 5);
        h3_ad(&pk, H3_TEST, h3_test(1, 5, 0x40, 1));
        h3_ad(&pk, H3_ZBUF, zbuf | (uint64_t)1 << 32);
        h3_begin(&pk, H3_SPRITE | H3_TME);
        H3Vert a = {0, 0, 0, 0, 1, 0, 128, 128, 128, 128, 255}, b = a;
        b.x = H3_W; b.y = H3_H; b.s = PS2_GAME_W / 512.0f; b.t = PS2_GAME_H / 256.0f;
        h3_vert(&pk, &a);
        h3_vert(&pk, &b);
        /* Restore z always and disable alpha testing. Restore clamp
         * through gsKit after the DMA references below. */
        h3_ad(&pk, H3_TEST, (1u << 16) | (1u << 17));
        h3_ad(&pk, H3_ZBUF, zbuf);
        h3_finish(&pk);
        if (pk.overflow) {
            /* Never a black town for a frame: show the last whole packet again (if there is one),
             * count it and say so at the 1st, 2nd, 4th ... time. */
            static unsigned overflows;
            current ^= 1;
            ++overflows;
            if (!(overflows & (overflows - 1))) printf("PS2 town: packet overflow (%u)\n", overflows);
        } else {
            last_used = pk.used;
            SyncDCache(packets[current], packets[current] + pk.used);
        }
    }
    if (!last_used) return;
    unsigned refs = (last_used + 0xfffe) / 0xffff;
    u64 *tag = gsKit_heap_alloc_dma(gs, (int)refs, (int)refs * 16);
    for (unsigned i = 0; i < refs; ++i) {
        unsigned first = i * 0xffff, qwc = last_used - first > 0xffff ? 0xffff : last_used - first;
        tag[2 * i] = DMA_TAG(qwc, 0, DMA_REF, 0, (u32)(uintptr_t)(packets[current] + first), 0);
        tag[2 * i + 1] = 0;
    }
    /* gsKit_heap_alloc_dma starts a fresh inline DMA tag. gsKit_queue_exec
     * skips the entire queue if that last tag is empty, including the REF
     * above. End each field with a real inline state command so both new
     * and repeated town frames reach the display. */
    gsKit_set_clamp(gs, GS_CMODE_CLAMP);
}
