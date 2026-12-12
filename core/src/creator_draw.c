/* creator_draw.c - everything SCENE_CREATOR puts on screen (owner:
 * creator): the tab strip, the live preview stage (full-body figure, a
 * close-up bust on the face tabs, the turntable, sparkles, the voice
 * bubble, locked silhouettes), the option list with inline sliders /
 * swatches / toggles, the option picker, the swatch grid, the START menu,
 * the copy-a-look picker and the "moving in!" finale. Layouts adapt to
 * 240x160 (GBA) and 320x240 (PS1).
 */
#include "creator_int.h"
#include "doomo/family.h"
#include "ui_internal.h"
#include "doomo/lang.h"
#include "doomo/look_pool.h"
#include "doomo/options_store.h"
#include "doomo/plat_ext.h"             /* G2-CR: plat_strip (the button bar's rows on the held frame); S3-3: plat_ui_loops */

CrLayout crl;

/* The 82x96 bust leaves a two-pixel margin in the handheld pane. Sampling at
 * 41x48 keeps the chin, fine mouth strokes and tall hats in the same frame. */
#define HANDHELD_BUST_W 41
#define HANDHELD_BUST_H 48

/* ====================================================================== */
/* layout                                                                   */
void cr_layout(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h();
    if (sw == crl.sw && sh == crl.sh) return;
    crl.sw = sw;
    crl.sh = sh;
    crl.big = sw >= 300 && sh >= 200;
    crl.tcell = crl.big ? 29 : 21;
    crl.tx = (sw - (CR_TAB_COUNT * crl.tcell + 30)) / 2 + 15;
    crl.px = crl.big ? 4 : 3;
    crl.py = crl.big ? 30 : 22;
    crl.pw = crl.big ? 120 : 86;
    crl.ph = sh - crl.py - (crl.big ? 18 : 16);
    crl.lx = crl.px + crl.pw + 3;
    crl.ly = crl.py;
    crl.lw = sw - crl.lx - crl.px;
    crl.lh = crl.ph;
    crl.row_h = crl.big ? 12 : 11;
    crl.rows_y = crl.ly + (crl.big ? 21 : 18);
    crl.foot_y = crl.ly + crl.lh - (crl.big ? 26 : 13);     /* CR6: two footer lines on big screens */
    crl.rows = (crl.foot_y - 2 - crl.rows_y) / crl.row_h;
    crl.fig_scale = crl.big ? 2 : 1;
    crl.por_scale = crl.big ? 2 : 1;
    crl.ftr_scale = crl.big ? 3 : 2;
}

/* ====================================================================== */
/* colours                                                                  */
typedef struct Stage {
    uint8_t wall, floor, edge, platform, shadow;
    int style;
} Stage;

static void stage_colors(Stage *s)
{
    if (cr_is_hellish()) {
        s->wall = PAL_RAMP(RAMP_VAPE, 2);
        s->floor = PAL_RAMP(RAMP_STONE, 2);
        s->edge = PAL_RAMP(RAMP_VAPE, 4);
        s->platform = PAL_RAMP(RAMP_VAPE, 3);
        s->shadow = PAL_RAMP(RAMP_STONE, 0);
        s->style = WIN_DARK;
    } else {
        s->wall = PAL_RAMP(RAMP_PEACH, 7);
        s->floor = PAL_RAMP(RAMP_MINT, 6);
        s->edge = PAL_RAMP(RAMP_MINT, 4);
        s->platform = PAL_RAMP(RAMP_MINT, 7);
        s->shadow = PAL_RAMP(RAMP_MINT, 3);
        s->style = WIN_CUTE;
    }
}

static int list_style(void) { return cr_is_hellish() ? WIN_DARK : WIN_CUTE; }

/* ====================================================================== */
/* little helpers                                                           */
/* s, cut with ".." to fit maxw pixels (buf >= 48). */
const char *cr_fit(const char *s, int maxw, char *buf)
{
    int n, used = 0;
    s = lang_tr(s);
    if (ui_width_raw(s) <= maxw) return s;
    if (maxw < FONT_ADVANCE * 2 - 1) { buf[0] = 0; return buf; }
    for (n = 0; s[n] && n < 45; n++) {
        int adv = (uint8_t)s[n] == ICON_BTN_A || (uint8_t)s[n] == ICON_BTN_B ? 8 : FONT_ADVANCE;
        if (used + adv + 2 * FONT_ADVANCE - 1 > maxw) break;
        used += adv;
    }
    memcpy(buf, s, (size_t)n);
    memcpy(buf + n, "..", 3);
    return buf;
}

/* Scroll long catalog values in the active language. Each font-page glyph is one byte. */
static const char *marquee_at(const char *s, int maxw, char *buf, uint32_t tick)
{
    int n, k, span, off;
    s = lang_tr(s);
    if (ui_width_raw(s) <= maxw) return s;
    k = DOOMO_MIN((maxw + 1) / FONT_ADVANCE, 46);
    if (k < 3) return cr_fit(s, maxw, buf);
    n = (int)strlen(s);
    k = DOOMO_MIN(k, n);
    span = n - k;
    /* A/B caps are wider than a font cell. The final window must fit the
     * actual suffix, or trimming below can hide its last letter forever. */
    while (span < n && ui_width_raw(s + span) > maxw) span++;
    off = DOOMO_CLAMP((int)(tick / 7 % (unsigned)(span + 12)) - 6, 0, span);
    k = DOOMO_MIN(k, n - off);
    memcpy(buf, s + off, (size_t)k);
    buf[k] = 0;
    while (k && ui_width_raw(buf) > maxw) buf[--k] = 0;
    return buf;
}

const char *cr_marquee(const char *s, int maxw, char *buf)
{
    return marquee_at(s, maxw, buf, cr.t);
}

void cr_pill(int x, int y, int w, int h, uint8_t fill, uint8_t outline, uint8_t hi)
{
    int r = DOOMO_MIN(h / 2, 4);
    if (w <= 2 || h <= 2) { plat_rect(x, y, w, h, fill); return; }
    ui_round_rect(x, y, w, h, r, outline);
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, DOOMO_MAX(r - 1, 0), fill);
    if (h >= 6) {
        int in = DOOMO_MAX(r - 1, 1) + 1;
        plat_rect(x + in, y + 1, w - 2 * in, 1, hi);
    }
}

/* ui_cursor() at rest (no bob): the creator's list is a retained panel (CR9) */
static void still_cursor(int x, int y)
{
    static const uint8_t cols[6] = {
        PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_CARAMEL, 1), PAL_UI_GOLD,
        PAL_UI_GOLD, PAL_PAINT(PAINT_BONE, 1), PAL_PAINT(PAINT_WHITE, 1)
    };
    int kind = opt_get(OPT_CURSOR);
    if (kind < 0 || kind > 5) kind = 0;
    ui_cursor_glyph(x - 1, y, kind, cols[kind]);
}

void cr_padlock(int x, int y, uint8_t c, uint8_t hole)
{
    plat_rect(x + 1, y, 3, 1, c);
    plat_rect(x, y + 1, 1, 2, c);
    plat_rect(x + 4, y + 1, 1, 2, c);
    plat_rect(x - 1, y + 3, 7, 4, c);
    plat_rect(x + 2, y + 4, 1, 2, hole);
}

static void icon_palette(int tab, int dim, uint8_t pal[6])
{
    int p = cr_tabs[tab].paint, i;
    pal[0] = ui_darker(PAL_PAINT(p, 0));       /* o outline */
    pal[1] = PAL_PAINT(p, 0);                  /* s shade   */
    pal[2] = PAL_PAINT(p, 1);                  /* b base    */
    pal[3] = PAL_PAINT(p, 2);                  /* l light   */
    pal[4] = PAL_WHITE;                        /* w         */
    pal[5] = PAL_PAINT(PAINT_ROSE, 1);         /* p accent  */
    if (tab == CR_TAB_PERSONA || tab == CR_TAB_SPOOKY) pal[5] = PAL_PAINT(PAINT_CHERRY, 1);
    if (dim) for (i = 1; i < 6; i++) pal[i] = ui_lighter(pal[i]);
}

static int icon_code(char c)
{
    switch (c) {
    case 'o': return 0;
    case 's': return 1;
    case 'b': return 2;
    case 'l': return 3;
    case 'w': return 4;
    case 'p': return 5;
    default:  return -1;
    }
}

/* An icon drawn as horizontal runs (the selected tab, headers). */
static void draw_icon(int x, int y, int tab, int scale, int dim)
{
    int r, c;
    uint8_t pal[6];
    icon_palette(tab, dim, pal);
    for (r = 0; r < CR_ICON_W; r++) {
        const char *row = cr_icons[tab][r];
        for (c = 0; c < CR_ICON_W; c++) {
            int k = icon_code(row[c]), run;
            if (k < 0) continue;
            for (run = 1; c + run < CR_ICON_W && row[c + run] == row[c]; run++) {}
            plat_rect(x + c * scale, y + r * scale, run * scale, scale, pal[k]);
            c += run - 1;
        }
    }
}

/* The dimmed icons of the unselected tabs are blitted from small cached
 * images (one plat_image each instead of ~45 rects). */
/* (in the creator's scratch state: zeroed, i.e. made again, per session) */
#define icon_pix (cr.icon_pix)
#define icon_img (cr.icon_img)

static const DoomoImage *dim_icon(int tab)
{
    if (!icon_img[tab].uid) {
        int r, c;
        uint8_t pal[6];
        icon_palette(tab, 1, pal);
        for (r = 0; r < CR_ICON_W; r++)
            for (c = 0; c < CR_ICON_W; c++) {
                int k = icon_code(cr_icons[tab][r][c]);
                icon_pix[tab][r * CR_ICON_W + c] = k < 0 ? 0 : pal[k];
            }
        icon_img[tab].w = CR_ICON_W;
        icon_img[tab].h = CR_ICON_W;
        icon_img[tab].pix = icon_pix[tab];
        icon_img[tab].uid = doomo_image_new_uid();
    }
    return &icon_img[tab];
}

static void swatch(int x, int y, int w, int h, int kind, int idx, int locked)
{
    uint8_t d, b, l;
    if (locked) {
        d = PAL_RAMP(RAMP_STONE, 3); b = PAL_RAMP(RAMP_STONE, 5); l = PAL_RAMP(RAMP_STONE, 6);
    } else if (kind == RK_SKIN && idx < PAL_SKIN_COUNT) {
        d = PAL_SKIN(idx, 0); b = PAL_SKIN(idx, 1); l = PAL_SKIN(idx, 2);
    } else if (kind == RK_PAINT_NONE && idx == 0) {
        d = PAL_GRAY; b = PAL_WHITE; l = PAL_WHITE;
    } else {
        int p = kind == RK_SKIN ? idx - 8 : kind == RK_PAINT_NONE ? idx - 1 : idx;
        p = DOOMO_CLAMP(p, 0, PAL_PAINT_COUNT - 1);
        d = PAL_PAINT(p, 0); b = PAL_PAINT(p, 1); l = PAL_PAINT(p, 2);
    }
    ui_round_rect(x, y, w, h, 2, ui_darker(d));
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, 1, b);
    if (h > 4) plat_rect(x + 2, y + h - 2, w - 4, 1, d);
    plat_rect(x + 2, y + 1, DOOMO_MAX(1, w / 3), 1, l);
    plat_rect(x + 1, y + 2, 1, 1, l);
    if (kind == RK_PAINT_NONE && idx == 0 && !locked) {
        plat_line(x + 2, y + h - 3, x + w - 3, y + 2, PAL_PAINT(PAINT_CHERRY, 1));
    }
    if (locked) plat_text(x + (w - 5) / 2, y + (h - 8) / 2 + 1, "?", PAL_RAMP(RAMP_STONE, 1));
}

static void toggle_switch(int x, int y, int on, int sel)
{
    const UiStyle *st = ui_style(list_style());
    uint8_t fill = on ? st->accent : PAL_RAMP(RAMP_STONE, 5);
    int b = 0;                          /* CR9: still (the list is a retained panel) */
    (void)sel;
    ui_round_rect(x, y, 16, 8, 3, ui_darker(ui_darker(fill)));
    ui_round_rect(x + 1, y + 1, 14, 6, 2, fill);
    plat_rect(x + 3, y + 1, 10, 1, ui_lighter(fill));
    ui_fill_circle(on ? x + 11 : x + 4, y + 4 - b, 3, ui_darker(fill));
    ui_fill_circle(on ? x + 11 : x + 4, y + 4 - b, 2, PAL_WHITE);
}

static void mini_slider(int x, int y, int w, int v, int max, int sel, int def)
{
    const UiStyle *st = ui_style(list_style());
    int kx;
    if (max < 1) max = 1;
    ui_round_rect(x, y + 2, w, 5, 2, st->outline);
    ui_round_rect(x + 1, y + 3, w - 2, 3, 1, st->fill_lo);
    kx = x + 2 + (w - 4) * v / max;
    if (def != v) plat_rect(x + 2 + (w - 4) * def / max, y + 3, 1, 3, sel ? st->title_bg : st->outline);   /* CR-BODY: the default */
    if (kx > x + 2) plat_rect(x + 1, y + 3, kx - x - 1, 3, sel ? st->accent : st->title_bg);
    plat_rect(x + 2, y + 3, DOOMO_MAX(kx - x - 3, 0), 1, PAL_WHITE);
    if (sel) {
        int b = 0;                      /* CR9: still (the list is a retained panel) */
        ui_heart(kx, y + 4 - b, 3, st->accent);
    } else {
        ui_fill_circle(kx, y + 4, 2, st->outline);
        plat_rect(kx - 1, y + 3, 2, 2, st->fill_hi);
    }
}

/* ====================================================================== */
/* G2-CR: the held frame (GBA: CR_CALM with panels; docs/CREATOR.md "Speed", docs/GBA.md G2-CR).
 * On the still stage nothing but the creator's four regions ever changes: the tab strip, the list
 * window (or the part grid in its place), the preview pane and the button bar. So after one full
 * frame the platform keeps the picture in both pages (ui_modal_hold) and a tick draws only the
 * regions whose key changed: on two drawn ticks, because the two pages flip and each needs it (the
 * second is the retained panel's copy from the page just shown); after that the region is left
 * alone. A tick with nothing new draws nothing. The same pixels as the full frame: the backdrop
 * and the windows' drop shadows are on the kept pages, every shade is cut to the region's window
 * and the bar's rows have a clean copy to take a wider bar away (plat_strip). */
#if defined(DOOMO_PLATFORM_PS1)
#define CR_HOLD 0
#else
#define CR_HOLD (UI_PANELS && CR_CALM)
#endif

/* plat_panel_begin for region r: 1 draw it, 0 kept (its shading, then plat_panel_end), 2 on the
 * held frame both pages carry it: nothing to do (no plat_panel_end) */
