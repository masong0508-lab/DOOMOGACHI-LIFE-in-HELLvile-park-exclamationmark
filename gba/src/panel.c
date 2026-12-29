/* panel.c - retained panels (G7; platform.h plat_panel_begin, owner: gba;
 * docs/GBA.md section 4b).
 *
 * Mode 4 draws every frame into the back page while the front page shows
 * the last one. A panel the core draws with the same id, rect and key as
 * on the last frame is therefore still in the front page, pixel for
 * pixel: plat_panel_end() of a kept frame copies its body from the front
 * page into the back page (pn_rows, ARM in IWRAM: a DMA per row), after
 * the core has drawn the panel's drop shadows over the new picture. Its
 * body is what the first frame it is drawn on filled with plat_rect and
 * straight plat_line: those rects are kept as a list (one that lies inside
 * a rect already in it is skipped). Text, images and checkers lie on that
 * body (the platform.h rule; core/tests/test_panel.c checks the adopted
 * panels pixel by pixel on the native platform, which keeps panels the
 * same way), and shading is not body (the core shades again on a kept
 * frame). Not kept: a panel with plat_clear, a squash OBJ, a figure OBJ,
 * a rect outside its own rect, or more rects than the pool holds.
 *
 * A kept panel is valid only on the frame right after the one that showed
 * it, from the page that frame was shown from, and only if nothing drawn
 * after it on that frame touched its rect outside its hole: while a panel
 * is drawn, put back or shown, gba_nodraw is GBA_NODRAW_PANEL, so later 2D
 * calls that can touch pn_box (the shown panels' bounding box) take their
 * slow path (vid_route, canvas.c) and are checked here; once nothing is
 * left to watch the fast path is back. A panel missed twice in a row (it
 * changes or is drawn over on every frame) is drawn uncaptured for 2, 4,
 * then 8 frames between tries. Tile frames (section 6b), skipped ticks and
 * the harness's expect-text never keep: they draw (or skip) as before.
 *
 * RAM: the panel table (PANEL_COUNT x 20 B; 12 since SP8: the combat HUD) and the 80-rect
 * pool (320 B) in EWRAM;
 * pn_rows copies each rectangular band with one entry to resident IWRAM.
 */
#include "gba_plat.h"
#include "canvas_int.h"
#include "hcmd.h"
#include "panel_union.h"

int ui_corner_bands(int r, const uint8_t **len, const uint8_t **in);   /* ui_raster.c: a round rect's corner rows */

#define PN_POOL 80
DOOMO_STATIC_ASSERT(PANEL_COUNT <= 16, panels_fit_the_shown_mask);
DOOMO_STATIC_ASSERT(PN_POOL <= 255, pool_index_fits);

enum { PN_LIVE = 1, PN_KEEP = 2, PN_SPOILED = 4, PN_PAGE1 = 8, PN_SOLID = 16, PN_BODY = 32, PN_BOTH = 64 };
typedef struct {
    uint32_t key;
    int16_t  x, y;                 /* the rect as passed            */
    uint8_t  w, h;
    uint8_t  flags;                /* PN_*; PN_PAGE1: it is in page 1 */
    uint8_t  miss_wait;            /* captures in a row not kept (low 4 bits),
                                      frames to draw it uncaptured (high 4) */
    uint8_t  r0, nr;               /* its rects in the pool         */
    uint8_t  hx0, hy0, hx1, hy1;   /* the hole, clipped              */
    uint16_t serial;               /* pn_flips after the frame that showed it */
} Pn;                              /* 20 B */

static Pn       pn[PANEL_COUNT];
static PnRect   pool[PN_POOL];
static uint8_t  pool_n;
static int8_t   cap = -1;          /* panel being drawn             */
static int8_t   put = -1;          /* kept panel, its shading drawn */
static uint8_t  nest;              /* begin calls inside a panel     */
static uint8_t  suspended;         /* I10: drawing into the shown page: no panel is kept, captured or put back */
static uint16_t shown;             /* bit i: panel i shown this frame */
static int8_t   shown_page = -1;   /* the page the last flip showed, -1 tiles */
static uint16_t flips;             /* Mode 4 flips                   */
uint8_t pn_op;                     /* PN_OP_* of the 2D call routing now */
/* the box a 2D call must touch to concern a panel: the shown panels'
 * bounding box, the whole screen while one is drawn or put back
 * (video_loops.s plat_rect tests it before taking the slow path) */
