/* Host side of the town's texture uploads: keep every texture the
 * renderer writes (whole or a rectangle of an atlas) and hand the
 * complete image to the host software GS, with the CT16 rules the PS2
 * applies (five bits a channel, one bit of alpha). */
#include <string.h>
#include "h3_soft_gs.h"
#include "../src/town3d/t3_town.h"

enum { MAXT = 64 };
static struct { unsigned tbp, w; uint32_t *pix; } tex[MAXT];
static uint32_t store[8 * 1024 * 1024 / 4];
static unsigned store_used, ntex;
unsigned long t3_soft_upload_bytes;

void t3_upload(unsigned tbp, unsigned width, unsigned x, unsigned y, unsigned w, unsigned h,
               const uint32_t *rgba, int ct16)
{
    unsigned i;
    for (i = 0; i < ntex && tex[i].tbp != tbp; ++i) {}
    if (i == ntex) {
        if (ntex == MAXT || store_used + width * width > sizeof store / 4) return;
        tex[i].tbp = tbp; tex[i].w = width; tex[i].pix = store + store_used;
        memset(tex[i].pix, 0, width * width * 4);
        store_used += width * width;
        ++ntex;
    }
    for (unsigned r = 0; r < h; ++r) for (unsigned c = 0; c < w; ++c) {
        uint32_t v = rgba[r * w + c];
        if (ct16) {
            uint32_t a = (v >> 24) >= 0x40 ? 0x80u : 0;
            v = (v & 0xf8f8f8u) | ((v & 0xe0e0e0u) >> 5) | a << 24;
        }
        tex[i].pix[(y + r) * width + x + c] = v;
    }
    t3_soft_upload_bytes += (unsigned long)w * h * (ct16 ? 2 : 4);
    h3soft_upload(tbp, width, width, tex[i].pix);
}
