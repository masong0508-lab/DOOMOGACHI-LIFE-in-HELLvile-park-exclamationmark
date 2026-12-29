/* obj.c - plat_image_xform through affine OBJs, and the OAM shadow
 * (owner: S1; postfx.h, docs/design/story/SPEC.md sec.7 S1, R18, C7.4-C7.8).
 *
 * A squashed hero actor (sx/sy != 1.0) becomes one 8bpp affine OBJ,
 * double-size, scaled about its bottom-centre anchor: the bitmap renderer
 * never pays for the scale. The rules (C7):
 *   - up to OBJ_XF_SLOTS squash OBJs per frame, in call order; any more,
 *     and images that do not fit 64x64 or use IMG_SHADOW / IMG_SILHOUETTE,
 *     draw unsquashed into the bitmap (plat_image);
 *   - never while a 3D view runs (r3d owns OBJ VRAM then, C7.4): a frame
 *     with a plat_view3d now or one frame ago draws unsquashed;
 *   - OBJs sit above the whole mode-4 bitmap, so a squash OBJ may only be
 *     shown if nothing drawn LATER in the frame covers its box (the
 *     dialogue box, the HUD, a neighbour, an iris). Slots follow the call
 *     order. A slot's first frame is a probe: the image is drawn unsquashed
 *     into the bitmap and the bitmap under its box is checksummed right
 *     after and again before the flip. Unchanged: the following frames use
 *     the OBJ (still checked every frame). Changed (or the shared bbox
 *     accumulator reports a later rect over it): the slot stays in the
 *     bitmap, unsquashed, until the caller has not used it for 15 frames.
 *     A cover that appears while an OBJ is up costs one frame with the
 *     OBJ in front, never a frame without the actor;
 *   - shake and zoom (postfx.c) are composed into each OBJ's position and
 *     matrix at the flip, so the OBJ moves with the bitmap.
 * VRAM: 4 KB per slot from 0x06014000 (tiles 512..1023), uploaded only
 * when the image changes. OAM: entries 0..3 + affine groups 0..3, through
 * a 16-entry own shadow (128 B), DMA'd in the vblank of the flip.
 *
 * G6: the overworld billboards of a tile frame (ow_obj.c) are OBJs too:
 * OAM entries 16..127, built at the flip into a buffer on video_flip's
 * stack (obj_bb_buffer) and DMA'd with the rest (OAM keeps them until the
 * next flip); tiles in the parts of the same VRAM that no squash slot /
 * figure holds (region k = slot k's 4 KB, reserved while the slot is not
 * free; obj_bb_reserved). A slot that must upload into its region while a
 * billboard there is still on screen draws unsquashed for that frame
 * (bb_region_take).
 *
 * Option C (docs/STUDIO_30FPS_PLAN.md section 11): the Music Studio's choir (up to 25 chibis of 16x24) are OBJs too,
 * plat_stage_obj below. They take the whole 16 KB of OBJ VRAM (25 x 512 B from tile 512), so they only run while
 * every squash slot and figure is free, and they keep the squash slots / figures / billboards out of it while
 * they are up (stg_hold). The core decides which singers may be sprites, so no cover check is made here.
 *
 * RAM: 128 B shadow + 4 x 24 B slots + 14 B of .bss and .data; the choir: 25 x 8 B + 100 B of keys + 384 B (EWRAM).
 */
#include "postfx.h"
#include "canvas_int.h"
#include <doomo/ui.h>

#define OBJ_VRAM      ((vu16 *)0x06014000)
#define SLOT_BYTES    4096u
#define SLOT_TILE(k)  (512 + (k) * (int)(SLOT_BYTES / 32u))
#define SAMPLE_STEP_Y 2