int cr_region(int r, int id, int x, int y, int w, int h, uint32_t key)
{
    if (CR_HOLD && !plat_draw_skipped()) { cr.pk_key[r] = key; cr.pk_dn[r] = cr.dn; }
    if (CR_HOLD && !plat_draw_skipped()) {
        if (cr.hd_n[r] && cr.hd_key[r] == key) {
            if (cr.hd_in && cr.hd_n[r] >= 2) return 2;
            cr.hd_n[r] = 2;
        } else {
            cr.hd_key[r] = key;
            cr.hd_n[r] = 1;
        }
    }
    return plat_panel_begin(id, x, y, w, h, key);
}

/* S3-3 (the recipe of S2-6, docs/GBA.md): a region whose key the platform cannot have (it was not drawn with it on
 * the last tick) is drawn BEFORE its panel, on the platform's fast path, and then taken as one solid panel
 * (cr_region_pre_end: begin, solid, end with nothing between them). Inside a panel every 2D call is routed and
 * checked, and the capture frame cost 10-30 ms more. 1: draw before the panel (no cr_region call yet). The pixels
 * are the same: a solid panel keeps its whole rect as it is at plat_panel_end, however it got there. */
int cr_region_pre(int r, uint32_t key)
{
    if (!CR_HOLD || plat_draw_skipped()) return 0;
    if (cr.hd_n[r] && cr.hd_key[r] == key) return 0;                    /* the held frame's: cr_region says */
    return !(cr.pk_key[r] == key && (uint16_t)(cr.pk_dn[r] + 1) == cr.dn);
}

/* the end of a region drawn before its panel: the panel takes the rect as it is */
void cr_region_pre_end(int r, int id, int x, int y, int w, int h, uint32_t key, int solid, int hole_x, int hole_w)
{
    if (cr_region(r, id, x, y, w, h, key)) {
        if (solid) plat_panel_solid();
        if (hole_w > 0) plat_panel_hole(hole_x, y, hole_w, h);
    }
    plat_panel_end();
}

/* the frame can be held: nothing outside the four regions moves, and each is a retained panel
 * (or says so itself: the pane while a sparkle flies) */
static int cr_still(void)
{
    if (!CR_HOLD) return 0;
    if (cr.phase != CRP_MAIN && cr.phase != CRP_GRID && cr.phase != CRP_COLOR &&
        cr.phase != CRP_COPY && cr.phase != CRP_REVIEW) return 0;
    if (cr.phase_t < 12 || cr.tab_t < 6) return 0;
    if (cr.phase == CRP_MAIN && (cr.tab == CR_TAB_PERSONA || cr.tab == CR_TAB_HOME)) return 0;
    return 1;
}

/* the backdrop a full frame draws (+ 1), so a held frame is never kept over another one */
static int cr_backdrop_sig(void) { return 1 + (cr_is_hellish() ? 1 : 0) + (crl.big ? 2 : 0); }

/* ====================================================================== */
/* tab strip                                                                */
/* CR9: the strip's parts that stay put: the L / R bumpers (side 0 / 1) and the dimmed tabs */
static void draw_tabs(void)
{
    const UiStyle *st = ui_style(list_style());
    int i, h = crl.py, panel = UI_PANELS && cr.phase != CRP_HERO;
    int pre = 0;
    uint32_t key = 0;
    if (panel) {
        key = ui_key_int(ui_panel_key(), list_style() | cr.tab << 4 | crl.big << 8 | input_pad() << 9 |
                         (cr.phase == CRP_REVIEW) << 16 | cr.mode << 17);
        pre = cr_region_pre(CRR_TABS, key);
        if (!pre) {
            switch (cr_region(CRR_TABS, PANEL_CR_TABS, 0, 0, crl.sw, h, key)) {
            case 2: return;
            case 0: plat_panel_end(); return;
            default: break;
            }
            plat_panel_solid();
        }
    }
    plat_rect(0, 0, crl.sw, h - 1, st->fill_hi);
    plat_rect(0, h - 1, crl.sw, 1, st->outline);
    if (cr.phase == CRP_REVIEW) {
        ui_text_center(crl.sw / 2, (h - 8) / 2,
                       cr.mode == CR_NEW ? "New resident" : cr.mode == CR_PLAYER ? "Your story hero" : "Resident makeover",
                       st->text);
    } else {
        for (i = 0; i < CR_TAB_COUNT; i++) {
            int x = crl.tx + i * crl.tcell;
            int ix = x + (crl.tcell - CR_ICON_W) / 2, iy = (h - CR_ICON_W) / 2;
            if (i == cr.tab) {
                ui_round_rect(x, 2, crl.tcell - 1, h - 4, 3, st->outline);
                ui_round_rect(x + 1, 3, crl.tcell - 3, h - 7, 2, st->fill);
                draw_icon(ix, iy, i, 1, 0);
            } else {
                plat_image(ix, iy, dim_icon(i), 1, 0, 0);
            }
        }
        ui_text_center(crl.tx - 9, (h - 8) / 2, btn_name(BTN_L), st->text);
        ui_text_center(crl.tx + CR_TAB_COUNT * crl.tcell + 9, (h - 8) / 2, btn_name(BTN_R), st->text);
    }
    if (pre) cr_region_pre_end(CRR_TABS, PANEL_CR_TABS, 0, 0, crl.sw, h, key, 1, 0, 0);
    else if (panel) plat_panel_end();
}

/* ====================================================================== */
/* preview stage                                                            */
static uint32_t look_hash(const DoomoLook *l)
{
    const uint8_t *p = (const uint8_t *)l;
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < sizeof(*l); i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}

/* CR6: a locked part shown on the citizen: the part alone turns lavender (the pixels where the
 * look wearing it differs from the draft), the rest of the citizen stays as it is.
 * CR9: the draft picture's colours and size are kept per picture (duid; 0 = work them out), the
 * pixels that agree are skipped a word at a time, and the dark / light choice is a table: the GBA
 * did this in ~17 ms, now a few. */
typedef uint32_t __attribute__((may_alias)) lc_word;
static int lc_lavender(uint8_t c)
{
    if (!cr.lc_dark_ok) {
        int i;
        memset(cr.lc_dark, 0, sizeof(cr.lc_dark));
        for (i = 0; i < 256; i++)
            if (palette_luma((uint8_t)i) < 100) cr.lc_dark[i >> 3] |= (uint8_t)(1 << (i & 7));
        cr.lc_dark_ok = 1;
    }
    return ((cr.lc_dark[c >> 3] >> (c & 7)) & 1) ? PAL_RAMP(RAMP_VAPE, 2) : PAL_RAMP(RAMP_VAPE, 5);
}

static void lock_compose(uint8_t *l, const uint8_t *d, int n, uint32_t duid)
{
    int i, diff = 0, strict, words = ((((uintptr_t)l | (uintptr_t)d) & 3u) == 0) ? n / 4 : 0;
    const lc_word *lw = (const lc_word *)l, *dw = (const lc_word *)d;
    if (!duid || duid != cr.lc_uid) {
        /* the draft's colours, and how many pixels it covers */
        memset(cr.lc_has, 0, sizeof(cr.lc_has));
        cr.lc_opaque = 0;
        for (i = 0; i < n; i++)
            if (d[i]) { cr.lc_has[d[i] >> 3] |= (uint8_t)(1 << (d[i] & 7)); cr.lc_opaque++; }
        cr.lc_uid = duid;
    }
    for (i = 0; i < n; i++) {
        if ((i & 3) == 0 && (i >> 2) < words && lw[i >> 2] == dw[i >> 2]) { i += 3; continue; }
        diff += d[i] && l[i] != d[i];
    }
    /* a part that reshapes the head (a tall hat, big horns) moves the citizen's own pixels too:
     * then, inside the citizen, only colours the draft does not use belong to the part */
    strict = diff * 3 > (int)cr.lc_opaque;
    for (i = 0; i < n; i++) {
        if ((i & 3) == 0 && (i >> 2) < words && lw[i >> 2] == dw[i >> 2]) { i += 3; continue; }
        if (l[i] && l[i] != d[i] && (!strict || !d[i] || !((cr.lc_has[l[i] >> 3] >> (l[i] & 7)) & 1)))
            l[i] = (uint8_t)lc_lavender(l[i]);
    }
}

/* CR9: the view the pane wants this tick */
static void want_view(CrView *v)
{
    memset(v, 0, sizeof(*v));
    v->look = cr.shown;
    v->dl = cr.shown_d;
    v->locked = cr.shown_locked;
    if (v->locked) { v->base = cr.shown_base; v->db = cr.shown_base_d; }
    v->cam = (uint8_t)cr_camera();
    /* CR9 (CR_CALM): the camera moves once the cursor has rested on a row for a moment, so scrolling
     * through the rows draws no bust / legs / back view for every row passed */
    if (CR_SLICE && cr.disp.ok && cr.phase == CRP_MAIN && cr.row_t < 6) v->cam = cr.disp.cam;
    v->ok = 1;
}

/* The close-up bust of a view (the portrait cache's image; composed / cropped in cr.pix). */
static const DoomoImage *bust_image(const CrView *v, int status, int expr)
{
    const DoomoImage *l = portrait_image_look_d(&v->look, &v->dl, status, expr), *d = NULL;
    uint32_t key;
    if (!l) return NULL;
    if (v->locked) {                          /* the look without the locked part, to compare */
        d = portrait_image_look_d(&v->base, &v->db, status, expr);
        if (d && (d->w != l->w || d->h != l->h)) d = NULL;
    }
    if (crl.big && !d) return l;              /* as cached */
    key = l->uid * 2654435761u ^ (d ? d->uid : 0u) ^ 0xB0570000u ^ (uint32_t)crl.big;
    if (cr.pix_kind != CRB_PORTRAIT || cr.pix_key != key || !cr.img.uid) {
        memcpy(cr.pix, l->pix, (size_t)l->w * l->h);
        if (d) lock_compose(cr.pix, d->pix, l->w * l->h, d->uid);
        cr.img.w = l->w;
        cr.img.h = l->h;
        if (!crl.big) {
            /* Sample in place from top left: every source byte is at or after
             * its destination. Keeping the whole sprite includes tall hats,
             * whiskers and the chin across every head shape. */
            int r, c;
            for (r = 0; r < HANDHELD_BUST_H; r++) {
                int sy = (r * PORTRAIT_H + HANDHELD_BUST_H / 2) / HANDHELD_BUST_H;
                const uint8_t *src = cr.pix + sy * PORTRAIT_W;
                uint8_t *dst = cr.pix + r * HANDHELD_BUST_W;
                for (c = 0; c < HANDHELD_BUST_W; c++)
                    dst[c] = src[(c * PORTRAIT_W + HANDHELD_BUST_W / 2) / HANDHELD_BUST_W];
            }
            cr.img.w = HANDHELD_BUST_W;
            cr.img.h = HANDHELD_BUST_H;
        }
        cr.img.pix = cr.pix;
        cr.img.uid = doomo_image_new_uid();
        cr.pix_kind = CRB_PORTRAIT;
        cr.pix_key = key;
    }
    return &cr.img;
}

/* CR6: the full figure of a view; a locked part composed in lavender (cr.lockpix) */
static const DoomoImage *body_image(const CrView *v, int status, int expr)
{
    const DoomoImage *l = figure_image_d(&v->look, &v->dl, status, expr), *d;
    uint32_t key;
    if (!l || !v->locked) return l;
    d = figure_image_d(&v->base, &v->db, status, expr);
    if (!d || d->w != l->w || d->h != l->h) return l;
    key = l->uid * 2654435761u ^ d->uid ^ 0x10C0u;
    if (cr.lockkey != key || !cr.lockimg.uid) {
        memcpy(cr.lockpix, l->pix, (size_t)l->w * l->h);
        lock_compose(cr.lockpix, d->pix, l->w * l->h, d->uid);
        cr.lockimg.w = l->w;
        cr.lockimg.h = l->h;
        cr.lockimg.pix = cr.lockpix;
        cr.lockimg.uid = doomo_image_new_uid();
        cr.lockkey = key;
    }
    return &cr.lockimg;
}

/* CR6: the legs close up (shoes, bottoms): the lower part of the figure, shown at 2x / 3x */
#define LEGS_W(big) ((big) ? 36 : 40)
static const DoomoImage *legs_image(const CrView *v, int status, int expr)
{
    const DoomoImage *f = body_image(v, status, expr);
    int lw = LEGS_W(crl.big), x0 = (FIGURE_W - lw) / 2, y0 = FIGURE_H - lw, r, c;
    if (!f) return NULL;
    /* The same source has a different crop on handheld and large
     * layouts. Never keep a crop made for the previous screen class. */
    if (cr.pix_kind != CRB_LEGS || cr.pix_key != f->uid ||
        cr.img.w != lw || cr.img.h != lw || !cr.img.uid) {
        for (r = 0; r < lw; r++)
            for (c = 0; c < lw; c++) cr.pix[r * lw + c] = f->pix[(y0 + r) * FIGURE_W + x0 + c];
        cr.img.w = (uint16_t)lw;
        cr.img.h = (uint16_t)lw;
        cr.img.pix = cr.pix;
        cr.img.uid = doomo_image_new_uid();
        cr.pix_kind = CRB_LEGS;
        cr.pix_key = f->uid;
    }
    return &cr.img;
}

/* The turntable body (fighter render, 8 directions); back = 1: the back camera (CR6, tails and
 * wings), standing still facing away. */
static const DoomoImage *turn_image(const CrView *v, int status, int *flip, int back)
{
    static const uint8_t views[8] = { 4, 3, 2, 1, 0, 1, 2, 3 };
    int v8 = back ? 4 : cr.view8 & 7, anim, view = views[v8], locked = v->locked;
    uint32_t key;
    *flip = v8 >= 1 && v8 <= 3;
    anim = cr.roll ? 5 : cr.walking ? (int)((cr.t >> 2) & 3) : (int)((cr.t >> 4) & 1);
    if (!cr.walking && !cr.roll) anim = ((cr.t >> 4) & 1) ? 1 : 0;   /* gentle idle bob */
    if (back) anim = 0;
    key = look_hash(&v->look) ^ deep_hash(&v->dl, 0) * 3u ^ (uint32_t)(view * 31 + anim * 977 + status * 7) ^
          0xF1670000u ^ (uint32_t)locked << 20;
    /* The lavender overlay depends on the comparison look as well
     * as the rendered fighter. A changed base invalidates it. */
    if (locked) key ^= look_hash(&v->base) * 7u ^ deep_hash(&v->db, 0) * 11u;
    if (cr.pix_kind != CRB_FIGHTER || cr.pix_key != key || !cr.img.uid) {
        fighter_render_d(&v->look, &v->dl, status, view, anim, -1, cr.pix);
        if (locked) {
            fighter_render_d(&v->base, &v->db, status, view, anim, -1, cr.lockpix);
            lock_compose(cr.pix, cr.lockpix, FIGHTER_W * FIGHTER_H, 0);
            cr.lockkey = 0;                   /* lockpix was reused */
        }
        cr.img.w = FIGHTER_W;
        cr.img.h = FIGHTER_H;
        cr.img.pix = cr.pix;
        cr.img.uid = doomo_image_new_uid();
        cr.pix_kind = CRB_FIGHTER;
        cr.pix_key = key;
    }
    return &cr.img;
}

