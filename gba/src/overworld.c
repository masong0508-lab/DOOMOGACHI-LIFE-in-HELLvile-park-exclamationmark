/* overworld.c - plat_overworld(): the cutesy top-down town (owner: gba).
 *
 * Semantics follow the native reference (core/native/overworld.c):
 *  - one cell = a 16x16 tile, 4 world units per pixel, camera focus at
 *    the viewport centre
 *  - open cells: their floor texture point-sampled down to 16x16; pits
 *    (floor_h < 0) darker; raised floors (floor_h > 0) lifted blocks
 *  - solid cells: raised blocks - a darker front face (6..14 px from
 *    ceil_h - floor_h, else 10) and a lit top face (floor_tex, else the
 *    wall texture) lifted by that height, with a dark contact line
 *  - billboards feet-anchored, y-sorted and interleaved with the block
 *    rows, 1 texel = 1 pixel at scale 256 (8.8, 0.25..4x), lifted by z/4,
 *    drop-shadow blobs, translucency as a checker
 *  - daylight 0..15 -> colormap level 5..15 (bright cells glow at night),
 *    uniform night colour below daylight 8, then uniform atmospheric tint
 *
 * Speed: ground tiles are cached LIT (per texture frame + light level +
 * tint state) in a small EWRAM cache, so a frame of ground is mostly
 * 16-pixel block copies (ow_tile16), from a VRAM copy once a tile is used
 * twice in a frame (tile_src). (G2) One scan of each cell row's visible
 * columns draws the ground and notes the raised cells; the raised pass
 * visits only those, skips front faces the next row's top covers and
 * shades a row's contact lines as runs. Sprites: one composed table
 * lookup per pixel (owf_sprite_luts, ow_int.h), four texels per word read
 * in ARM (ow_spr_rows, ow_loops.s). Exact to the G1 baseline: speed tour
 * vhash-seq parity, make -C gba test-ow (owtest.c).
 */
#include <stddef.h>
#include "gba_plat.h"
#include "ow_int.h"
#include "canvas_int.h"
#include "video_int.h"
#include "sprite_shades.h"
#include "doomo/sprites.h"
#include "r3d_int.h"                 /* r3d_cmrow: its colormap rows share the VRAM gaps */
#include "doomo/textures.h"
#include "doomo/palette.h"
#include "doomo/map.h"
#if defined(GBA_BODY_POSES)
#include "body_pose_shades.h"
#endif

#define TILE 16
#define UNITS_PER_PX (DOOMO_CELL_UNITS / TILE)
#define BLOCK_H 10
#define CACHE_SETS 32            /* power of two: the set is a mask  */
#define CACHE_WAYS 2
#define OW_VSLOTS 20             /* VRAM copies of tiles (tile_src)  */
#define VOWN_NONE 255

DOOMO_STATIC_ASSERT(sizeof(OwLuts) == 2096 && offsetof(OwLuts, classes) == 2082 &&
                    offsetof(OwLuts, s_nm) == 2084 && offsetof(OwLuts, s_night) == 2092 &&
                    offsetof(OwLuts, dirty) == 2095, ow_lut_class_uses_padding);
DOOMO_STATIC_ASSERT(offsetof(OwFrame, night) == 28 && offsetof(OwFrame, tint_level) == 32 &&
                    offsetof(OwFrame, night_map) == 36 && offsetof(OwFrame, tint_map) == 40,
                    ow_tile_builder_frame_layout);

typedef struct OwTile {
    uint8_t  pix[TILE * TILE];   /* first: word aligned for ow_ground */
    const uint8_t *src;          /* texture frame it was built from   */
    uint32_t key;                /* level | front h << 4 | tint << 8   */
    uint8_t  tex, used;
    uint8_t  vslot;              /* (G2) its VRAM copy + 1, or 0: kept until it is rebuilt */
    uint8_t  uses;               /* (G2) copies drawn from it this frame */
} OwTile;

/* The cache is the overworld's region of the arena (bigbuf.c, G0): the
 * CACHE_SETS sets right below the billboards (GBA_BIG_OW = 17,152 B)
 * beside the story overworld's 6.5 KB of scene scratch. Beside a larger
 * scratch claim only the upper half of the sets is used (cache_half), which
 * clears any claim, instead of covering the scene's state. */
#define OW_SET_BYTES (sizeof(OwTile) * CACHE_WAYS)
#define cache ((OwTile (*)[CACHE_WAYS])(void *)gba_ow)
DOOMO_STATIC_ASSERT(OW_SET_BYTES * CACHE_SETS == GBA_BIG_OW, ow_region_size);
DOOMO_STATIC_ASSERT((uint32_t)GBA_ARENA_BB - DOOMO_SCENE_SCRATCH >= OW_SET_BYTES * CACHE_SETS / 2u,
                    ow_upper_half_clears_any_claim);
/* what lit_cached() reads on every call, in one struct so that one base
 * register reaches all of it (G0: the half-cache flag costs no load) */
typedef struct OwLit {
    uint32_t hi;                 /* 0, or CACHE_SETS / 2: only sets 16..31 */
    uint32_t tick;
    uint32_t tint_state;         /* changes invalidate by key        */
    uint32_t builds;             /* (G2) tiles built (cache misses)  */
    uint8_t vown[OW_VSLOTS];     /* (G2) the tile each VRAM slot was last given to (set * 2 + way) */
    uint8_t vnext, vfull;        /* where to look for a slot; no more to have this frame */
    /* this frame's texture pixels per id (animated textures change frame);
     * ids >= TEX_COUNT (textures.h: <= 56) fall back to TEX_GRASS below. NULL = not looked up
     * yet this frame (LV7: no separate flag array, so the 7 new textures cost no RAM) */
    const uint8_t *frame_tex[TEX_COUNT];
} OwLit;
_Static_assert(offsetof(OwLit, frame_tex) == 40, "harness/test_ow_tile_lighting.c writes frame_tex[1] here (LC_FRAME_TEX)");
static OwLit lc;

const uint8_t ow_bayer[16] __attribute__((aligned(4))) = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

OwFrame owf;
const DoomoMap *ow_frame_map;

void ow_invalidate(void)
{
    /* the lower half may be a scene's from here on: forget its tiles */
    memset(lc.vown, VOWN_NONE, sizeof lc.vown);
    if (lc.hi) memset(cache[CACHE_SETS / 2], 0, OW_SET_BYTES * CACHE_SETS / 2);
    else memset(cache, 0, OW_SET_BYTES * CACHE_SETS);
    cv_invalidate();                    /* G5: the tile metadata, too */
}

/* after the claim: the whole cache, or its upper half beside a claim that
 * reaches into the lower one - or while tiles are on (G5): the lower half
 * then holds the tile frame's metadata (canvas_int.h cv_meta) */
static void cache_fit(int tiles)
{
    uint32_t hi = (gba_big_fits(GBA_BIG_OW) && !tiles) ? 0u : CACHE_SETS / 2u;
    if (hi != lc.hi) {
        lc.hi = hi;
        ow_invalidate();
    }
}