typedef struct {
    uint32_t key;              /* uploaded image: (uid or pix) ^ sampled content */
    uint32_t sum;              /* bitmap checksum under the box at issue time   */
    int16_t  ax, cy;           /* OBJ centre before the post transform          */
    int16_t  pa, pd;           /* image matrix (8.8, inverse scale)             */
    uint8_t  bx, by, bw, bh;   /* the scaled image's screen box (clipped)       */
    uint8_t  shape, size;      /* OBJ shape / size codes                        */
    uint8_t  state;            /* S_* | M_* (this frame's mode) << 4            */
    uint8_t  idle;             /* frames since the caller last used the slot    */
} XfSlot;                      /* 24 B */
enum { S_FREE, S_PROBE, S_SHOW, S_BAD };               /* the slot's state      */
enum { M_NONE, M_PROBE, M_OBJ };                       /* this frame            */
#define ST(x)    ((x)->state & 15)
#define MODE(x)  ((x)->state >> 4)
#define SET_ST(x, st, m) ((x)->state = (uint8_t)((st) | ((m) << 4)))
#define IDLE_FREE 15

static uint16_t own_shadow[OBJ_SHADOW_N * 4] __attribute__((aligned(4)));
static uint16_t *shadow = own_shadow;
static uint8_t  shadow_n = OBJ_SHADOW_N;
static uint8_t  slots_used, any_shown, bb_n, bb_n_last;
static uint16_t *bb_buf;                 /* G6: the flip's buffer, entries 16.. */
static XfSlot   xs[OBJ_XF_SLOTS];

/* ---- option C: the choir as OBJs ------------------------------------------------------------------------- */
#define STG_N        16                       /* SONG_SINGERS on the GBA (song.h) */
#define STG_TILE(k)  (512 + (k) * 16)         /* 16x32 8bpp = 512 B = 16 tile units of 32 B */
#define STG_HOLD     15                       /* frames the VRAM stays ours after the last frame that showed them */
#define STG_ENT      64                       /* chibis 25 + mouths 25 + notes 25 would be 75; at most 13 + 13 sing: 64 is plenty */
#define STG_MINI0    (STG_N * 16)             /* the minis' tiles follow the chibis' (units of 32 B): kind k at + 2k */
EWRAM_BSS static struct { int16_t x, y; uint8_t slot; uint8_t mini; } stg[STG_ENT];   /* this frame's list, in call order */
EWRAM_BSS static uint32_t stg_mkey[STAGE_MINI_KINDS];                  /* uploaded 64 bytes' checksum + 1, 0 = nothing */
EWRAM_BSS static uint32_t stg_key[STG_N];                              /* uploaded (uid, variant), 0 = nothing */
EWRAM_BSS static uint8_t stg_pix[16 * 24] __attribute__((aligned(4))); /* the baked image */
EWRAM_BSS static uint16_t stg_dbg[10];       /* diagnostics: begin calls, why not (4), ok, frames emitted, lost, dropped, sprites */
static uint8_t stg_n, stg_hold, stg_now;      /* entries this frame; frames of VRAM still ours; begin said 1 this frame */

static void stg_forget(void)
{
    int i;
    for (i = 0; i < STG_N; i++) stg_key[i] = 0;
    for (i = 0; i < STAGE_MINI_KINDS; i++) stg_mkey[i] = 0;
}

/* the OBJ size table: shape 0 square, 1 wide, 2 tall; size 0..3 */
static const uint8_t obj_w[3][4] = { { 8, 16, 32, 64 }, { 16, 32, 32, 64 }, { 8, 8, 16, 32 } };
static const uint8_t obj_h[3][4] = { { 8, 16, 32, 64 }, { 8, 8, 16, 32 }, { 16, 32, 32, 64 } };

void obj_init(void)
{
    int i;
    vu16 *oam = (vu16 *)MEM_OAM;
    for (i = 0; i < 128; i++) { oam[i * 4] = 0x0200; oam[i * 4 + 1] = 0; oam[i * 4 + 2] = 0; }
    for (i = 0; i < OBJ_SHADOW_N; i++) { own_shadow[i * 4] = 0x0200; own_shadow[i * 4 + 1] = 0; own_shadow[i * 4 + 2] = 0; own_shadow[i * 4 + 3] = 0; }
}

void obj_set_shadow(uint16_t *buf, int n)
{
    int i;
    if (!buf || n <= 0) { buf = own_shadow; n = OBJ_SHADOW_N; }
    if (n > 128) n = 128;
    /* entries the new shadow does not cover go hidden in OAM (G6: and
     * the billboards, which only the own shadow shows) */
    for (i = n; i < DOOMO_MAX(shadow_n, OBJ_SHADOW_N + bb_n_last); i++) ((vu16 *)MEM_OAM)[i * 4] = 0x0200;
    bb_n_last = 0;
    shadow = buf;
    shadow_n = (uint8_t)n;
}