/* CR9 (CR_CALM): are a view's pictures in the portrait cache? Asks for the missing one with
 * portrait_hold(2), so the cache draws it in slices over the next ticks. */
static int view_ready(const CrView *v, int status, int expr)
{
    int ok = 1;
    portrait_hold(2);
    switch (v->cam) {
    case CAM_BACK:                            /* the back view is a fighter render, drawn at once */
        break;
    case CAM_BUST:
        ok = portrait_image_look_d(&v->look, &v->dl, status, expr) != NULL;
        if (ok && v->locked) ok = portrait_image_look_d(&v->base, &v->db, status, expr) != NULL;
        break;
    default:
        ok = figure_image_d(&v->look, &v->dl, status, expr) != NULL;
        if (ok && v->locked) ok = figure_image_d(&v->base, &v->db, status, expr) != NULL;
        break;
    }
    portrait_hold(CR_CALM ? 1 : 0);           /* (the PS1's preview animates) */
    return ok;
}

/* CR9: the view the pane shows this tick. Native, PS1, DC: the one the creator wants. GBA
 * (CR_CALM): a new look or camera is drawn in slices by the portrait cache while the last view
 * stays up (SPEED DEFAULTS: a stand-in for a few ticks), then it pops in with a hop; a view that is
 * still not ready after 24 ticks (the cache could not start it) is drawn at once. */
static const CrView *pane_view(int status, int expr)
{
    CrView w;
    want_view(&w);
    if (!CR_SLICE || !cr.disp.ok || cr.phase == CRP_TURN || cr.phase == CRP_MOVEIN) {
        cr.disp = w;
        cr.pend.ok = 0;
        return &cr.disp;
    }
    if (memcmp(&w, &cr.disp, sizeof(w)) == 0) { cr.pend.ok = 0; return &cr.disp; }
    if (!cr.pend.ok) {
        /* a new look is started once it has rested two ticks (a held direction streams past) */
        if (cr.t - cr.shown_t < 2) return &cr.disp;
        cr.pend = w;
        cr.pend_t = 0;
    }
    /* G2-CR (held frame): a tick that draws the list or the grid anew (the cursor or the look moved on
     * this tick) leaves the pending picture to the idle time after the frame: no slice inside it */
    if (CR_HOLD && (cr.row_t == 0 || cr.shown_t == cr.t)) return &cr.disp;
    if (view_ready(&cr.pend, status, expr) || ++cr.pend_t >= 24) {
        /* Never flash a superseded part or camera on screen just because
         * its asynchronous cache job finished first. Keep the last stable
         * view and allow the current request to start on the next tick. */
        if (memcmp(&cr.pend, &w, sizeof(w)) == 0) {
            if (memcmp(&cr.pend.look, &cr.disp.look, sizeof(DoomoLook)) != 0 ||
                memcmp(&cr.pend.dl, &cr.disp.dl, sizeof(DoomoDeep)) != 0) {
                cr.hop = 9;
                cr_sparkle_burst(3, -1);
            }
            cr.disp = cr.pend;
        }
        cr.pend.ok = 0;
    }
    return &cr.disp;
}

static void draw_sparks(int fx, int fy, int clip_x, int clip_y, int clip_w, int clip_h)
{
    int i;
    for (i = 0; i < CR_SPARKS; i++) {
        const CrSpark *s = &cr.spark[i];
        int x, y;
        if (!s->life) continue;
        x = fx + s->x / 16;
        y = fy + s->y / 16;
        if (x < clip_x + 3 || y < clip_y + 3 || x > clip_x + clip_w - 4 || y > clip_y + clip_h - 4)
            continue;
        switch (s->kind) {
        case 1: ui_heart(x, y, s->life > 8 ? 3 : 2, PAL_PAINT(PAINT_ROSE, 1)); break;
        case 2: ui_star(x, y, s->life > 8 ? 3 : 2, PAL_UI_GOLD); break;
        case 3:
            if ((s->life >> 1) & 1) plat_rect(x, y, 2, 1, s->color);
            else plat_rect(x, y, 1, 2, s->color);
            break;
        default: ui_sparkle(x, y, (s->life * 2) & 15, s->color); break;
        }
    }
}

static void name_plate(int cx, int y, int w, int locked, const char *name)
{
    const UiStyle *st = ui_style(list_style());
    char buf[48];
    const char *display = cr_fit(locked ? "Locked" : name, w - 16, buf);
    int tw = ui_text_width(display), x = cx - (tw + (locked ? 10 : 0)) / 2;
    plat_rect(cx - w / 2, y - 2, w, 1, st->outline);
    plat_rect(cx - w / 2, y - 1, w, 12, st->fill_hi);
    if (locked) {
        cr_padlock(x + 1, y + 1, st->text, st->fill_hi);
        x += 10;
    }
    ui_text(x, y + 1, display, st->text);
}

static void speech_bubble(int x, int y, int w)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    int lines = ui_text_wrap(0, 0, w - 8, cr.talk, 0, 0);
    int h = lines * FONT_LINE + 6;
    ui_round_rect(x, y, w, h, 3, st->outline);
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, 2, PAL_WHITE);
    plat_rect(x + w / 2 - 2, y + h - 1, 5, 1, PAL_WHITE);
    plat_rect(x + w / 2 - 1, y + h, 3, 1, PAL_WHITE);
    plat_rect(x + w / 2, y + h + 1, 1, 1, st->outline);
    plat_rect(x + w / 2 - 3, y + h - 1, 1, 1, st->outline);
    plat_rect(x + w / 2 + 3, y + h - 1, 1, 1, st->outline);
    plat_rect(x + w / 2 - 2, y + h, 1, 1, st->outline);
    plat_rect(x + w / 2 + 2, y + h, 1, 1, st->outline);
    ui_text_wrap_n(x + 4, y + 3, w - 8, cr.talk, st->text, cr.talk_pos);
    if (cr.talk_pos < cr.talk_len) plat_text(x + w - 9, y + h - 9, STR_ICON_NOTE,
                                             PAL_PAINT(PAINT_ROSE, 1));
}

/* CR9: is a sparkle still flying? (the pane is redrawn every tick while one is) */
static int sparks_alive(void)
{
    int i;
    for (i = 0; i < CR_SPARKS; i++)
        if (cr.spark[i].life) return 1;
    return 0;
}

static void draw_pane(void)
{
    Stage sg;
    const UiStyle *st;
    int x = crl.px, y = crl.py, w = crl.pw, h = crl.ph;
    int ix = x + 3, iy = y + 3, iw = w - 6, ih = h - 6;
    int floor_y = iy + ih * 7 / 10, feet = iy + ih - 20 - (crl.big ? 6 : 0);
    int cx = ix + iw / 2, status = cr_preview_status(), expr = cr_preview_expr();
    int hop = cr.hop ? -ui_wave((int)(9 - cr.hop) * 2, 36, crl.big ? 5 : 3) : 0;
    const CrView *v = pane_view(status, expr);
    int cam = v->cam, locked = v->locked, turn = cr.phase == CRP_TURN, flip = 0, panel, pre = 0;
    int use_name = cr.draft.name[0] && cr.phase != CRP_COPY;
    const char *label = use_name ? cr.draft.name : doomo_species_names[v->look.species % SPECIES_COUNT];
    uint32_t pane_k = 0;
    const DoomoImage *im;
    stage_colors(&sg);
    st = ui_style(sg.style);
    if (hop > 0) hop = -hop;
    /* the picture first (it may be drawn now), so the panel's key knows it */
    if (turn || cam == CAM_BACK) im = turn_image(v, status, &flip, !turn);
    else if (cam == CAM_BUST) im = bust_image(v, status, expr);
    else if (cam == CAM_LEGS) im = legs_image(v, status, expr);
    else im = body_image(v, status, expr);
    /* CR9 (CR_CALM): the stage stands still, so the pane is a retained panel (GBA): put back from
     * the last frame while the picture, the hop, the bubbles and the name plate are unchanged */
    panel = UI_PANELS && CR_CALM && !turn && !sparks_alive();
    if (panel) {
        uint32_t k = ui_key_int(ui_panel_key(), im ? (int32_t)(im->uid & 0x7FFFFFFFu) : -1);
        k = ui_key_int(k, cam | locked << 3 | crl.big << 4 | sg.style << 5 | cr.spooky << 12 | cr.mode << 13 |
                              cr_is_hellish() << 16 | (int)cr.hop << 17);
        k = ui_key_int(k, ui_window_glint(x, y, w, h));
        k = use_name ? ui_key_str(k, label) : ui_key_int(k, v->look.species);
        if (cr.talk) k = ui_key_int(ui_key_str(k, cr.talk), cr.talk_pos);
        pane_k = k;
        pre = cr_region_pre(CRR_PANE, k);               /* S3-3: a new picture is drawn before the panel */
        if (!pre) {
            switch (cr_region(CRR_PANE, PANEL_CR_PANE, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), k)) {
            case 2: return;                             /* G2-CR: on both held pages already */
            case 0:
                ui_window_shadow(x, y, w, h);           /* kept: its drop shadow only */
                plat_panel_end();
                return;
            default: break;
            }
            plat_panel_solid();                         /* a still backdrop (CR_CALM) */
        }
    } else {
        cr.hd_n[CRR_PANE] = 0;                          /* G2-CR: drawn plainly: again on the next tick */
    }
    /* frame */
#if !defined(DOOMO_PLATFORM_PS1)
    plat_ui_loops();                            /* S3-3 (S2-5): the platform's scaled-image loop for the figure below */
#endif
    ui_window_shadow(x, y, w, h);
    ui_round_rect(x, y, w, h, 3, st->outline);
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, 2, sg.wall);
    if (cam != CAM_BUST || turn) {
        plat_rect(x + 1, floor_y, w - 2, iy + ih - floor_y, sg.floor);
        plat_rect(x + 1, floor_y, w - 2, 1, sg.edge);
        ui_fill_ellipse(cx, feet + 1, iw / 2 - 3, crl.big ? 7 : 5, sg.edge);
        ui_fill_ellipse(cx, feet - 1, iw / 2 - 4, crl.big ? 7 : 5, sg.platform);
    }

    if (turn || cam == CAM_BACK) {
        int sc = crl.ftr_scale;
        int fw = im->w * sc, fh = im->h * sc;
        int b = ui_wave((int)cr.t, 14, 2);
        ui_fill_ellipse(cx, feet, fw / 4 + 2, crl.big ? 4 : 3, sg.shadow);
        plat_image(cx - fw / 2, feet - fh + 2 + (turn ? 0 : hop), im, sc, flip ? IMG_FLIPX : 0, 0);
        if (turn) {                           /* turn arrows */
            plat_text(ix + 3 - (b > 0), feet - fh / 2, STR_ICON_ARROW_L, st->accent);
            plat_text(ix + iw - 9 + (b > 0), feet - fh / 2, STR_ICON_ARROW_R, st->accent);
        } else {
            ui_text_center(cx, iy + 3, "Back view", st->text_dim);
        }
    } else if (cam == CAM_BUST) {
        if (im) {
            int sc = crl.big ? crl.por_scale : 2, bw = im->w * sc, bh = im->h * sc;
            int by = iy + (ih - 15 - bh) / 2 + hop / 2;
            plat_image(cx - bw / 2, by, im, sc, 0, 0);
        }
    } else if (cam == CAM_LEGS) {
        int sc = crl.big ? 3 : 2;
        if (im) {
            int fw = im->w * sc, fh = im->h * sc;
            ui_fill_ellipse(cx, feet, fw / 3, crl.big ? 5 : 3, sg.shadow);
            plat_image(cx - fw / 2, feet - fh + 2 + hop / 2, im, sc, 0, 0);
        }
    } else {
        int sc = crl.fig_scale;
        if (im) {
            int fw = im->w * sc, fh = im->h * sc;
            int sq = cr.hop > 6 ? 1 : 0;
            ui_fill_ellipse(cx, feet, fw / 4 + (hop < -2 ? -2 : 1), crl.big ? 4 : 2, sg.shadow);
            plat_image(cx - fw / 2, feet - fh + 1 + hop + sq, im, sc, 0, 0);
        }
    }
    draw_sparks(cx, feet, ix, iy, iw, ih);
    /* The list and grid footers explain a lock. Keep the part itself visible. */
    name_plate(cx, iy + ih - 10, w - 4, locked, label);
    if (cr.talk && !locked) speech_bubble(ix + 3, iy + 3, iw - 6);
    if (cr.spooky && !locked)
        ui_text_outline(ix + 4, iy + 3 + (cr.talk ? 30 : 0), "POSSESSED!", PAL_PAINT(PAINT_CHERRY, 1),
                        PAL_RAMP(RAMP_BLOOD, 0));
    if (pre) cr_region_pre_end(CRR_PANE, PANEL_CR_PANE, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), pane_k, 1, 0, 0);
    else if (panel) plat_panel_end();
    if (turn) {
        int b = ui_wave((int)cr.t, 20, 1) > 0;
        ui_frame(x - 1 - b, y - 1 - b, w + 2 + 2 * b, h + 2 + 2 * b, PAL_UI_GOLD);
    }
}