void ow_init(void)
{
    ow_invalidate();
}

/* ------------------------------------------------------------------------- */
static uint8_t post(uint8_t c, int x, int y)
{
    /* night dither, then the view tint (screen / world 4x4 ordered dither) */
    int b = ow_bayer[((y & 3) << 2) | (x & 3)];
    if (b < owf.night) c = owf.night_map[c];
    if (b < owf.tint_level) c = owf.tint_map[c];
    return c;
}

/* texels 4k..4k+3 of a colormap as a word (the generated tables are
 * word aligned in practice; a byte-aligned one still works) */
static inline uint32_t cm4(const uint8_t *cm, int k)
{
    if (!((uint32_t)cm & 3u)) return ((const uint32_t *)(const void *)cm)[k];
    cm += k * 4;
    return cm[0] | (cm[1] << 8) | (cm[2] << 16) | ((uint32_t)cm[3] << 24);
}

/* (G2) the composed tables of colormap cm: lc[c] for every class c the
 * frame uses (ow_int.h), from the frame's cache or built now (THUMB:
 * once per colormap and frame, IWRAM is kept for the pixel loops) */
void owf_sprite_luts(const uint8_t *cm, const uint8_t **lc)
{
    OwLuts *L = owf.luts;
    const int nc = owf.nc;
    int w, c;
    const uint8_t *tab;
    for (w = 0; w < L->ways; w++)
        if (L->key[w] == cm) goto found;
    w = L->victim;
    L->victim = (uint8_t)(w + 1 < L->ways ? w + 1 : 0);
    L->key[w] = cm;
    L->dirty = 1;
    for (c = 0; c < 4; c++) {
        const uint8_t *nm = owf.night_map, *tm = owf.tint_map;
        uint32_t *d;
        int k;
        if (owf.slot[c] == 0xFF) continue;
        d = L->tab[w * nc + owf.slot[c]];
        switch (c) {
        case 0:
            for (k = 0; k < 64; k++) d[k] = cm4(cm, k);
            break;
        case 1:
            for (k = 0; k < 64; k++) {
                uint32_t v = cm4(cm, k);
                d[k] = nm[v & 0xFF] | (nm[(v >> 8) & 0xFF] << 8) | (nm[(v >> 16) & 0xFF] << 16) |
                       ((uint32_t)nm[v >> 24] << 24);
            }
            break;
        case 2:
            for (k = 0; k < 64; k++) {
                uint32_t v = cm4(cm, k);
                d[k] = tm[v & 0xFF] | (tm[(v >> 8) & 0xFF] << 8) | (tm[(v >> 16) & 0xFF] << 16) |
                       ((uint32_t)tm[v >> 24] << 24);
            }
            break;
        default:
            for (k = 0; k < 64; k++) {
                uint32_t v = cm4(cm, k);
                d[k] = tm[nm[v & 0xFF]] | (tm[nm[(v >> 8) & 0xFF]] << 8) |
                       (tm[nm[(v >> 16) & 0xFF]] << 16) | ((uint32_t)tm[nm[v >> 24]] << 24);
            }
            break;
        }
    }
found:
    tab = (const uint8_t *)(const void *)L->tab[w * nc];
    for (c = 0; c < 4; c++)
        if (owf.slot[c] != 0xFF) lc[c] = tab + owf.slot[c] * 256;
}

/* (G2) the classes of owf.night / owf.tint_level and an empty table cache
 * in L for this frame's sprites (ow_int.h) */
static void frame_luts(OwLuts *L, OwLuts *store)
{
    int present = 0, nc = 0, c, i;
    for (i = 0; i < 16; i++) {
        c = (ow_bayer[i] < owf.night) | ((ow_bayer[i] < owf.tint_level) << 1);
        owf.cls[i] = (uint8_t)c;
        present |= 1 << c;
    }
    for (c = 0; c < 4; c++) owf.slot[c] = (uint8_t)(((present >> c) & 1) ? nc++ : 0xFF);
    owf.nc = (uint8_t)nc;
    L->ways = (uint8_t)(OW_LUT_TABLES / nc);
    L->classes = (uint8_t)present;
    /* Changing a dither threshold can move pixels between existing
     * classes without changing any composed colour table. The class
     * mask also fixes slot order and way count, so reuse remains exact
     * across the invasion's tint pulse and all matching night states. */
    if (store && store->s_ok && store->classes == present &&
        store->s_nm == owf.night_map && store->s_tm == owf.tint_map) {
        memcpy(L->tab, store->tab, sizeof(L->tab));      /* (words, 2 KB: EWRAM -> IWRAM) */
        memcpy(L->key, store->key, sizeof(L->key));
        L->victim = store->victim;
        L->dirty = 0;
    } else {
        L->victim = 0;
        memset(L->key, 0, sizeof(L->key));
        L->dirty = 1;                                    /* the store must follow */
    }
    L->s_night = (int8_t)owf.night;
    L->s_tint = (int8_t)owf.tint_level;
    L->s_nm = owf.night_map;
    L->s_tm = owf.tint_map;
    L->s_ok = 1;
    owf.luts = L;
}

void ow_frame_luts(OwLuts *L) { frame_luts(L, 0); L->dirty = 0; }
void ow_frame_luts_keep(OwLuts *L, OwLuts *store) { frame_luts(L, store); }
void ow_frame_luts_end(OwLuts *L, OwLuts *store)
{
    if (L->dirty) memcpy(store, L, sizeof(OwLuts));
    L->dirty = 0;
}

