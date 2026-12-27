/* ow.iwram.c - overworld pixel loops, ARM in IWRAM (owner: gba).
 * Mode 4 VRAM only takes halfword writes: odd edges read-modify-write,
 * the middle is copied in pixel pairs (halfword loads when the source is
 * aligned like the destination). */
#include "ow_int.h"
#include "iwram_ovl.h"

#define LINE 120

/* VRAM is accessed through volatile halfword pointers in read-modify-
 * writes: GCC would otherwise turn "(*p & 0xFF00) | c" into a byte store,
 * and VRAM writes a byte to BOTH halves of its halfword. */
typedef volatile uint16_t vu16_t;

static inline void put_lo(uint16_t *p, uint32_t c)
{
    vu16_t *q = (vu16_t *)p;
    *q = (uint16_t)((*q & 0xFF00) | c);
}

static inline void put_hi(uint16_t *p, uint32_t c)
{
    vu16_t *q = (vu16_t *)p;
    *q = (uint16_t)((*q & 0x00FF) | (c << 8));
}

/* one screen row: pixels [x0, x1) from src */
IWRAM_OW_CODE
static void row_out(uint16_t *row, int x0, int x1, const uint8_t *src)
{
    int n;
    if (x0 & 1) {
        put_hi(row + (x0 >> 1), src[0]);
        x0++;
        src++;
    }
    n = (x1 - x0) & ~1;
    if (n > 0) ow_out(row + (x0 >> 1), src, n);
    if ((x1 - x0) & 1) put_lo(row + ((x1 - 1) >> 1), src[n]);
}

IWRAM_OW_CODE
void ow_blit(int x0, int x1, int y0, int y1, const uint8_t *src, int sstride)
{
    int y;
    for (y = y0; y < y1; y++, src += sstride)
        row_out(gba_back + y * LINE, x0, x1, src);
}

/* the ground: screen rows [y0, y1) of one cell row. tiles[k] is the lit
 * 16x16 tile of the k-th visible cell, o the pixel of the first tile at
 * the viewport's left edge, r0 the tile row of y0 */
static uint32_t line[(240 + 48) / 4];

void ow_ground(const uint8_t *const *tiles, int ntiles, int o, int y0, int y1, int r0)
{
    int y, k, r = r0;
    for (y = y0; y < y1; y++, r++) {
        uint32_t *l = line;
        for (k = 0; k < ntiles; k++, l += 4) {
            const uint32_t *t = (const uint32_t *)(tiles[k] + r * 16);
            l[0] = t[0]; l[1] = t[1]; l[2] = t[2]; l[3] = t[3];
        }
        if (!((owf.ox | o | owf.ow) & 1)) {
            /* everything halfword aligned (the usual case): DMA the row */
            REG_DMA3SAD = (uint32_t)((const uint8_t *)line + o);
            REG_DMA3DAD = (uint32_t)(gba_back + y * LINE + (owf.ox >> 1));
            REG_DMA3CNT = (uint32_t)(owf.ow >> 1) | DMA_16 | DMA_ENABLE;
        } else {
            row_out(gba_back + y * LINE, owf.ox, owf.ox + owf.ow, (const uint8_t *)line + o);
        }
    }
}

/* Shadow/contact remapping is in ow_shade.s. Its bounds and pair count
 * are set up once per rectangle, with halfword-only writes to Mode 4. */

static inline uint8_t post(uint8_t c, int x, int y)
{
    int b = ow_bayer[((y & 3) << 2) | (x & 3)];
    if (b < owf.night) c = owf.night_map[c];
    if (b < owf.tint_level) c = owf.tint_map[c];
    return c;
}

/* front face of a block: rows of 16 texels sampled with stride 4 from
 * texture row (y * 64 / h), lit through cm (+ night / tint dither) */
/* The narrow 16-pixel block-front setup is code-size oriented; row_out and
 * the full-width sprite assembly stay in IWRAM on their existing paths. */
__attribute__((optimize("Os")))
void ow_front(int px, int sy0, int h, int y0, int y1, const uint8_t *tp, uint8_t avg,
              const uint8_t *cm)
{
    uint8_t lineb[16];
    int y, x;
    int xa = px, xb = px + 16;
    const int post_on = owf.night || owf.tint_level;
    if (xa < owf.ox) xa = owf.ox;
    if (xb > owf.ox + owf.ow) xb = owf.ox + owf.ow;
    if (xa >= xb) return;
    for (y = y0; y < y1; y++) {
        int sy = sy0 + y;
        const uint8_t *tr = tp ? tp + (((y << 6) / h) & 63) * 64 + 2 : 0;
        for (x = 0; x < 16; x++) {
            uint8_t c = cm[tr ? tr[x << 2] : avg];
            lineb[x] = post_on ? post(c, px + x, sy) : c;
        }
        row_out(gba_back + sy * LINE, xa, xb, lineb + (xa - px));
    }
}