int32_t pn_box[4];
/* A proven clear rectangle inside the objective's redraw hole. No shown
 * unspoiled panel has body pixels here. x1 == 0 disables the shortcut. */
int32_t pn_hole[4];
/* The box of the panels box_of (0: not known), for the next time that they are the shown ones. */
static int32_t box_was[4];
static uint16_t box_of;

/* ---- the fight display's panels stay in the page --------------------------
 * The 3D view leaves out the rows that these three hide (DoomoView3D.cover). A page is drawn into again two frames
 * later, so once a panel is in both pages (PN_BOTH), the one being drawn still holds it. plat_panel_end() then puts
 * back only the rects that the view may have drawn on: the rounded corners' rows. What the core draws between the view
 * and the panels is watched like what it draws over a shown panel, and a panel it touches comes back whole. The gun
 * and the paws are cut at the rows left out instead (video.c gba_blit_weapon). */
enum { PN_STAY0 = PANEL_COMBAT_FACE, PN_STAYN = 3 };
const uint8_t (*pn_around)[2];     /* the rows this frame's view left out (by 4-px column), NULL: none */
static uint16_t stays;             /* bit i: this page still holds panel i, all but its rest */
static uint32_t rest[PN_STAYN];    /* bit k: the panel's rect k is not wholly in rows left out */
uint32_t pn_stay_test[3];          /* (gba/harness --check-panels) [0] set: compare; [1] panels compared; [2] wrong */

static int clipx(int v) { return v < 0 ? 0 : v > SCREEN_W ? SCREEN_W : v; }
static int clipy(int v) { return v < 0 ? 0 : v > SCREEN_H ? SCREEN_H : v; }

/* Lowest shown ID, for a nonzero 16-bit mask. ARM7 has no CTZ instruction:
 * bound the search without a helper call, lookup table or runtime storage. */
static inline unsigned first_shown(unsigned m)
{
    unsigned id = 0;
    if (!(m & 255u)) { m >>= 8; id += 8; }
    if (!(m & 15u)) { m >>= 4; id += 4; }
    if (!(m & 3u)) { m >>= 2; id += 2; }
    return id + ((m & 1u) == 0);
}

/* ---- the rect list ---------------------------------------------------- */
/* drop panel i's rects from the pool (the panels after it move down) */
static void pool_free(int id)
{
    Pn *p = &pn[id];
    int i, r0 = p->r0, n = p->nr;
    if (!n) return;
    memmove(pool + r0, pool + r0 + n, (size_t)(pool_n - r0 - n) * sizeof(PnRect));
    pool_n = (uint8_t)(pool_n - n);
    for (i = 0; i < PANEL_COUNT; i++)
        if (pn[i].nr && pn[i].r0 > r0) pn[i].r0 = (uint8_t)(pn[i].r0 - n);
    p->nr = 0;
    p->r0 = 0;
}

static void nokeep(void)
{
    if (cap >= 0) pn[cap].flags &= (uint8_t)~PN_KEEP;
}

/* a body rect of the capture, whatever is in the list already */
static void add_band(Pn *p, int x0, int y0, int x1, int y1)
{
    PnRect *r = &pool[pool_n];
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (!(p->flags & PN_KEEP) || y0 >= y1) return;
    if (pool_n >= PN_POOL) { nokeep(); return; }
    pool_n++;
    p->nr++;
    r->x0 = (uint8_t)x0; r->y0 = (uint8_t)y0; r->x1 = (uint8_t)x1; r->y1 = (uint8_t)y1;
}

