/* gsKit backend of the Hoof GS field.
 *
 * VRAM (4 MiB, both video modes use a 640x480 frame):
 *   0x000000  frame buffer 0, CT16, 640x480        600 KiB  (gsKit)
 *   0x096000  frame buffer 1, CT16                 600 KiB  (gsKit)
 *   0x12c000  Z buffer, Z16, 640x480               600 KiB  (gsKit)
 *   next      HUD index texture T8 240x160 + CLUT   ~40 KiB  (game2d.c)
 *   next      field textures, CT32, one page each   ~850 KiB with mip levels (1 MiB reserved)
 *   free      about 1.2 MiB
 * The frame packet is built in EE RAM (two buffers, so the GS can read one
 * while the next frame is written) and chained into gsKit's queue by a DMA
 * REF tag, ahead of the HUD sprites. */
#include <stdio.h>
#include <string.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <kernel.h>
#include <gsInline.h>
#include "h3_hook.h"

enum { PACKET_QW = 96 * 1024, TEX_BYTES = 1024 * 1024 };
static H3Qword packets[2][PACKET_QW] __attribute__((aligned(64)));
static unsigned current, last_used;

void h3_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba)
{
    SyncDCache((void *)rgba, (void *)(rgba + w * h));
    gsKit_texture_send((u32 *)rgba, (int)w, (int)h, tbp * 256u, GS_PSM_CT32, w >= 64 ? w / 64 : 1, GS_CLUT_TEXTURE);
    dmaKit_wait_fast();
}

int ps2_h3_init(GSGLOBAL *gs)
{
    if (gs->ZBuffering != GS_SETTING_ON) return 0;
    u32 vram = gsKit_vram_alloc(gs, TEX_BYTES, GSKIT_ALLOC_USERBUFFER);
    if (vram == GSKIT_ALLOC_ERROR) return 0;
    uint64_t zbuf = (uint64_t)(gs->ZBuffer / 8192) | (uint64_t)gs->PSMZ << 24;
    unsigned end = h3_field_init(vram / 256, zbuf);
    if ((end - vram / 256) * 256 > TEX_BYTES) {
        printf("PS2 Hoof: field textures exceed their VRAM\n");
        return 0;
    }
    printf("PS2 Hoof: GS field ready, %u static triangles, textures %u KiB\n",
           h3_field_static_triangles(), (end - vram / 256) / 4);
    h3_gs_ready = 1;
    return 1;
}

/* Build (or resend) the field packet and chain it into the queue. gsKit's
 * own state is restored at the end: z always, no alpha test, clamp. */
void ps2_h3_draw(GSGLOBAL *gs, int new_frame)
{
    if (new_frame) {
        current ^= 1;
        H3Packet p;
        h3_packet_reset(&p, packets[current], PACKET_QW);
        h3_field_frame(&p, &h3_last_view, NULL);
        h3_ad(&p, H3_TEST, (1u << 16) | (1u << 17));
        h3_ad(&p, H3_ZBUF, (uint64_t)(gs->ZBuffer / 8192) | (uint64_t)gs->PSMZ << 24);
        h3_ad(&p, H3_CLAMP, 5);
        h3_finish(&p);
        if (p.overflow) {
            /* Never chain a cut packet (no end of packet, a part of a frame): show the last whole
             * frame again, count it and say so at the 1st, 2nd, 4th ... time. */
            static unsigned overflows;
            current ^= 1;
            ++overflows;
            if (!(overflows & (overflows - 1))) printf("PS2 Hoof: field packet overflow (%u)\n", overflows);
        } else {
            last_used = p.used;
            SyncDCache(packets[current], packets[current] + p.used);
        }
    }
    if (!last_used) return;
    /* One REF tag per 64K quadwords. */
    unsigned refs = (last_used + 0xfffe) / 0xffff;
    u64 *tag = gsKit_heap_alloc_dma(gs, (int)refs, (int)refs * 16);
    for (unsigned i = 0; i < refs; ++i) {
        unsigned first = i * 0xffff, qwc = last_used - first > 0xffff ? 0xffff : last_used - first;
        tag[2*i] = DMA_TAG(qwc, 0, DMA_REF, 0, (u32)(uintptr_t)(packets[current] + first), 0);
        tag[2*i + 1] = 0;
    }
}