uint16_t *obj_shadow(int *n) { if (n) *n = shadow_n; return shadow; }
int obj_active(void) { return any_shown; }

/* smallest OBJ that holds w x h */
static int pick_size(int w, int h, uint8_t *shape, uint8_t *size)
{
    int best = -1, s, z, area = 1 << 30;
    for (s = 0; s < 3; s++)
        for (z = 0; z < 4; z++)
            if (obj_w[s][z] >= w && obj_h[s][z] >= h && obj_w[s][z] * obj_h[s][z] < area) {
                area = obj_w[s][z] * obj_h[s][z];
                *shape = (uint8_t)s; *size = (uint8_t)z;
                best = 1;
            }
    return best > 0;
}

static uint32_t content_hash(const DoomoImage *img)
{
    uint32_t h = 2166136261u, n = (uint32_t)img->w * img->h, i, step = n / 61u + 1u;
    for (i = 0; i < n; i += step) h = (h ^ img->pix[i]) * 16777619u;
    return h ^ n;
}

/* the image, bottom-centred in a W x H box, as 8bpp 1D-mapped tiles */
static void upload(int k, const DoomoImage *img, int W, int H)
{
    stg_forget();                              /* option C: the choir's tiles may be here */
    vu16 *dst = OBJ_VRAM + (uint32_t)k * (SLOT_BYTES / 2u);
    int ox = (W - img->w) / 2, oy = H - img->h, tx, ty, r, c;
    for (ty = 0; ty < H / 8; ty++)
        for (tx = 0; tx < W / 8; tx++)
            for (r = 0; r < 8; r++) {
                int sy = ty * 8 + r - oy;
                const uint8_t *row = (sy >= 0 && sy < img->h) ? img->pix + (uint32_t)sy * img->w : NULL;
                for (c = 0; c < 8; c += 2) {
                    int sx = tx * 8 + c - ox;
                    uint16_t lo = 0, hi = 0;
                    if (row) {
                        if (sx >= 0 && sx < img->w) lo = row[sx];
                        if (sx + 1 >= 0 && sx + 1 < img->w) hi = row[sx + 1];
                    }
                    *dst++ = (uint16_t)(lo | (hi << 8));
                }
            }
}

/* checksum of the back page under a box (every other row, 2 px a read) */
static uint32_t box_sum(int x, int y, int w, int h)
{
    uint32_t s = 0x9E3779B9u;
    int yy, xx, x0 = x >> 1, x1 = (x + w + 1) >> 1;
    if (gba_nodraw == GBA_NODRAW_CANVAS) {
        /* G5: a tile frame - the pixels the screen will show (canvas over
         * world), the same values a Mode 4 page holds */
        for (yy = y; yy < y + h; yy += SAMPLE_STEP_Y)
            for (xx = x0; xx < x1; xx++)
                s = (s << 5) + s + (cv_read_px(2 * xx, yy) | (cv_read_px(2 * xx + 1, yy) << 8));
        return s;
    }
    for (yy = y; yy < y + h; yy += SAMPLE_STEP_Y) {
        const uint16_t *row = gba_back + yy * (SCREEN_W / 2);
        for (xx = x0; xx < x1; xx++) s = (s << 5) + s + row[xx];
    }
    return s;
}

static void draw_unsquashed(int ax, int ay, const DoomoImage *img, int sx_q8, int sy_q8,
                            int flags, uint8_t color)
{
    int asx = sx_q8 < 0 ? -sx_q8 : sx_q8, s = ((asx + sy_q8) / 2 + 128) >> 8;
    s = DOOMO_CLAMP(s, 1, 4);
    if (sx_q8 < 0) flags ^= IMG_FLIPX;
    plat_image(ax - (int)img->w * s / 2, ay - (int)img->h * s, img, s, flags, color);
}

