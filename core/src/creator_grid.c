/* creator_grid.c - the creator's picture grid for part rows (CR6; owner: creator).
 *
 * A on a part row (hats, eyes, tails ...: every row whose list is in the part catalog) opens a grid
 * of its choices as pictures (the prerendered icons of CR7, part_icons.h) in the list window:
 *
 *   - the d-pad moves the cursor; the citizen tries each part on at once (B puts the old one back,
 *     A keeps the new one);
 *   - L / R step through the filter chips of the slot: All, Unlocked, its shape chips (Caps,
 *     Tall ...) and its themed sets (Mayor Giggs' Tea Party ...);
 *   - START types a few letters to find a part by its name or its set's name; SELECT clears the
 *     search and the filter;
 *   - a locked part is shown as a lavender silhouette with a padlock; the footer names it and
 *     says how to unlock it, and the citizen wears it in lavender (creator_draw.c);
 *   - parts above the draft's age class are not listed at all (CR12).
 *
 * The lock bit of every choice is worked out once when the grid opens (CR9: no unlock lookups
 * per cell per frame). State lives in CrState (the scene scratch). docs/CREATOR.md "The grid". */
#include "creator_int.h"
#include "doomo/lang.h"
#include "doomo/plat_ext.h"             /* S3-3: plat_scene_scratch (the PS1 icon cache) */

/* A filter chip is one byte: the kind in the top 3 bits, a shape or set index in the low 5, and
 * cr_grid_open() gathers the sets of a slot in a 32-bit mask. More than 32 sets (CREATOR_PLAN 3.3
 * aims at about 120) needs a wider chip and mask first. */
DOOMO_STATIC_ASSERT(PART_SET_COUNT <= 32, grid_set_chips_fit_five_bits);

static int locked_at(int v) { return v >= 0 && v < CR_GRID_MAX && (cr.g_lock[v >> 3] >> (v & 7)) & 1; }

void cr_grid_layout(int *cols, int *rows, int *cell, int *gx, int *gy)
{
    int c = crl.big ? 26 : 22, foot = crl.ly + crl.lh - 26;
    int y0 = crl.ly + (crl.big ? 32 : 29);
    int n = (crl.lw - 16) / c, r = (foot - y0) / c;
    if (n < 1) n = 1;
    if (r < 1) r = 1;
    if (cols) *cols = n;
    if (rows) *rows = r;
    if (cell) *cell = c;
    if (gx) *gx = crl.lx + 5 + (crl.lw - 16 - n * c) / 2;
    if (gy) *gy = y0;
}

int cr_grid_choice(int pos)
{
    return pos >= 0 && pos < cr.g_n ? cr.g_idx[pos] : -1;
}

const char *cr_grid_chip(int f, char *buf)
{
    int k, a;
    const PartSlotInfo *sl = &doomo_part_slots[cr.g_slot];
    if (f < 0 || f >= cr.g_nfilt) return "";
    k = cr.g_filt[f] >> 5;
    a = cr.g_filt[f] & 31;
    switch (k) {
    case GFK_OPEN:
        return "Unlocked";
    case GFK_SHAPE:
        if (a < sl->nshapes && sl->shapes) {
            doomo_snprintf(buf, 48, "%s", sl->shapes[a]);
            if (buf[0] >= 'a' && buf[0] <= 'z') buf[0] = (char)(buf[0] - 32);
            return buf;
        }
        return "";
    case GFK_SET: {
        const PartSetInfo *si = part_set_info(a);
        return si ? si->name : "";
    }
    default:
        return "All";
    }
}

/* the choice the cursor should stay on across a rebuild */
static int keep_choice(void)
{
    const CrRow *row = cr_cur_row();
    int v = cr_grid_choice(cr.g_sel);
    if (v < 0) v = cr.browse >= 0 ? cr.browse : cr_row_value(&cr.draft, row);
    return v;
}

static void scroll_to_cursor(void)
{
    int cols, rows, r;
    cr_grid_layout(&cols, &rows, NULL, NULL, NULL);
    r = cr.g_sel / cols;
    if (r < cr.g_top) cr.g_top = (int16_t)r;
    if (r >= cr.g_top + rows) cr.g_top = (int16_t)(r - rows + 1);
    /* A changed layout or shorter filtered list must not leave the
     * scrollbar past its last full page. */
    cr.g_top = (int16_t)DOOMO_CLAMP(cr.g_top, 0,
        DOOMO_MAX(0, (cr.g_n + cols - 1) / cols - rows));
}