/* ====================================================================== */
/* option list                                                              */
static void draw_value(const CrRow *row, int vx_right, int y, int maxw, int sel)
{
    const UiStyle *st = ui_style(list_style());
    char buf[48], buf2[48];
    int idx, locked = 0, n;
    uint8_t vc = st->text;
    if (sel && cr.browse >= 0 && (row->kind != RK_ACTION)) { idx = cr.browse; locked = 1; }
    else if (sel && cr.browse >= 0) { idx = cr.browse; locked = cr_value_locked(row, idx); }
    else idx = cr_row_value(&cr.draft, row);
    n = cr_row_count(row);
    switch (row->kind) {
    case RK_SLIDER: {
        /* CR-BODY: the value is the distance from the default ("+3", "-2", "0"); the bar has a notch at the default */
        const CrSlider *sl = cr_slider_of(row);
        int def = sl ? sl->def : 0;
        int dist = idx - def;
        if (RES_F_IS_LOOK(row->field)) dist *= opt2_get(OPT_SLIDER_RANGE) + 1;   /* CR-SLIDERX: the build sliders' effect under the cheat ("+9" at x3); voice and personality are not scaled */
        doomo_snprintf(buf, sizeof(buf), "%s%d", dist > 0 ? "+" : "", dist);
        {
            int tw = ui_text_width(buf), sw = DOOMO_MIN(maxw - tw - 4, crl.big ? 58 : 34);
            if (sw >= 8) mini_slider(vx_right - tw - 4 - sw, y, sw, idx, n - 1, sel, def);
            ui_text(vx_right - tw, y, buf, vc);
        }
        return; }
    case RK_FLAG:
        toggle_switch(vx_right - 17, y, idx, sel);
        return;
    case RK_PAINT: case RK_PAINT_NONE: case RK_SKIN: {
        const char *nm = locked ? "???" : cr_choice_name(row, idx, buf2);
        const char *f;
        int tw;
        if (!sel && ui_text_width(nm) > maxw - 14) {      /* tight: swatch only */
            swatch(vx_right - 18, y, 18, 8, row->kind, idx, locked);
            return;
        }
        f = sel ? cr_marquee(nm, maxw - 14, buf) : cr_fit(nm, maxw - 14, buf);
        tw = ui_text_width(f);
        swatch(vx_right - tw - 13, y, 11, 8, row->kind, idx, locked);
        ui_text(vx_right - tw, y, f, locked ? st->text_dim : vc);
        return; }
    default: {
        const char *nm = locked ? "???" : cr_choice_name(row, idx, buf2);
        const char *f = sel ? cr_marquee(nm, maxw - (locked ? 8 : 0), buf)
                            : cr_fit(nm, maxw - (locked ? 8 : 0), buf);
        int tw = ui_text_width(f);
        if (locked) cr_padlock(vx_right - tw - 8, y + 1, st->text_dim, st->fill);
        else if (row->kind == RK_ACTION && cr_value_locked(row, idx))
            cr_padlock(vx_right - tw - 8, y + 1, st->text_dim, st->fill);
        ui_text(vx_right - tw, y, f, locked ? st->text_dim : vc);
        return; }
    }
}

/* On the handheld, keep the selected value's detail while it is being
 * changed, then explain the row in the same space. The main button bar
 * remains available throughout. Long help starts at its beginning. */
static uint32_t footer_help_tick(const CrRow *row)
{
    uint32_t rest = DOOMO_MIN((uint32_t)cr.row_t, cr.t - cr.changed_t);
    if (crl.big || cr.phase != CRP_MAIN || !row || !cr_row_help(row)[0] || cr.browse >= 0 || rest < 120) return 0;
    return rest - 119;
}

static void draw_footer(const CrRow *row, int x, int y, int w)
{
    const UiStyle *st = ui_style(list_style());
    char buf[64], b2[48], b3[48];
    const char *s = "";
    uint8_t c = st->text_dim;
    int idx;
    if (!row) return;
    idx = cr.browse >= 0 ? cr.browse : cr_row_value(&cr.draft, row);
    if (cr.browse >= 0 && cr_value_locked(row, idx)) {
        /* CR6: the whole hint, never cut: a marquee on the GBA, two lines on big screens */
        const PartMeta *m = cr_choice_meta(row, idx);
        cr_padlock(x + 1, y + 1, PAL_PAINT(PAINT_CHERRY, 1), st->fill);
        if (crl.big) {
            ui_text(x + 9, y, cr_fit(m ? part_meta_name(m) : "Locked!", w - 10, b2), PAL_PAINT(PAINT_CHERRY, 0));
            ui_text(x, y + 11, cr_marquee(cr_lock_hint(row, idx), w, b3), PAL_PAINT(PAINT_CHERRY, 0));
        } else {
            doomo_snprintf(buf, sizeof(buf), "%s%s%s", m ? lang_tr(part_meta_name(m)) : "", m ? ": " : "", lang_tr(cr_lock_hint(row, idx)));
            ui_text(x + 9, y, cr_marquee(buf, w - 10, b2), PAL_PAINT(PAINT_CHERRY, 0));
        }
        return;
    }
    if (footer_help_tick(row)) {
        ui_text(x, y, marquee_at(cr_row_help(row), w, b2, footer_help_tick(row) - 1), c);
        return;
    }
    switch (row->kind) {
    case RK_SLIDER:
        doomo_snprintf(buf, sizeof(buf), "%s " STR_ICON_ARROW_L STR_ICON_ARROW_R " %s",
                       row->names ? lang_tr(row->names[0]) : "", row->names ? lang_tr(row->names[1]) : "");
        s = buf;
        break;
    case RK_ENUM: case RK_DEEP: {
        const PartMeta *m = cr_choice_meta(row, idx);
        const char *detail = m ? doomo_part_sets[m->set].name : cr_choice_name(row, idx, b3);
        int tw;
        doomo_snprintf(buf, sizeof(buf), "%d/%d", cr_visible_pos(row, idx) + 1, cr_visible_count(row));
        tw = ui_text_width(buf);
        ui_text(x, y, cr_fit(detail, w - tw - 5, b2), st->text);
        ui_text(x + w - tw, y, buf, st->text_dim);
        return; }
    case RK_PAINT: case RK_PAINT_NONE: case RK_SKIN:
        doomo_snprintf(buf, sizeof(buf), lang_tr(STR_ICON_A " palette  %s"), lang_tr(cr_choice_name(row, idx, b3)));
        s = buf;
        break;
    case RK_NAME:  s = STR_ICON_A " type  " STR_ICON_ARROW_L STR_ICON_ARROW_R " idea"; break;
    case RK_NICK:  s = STR_ICON_A " type  " STR_ICON_ARROW_L STR_ICON_ARROW_R " idea"; break;
    case RK_FLAG: case RK_RFLAG: s = STR_ICON_A " toggle"; break;
    case RK_DISTRICT:
        s = cr.district_fixed ? (cr.mode == CR_PLAYER ? "Home sweet home!" : "Their home stays put")
                              : STR_ICON_ARROW_L STR_ICON_ARROW_R " pick a side";
        break;
    case RK_ACTION:
        if (row->aux == CA_TEST_VOICE) s = STR_ICON_A " hear catchphrase";
        else if (row->aux == CA_MATCH_TRIM) s = "Use top colour";
        else if (row->aux == CA_MATCH_FUR) s = STR_ICON_A " hair = fur colour";
        else {
            if (crl.big)
                doomo_snprintf(buf, sizeof(buf), STR_ICON_ARROW_L STR_ICON_ARROW_R " browse  "
                               STR_ICON_A " apply   %d/%d", idx + 1, cr_row_count(row));
            else
                doomo_snprintf(buf, sizeof(buf), STR_ICON_ARROW_L STR_ICON_ARROW_R " browse  "
                               STR_ICON_A " apply");
            s = buf;
        }
        break;
    default: break;
    }
    ui_text(x, y, cr_fit(s, w, b2), c);
}

static void draw_persona_panel(int x, int y, int w, int h)
{
    const UiStyle *st = ui_style(list_style());
    int pt = persona_type(&cr.draft), q = RES_PERSONA(&cr.draft, PERS_QUIRK) / 4;
    char text[200];
    int fitn, total, pages, page, skip, nb;
    if (h < 22) return;
    ui_round_rect(x, y, w, h, 3, st->outline);
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, 2, st->fill_hi);
    ui_heart(x + 8, y + 6, 3 + ((cr.t / 10) & 1), PAL_PAINT(PAINT_ROSE, 1));
    ui_text_shadow(x + 15, y + 2, doomo_persona_type_names[pt], st->accent, st->outline);
    /* description, quirk and a hello in their own words - paged when short */
    doomo_snprintf(text, sizeof(text), "%s %s \"%s\"", cr_persona_desc[pt],
                   cr_quirk_names[DOOMO_CLAMP(q, 0, 3)], cr_persona_greet[pt]);
    fitn = (h - 13) / FONT_LINE;
    if (fitn < 1) return;
    total = ui_text_wrap(0, 0, w - 10, text, 0, 0);
    pages = (total + fitn - 1) / fitn;
    page = pages > 1 ? (int)(cr.t / 75) % pages : 0;
    skip = ui_wrap_skip(text, w - 10, page * fitn);
    nb = ui_wrap_skip(text + skip, w - 10, fitn);
    ui_text_wrap_n(x + 5, y + 12, w - 10, text + skip, st->text, nb);
    if (pages > 1) {
        int i;
        for (i = 0; i < pages; i++)
            plat_rect(x + w - 6 - (pages - i) * 4, y + 4, 2, 2, i == page ? st->accent : st->fill_lo);
    }
}

static void draw_home_panel(int x, int y, int w, int h)
{
    const UiStyle *st = ui_style(list_style());
    int hell = cr.district == DISTRICT_HELLVILE && cr.mode != CR_PLAYER;
    uint8_t sky = hell ? PAL_RAMP(RAMP_VAPE, 2) : PAL_RAMP(RAMP_SKY, 6);
    uint8_t sky_l = hell ? PAL_RAMP(RAMP_VAPE, 3) : PAL_RAMP(RAMP_SKY, 7);
    uint8_t grass = hell ? PAL_RAMP(RAMP_STONE, 2) : PAL_RAMP(RAMP_GRASS, 5);
    uint8_t grass_d = hell ? PAL_RAMP(RAMP_STONE, 1) : PAL_RAMP(RAMP_GRASS, 3);
    uint8_t wall = hell ? PAL_RAMP(RAMP_VAPE, 4) : PAL_RAMP(RAMP_PASTEL_PINK, 6);
    uint8_t wall_d = hell ? PAL_RAMP(RAMP_VAPE, 1) : PAL_RAMP(RAMP_PASTEL_PINK, 3);
    uint8_t wall_l = hell ? PAL_RAMP(RAMP_VAPE, 5) : PAL_RAMP(RAMP_PASTEL_PINK, 7);
    uint8_t roof = hell ? PAL_RAMP(RAMP_BLOOD, 3) : PAL_PAINT(PAINT_SKY, 1);
    uint8_t roof_d = hell ? PAL_RAMP(RAMP_BLOOD, 1) : PAL_PAINT(PAINT_SKY, 0);
    uint8_t win = hell ? PAL_RAMP(RAMP_STONE, 1) : PAL_PAINT(PAINT_SKY, 2);
    uint8_t tc = hell ? PAL_WHITE : PAL_RAMP(RAMP_SKY, 1);
    uint8_t lit = PAL_UI_GOLD;
    char buf[64];
    int floor, room, i, j, bw, bx, by, bh, cw, chh, rows, gy, t = (int)cr.t;
    if (h < 30) return;
    ui_round_rect(x, y, w, h, 3, st->outline);
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, 2, sky);
    plat_rect(x + 3, y + 1, w - 6, (h - 2) / 3, sky_l);
    plat_checker(x + 2, y + 1 + (h - 2) / 3, w - 4, 1, sky_l);
    gy = y + h - (crl.big ? 16 : 11);                       /* ground line */
    plat_rect(x + 1, gy, w - 2, y + h - 1 - gy - 1, grass);
    plat_rect(x + 1, gy, w - 2, 1, grass_d);
    /* clouds / stars */
    for (i = 0; i < 3; i++) {
        int cx = x + 8 + ((i * 47 + t / 6) % DOOMO_MAX(w - 16, 1)), cy = y + 4 + i * 5;
        if (hell) plat_rect(cx, cy, 1, 1, PAL_RAMP(RAMP_LAVA, 6));
        else { plat_rect(cx, cy, 7, 2, PAL_WHITE); plat_rect(cx + 2, cy - 1, 3, 1, PAL_WHITE); }
    }
    if (cr.mode == CR_PLAYER) {
        /* your cottage */
        bw = DOOMO_MIN(w / 3, 60);
        bh = DOOMO_MIN(gy - y - 12, bw * 3 / 4);
        bx = x + (w - bw) / 2;
        by = gy - bh;
        ui_round_rect(bx - 1, by - 1, bw + 2, bh + 1, 1, PAL_RAMP(RAMP_WOOD, 2));
        plat_rect(bx, by, bw, bh, PAL_RAMP(RAMP_CANDY, 6));
        for (i = 0; i < bw / 2 + 2; i++)
            plat_rect(bx - 2 + i, by - 1 - i, bw + 4 - 2 * i, 1, PAL_PAINT(PAINT_ROSE, i < 2 ? 0 : 1));
        plat_rect(bx + bw / 2 - 3, gy - DOOMO_MIN(10, bh - 2), 6, DOOMO_MIN(10, bh - 2), PAL_RAMP(RAMP_WOOD, 3));
        plat_rect(bx + 3, by + 3, 6, 5, lit);
        plat_rect(bx + bw - 9, by + 3, 6, 5, lit);
        ui_heart(bx + bw / 2, by - bw / 2 - 4 + ui_wave(t, 30, 1), 3, PAL_PAINT(PAINT_ROSE, 1));
        ui_text_center(x + w / 2, y + h - (crl.big ? 12 : 9), "Your cottage!", PAL_WHITE);
        return;
    }
    cr_home_floor_room(cr.home_id, &floor, &room);
    /* a slice of the apartment block around the home's floor */
    cw = DOOMO_MIN((w - 20) / 10, crl.big ? 14 : 10);
    chh = crl.big ? 11 : 7;
    bw = cw * 10 + 5;
    bx = x + (w - bw) / 2;
    rows = (gy - y - (crl.big ? 24 : 18) - (hell ? 3 : 0)) / chh;
    rows = DOOMO_CLAMP(rows, 1, 6);
    bh = rows * chh + 4;
    by = gy - bh;
    plat_rect(bx - 1, by, bw + 2, bh, wall_d);
    plat_rect(bx, by, bw, bh, wall);
    plat_rect(bx + 1, by, 2, bh, wall_l);
    plat_rect(bx + bw - 2, by, 1, bh, wall_d);
    plat_rect(bx - 3, by - 3, bw + 6, 3, roof);
    plat_rect(bx - 3, by - 1, bw + 6, 1, roof_d);
    if (hell) for (i = 0; i < bw; i += 6) plat_rect(bx + i, by - 6, 3, 3, roof);
    {
        int bottom = DOOMO_MAX(1, floor - rows / 2), topf;
        if (bottom + rows - 1 > 50) bottom = 50 - rows + 1;
        topf = bottom + rows - 1;
        for (j = 0; j < rows; j++) {
            int fl = topf - j;
            for (i = 0; i < 10; i++) {
                int wx = bx + 3 + i * cw, wy = by + 3 + j * chh;
                int here = cr.home_id >= 0 && fl == floor && i + 1 == room;
                int slot = cr.district * DOOMO_DISTRICT_SIZE + (fl - 1) * 10 + i;
                int taken = slot < DOOMO_MAX_RESIDENTS && TOWN_RES(slot)->status != RES_EMPTY;
                uint8_t c = here ? (((t / 8) & 1) ? lit : PAL_WHITE) : taken ? lit : win;
                plat_rect(wx, wy, cw - 3, chh - 3, c);
                plat_rect(wx, wy, cw - 3, 1, here ? PAL_WHITE : ui_lighter(c));
                if (here) {
                    ui_frame(wx - 1, wy - 1, cw - 1, chh - 1, PAL_PAINT(PAINT_ROSE, 1));
                    ui_heart(wx + (cw - 3) / 2, wy - 4 + ui_wave(t, 24, 1), 2, PAL_PAINT(PAINT_ROSE, 1));
                }
            }
        }
    }
    /* entrance on the ground floor */
    if (floor <= rows) plat_rect(bx + bw / 2 - 3, gy - 5, 6, 5, PAL_RAMP(RAMP_WOOD, 3));
    ui_text(x + 5, y + 2, cr_home_names[hell], tc);
    if (cr.home_id >= 0)
        doomo_snprintf(buf, sizeof(buf), "Floor %d Room %d", floor, room);
    else
        doomo_snprintf(buf, sizeof(buf), "No free homes!");
    ui_text_center(x + w / 2, y + h - (crl.big ? 12 : 9), buf, PAL_WHITE);
    if (cr.mode == CR_NEW && crl.big) {
        doomo_snprintf(buf, sizeof(buf), "%d free", town_count_district(cr.district, RES_EMPTY));
        ui_text(x + w - 5 - ui_text_width(buf), y + 2, buf, tc);
    }
}