static void set_box(XfSlot *x, int ax, int ay, const DoomoImage *img, int asx, int sy_q8)
{
    int x0 = ax - (img->w * asx) / 512 - 1, x1 = ax + (img->w * asx + 511) / 512 + 1;
    int y0 = ay - (img->h * sy_q8 + 255) / 256 - 1, y1 = ay + 1;
    x0 = DOOMO_CLAMP(x0, 0, SCREEN_W); x1 = DOOMO_CLAMP(x1, 0, SCREEN_W);
    y0 = DOOMO_CLAMP(y0, 0, SCREEN_H); y1 = DOOMO_CLAMP(y1, 0, SCREEN_H);
    x->bx = (uint8_t)x0; x->by = (uint8_t)y0;
    x->bw = (uint8_t)(x1 - x0); x->bh = (uint8_t)(y1 - y0);
    x->sum = (x->bw > 0 && x->bh > 0) ? box_sum(x0, y0, x->bw, x->bh) : 0;
}

void plat_image_xform(int ax, int ay, const DoomoImage *img, int sx_q8, int sy_q8,
                      int flags, uint8_t color)
{
    int asx, k, W, H, st;
    XfSlot *x;
    uint32_t key;
    if (gba_nodraw == 1 || !img || !img->pix || !img->w || !img->h || sx_q8 == 0 || sy_q8 <= 0) return;
    pn_nokeep();                               /* G7: an OBJ is not a panel's pixels */
    asx = sx_q8 < 0 ? -sx_q8 : sx_q8;
    if (flags & IMG_FLIPX) sx_q8 = -sx_q8;
    flags &= ~IMG_FLIPX;
    if (stg_now || stg_hold) {                 /* option C: the choir has the OBJ VRAM; no slot is taken */
        draw_unsquashed(ax, ay, img, sx_q8, sy_q8, flags, color);
        return;
    }
    if (slots_used >= OBJ_XF_SLOTS) { draw_unsquashed(ax, ay, img, sx_q8, sy_q8, flags, color); return; }
    k = slots_used++;                          /* every call keeps its slot: identity = call order */
    x = &xs[k];
    x->idle = 0;
    st = ST(x);
    if ((asx == 256 && sy_q8 == 256) || st == S_BAD ||
        (flags & (IMG_SHADOW | IMG_SILHOUETTE)) || img->w > 64 || img->h > 64 ||
        gba_frames - gba_objvram_r3d_frame() <= 1u || asx > 512 || sy_q8 > 512 ||
        asx < 32 || sy_q8 < 32 || !pick_size(img->w, img->h, &x->shape, &x->size)) {
        draw_unsquashed(ax, ay, img, sx_q8, sy_q8, flags, color);
        SET_ST(x, st, M_NONE);
        return;
    }
    if (st == S_FREE) {                        /* probe: bitmap now, OBJ from the next frame */
        draw_unsquashed(ax, ay, img, sx_q8, sy_q8, flags, color);
        set_box(x, ax, ay, img, asx, sy_q8);
        SET_ST(x, S_PROBE, M_PROBE);
        return;
    }
    W = obj_w[x->shape][x->size];
    H = obj_h[x->shape][x->size];
    if (gba_objvram_claim(OBJV_OBJ) != OBJV_OBJ) {           /* r3d's tiles were there */
        int j;
        for (j = 0; j < OBJ_XF_SLOTS; j++) xs[j].key = 0;
    }
    key = (img->uid ? img->uid : (uint32_t)(uintptr_t)img->pix) * 2654435761u;
    key ^= content_hash(img) ^ ((uint32_t)W << 8) ^ (uint32_t)H;
    key |= 1u;                                 /* 0 = nothing uploaded */
    if (x->key != key && bb_region_take(k)) {   /* G6: a billboard is still shown there */
        draw_unsquashed(ax, ay, img, sx_q8, sy_q8, flags, color);
        SET_ST(x, st, M_NONE);
        return;
    }
    if (x->key != key) {
        upload(k, img, W, H);
        x->key = key;
    }
    /* matrix: texture = centre + M^-1 (screen - centre) */
    x->pa = (int16_t)(65536 / sx_q8);
    x->pd = (int16_t)(65536 / sy_q8);
    x->ax = (int16_t)ax;
    x->cy = (int16_t)(ay - (H * sy_q8) / 512);
    set_box(x, ax, ay, img, asx, sy_q8);
    SET_ST(x, S_SHOW, M_OBJ);
}