void cr_grid_rebuild(void)
{
    const CrRow *row = cr_cur_row();
    int keep = keep_choice(), n = cr_row_count(row), v, kind, arg, sel = 0;
    kind = cr.g_filter < cr.g_nfilt ? cr.g_filt[cr.g_filter] >> 5 : GFK_ALL;
    arg = cr.g_filter < cr.g_nfilt ? cr.g_filt[cr.g_filter] & 31 : 0;
    cr.g_n = 0;
    for (v = 0; v < n && v < CR_GRID_MAX; v++) {
        const PartMeta *m = cr_choice_meta(row, v);
        if (!m || cr_value_hidden(row, v)) continue;            /* CR12: not for this age */
        if (kind == GFK_OPEN && locked_at(v)) continue;
        if (kind == GFK_SHAPE && m->shape != arg) continue;
        if (kind == GFK_SET && m->set != arg) continue;
        if (cr.g_find[0] && !part_matches(m, cr.g_find)) {
            if (lang_get() == LANG_EN) continue;
            if (!catalog_text_matches(lang_tr(part_meta_name(m)), cr.g_find) &&
                !catalog_text_matches(lang_tr(doomo_part_sets[m->set].name), cr.g_find)) continue;
        }
        if (v == keep) sel = cr.g_n;
        cr.g_idx[cr.g_n] = (uint8_t)v;
        cr.browse_index.grid_meta[cr.g_n] = (uint16_t)(m - doomo_part_meta);
        cr.g_n++;
    }
    cr.g_sel = (int16_t)sel;
    /* Keep an already visible selection in its current viewport. The
     * shared clamp also handles short or empty result sets. */
    scroll_to_cursor();
}

static void add_chip(int kind, int arg)
{
    if (cr.g_nfilt < CR_GRID_FILT) cr.g_filt[cr.g_nfilt++] = (uint8_t)(kind << 5 | (arg & 31));
}

void cr_grid_open(const CrRow *row)
{
    const PartSlotInfo *sl;
    int n = cr_row_count(row), v, k, any_locked = 0;
    uint32_t shapes = 0, sets = 0;
    cr.g_slot = (uint8_t)cr_row_slot(row);
    sl = &doomo_part_slots[cr.g_slot];
    cr.pick_orig = (int16_t)cr_row_value(&cr.draft, row);
    cr.pick_err = 0;
    memset(cr.g_lock, 0, sizeof(cr.g_lock));
    /* CR9: every lock once, here (unlock_find walks tables; the cells ask per frame) */
    for (v = 0; v < n && v < CR_GRID_MAX; v++) {
        const PartMeta *m = cr_choice_meta(row, v);
        if (cr_value_locked(row, v)) { cr.g_lock[v >> 3] |= (uint8_t)(1 << (v & 7)); any_locked = 1; }
        if (!m || cr_value_hidden(row, v)) continue;
        if (m->shape < 32) shapes |= 1u << m->shape;
        if (m->set < 32) sets |= 1u << m->set;
    }
    /* the chips: All, Unlocked, the slot's shapes, then its themed sets (in catalog order) */
    cr.g_nfilt = 0;
    add_chip(GFK_ALL, 0);
    if (any_locked) add_chip(GFK_OPEN, 0);
    for (k = 0; k < sl->nshapes && k < 32; k++)
        if (shapes & (1u << k)) add_chip(GFK_SHAPE, k);
    for (k = 0; k < PART_SET_COUNT && k < 32; k++)
        if ((sets & (1u << k)) && strcmp(doomo_part_sets[k].key, "basics") != 0) add_chip(GFK_SET, k);
    cr.g_filter = 0;
    cr.g_find[0] = 0;
    cr.g_n = 0;  /* The previous slot's choices must not override this row's worn part. */
    cr.g_sel = 0;
    cr.g_top = 0;  /* new slot, not a rebuild of the previous viewport */
    cr.browse = cr_value_locked(row, cr.pick_orig) ? cr.pick_orig : -1;
    cr_grid_rebuild();
}

/* START: find by letters */
static void cb_find(int ok)
{
    int i, n;
    if (!ok) return;
    n = (int)strlen(cr.g_findbuf);
    while (n > 0 && cr.g_findbuf[n - 1] == ' ') n--;
    for (i = 0; i < n && i < (int)sizeof(cr.g_find) - 1; i++) cr.g_find[i] = cr.g_findbuf[i];
    cr.g_find[i] = 0;
    cr_grid_rebuild();
    /* Search within the current chip first. If that chip excludes every
     * match, keep the typed query and try the entire catalog before
     * falling back to the unfiltered grid. */
    if (cr.g_n == 0 && cr.g_filter != 0) {
        cr.g_filter = 0;
        cr_grid_rebuild();
    }
    if (cr.g_n == 0) {
        ui_toast("Nothing by that name - showing all");
        cr.g_find[0] = 0;
        cr.g_filter = 0;
        cr_grid_rebuild();
    }
    if (cr.g_n > 0) cr_pick_preview(cr_cur_row(), cr_grid_choice(cr.g_sel));   /* try on what it found */
}