/* a body rect of the capture: skipped when it lies on the list's */
static void add_rect(Pn *p, int x0, int y0, int x1, int y1)
{
    PnRect *r;
    int i, row = y0, end;
    if (!(p->flags & PN_KEEP) || x0 >= x1 || y0 >= y1) return;
    /* The rounded outline is recorded as horizontal bands. An inset fill
     * can straddle two or more of them and still add no body pixels. */
    do {
        end = row;
        for (i = 0, r = pool + p->r0; i < p->nr; i++, r++) {
            if (r->x0 <= x0 && r->x1 >= x1 && r->y0 <= row && r->y1 > end) {
                end = r->y1;
                if (end >= y1) return;
            }
        }
        if (end == row) break;
        row = end;
    } while (row < y1);
    add_band(p, x0, y0, x1, y1);
}

/* a panel is drawn or put back: every 2D call is watched (slow path) */
static void box_screen(void)
{
    pn_hole[2] = 0;                /* every capture/put call must be observed */
    if (gba_nodraw == 0) gba_nodraw = GBA_NODRAW_PANEL;
    pn_box[0] = 0; pn_box[1] = 0; pn_box[2] = SCREEN_W; pn_box[3] = SCREEN_H;
}

/* the bounding box of the shown panels and of those that stay in the page (none: an empty box); within: only of those
 * that touch this one */
static void box_shown(const Pn *within)
{
    int x0 = SCREEN_W, y0 = SCREEN_H, x1 = 0, y1 = 0;
    const Pn *hole = &pn[PANEL_OW_OBJECTIVE];
    int clear = !suspended && (shown & (1u << PANEL_OW_OBJECTIVE)) &&
                !(hole->flags & PN_SPOILED) && hole->hx0 < hole->hx1 && hole->hy0 < hole->hy1;
    unsigned m = shown | stays;
    /* the same panels as last time (one of them has just been put back): the same box */
    if (!within && m == box_of && m) {
        memcpy(pn_box, box_was, sizeof(box_was));
        pn_hole[2] = 0;
        return;
    }
    /* Visit shown panels in ascending order without scanning absent IDs. */
    for (; m; m &= m - 1u) {
        const Pn *p = &pn[first_shown(m)];
        if (p->flags & PN_SPOILED) continue;
        if (within && (p->x >= within->x + within->w || p->x + p->w <= within->x ||
                       p->y >= within->y + within->h || p->y + p->h <= within->y)) continue;
        /* Use the same conservative body test as pn_route. A different
         * panel touching this hole must contain it in its own hole too. */
        if (clear && p != hole && hole->hx1 > p->x && hole->hx0 < p->x + p->w &&
            hole->hy1 > p->y && hole->hy0 < p->y + p->h &&
            !(hole->hx0 >= p->hx0 && hole->hx1 <= p->hx1 &&
              hole->hy0 >= p->hy0 && hole->hy1 <= p->hy1)) clear = 0;
        x0 = DOOMO_MIN(x0, clipx(p->x)); y0 = DOOMO_MIN(y0, clipy(p->y));
        x1 = DOOMO_MAX(x1, clipx(p->x + p->w)); y1 = DOOMO_MAX(y1, clipy(p->y + p->h));
    }
    if (x0 >= x1 || y0 >= y1) {
        x0 = y0 = x1 = y1 = 0;
        /* nothing left to watch: the 2D calls' fast path again */
        if (gba_nodraw == GBA_NODRAW_PANEL) gba_nodraw = 0;
    }
    pn_box[0] = x0; pn_box[1] = y0; pn_box[2] = x1; pn_box[3] = y1;
    if (clear) {
        pn_hole[0] = hole->hx0; pn_hole[1] = hole->hy0;
        pn_hole[2] = hole->hx1; pn_hole[3] = hole->hy1;
    } else pn_hole[2] = 0;
    /* (the objective strip's hole follows more than the set of panels) */
    if (!within) {
        box_of = x1 > 0 && !((shown | stays) >> PANEL_OW_OBJECTIVE & 1u) ? (uint16_t)(shown | stays) : 0;
        memcpy(box_was, pn_box, sizeof(box_was));
    }
}

