/* saturn/src/artcache.c - the core's textures, skies and sprites kept LZ-packed, decoded on demand into a RAM cache
 * (docs/SATURN.md section 6, S3b; the build side is the PS1's ps1/tools/packart.py).
 *
 * 573 KB of 8bpp pixels pack to 170 KB (kept in the sound RAM: saturn.ld .sat_snd). As on the PS1, the build compiles core/gen/art_data.c without the three pixel
 * arrays (packart.py's art_data_ps1.c) and saturn.ld turns their symbols into VIRTUAL addresses that are never read:
 * the core keeps computing frame pointers from them (textures.c, the sprite table), and the Saturn's drawing code
 * maps such a pointer back to (frame, offset) with sat_art_pix() before it reads pixels. The PS1 does this once per
 * VRAM cache miss; the Saturn still draws in software (S2), so it asks every time it draws an image, a floor tile
 * or a wall column, and this cache keeps the decoded frames:
 *
 *   arena  128 KB: textures (4 KB) and sprite frames (up to 7.8 KB) decoded one after the other; when the next frame does
 *          not fit, the whole arena is dropped and filling starts again (a town frame uses far less than the arena)
 *   sky    the last sky frame (24 KB) on its own: the 3D view keeps its pointer for a whole frame
 *
 * A pointer from sat_art_pix() is valid until the next call (the arena may be dropped then): every caller reads its
 * pixels before it asks for another frame. Pointers that are not packed art come back unchanged. */
#include <string.h>
#include "sat.h"
#include "doomo/textures.h"

extern const uint16_t ps1_pack_tex_frames, ps1_pack_sky_frames, ps1_pack_spr_frames;
extern const uint32_t ps1_pack_tex_size, ps1_pack_sky_size;
extern const uint32_t ps1_pack_tex_ofs[], ps1_pack_sky_ofs[], ps1_pack_spr_start[], ps1_pack_spr_ofs[];
extern const uint8_t ps1_pack_tex[], ps1_pack_sky[], ps1_pack_spr[];
extern const uint8_t doomo_art_spr_pix_v[];

#define ARENA   (128u * 1024u)
#define TEX_MAX 64
#define SPR_MAX 224
#define KEYS    (TEX_MAX + SPR_MAX)

static uint8_t  arena[ARENA] __attribute__((aligned(4)));
static uint8_t  sky[24576] __attribute__((aligned(4), section(".sat_lwbss.sky")));   /* low work RAM */
static uint32_t used;                    /* bytes of the arena in use                        */
static uint32_t at[KEYS];                /* a key's offset in the arena + 1; 0 = not decoded  */
static int      sky_frame = -1;
static uint32_t n_decode, n_drop;        /* for the speed notes (docs/SATURN.md section 7a)  */

/* the save codec's LZ (packart.py): c < 0x80: c + 1 literals; else (c & 0x7F) + 3 bytes from distance (u16 LE) */
static void unlz(const uint8_t *src, uint8_t *dst, uint32_t n)
{
    uint8_t *d = dst, *end = dst + n;
    while (d < end) {
        uint32_t c = *src++;
        const uint8_t *s;
        if (c < 0x80) {
            c++;
            s = src;
            src += c;
        } else {
            uint32_t dist = (uint32_t)src[0] | ((uint32_t)src[1] << 8);
            src += 2;
            c = (c & 0x7f) + 3;
            if (dist == 0 || dist > (uint32_t)(d - dst)) return;   /* corrupt: never happens */
            s = d - dist;
        }
        if (c > (uint32_t)(end - d)) c = (uint32_t)(end - d);
        while (c--) *d++ = *s++;
    }
}

static const uint8_t *frame(unsigned key, const uint8_t *lz, uint32_t n, int decode)
{
    uint32_t start;
    if (at[key]) return arena + at[key] - 1;
    if (!decode || n > ARENA) return NULL;
    if (used + n > ARENA) {              /* drop the arena: callers hold no pointer across calls */
        memset(at, 0, sizeof at);
        used = 0;
        n_drop++;
    }
    start = used;
    unlz(lz, arena + start, n);
    used = (start + n + 3u) & ~3u;
    at[key] = start + 1;
    n_decode++;
    return arena + start;
}

static const uint8_t *art_pix(const uint8_t *p, int decode)
{
    uintptr_t d;
    const uint8_t *f;
    d = (uintptr_t)p - (uintptr_t)&doomo_art_tex_pix[0][0];
    if (d < (uintptr_t)ps1_pack_tex_size * ps1_pack_tex_frames) {
        unsigned k = (unsigned)(d / ps1_pack_tex_size);
        if (k >= TEX_MAX) return NULL;
        f = frame(k, ps1_pack_tex + ps1_pack_tex_ofs[k], ps1_pack_tex_size, decode);
        return f ? f + d % ps1_pack_tex_size : NULL;
    }
    d = (uintptr_t)p - (uintptr_t)doomo_art_spr_pix_v;
    if (d < ps1_pack_spr_start[ps1_pack_spr_frames]) {
        int lo = 0, hi = ps1_pack_spr_frames - 1;
        while (lo < hi) {                /* the last frame that starts at or before d */
            int mid = (lo + hi + 1) / 2;
            if (ps1_pack_spr_start[mid] <= d) lo = mid;
            else hi = mid - 1;
        }
        if (lo >= SPR_MAX) return NULL;
        f = frame(TEX_MAX + (unsigned)lo, ps1_pack_spr + ps1_pack_spr_ofs[lo],
                  ps1_pack_spr_start[lo + 1] - ps1_pack_spr_start[lo], decode);
        return f ? f + (d - ps1_pack_spr_start[lo]) : NULL;
    }
    d = (uintptr_t)p - (uintptr_t)&doomo_art_sky_pix[0][0];
    if (d < (uintptr_t)ps1_pack_sky_size * ps1_pack_sky_frames && ps1_pack_sky_size <= sizeof sky) {
        int k = (int)(d / ps1_pack_sky_size);
        if (k != sky_frame) {
            if (!decode) return NULL;
            unlz(ps1_pack_sky + ps1_pack_sky_ofs[k], sky, ps1_pack_sky_size);
            sky_frame = k;
            n_decode++;
        }
        return sky + d % ps1_pack_sky_size;
    }
    return p;                            /* not packed: the pixels themselves */
}

void sat_art_stats(uint32_t *decodes, uint32_t *drops)
{
    if (decodes) *decodes = n_decode;
    if (drops) *drops = n_drop;
}

const uint8_t *sat_art_pix(const uint8_t *p) { return art_pix(p, 1); }

/* the same, decoding nothing (NULL for a frame not in the cache): safe on both CPUs at once, the cache read only. The
 * town's two bands (views.c) read their art so, after the master CPU has decoded it all (sat_art_pix()) */
const uint8_t *sat_art_peek(const uint8_t *p) { return art_pix(p, 0); }