void cr_grid_update(void)
{
    const CrRow *row = cr_cur_row();
    int cols, old = cr.g_sel, sel = cr.g_sel, n = cr.g_n;
    if (!row) return;
    cr_grid_layout(&cols, NULL, NULL, NULL, NULL);
    if (cr.pick_err) cr.pick_err--;
    /* Back must restore the original part even if the player is still
     * holding a direction or accidentally presses two buttons. */
    if (btn_pressed(BTN_B)) {
        cr_pick_close(row, 0);
        return;
    }
    if (n > 0) {
        if (btn_repeat(BTN_LEFT)) sel = (sel + n - 1) % n;
        if (btn_repeat(BTN_RIGHT)) sel = (sel + 1) % n;
        if (btn_repeat(BTN_UP)) {
            if (sel >= cols) sel -= cols;
            else {                                  /* wrap to the same column of the last row */
                sel += (n - 1) / cols * cols;
                if (sel > n - 1) sel -= cols;
                if (sel < 0) sel = n - 1;
            }
        }
        if (btn_repeat(BTN_DOWN)) {
            if (sel + cols < n) sel += cols;
            else if (sel / cols < (n - 1) / cols) sel = n - 1;    /* a short last row */
            else sel %= cols;                                     /* wrap to the top */
        }
    }
    if (btn_pressed(BTN_L | BTN_R) && cr.g_nfilt > 1) {
        int d = btn_pressed(BTN_L) ? cr.g_nfilt - 1 : 1;
        cr.g_filter = (uint8_t)((cr.g_filter + d) % cr.g_nfilt);
        cr_grid_rebuild();
        audio_sfx(SFX_CURSOR);
        sel = cr.g_sel;
        old = -1;                                   /* try on what the cursor lands on */
    }
    if (btn_pressed(BTN_SELECT) && (cr.g_filter || cr.g_find[0])) {
        cr.g_filter = 0;
        cr.g_find[0] = 0;
        cr_grid_rebuild();
        sel = cr.g_sel;
        old = -1;
        audio_sfx(SFX_BLIP);
    }
    cr.g_sel = (int16_t)sel;
    scroll_to_cursor();
    if (cr.g_sel != old) {
        /* An empty filtered grid is not a selected part. Show the
         * original rather than leaving an unrelated try-on visible. */
        cr_pick_preview(row, cr.g_n > 0 ? cr_grid_choice(cr.g_sel) : cr.pick_orig);
        audio_sfx(SFX_CURSOR);
        return;
    }
    if (btn_pressed(BTN_START)) {
        memcpy(cr.g_findbuf, cr.g_find, sizeof(cr.g_findbuf));
        ui_text_entry("Find a part: type a few letters", cr.g_findbuf, (int)sizeof(cr.g_findbuf), cb_find);
        audio_sfx(SFX_SELECT);
        return;
    }
    if (btn_pressed(BTN_A)) {
        int v = cr_grid_choice(cr.g_sel);
        /* Progress can change before this frame's input. Refresh once
         * before confirming, but never buy/keep a different row if the
         * refreshed filter changed the highlighted part. */
        cr_lock_memo_check();
        if (v < 0 || v != cr_grid_choice(cr.g_sel)) { audio_sfx(SFX_ERROR); return; }
        if (locked_at(v)) { audio_sfx(SFX_ERROR); cr.pick_err = 14; return; }
        cr_row_set(&cr.draft, row, v);
        cr_pick_close(row, 1);
    }
}

/* ====================================================================== */
/* drawing                                                                  */
/* Only rebuild the held grid while one of its two caption lines is scrolling. */
static int grid_footer_moves(const CrRow *row)
{
    int v = cr_grid_choice(cr.g_sel), locked = locked_at(v);
    const PartMeta *m = v >= 0 ? &doomo_part_meta[cr.browse_index.grid_meta[cr.g_sel]] : NULL;
    if (!m) return 0;
    return ui_text_width(part_meta_name(m)) > crl.lw - 16 - (locked ? 10 : 0) ||
           ui_text_width(locked ? cr_lock_hint(row, v) : doomo_part_sets[m->set].name) > crl.lw - 16;
}