/* ---- routing: every 2D call while panels are up (vid_route) ------------- */
int pn_active(void) { return cap >= 0 || put >= 0 || shown != 0; }

void pn_route(int x0, int y0, int x1, int y1)
{
    int i, spoil = 0;
    unsigned m;
    if (x1 <= pn_box[0] || x0 >= pn_box[2] || y1 <= pn_box[1] || y0 >= pn_box[3]) return;
    /* Drawn over an earlier panel: not kept next frame. Sparse Talk masks
     * must not scan every absent ID below the people/menu strips. */
    for (m = shown | stays; m; m &= m - 1u) {
        i = (int)first_shown(m);
        Pn *p = &pn[i];
        if (i == cap || i == put || (p->flags & PN_SPOILED)) continue;
        if (x1 <= p->x || x0 >= p->x + p->w || y1 <= p->y || y0 >= p->y + p->h) continue;
        if (x0 >= p->hx0 && x1 <= p->hx1 && y0 >= p->hy0 && y1 <= p->hy1) continue;
        if (stays >> i & 1u) stays &= (uint16_t)~(1u << i);          /* (not shown yet: it comes back whole) */
        else p->flags |= PN_SPOILED;
        spoil = 1;
        box_of = 0;
    }
    if (spoil && cap < 0 && put < 0) box_shown(NULL);
    if (cap >= 0) {
        Pn *p = &pn[cap];
        /* shading is not body; text lies on body (platform.h), its box as
         * routed is padded */
        if (!(p->flags & PN_KEEP) || pn_op == PN_OP_SHADE || pn_op == PN_OP_TEXT) return;
        if (x0 < p->x || y0 < p->y || x1 > p->x + p->w || y1 > p->y + p->h) { nokeep(); return; }
        /* (solid: one rect at the end; a body the core named: it is in the pool) */
        if (pn_op == PN_OP_RECT && !(p->flags & (PN_SOLID | PN_BODY))) add_rect(p, x0, y0, x1, y1);
    }
}

/* (ui_raster.c) may rects inside [x0, x1) x [y0, y1) go straight to the page (plat_rect_run)? */
int gba_rects_free(int x0, int y0, int x1, int y1)
{
    return gba_nodraw == 0 || (gba_nodraw == GBA_NODRAW_PANEL &&
           (x1 <= pn_box[0] || x0 >= pn_box[2] || y1 <= pn_box[1] || y0 >= pn_box[3]));
}

/* a call that a kept panel cannot hold (plat_clear, OBJs) */
void pn_nokeep(void) { nokeep(); }

/* ---- the copy of a kept panel: front page -> back page ------------------- */
/* Copy the same horizontal interval for a band of consecutive rows. */
void pn_rows(volatile uint16_t *d, const volatile uint16_t *s,
             int x0, int x1, int rows) IWRAM_CALL;

static void put_band(const uint16_t *front, int x0, int y0, int x1, int y1)
{
    int offset = y0 * (SCREEN_W / 2);
    if (x0 < x1 && y0 < y1)
        pn_rows(gba_back + offset, front + offset, x0, x1, y1 - y0);
}

/* which: bit k = its rect k (those past the 32nd always) */
static void put_back(const Pn *p, uint32_t which)
{
    const uint16_t *front = (const uint16_t *)((p->flags & PN_PAGE1) ? VRAM_PAGE1 : VRAM_PAGE0);
    const PnRect *r = pool + p->r0;
    int i;
    /* Most HUD badges have no redraw hole. Copy their captured bands
     * directly, with no rectangle intersections on that path. */
    if (p->hx0 >= p->hx1 || p->hy0 >= p->hy1) {
        for (i = 0; i < p->nr; i++, r++)
            if (i >= 32 || (which >> i & 1u)) put_band(front, r->x0, r->y0, r->x1, r->y1);
        return;
    }
    for (i = 0; i < p->nr; i++, r++) {
        if (i < 32 && !(which >> i & 1u)) continue;
        int left = DOOMO_MAX(r->x0, p->hx0), right = DOOMO_MIN(r->x1, p->hx1);
        int top = DOOMO_MAX(r->y0, p->hy0), bottom = DOOMO_MIN(r->y1, p->hy1);
        if (left >= right || top >= bottom) {
            put_band(front, r->x0, r->y0, r->x1, r->y1);
        } else {
            put_band(front, r->x0, r->y0, r->x1, top);
            put_band(front, r->x0, top, left, bottom);
            put_band(front, right, top, r->x1, bottom);
            put_band(front, r->x0, bottom, r->x1, r->y1);
        }
    }
}