/* lit 16x16 tile (front == 0) or 16 x front block front face, cached */
static const OwTile *lit_cached(int tex, int lvl, int front)
{
    OwLit *L = &lc;
    const uint8_t *tp;
    uint32_t set, key, tick;
    OwTile *t, *victim;
    int w, x, y;
    if (tex <= 0 || tex >= TEX_COUNT) tex = TEX_GRASS;
    if (lvl < 0) lvl = 0;
    if (lvl > 15) lvl = 15;
    if (!L->frame_tex[tex]) L->frame_tex[tex] = texture_pixels(tex, owf.time);
    tp = L->frame_tex[tex];
    key = (uint32_t)lvl | ((uint32_t)front << 4) | (L->tint_state << 8);
    set = ((((uint32_t)tex * 7u + (uint32_t)lvl * 13u + (uint32_t)front * 5u) & (CACHE_SETS - 1)) | L->hi);
    tick = L->tick;
    victim = &cache[set][0];
    for (w = 0; w < CACHE_WAYS; w++) {
        t = &cache[set][w];
        if (t->src == tp && t->key == key && t->tex == tex && tp) {
            if (t->used != (uint8_t)tick) { t->used = (uint8_t)tick; t->uses = 0; }
            return t;
        }
        if ((uint8_t)(tick - t->used) > (uint8_t)(tick - victim->used)) victim = t;
    }
    /* A bounded second choice prevents a static block face and an animated
     * ground tile from rebuilding each other every frame. Keep the primary
     * two-way hit path first. The odd displacement always selects a different
     * set, and touches only its low four bits so the half-cache restriction
     * still protects scene scratch. No additional pixel storage is needed. */
    set ^= 1u | (((uint32_t)tex >> 2) & 14u);
    for (w = 0; w < CACHE_WAYS; w++) {
        t = &cache[set][w];
        if (t->src == tp && t->key == key && t->tex == tex && tp) {
            if (t->used != (uint8_t)tick) { t->used = (uint8_t)tick; t->uses = 0; }
            return t;
        }
        if ((uint8_t)(tick - t->used) > (uint8_t)(tick - victim->used)) victim = t;
    }
    /* Both choices failed. When all four tiles there are in use this very
     * frame, two tiles would go on evicting each other, a rebuild (15 times
     * this scan) for each on every frame, with most of the cache free: such
     * a tile lives in the oldest place anywhere, and is found there again. */
    {
        OwTile *const end = cache[CACHE_SETS];
        const int full = victim->used == (uint8_t)tick;
        for (t = cache[L->hi]; t < end; t++) {
            if (t->key == key && t->src == tp && t->tex == tex && tp) {
                if (t->used != (uint8_t)tick) { t->used = (uint8_t)tick; t->uses = 0; }
                return t;
            }
            if (full && (uint8_t)(tick - t->used) > (uint8_t)(tick - victim->used)) victim = t;
        }
    }
    t = victim;
    L->builds++;
    t->vslot = 0;                /* its VRAM copy (if any) is stale now */
    t->uses = 0;
    t->src = tp;
    t->key = key;
    t->tex = (uint8_t)tex;
    t->used = (uint8_t)tick;
    {
        const uint8_t *cm = doomo_colormap[lvl];
        uint8_t avg = tp ? 0 : texture_avg(tex);
        if (tp && !front && iwram_ovl_current() == OVL_OW) {
            ow_build_tile(t->pix, tp, cm);
            return t;
        }
        if (!front) {
            for (y = 0; y < TILE; y++)
                for (x = 0; x < TILE; x++) {
                    uint8_t c = tp ? tp[(y * 4 + 1) * 64 + x * 4 + 1] : avg;
                    t->pix[y * TILE + x] = post(cm[c], x, y);
                }
        } else {
            for (y = 0; y < front; y++) {
                const uint8_t *tr = tp ? tp + ((y * 64 / front) & 63) * 64 + 2 : 0;
                for (x = 0; x < TILE; x++)
                    t->pix[y * TILE + x] = post(cm[tr ? tr[x * 4] : avg], x, y);
            }
        }
    }
    return t;
}

/* (G2) VRAM copies of the busiest lit tiles. Copying a tile row from EWRAM
 * (16-bit bus, 2 wait states) costs about twice what it does from VRAM, so
 * a tile drawn a second time in a frame is first copied (DMA) into one of
 * 20 slots in the two 2,560-byte gaps the Mode 4 pages leave (0x06009600,
 * 0x06013600: never displayed) and drawn from there. The copies stay: a
 * standing or walking view asks for the same dozen tiles frame after frame.
 * A slot is given to another tile once its own went two frames unused, or
 * was rebuilt.
 * The raycaster's colormap rows (r3d_int.h), a held 3D view, the house's
 * roof tables (room.c, HART) and plat_strip's band live in the same gaps.
 * Each of them calls view_hold_drop() before it writes there, which ends
 * these copies too (ow_vram_mine); a copy made here ends the raycaster's
 * rows. Tile frames (canvas_int.h) never touch the gaps. */
uint8_t ow_vram_mine;

static uint8_t *vslot_addr(int slot)
{
    return slot < 10 ? (uint8_t *)0x06009600 + slot * 256 : (uint8_t *)0x06013600 + (slot - 10) * 256;
}

static const uint8_t *tile_src(const OwTile *ct)
{
    OwTile *t = (OwTile *)(uintptr_t)ct;
    int i, slot;
    if (t->vslot) return vslot_addr(t->vslot - 1);
    if (!t->uses) { t->uses = 1; return t->pix; }
    t->uses = 2;
    if (lc.vfull) return t->pix;
    for (i = 0, slot = lc.vnext; i < OW_VSLOTS; i++) {
        OwTile *o = lc.vown[slot] == VOWN_NONE ? 0 : &cache[0][0] + lc.vown[slot];
        if (!o || o->vslot != slot + 1 || (uint8_t)(lc.tick - o->used) >= 2) {
            if (o && o->vslot == slot + 1) o->vslot = 0;
            r3d_cmrow[0] = 0;                    /* the raycaster's rows are gone */
            dma3_copy32(vslot_addr(slot), t->pix, TILE * TILE / 4);
            t->vslot = (uint8_t)(slot + 1);
            lc.vown[slot] = (uint8_t)(t - &cache[0][0]);
            lc.vnext = (uint8_t)(slot + 1 < OW_VSLOTS ? slot + 1 : 0);
            return vslot_addr(slot);
        }
        if (++slot == OW_VSLOTS) slot = 0;
    }
    lc.vfull = 1;
    return t->pix;
}

/* The frame's tiles by what was asked for (texture, level, front height),
 * on ow_draw_m4's stack: a frame draws some 200 tile faces out of a few
 * dozen different ones, so nearly every lookup ends here, in IWRAM, with
 * the pointer to draw from. An entry is kept once that pointer is settled
 * for the frame: the VRAM copy, or from the second use on the cached tile
 * when there was no slot for one (tile_src). Building a tile may evict
 * another, so a build empties the table. */
#define OW_SRC_N 32
typedef struct OwSrcTab {
    struct { uint32_t key; const uint8_t *src; } e[OW_SRC_N];   /* key 0: empty */
    uint32_t builds;
} OwSrcTab;

static ROM_COLD void ow_src_clear(OwSrcTab *T)
{
    int i;
    for (i = 0; i < OW_SRC_N; i++) T->e[i].key = 0;
    T->builds = lc.builds;
}

static ROM_COLD const uint8_t *ow_src_find(OwSrcTab *T, uint32_t key, uint32_t slot)
{
    const OwTile *t = lit_cached((int)(key & 255u), (int8_t)(key >> 8), (int)((key >> 16) & 255u));
    const uint8_t *src;
    if (T->builds != lc.builds) ow_src_clear(T);
    src = tile_src(t);
    if (t->vslot || t->uses > 1) {
        T->e[slot].key = key;
        T->e[slot].src = src;
    }
    return src;
}

static inline const uint8_t *tile_pix(OwSrcTab *T, int tex, int lvl, int front)
{
    const uint32_t key = (uint32_t)tex | (uint32_t)(lvl & 255) << 8 | (uint32_t)front << 16 | 1u << 31;
    const uint32_t slot = ((uint32_t)tex * 3u + (uint32_t)lvl * 8u - (uint32_t)lvl + (uint32_t)front) & (OW_SRC_N - 1);
    return T->e[slot].key == key ? T->e[slot].src : ow_src_find(T, key, slot);
}