/* Keep a value column even for long translated labels. Short labels give the
 * unused space back to the value. */
static int label_width(const CrRow *row, int inner_r)
{
    int space = inner_r - crl.lx - 22;
    return DOOMO_MIN(ui_text_width(cr_row_label(row)), space * 3 / 5);
}

static void draw_list_row(const CrRow *row, int ry, int sel, int is_cur, int inner_r, const UiStyle *st)
{
    int x = crl.lx, lw = label_width(row, inner_r), right = inner_r - 3;
    char b[48];
    if (is_cur && cr.phase != CRP_TURN) {
        int shake = cr.pick_err ? ((cr.pick_err & 2) ? 1 : -1) : 0;
        ui_round_rect(x + 3 + shake, ry - 1, inner_r - x - 2, crl.row_h, 2, st->fill_hi);
        plat_rect(x + 3 + shake, ry, 2, crl.row_h - 2, st->outline);
        if (sel) still_cursor(x + 6 + shake, ry + 1);
    }
    ui_text(x + 15, ry + 1, cr_fit(cr_row_label(row), lw, b), st->text);
    draw_value(row, right, ry + 1, right - (x + 15 + lw + 4), sel);
}

static int value_moves(const CrRow *row, int inner_r)
{
    char b[48];
    int maxw, idx, locked;
    if (!row) return 0;
    maxw = inner_r - crl.lx - 22 - label_width(row, inner_r);
    if (cr.browse >= 0) { idx = cr.browse; locked = row->kind != RK_ACTION || cr_value_locked(row, idx); }
    else { idx = cr_row_value(&cr.draft, row); locked = 0; }
    switch (row->kind) {
    case RK_SLIDER: case RK_FLAG: return 0;
    case RK_PAINT: case RK_PAINT_NONE: case RK_SKIN:
        return ui_text_width(locked ? "???" : cr_choice_name(row, idx, b)) > maxw - 14;
    default:
        return ui_text_width(locked ? "???" : cr_choice_name(row, idx, b)) > maxw - (locked ? 8 : 0);
    }
}

/* CR9: will the footer scroll (a marquee changes every 7 ticks)? */
static int footer_moves(const CrRow *row)
{
    int idx;
    if (!row) return 0;
    if (footer_help_tick(row)) return ui_text_width(cr_row_help(row)) > crl.lw - 14;
    idx = cr.browse >= 0 ? cr.browse : cr_row_value(&cr.draft, row);
    if (crl.big) return cr.browse >= 0 && cr_value_locked(row, idx) && ui_text_width(cr_lock_hint(row, idx)) > crl.lw - 14;
    return cr.browse >= 0 && cr_value_locked(row, idx);
}

/* CR9: everything the list's pixels depend on but the selected row (in the panel's hole) */
static uint32_t list_key(int top, int glint, int inner_r)
{
    uint32_t k = ui_panel_key();
    uint32_t help_tick = footer_help_tick(cr_cur_row());
    const uint8_t *p = (const uint8_t *)&cr.draft;
    size_t i;
    for (i = 0; i < sizeof(cr.draft); i++) k = (k ^ p[i]) * 16777619u;
    for (i = 0; i < sizeof(cr.dd); i++) k = (k ^ cr.dd[i]) * 16777619u;
    k = ui_key_str(k, cr.nick);
    k = ui_key_int(k, list_style() | cr.tab << 4 | top << 8 | cr.row[cr.tab] << 16 | cr.show << 24 | crl.big << 26);
    k = ui_key_int(k, cr.browse | cr.district << 16 | cr.district_fixed << 17 | cr.mode << 18);
    k = ui_key_int(k, cr.preset_i | cr.outfit_i << 8 | cr.voice_i << 16);
    k = ui_key_int(k, cr.home_id);
    k = ui_key_int(k, glint);
    k = ui_key_int(k, cr.pick_err);                   /* the selected row shakes */
    k = ui_key_int(k, help_tick != 0);
    if (help_tick && footer_moves(cr_cur_row())) k = ui_key_int(k, (int)((help_tick - 1) / 7));
    if ((!help_tick && footer_moves(cr_cur_row())) || value_moves(cr_cur_row(), inner_r))
        k = ui_key_int(k, (int)(cr.t / 7));
    return k;
}

static void draw_list(void)
{
    const UiStyle *st;
    const CrTab *tab = &cr_tabs[cr.tab];
    int style = list_style();
    int x = crl.lx, y = crl.ly, w = crl.lw, h = crl.lh;
    int top = cr.top[cr.tab], vis = crl.rows, i, n = tab->nrows, shown = 0, drawn = 0, top_ord = 0;
    int bar, inner_r;
    /* CR9: on the main list the window is a retained panel (GBA): put back from the last frame while
     * nothing in it changes (the cursor and arrow stand still). Not under the persona / home panels
     * (animated). */
    int panel = UI_PANELS && cr.phase == CRP_MAIN && cr.tab != CR_TAB_PERSONA && cr.tab != CR_TAB_HOME;
    int pre = 0;
    uint32_t list_k = 0;
    /* CR6: only the rows the current mode shows (cr_row_shown) */
    for (i = 0; i < n; i++) {
        if (!cr_row_shown(cr.tab, i)) continue;
        if (i < top) top_ord++;
        shown++;
    }
    bar = shown > vis;
    inner_r = x + w - (bar ? 12 : 7);
    st = ui_style(style);
    /* (its rect stops above the button bar, drawn after it) */
    if (panel) {
        list_k = list_key(top, ui_window_glint(x, y, w, h), inner_r);
        pre = cr_region_pre(CRR_LIST, list_k);     /* S3-3: a new page is drawn before the panel */
        if (!pre) {
            switch (cr_region(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), list_k)) {
            case 2: return;                        /* G2-CR: on both held pages already */
            case 0:
                ui_window_shadow(x, y, w, h);      /* kept: its drop shadow only */
                plat_panel_end();
                return;
            default: break;
            }
        }
    } else {
        cr.hd_n[CRR_LIST] = 0;
    }
    if (panel && !pre && CR_CALM) plat_panel_solid();      /* a still backdrop */
    ui_window(x, y, w, h, style);
    /* The rail marks the active tab. Only repeat the section when its
     * caption has scrolled off the top of the list. */
    {
        const char *mode = cr.show == CR_SHOW_SIMPLE ? "Basics" : "Details";
        const char *name = tab->name;
        const char *section = cr_row_section(cr.tab, cr.row[cr.tab]);
        int room = w - 16 - ui_text_width(mode) - 8;
        char title[64], b[48];
        if (top > 0 && tab->rows[top].kind != RK_HEADER && section[0] &&
            strcmp(section, cr_row_section(cr.tab, top)) == 0) {
            doomo_snprintf(title, sizeof(title), "%s " STR_ICON_ARROW_R " %s",
                           lang_tr(tab->shortname), lang_tr(section));
            name = ui_text_width(title) <= room ? title : section;
        } else if (ui_text_width(name) > room) {
            name = tab->shortname;
        }
        ui_text(x + 7, y + 5, cr_fit(name, room, b), st->text);
        ui_text(x + w - 7 - ui_text_width(mode), y + 5, mode, st->text_dim);
        plat_rect(x + 5, y + (crl.big ? 17 : 15), w - 10, 1, st->outline);
    }
    for (i = top; i < n && drawn < vis; i++) {
        const CrRow *row = &tab->rows[i];
        int ry = crl.rows_y + drawn * crl.row_h;
        int sel = i == cr.row[cr.tab] && cr.phase == CRP_MAIN;
        int is_cur = i == cr.row[cr.tab];
        if (!cr_row_shown(cr.tab, i)) continue;
        drawn++;
        if (row->kind == RK_HEADER) {
            char b[48];
            const char *label = cr_fit(row->label, inner_r - x - 16, b);
            int start = x + 7 + ui_text_width(label) + 4;
            ui_text(x + 7, ry + 1, label, st->text_dim);
            if (start < inner_r) plat_rect(start, ry + 5, inner_r - start, 1, st->fill_lo);
            continue;
        }
        draw_list_row(row, ry, sel, is_cur, inner_r, st);
    }
    if (bar) {
        /* CR9: still arrows (no bob), so the list stays put between changes */
        int bx = x + w - 8, th = vis * crl.row_h - 2;
        int thumb = DOOMO_MAX(5, th * vis / shown);
        int tyy = crl.rows_y + (th - thumb) * top_ord / DOOMO_MAX(1, shown - vis);
        ui_round_rect(bx, crl.rows_y, 3, th, 1, st->fill_lo);
        ui_round_rect(bx, tyy, 3, thumb, 1, st->accent);
        if (top_ord > 0) {                         /* ui_scroll_arrows' up arrow at rest */
            int ax = bx - 1, ay = crl.rows_y - 5;
            plat_rect(ax, ay + 2, 5, 1, st->outline);
            plat_rect(ax + 1, ay + 1, 3, 1, st->accent);
            plat_rect(ax + 2, ay, 1, 1, st->accent);
            plat_rect(ax + 1, ay + 2, 3, 1, st->accent);
        }
        if (top_ord + vis < shown) {               /* ... and its down arrow */
            int ax = bx - 1, ay = crl.rows_y + th + 1;
            plat_rect(ax, ay, 5, 1, st->outline);
            plat_rect(ax + 1, ay, 3, 1, st->accent);
            plat_rect(ax + 1, ay + 1, 3, 1, st->accent);
            plat_rect(ax + 2, ay + 2, 1, 1, st->accent);
        }
    }
    /* extra panels under short tabs */
    {
        int used = DOOMO_MIN(vis, shown) * crl.row_h;
        int py = crl.rows_y + used + 2, ph = crl.foot_y - 3 - py;
        if (cr.tab == CR_TAB_PERSONA) draw_persona_panel(x + 6, py, w - 12, ph);
        if (cr.tab == CR_TAB_HOME) draw_home_panel(x + 4, py, w - 8, ph);
    }
    plat_rect(x + 5, crl.foot_y - 2, w - 10, 1, st->fill_lo);
    if (cr.phase == CRP_MAIN) {
        draw_footer(cr_cur_row(), x + 7, crl.foot_y, w - 14);
        /* CR6: on big screens a second line says what the row is for */
        if (crl.big && !(cr.browse >= 0 && cr_value_locked(cr_cur_row(), cr.browse))) {
            char b2[48];
            ui_text(x + 7, crl.foot_y + 11, cr_fit(cr_row_help(cr_cur_row()), w - 14, b2), st->text_dim);
        }
    }
    if (pre) cr_region_pre_end(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), list_k, CR_CALM, 0, 0);
    else if (panel) plat_panel_end();
}

/* ====================================================================== */
/* option picker                                                            */
/* CR12: the i-th choice at or after `from` that the draft's age may see, or -1 */
static int pick_nth_visible(const CrRow *row, int from, int i)
{
    int n = cr_row_count(row), v;
    for (v = from; v < n; v++)
        if (!cr_value_hidden(row, v) && i-- == 0) return v;
    return -1;
}

static void draw_pick(void)
{
    const UiStyle *st;
    const CrRow *row = cr_cur_row();
    int x = crl.lx, y = crl.ly, w = crl.lw, h = crl.lh, i, n, vis = cr_pick_rows();
    int rh = 12, ry0 = y + 19, t = (int)cr.phase_t;
    char buf[48], b2[48];
    int cr_pick_top_visible;
    if (!row) return;
    n = cr_row_count(row);
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, t)) return;
    st = ui_style(WIN_CREAM);
    {   /* CR12: choices above the draft's age are not listed, nor counted */
        int nv = cr_visible_count(row), top = cr.pick_top;
        doomo_snprintf(buf, sizeof(buf), "%d/%d", cr_visible_pos(row, cr.pick_sel) + 1, nv);
        n = nv;
        while (top < cr_row_count(row) && cr_value_hidden(row, top)) top++;
        cr_pick_top_visible = top;
    }
    ui_text(x + 7, y + 5, cr_fit(cr_row_label(row), w - 20 - ui_text_width(buf), b2), st->text);
    ui_text(x + w - 8 - ui_text_width(buf), y + 5, buf, st->text);
    for (i = 0; i < vis; i++) {
        int idx = pick_nth_visible(row, cr_pick_top_visible, i), yy = ry0 + i * rh;
        int locked, sel;
        if (idx < 0) break;
        locked = cr_value_locked(row, idx);
        sel = idx == cr.pick_sel;
        int cur = idx == cr.pick_orig;
        const char *nm = locked ? "???" : cr_choice_name(row, idx, b2);
        if (sel) {
            int shake = cr.pick_err ? ((cr.pick_err & 2) ? 2 : -2) : 0;
            cr_pill(x + 11 + shake, yy - 1, w - 26, rh, st->accent_d, ui_darker(st->accent_d),
                    ui_lighter(st->accent_d));
            ui_cursor(x + 3, yy + 1);
        }
        if (cur) ui_star(x + w - 21, yy + 4, 3, PAL_UI_GOLD);
        if (locked) cr_padlock(x + 15, yy + 1, st->text_dim, sel ? st->accent_d : st->fill);
        ui_text(x + (locked ? 23 : 15), yy + 1, cr_fit(nm, w - 44, buf), locked ? st->text_dim : st->text);
    }
    if (n > vis) {
        int bx = x + w - 8, th = vis * rh - 2;
        int thumb = DOOMO_MAX(5, th * vis / n);
        int tyy = ry0 + (th - thumb) * cr_visible_pos(row, cr.pick_top) / DOOMO_MAX(1, n - vis);
        ui_round_rect(bx, ry0, 3, th, 1, st->fill_lo);
        ui_round_rect(bx, tyy, 3, thumb, 1, st->accent);
    }
    {
        int fy = y + h - 13;
        plat_rect(x + 5, fy - 2, w - 10, 1, st->fill_lo);
        if (cr_value_locked(row, cr.pick_sel)) {
            cr_padlock(x + 8, fy + 1, PAL_PAINT(PAINT_CHERRY, 1), st->fill);
            ui_text(x + 16, fy, cr_marquee(cr_lock_hint(row, cr.pick_sel), w - 22, buf), st->text);
        }
    }
}