/* hide entry i (keeps its attr3: an affine group may live there) */
static void hide(int i) { if (i < shadow_n) shadow[i * 4] = 0x0200; }

/* ---- pinned figures (title) ---------------------------------------------
 * plat_figure_obj(): a 48x80 figure as five 8bpp OBJs (32x64, 16x32 x2,
 * 32x16, 16x16 = 3840 B of tiles), in the VRAM of squash slots 2 and 3
 * (the title never squashes). Uploaded only when the image changes; OAM
 * entries 4..13; hidden on any frame the caller did not ask for them. */
#define FIG_N 2
#define FIG_ENT0 4
static const uint8_t fig_part[5][6] = {      /* x, y, w, h, shape, size */
    { 0, 0, 32, 64, 2, 3 }, { 32, 0, 16, 32, 2, 2 }, { 32, 32, 16, 32, 2, 2 },
    { 0, 64, 32, 16, 1, 2 }, { 32, 64, 16, 16, 0, 1 }
};
static struct { const uint8_t *pix; uint32_t uid; int16_t x, y; uint8_t used, up; } fig[FIG_N];   /* up: in the last flip */

static void fig_upload(int k, const DoomoImage *img)
{
    int part, tile = SLOT_TILE(2) + k * 120;     /* 3840 B = 120 tiles of 32 B */
    stg_forget();
    for (part = 0; part < 5; part++) {
        const uint8_t *pp = fig_part[part];
        vu16 *dst = (vu16 *)0x06010000 + (uint32_t)tile * 16u;
        int tx, ty, r, c;
        for (ty = 0; ty < pp[3] / 8; ty++)
            for (tx = 0; tx < pp[2] / 8; tx++)
                for (r = 0; r < 8; r++) {
                    const uint8_t *row = img->pix + (uint32_t)(pp[1] + ty * 8 + r) * img->w + pp[0] + tx * 8;
                    for (c = 0; c < 8; c += 2) *dst++ = (uint16_t)(row[c] | (row[c + 1] << 8));
                }
        tile += pp[2] * pp[3] / 32;
    }
    xs[2].key = xs[3].key = 0;                  /* their VRAM is ours now */
}

int plat_figure_obj(int k, int x, int y, const DoomoImage *img)
{
    if (k < 0 || k >= FIG_N || !img || !img->pix || img->w != 48 || img->h != 80) return 0;
    pn_nokeep();                               /* G7 */
    if (shadow != own_shadow || gba_frames - gba_objvram_r3d_frame() <= 1u || slots_used > 2 || stg_now || stg_hold) return 0;
    if (gba_objvram_claim(OBJV_OBJ) != OBJV_OBJ) {           /* r3d's tiles were there */
        fig[0].pix = fig[1].pix = NULL;
        xs[0].key = xs[1].key = 0;
    }
    if (fig[k].pix != img->pix || fig[k].uid != img->uid) {
        if (bb_region_take(2) | bb_region_take(3)) return 0;   /* G6: billboards still shown */
        fig_upload(k, img);
        fig[k].pix = img->pix;
        fig[k].uid = img->uid;
    }
    fig[k].x = (int16_t)x;
    fig[k].y = (int16_t)y;
    fig[k].used = 1;
    return 1;
}

static void fig_pre_flip(void)
{
    int k, part;
    for (k = 0; k < FIG_N; k++) {
        int tile = SLOT_TILE(2) + k * 120;
        if (!fig[k].used && !fig[k].up) { fig[k].pix = NULL; continue; }     /* (its entries are hidden) */
        fig[k].up = fig[k].used;
        for (part = 0; part < 5; part++) {
            const uint8_t *pp = fig_part[part];
            uint16_t *e = shadow + (FIG_ENT0 + k * 5 + part) * 4;
            int ox = fig[k].x + pp[0], oy = fig[k].y + pp[1];
            if (!fig[k].used || ox <= -pp[2] || ox >= SCREEN_W || oy <= -pp[3] || oy >= SCREEN_H) {
                e[0] = 0x0200;
            } else {
                e[0] = (uint16_t)((oy & 0xFF) | 0x2000 | (pp[4] << 14));
                e[1] = (uint16_t)((ox & 0x1FF) | (pp[5] << 14));
                e[2] = (uint16_t)tile;
                any_shown = 1;
            }
            tile += pp[2] * pp[3] / 32;
        }
        if (!fig[k].used) fig[k].pix = NULL;    /* re-upload when back */
        fig[k].used = 0;
    }
}