/* ---- for the tile mode (ow_tiles.c, G5) ---- */
const uint8_t *ow_lit(int tex, int lvl, int front) { return lit_cached(tex, lvl, front)->pix; }

const uint8_t *ow_tex_frame(int *tex)
{
    int t = *tex;
    if (t <= 0 || t >= TEX_COUNT) t = TEX_GRASS;
    *tex = t;
    if (!lc.frame_tex[t]) lc.frame_tex[t] = texture_pixels(t, owf.time);
    return lc.frame_tex[t];
}

uint32_t ow_tint_state(void) { return lc.tint_state; }

static int cell_level(const DoomoCell *c)
{
    int l = owf.day_level;
    if (c->light >= 13 && l < 10) l += 3;     /* lamps glow at night */
    if (c->light && c->light < 8) l -= (8 - c->light) / 2;
    return DOOMO_CLAMP(l, 2, 15);
}

/* Clipped terrain edges are even-width strips of a 16-byte tile row.
 * Copy their full vertical span without entering the generic row setup
 * for every scanline. This chooser stays in ROM and never loads code;
 * odd edges, unaligned sources and other layouts keep the resident path. */
static ROM_COLD void blit_tile(int x0, int x1, int y0, int y1,
                               const uint8_t *src, int stride)
{
    int w = x1 - x0;
    if (!((x0 | x1 | (uintptr_t)src) & 1u) && w > 0 && w < TILE &&
        stride == TILE && y1 > y0 && iwram_ovl_current() == OVL_OW) {
        ow_tile_strip16(gba_back + y0 * (SCREEN_W / 2) + (x0 >> 1), src, y1 - y0, w >> 1);
        return;
    }
    ow_blit(x0, x1, y0, y1, src, stride);
}

/* Adjacent equal raised tops share one source tile; the ARM run copier
 * reads each source row once. */
static IWRAM_OW_CODE void draw_tile_run(int px, int py, int tex, int lvl, int lift, int count, OwSrcTab *T)
{
    const uint8_t *src;
    int a, whole;
    int x0 = px, x1 = px + count * TILE, y0 = py - lift, y1 = py - lift + TILE;
    if (x0 < owf.ox) x0 = owf.ox;
    if (x1 > owf.ox + owf.ow) x1 = owf.ox + owf.ow;
    if (y0 < owf.oy) y0 = owf.oy;
    if (y1 > owf.oy + owf.oh) y1 = owf.oy + owf.oh;
    if (x0 >= x1 || y0 >= y1) return;
    src = tile_pix(T, tex, lvl, 0) + (y0 - (py - lift)) * TILE;
    a = px + ((x0 - px) / TILE) * TILE;
    if (x0 > a) {
        int end = DOOMO_MIN(a + TILE, x1);
        blit_tile(x0, end, y0, y1, src + x0 - a, TILE);
        a += TILE;
    }
    whole = (x1 - a) / TILE;
    if (whole > 0) {
        if (whole > 1)
            ow_tile16_run(gba_back + y0 * (SCREEN_W / 2) + (a >> 1), src, y1 - y0, whole);
        else
            ow_tile16(gba_back + y0 * (SCREEN_W / 2) + (a >> 1), src, y1 - y0);
        a += whole * TILE;
    }
    if (a < x1) blit_tile(a, x1, y0, y1, src, TILE);
}

/* front face of a block: h rows at the bottom of the cell (cached, lit
 * 4 levels darker). (G2) The darker contact line where the block meets
 * the ground (screen row py + 15, the face's own last row: no block top
 * reaches it) is left to the caller, which shades a row's lines as runs
 * before the row's sprites; *cx0 / *cx1 get its columns. */
static IWRAM_OW_CODE void draw_front(int px, int py, int tex, int lvl, int h, int *cx0, int *cx1, OwSrcTab *T)
{
    const uint8_t *src = tile_pix(T, tex, DOOMO_CLAMP(lvl - 4, 1, 15), h);
    int sy0 = py + TILE - h, y0 = sy0, y1 = sy0 + h, x0 = px, x1 = px + TILE;
    if (y0 < owf.oy) y0 = owf.oy;
    if (y1 > owf.oy + owf.oh) y1 = owf.oy + owf.oh;
    if (x0 < owf.ox) x0 = owf.ox;
    if (x1 > owf.ox + owf.ow) x1 = owf.ox + owf.ow;
    if (y0 < y1 && x0 == px && x1 == px + TILE && !(px & 1))
        ow_tile16(gba_back + y0 * (SCREEN_W / 2) + (px >> 1), src + (y0 - sy0) * TILE, y1 - y0);
    else if (y0 < y1 && x0 < x1)
        blit_tile(x0, x1, y0, y1, src + (y0 - sy0) * TILE + (x0 - px), TILE);
    *cx0 = x0;
    *cx1 = x1;
}

/* the height a raised cell's top is lifted by (= its front face's rows):
 * blocks 6..14 from ceil_h - floor_h (else BLOCK_H), raised floors
 * 2 * floor_h up to 8; 0 for a flat cell */
static int raise_h(const DoomoCell *c)
{
    if (c->wall)
        return c->ceil_h > c->floor_h ? DOOMO_CLAMP((c->ceil_h - c->floor_h) * 2, 6, 14) : BLOCK_H;
    return c->floor_h > 0 ? DOOMO_MIN(c->floor_h * 2, 8) : 0;
}

/* A completely clipped image and shadow cannot affect the page. Reject
 * those before sorting; z can move an image away from its still-visible
 * shadow, so both rectangles participate in this conservative test. */
static IWRAM_OW_CODE int sprite_visible(const DoomoBillboard *b)
{
    const DoomoImage *img = b->img;
    int s, w, h, cx, fy, x, y;
    if (!img || !img->pix || !img->w || !img->h) return 0;
    s = ow_billboard_q8(b);
    w = ow_scaled_extent(img->w, s);
    h = ow_scaled_extent(img->h, s);
    cx = owf.ox + (int)((b->x >> 16) / UNITS_PER_PX) - owf.scrollx;
    fy = owf.oy + (int)((b->y >> 16) / UNITS_PER_PX) - owf.scrolly;
    x = cx - w / 2;
    DoomoOwContact contact = ow_contact_at(ow_frame_map,b->x >> 16,b->y >> 16);
    y = fy - h - ow_contact_feet(contact,b->z >> 16);
    if (x < owf.ox + owf.ow && x + w > owf.ox &&
        y < owf.oy + owf.oh && y + h > owf.oy) return 1;
    if (b->flags & BB_SHADOW) {
        int half = ow_contact_radius(w/3+1,(b->z >> 16)-contact.floor_z);
        fy -= contact.surface_px;
        if (cx - half < owf.ox + owf.ow && cx + half + 1 > owf.ox &&
            fy - 1 < owf.oy + owf.oh && fy + 1 > owf.oy) return 1;
    }
    return 0;
}

#if defined(GBA_BODY_POSES)
/* This chooser stays in ROM. OVL_OW is already executing, and the raw
 * span helper uses that same group without loading another overlay. */
