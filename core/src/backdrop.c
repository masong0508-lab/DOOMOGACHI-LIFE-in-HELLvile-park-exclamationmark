/* backdrop.c - the backdrop families, the weak plat_stage_* defaults and the retained stage
 * (owner: SP7; backdrop.h, plat_ext.h; docs/EXORCISM_SPEED.md).
 *
 * The stage keeps, for the last two frames a scene drew with it, the box and key of every
 * layer. A frame drawn into a buffer that holds one of them (plat_stage_begin's info.held)
 * starts from that record: the layers whose key or box changed, the boxes 2D calls covered
 * after that frame's stage_end (info.dirt: dialogue, toasts, hints) and, closed over, every
 * layer that lies on any of those boxes, are the dirty set. The backdrop is put back on the
 * union of their old and new boxes and exactly those layers are drawn, in order. Every other
 * pixel of the buffer already shows what drawing everything would show: same backdrop, same
 * layers in the same places, nothing drawn over them since. A buffer that holds nothing the
 * stage knows, or another backdrop key, is drawn in full (the whole backdrop put back).
 *
 * (G2-EX) A layer declared with stage_layer_clip that did not change but lies on a dirty box is not
 * redrawn whole over its whole box put back (which dragged in every layer that lies on that box):
 * it is drawn only through the pieces of the dirty set in its box, clipped to each (backdrop.h).
 *
 * RAM: two records of STAGE_MAX_LAYERS layers (12 B each), the frame being built, the dirty
 * boxes and the pieces put back, ~1.5 KB, in memory the caller binds (stage_bind: the exorcism's
 * scene scratch, a cache it re-binds when another scene took the scratch); 16 B of .bss here.
 */
#include "doomo/backdrop.h"
#include "doomo/plat_ext.h"
#include "doomo/platform.h"
#include "doomo/fixmath.h"
#include <string.h>

#define WEAK __attribute__((weak))

/* ---- the families --------------------------------------------------------------------- */
extern const DoomoBackdrop exo_church_family;            /* exorcism_gfx.c */

#if !defined(DOOMO_PLATFORM_PS1)
extern const DoomoBackdrop mg_backdrop_family;           /* (S2-4) mg.c: the fair booths */
extern const DoomoBackdrop mg_stamp_family;              /* (S2-4b) mg.c: the fair's stamps */
extern const DoomoBackdrop cook_backdrop_family;         /* (S2-4c) cook_scene.c: the kitchen */
extern const DoomoBackdrop concert_backdrop_family;      /* (G2-CO) concert_gfx.c: the concert stage */
extern const DoomoBackdrop fish_stamp_family;            /* fish_gfx.c: the Fishdex's fish */
extern const DoomoBackdrop lib_stamp_family;             /* lib_common.c: the lobby's books */
int backdrop_family_count(void) { return 7; }
#else
int backdrop_family_count(void) { return 1; }            /* (the PS1 never bakes) */
#endif

const DoomoBackdrop *backdrop_family(int i)
{
#if !defined(DOOMO_PLATFORM_PS1)
    if (i == 1) return &mg_backdrop_family;
    if (i == 2) return &mg_stamp_family;
    if (i == 3) return &cook_backdrop_family;
    if (i == 4) return &concert_backdrop_family;
    if (i == 5) return &fish_stamp_family;
    if (i == 6) return &lib_stamp_family;
#endif
    return i == 0 ? &exo_church_family : NULL;
}