/* the rects of p that are not wholly in rows the view leaves out */
static uint32_t rest_rects(const Pn *p)
{
    const PnRect *r = pool + p->r0;
    uint32_t m = 0;
    int i, c;
    for (i = 0; i < p->nr; i++, r++) {
        int in = !((r->x0 | r->x1) & 3);
        for (c = r->x0 >> 2; in && c < r->x1 >> 2; c++)
            in = pn_around[c][0] <= r->y0 && pn_around[c][1] >= r->y1;
        if (!in) m |= 1u << i;
    }
    return m;
}

/* (tests) does the page hold panel p as the shown one does? */
static void stay_check(const Pn *p)
{
    const uint8_t *front = (const uint8_t *)((p->flags & PN_PAGE1) ? VRAM_PAGE1 : VRAM_PAGE0);
    const uint8_t *back = (const uint8_t *)gba_back;
    const PnRect *r = pool + p->r0;
    int i, x, y, bad = 0;
    for (i = 0; i < p->nr; i++, r++)
        for (y = r->y0; y < r->y1; y++)
            for (x = r->x0; x < r->x1; x++)
                if (!(x >= p->hx0 && x < p->hx1 && y >= p->hy0 && y < p->hy1) &&
                    front[y * SCREEN_W + x] != back[y * SCREEN_W + x]) bad = 1;
    pn_stay_test[1]++;
    pn_stay_test[2] += (uint32_t)bad;
}

/* (r3d.c) a full-screen view has just been drawn around these rows; keep 0: into a page of which nothing else is known */
void pn_view_around(const uint8_t (*cover)[2], int keep)
{
    int i;
    pn_around = cover;
    if (!keep || suspended) return;
    for (i = PN_STAY0; i < PN_STAY0 + PN_STAYN; i++)
        if ((pn[i].flags & (PN_LIVE | PN_KEEP | PN_SPOILED | PN_BOTH)) == (PN_LIVE | PN_KEEP | PN_BOTH) &&
            pn[i].serial == flips) stays |= (uint16_t)(1u << i);
    if (stays) {
        box_screen();
        box_shown(NULL);
    }
}

/* (video.c) 1: a picture may be drawn cut at pn_around, and nothing need look at it */
int pn_under(void) { return pn_around != NULL && !shown && cap < 0 && put < 0; }