/* the icon of a cell. S3-3 (PS1, where the icons are packed): the unpacked icon of each cell of the page stays in
 * the scene scratch the platform lends (plat_scene_scratch: the overlay slot's unused tail, no resident RAM), so a
 * cursor that moves over the page unpacks nothing (part_icon_unpack was 30% of the PS1's try-on frames). Anywhere
 * else (the icons are in ROM, or the platform lends nothing) it is part_icon_image as before. */
static int grid_icon(int cell, int row, DoomoImage *im)
{
#if defined(DOOMO_ICONS_RLE)
    uint32_t gen;
    uint8_t *mem = cell < CR_ICON_CELLS ? (uint8_t *)plat_scene_scratch(CR_ICON_CELLS * PART_ICON_PIX, &gen) : NULL;
    if (mem) {
        if (!cr.ic_ok || cr.ic_gen != gen) {          /* another overlay loaded since: the pixels are gone */
            memset(cr.ic_tag, 0, sizeof(cr.ic_tag));
            cr.ic_gen = gen;
            cr.ic_ok = 1;
        }
        return part_icon_image_kept(row, im, mem + cell * PART_ICON_PIX, &cr.ic_tag[cell]);
    }
#else
    (void)cell;
#endif
    return part_icon_image(row, im, cr.icon_buf);
}

/* the end of the grid window: its panel (S3-3: one drawn before it is taken now) */
static void grid_end(int panel, int pre, uint32_t key)
{
    if (!panel) return;
    if (pre) cr_region_pre_end(CRR_LIST, PANEL_CR_LIST, crl.lx, crl.ly, crl.lw + 3,
                               DOOMO_MIN(crl.lh + 3, crl.sh - 13 - crl.ly), key, CR_CALM, 0, 0);
    else plat_panel_end();
}