/* ---- weak platform defaults: no kept backdrop ------------------------------------------- */
WEAK int plat_stage_begin(int id, uint32_t key, void (*draw)(uint32_t key), PlatStageInfo *info)
{
    (void)id; (void)key; (void)draw; (void)info;
    return 0;
}
WEAK void plat_stage_restore(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
WEAK void plat_stage_end(void) {}
#if !defined(DOOMO_PLATFORM_PS1)
WEAK int plat_stage_stamp(int id, uint32_t key, int x, int y) { (void)id; (void)key; (void)x; (void)y; return 0; }
WEAK void plat_stage_restore_list(const int16_t *xywh, int n, int dx, int dy)
{
    for (; n > 0; n--, xywh += 4) plat_stage_restore(xywh[0] + dx, xywh[1] + dy, xywh[2], xywh[3]);
}
#endif
WEAK void plat_clip(int x0, int y0, int x1, int y1) { (void)x0; (void)y0; (void)x1; (void)y1; }
WEAK void plat_clip_end(void) {}
WEAK int plat_clip_list(const int16_t (*r)[4], int n) { (void)r; (void)n; return 0; }

/* ---- the stage ------------------------------------------------------------------------ */
typedef struct { int16_t x0, y0, x1, y1; uint32_t key; } SLayer;     /* box: [x0, x1) x [y0, y1) */
typedef struct {
    uint32_t serial, bkey;
    int16_t  bid;
    uint8_t  n, pad;
    uint32_t clip;                /* bit i: layer i may be drawn clipped (stage_layer_clip) */
    SLayer   l[STAGE_MAX_LAYERS];
} SRec;

#define DIRTY_MAX 40
#define PIECE_MAX 48
#define SOLID_MAX 14
typedef struct {
    SRec rec[2];                  /* the last two frames drawn with the stage   */
    SRec cur;                     /* this frame                                 */
    PlatStageInfo info;
    int16_t d[DIRTY_MAX][4];      /* boxes put back                             */
    int16_t pc[PIECE_MAX][4];     /* the disjoint pieces the dirty set is cut into (what was restored) */
    struct { int16_t b[4], layer; } solid[SOLID_MAX];     /* the opaque boxes of this frame's layers (stage_solid) */
    int nsolid;
    StageLitter *litter;          /* this frame's (stage_litter_add) */
    uint32_t clip_mask;           /* the layers to draw that are drawn through pieces (in the bound memory: no .bss) */
    int nd, npc;
    int16_t run_a, run_b;         /* the pieces the layer being drawn is cut to now: pc[run_a .. run_b) (stage_clip_open) */
} SMem;
/* the bound memory (the caller's: the exorcism's scene scratch) and the per-frame state */
static SMem *M;
static struct {
    uint32_t draw_mask;           /* layers to draw this frame                  */
    StageStats st;
    int8_t on;                    /* plat_stage_begin said yes                  */
} S;
#define SS (*M)

DOOMO_STATIC_ASSERT(STAGE_MAX_LAYERS <= 32, stage_mask_fits);

uint32_t stage_mem_bytes(void) { return (uint32_t)sizeof(SMem); }

void stage_bind(void *mem)
{
    M = (SMem *)mem;
    if (M) memset(M, 0, sizeof(*M));
    memset(&S, 0, sizeof(S));
}

void stage_reset(void)
{
    if (M) memset(M, 0, sizeof(*M));
    memset(&S, 0, sizeof(S));
}

int stage_begin(int id, uint32_t key, void (*draw)(uint32_t key))
{
    S.on = 0;
    S.draw_mask = 0xFFFFFFFFu;
    S.st.drawn = S.st.restored = S.st.clipped = 0;
    S.st.full = 1;
    S.st.retained = 0;
    if (!M) return 0;
    SS.cur.n = 0;
    SS.cur.clip = 0;
    SS.clip_mask = 0;
    SS.npc = 0;
    SS.nsolid = 0;
    SS.run_a = SS.run_b = 0;
    SS.litter = NULL;
    SS.cur.bid = (int16_t)id;
    SS.cur.bkey = key;
    SS.cur.serial = 0;
    memset(&SS.info, 0, sizeof(SS.info));
    if (plat_draw_skipped()) return 0;
    if (!plat_stage_begin(id, key, draw, &SS.info)) return 0;
    S.on = 1;
    SS.cur.serial = SS.info.serial;
    S.st.retained = 1;
    return 1;
}

static void layer_set(int i, int x, int y, int w, int h, uint32_t key, int clip)
{
    SLayer *l;
    int W = plat_screen_w(), H = plat_screen_h();
    if (!S.on || i < 0 || i >= STAGE_MAX_LAYERS) return;
    while (SS.cur.n <= i) {                     /* layers skipped in between draw nothing */
        l = &SS.cur.l[SS.cur.n++];
        l->x0 = l->y0 = l->x1 = l->y1 = 0;
        l->key = 0;
    }
    l = &SS.cur.l[i];
    l->key = key;
    if (clip) SS.cur.clip |= 1u << i;
    else SS.cur.clip &= ~(1u << i);
    if (w <= 0 || h <= 0) { l->x0 = l->y0 = l->x1 = l->y1 = 0; return; }
    l->x0 = (int16_t)DOOMO_CLAMP(x, 0, W);
    l->y0 = (int16_t)DOOMO_CLAMP(y, 0, H);
    l->x1 = (int16_t)DOOMO_CLAMP(x + w, 0, W);
    l->y1 = (int16_t)DOOMO_CLAMP(y + h, 0, H);
    if (l->x0 >= l->x1 || l->y0 >= l->y1) l->x0 = l->y0 = l->x1 = l->y1 = 0;
}

void stage_layer(int i, int x, int y, int w, int h, uint32_t key) { layer_set(i, x, y, w, h, key, 0); }
void stage_layer_clip(int i, int x, int y, int w, int h, uint32_t key) { layer_set(i, x, y, w, h, key, 1); }

void stage_solid(int i, int x, int y, int w, int h)
{
    int16_t *b;
    if (!S.on || SS.nsolid >= SOLID_MAX || w <= 0 || h <= 0) return;
    SS.solid[SS.nsolid].layer = (int16_t)i;
    b = SS.solid[SS.nsolid++].b;
    b[0] = (int16_t)x; b[1] = (int16_t)y; b[2] = (int16_t)(x + w); b[3] = (int16_t)(y + h);
}

static int empty(const SLayer *l) { return l->x0 >= l->x1 || l->y0 >= l->y1; }

static int hits(int x0, int y0, int x1, int y1, const int16_t b[4])
{
    return x0 < b[2] && x1 > b[0] && y0 < b[3] && y1 > b[1];
}

static int hits_dirty(int x0, int y0, int x1, int y1)
{
    int i;
    for (i = 0; i < SS.nd; i++)
        if (hits(x0, y0, x1, y1, SS.d[i])) return 1;
    return 0;
}

/* add a box to the dirty set (a box inside one already there adds nothing; one that overlaps
 * a box so much that their bounding box is barely bigger joins it: a moving layer's old and
 * new boxes; a full set becomes the whole screen) */
static void add_dirty(int x0, int y0, int x1, int y1)
{
    int i;
    if (x0 >= x1 || y0 >= y1) return;
    for (i = 0; i < SS.nd; i++) {
        int16_t *b = SS.d[i];
        int ux0, uy0, ux1, uy1;
        if (b[0] <= x0 && b[1] <= y0 && b[2] >= x1 && b[3] >= y1) return;
        if (x0 > b[2] || x1 < b[0] || y0 > b[3] || y1 < b[1]) continue;   /* apart (touching joins) */
        ux0 = DOOMO_MIN(x0, b[0]); uy0 = DOOMO_MIN(y0, b[1]);
        ux1 = DOOMO_MAX(x1, b[2]); uy1 = DOOMO_MAX(y1, b[3]);
        if ((int32_t)(ux1 - ux0) * (uy1 - uy0) * 4 <=
            ((int32_t)(x1 - x0) * (y1 - y0) + (int32_t)(b[2] - b[0]) * (b[3] - b[1])) * 5) {
            /* (the union is at most a quarter more than the two) */
            b[0] = (int16_t)ux0; b[1] = (int16_t)uy0; b[2] = (int16_t)ux1; b[3] = (int16_t)uy1;
            return;
        }
    }
    if (SS.nd >= DIRTY_MAX) {
        SS.nd = 1;
        SS.d[0][0] = 0; SS.d[0][1] = 0;
        SS.d[0][2] = (int16_t)plat_screen_w(); SS.d[0][3] = (int16_t)plat_screen_h();
        return;
    }
    SS.d[SS.nd][0] = (int16_t)x0; SS.d[SS.nd][1] = (int16_t)y0;
    SS.d[SS.nd][2] = (int16_t)x1; SS.d[SS.nd][3] = (int16_t)y1;
    SS.nd++;
}

/* Cut the dirty set into disjoint pieces whose union it is, every pixel in one piece (SS.pc): the
 * rows are cut into bands at every box edge, in each band the spans of the boxes that cover it are
 * merged, and a span that has the same columns as a piece ending where its band starts continues that
 * piece. Returns the number of pieces, -1 when there are more than PIECE_MAX; *area is their area. */
static int build_pieces(int32_t *area)
{
    int16_t ys[2 * DIRTY_MAX], sp[DIRTY_MAX][2];
    int ny = 0, i, j, k, n, np = 0;
    *area = 0;
    for (i = 0; i < SS.nd; i++) {
        ys[ny++] = SS.d[i][1];
        ys[ny++] = SS.d[i][3];
    }
    for (i = 1; i < ny; i++)                       /* sort the edges */
        for (j = i; j > 0 && ys[j - 1] > ys[j]; j--) { int16_t t = ys[j]; ys[j] = ys[j - 1]; ys[j - 1] = t; }
    for (k = 0; k + 1 < ny; k++) {
        int y0 = ys[k], y1 = ys[k + 1];
        if (y0 >= y1) continue;
        for (i = 0, n = 0; i < SS.nd; i++) {        /* boxes covering the band, by x0 */
            if (SS.d[i][1] > y0 || SS.d[i][3] < y1) continue;
            for (j = n; j > 0 && sp[j - 1][0] > SS.d[i][0]; j--) { sp[j][0] = sp[j - 1][0]; sp[j][1] = sp[j - 1][1]; }
            sp[j][0] = SS.d[i][0];
            sp[j][1] = SS.d[i][2];
            n++;
        }
        for (i = 0; i < n;) {                        /* merged spans */
            int x0 = sp[i][0], x1 = sp[i][1];
            for (i++; i < n && sp[i][0] <= x1; i++) x1 = DOOMO_MAX(x1, sp[i][1]);
            for (j = np - 1; j >= 0; j--)            /* the piece above, same columns, ends here */
                if (SS.pc[j][3] == y0 && SS.pc[j][0] == x0 && SS.pc[j][2] == x1) break;
            if (j >= 0) { SS.pc[j][3] = (int16_t)y1; continue; }
            if (np >= PIECE_MAX) return -1;
            SS.pc[np][0] = (int16_t)x0; SS.pc[np][1] = (int16_t)y0;
            SS.pc[np][2] = (int16_t)x1; SS.pc[np][3] = (int16_t)y1;
            np++;
        }
    }
    for (j = 0; j < np; j++) *area += (int32_t)(SS.pc[j][2] - SS.pc[j][0]) * (SS.pc[j][3] - SS.pc[j][1]);
    return np;
}

static int same_layer(const SLayer *a, const SLayer *b)
{
    return a->key == b->key && a->x0 == b->x0 && a->y0 == b->y0 && a->x1 == b->x1 && a->y1 == b->y1;
}

/* the dirty box of the changed clippable layer i, without what lies under a solid box of a layer above it that did not
 * change (cut where the rest is still a box); 1 if something was cut off. A trimmed layer is not marked as drawn: if any
 * of it is left, it lies on the dirty set and is drawn through the pieces like an unchanged clippable layer. */
static int add_trimmed(int i, const SLayer *l)
{
    int k, x0 = l->x0, y0 = l->y0, x1 = l->x1, y1 = l->y1, cut = 0;
    for (k = 0; k < SS.nsolid && x0 < x1 && y0 < y1; k++) {
        const int16_t *b = SS.solid[k].b;
        if (SS.solid[k].layer <= i || !hits(x0, y0, x1, y1, b)) continue;
        if (b[0] <= x0 && b[2] >= x1) {
            if (b[1] <= y0) { y0 = b[3]; cut = 1; }
            else if (b[3] >= y1) { y1 = b[1]; cut = 1; }
        } else if (b[1] <= y0 && b[3] >= y1) {
            if (b[0] <= x0) { x0 = b[2]; cut = 1; }
            else if (b[2] >= x1) { x1 = b[0]; cut = 1; }
        }
    }
    /* a ring around a solid box that hides at least half of it (the host's aura): four strips */
    for (k = 0; k < SS.nsolid && x0 < x1 && y0 < y1; k++) {
        const int16_t *b = SS.solid[k].b;
        int bx0, by0, bx1, by1;
        if (SS.solid[k].layer <= i || !hits(x0, y0, x1, y1, b)) continue;
        bx0 = DOOMO_MAX(b[0], x0); by0 = DOOMO_MAX(b[1], y0); bx1 = DOOMO_MIN(b[2], x1); by1 = DOOMO_MIN(b[3], y1);
        if ((int32_t)(bx1 - bx0) * (by1 - by0) * 2 < (int32_t)(x1 - x0) * (y1 - y0)) continue;
        add_dirty(x0, y0, x1, by0);
        add_dirty(x0, by1, x1, y1);
        add_dirty(x0, by0, bx0, by1);
        add_dirty(bx1, by0, x1, by1);
        return 1;
    }
    add_dirty(x0, y0, x1, y1);
    return cut;
}

static const SRec *held_record(void)
{
    int i;
    if (!SS.info.held) return NULL;
    for (i = 0; i < 2; i++)
        if (SS.rec[i].serial == SS.info.held && SS.rec[i].bid == SS.cur.bid) return &SS.rec[i];
    return NULL;
}

/* the whole screen is put back and every layer is drawn in full */
static void resolve_full(void)
{
    plat_stage_restore(0, 0, plat_screen_w(), plat_screen_h());
    S.draw_mask = 0xFFFFFFFFu;
    SS.clip_mask = 0;
    SS.npc = 0;
    S.st.full = 1;
    S.st.restored = 1;
    S.st.drawn = SS.cur.n;
}

void stage_resolve(void)
{
    const SRec *old;
    int i, n, changed, np;
    int32_t area;
    int W = plat_screen_w(), H = plat_screen_h();
    if (!S.on) return;
    SS.nd = 0;
    SS.npc = 0;
    old = held_record();
    if (!old || old->bkey != SS.cur.bkey) {
        /* nothing known about this buffer, or another backdrop: all of it */
        resolve_full();
        return;
    }
    S.st.full = 0;
    n = DOOMO_MAX(SS.cur.n, old->n);
    S.draw_mask = 0;
    SS.clip_mask = 0;
    for (i = np = 0; i < SS.nsolid; i++) {           /* only the layers that did not change hide anything (add_trimmed) */
        int s = SS.solid[i].layer;
        if (s < old->n && s < SS.cur.n && same_layer(&old->l[s], &SS.cur.l[s])) SS.solid[np++] = SS.solid[i];
    }
    SS.nsolid = np;
    add_dirty(SS.info.dx0, SS.info.dy0, SS.info.dx1, SS.info.dy1);
    for (i = 0; i < n; i++) {
        static const SLayer none = { 0, 0, 0, 0, 0 };
        const SLayer *a = i < old->n ? &old->l[i] : &none, *b = i < SS.cur.n ? &SS.cur.l[i] : &none;
        if (same_layer(a, b)) continue;
        if (SS.nsolid && i < SS.cur.n && ((SS.cur.clip >> i) & 1u)) {
            int cut = !empty(a) && add_trimmed(i, a);
            if (!empty(b)) cut |= add_trimmed(i, b);
            if (!cut) S.draw_mask |= 1u << i;
            continue;
        }
        if (i < SS.cur.n) S.draw_mask |= 1u << i;
        if (!empty(a)) add_dirty(a->x0, a->y0, a->x1, a->y1);
        if (!empty(b)) add_dirty(b->x0, b->y0, b->x1, b->y1);
    }
    /* close over: a layer on a dirty box is drawn again, over a clean backdrop under its whole box
     * (its shading must not land twice), so its box is dirty too. A layer that may be clipped
     * (stage_layer_clip) does not widen the dirty set: it is drawn only inside it, below. */
    do {
        changed = 0;
        for (i = 0; i < SS.cur.n; i++) {
            const SLayer *b = &SS.cur.l[i];
            if (((S.draw_mask >> i) & 1u) || empty(b) || ((SS.cur.clip >> i) & 1u)) continue;
            if (!hits_dirty(b->x0, b->y0, b->x1, b->y1)) continue;
            S.draw_mask |= 1u << i;
            add_dirty(b->x0, b->y0, b->x1, b->y1);
            changed = 1;
        }
    } while (changed);
    /* when most of the screen is dirty anyway, one full restore (whole rows: the fastest copy) and
     * every layer beat many partial ones */
    np = build_pieces(&area);
    if (np < 0 || area * 20 >= (int32_t)W * H * 17) {
        resolve_full();
        return;
    }
    for (i = 0; i < SS.cur.n; i++) {
        const SLayer *b = &SS.cur.l[i];
        if (((S.draw_mask >> i) & 1u) || empty(b) || !((SS.cur.clip >> i) & 1u)) continue;
        if (!hits_dirty(b->x0, b->y0, b->x1, b->y1)) continue;
        S.draw_mask |= 1u << i;
        SS.clip_mask |= 1u << i;
    }
    SS.npc = np;
    for (i = 0; i < np; i++)
        plat_stage_restore(SS.pc[i][0], SS.pc[i][1], SS.pc[i][2] - SS.pc[i][0], SS.pc[i][3] - SS.pc[i][1]);
    S.st.restored = (uint8_t)DOOMO_MIN(np, 255);
    for (i = 0; i < SS.cur.n; i++) {
        S.st.drawn = (uint8_t)(S.st.drawn + ((S.draw_mask >> i) & 1u));
        S.st.clipped = (uint8_t)(S.st.clipped + ((SS.clip_mask >> i) & 1u));
    }
}

int stage_draw(int i)
{
    if (!S.on || i < 0 || i >= STAGE_MAX_LAYERS) return 1;
    return (int)((S.draw_mask >> i) & 1u);
}

/* the pieces a layer is drawn through: those of the dirty set that lie in its box, cut to it. 0 when
 * the layer is drawn once as usual (not drawn clipped, or one piece holds its whole box) */
int stage_clip_n(int i)
{
    const SLayer *b;
    int k, n = 0;
    if (!S.on || i < 0 || i >= SS.cur.n || !((SS.clip_mask >> i) & 1u)) return 0;
    b = &SS.cur.l[i];
    for (k = 0; k < SS.npc; k++) {
        const int16_t *p = SS.pc[k];
        if (!hits(b->x0, b->y0, b->x1, b->y1, p)) continue;
        if (p[0] <= b->x0 && p[1] <= b->y0 && p[2] >= b->x1 && p[3] >= b->y1) return 0;
        n++;
    }
    return n;
}

void stage_clip_get(int i, int k, int16_t r[4])
{
    const SLayer *b;
    int j;
    r[0] = r[1] = r[2] = r[3] = 0;
    if (!S.on || i < 0 || i >= SS.cur.n) return;
    b = &SS.cur.l[i];
    for (j = 0; j < SS.npc; j++) {
        const int16_t *p = SS.pc[j];
        if (!hits(b->x0, b->y0, b->x1, b->y1, p) || k-- > 0) continue;
        r[0] = (int16_t)DOOMO_MAX(p[0], b->x0); r[1] = (int16_t)DOOMO_MAX(p[1], b->y0);
        r[2] = (int16_t)DOOMO_MIN(p[2], b->x1); r[3] = (int16_t)DOOMO_MIN(p[3], b->y1);
        return;
    }
}

/* ---- litter (backdrop.h) ---------------------------------------------------------------- */
WEAK int plat_page_box(int x, int y, int w, int h, uint8_t *pix, int put)
{
    (void)x; (void)y; (void)w; (void)h; (void)pix; (void)put;
    return 0;
}

void stage_litter_undo(StageLitter l[2])
{
    int i, k, at;
    if (!S.on || !SS.info.held) return;
    for (i = 0; i < 2; i++) {
        if (l[i].serial != SS.info.held) continue;
        for (k = l[i].n - 1, at = l[i].used; k >= 0; k--) {                /* (backwards: two may overlap) */
            at -= l[i].b[k].w * l[i].b[k].h;
            plat_page_box(l[i].b[k].x, l[i].b[k].y, l[i].b[k].w, l[i].b[k].h, l[i].pix + at, 1);
        }
    }
}

int stage_litter_add(StageLitter l[2], int x, int y, int w, int h)
{
    StageLitter *c;
    int x1 = DOOMO_MIN(x + w, plat_screen_w()), y1 = DOOMO_MIN(y + h, plat_screen_h());
    if (!S.on) return 1;                       /* (a full frame is drawn every time) */
    x = DOOMO_MAX(x, 0); y = DOOMO_MAX(y, 0);
    if (x >= x1 || y >= y1) return 0;
    w = x1 - x; h = y1 - y;
    c = SS.litter;
    if (!c) {
        c = SS.litter = l[0].serial <= l[1].serial ? &l[0] : &l[1];        /* the older */
        c->serial = SS.cur.serial;
        c->n = c->used = 0;
    }
    if (c->n >= LITTER_BOXES || c->used + w * h > LITTER_PIX) return 0;
    if (!plat_page_box(x, y, w, h, c->pix + c->used, 0)) return 0;
    c->b[c->n].x = (int16_t)x; c->b[c->n].y = (int16_t)y;
    c->b[c->n].w = (uint8_t)w; c->b[c->n].h = (uint8_t)h;
    c->n++;
    c->used = (int16_t)(c->used + w * h);
    return 1;
}

/* the pieces of layer i go to the front of the list (they are disjoint: their order says nothing) */
int stage_clip_open(int i)
{
    const SLayer *b;
    int k, n = stage_clip_n(i), at = 0;
    if (n <= 0) return 0;
    b = &SS.cur.l[i];
    for (k = 0; k < SS.npc; k++) {
        if (!hits(b->x0, b->y0, b->x1, b->y1, SS.pc[k])) continue;
        if (k != at) {
            int16_t t[4];
            memcpy(t, SS.pc[at], sizeof(t));
            memcpy(SS.pc[at], SS.pc[k], sizeof(t));
            memcpy(SS.pc[k], t, sizeof(t));
        }
        at++;
    }
    SS.run_a = 0;
    SS.run_b = (int16_t)at;
    return plat_clip_list((const int16_t (*)[4])SS.pc, at) ? 1 : at;
}

void stage_clip_pass(int k, int n)
{
    if (n == 1 && SS.run_b > 1) return;              /* (one pass through the whole list) */
    SS.run_a = (int16_t)k;
    SS.run_b = (int16_t)(k + 1);
    plat_clip(SS.pc[k][0], SS.pc[k][1], SS.pc[k][2], SS.pc[k][3]);
}

void stage_clip_close(void)
{
    if (M) SS.run_a = SS.run_b = 0;
    plat_clip_end();
}

int stage_clip_wants(int x0, int y0, int x1, int y1)
{
    int k;
    if (!S.on || SS.run_a >= SS.run_b) return 1;
    for (k = SS.run_a; k < SS.run_b; k++)
        if (hits(x0, y0, x1, y1, SS.pc[k])) return 1;
    return 0;
}

void stage_end(void)
{
    int slot;
    if (!S.on) return;
    plat_stage_end();
    /* keep this frame's record in place of the older of the two */
    slot = SS.rec[0].serial <= SS.rec[1].serial ? 0 : 1;
    SS.rec[slot] = SS.cur;
    S.on = 0;
}

void stage_stats(StageStats *s)
{
    if (s) *s = S.st;
}