/* ---- option C: plat_stage_obj_begin / plat_stage_obj / the entries (platform.h) --------------------------- */
static void stg_diag(int why)
{
    char b[96];
    stg_dbg[why]++;
    if ((stg_dbg[0]++ & 127) == 127) {         /* every 128th call: one line in the harness log */
        doomo_snprintf(b, sizeof(b), "stg: calls %d gate %d slots %d region %d ok %d emit %d lost %d drop %d spr %d",
                       stg_dbg[0], stg_dbg[1], stg_dbg[2], stg_dbg[3], stg_dbg[4], stg_dbg[5], stg_dbg[6], stg_dbg[7], stg_dbg[8]);
        plat_log(b);
    }
}

int plat_stage_obj_begin(void)
{
    int dx, dy, s, cx, cy, k;
    stg_n = 0;
    stg_now = 0;
    if (gba_nodraw != 0 || shadow != own_shadow || gba_frames - gba_objvram_r3d_frame() <= 1u ||
        postfx_xform(&dx, &dy, &s, &cx, &cy)) {              /* the shake / zoom would move the bitmap, not the OBJs */
        stg_diag(1);
        return 0;
    }
    if (!stg_hold) {                                         /* first frame: the VRAM must be free */
        if (slots_used || fig[0].pix || fig[1].pix) { stg_diag(2); return 0; }
        for (k = 0; k < OBJ_XF_SLOTS; k++) if (ST(&xs[k]) != S_FREE) { stg_diag(2); return 0; }
        if (bb_region_take(0) | bb_region_take(1) | bb_region_take(2) | bb_region_take(3)) { stg_diag(3); return 0; }
    }
    if (gba_objvram_claim(OBJV_OBJ) != OBJV_OBJ) {           /* r3d's tiles were there */
        stg_forget();
        for (k = 0; k < OBJ_XF_SLOTS; k++) xs[k].key = 0;
    }
    pn_nokeep();                                             /* G7: an OBJ is not a panel's pixels */
    stg_now = 1;
    stg_diag(4);
    return 1;
}

int plat_stage_obj(int slot, int x, int y, const DoomoImage *img, int variant, const DoomoPatch *patch, int npatch)
{
    uint32_t key;
    if (!stg_now || stg_n >= STG_ENT || (unsigned)slot >= (unsigned)STG_N || !img || !img->pix || img->w != 16 ||
        img->h != 24 || (unsigned)variant > 3u)
        return 0;
    key = ((img->uid ? img->uid : ((uint32_t)(uintptr_t)img->pix | 0x80000000u)) << 2 | (uint32_t)variant) + 1u;
    if (stg_key[slot] != key) {
        vu16 *dst = OBJ_VRAM + (uint32_t)slot * 256u;        /* 512 B per slot */
        int ty, r, c;
        plat_stage_bake(stg_pix, img, patch, npatch);
        for (ty = 0; ty < 4; ty++)                           /* 2 x 4 tiles, 1D mapped; the image bottom-aligned */
            for (c = 0; c < 2; c++)
                for (r = 0; r < 8; r++) {
                    int sy = ty * 8 + r - 8, j;
                    const uint8_t *row = sy >= 0 ? stg_pix + sy * 16 + c * 8 : NULL;
                    for (j = 0; j < 8; j += 2) *dst++ = row ? (uint16_t)(row[j] | (row[j + 1] << 8)) : 0;
                }
        stg_key[slot] = key;
    }
    stg[stg_n].x = (int16_t)x;
    stg[stg_n].y = (int16_t)y;
    stg[stg_n].slot = (uint8_t)slot;
    stg[stg_n].mini = 0;
    stg_n++;
    return 1;
}