void cr_grid_draw(void)
{
    const UiStyle *st;
    const CrRow *row = cr_cur_row();
    int x = crl.lx, y = crl.ly, w = crl.lw, h = crl.lh, t = (int)cr.phase_t;
    int cols, rows, cell, gx, gy, i;
    char buf[64], b2[48], b3[48];
    int panel, pre = 0;
    uint32_t grid_k = 0;
    if (!row) return;
    cr_grid_layout(&cols, &rows, &cell, &gx, &gy);
    /* CR9: once popped open the grid is a retained panel (GBA): put back while the cursor rests */
    panel = UI_PANELS && t >= 12;
    if (panel) {
        uint32_t k = ui_key_int(ui_panel_key(), cr.g_slot | cr.g_n << 8 | cr.g_filter << 16 | crl.big << 24);
        k = ui_key_int(k, cr.g_sel | cr.g_top << 8 | cr.pick_err << 16);
        k = ui_key_int(k, cr.pick_orig | (int)((unsigned)ui_window_glint(x, y, w, h) << 8));
        k = ui_key_str(k, cr.g_find);
        k = ui_key_int(k, (int)(cr.lmemo_generation & 0x7FFFFFFF));
        if (grid_footer_moves(row)) k = ui_key_int(k, (int)(cr.t / 7));
        grid_k = k;
        pre = cr_region_pre(CRR_LIST, k);           /* S3-3: a new page is drawn before the panel */
        if (!pre) {
            switch (cr_region(CRR_LIST, PANEL_CR_LIST, x, y, w + 3, DOOMO_MIN(h + 3, crl.sh - 13 - y), k)) {
            case 2: return;                         /* G2-CR: on both held pages already */
            case 0:
                ui_window_shadow(x, y, w, h);
                plat_panel_end();
                return;
            default: break;
            }
            if (CR_CALM) plat_panel_solid();        /* a still backdrop */
        }
    } else {
        cr.hd_n[CRR_LIST] = 0;
    }
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, t)) { grid_end(panel, pre, grid_k); return; }
    st = ui_style(WIN_CREAM);
    /* Keep the row title and the result count in separate measured columns. */
    doomo_snprintf(buf, sizeof(buf), "%d/%d", cr.g_n ? cr.g_sel + 1 : 0, cr.g_n);
    {
        int tw = ui_text_width(buf);
        ui_text(x + 7, y + 5, cr_fit(cr_row_label(row), w - tw - 20, b2), st->text);
        ui_text(x + w - 7 - tw, y + 5, buf, st->text);
    }
    {
        int cy = y + (crl.big ? 17 : 16), end = x + w - 7;
        int start = x + 7;
        const char *chip = cr_grid_chip(cr.g_filter, b2);
        const char *l = btn_name(BTN_L), *r = btn_name(BTN_R);
        int lw = ui_text_width(l), rw = ui_text_width(r);
        if (cr.g_find[0]) {
            doomo_snprintf(buf, sizeof(buf), "/%s", cr.g_find);
            {
                const char *query = cr_fit(buf, (w - 14) / 2, b3);
                int qw = ui_text_width(query);
                ui_text(end - qw, cy + 1, query, st->text);
                end -= qw + 5;
            }
        }
        plat_rect(start, cy - 1, end - start, 11, st->fill_lo);
        ui_text(start + 2, cy + 1, l, st->text_dim);
        ui_text(end - rw - 2, cy + 1, r, st->text_dim);
        ui_text_center((start + lw + end - rw) / 2, cy + 1,
                       cr_fit(chip, end - start - lw - rw - 10, b3), st->text);
    }
    /* the cells */
    for (i = 0; i < rows * cols; i++) {
        int pos = (cr.g_top + i / cols) * cols + i % cols, v = cr_grid_choice(pos);
        int cx = gx + (i % cols) * cell, cy = gy + (i / cols) * cell, sel = pos == cr.g_sel;
        DoomoImage im;
        if (v < 0) break;
        /* a locked part: its picture as it is (so you can see what it is), on a lavender cell with a
         * padlock; the footer says how to unlock it */
        if (sel) {
            int shake = cr.pick_err ? ((cr.pick_err & 2) ? 1 : -1) : 0;
            ui_round_rect(cx - 1 + shake, cy - 1, cell + 1, cell + 1, 2, st->text);
            ui_round_rect(cx + 1 + shake, cy + 1, cell - 3, cell - 3, 2, locked_at(v) ? PAL_RAMP(RAMP_VAPE, 6) : PAL_WHITE);
        } else if (locked_at(v)) {
            ui_round_rect(cx, cy, cell - 1, cell - 1, 2, PAL_RAMP(RAMP_VAPE, 4));
            ui_round_rect(cx + 1, cy + 1, cell - 3, cell - 3, 2, PAL_RAMP(RAMP_VAPE, 6));
        } else {
            ui_round_rect(cx, cy, cell - 1, cell - 1, 2, st->fill_lo);
        }
        if (grid_icon(i, cr.browse_index.grid_meta[pos], &im)) {
            int ix = cx + (cell - 1 - PART_ICON_W) / 2, iy = cy + (cell - 1 - PART_ICON_W) / 2;
            plat_image(ix, iy, &im, 1, 0, 0);
        } else {
            ui_text_center(cx + cell / 2, cy + cell / 2 - 4, "?", st->text_dim);
        }
        if (locked_at(v)) cr_padlock(cx + cell - 8, cy + cell - 9, PAL_RAMP(RAMP_VAPE, 1), PAL_RAMP(RAMP_VAPE, 6));
        if (v == cr.pick_orig) ui_star(cx + cell - 5, cy + 3, 2, PAL_UI_GOLD);
    }
    if (cr.g_n == 0)
        ui_text_wrap(x + 10, gy + 4, w - 20, "Nothing here. L / R for other chips, SELECT shows all.", st->text_dim, 1);
    /* scroll bar */
    if ((cr.g_n + cols - 1) / cols > rows) {
        int nr = (cr.g_n + cols - 1) / cols, bx = x + w - 8, th = rows * cell - 2;
        int thumb = DOOMO_MAX(5, th * rows / nr), ty = gy + (th - thumb) * cr.g_top / DOOMO_MAX(1, nr - rows);
        ui_round_rect(bx, gy, 3, th, 1, st->fill_lo);
        ui_round_rect(bx, ty, 3, thumb, 1, st->accent);
    }
    /* The name stays on its own line while a set name or unlock hint scrolls below. */
    {
        int v = cr_grid_choice(cr.g_sel), fy = y + h - 24, locked = locked_at(v);
        const PartMeta *m = v >= 0 ? &doomo_part_meta[cr.browse_index.grid_meta[cr.g_sel]] : NULL;
        plat_rect(x + 5, fy - 3, w - 10, 1, st->outline);
        if (m) {
            const char *detail = locked ? cr_lock_hint(row, v) : doomo_part_sets[m->set].name;
            int inset = locked ? 10 : 0;
            if (locked) cr_padlock(x + 9, fy + 1, st->text, st->fill);
            ui_text(x + 8 + inset, fy, cr_marquee(part_meta_name(m), w - 16 - inset, b2), st->text);
            ui_text(x + 8, fy + 11, cr_marquee(detail, w - 16, b3), st->text);
        }
    }
    grid_end(panel, pre, grid_k);
}