static ROM_COLD int draw_body_shaded(const DoomoImage *img, int x, int y, const uint8_t *cm)
{
    const uint8_t *bounds, *pixels = gba_body_pose_shades_pixels(img, cm, &bounds);
    DoomoImage lit;
    if (!pixels) return 0;
    lit = *img;
    lit.pix = pixels;
    ow_sprite_spans(&lit, x, y, bounds);
    return 1;
}
#endif

/* Mirrored canonical art uses unlit reversed ROM pixels, so the existing
 * batch applies lighting at the real screen phase. Keep lookup/validation
 * in ROM and preserve the ordinary path for mutable art or absent banks. */
static ROM_COLD void draw_mirrored_sprite(const DoomoImage *img, int x, int y, const uint8_t *cm)
{
    const uint8_t *bounds, *pixels = gba_sprite_mirror_pixels(img, &bounds);
    DoomoImage mirror;
    if (!pixels) { ow_sprite(img, x, y, 1, BB_FLIPX, cm); return; }
    mirror = *img;
    mirror.pix = pixels;
    mirror.uid = 0;                      /* the temporary image is not canonical art */
    if (cm == doomo_art_colormap[15] && (!owf.luts || (!owf.night && !owf.tint_level)))
        ow_sprite_spans(&mirror, x, y, bounds);
    else
        ow_sprite_spans_lit(&mirror, x, y, bounds, cm);
}

/* Fractional scales are uncommon (primarily emotes). Keep the general
 * exact sampler in ROM, not in the tightly budgeted integer ARM blitter.
 * Transparent texels never touch VRAM; opaque index zero is still written.
 * Both bytes of a Mode 4 halfword must be preserved on odd edges. */
static ROM_COLD void ow_sprite_fractional(const DoomoImage *img, int x0, int y0,
                                          int q8, int flags, const uint8_t *cm)
{
    int w, h, a, b, c, d, x, y;
    uint16_t col[SCREEN_W];
    const uint8_t *lc[4] = { cm, cm, cm, cm };
    if (!img || !img->pix || !img->w || !img->h) return;
    w = ow_scaled_extent(img->w, q8);
    h = ow_scaled_extent(img->h, q8);
    a = DOOMO_MAX(x0, owf.ox); b = DOOMO_MIN(x0 + w, owf.ox + owf.ow);
    c = DOOMO_MAX(y0, owf.oy); d = DOOMO_MIN(y0 + h, owf.oy + owf.oh);
    if (a >= b || c >= d) return;
    if (owf.luts) owf_sprite_luts(cm, lc);
    for (x = a; x < b; ++x) {
        unsigned u = ow_scaled_sample((unsigned)(x - x0), img->w, (unsigned)w);
        col[x - a] = (uint16_t)((flags & BB_FLIPX) ? img->w - 1u - u : u);
    }
    for (y = c; y < d; ++y) {
        const uint8_t *src = img->pix +
            ow_scaled_sample((unsigned)(y - y0), img->h, (unsigned)h) * (uint32_t)img->w;
        volatile uint16_t *dst = gba_back + y * (SCREEN_W / 2);
        for (x = a; x < b; ++x) {
            uint32_t v = src[col[x - a]], shift, mask;
            if (!v || ((flags & BB_TRANSLUCENT) && ((x + y) & 1))) continue;
            v = lc[owf.cls[((y & 3) << 2) | (x & 3)]][v];
            shift = (unsigned)(x & 1) * 8u;
            mask = 255u << shift;
            dst[x >> 1] = (uint16_t)((dst[x >> 1] & ~mask) | (v << shift));
        }
    }
}

static IWRAM_OW_CODE void draw_sprite(const DoomoBillboard *b)
{
    const DoomoImage *img = b->img;
    int s, w, h, x0, y0, lvl;
    if (!img || !img->pix || !img->w || !img->h) return;
    s = ow_billboard_q8(b);
    w = ow_scaled_extent(img->w, s);
    h = ow_scaled_extent(img->h, s);
    x0 = owf.ox + (int)((b->x >> 16) / UNITS_PER_PX) - owf.scrollx - w / 2;
    DoomoOwContact contact = ow_contact_at(ow_frame_map,b->x >> 16,b->y >> 16);
    int base_y = owf.oy + (int)((b->y >> 16) / UNITS_PER_PX) - owf.scrolly;
    int fy = base_y - contact.surface_px;
    int half = ow_contact_radius(w/3+1,(b->z >> 16)-contact.floor_z);
    y0 = base_y - h - ow_contact_feet(contact,b->z >> 16);
    lvl = (b->flags & BB_FULLBRIGHT) ? 15 : DOOMO_CLAMP(owf.day_level + b->light, 2, 15);
    if (gba_nodraw == GBA_NODRAW_MEASURE && (b->flags & BB_SHADOW)) {
        /* G5: the canvas estimate; G6: a tile frame shows the billboard
         * as OBJs, only its shadow takes canvas tiles */
        int a0 = DOOMO_MAX(x0 + w / 2 - half, 0), a1 = DOOMO_MIN(x0 + w / 2 + half + 1, SCREEN_W);
        int b0 = DOOMO_MAX(fy - 1, 0), b1 = DOOMO_MIN(fy + 1, SCREEN_H);
        if (a0 < a1 && b0 < b1) cv_note(a0, b0, a1, b1);
    }
    if (b->flags & BB_SHADOW) {
        int cx = x0 + w / 2;
        int a0 = cx - half, a1 = cx + half + 1;
        if (a0 < owf.ox) a0 = owf.ox;
        if (a1 > owf.ox + owf.ow) a1 = owf.ox + owf.ow;
        if (fy >= owf.oy && fy < owf.oy + owf.oh && a0 < a1)
            ow_shade(a0, a1, fy, fy + 1, doomo_colormap[8]);
        a0 = cx - half + 1; a1 = cx + half;
        if (a0 < owf.ox) a0 = owf.ox;
        if (a1 > owf.ox + owf.ow) a1 = owf.ox + owf.ow;
        if (fy - 1 >= owf.oy && fy - 1 < owf.oy + owf.oh && a0 < a1)
            ow_shade(a0, a1, fy - 1, fy, doomo_colormap[8]);
    }
    if (s & 255) {
        ow_sprite_fractional(img, x0, y0, s, b->flags, doomo_colormap[lvl]);
        return;
    }
    s >>= 8;
    /* Static row bounds omit only transparent source pixels. Level 15 of
     * the original palette is identity; every other lighting state uses
     * the same composed class tables as the general sprite kernel. */
    if (s == 1 && !(b->flags & BB_TRANSLUCENT) &&
        !owf.ox && !owf.oy && owf.ow == SCREEN_W && owf.oh == SCREEN_H) {
        uint32_t frame = img->uid - DOOMO_ART_SPR_UID;
        int raw = lvl == 15 && doomo_colormap == doomo_art_colormap && !owf.night && !owf.tint_level;
        if (b->flags & BB_FLIPX)
            draw_mirrored_sprite(img, x0, y0, doomo_colormap[lvl]);
        else if (frame < doomo_art_frame_total && img == &doomo_art_frames[frame] &&
            doomo_art_frame_rows[frame] != DOOMO_ART_ROW_NONE &&
            (uint32_t)doomo_art_frame_rows[frame] + img->h <= doomo_art_row_total) {
            const uint8_t *bounds = &doomo_art_row_bounds[doomo_art_frame_rows[frame]][0];
            if (raw) ow_sprite_spans(img, x0, y0, bounds);
            else ow_sprite_spans_lit(img, x0, y0, bounds, doomo_colormap[lvl]);
        }
#if defined(GBA_BODY_POSES)
        else if ((lvl == 12 || lvl == 14) && !owf.night && !owf.tint_level &&
                 draw_body_shaded(img, x0, y0, doomo_colormap[lvl])) return;
#endif
        else if (raw)
            vid_blit(x0, y0, img, 1, 0, 0);
        else
            ow_sprite(img, x0, y0, s, b->flags, doomo_colormap[lvl]);
    } else
        ow_sprite(img, x0, y0, s, b->flags, doomo_colormap[lvl]);
}