/* ---- platform.h ------------------------------------------------------------ */
int plat_panel_begin(int id, int x, int y, int w, int h, uint32_t key)
{
    Pn *p;
    int back;
    if (suspended || cap >= 0 || put >= 0) { nest++; return 1; }   /* (no panels inside panels) */
    if (gba_nodraw == 1) { put = -2; return 0; }    /* a skipped tick: nothing to draw */
    if (id < 0 || id >= PANEL_COUNT || w <= 0 || h <= 0 || w > 255 || h > 255) { nest++; return 1; }
    if (gba_nodraw == GBA_NODRAW_FIRST) vid_route(clipx(x), clipy(y), clipx(x + w), clipy(y + h));
    if (gba_nodraw != 0 && gba_nodraw != GBA_NODRAW_MEASURE && gba_nodraw != GBA_NODRAW_PANEL &&
        gba_nodraw != GBA_NODRAW_TRACK) {
        nest++;                                    /* a tile frame: the canvas, as before */
        return 1;
    }
    if (gba_nodraw == GBA_NODRAW_TRACK)            /* SP7: kept or drawn, it lands in its rect */
        stage_note(clipx(x), clipy(y), clipx(x + w), clipy(y + h));
    p = &pn[id];
    back = gba_back == (uint16_t *)VRAM_PAGE1;
    if ((p->flags & (PN_LIVE | PN_KEEP | PN_SPOILED)) == (PN_LIVE | PN_KEEP) && p->key == key &&
        p->x == x && p->y == y && p->w == w && p->h == h && p->serial == flips &&
        shown_page == ((p->flags & PN_PAGE1) != 0) && back != ((p->flags & PN_PAGE1) != 0) &&
        !gba_text_armed) {
        put = (int8_t)id;                         /* kept: the core draws its shading */
        p->miss_wait = 0;
        box_screen();
        return 0;
    }
    stays &= (uint16_t)~(1u << id);
    box_of = 0;                                    /* (it may have moved) */
    pool_free(id);
    /* a panel that changes or is drawn over on every frame (the typewriter,
     * a toast over the clock, the pause panel) costs its capture for
     * nothing: after two misses in a row it is drawn uncaptured for 2, 4,
     * then 8 frames between tries */
    if (p->miss_wait >> 4) {
        p->miss_wait = (uint8_t)(p->miss_wait - 16);
        p->flags = 0;
        nest++;
        return 1;
    }
    if (p->flags & PN_LIVE) {
        int miss = p->miss_wait & 15;
        if (miss < 15) miss++;
        p->miss_wait = (uint8_t)(miss | (miss >= 2 ? (miss >= 4 ? 8 : 1 << (miss - 1)) : 0) << 4);
    }
    p->key = key;
    p->x = (int16_t)x; p->y = (int16_t)y; p->w = (uint8_t)w; p->h = (uint8_t)h;
    p->flags = PN_LIVE | PN_KEEP;           /* (the page: shown_now) */
    p->hx0 = p->hy0 = p->hx1 = p->hy1 = 0;
    p->r0 = pool_n;
    p->nr = 0;
    cap = (int8_t)id;
    box_screen();
    return 1;
}

void plat_panel_hole(int x, int y, int w, int h)
{
    Pn *p;
    if (cap < 0 || nest) return;
    p = &pn[cap];
    p->hx0 = (uint8_t)clipx(x); p->hy0 = (uint8_t)clipy(y);
    p->hx1 = (uint8_t)clipx(x + w); p->hy1 = (uint8_t)clipy(y + h);
}

static void shown_now(Pn *p, int id)
{
    p->flags = (uint8_t)((p->flags & ~PN_PAGE1) | (gba_back == (uint16_t *)VRAM_PAGE1 ? PN_PAGE1 : 0));
    p->serial = (uint16_t)(flips + 1);
    p->flags &= (uint8_t)~PN_SPOILED;
    shown |= (uint16_t)(1u << id);
}

/* The two offset rounded outlines of a HUD pill overlap. Retaining those
 * original calls as eleven bands copied ~73% more pixels on every later
 * frame. Normalize only these small, usually stable HUD captures. The
 * source page already contains each pixel's final colour, so copying the
 * union once is identical, including the existing separately cut hole. */
static void compact_hud_rects(Pn *p, int id)
{
    PnRect merged[PN_UNION_MAX];
    int n;
    if (id != PANEL_OW_OBJECTIVE && id != PANEL_OW_CLOCK) return;
    if (p->nr < 2 || p->nr > PN_UNION_MAX || p->r0 + p->nr != pool_n) return;
    n = pn_rect_union(pool + p->r0, p->nr, merged);
    if (!n) return;
    memcpy(pool + p->r0, merged, (size_t)n * sizeof(PnRect));
    pool_n = (uint8_t)(p->r0 + n);
    p->nr = (uint8_t)n;
}

/* CR9 (platform.h): the whole rect comes back on a kept frame: its rects become that one rect */
void plat_panel_solid(void)
{
    if (cap < 0 || nest) return;
    pn[cap].flags |= PN_SOLID;
}