/* ====================================================================== */
/* swatch grid                                                              */
static void draw_color(void)
{
    const UiStyle *st;
    const CrRow *row = cr_cur_row();
    int x = crl.lx, y = crl.ly, w = crl.lw, h = crl.lh, t = (int)cr.phase_t;
    int n, cols, rowsn, cw, chh, gx, gy, i, sx = 0, sy = 0;
    char buf[48], b2[48];
    if (!row) return;
    n = cr_row_count(row);
    cols = cr_color_cols(row);
    rowsn = (n + cols - 1) / cols;
    cw = DOOMO_MIN((w - 14) / cols, crl.big ? 20 : 16);
    chh = crl.big ? 16 : 12;
    gx = x + (w - cw * cols) / 2;
    gy = y + 20;
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, t)) return;
    st = ui_style(WIN_CREAM);
    ui_text(x + 7, y + 5, cr_fit(cr_row_label(row), w - 14, buf), st->text);
    for (i = 0; i < n; i++) {
        int cx = gx + (i % cols) * cw, cy = gy + (i / cols) * chh;
        if (i == cr.pick_sel) { sx = cx; sy = cy; continue; }
        swatch(cx + 1, cy + 1, cw - 2, chh - 2, row->kind, i, cr_value_locked(row, i));
        if (i == cr.pick_orig) plat_rect(cx + cw / 2 - 1, cy + chh - 2, 2, 1, st->outline);
    }
    /* the selected swatch: bigger, framed, bouncing */
    {
        int b = ui_wave((int)cr.t, 18, 1) > 0, shake = cr.pick_err ? ((cr.pick_err & 2) ? 2 : -2) : 0;
        int cx = sx - 2 + shake, cy = sy - 2 - b;
        ui_round_rect(cx - 1, cy - 1, cw + 4, chh + 4, 3, st->outline);
        ui_round_rect(cx, cy, cw + 2, chh + 2, 3, PAL_WHITE);
        swatch(cx + 2, cy + 2, cw - 2, chh - 2, row->kind, cr.pick_sel,
               cr_value_locked(row, cr.pick_sel));
        ui_sparkle(cx + cw + 2, cy, (int)(cr.t / 3) & 15, PAL_UI_GOLD);
    }
    {
        int ny = gy + rowsn * chh + 4;
        int locked = cr_value_locked(row, cr.pick_sel);
        const char *nm = locked ? "???" : cr_choice_name(row, cr.pick_sel, b2);
        ui_text_center(x + w / 2, ny, nm, locked ? st->text_dim : st->text);
        if (locked) {
            int lines = ui_text_wrap(0, 0, w - 16, cr_lock_hint(row, cr.pick_sel), 0, 0);
            if (ny + 11 + lines * FONT_LINE < y + h - 2) {
                ui_text_wrap(x + 8, ny + 11, w - 16, cr_lock_hint(row, cr.pick_sel), st->text, 1);
            } else {
                ui_text(x + 8, y + h - 13, cr_marquee(cr_lock_hint(row, cr.pick_sel), w - 16, buf), st->text);
            }
        }
    }
}

/* ====================================================================== */
/* START menu                                                               */
/* The menu window. Every entry listed (Undo, Redo and Reset with the Rows entry: 9) is too tall
 * for 240x160 with the usual spacing, so then the gaps between the groups and the bottom margin
 * shrink: the title pill stays on the screen and the button bar stays visible. */
void cr_menu_rect(CrMenuRect *m)
{
    uint8_t l[CM_COUNT];
    int n = cr_menu_list(l), gaps = 0, i, bot = 14;
    m->ih = crl.big ? 15 : 12;
    m->gap = 4;
    m->w = crl.big ? 190 : 172;
    for (i = 1; i < n; i++) if (cr_menu_group(l[i]) != cr_menu_group(l[i - 1])) gaps++;
    m->h = n * m->ih + gaps * m->gap + 12 + bot;
    if (m->h > crl.sh - (crl.big ? 24 : 22)) {
        m->gap = 2;
        bot = 10;
        m->h = n * m->ih + gaps * m->gap + 12 + bot;
    }
    m->x = (crl.sw - m->w) / 2;
    m->y = (crl.sh - m->h) / 2 - 2;
}

static void draw_menu(int held)
{
    const UiStyle *st;
    int sw = crl.sw, sh = crl.sh, ih;
    uint8_t l[CM_COUNT];
    int n = cr_menu_list(l), yy = 0, prev = -1;
    int w, h, x, y, i, t = (int)cr.phase_t;
    char buf[48];
    CrMenuRect m;
    cr_menu_rect(&m);
    x = m.x; y = m.y; w = m.w; h = m.h; ih = m.ih;
    if (!held) plat_shade_rect(0, 0, sw, sh, 9);
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, t)) return;
    st = ui_style(WIN_CREAM);
    ui_title(x + w / 2, y - 6, "Creator menu", WIN_CREAM);
    yy = y + 12;
    for (int k = 0; k < n; k++) {
        int en = 1, sel;
        const char *lbl;
        i = l[k];
        sel = i == cr.menu_sel;
        lbl = cr_menu_label(i, buf);
        if (prev >= 0 && cr_menu_group(i) != prev) {          /* a thin rule between the groups */
            plat_rect(x + 16, yy + m.gap / 2 - 1, w - 32, 1, st->fill_lo);
            yy += m.gap;
        }
        prev = cr_menu_group(i);
        if (sel) {
            cr_pill(x + 14, yy - 1, w - 28, ih - 1, st->accent_d, ui_darker(st->accent_d),
                    ui_lighter(st->accent_d));
            ui_cursor(x + 5, yy + 1 + (crl.big ? 1 : 0));
        }
        if (i == CM_DONE) ui_heart(x + 21, yy + 4 + (crl.big ? 1 : 0), 3, PAL_PAINT(PAINT_ROSE, 1));
        if (i == CM_RANDOM)
            ui_star(x + 21, yy + 4 + (crl.big ? 1 : 0), 3, PAL_UI_GOLD);
        else if (i == CM_SPOOKY) plat_text(x + 18, yy + 1, STR_ICON_SKULL, PAL_PAINT(PAINT_GRAPE, 1));
        else if (i == CM_UNDO) plat_text(x + 18, yy + 1, STR_ICON_ARROW_L, st->accent);
        else if (i == CM_REDO) plat_text(x + 18, yy + 1, STR_ICON_ARROW_R, st->accent);
        else if (i == CM_COPY) plat_text(x + 18, yy + 1, STR_ICON_SMILE, PAL_PAINT(PAINT_MINT, 0));
        else if (i == CM_RESET) plat_text(x + 18, yy + 1, STR_ICON_BOLT, PAL_UI_RED);
        else if (i == CM_QUIT) plat_text(x + 18, yy + 1, STR_ICON_X, PAL_UI_RED);
        ui_text(x + 28, yy + 1 + (crl.big ? 1 : 0), lbl, en ? st->text : st->text_dim);
        yy += ih;
    }
}

/* ====================================================================== */
/* A compact resident card maps the editor without changing its draft. */
static void draw_review(void)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    int x = crl.lx, y = crl.ly, w = crl.lw, h = crl.lh;
    int line = crl.big ? 13 : 9, row_h = crl.big ? 16 : 9;
    int first = y + (crl.big ? 86 : 64), i, floor = 0, room = 0, pre = 0;
    int panel = UI_PANELS && cr.phase_t >= 12;
    uint32_t key = ui_key_int(ui_panel_key(), 0x435256);
    char value[64], fitted[48];
    key = ui_key_int(key, cr.review_sel | cr.mode << 4 | cr.name_ok << 8);
    key = ui_key_str(key, cr.draft.name);
    key = ui_key_int(key, RES_STAGE(&cr.draft) | RES_SPECIES(&cr.draft) << 4 | persona_type(&cr.draft) << 12);
    key = ui_key_int(key, cr.home_id | cr.district << 16);
    key = ui_key_int(key, ui_window_glint(x, y, w, h));
    if (panel) {
        pre = cr_region_pre(CRR_LIST, key);
        if (!pre) {
            int r = cr_region(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), key);
            if (r == 2) return;
            if (r == 0) { plat_panel_end(); return; }
            plat_panel_solid();
        }
    }
    ui_window(x, y, w, h, WIN_CREAM);
    ui_text(x + 8, y + 5, "Resident review", st->text);
    ui_text(x + 8, y + 18, cr_fit(cr.name_ok && cr.draft.name[0] ? cr.draft.name : "Name needed", w - 16, fitted),
            cr.name_ok ? st->accent : PAL_UI_RED);
    doomo_snprintf(value, sizeof(value), "%s / %s", lang_tr(doomo_life_stage_names[RES_STAGE(&cr.draft)]),
                   lang_tr(doomo_species_names[RES_SPECIES(&cr.draft)]));
    ui_text(x + 8, y + 18 + line, cr_fit(value, w - 16, fitted), st->text_dim);
    ui_text(x + 8, y + 18 + line * 2,
            cr_fit(doomo_persona_type_names[persona_type(&cr.draft)], w - 16, fitted), st->text_dim);
    if (cr.mode == CR_PLAYER) doomo_snprintf(value, sizeof(value), "Your HaHaland cottage");
    else if (cr.home_id < 0) doomo_snprintf(value, sizeof(value), "No free home here");
    else {
        cr_home_floor_room(cr.home_id, &floor, &room);
        doomo_snprintf(value, sizeof(value), "%s %d-%d", lang_tr(cr_district_names[cr.district & 1]), floor, room);
    }
    ui_text(x + 8, y + 18 + line * 3, cr_fit(value, w - 16, fitted), st->text_dim);
    plat_rect(x + 7, first - 5, w - 14, 1, st->fill_lo);
    for (i = 0; i < CRV_COUNT; ++i) {
        int yy = first + i * row_h;
        if (i == cr.review_sel) {
            cr_pill(x + 12, yy - 1, w - 20, row_h, st->accent_d, ui_darker(st->accent_d), ui_lighter(st->accent_d));
            if (CR_CALM) still_cursor(x + 3, yy);
            else ui_cursor(x + 3, yy);
        }
        ui_text(x + 16, yy, cr_fit(cr_review_label(i), w - 25, fitted), st->text);
    }
    if (pre) cr_region_pre_end(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), key, 1, 0, 0);
    else if (panel) plat_panel_end();
}

static void draw_creation_locked(void)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    int x = 8, y = 25, w = crl.sw - 16, h = crl.sh - 44;
    static const UiPrompt back[] = { { BTN_B, 0, "Back" } };
    ui_backdrop(WIN_CUTE, 0);
    ui_title(crl.sw / 2, 6, "Household creation", WIN_CREAM);
    ui_window(x, y, w, h, WIN_CREAM);
    ui_text_center(crl.sw / 2, y + 8, "Story unlock", st->accent);
    ui_text_wrap(x + 12, y + 24, w - 24, family_creation_hint(), st->text, 1);
    ui_text_wrap(x + 12, y + 52, w - 24,
                 "Residents can still meet and share a home naturally.", st->text_dim, 1);
    ui_text_wrap(x + 12, y + 80, w - 24,
                 "Existing residents can still be edited and cared for.", st->text_dim, 1);
    ui_prompts(back, 1, WIN_CREAM);
}

/* ====================================================================== */
/* copy-a-look picker                                                       */
static void draw_copy(void)
{
    const UiStyle *st;
    int x = crl.lx, y = crl.ly, w = crl.lw, h = crl.lh, i, vis = cr_copy_rows();
    int rh = 12, ry0 = y + 32, t = (int)cr.phase_t;
    char buf[48], b2[48];
    int panel = CR_HOLD && t >= 12, pre = 0;
    int panel_h = DOOMO_MIN(h + 3, crl.sh - 13 - y);
    uint32_t key = 0;
    if (panel) {
        /* The source is fixed during a visit. Re-opening the browser or submitting
         * a search rebuilds its index, even when the result count stays the same. */
        key = ui_key_int(ui_panel_key(), 0x435059);
        key = ui_key_int(key, cr.copy_revision);
        key = ui_key_int(key, cr.copy_sel | (cr.copy_top << 10));
        pre = cr_region_pre(CRR_LIST, key);
        if (!pre) {
            int r = cr_region(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, panel_h, key);
            if (r == 2) return;
            if (r == 0) { plat_panel_end(); return; }
            plat_panel_solid();
        }
    }
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, t)) return;
    st = ui_style(WIN_CREAM);
    ui_text_shadow(x + 8, y + 5, "Copy a look", st->title_bg, st->outline);
    /* source pills */
    {
        int bw = (w - 20) / 2;
        cr_pill(x + 6, y + 16, bw, 12, cr.copy_src == 0 ? st->accent : st->fill_lo, st->outline,
                cr.copy_src == 0 ? ui_lighter(st->accent) : st->fill_hi);
        ui_text_center(x + 6 + bw / 2, y + 18, "Town", cr.copy_src == 0 ? st->text : st->text_dim);
        cr_pill(x + 10 + bw, y + 16, bw, 12, cr.copy_src == 1 ? st->accent : st->fill_lo, st->outline,
                cr.copy_src == 1 ? ui_lighter(st->accent) : st->fill_hi);
        ui_text_center(x + 10 + bw + bw / 2, y + 18, "Premade", cr.copy_src == 1 ? st->text : st->text_dim);
    }
    if (cr.copy_count <= 0) {
        ui_text_wrap(x + 10, ry0 + 4, w - 20, cr.copy_find[0] ? "No matching names" :
                     "Nobody lives here yet! Try the premade citizens.",
                     st->text_dim, 1);
    }
    for (i = 0; i < vis && cr.copy_top + i < cr.copy_count; i++) {
        int k = cr.copy_top + i, yy = ry0 + i * rh, id = cr_copy_id_at(k);
        const char *name;
        int species, sel = k == cr.copy_sel;
        if (id < 0) continue;
        if (cr.copy_src) {
            name = roster_name(id);
            species = roster_species(id);
        } else {
            const DoomoResident *r = TOWN_RES(id);
            name = r->name;
            species = RES_SPECIES(r);
        }
        if (sel) {
            cr_pill(x + 11, yy - 1, w - 22, rh, st->accent_d, ui_darker(st->accent_d),
                    ui_lighter(st->accent_d));
            if (CR_CALM) still_cursor(x + 3, yy + 1);
            else ui_cursor(x + 3, yy + 1);
        }
        if (RES_DISTRICT(id)) plat_text(x + 14, yy + 1, STR_ICON_PENTA, PAL_PAINT(PAINT_CHERRY, 1));
        else ui_heart(x + 17, yy + 5, 2, PAL_PAINT(PAINT_ROSE, 1));
        {
            const char *sp;
            plat_text(x + 24, yy + 1, cr_fit(name[0] ? name : "???", w / 2, buf), st->text);
            sp = cr_fit(lang_tr(doomo_species_names[species % SPECIES_COUNT]), w / 2 - 34, buf);
            ui_text(x + w - 12 - ui_text_width(sp), yy + 1, sp, sel ? st->text : st->text_dim);
        }
    }
    doomo_snprintf(b2, sizeof(b2), "%d/%d", cr.copy_count ? cr.copy_sel + 1 : 0, cr.copy_count);
    plat_text(x + w - 8 - ui_text_width(b2), y + h - 13, b2, st->text_dim);
    if (cr.copy_find[0]) plat_text(x + 8, y + h - 13,
        cr_fit(cr.copy_find, w - 19 - ui_text_width(b2), buf), st->text);
    if (pre) cr_region_pre_end(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, panel_h, key, 1, 0, 0);
    else if (panel) plat_panel_end();
}