int16_t ow_order[128];          /* billboards by feet y (ow_tiles.c too) */
#define order ow_order

static inline const DoomoCell *cell_at(const DoomoMap *m, int tx, int ty)
{
    if ((unsigned)tx < (unsigned)m->w && (unsigned)ty < (unsigned)m->h)
        return &m->cells[ty * m->w + tx];
    return map_cell_safe(m, tx, ty);
}

const DoomoCell *ow_cell(const DoomoMap *m, int tx, int ty) { return cell_at(m, tx, ty); }
int ow_cell_level(const DoomoCell *c) { return cell_level(c); }

/* G5: the tile mode is for frames that start with a full-screen overworld
 * (canvas_int.h); the engine-test ROM keeps Mode 4 (its test-et CRCs hash
 * the Mode 4 page) */
#if defined(ENGINE_TEST) || (defined(GBA_TILES) && !GBA_TILES)
#define OW_TILES 0                       /* (make TILES=0: Mode 4 only) */
#else
#define OW_TILES 1
#endif

static IWRAM_OW_CODE void ow_draw_m4(const DoomoOverworldView *v, const DoomoMap *m, int ty0, int ty1);

void plat_overworld(const DoomoOverworldView *v)
{
    const DoomoMap *m;
    int ty0, ty1, mode;
    const uint8_t vram_mine = ow_vram_mine;
    if (gba_nodraw == 1 || !v) return;
    view_hold_drop();                           /* (S2-2) its tile slots share the page gaps */
    if (gba_nodraw == GBA_NODRAW_CANVAS) {      /* a second world this frame */
        cv_need_m4();
        if (gba_nodraw == 1) return;
    }
    hold_band_release();                        /* SP5: a held dialogue band borrowed the lit-tile cache */
    gba_big_claim(GBA_BIG_BY_OW);
    m = v->map;
    ow_frame_map = m;
    owf.ox = v->vw > 0 ? v->vx : 0;
    owf.oy = v->vh > 0 ? v->vy : 0;
    owf.ow = v->vw > 0 ? v->vw : SCREEN_W;
    owf.oh = v->vh > 0 ? v->vh : SCREEN_H;
    if (owf.ox < 0) { owf.ow += owf.ox; owf.ox = 0; }
    if (owf.oy < 0) { owf.oh += owf.oy; owf.oy = 0; }
    if (owf.ox + owf.ow > SCREEN_W) owf.ow = SCREEN_W - owf.ox;
    if (owf.oy + owf.oh > SCREEN_H) owf.oh = SCREEN_H - owf.oy;
    /* G5: Mode 0 world + canvas, or Mode 4 (canvas_int.h) */
    mode = cv_ow_begin(OW_TILES && m && owf.ox == 0 && owf.oy == 0 && owf.ow == SCREEN_W &&
                       owf.oh == SCREEN_H && gba_big_fits(GBA_BIG_OW));
    cache_fit(mode != CV_OFF);
    if (owf.ow <= 0 || owf.oh <= 0) return;
    owf.day_level = 5 + DOOMO_CLAMP(v->daylight, 0, 15) * 10 / 15;
    owf.time = v->time;
    if (!m) { plat_rect(owf.ox, owf.oy, owf.ow, owf.oh, PAL_RAMP(RAMP_GRASS, 5)); return; }

    /* Keep the low-level custom-map raster's 0..16 coverage contract, but
     * shade gameplay uniformly using a strength-specific ROM map. A nonzero
     * strength covers all pixels; actual strengths remain in every tile/OBJ
     * cache key so dusk, fog and the invasion pulse still update correctly. */
    {
        int night = v->daylight < 8 ? (8 - v->daylight) * 2 : 0;
        int tint = v->tint > TINT_NONE && v->tint < TINT_COUNT ? v->tint : TINT_NONE;
        int strength = tint ? DOOMO_CLAMP(v->tint_level, 0, 16) : 0;
#if defined(GBA_NOCORE)
        /* The procedural bring-up cartridge intentionally omits generated
         * art. Keep its diagnostic Bayer path and RAM fallback maps; the
         * shipping renderer always requires the uniform ROM tables. */
        owf.night = night;
        owf.night_map = doomo_tintmap[TINT_NIGHT];
        owf.tint_level = strength;
        owf.tint_map = doomo_tintmap[tint];
#else
        owf.night = night ? 16 : 0;
        owf.night_map = palette_tint_blend(TINT_NIGHT, night);
        owf.tint_level = strength ? 16 : 0;
        owf.tint_map = palette_tint_blend(tint, strength);
#endif
        lc.tint_state = (uint32_t)night | ((uint32_t)strength << 5) |
                        ((uint32_t)(strength ? tint : 0) << 10);
    }
    lc.tick++;
    memset(lc.frame_tex, 0, sizeof(lc.frame_tex));
    lc.vfull = 0;
    if (!vram_mine) {
        /* the VRAM copies are gone: no tile in use may point at one (beside
         * a large scratch claim the lower half of the sets is the scene's) */
        OwTile *t = cache[lc.hi], *end = cache[CACHE_SETS];
        for (; t < end; t++) t->vslot = 0;
    }
    ow_vram_mine = 1;

    /* horizontal scroll in 2-pixel steps: every row copy is then halfword
     * aligned with VRAM (DMA / halfword copies, no byte shuffling) */
    owf.ox &= ~1;
    owf.scrollx = ((int)((v->cx >> 16) / UNITS_PER_PX) - owf.ow / 2) & ~1;
    owf.scrolly = (int)((v->cy >> 16) / UNITS_PER_PX) - owf.oh / 2;
    ty0 = (owf.scrolly >= 0 ? owf.scrolly / TILE : (owf.scrolly - TILE + 1) / TILE) - 1;
    ty1 = ty0 + owf.oh / TILE + 4;

    if (mode != CV_OFF) {
        /* the world is BG2 (ow_tiles.c), the billboards go to the canvas */
        if (ow_tiles_world(m)) {
            ow_tiles_sprites(v, ty0, ty1);
            return;
        }
        cv_ow_failed();                         /* this frame is Mode 4 */
    }

    /* Loading stays in ROM: the Mode 4 group never replaces itself or
     * the tile renderer while either is executing in the overlay slot. */
    iwram_ovl_use(OVL_OW);
    ow_draw_m4(v, m, ty0, ty1);
}