/* platform.h: the body's bands at once. What follows lies on them, so only the calls that can touch another panel are
 * looked at: the rest take the fast path (a health badge that changed: 6.9 ms with every call watched) */
void plat_panel_body(int x, int y, int w, int h, int r)
{
    Pn *p;
    if (cap < 0 || nest) return;
    p = &pn[cap];
    if (w <= 0) {
        p->flags &= (uint8_t)~PN_BODY;
        box_screen();
        return;
    }
    if (r > 0) {
        /* the corners' bands, then the rows between them */
        const uint8_t *len, *in;
        int k, n, top = y, end = y + h;
        if (x < 0 || y < 0 || x + w > SCREEN_W || end > SCREEN_H + r || 2 * r > w || 2 * r > h) return;   /* (watched) */
        n = ui_corner_bands(r, &len, &in);
        if (n < 0) return;
        for (k = 0; k < n && in[k]; k++) {
            add_band(p, x + in[k], top, x + w - in[k], top + len[k]);
            top += len[k];
            add_band(p, x + in[k], end - len[k], x + w - in[k], end);
            end -= len[k];
        }
        add_band(p, x, top, x + w, end);
    } else add_rect(p, clipx(x), clipy(y), clipx(x + w), clipy(y + h));
    p->flags |= PN_BODY;
    box_shown(p);
}

void plat_panel_end(void)
{
    Pn *p;
    if (nest) { nest--; return; }
    if (put == -2) { put = -1; return; }         /* the skipped tick's */
    if (put >= 0) {
        p = &pn[put];
        if (gba_nodraw == GBA_NODRAW_MEASURE)      /* the tile estimate (canvas.c) */
            cv_note(clipx(p->x), clipy(p->y), clipx(p->x + p->w), clipy(p->y + p->h));
        if (stays >> put & 1u) {
            put_back(p, rest[put - PN_STAY0]);
            if (pn_stay_test[0]) stay_check(p);
        } else {
            put_back(p, ~0u);
            if (pn_around && put >= PN_STAY0 && put < PN_STAY0 + PN_STAYN && p->nr <= 32 && !(p->flags & PN_BOTH)) {
                rest[put - PN_STAY0] = rest_rects(p);
                p->flags |= PN_BOTH;
            }
        }
        stays &= (uint16_t)~(1u << put);
        shown_now(p, put);
        put = -1;
        box_shown(NULL);
        return;
    }
    if (cap < 0) return;
    p = &pn[cap];
    if (!(p->flags & PN_KEEP)) pool_free(cap);
    else if (p->flags & PN_SOLID) {
        /* one rect, one copy per row (its rects are the last ones in the pool) */
        pool_free(cap);
        p->r0 = pool_n;
        p->nr = 0;
        add_rect(p, clipx(p->x), clipy(p->y), clipx(p->x + p->w), clipy(p->y + p->h));
    }
    else compact_hud_rects(p, cap);
    shown_now(p, cap);
    cap = -1;
    box_screen();                                  /* (back from a named body's fast path) */
    box_shown(NULL);
}

/* I10 (hold.c, PLAT_BUILD_SHOWN): the news strip is drawn into the shown page; panels must not see that page as a
 * back page. Every begin inside counts as nested (a plain draw) and its end only counts down. */
void pn_suspend(int on)
{
    suspended = (uint8_t)(on != 0);
    if (suspended) pn_hole[2] = 0;
}

/* ---- the frame ---------------------------------------------------------------- */
/* plat_begin_frame: nothing shown yet */
void pn_frame_begin(void)
{
    shown = stays = 0;
    pn_around = NULL;
    cap = put = -1;
    nest = 0;
    suspended = 0;
    pn_hole[2] = 0;
    pn_box[0] = pn_box[1] = pn_box[2] = pn_box[3] = 0;
}

/* video_flip: the page now shown (0 / 1), -1 for a tile frame */
void pn_flipped(int page)
{
    flips++;
    shown_page = (int8_t)page;
}