/* ====================================================================== */
/* moving in!                                                               */
static void draw_building(int x, int ground, int w, int hell, int t)
{
    int h = w * 5 / 4, i, j, y = ground - h;
    uint8_t wall = hell ? PAL_RAMP(RAMP_VAPE, 3) : PAL_RAMP(RAMP_PASTEL_PINK, 6);
    uint8_t wall_d = hell ? PAL_RAMP(RAMP_VAPE, 1) : PAL_RAMP(RAMP_PASTEL_PINK, 4);
    uint8_t wall_l = hell ? PAL_RAMP(RAMP_VAPE, 4) : PAL_RAMP(RAMP_PASTEL_PINK, 7);
    uint8_t roof = hell ? PAL_RAMP(RAMP_BLOOD, 3) : PAL_PAINT(PAINT_SKY, 1);
    uint8_t roof_d = hell ? PAL_RAMP(RAMP_BLOOD, 1) : PAL_PAINT(PAINT_SKY, 0);
    int cols = 3, rows = 4, ww = w / 6, wh = h / 9;
    ui_round_rect(x - 1, y - 1, w + 2, h + 2, 3, wall_d);
    ui_round_rect(x, y, w, h, 2, wall);
    plat_rect(x + 2, y + 2, w / 3, h - 4, wall_l);
    plat_rect(x + w - 4, y + 4, 2, h - 8, wall_d);
    for (i = 0; i < 8; i++)
        plat_rect(x - 4 + i, y - 1 - i, w + 8 - 2 * i, 1, i < 2 ? roof_d : roof);
    if (hell) {
        for (i = 0; i < w; i += 7) plat_rect(x + i, y - 12, 3, 4, roof);
        ui_text(x + w / 2 - 3, y - 20 + ui_wave(t, 40, 2), STR_ICON_PENTA, PAL_RAMP(RAMP_LAVA, 5));
    } else {
        ui_heart(x + w / 2, y - 15 + ui_wave(t, 40, 2), 4, PAL_PAINT(PAINT_ROSE, 1));
    }
    for (j = 0; j < rows; j++)
        for (i = 0; i < cols; i++) {
            int wx = x + (w - cols * ww * 3 / 2) / 2 + i * ww * 3 / 2 + ww / 4;
            int wy = y + 6 + j * (wh + 5);
            int lit = ((j * 3 + i + t / 20) % 5) != 0;
            plat_rect(wx - 1, wy - 1, ww + 2, wh + 2, wall_d);
            plat_rect(wx, wy, ww, wh, lit ? PAL_UI_GOLD : PAL_PAINT(PAINT_SKY, 2));
            plat_rect(wx, wy, ww, 1, PAL_WHITE);
        }
    /* door */
    plat_rect(x + w / 2 - 6, ground - 16, 12, 16, PAL_RAMP(RAMP_WOOD, 2));
    plat_rect(x + w / 2 - 5, ground - 15, 10, 15, PAL_RAMP(RAMP_WOOD, 4));
    plat_rect(x + w / 2 + 2, ground - 8, 2, 2, PAL_UI_GOLD);
}


/* the makeover stage: curtains, a spotlight and a sparkly floor */
static void draw_curtain_stage(int sw, int ground, int t)
{
    int i, cw = sw / 5, open = DOOMO_MIN(t * 3, cw);
    uint8_t red = PAL_PAINT(PAINT_ROSE, 1), red_d = PAL_PAINT(PAINT_ROSE, 0), red_l = PAL_PAINT(PAINT_ROSE, 2);
    ui_fill_ellipse(sw / 2, ground, sw / 4, crl.big ? 10 : 7, PAL_RAMP(RAMP_CANDY, 6));
    ui_fill_ellipse(sw / 2, ground, sw / 4 - 6, crl.big ? 7 : 5, PAL_RAMP(RAMP_CANDY, 7));
    for (i = 0; i < 2; i++) {
        int x = i ? sw - cw * 2 + open : 0, w = cw * 2 - open, k;
        if (w <= 0) continue;
        plat_rect(x, 0, w, ground + 4, red);
        for (k = 4; k < w; k += 9) {
            plat_rect(x + k, 0, 2, ground + 4, red_d);
            plat_rect(x + k + 3, 0, 1, ground + 4, red_l);
        }
    }
    plat_rect(0, 0, sw, crl.big ? 14 : 10, red_d);
    for (i = 0; i < sw; i += 12) ui_fill_circle(i + 6, crl.big ? 14 : 10, 5, red);
    for (i = 0; i < sw; i += 24) ui_star(i + 12, crl.big ? 6 : 4, 3, PAL_UI_GOLD);
}

static void draw_cottage(int x, int ground, int w, int t)
{
    int h = w * 3 / 4, i, y = ground - h;
    ui_round_rect(x - 1, y - 1, w + 2, h + 2, 2, PAL_RAMP(RAMP_WOOD, 2));
    ui_round_rect(x, y, w, h, 2, PAL_RAMP(RAMP_CANDY, 6));
    plat_rect(x + 2, y + 2, w / 3, h - 4, PAL_RAMP(RAMP_CANDY, 7));
    for (i = 0; i < w / 2 + 4; i++)
        plat_rect(x - 4 + i, y - 1 - i, w + 8 - 2 * i, 1, PAL_PAINT(PAINT_ROSE, i < 2 ? 0 : (i & 4) ? 2 : 1));
    plat_rect(x + w - 14, y - w / 3 - 6, 6, 10, PAL_RAMP(RAMP_WOOD, 3));
    for (i = 0; i < 3; i++)
        ui_fill_circle(x + w - 11 + ui_wave(t + i * 13, 50, 2), y - w / 3 - 10 - i * 5 - (t / 4) % 5, 2 + i / 2,
                       PAL_WHITE);
    plat_rect(x + 5, y + 6, w / 4, h / 4, PAL_UI_GOLD);
    plat_rect(x + w - 5 - w / 4, y + 6, w / 4, h / 4, PAL_UI_GOLD);
    plat_rect(x + w / 2 - 6, ground - 18, 12, 18, PAL_RAMP(RAMP_WOOD, 2));
    plat_rect(x + w / 2 - 5, ground - 17, 10, 17, PAL_RAMP(RAMP_WOOD, 4));
    ui_heart(x + w / 2, ground - 22, 3, PAL_PAINT(PAINT_ROSE, 1));
}

/* little parabolic hops: quick ones while walking, big happy ones after */
static int movein_hop(int t, int walking)
{
    int span = walking ? 12 : 16, p = walking ? t % 12 : t % 26;
    int amp = (walking ? 4 : 9) * (crl.big ? 2 : 1);
    if (p >= span) return 0;
    return amp * p * (span - p) * 4 / (span * span);
}

static void draw_movein(void)
{
    int sw = crl.sw, sh = crl.sh, t = (int)cr.phase_t, hell = cr_is_hellish() && cr.mode != CR_PLAYER;
    int ground = sh - (crl.big ? 50 : 34);
    int bw = crl.big ? 96 : 64, bx = sw - bw - (crl.big ? 30 : 18);
    int sc = crl.fig_scale, i, fx, walking;
    const DoomoImage *im;
    if (cr.mode == CR_EDIT) {
        fx = sw / 2;
        walking = 0;
    } else {
        int walk = DOOMO_MIN(t, 60);
        int fx0 = crl.big ? 70 : 46, fx1 = bx - (crl.big ? 40 : 26);
        fx = fx0 + (fx1 - fx0) * walk / 60;
        walking = t < 60;
    }
    ui_backdrop(hell ? WIN_HELL : WIN_CUTE, (uint32_t)t);
    /* ground */
    plat_rect(0, ground, sw, sh - ground, hell ? PAL_RAMP(RAMP_STONE, 2) : PAL_RAMP(RAMP_GRASS, 5));
    plat_rect(0, ground, sw, 2, hell ? PAL_RAMP(RAMP_STONE, 1) : PAL_RAMP(RAMP_GRASS, 3));
    plat_checker(0, ground + 2, sw, 1, hell ? PAL_RAMP(RAMP_STONE, 1) : PAL_RAMP(RAMP_GRASS, 3));
    for (i = 0; i < 9; i++) {
        int gx = (i * 53 + 11) % sw, gy = ground + 6 + (i * 7) % DOOMO_MAX(sh - ground - 10, 1);
        if (hell) plat_rect(gx, gy, 2, 1, PAL_RAMP(RAMP_LAVA, 4));
        else ui_heart_flat(gx, gy, 2, PAL_PAINT(PAINT_BUBBLEGUM, 2));
    }
    if (cr.mode == CR_EDIT) draw_curtain_stage(sw, ground, t);
    else if (cr.mode == CR_PLAYER) draw_cottage(bx - (crl.big ? 8 : 4), ground, bw + (crl.big ? 16 : 8), t);
    else draw_building(bx, ground, bw, hell, t);
    im = figure_image_res_ui(&cr.draft, RES_ALIVE, cr_preview_expr());
    if (im) {
        int fw = im->w * sc, fh = im->h * sc, hop = movein_hop(t, walking);
        ui_fill_ellipse(fx, ground + 2, fw / 4 - hop / 3, 2 + sc,
                        hell ? PAL_RAMP(RAMP_STONE, 0) : PAL_RAMP(RAMP_GRASS, 3));
        plat_image(fx - fw / 2, ground - fh + 3 - hop, im, sc, 0, 0);
    }
    draw_sparks(fx, ground, 0, 0, sw, sh);
    if (t > 50 && ((t / 10) & 1)) ui_heart(fx + (crl.big ? 30 : 20), ground - (crl.big ? 150 : 84) - (t % 20),
                                         3, PAL_PAINT(PAINT_ROSE, 1));
    /* caption (below where the unlock toasts slide in) */
    {
        int cw = DOOMO_MIN(sw - 24, crl.big ? 260 : 196), ch = crl.big ? 32 : 28;
        int cx = (sw - cw) / 2, cy = crl.big ? 26 : 21;
        char buf[64];
        if (ui_window_pop(cx, cy, cw, ch, hell ? WIN_DARK : WIN_CREAM, t - 4)) {
            const UiStyle *st = ui_style(hell ? WIN_DARK : WIN_CREAM);
            int floor, room;
            ui_text_center(sw / 2, cy + 5, cr.msg, st->text);
            if (cr.mode == CR_NEW) {
                cr_home_floor_room(cr.result, &floor, &room);
                doomo_snprintf(buf, sizeof(buf), crl.big ? "%s, Floor %d Room %d" : "%s %dF Room %d",
                               cr_home_names[RES_DISTRICT(cr.result)], floor, room);
            } else if (cr.mode == CR_PLAYER) {
                doomo_snprintf(buf, sizeof(buf), "Ready for HaHaland!");
            } else {
                doomo_snprintf(buf, sizeof(buf), "Ta-da! Looking fabulous!");
            }
            ui_text_center(sw / 2, cy + (crl.big ? 18 : 16), buf, st->text_dim);
            ui_sparkle(cx + 6, cy + 5, (t / 3) & 15, PAL_UI_GOLD);
            ui_sparkle(cx + cw - 7, cy + ch - 7, (t / 3 + 8) & 15, PAL_UI_GOLD);
        }
    }
    if (t > 24) ui_hint(STR_ICON_A " Yay!", hell ? WIN_DARK : WIN_CUTE);
}

/* ====================================================================== */
/* hints                                                                    */
/* Keep the row's action and the route to finishing in place. Secondary
 * shortcuts take turns in the remaining space; the tab rail already names
 * both shoulders. No history action is advertised before it is available. */
static int main_prompts(UiPrompt *bar)
{
    const CrRow *row = cr_cur_row();
    int n = 2;
    bar[0] = (UiPrompt){ BTN_A, 0, "Edit" };
    bar[1] = (UiPrompt){ BTN_START, 0, "Menu" };
    if (row) {
        if (cr.browse >= 0 && cr_value_locked(row, cr.browse))
            bar[0] = (UiPrompt){ BTN_B, 0, "Back" };
        else switch (row->kind) {
        case RK_SLIDER: bar[0] = (UiPrompt){ BTN_LEFT | BTN_RIGHT, 0, "Adjust" }; break;
        case RK_ENUM: case RK_DEEP: case RK_PAINT: case RK_PAINT_NONE: case RK_SKIN:
            bar[0].verb = "Pick"; break;
        case RK_FLAG: case RK_RFLAG: bar[0].verb = "Toggle"; break;
        case RK_DISTRICT:
            bar[0] = cr.district_fixed ? (UiPrompt){ BTN_B, 0, "Back" } : (UiPrompt){ BTN_A, 0, "Change" };
            break;
        case RK_ACTION: bar[0].verb = row->aux == CA_TEST_VOICE ? "Hear" : "Apply"; break;
        default: break;
        }
    }
    switch ((cr.t / 120) % 4) {
    case 0:
        if (row && row->kind == RK_SLIDER) bar[n++] = (UiPrompt){ BTN_A, 1, "Reset" };
        else if (row && !(row->kind == RK_DISTRICT && cr.district_fixed) &&
                 !(row->kind == RK_ACTION && cr_row_count(row) <= 1))
            bar[n++] = (UiPrompt){ BTN_LEFT | BTN_RIGHT, 1, "Change" };
        bar[n++] = (UiPrompt){ BTN_L | BTN_R, 2, "Tab" };
        break;
    case 2:
        if (cr_undo_count()) bar[n++] = (UiPrompt){ BTN_X, (uint8_t)(1 + ((cr.t / 60) & 1)), "Undo" };
        if (cr_redo_count()) bar[n++] = (UiPrompt){ BTN_Y, (uint8_t)(2 - ((cr.t / 60) & 1)), "Redo" };
        if (n > 2) break;
        /* A clean draft still has a useful preview shortcut. */
        /* fall through */
    case 1:
        bar[n++] = (UiPrompt){ BTN_SELECT, 1, "Turn" };
        break;
    case 3:
        bar[n++] = (UiPrompt){ BTN_SELECT | BTN_UP | BTN_DOWN, 1, "Section" };
        break;
    }
    return n;
}