int plat_stage_mini(int kind, int x, int y, const uint8_t *pix)
{
    uint32_t h;
    int i;
    if (!stg_now || stg_n >= STG_ENT || (unsigned)kind >= (unsigned)STAGE_MINI_KINDS || !pix) return 0;
    /* the picture of a kind never changes shape, only its colours: four sampled bytes tell (no 64 byte hash a call) */
    h = ((uint32_t)pix[3] | (uint32_t)pix[8] << 8 | (uint32_t)pix[18] << 16 | (uint32_t)pix[9] << 24) + 1u;
    if (stg_mkey[kind] != h) {                               /* 8x8 8bpp = 64 B, 2 tile units */
        vu16 *dst = OBJ_VRAM + (uint32_t)(STG_MINI0 + kind * 2) * 16u;
        for (i = 0; i < 64; i += 2) *dst++ = (uint16_t)(pix[i] | (pix[i + 1] << 8));
        stg_mkey[kind] = h;
    }
    stg[stg_n].x = (int16_t)x;
    stg[stg_n].y = (int16_t)y;
    stg[stg_n].slot = (uint8_t)kind;
    stg[stg_n].mini = 1;
    stg_n++;
    return 1;
}

/* the choir's entries go behind the billboards' in buf, the LAST call at the lowest entry (in front); returns how
 * many were written. Nothing at all on a frame whose post transform is on or whose VRAM another owner took. */
static int stg_emit(uint16_t *buf, int room, int have, int vram_lost)
{
    int j, e = 0, n = stg_n;
    if (vram_lost && (stg_hold || stg_n)) { stg_forget(); stg_hold = 0; stg_dbg[6]++; }
    if (have || vram_lost || n > room) { if (n) stg_dbg[7]++; n = 0; }
    if (n) { stg_dbg[5]++; stg_dbg[8] = (uint16_t)(stg_dbg[8] + n); }
    for (j = 0; j < n; j++) {
        uint16_t *o = buf + (n - 1 - j) * 4;
        int ox = stg[j].x, oy = stg[j].y - (stg[j].mini ? 0 : 8);       /* a chibi OBJ is 32 tall, the image its lower 24 rows */
        int ow = stg[j].mini ? 8 : 16, oh = stg[j].mini ? 8 : 32;
        if (ox <= -ow || ox >= SCREEN_W || oy <= -oh || oy >= SCREEN_H) { o[0] = 0x0200; o[1] = o[2] = o[3] = 0; e++; continue; }
        if (stg[j].mini) {
            o[0] = (uint16_t)((oy & 0xFF) | 0x2000);                      /* 256 colours, square */
            o[1] = (uint16_t)(ox & 0x1FF);                                /* 8 x 8 */
            o[2] = (uint16_t)(512 + STG_MINI0 + stg[j].slot * 2);
        } else {
            o[0] = (uint16_t)((oy & 0xFF) | 0x2000 | (2 << 14));          /* 256 colours, tall */
            o[1] = (uint16_t)((ox & 0x1FF) | (2 << 14));                  /* 16 x 32 */
            o[2] = (uint16_t)STG_TILE(stg[j].slot);                       /* priority 0 */
        }
        o[3] = 0;
        e++;
    }
    if (n) stg_hold = STG_HOLD;
    else if (stg_hold && --stg_hold == 0) stg_forget();               /* the VRAM is for the others again */
    return e;
}