/* (roofs, Mode 4) a row's gable-roof lines after its tops and fronts,
 * the tile mode's composites pixel for pixel (ow_tiles.c build): the
 * ridge crease on a lit top's first row under a shaded one, a
 * north-south ridge down a top's first column, the eaves' shadow on a
 * front face's first row. In ROM: the OW overlay has no room. */
typedef struct RoofRun { int x0, x1, y; } RoofRun;

/* One dark row over neighbouring cells: a run is shaded in one call. */
static void roof_run(RoofRun *r, int x0, int x1, int y)
{
    if (r->x0 < r->x1) {
        if (r->x1 == x0 && r->y == y && x0 < x1) { r->x1 = x1; return; }
        ow_shade(r->x0, r->x1, r->y, r->y + 1, doomo_colormap[3]);
    }
    r->x0 = x0; r->x1 = x1; r->y = y;
}

static ROM_COLD void ow_roof_lines(const DoomoMap *m, int txa, int pxa, int ty, int py, uint32_t mask,
                                   const uint8_t *rbits)
{
    const int left = owf.ox, right = owf.ox + owf.ow, top = owf.oy, bottom = owf.oy + owf.oh;
    /* cells with roof bits are inside the map (ow_roof_row) */
    const DoomoCell *c = &m->cells[ty * m->w + txa];
    const int below = ty + 1 < m->h ? m->w : 0;
    RoofRun ridge = { 0, 0, 0 }, eave = { 0, 0, 0 };
    int px, h = 0, ceil = -1, floor = -1;
    /* On any one pixel the order is ridge, trim, eave, as in the tile
     * mode. Lines of different cells never meet, so ridges and eaves wait
     * and are shaded as runs. */
    for (px = pxa; mask; px += TILE, mask >>= 1, c++, rbits++) {
        const DoomoCell *under;
        int rb, y, x0, x1;
        if (!(mask & 1)) continue;
        rb = *rbits;
        if (c->ceil_h != ceil || c->floor_h != floor) {
            ceil = c->ceil_h; floor = c->floor_h;
            h = raise_h(c);
        }
        x0 = DOOMO_MAX(px, left);
        x1 = DOOMO_MIN(px + TILE, right);
        if (x0 >= x1) continue;
        y = py - h;
        if ((rb & OW_ROOF_RIDGE) && y >= top && y < bottom) roof_run(&ridge, x0, x1, y);
        if (rb & (OW_ROOF_CREASE | OW_ROOF_VERGE_W | OW_ROOF_VERGE_E)) {
            const int y0 = DOOMO_MAX(y, top), y1 = DOOMO_MIN(y + TILE, bottom);
            roof_run(&ridge, 0, 0, 0);
            if ((rb & OW_ROOF_CREASE) && px >= left) ow_shade(px, px + 1, y0, y1, doomo_colormap[3]);
            if ((rb & OW_ROOF_VERGE_W) && px >= left) ow_shade(px, px + 1, y0, y1, doomo_colormap[OW_ROOF_TRIM]);
            if ((rb & OW_ROOF_VERGE_E) && px + TILE <= right)
                ow_shade(px + TILE - 1, px + TILE, y0, y1, doomo_colormap[OW_ROOF_TRIM]);
        }
        y = py + TILE - h;       /* the eave line: when the front shows */
        if (y < top || y >= bottom) continue;
        under = below ? c + below : map_cell_safe(m, 0, m->h);
        if ((!under->wall && under->floor_h <= 0) || raise_h(under) < h) roof_run(&eave, x0, x1, y);
    }
    roof_run(&ridge, 0, 0, 0);
    roof_run(&eave, 0, 0, 0);
}

static ROM_COLD void ow_light_levels(uint8_t *lit)
{
    DoomoCell c;
    int i;
    memset(&c, 0, sizeof c);
    for (i = 0; i < 16; i++) {
        c.light = (uint8_t)i;
        lit[i] = (uint8_t)cell_level(&c);
    }
}