/* G2-CR: returns 0 when a held tick cannot draw the new bar (no clean copy of its rows to take the
 * old one away): the caller then draws the frame in full */
static int draw_hint(void)
{
    const char *s = STR_ICON_A " Edit  L/R Tab  START Menu";
    const UiPrompt *bar = NULL;             /* C3: a shared prompt bar instead of s (its text: this pad's names) */
    UiPrompt context[4];
    int style = list_style(), nbar = 0;
    uint32_t key;
    switch (cr.phase) {
    case CRP_TURN:
        s = crl.big ? STR_ICON_ARROW_L STR_ICON_ARROW_R " Turn  " STR_ICON_ARROW_U " Walk  "
                      STR_ICON_ARROW_D " Spin  " STR_ICON_A " Tumble  " STR_ICON_B " Back"
                    : STR_ICON_ARROW_L STR_ICON_ARROW_R " Turn " STR_ICON_ARROW_U " Walk "
                      STR_ICON_A " Roll " STR_ICON_B " Back";
        break;
    case CRP_HERO:
        s = STR_ICON_ARROW_U STR_ICON_ARROW_D " Look  " STR_ICON_A " Choose  " STR_ICON_B " Back";
        break;
    case CRP_REVIEW: {
        context[0] = (UiPrompt){ BTN_A, 0, cr.review_sel == CRV_DONE ? cr_review_label(CRV_DONE) : "Open" };
        context[1] = (UiPrompt){ BTN_B, 0, "Tools" };
        context[2] = (UiPrompt){ BTN_START, 1, "Edit" };
        bar = context; nbar = 3;
        break;
    }
    case CRP_COPY: {
        static const UiPrompt copy_bar[] = {
            { BTN_A, 0, "Copy" }, { BTN_START, 0, "Find" }, { BTN_L | BTN_R, 1, "Source" }, { BTN_B, 2, "Back" }
        };
        bar = copy_bar; nbar = (int)DOOMO_COUNTOF(copy_bar);
        break;
    }
    case CRP_PICK: case CRP_COLOR: {
        static const UiPrompt choose_bar[] = {
            { BTN_A, 0, "Choose" }, { BTN_B, 0, "Back" }, { BTN_L | BTN_R, 1, "Page" }
        };
        bar = choose_bar; nbar = cr.phase == CRP_PICK ? 3 : 2;
        break; }
    case CRP_GRID: {
        /* The filter shoulders are labelled above the cells. Use the pad's
         * own labels for confirmation, search, dismissal and clearing. */
        static const UiPrompt grid_bar[] = {
            { BTN_A, 0, "Wear" }, { BTN_B, 0, "Back" }, { BTN_START, 1, "Find" }, { BTN_SELECT, 2, "All" }
        };
        bar = grid_bar;
        nbar = cr.g_filter || cr.g_find[0] ? 4 : 3;
        break; }
    case CRP_MENU:
        if (cr.menu_sel == CM_RANDOM && cr.tab != CR_TAB_HOME)
            s = STR_ICON_A " Select  " STR_ICON_ARROW_L STR_ICON_ARROW_R " Scope  " STR_ICON_B " Close";
        else
            if (crl.big) {          /* C3: undo / redo under this pad's own names */
                static const UiPrompt menu_bar[] = {
                    { BTN_A, 0, "Select" }, { BTN_B, 0, "Close" }, { BTN_SELECT, 0, "Review" },
                    { BTN_X, 1, "Undo" }, { BTN_Y, 1, "Redo" }
                };
                bar = menu_bar; nbar = (int)DOOMO_COUNTOF(menu_bar);
            } else {
                static const UiPrompt small_menu_bar[] = {
                    { BTN_A, 0, "Select" }, { BTN_B, 0, "Close" }, { BTN_SELECT, 0, "Review" }
                };
                bar = small_menu_bar; nbar = (int)DOOMO_COUNTOF(small_menu_bar);
            }
        break;
    case CRP_MAIN:
        bar = context;
        nbar = main_prompts(context);
        break;
    default:
        return 1; /* Locked entry and move-in draw their own prompts. */
    }
    /* The retained bar follows its content, including a row action or the
     * review's finish action, together with this pad and the language. */
    key = ui_key_int(ui_panel_key(), style | crl.big << 4);
    if (bar) {
        int i;
        key = ui_key_int(key, (uint32_t)(input_pad() | nbar << 8));
        for (i = 0; i < nbar; ++i)
            key = ui_key_str(ui_key_int(key, bar[i].btn | bar[i].prio << 16), bar[i].verb);
    } else key = ui_key_str(key, s);
    if (UI_PANELS) {
        int r;
        /* G2-CR: a new bar on the held frame: the clean rows first (the old pill may be wider) */
        if (CR_HOLD && cr.hd_in && !plat_draw_skipped() &&
            !(cr.hd_n[CRR_HINT] >= 2 && cr.hd_key[CRR_HINT] == key) &&
            !(cr.hd_strip && plat_strip(PLAT_STRIP_RESTORE, crl.sh - 13, 13))) return 0;
        /* (not drawn before its panel, S3-3: ui_hint's pill is a retained panel of its own, and a top-level one
         * is not put back from the page the creator's solid panel keeps) */
        r = cr_region(CRR_HINT, PANEL_CR_HINT, 0, crl.sh - 13, crl.sw, 13, key);
        if (r == 2) return 1;
        if (!r) {
            plat_panel_end();
            return 1;
        }
    }
    /* a still backdrop under it: not while a window pops open (its shadow reaches into the bar) */
    if (UI_PANELS && CR_CALM && (cr.phase == CRP_MAIN || cr.phase == CRP_GRID) && cr.phase_t >= 12)
        plat_panel_solid();
    if (bar) ui_prompts(bar, nbar, style);
    else ui_hint(s, style);
    if (UI_PANELS) plat_panel_end();
    return 1;
}

/* ====================================================================== */
/* PA2: the card texts, shared with the width test (tests/test_creator.c) */
const char *cr_hero_name(int i)
{
    static const char *const nm[3] = { "Sunny", "Marvin", "Make your own" };
    return nm[i < 0 ? 0 : i > 2 ? 2 : i];
}

const char *cr_hero_tag(int i)
{
    static const char *const tg[3] = { "A bunny. She/her.", "A fox. He/him.", "Pick every detail" };
    return tg[i < 0 ? 0 : i > 2 ? 2 : i];
}

static void draw_hero(void)
{
    const UiStyle *st = ui_style(WIN_CUTE);
    int i, ch = (crl.lh - 22) / 3, y0 = crl.ly + 19;
    ui_window(crl.lx, crl.ly, crl.lw + 2, crl.lh + 3, WIN_CUTE);
    ui_text_center(crl.lx + crl.lw / 2, crl.ly + 6, "Who are you?", st->text);
    for (i = 0; i < 3; i++) {
        int y = y0 + i * ch;
        if (i == cr.hero_sel) ui_cursor(crl.lx + 4, y + ch / 2 - 4);
        ui_text(crl.lx + 16, y + ch / 2 - 9, cr_hero_name(i), st->text);
        ui_text(crl.lx + 16, y + ch / 2 + 1, cr_hero_tag(i), st->text_dim);
    }
}

#if !defined(DOOMO_PLATFORM_PS1)
/* G2-CR: a region's window on the held frame: shades are cut to it and its own drop shadow (on the
 * kept pages already) is not drawn again */
static void held_rect(int x, int y, int w, int h)
{
    (void)ui_modal_hold(&crl, 1, x, y, w, h);
}

/* G2-CR: a tick on the held frame. 0: it cannot be drawn held after all (the hold is dropped, nothing
 * was drawn): the caller draws the full frame. */
static int draw_held(void)
{
    if (!cr.hd_in && !plat_draw_skipped()) {
        /* the first held tick: both pages carry the last full frame, so what it drew */
        int r;
        for (r = 0; r < CRR_COUNT; r++)
            if (cr.hd_n[r]) cr.hd_n[r] = 2;
        cr.hd_in = 1;
    }
    ui_glint_hold(1);
    held_rect(0, crl.sh - 13, crl.sw, 13);
    if (!draw_hint()) {
        ui_glint_hold(0);
        ui_modal_hold_end();
        ui_modal_drop();
        return 0;
    }
    held_rect(crl.px, crl.py, crl.pw, crl.ph);
    draw_pane();
    held_rect(crl.lx, crl.ly, crl.lw, crl.lh);
    if (cr.phase == CRP_GRID) cr_grid_draw();
    else if (cr.phase == CRP_COLOR) draw_color();
    else if (cr.phase == CRP_COPY) draw_copy();
    else if (cr.phase == CRP_REVIEW) draw_review();
    else draw_list();
    held_rect(0, 0, crl.sw, crl.py);
    draw_tabs();
    ui_glint_hold(0);
    ui_modal_hold_end();
    return 1;
}
#endif

void cr_draw(void)
{
    if (!scene_scratch_mine(CR_SCRATCH_TAG)) { ui_modal_hold(cr_sp, 0, 0, 0, 0, 0); plat_clear(PAL_UI_PINK); return; }
    cr_layout();
    if (cr.phase == CRP_LOCKED) {
        ui_modal_hold(&cr, 0, 0, 0, 0, 0);
        draw_creation_locked();
        return;
    }
#if !defined(DOOMO_PLATFORM_PS1)
    if (!plat_draw_skipped()) cr.dn++;          /* S3-3: the drawn ticks, for cr_region_pre */
    {
        /* S2-1 (docs/GBA.md "Speed wave 2"): the START menu, fully popped and with no portrait job under way,
         * holds the dimmed creator under it (ui_modal_hold); only the menu repaints */
        CrMenuRect m;
        int hold_ok = cr.phase == CRP_MENU && cr.phase_t >= 12 && !portrait_job_on();
        memset(&m, 0, sizeof(m));
        if (cr.phase == CRP_MENU) {
            cr_menu_rect(&m);
            if (ui_modal_hold(&cr, hold_ok, m.x, m.y, m.w, m.h)) {
                if (UI_PANELS) ui_glint_hold(CR_CALM);
                draw_menu(1);
                if (UI_PANELS) ui_glint_hold(0);
                ui_modal_hold_end();
                return;
            }
        } else if (ui_modal_hold(&crl, cr_still() && cr.hd_strip && cr.hd_sig == cr_backdrop_sig(), 0, 0, 0, 0)) {
            /* G2-CR: the held creator frame: only the regions that changed */
            if (draw_held()) {
                if (!btn_down(BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)) portrait_pump(16);
                return;
            }
        }
        if (!plat_draw_skipped()) {                 /* a full frame: every region is drawn */
            cr.hd_in = 0;
            memset(cr.hd_n, 0, sizeof(cr.hd_n));
        }
    }
#endif
    if (cr.phase == CRP_MOVEIN) { draw_movein(); return; }
    if (UI_PANELS) ui_glint_hold(CR_CALM);      /* CR9 (GBA): still windows, so the panels are kept */
    /* CR9: the list window (and every picker over it) and the preview pane are opaque inside their
     * rounded corners: no backdrop under them; on the GBA (CR_CALM) the backdrop stands still */
    {
        int holes[8];
        holes[0] = crl.lx + 1; holes[1] = crl.ly + 5; holes[2] = crl.lx + crl.lw - 1; holes[3] = crl.ly + crl.lh - 5;
        holes[4] = crl.px + 1; holes[5] = crl.py + 5; holes[6] = crl.px + crl.pw - 1; holes[7] = crl.py + crl.ph - 5;
        ui_backdrop_holes(cr_is_hellish() ? WIN_DARK : WIN_CUTE, CR_CALM ? 0u : cr.t, holes, 2);
    }
#if !defined(DOOMO_PLATFORM_PS1)
    /* G2-CR: a clean copy of the button bar's rows, for the held frame */
    if (!plat_draw_skipped())                   /* (a skipped tick draws nothing: the copy of the last drawn one stays) */
        cr.hd_strip = (uint8_t)(cr_still() && plat_strip(PLAT_STRIP_SAVE, crl.sh - 13, 13));
#endif
    draw_pane();
    switch (cr.phase) {
    case CRP_HERO:  draw_hero(); break;
    /* CR9: a picker window covers the list window exactly once it has popped open: no list under it */
    case CRP_PICK:  if (cr.phase_t < 12) draw_list(); draw_pick(); break;
    case CRP_COLOR: if (cr.phase_t < 12) draw_list(); draw_color(); break;
    case CRP_COPY:  if (cr.phase_t < 12) draw_list(); draw_copy(); break;
    case CRP_GRID:  if (cr.phase_t < 12) draw_list(); cr_grid_draw(); break;
    case CRP_REVIEW: draw_review(); break;
    case CRP_TURN:
        draw_list();
        plat_shade_rect(crl.lx, crl.ly, crl.lw + 2, crl.lh + 3, 10);
        break;
    default: draw_list(); break;
    }
    (void)draw_hint();
    /* CR9: the tab shelf last: a retained panel makes every later 2D call on the GBA check whether
     * it touches it, so nothing is drawn after the panels but what lies elsewhere (the menu spoils
     * them, which is fine) */
    if (cr.phase != CRP_HERO) draw_tabs();
    if (cr.phase == CRP_MENU) draw_menu(0);
    if (UI_PANELS) ui_glint_hold(0);
#if !defined(DOOMO_PLATFORM_PS1)
    if (cr.phase == CRP_MENU) {
        ui_modal_full(&cr, cr.phase_t >= 12 && !portrait_job_on());
    } else {
        /* G2-CR: this frame may be held from the next tick on (the band copy is the button bar's) */
        if (!plat_draw_skipped()) cr.hd_sig = (uint8_t)cr_backdrop_sig();
        ui_modal_no_band();
        ui_modal_full(&crl, cr_still() && cr.hd_strip);
    }
#endif
    /* CR9 (GBA): a new look being drawn in slices gets what is left of this tick (one layer group a
     * tick while a direction is held: the list keeps up, the figure catches up when it rests) */
    if (CR_CALM && !btn_down(BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)) portrait_pump(16);
}