void obj_pre_flip(void)
{
    int k, dx, dy, s, cx, cy, have = postfx_xform(&dx, &dy, &s, &cx, &cy);
    int bx0, by0, bx1, by1, bb = postfx_bbox(&bx0, &by0, &bx1, &by1);
    int vram_lost = gba_objvram_owner() != OBJV_OBJ;          /* r3d ran after us */
    any_shown = 0;
    for (k = 0; k < OBJ_XF_SLOTS; k++) {
        XfSlot *x = &xs[k];
        int W, H, px, py, pa, pd, ox, oy, m = MODE(x), covered;
        uint16_t *e = shadow + k * 4;
        if (k >= slots_used) {                 /* not used this frame */
            if (x->idle < 255) x->idle++;
            SET_ST(x, x->idle >= IDLE_FREE ? S_FREE : ST(x), M_NONE);
            if (ST(x) == S_FREE) x->key = 0;   /* G6: billboards may use its VRAM now */
            hide(k);
            continue;
        }
        if (m == M_NONE) { hide(k); continue; }
        covered = (x->bw > 0 && box_sum(x->bx, x->by, x->bw, x->bh) != x->sum) ||
                  (bb && bx0 < x->bx + x->bw && bx1 > x->bx && by0 < x->by + x->bh && by1 > x->by);
        SET_ST(x, covered ? S_BAD : S_SHOW, M_NONE);
        if (m == M_PROBE || (m == M_OBJ && vram_lost)) {      /* drawn in the bitmap */
            if (vram_lost) x->key = 0;
            hide(k);
            continue;
        }
        /* M_OBJ: shown this frame even if a cover just appeared (the
         * actor never vanishes; the bitmap takes over next frame) */
        W = obj_w[x->shape][x->size];
        H = obj_h[x->shape][x->size];
        px = x->ax; py = x->cy; pa = x->pa; pd = x->pd;
        if (have) {                            /* compose the shake / zoom */
            px = cx + (s * (px - cx)) / 256 + dx;
            py = cy + (s * (py - cy)) / 256 + dy;
            pa = pa * 256 / s;
            pd = pd * 256 / s;
        }
        ox = px - W;                           /* double-size box: 2W x 2H */
        oy = py - H;
        if (ox <= -2 * W || ox >= SCREEN_W || oy <= -2 * H || oy >= SCREEN_H) { hide(k); continue; }
        e[0] = (uint16_t)((oy & 0xFF) | 0x0100 | 0x0200 | 0x2000 | (x->shape << 14));
        e[1] = (uint16_t)((ox & 0x1FF) | (k << 9) | (x->size << 14));
        e[2] = (uint16_t)SLOT_TILE(k);
        /* affine group k: PA..PD in the attr3 of entries 4k..4k+3 */
        shadow[(k * 4 + 0) * 4 + 3] = (uint16_t)pa;
        shadow[(k * 4 + 1) * 4 + 3] = 0;
        shadow[(k * 4 + 2) * 4 + 3] = 0;
        shadow[(k * 4 + 3) * 4 + 3] = (uint16_t)pd;
        any_shown = 1;
    }
    bb_n = 0;
    if (shadow == own_shadow) fig_pre_flip();
    /* G6: the billboard OBJs of a tile frame (none for Mode 4 or another
     * shadow), and the last flip's other entries hidden */
    if (shadow == own_shadow && bb_buf) {
        int i;
        bb_n = (uint8_t)bb_emit(bb_buf, cv.mode != CV_OFF);
        bb_n = (uint8_t)(bb_n + stg_emit(bb_buf + bb_n * 4, OBJ_BB_ENT_N - bb_n, have, vram_lost));   /* option C: after the billboards */
        for (i = bb_n; i < bb_n_last; i++) bb_buf[i * 4] = 0x0200;
    } else {
        bb_emit(NULL, 0);
        stg_emit(NULL, 0, 1, 0);          /* no buffer: nothing shown, the hold still runs down */
    }
    stg_n = 0;
    stg_now = 0;
    slots_used = 0;
}

void obj_bb_buffer(uint16_t *buf)
{
    bb_buf = buf;
}

/* G6: the VRAM regions (bit k = squash slot k's 4 KB) billboards may not use */
uint32_t obj_bb_reserved(void)
{
    uint32_t m = 0;
    int k;
    for (k = 0; k < OBJ_XF_SLOTS; k++)
        if (ST(&xs[k]) != S_FREE) m |= 1u << k;
    if (fig[0].pix || fig[1].pix) m |= 12u;
    if (stg_hold) m |= 15u;                  /* option C: the choir's 12.8 KB */
    return m;
}

static uint8_t was_shown;

/* after obj_pre_flip: neither this frame nor the last one shows an OBJ */
int obj_idle(void)
{
    return !any_shown && !was_shown && !bb_n && !bb_n_last;
}

void obj_vblank(void)
{
    if (any_shown || was_shown) dma3_copy32((void *)MEM_OAM, shadow, (uint32_t)shadow_n * 2u);
    was_shown = any_shown;
    /* G6: the billboards' entries (OAM keeps them until the next flip) */
    if (shadow == own_shadow && bb_buf) {
        int n = DOOMO_MAX(bb_n, bb_n_last);
        if (n) dma3_copy32((void *)((vu16 *)MEM_OAM + OBJ_SHADOW_N * 4), bb_buf, (uint32_t)n * 2u);
        bb_n_last = bb_n;
    }
}