static IWRAM_OW_CODE void ow_draw_m4(const DoomoOverworldView *v, const DoomoMap *m, int ty0, int ty1)
{
    int ty, i, n, si, txa, pxa, nt;
    uint32_t rmask[SCREEN_H / TILE + 5];
    OwLuts luts;
    static OwLuts luts_store;
    OwSrcTab src;
    uint8_t lit[16];                          /* cell_level() by the cell's light */
    ow_light_levels(lit);
    ow_src_clear(&src);
    ow_frame_luts_keep(&luts, &luts_store);   /* (G2, V4) the sprites' pixel classes */

    /* ground: every visible cell's lit tile (16-pixel block copies; the
     * clipped edge tiles go through ow_blit). Blocks and raised floors
     * are skipped: their lifted top plus front face cover the whole cell
     * (drawn in the next pass). (G2) One scan of the visible columns per
     * row, through the row's cells: a run of equal cells reuses one tile
     * lookup, and the raised cells are noted (rmask) for the next pass,
     * which then visits only them. The scan covers every row the next
     * pass draws in: a lifted top shows up to 16 px above its cell. */
    txa = owf.scrollx >= 0 ? owf.scrollx / TILE : (owf.scrollx - TILE + 1) / TILE;
    pxa = owf.ox + txa * TILE - owf.scrollx;     /* <= ox, even */
    nt = (owf.ox + owf.ow - pxa + TILE - 1) / TILE;
    {
        const uint8_t *gt = 0;                    /* V11: the tile of the last ground cell, reused for an equal one */
        uint32_t g_key = 1;                       /* its wall (0), texture and height, as in the cell's first word */
        int g_light = -1;
        for (ty = ty0; ty <= ty1; ty++) {
            const int py = owf.oy + ty * TILE - owf.scrolly;
            const int ya = DOOMO_MAX(py, owf.oy), yb = DOOMO_MIN(py + TILE, owf.oy + owf.oh);
            const DoomoCell *row = (unsigned)ty < (unsigned)m->h ? m->cells + ty * m->w : 0;
            uint32_t mask = 0;
            int k, px;
            rmask[ty - ty0] = 0;
            if (py - 16 >= owf.oy + owf.oh || py + TILE <= owf.oy) continue;
            for (k = 0, px = pxa; k < nt; k++, px += TILE) {
                const int tx = txa + k;
                const DoomoCell *c = row && (unsigned)tx < (unsigned)m->w ? row + tx
                                                                         : map_cell_safe(m, tx, ty);
                const uint8_t *t;
                /* Cells are word aligned. The third byte is the ceiling
                 * texture, which the ground does not show. */
                const uint32_t key = *(const uint32_t *)(const void *)c & 0xFF00FFFFu;
                int lvl, x0, x1, run = 1, a, whole;
                /* a block, or a floor above 0 (the top byte, signed) */
                if ((key & 255u) || (int32_t)key >= 0x01000000) { mask |= 1u << k; continue; }
                if (ya >= yb) continue;
                if (key == g_key && c->light == g_light) {
                    t = gt;                       /* same texture, light and height: the same lit tile */
                    /* Only an existing equal-ground hit looks ahead.
                     * Mixed cells keep the original one-tile path. */
                    if (row && tx >= 0) {
                        while (k + run < nt && tx + run < m->w) {
                            const DoomoCell *next = row + tx + run;
                            if ((*(const uint32_t *)(const void *)next & 0xFF00FFFFu) != key ||
                                next->light != g_light) break;
                            run++;
                        }
                    }
                } else {
                    lvl = lit[DOOMO_MIN(c->light, 15)];
                    if ((int32_t)key < 0) lvl -= 3;
                    t = tile_pix(&src, (int)(key >> 8 & 255u), lvl, 0);
                    gt = t; g_key = key; g_light = c->light;
                }
                if (run == 1) {
                    x0 = DOOMO_MAX(px, owf.ox);
                    x1 = DOOMO_MIN(px + TILE, owf.ox + owf.ow);
                    if (x0 == px && x1 == px + TILE)
                        ow_tile16(gba_back + ya * (SCREEN_W / 2) + (px >> 1),
                                  t + (ya - py) * TILE, yb - ya);
                    else
                        blit_tile(x0, x1, ya, yb, t + (ya - py) * TILE + (x0 - px), TILE);
                    continue;
                }
                x0 = DOOMO_MAX(px, owf.ox);
                x1 = DOOMO_MIN(px + run * TILE, owf.ox + owf.ow);
                t += (ya - py) * TILE;
                a = px;
                if (x0 > a) {
                    int end = DOOMO_MIN(a + TILE, x1);
                    blit_tile(x0, end, ya, yb, t + x0 - a, TILE);
                    a += TILE;
                }
                whole = (x1 - a) / TILE;
                if (whole > 0) {
                    if (whole > 1)
                        ow_tile16_run(gba_back + ya * (SCREEN_W / 2) + (a >> 1), t, yb - ya, whole);
                    else {
                        int j;
                        for (j = 0; j < whole; j++)
                            ow_tile16(gba_back + ya * (SCREEN_W / 2) + ((a + j * TILE) >> 1), t, yb - ya);
                    }
                    a += whole * TILE;
                }
                if (a < x1) blit_tile(a, x1, ya, yb, t, TILE);
                k += run - 1;
                px += (run - 1) * TILE;
            }
            rmask[ty - ty0] = mask;
        }
    }

    /* Work time never changes scene visibility. Only an image AND its
     * shadow wholly outside the viewport can leave the stable feet-y
     * order that interleaves billboards with raised terrain. */
    n = 0;
    for (i = 0; v->sprites && i < DOOMO_MIN(v->sprite_count, 128); i++) {
        const DoomoBillboard *sprites = v->sprites;
        const fix16 y = sprites[i].y;
        int j = n;
        if (!sprite_visible(&sprites[i])) continue;
        while (j > 0 && sprites[order[j - 1]].y > y) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = (int16_t)i;
        n++;
    }

    /* raised things row by row, sprites interleaved by their feet */
    si = 0;
    for (ty = ty0; ty <= ty1; ty++) {
        int32_t row_bottom = (int32_t)(ty + 1) * DOOMO_CELL_UNITS;
        int py = owf.oy + ty * TILE - owf.scrolly;
        int sy = py + TILE - 1;   /* contact lines */
        int sy_on = sy >= owf.oy && sy < owf.oy + owf.oh;
        int rx0 = 0, rx1 = 0, cx0, cx1;
        int top_px = 0, top_tex = 0, top_lvl = 0, top_h = 0, top_count = 0;
        uint32_t mask = rmask[ty - ty0];
        uint8_t rbits[32];
        int k;
        const uint32_t roofs = mask ? ow_roof_row(m, txa, ty, mask, rbits) : 0;
        for (k = 0; mask; k++, mask >>= 1) {
            const int tx = txa + k;
            const DoomoCell *c;
            int px = pxa + k * TILE;
            int lvl, h, tex;
            if (!(mask & 1)) continue;
            c = cell_at(m, tx, ty);
            lvl = lit[DOOMO_MIN(c->light, 15)];
            h = raise_h(c);
            tex = c->wall && !c->floor_tex ? c->wall : c->floor_tex;
            /* (roofs) the shaded slope of a gable roof, darker */
            if ((rbits[k] & OW_ROOF_SIDE) == 1) lvl -= OW_ROOF_SHADE;
            /* Reuse the exact values already needed by the front pass.
             * A gap, texture, light or height change ends this top run.
             * Fronts and tops are disjoint within one cell; neighboring
             * columns are disjoint too. Resolve the source only when
             * drawing, after any intervening front-cache allocations. */
            if (top_count && (top_px + top_count * TILE != px || top_tex != tex ||
                              top_lvl != lvl || top_h != h)) {
                draw_tile_run(top_px, py, top_tex, top_lvl + 1, top_h, top_count, &src);
                top_count = 0;
            }
            if (!top_count) {
                top_px = px; top_tex = tex; top_lvl = lvl; top_h = h;
            }
            top_count++;
            /* (G2) a front face the next row's top covers (the cell below is
             * raised at least as high: its top spans rows py + 16 - h' ..
             * py + 32 - h' of this column, h' <= 14, and is drawn after
             * everything in between) is skipped, with its contact line.
             * Whatever lands there meanwhile, this row's sprites included,
             * is overwritten by that opaque top, as before. */
            cx0 = cx1 = 0;
            if (raise_h(cell_at(m, tx, ty + 1)) < h)
                draw_front(px, py, c->wall ? c->wall : c->floor_tex, lit[DOOMO_MIN(c->light, 15)], h, &cx0, &cx1, &src);
            /* this block's contact line joins the run, or flushes it */
            if (cx0 < cx1 && sy_on) {
                if (cx0 != rx1) {
                    if (rx0 < rx1) ow_shade(rx0, rx1, sy, sy + 1, doomo_colormap[3]);
                    rx0 = cx0;
                }
                rx1 = cx1;
            }
        }
        if (top_count)
            draw_tile_run(top_px, py, top_tex, top_lvl + 1, top_h, top_count, &src);
        if (roofs) ow_roof_lines(m, txa, pxa, ty, py, roofs, rbits);
        if (rx0 < rx1)
            ow_shade(rx0, rx1, sy, sy + 1, doomo_colormap[3]);
        while (si < n && (v->sprites[order[si]].y >> 16) < row_bottom) {
            draw_sprite(&v->sprites[order[si]]);
            si++;
        }
    }
    while (si < n) draw_sprite(&v->sprites[order[si++]]);
    ow_frame_luts_end(&luts, &luts_store);
    owf.luts = 0;                    /* the tables die with this frame */
}
