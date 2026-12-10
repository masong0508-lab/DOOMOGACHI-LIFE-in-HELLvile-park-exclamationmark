/* studio.c - SCENE_STUDIO, the Music Studio (owner: studio): tabs, input
 * routing, the undo journal, popup menus, the citizen picker, unlock
 * rules and the drawing helpers the tabs share.
 *
 * CONTROLS (GBA buttons; PS1 extras in brackets)
 *   L / R            previous / next tab (in NOTES: previous / next pattern)
 *   SELECT + L / R   previous / next tab from anywhere            [L2 / R2]
 *   SELECT (tap)     the tab's tools menu (copy / paste, quick fills ...)
 *   SELECT + B       undo                                          [Triangle]
 *   SELECT + A       redo                                          [Square]
 *   SELECT + UP      the control card ("?") of the tab
 *   START            play / stop (the prompt bar names what: "Play from here" / "Play song")
 *   B                back (leave the studio; in NOTES: erase / tie)
 *
 * UNDO keeps a byte journal of the working song: before an edit the
 * changed bytes are run-length coded into a STUDIO_UNDO_BYTES ring
 * (oldest steps fall out first), so 16+ ordinary edits (a note, a lyric
 * line, a setting) always fit and even whole-song changes usually do.
 * REDO (ST-EASY): an undo saves the bytes it overwrites, in the same record
 * format, into a second journal in the scene scratch (st_easy()); a redo
 * replays it and puts the step back on the undo journal. Any new edit
 * empties the redo journal.
 */
#include "studio_int.h"
#include <stdarg.h>

Studio studio;

static void studio_enter(int arg);
static void studio_leave(void);
static void studio_update(void);
static void studio_draw(void);

const DoomoScene SCENE_STUDIO = { "STUDIO", studio_enter, studio_leave, studio_update,
                                  studio_draw, 0 };

/* The concert module may hand our songs to its big stage (song.h). */
__attribute__((weak)) int concert_stage_song(const DoomoSong *s)
{
    (void)s;
    return 0;
}
__attribute__((weak)) int concert_stage_song_x(const DoomoSong *s, const struct SongExt *x)
{
    (void)x;
    return concert_stage_song(s);
}


/* ====================================================================== */
/* small services                                                           */
int st_wide(void) { return plat_screen_w() >= 300; }

const char *st_name(int id)
{
    const DoomoResident *r;
    if (id == DOOMO_PLAYER_ID) {
        r = &doomo_town.player;
        return r->name[0] ? r->name : "You";
    }
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS) return "";
    r = TOWN_RES(id);
    return r->status == RES_EMPTY ? "" : r->name;
}

void st_msg(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    doomo_vsnprintf(studio.msg, sizeof(studio.msg), fmt, ap);
    va_end(ap);
    studio.msg_t = 75;
}

StRect st_content(void)
{
    StRect r;
    r.x = 4;
    r.y = 19;
    r.w = plat_screen_w() - 8;
    r.h = plat_screen_h() - 19 - 15;
    return r;
}

void st_stop(void)
{
    if (song_playing()) song_stop();
}

void st_play_from(int order_pos)
{
    if (song_playing()) { song_stop(); return; }
    song_play_at(SS, -1, order_pos, 0);
}

int st_tab_needs_select(void)
{
    return studio.tab == STAB_NOTES || studio.tab == STAB_PLAY ||
           (studio.tab == STAB_ORDER && st_adv_grid());
}

void st_set_tab(int tab)
{
    tab = (tab + STAB_COUNT) % STAB_COUNT;
    if (tab == studio.tab) return;
    if (tab == STAB_ORDER) st_adv_try_open();      /* ST-ADV: on Advanced the classic order becomes an arrangement (once) */
    if (studio.tab == STAB_STAGE) stage_leave();
    if (studio.tab == STAB_PLAY) tab_play_leave();
    st_expert_forget();
    studio.tab = (uint8_t)tab;
    studio.tab_t = 0;
    studio.a_edit = 0;
    studio.sub = SUB_NONE;                      /* ST-TOOLS: a tab opens on its main screen */
    st_help_arm();
    audio_sfx(SFX_CURSOR);
}

/* ====================================================================== */
/* undo journal                                                             */
#define JOIN 0x8000u
#define BIG_OFF 0xFFFEu              /* a journal record with no bytes: the before-image is StEasy.before (STUDIO-30) */
static int coal_key = -1;
static uint16_t coal_used;

static int rle_encode(const uint8_t *src, int n, uint8_t *dst, int cap)
{
    int i = 0, o = 0;
    while (i < n) {
        int run = 1;
        while (i + run < n && src[i + run] == src[i] && run < 129) run++;
        if (run >= 2) {
            if (dst) { if (o + 2 > cap) return -1; dst[o] = (uint8_t)(0x80 | (run - 2)); dst[o + 1] = src[i]; }
            o += 2;
            i += run;
        } else {
            int lit = 1;
            while (i + lit < n && lit < 128 &&
                   !(i + lit + 1 < n && src[i + lit] == src[i + lit + 1])) lit++;
            if (dst) {
                if (o + 1 + lit > cap) return -1;
                dst[o] = (uint8_t)(lit - 1);
                memcpy(dst + o + 1, src + i, (size_t)lit);
            }
            o += 1 + lit;
            i += lit;
        }
    }
    return o;
}

static void rle_decode(const uint8_t *src, int enc, uint8_t *dst, int n)
{
    int i = 0, o = 0;
    while (i < enc && o < n) {
        int c = src[i++];
        if (c & 0x80) {
            int run = (c & 0x7F) + 2;
            uint8_t v = i < enc ? src[i++] : 0;
            while (run-- && o < n) dst[o++] = v;
        } else {
            int lit = c + 1;
            while (lit-- && i < enc && o < n) dst[o++] = src[i++];
        }
    }
}

static uint32_t rd16(const uint8_t *p) { return p[0] | ((uint32_t)p[1] << 8); }
static void wr16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

static void recount(void)
{
    int pos = studio.undo_used, steps = 0;
    while (pos >= 6) {
        const uint8_t *tr = studio.undo + pos - 6;
        if (!(rd16(tr + 2) & JOIN)) steps++;
        pos -= 6 + (int)rd16(tr + 4);
    }
    studio.undo_steps = (uint8_t)DOOMO_MIN(steps, 255);
}

/* drop the oldest record (and the rest of its step) */
static int evict_oldest(void)
{
    int pos = studio.undo_used, first = 0;
    StEasy *ez0 = st_easy();
    if (!pos) return 0;
    if (ez0) ez0->mk_valid = 0;            /* the journal shifts: the make mark would point at the wrong place */
    do {
        while (pos > 0) {
            int start = pos - 6 - (int)rd16(studio.undo + pos - 6 + 4);
            if (start <= 0) { first = pos; break; }
            pos = start;
        }
        memmove(studio.undo, studio.undo + first, (size_t)(studio.undo_used - first));
        studio.undo_used = (uint16_t)(studio.undo_used - first);
        pos = studio.undo_used;
        /* the new oldest record joined the one we dropped: drop it too */
        if (!pos) break;
        {
            int p2 = pos, f2 = pos;
            while (p2 > 0) {
                int start = p2 - 6 - (int)rd16(studio.undo + p2 - 6 + 4);
                if (start <= 0) { f2 = p2; break; }
                p2 = start;
            }
            if (!(rd16(studio.undo + f2 - 6 + 2) & JOIN)) break;
        }
    } while (studio.undo_used);
    recount();
    return 1;
}

static void redo_clear(void)
{
    StEasy *ez = st_easy();
    if (ez) { ez->redo_used = 0; ez->redo_steps = 0; ez->redo_lost = 0; }
}

void ed_reset(void)
{
    st_expert_forget();
    StEasy *ez = st_easy();
    if (ez) { ez->mk_valid = 0; ez->before_ok = 0; }
    studio.undo_used = 0;
    studio.undo_open = 0;
    studio.undo_steps = 0;
    coal_key = -1;
    redo_clear();
}

/* Concert Hall borrows the scene scratch. A large whole-song undo can no
 * longer be reconstructed after that, including any joined arrangement
 * record. Drop that entire step and its predecessors, keeping newer small
 * edits. Never restore an old arrangement onto the current song. */
static void undo_scratch_lost(void)
{
    int pos = studio.undo_used, step_end = pos;
    while (pos >= 6) {
        const uint8_t *tr = studio.undo + pos - 6;
        int enc = (int)rd16(tr + 4), joined = (rd16(tr + 2) & JOIN) != 0;
        if (enc > pos - 6) break;
        if (rd16(tr) == BIG_OFF) {
            memmove(studio.undo, studio.undo + step_end, (size_t)(studio.undo_used - step_end));
            studio.undo_used = (uint16_t)(studio.undo_used - step_end);
            if (!studio.undo_used) studio.undo_open = 0;
            coal_key = -1;
            recount();
            return;
        }
        pos -= enc + 6;
        if (!joined) step_end = pos;
    }
}

/* the journal's record writer. keep_redo = 1 from ed_redo (it is consuming the redo journal), else a step's first
 * record (a fresh edit) empties it. */
static void touch_rec(const void *field, int len, int keep_redo)
{
    const uint8_t *base = (const uint8_t *)&studio.song, *p = (const uint8_t *)field;
    int off, enc;
    if (p < base || len <= 0 || p + len > base + STUDIO_JBYTES) return;
    if (!keep_redo && !studio.undo_open) redo_clear();
    off = (int)(p - base);
    enc = rle_encode(p, len, NULL, 0);
    if (enc + 6 > STUDIO_UNDO_BYTES) {
        StEasy *ez = off == 0 && len == (int)sizeof(DoomoSong) && !studio.undo_open ? st_easy() : NULL;
        if (ez) {
            /* STUDIO-30: a whole song too big for the journal (a composed song a take is made over): the before-image
             * is kept raw in the scene scratch and the journal holds one record that names it. The history before it
             * is dropped as it always was (it could not be reached past this step), the redo journal stays when a
             * redo is replaying. */
            uint16_t ru = ez->redo_used;
            uint8_t rs = ez->redo_steps;
            memcpy(ez->before, base, sizeof(DoomoSong));
            ed_reset();
            if (keep_redo) { ez->redo_used = ru; ez->redo_steps = rs; }
            ez->before_ok = 1;
            wr16(studio.undo, BIG_OFF);
            wr16(studio.undo + 2, (uint32_t)sizeof(DoomoSong));
            wr16(studio.undo + 4, 0);
            studio.undo_used = 6;
            studio.undo_open = 1;
            return;
        }
        /* too big to remember: the history before it is useless now */
        ed_reset();
        studio.undo_open = 2;              /* this step cannot be undone */
        return;
    }
    while (studio.undo_used + enc + 6 > STUDIO_UNDO_BYTES) {
        if (!evict_oldest()) break;
    }
    if (studio.undo_open == 2) return;
    rle_encode(p, len, studio.undo + studio.undo_used, STUDIO_UNDO_BYTES - studio.undo_used);
    studio.undo_used = (uint16_t)(studio.undo_used + enc);
    wr16(studio.undo + studio.undo_used, (uint32_t)off);
    wr16(studio.undo + studio.undo_used + 2, (uint32_t)len | (studio.undo_open ? JOIN : 0));
    wr16(studio.undo + studio.undo_used + 4, (uint32_t)enc);
    studio.undo_used = (uint16_t)(studio.undo_used + 6);
    studio.undo_open = 1;
}

void ed_touch(const void *field, int len) { touch_rec(field, len, 0); }

void ed_mark_make(const StartPick *p)
{
    StEasy *ez = st_easy();
    if (!ez) return;
    ez->mk_valid = studio.undo_used >= 6 && !studio.undo_open;
    ez->mk_style = p->style; ez->mk_mood = p->mood; ez->mk_tempo = p->tempo; ez->mk_length = p->length;
    ez->mk_seed = p->seed;
    ez->mk_mark = studio.undo_used;
}

int ed_undo_make(void)
{
    StEasy *ez = st_easy();
    if (!ez || !ez->mk_valid || studio.undo_open || studio.undo_used != ez->mk_mark) return 0;
    if (!ed_undo()) return 0;
    redo_clear();                          /* it is being replaced, not taken back */
    return 1;
}

void ed_commit(void)
{
    StEasy *ez;
    st_expert_forget();
    if (studio.undo_open == 1) recount();
    studio.undo_open = 0;
    studio.dirty = 1;
    ez = st_easy();
    if (ez) { ez->edited = 1; ez->help_t = 0; }   /* the one-line help has done its job */
}

int ed_undo_steps(void) { (void)st_easy(); return studio.undo_steps; }

/* Repeated nudges of one setting (tempo +1 +1 +1 ...) make one step. */
void ed_touch_key(int key, const void *field, int len)
{
    if (key == coal_key && studio.undo_used == coal_used && !studio.undo_open &&
        studio.undo_used >= 6)
        return;
    ed_touch(field, len);
}

void ed_commit_key(int key)
{
    ed_commit();
    coal_key = key;
    coal_used = studio.undo_used;
}

/* ST-EASY: save the bytes [off, off + len) of the working song as one redo record (join: it belongs to the step the
 * previous record started). 0 = no room. */
static int redo_push(StEasy *ez, int off, int len, int join)
{
    const uint8_t *src = (const uint8_t *)&studio.song + off;
    int enc = rle_encode(src, len, NULL, 0);
    uint8_t *tr;
    if (ez->redo_used + enc + 6 > STUDIO_REDO_BYTES) return 0;
    rle_encode(src, len, ez->redo + ez->redo_used, STUDIO_REDO_BYTES - ez->redo_used);
    tr = ez->redo + ez->redo_used + enc;
    wr16(tr, (uint32_t)off);
    wr16(tr + 2, (uint32_t)len | (join ? JOIN : 0));
    wr16(tr + 4, (uint32_t)enc);
    ez->redo_used = (uint16_t)(ez->redo_used + enc + 6);
    return 1;
}

int ed_undo(void)
{
    StEasy *ez;
    int first = 1, keep, is_make, base;
    if (studio.undo_open) ed_commit();
    if (studio.undo_used < 6) return 0;
    ez = st_easy();
    if (studio.undo_used < 6) return 0;       /* reclaim may have removed an unavailable whole-song step */
    st_expert_forget();
    keep = ez != NULL;
    is_make = ez && ez->mk_valid && studio.undo_used == ez->mk_mark;
    base = ez ? ez->redo_used : 0;
    coal_key = -1;
    for (;;) {
        uint8_t *tr = studio.undo + studio.undo_used - 6;
        uint32_t off = rd16(tr), ln = rd16(tr + 2), enc = rd16(tr + 4);
        int join = (ln & JOIN) != 0;
        ln &= ~JOIN;
        int big = 0;
        if (off == BIG_OFF && enc == 0) {
            /* The raw before-image is valid while Studio owns the scratch;
             * reclaim prunes the whole step before this loop can reach it. */
            if (ez && ez->before_ok) { off = 0; big = 1; } else { off = 0xFFFFu; keep = 0; }
        }
        if (off + ln <= STUDIO_JBYTES && enc + 6 <= studio.undo_used) {
            /* the first record pushed is the last one a redo pops: it carries no JOIN, the rest do */
            if (keep && !redo_push(ez, (int)off, (int)ln, !first)) keep = 0;
            first = 0;
            if (big) memcpy(&studio.song, ez->before, sizeof(DoomoSong));
            else rle_decode(tr - enc, (int)enc, (uint8_t *)&studio.song + off, (int)ln);
        }
        studio.undo_used = (uint16_t)(studio.undo_used - 6 - enc);
        if (!join || studio.undo_used < 6) break;
    }
    if (is_make) ez->mk_valid = 0;         /* the journal no longer ends on that step */
    if (is_make && !keep && base + 14 <= STUDIO_REDO_BYTES) {
        /* the made song is too big to keep as an image: keep the recipe (picks + seed) and recompose on redo */
        uint8_t *q = ez->redo + base;
        q[0] = ez->mk_style; q[1] = ez->mk_mood; q[2] = ez->mk_tempo; q[3] = ez->mk_length;
        wr16(q + 4, ez->mk_seed & 0xFFFFu); wr16(q + 6, ez->mk_seed >> 16);
        wr16(q + 8, 0xFFFFu); wr16(q + 10, 8u); wr16(q + 12, 8u);
        ez->redo_used = (uint16_t)(base + 14);
        if (ez->redo_steps < 255) ez->redo_steps++;
        ez->redo_lost = 0;
    } else if (ez) {
        if (keep && !first) { if (ez->redo_steps < 255) ez->redo_steps++; ez->redo_lost = 0; }
        else { ez->redo_used = 0; ez->redo_steps = 0; ez->redo_lost = 1; }   /* it did not fit: no redo (never half a step) */
    }
    recount();
    studio.dirty = 1;
    return 1;
}

int ed_redo_steps(void)
{
    StEasy *ez = st_easy();
    return ez ? ez->redo_steps : 0;
}

/* The step the last undo took back. Each redo record is the "after" image of a range; replaying it first puts the
 * range's current bytes on the undo journal as one step (touch_rec, keep_redo). */
int ed_redo(void)
{
    StEasy *ez = st_easy();
    if (!ez || ez->redo_used < 6) return 0;
    if (studio.undo_open) ed_commit();
    coal_key = -1;
    for (;;) {
        uint8_t *tr = ez->redo + ez->redo_used - 6;
        uint32_t off = rd16(tr), ln = rd16(tr + 2), enc = rd16(tr + 4);
        int join = (ln & JOIN) != 0;
        ln &= ~JOIN;
        if (off == 0xFFFFu && ln == 8 && enc == 8 && ez->redo_used >= 14) {
            /* a recipe record: recompose the song the undo took back (same picks, seed and starting song) */
            StartPick pk;
            const uint8_t *q = tr - 8;
            pk.style = q[0]; pk.mood = q[1]; pk.tempo = q[2]; pk.length = q[3];
            pk.seed = rd16(q + 4) | (rd16(q + 6) << 16);
            ez->redo_used = (uint16_t)(ez->redo_used - 14);
            touch_rec(&studio.song, (int)sizeof(DoomoSong), 1);   /* keep_redo: older redo steps stay */
            studio_make_song(&studio.song, &pk);
            ed_commit();
            ed_mark_make(&pk);
            if (ez->redo_steps) ez->redo_steps--;
            ez->redo_lost = 0;
            return 1;
        }
        if (off + ln <= STUDIO_JBYTES && enc + 6 <= ez->redo_used) {
            touch_rec((const uint8_t *)&studio.song + off, (int)ln, 1);
            rle_decode(tr - enc, (int)enc, (uint8_t *)&studio.song + off, (int)ln);
        }
        ez->redo_used = (uint16_t)(ez->redo_used - 6 - (int)enc);
        if (!join || ez->redo_used < 6) break;
    }
    if (ez->redo_steps) ez->redo_steps--;
    ez->redo_lost = 0;
    ed_commit();
    return 1;
}

/* ====================================================================== */
/* popups                                                                   */
void st_popup(const char *title, const char *const *items, int n, uint32_t lock,
              StudioPopDone done)
{
    int i;
    n = DOOMO_CLAMP(n, 1, 10);
    studio.pop_title = title;
    for (i = 0; i < n; i++) studio.pop_items[i] = items[i];
    studio.pop_n = (uint8_t)n;
    studio.pop_sel = 0;
    while (studio.pop_sel < n - 1 && (lock & (1u << studio.pop_sel))) studio.pop_sel++;
    studio.pop_lock = lock;
    studio.pop_done = done;
    studio.pop_help = NULL;
    studio.pop_hw = 0;
    studio.pop_t = 0;
    studio.msg_t = 0;                       /* ST-TOOLS: the card covers the bubble; with it gone the popup frame can be held (a full frame
                                             * of the chord track + the card is 55 ms on the GBA, two frames) */
    audio_sfx(SFX_BLIP);
}

/* ST-TOOLS: the help of the highlighted item is the last line of the card (inside it, so the held frame of a popup
 * repaints it: the bar under the popup is part of the kept page). The card is as wide as the longest of them. */
void st_popup_help(const char *const *help)
{
    int i, w = 0;
    studio.pop_help = help;
    if (help) for (i = 0; i < studio.pop_n; i++) if (help[i]) w = DOOMO_MAX(w, ui_text_width(help[i]));
    studio.pop_hw = (uint16_t)w;
}

int st_popup_open(void) { return studio.pop_n != 0; }

static void popup_update(void)
{
    int n = studio.pop_n;
    studio.pop_t++;
    if (btn_repeat(BTN_UP)) { studio.pop_sel = (uint8_t)((studio.pop_sel + n - 1) % n); audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { studio.pop_sel = (uint8_t)((studio.pop_sel + 1) % n); audio_sfx(SFX_CURSOR); }
    if (btn_pressed(BTN_A)) {
        StudioPopDone d = studio.pop_done;
        int c = studio.pop_sel;
        if (studio.pop_lock & (1u << c)) { audio_sfx(SFX_ERROR); st_msg("Locked! Keep making music"); return; }
        studio.pop_n = 0;
        audio_sfx(SFX_SELECT);
        if (d) d(c);
    } else if (btn_pressed(BTN_B)) {
        StudioPopDone d = studio.pop_done;
        studio.pop_n = 0;
        audio_sfx(SFX_CANCEL);
        if (d) d(-1);
    }
}

/* the rows of a long menu (9 or 10 items: the Pattern tools) are 11 px apart, so the card with its help line fits
 * the 160 px screen */
static int pop_pitch(void) { return studio.pop_n >= 9 ? 11 : 12; }

static void popup_rect(int *x, int *y, int *w, int *h)
{
    int i;
    *w = 0;
    for (i = 0; i < studio.pop_n; i++) *w = DOOMO_MAX(*w, ui_text_width(studio.pop_items[i]));
    *w = DOOMO_MAX(*w + 30, ui_text_width(studio.pop_title) + 20);
    if (studio.pop_help) *w = DOOMO_MAX(*w, studio.pop_hw + 16);
    *h = studio.pop_n * pop_pitch() + 24 + (studio.pop_help ? 14 : 0);
    *x = (plat_screen_w() - *w) / 2;
    *y = (plat_screen_h() - *h) / 2;
}

/* S2-1: 1 while a held frame is drawn (studio_draw): the screen under the popup / picker is dimmed on the kept
 * page already */
#if !defined(DOOMO_PLATFORM_PS1)
static uint8_t st_held;
#define ST_HELD st_held
#else
#define ST_HELD 0                  /* the PS1 never holds (ui.h): no byte of resident .bss for it */
#endif

static void popup_draw(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), i, w, h, x, y;
    const UiStyle *st = ui_style(WIN_CREAM);
    popup_rect(&x, &y, &w, &h);
    if (!ST_HELD) plat_shade_rect(0, 0, sw, sh, 9);
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, studio.pop_t)) return;
    ui_title(sw / 2, y - 5, studio.pop_title, WIN_CUTE);
    for (i = 0; i < studio.pop_n; i++) {
        int pit = pop_pitch(), yy = y + 13 + i * pit, locked = (studio.pop_lock >> i) & 1;
        if (i == studio.pop_sel) {
            ui_round_rect(x + 5, yy - 2, w - 10, pit, 3, st->accent);
            ui_cursor(x + 7, yy);
        }
        ui_text(x + 18, yy, studio.pop_items[i],
                locked ? st->text_dim : (i == studio.pop_sel ? PAL_WHITE : st->text));
        if (locked) ui_text(x + w - 14, yy, STR_ICON_X, st->text_dim);
    }
    if (studio.pop_help && studio.pop_help[studio.pop_sel]) {       /* ST-TOOLS: what the highlighted item does */
        int fy = y + 13 + studio.pop_n * pop_pitch();
        plat_rect(x + 8, fy, w - 16, 1, st->text_dim);
        ui_text(x + 8, fy + 3, studio.pop_help[studio.pop_sel], st->text);
    }
}

/* ====================================================================== */
/* citizen picker                                                           */
static struct {
    const char *title;
    void (*done)(int id);
    uint16_t t;
    int16_t ids[7];
    uint8_t rows;
} pk;

static int seq_of(int id) { return id == DOOMO_PLAYER_ID ? 0 : id + 1; }
static int id_of(int seq) { return seq == 0 ? DOOMO_PLAYER_ID : seq - 1; }

static int next_alive(int id, int dir)
{
    int s = seq_of(id), k;
    for (k = 0; k < DOOMO_MAX_RESIDENTS + 1; k++) {
        s = (s + dir + DOOMO_MAX_RESIDENTS + 1) % (DOOMO_MAX_RESIDENTS + 1);
        if (st_alive(id_of(s))) return id_of(s);
    }
    return DOOMO_PLAYER_ID;
}

void st_pick_citizen(const char *title, int start_id, void (*done)(int id))
{
    pk.title = title;
    pk.done = done;
    pk.t = 0;
    pk.rows = 0;
    studio.picking = 1;
    studio.pick_id = (int16_t)(st_alive(start_id) ? start_id : DOOMO_PLAYER_ID);
}

int st_picker_open(void) { return studio.picking; }

void st_picker_update(void)
{
    int k;
    pk.t++;
    if (btn_repeat(BTN_UP)) { studio.pick_id = (int16_t)next_alive(studio.pick_id, -1); audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { studio.pick_id = (int16_t)next_alive(studio.pick_id, 1); audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_L | BTN_LEFT)) {
        for (k = 0; k < 10; k++) studio.pick_id = (int16_t)next_alive(studio.pick_id, -1);
        audio_sfx(SFX_CURSOR);
    }
    if (btn_repeat(BTN_R | BTN_RIGHT)) {
        for (k = 0; k < 10; k++) studio.pick_id = (int16_t)next_alive(studio.pick_id, 1);
        audio_sfx(SFX_CURSOR);
    }
    if (btn_pressed(BTN_A)) {
        studio.picking = 0;
        audio_sfx(SFX_SELECT);
        if (pk.done) pk.done(studio.pick_id);
    } else if (btn_pressed(BTN_B)) {
        studio.picking = 0;
        audio_sfx(SFX_CANCEL);
        if (pk.done) pk.done(-1);
    }
}

static const char *district_of(int id)
{
    if (id == DOOMO_PLAYER_ID) return "You!";
    return RES_DISTRICT(id) ? "Hellvile" : "Hillvile";
}

static void picker_rect(int *x, int *y, int *w, int *h)
{
    int rows = st_wide() ? 7 : 4;
    *w = st_wide() ? 250 : 220;
    *h = rows * 24 + 22;
    *x = (plat_screen_w() - *w) / 2;
    *y = (plat_screen_h() - *h) / 2 + 2;
}

void st_picker_draw(void)
{
    static const uint8_t sec_paint[SECTION_COUNT] = { PAINT_ROSE, PAINT_PEACH, PAINT_MINT, PAINT_SKY };
    static const char sec_letter[SECTION_COUNT] = { 'S', 'A', 'T', 'B' };
    int sw = plat_screen_w(), sh = plat_screen_h(), wide = st_wide();
    int rows = wide ? 7 : 4, rh = 24, w, h, x, y;
    int i, mid = rows / 2, id, lw;
    const UiStyle *st = ui_style(WIN_CREAM);
    picker_rect(&x, &y, &w, &h);
    lw = w - 62;
    if (!ST_HELD) plat_shade_rect(0, 0, sw, sh, 9);
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, pk.t)) return;
    ui_title(sw / 2, y - 5, pk.title ? pk.title : "Who sings?", WIN_CUTE);
    /* Town time stops in Studio. Refresh neighbors on entry, cursor
     * movement or a layout change. Portrait warmup uses the same rows. */
    if (pk.rows != rows || pk.ids[mid] != studio.pick_id) {
        pk.rows = (uint8_t)rows;
        pk.ids[mid] = studio.pick_id;
        for (i = mid - 1; i >= 0; i--) pk.ids[i] = (int16_t)next_alive(pk.ids[i + 1], -1);
        for (i = mid + 1; i < rows; i++) pk.ids[i] = (int16_t)next_alive(pk.ids[i - 1], 1);
    }
    for (i = 0; i < rows; i++) {
        int yy = y + 10 + i * rh, sel = i == mid;
        const DoomoResident *r;
        char sl[2] = { 0, 0 };
        id = pk.ids[i];
        r = town_res(id);
        if (sel) {
            ui_round_rect(x + 5, yy, lw, rh - 1, 4, st->accent);
            ui_cursor(x + 6, yy + 8);
        }
        st_chibi_ui(id, x + 16, yy, 0, sel ? (int)(studio.t / 8) & 3 : 0, 0, 0);
        ui_text(x + 36, yy + 3, st_name(id), sel ? PAL_WHITE : st->text);
        ui_text(x + 36, yy + 12, district_of(id), sel ? ui_lighter(st->accent) : st->text_dim);
        if (r) {
            int sec = song_section_of_voice(RES_VOICE_VIEW(r));
            sl[0] = sec_letter[sec];
            ui_round_rect(x + lw - 6, yy + 6, 9, 11, 3, PAL_PAINT(sec_paint[sec], 0));
            ui_text(x + lw - 4, yy + 7, sl, PAL_WHITE);
            if (wide) ui_text(x + lw - 12 - ui_text_width(doomo_section_names[sec]), yy + 7,
                              doomo_section_names[sec], sel ? PAL_WHITE : st->text_dim);
        }
    }
    /* the chosen one, big */
    {
        const DoomoImage *img = portrait_image_ui(studio.pick_id, EXPR_HAPPY);
        int px = x + w - 52, py = y + h / 2 - 28 + ui_wave((int)studio.t, 40, 1);
        ui_round_rect(px - 2, py - 2, 52, 60, 6, st->fill_hi);
        if (img) plat_image(px, py, img, 1, 0, 0);
        /* S3-2: the neighbours' faces are drawn in idle time, so a step of the cursor lands on a cached one */
        if (img && portrait_prefetch(pk.ids[mid + 1], EXPR_HAPPY))
            (void)portrait_prefetch(pk.ids[mid - 1], EXPR_HAPPY);
    }
    ui_scroll_arrows(x + lw / 2, y + 6, y + h - 6, 1, 1);
}

/* ====================================================================== */
/* look                                                                     */
uint8_t st_track_color(int t, int shade)
{
    static const uint8_t paints[SONG_TRACKS] = { PAINT_BUBBLEGUM, PAINT_MINT, PAINT_LAVENDER,
                                                 PAINT_HONEY };
    return PAL_PAINT(paints[t & 3], DOOMO_CLAMP(shade, 0, 2));
}

uint8_t st_pattern_color(int p, int shade)
{
    static const uint8_t paints[SONG_PATTERNS] = { PAINT_SKY, PAINT_ROSE, PAINT_LIME,
                                                   PAINT_TANGERINE };
    return PAL_PAINT(paints[p & 3], DOOMO_CLAMP(shade, 0, 2));
}

void st_panel(int x, int y, int w, int h, int style)
{
    ui_window(x, y, w, h, style);
}

void st_chibi(int id, int x, int y, int dir, int frame, int flags, uint8_t col)
{
    const DoomoImage *img = bodyspr_image(id, dir, frame);
    if (img) plat_image(x, y, img, 1, flags, col);
}

/* S3-2: a chibi of a list or the choir row (not the STAGE tab, S3-8's): never drawn whole inside a frame; it comes
 * in over a few ticks (nothing is drawn for them) */
void st_chibi_ui(int id, int x, int y, int dir, int frame, int flags, uint8_t col)
{
    const DoomoImage *img = bodyspr_image_ui(id, dir, frame);
    if (img) plat_image(x, y, img, 1, flags, col);
}

void st_note_glyph(int x, int y, uint8_t c)
{
    /* a tiny eighth note: head at (x, y + 5), stem up, flag */
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_STUDIO_RECT_NOTE)
    /* MS-PF5: the head is ui_fill_ellipse(x + 2, y + 6, 2, 1) drawn as the two rects ellipse_draw makes for
     * r = (2, 1) (half-widths 2 on the middle row, 1 above and below): same pixels, no fx_isqrt. The PS1 /
     * native build keeps the call: there it is a cached shape image. */
    plat_rect(x + 1, y + 5, 3, 3, c);
    plat_rect(x, y + 6, 5, 1, c);
#else
    ui_fill_ellipse(x + 2, y + 6, 2, 1, c);
#endif
    plat_rect(x + 3, y, 1, 6, c);
    plat_rect(x + 4, y + 1, 1, 1, c);
    plat_rect(x + 5, y + 2, 1, 2, c);
}

void st_drum_icon(int d, int cx, int cy, int t)
{
    uint8_t dk = PAL_PAINT(PAINT_CHOCOLATE, 0);
    switch (d) {
    case SONG_DRUM_KICK:
        ui_fill_circle(cx, cy, 4, PAL_PAINT(PAINT_CHERRY, 0));
        ui_fill_circle(cx, cy, 3, PAL_PAINT(PAINT_CHERRY, 1));
        ui_fill_circle(cx - 1, cy - 1, 1, PAL_PAINT(PAINT_ROSE, 2));
        break;
    case SONG_DRUM_SNARE:
        ui_fill_ellipse(cx, cy + 1, 4, 3, PAL_PAINT(PAINT_SILVER, 0));
        ui_fill_ellipse(cx, cy, 4, 2, PAL_WHITE);
        plat_rect(cx - 4, cy + 1, 9, 1, PAL_PAINT(PAINT_CHERRY, 1));
        break;
    case SONG_DRUM_HAT:
        ui_fill_ellipse(cx, cy, 4, 1, PAL_PAINT(PAINT_HONEY, 1));
        plat_rect(cx, cy - 3, 1, 3, dk);
        break;
    case SONG_DRUM_OPEN_HAT:
        ui_fill_ellipse(cx, cy - 1, 4, 1, PAL_PAINT(PAINT_HONEY, 2));
        ui_fill_ellipse(cx, cy + 2, 4, 1, PAL_PAINT(PAINT_HONEY, 1));
        break;
    case SONG_DRUM_CLAP:
        ui_sparkle(cx, cy, (t >> 1) & 15, PAL_PAINT(PAINT_PEACH, 2));
        ui_fill_circle(cx, cy, 1, PAL_PAINT(PAINT_PEACH, 1));
        break;
    case SONG_DRUM_TOM:
        ui_fill_ellipse(cx, cy + 1, 3, 3, PAL_PAINT(PAINT_GRAPE, 0));
        ui_fill_ellipse(cx, cy, 3, 2, PAL_PAINT(PAINT_LAVENDER, 2));
        break;
    case SONG_DRUM_CRASH:
        ui_fill_ellipse(cx, cy, 5, 2, PAL_PAINT(PAINT_LEMON, 1));
        ui_sparkle(cx + 3, cy - 2, (t >> 1) & 15, PAL_WHITE);
        break;
    case SONG_DRUM_COWBELL:
        plat_rect(cx - 2, cy - 3, 4, 2, PAL_PAINT(PAINT_HONEY, 2));
        plat_rect(cx - 3, cy - 1, 6, 4, PAL_PAINT(PAINT_HONEY, 1));
        plat_rect(cx, cy + 3, 1, 1, dk);
        break;
    default:
        break;
    }
}

static void tab_icon(int tab, int cx, int cy, uint8_t c)
{
    switch (tab) {
    case STAB_SONG: st_note_glyph(cx - 3, cy - 4, c); break;
    case STAB_NOTES:
        plat_rect(cx - 3, cy - 3, 2, 2, c); plat_rect(cx + 1, cy - 3, 2, 2, c);
        plat_rect(cx - 3, cy + 1, 2, 2, c); plat_rect(cx + 1, cy + 1, 2, 2, c);
        break;
    case STAB_PLAY:
        ui_fill_circle(cx, cy, 4, c);                                   /* the record dot */
        plat_rect(cx - 1, cy - 1, 3, 3, PAL_WHITE);
        break;
    case STAB_ORDER:
        plat_rect(cx - 3, cy - 3, 7, 2, c); plat_rect(cx - 3, cy, 5, 2, c);
        plat_rect(cx - 3, cy + 3, 6, 1, c);
        break;
    case STAB_LYRICS:
        ui_fill_ellipse(cx, cy - 1, 4, 3, c);
        plat_rect(cx - 2, cy + 2, 2, 2, c);
        break;
    case STAB_CHOIR:
        ui_fill_circle(cx - 3, cy + 1, 2, c); ui_fill_circle(cx + 3, cy + 1, 2, c);
        ui_fill_circle(cx, cy - 2, 2, c);
        break;
    case STAB_STAGE: ui_star(cx, cy, 4, c); break;
    default:
        plat_rect(cx - 3, cy - 4, 7, 8, c);
        plat_rect(cx - 2, cy - 3, 5, 2, PAL_WHITE);
        break;
    }
}


/* ====================================================================== */
/* baked shapes (GBA / DOOMO_STUDIO_BAKE)                                    */
/* A UI shape made of many rects (a tab pill: three rounded rects and a highlight, ~20 plat_rect calls) is painted
 * ONCE through the UI kit's own offscreen target (ui_raster_target: the same rasteriser, so the same pixels) and from
 * then on drawn with one plat_image. On the GBA a plat_rect call costs ~25 us whatever its size, a small blit a
 * tenth of that. Index 0 is transparent in an image and no UI shape is painted with it, so the picture is the same
 * pixel for pixel. The images live in the shared scene scratch (re-claimed and rebuilt when another scene took it). */
#define TP_RECT ST_RECT

static void ez_init(StEasy *e)
{
    memset(e, 0, sizeof(*e));
    undo_scratch_lost();
    e->level = (studio_stats.lines & STUDIO_LINES_LEVEL) ? 1 : 0;
    e->solo_track = -1;
}
#if ST_BAKE
#define BAKE_TAG   0x53424B45u          /* 'SBKE' */
#define BAKE_ENTS  40
#define BAKE_POOL  (10752 - STUDIO_TABSTATE - STUDIO_EXPERT_BYTES - (int)sizeof(DoomoSong))  /* fixed 12 KB claim; CHOIR tiles are ~750 B each */
typedef struct { uint32_t k0, k1; DoomoImage img; int16_t bx, by; } BakeEnt;
/* xs: the open tab's own small state (st_tab_state, the PLAY tab's pads); xs[0] is 0 on a fresh claim */
typedef struct {
    uint16_t top, n;
    BakeEnt e[BAKE_ENTS];
    uint8_t xs[STUDIO_TABSTATE];
#if STUDIO_ADV
    uint32_t expert[STUDIO_EXPERT_BYTES / sizeof(uint32_t)];
#endif
    uint8_t pix[BAKE_POOL];
    StEasy ez;
} BakeSt;
DOOMO_STATIC_ASSERT(sizeof(BakeSt) <= DOOMO_SCENE_SCRATCH, studio_bake_fits_scratch);
static BakeSt *bake_st;

static BakeSt *bake_get(void)
{
    if (bake_st && scene_scratch_mine(BAKE_TAG)) return bake_st;
    bake_st = (BakeSt *)scene_scratch(BAKE_TAG, (uint32_t)sizeof(BakeSt));
    if (bake_st) {
        bake_st->top = 0; bake_st->n = 0; bake_st->xs[0] = 0;
#if STUDIO_ADV
        bake_st->expert[0] = 0;
#endif
        ez_init(&bake_st->ez);
    }
    return bake_st;
}

StEasy *st_easy(void)
{
    BakeSt *b = bake_get();
    return b ? &b->ez : NULL;
}

void st_tab_state_drop(void)
{
    st_expert_forget();
    if (bake_st && scene_scratch_mine(BAKE_TAG)) bake_st->xs[0] = 0;
}

void *st_tab_state(int *fresh)
{
    BakeSt *b = bake_get();
    if (!b) return NULL;
    *fresh = b->xs[0] == 0;
    if (*fresh) { memset(b->xs, 0, sizeof(b->xs)); b->xs[0] = 1; }
    return b->xs;
}

typedef StBakeFn BakeFn;

/* Draws fn(x, y, a) as one image of at most maxpix pixels; returns 0 (nothing drawn) when it cannot be baked, and the
 * caller draws the rects. k0 / k1 name the shape (kind, size, colours): equal keys must mean equal pixels. */
int st_bake(uint32_t k0, uint32_t k1, int x, int y, StBakeFn fn, const int *a, int maxpix)
{
    BakeSt *b = bake_get();
    BakeEnt *e;
    int i, x0, y0, x1, y1, w, h;
    if (!b || plat_draw_skipped()) return 0;
    for (i = 0; i < b->n; i++)
        if (b->e[i].k0 == k0 && b->e[i].k1 == k1) {
            e = &b->e[i];
            plat_image(x + e->bx, y + e->by, &e->img, 1, 0, 0);
            return 1;
        }
    ui_raster_target(NULL, 0, 0, 0, 0);                          /* measure */
    fn(0, 0, a);
    if (!ui_raster_bounds(&x0, &y0, &x1, &y1)) { ui_raster_target_off(); return 0; }
    w = x1 - x0; h = y1 - y0;
    if (w <= 0 || h <= 0 || w * h > maxpix || ((w * h + 3) & ~3) > BAKE_POOL) { ui_raster_target_off(); return 0; }
    if (b->n >= BAKE_ENTS || b->top + ((w * h + 3) & ~3) > BAKE_POOL) { b->n = 0; b->top = 0; }
    e = &b->e[b->n++];
    e->k0 = k0; e->k1 = k1;
    memset(b->pix + b->top, 0, (size_t)(w * h));
    ui_raster_target(b->pix + b->top, x0, y0, w, h);             /* paint */
    fn(0, 0, a);
    ui_raster_target_off();
    e->img.w = (uint16_t)w; e->img.h = (uint16_t)h;
    e->img.pix = b->pix + b->top;
    e->img.uid = doomo_image_new_uid();
    e->bx = (int16_t)x0; e->by = (int16_t)y0;
    b->top = (uint16_t)(b->top + ((w * h + 3) & ~3));
    plat_image(x + e->bx, y + e->by, &e->img, 1, 0, 0);
    return 1;
}

static int bake_draw(uint32_t k0, uint32_t k1, int x, int y, BakeFn fn, const int *a)
{
    return st_bake(k0, k1, x, y, fn, a, 1024);
}
#else
int st_bake(uint32_t k0, uint32_t k1, int x, int y, StBakeFn fn, const int *a, int maxpix)
{
    (void)k0; (void)k1; (void)x; (void)y; (void)fn; (void)a; (void)maxpix;
    return 0;
}

/* no baked images here: one claim of the scene scratch holds the tab state (ST-PLAY, xs[0] is 0 when fresh) and
 * ST-EASY's state (no static pointer: scene_scratch_block()) */
#define EZ_TAG 0x53455A59u              /* 'SEZY' */
typedef struct {
    uint8_t xs[STUDIO_TABSTATE];
#if STUDIO_ADV
    uint32_t expert[STUDIO_EXPERT_BYTES / sizeof(uint32_t)];
#endif
    StEasy ez;
} NoBakeSt;
DOOMO_STATIC_ASSERT(sizeof(NoBakeSt) <= DOOMO_SCENE_SCRATCH, studio_unbaked_fits_scratch);
static NoBakeSt *nb_get(void)
{
    NoBakeSt *e;
    if (scene_scratch_mine(EZ_TAG)) return (NoBakeSt *)scene_scratch_block();
    e = (NoBakeSt *)scene_scratch(EZ_TAG, (uint32_t)sizeof(NoBakeSt));
    if (e) {
        memset(e, 0, sizeof(*e));
        ez_init(&e->ez);
    }
    return e;
}

StEasy *st_easy(void)
{
    NoBakeSt *e = nb_get();
    return e ? &e->ez : NULL;
}

void st_tab_state_drop(void)
{
    st_expert_forget();
    if (scene_scratch_mine(EZ_TAG)) ((NoBakeSt *)scene_scratch_block())->xs[0] = 0;
}

void *st_tab_state(int *fresh)
{
    NoBakeSt *e = nb_get();
    if (!e) return NULL;
    *fresh = e->xs[0] == 0;
    if (*fresh) { memset(e->xs, 0, sizeof(e->xs)); e->xs[0] = 1; }
    return e->xs;
}
#endif

#if STUDIO_ADV
/* Explicit owner word, then the 44-byte readout. A fresh slice never touches
 * xs (Play), ez (undo/redo), or the baked images. */
#define EXPERT_TAG 0x45585054u
void *st_expert_state(int *fresh)
{
#if ST_BAKE
    BakeSt *b = bake_get();
#else
    NoBakeSt *b = nb_get();
#endif
    if (!b) return NULL;
    *fresh = b->expert[0] != EXPERT_TAG;
    if (*fresh) {
        memset(b->expert, 0, sizeof(b->expert));
        b->expert[0] = EXPERT_TAG;
    }
    return b->expert;
}

void st_expert_forget(void)
{
#if ST_BAKE
    if (bake_st && scene_scratch_mine(BAKE_TAG)) bake_st->expert[0] = 0;
#else
    if (scene_scratch_mine(EZ_TAG)) ((NoBakeSt *)scene_scratch_block())->expert[0] = 0;
#endif
}
#endif

void st_mixer_apply(void)
{
    StEasy *e = st_easy();
    song_mixer_set(e ? e->mute_mask : 0, e ? e->solo_track : -1);
}


/* a tab's pill: the current tab (3 rounded rects and a highlight, anchor = its outer top-left) and the others (outline
 * and fill). The same rects as before, drawn straight or, on the GBA, as one baked image. */
static void tab_pill_sel_rects(int x, int y, const int *a)
{
    int w = a[0];
    uint8_t d = (uint8_t)a[1], dd = (uint8_t)a[2], acc = (uint8_t)a[3], lt = (uint8_t)a[4];
    ui_round_rect(x + 1, y + 2, w, 14, 5, dd);
    ui_round_rect(x, y, w, 14, 5, d);
    ui_round_rect(x + 1, y + 1, w - 2, 12, 4, acc);
    TP_RECT(x + 4, y + 2, w - 8, 1, lt);
}

static void tab_pill_sel(int x, int y, int w, const UiStyle *st)
{
    int a[5];
    a[0] = w; a[1] = ui_darker(st->accent); a[2] = ui_darker(ui_darker(st->accent)); a[3] = st->accent;
    a[4] = ui_lighter(st->accent);
#if ST_BAKE
    if (bake_draw(0x10u | (uint32_t)w << 8, (uint32_t)a[1] | (uint32_t)a[2] << 8 | (uint32_t)a[3] << 16 |
                  (uint32_t)a[4] << 24, x, y, tab_pill_sel_rects, a)) return;
#endif
    tab_pill_sel_rects(x, y, a);
}

static void tab_pill_rects(int x, int y, const int *a)
{
    ui_round_rect(x, y, a[0], 12, 4, (uint8_t)a[1]);
    ui_round_rect(x + 1, y + 1, a[0] - 2, 10, 3, (uint8_t)a[2]);
}

static void tab_pill(int x, int y, int w, const UiStyle *st)
{
    int a[3];
    a[0] = w; a[1] = st->outline; a[2] = st->fill_hi;
#if ST_BAKE
    if (bake_draw(0x11u | (uint32_t)w << 8, (uint32_t)a[1] | (uint32_t)a[2] << 8, x, y, tab_pill_rects, a)) return;
#endif
    tab_pill_rects(x, y, a);
}

/* One compact accent identity per Music Studio page.  Stored as palette IDs so
 * the native and console renderers resolve the same colours through PAL_PAINT. */
static const uint8_t tab_rail_paint[STAB_COUNT] = {
    PAINT_LAVENDER, PAINT_MINT, PAINT_SKY, PAINT_TANGERINE,
    PAINT_GRAPE, PAINT_PEACH, PAINT_CHERRY, PAINT_HONEY
};

/* Three-step page trail instead of eight simultaneous tabs. All ports use
 * the same shared renderer, and the active tab is a stable baked pill (no
 * per-frame bounce/cache-key churn on GBA). Neighbour names and the current
 * pad's tab controls identify both directions. The page cycle
 * and SELECT+L/R controls are unchanged, including NOTES pattern switching. */
static void draw_tabs(void)
{
    const UiStyle *st = ui_style(WIN_CUTE);
    int i, x = 4, y = 3, active_x = 4, active_w = 0, shifted = st_tab_needs_select();
    for (i = -1; i <= 1; ++i) {
        int tab = (studio.tab + i + STAB_COUNT) % STAB_COUNT;
        const char *nm = st_tab_label(tab);
        const char *key = shifted ? (i < 0 ? STR_ICON_ARROW_L : STR_ICON_ARROW_R) : btn_name(i < 0 ? BTN_L : BTN_R);
        int kw = ui_text_width(key), w = ui_text_width(nm) + (i == 0 ? 20 : kw + 11);
        if (i == 0) {
            active_x = x;
            active_w = w;
            tab_pill_sel(x, y - 1, w, st);
            tab_icon(tab, x + 8, y + 5, PAL_WHITE);
            ui_text_shadow(x + 15, y + 2, nm, PAL_WHITE, ui_darker(st->accent));
        } else {
            tab_pill(x, y + 1, w, st);
            if (i < 0) {
                ui_text(x + 4, y + 3, key, st->accent_d);
                ui_text(x + 7 + kw, y + 3, nm, st->text_dim);
            } else {
                ui_text(x + 4, y + 3, nm, st->text_dim);
                ui_text(x + w - kw - 4, y + 3, key, st->accent_d);
            }
        }
        x += w + 2;
    }
    /* Constant tab underline: its selected segment follows the focused page
     * rather than a pulsing tab, keeping redraw and image-cache work steady. */
    plat_rect(4, 18, plat_screen_w() - 8, 1, st->fill_hi);
    plat_rect(active_x, 18, active_w, 2,
              PAL_PAINT(tab_rail_paint[studio.tab % STAB_COUNT], 1));
    /* Where shoulders play notes or change a pattern/track, show the real
     * tab chord once beside the trail. It takes the tempo badge's space. */
    if (shifted) {
        const UiPrompt nav = { BTN_SELECT | BTN_L | BTN_R, 0, "" };
        char keys[24];
        int kw = ui_prompts_text(keys, sizeof(keys), &nav, 1, 9999);
        if (x + kw + 2 <= plat_screen_w() - 4)
            ui_text(plat_screen_w() - kw - 4, y + 3, keys, st->text);
        return;
    }
    /* right side: playing indicator / tempo heart */
    {
        int sw = plat_screen_w(), age = song_beat_age();
        int beat = song_playing() ? (age < 3) : ((int)(studio.t * SS->bpm / 1800) & 1);
        StEasy *ez = st_easy();
        char tmp[12];
        const char *buf;
        int rx = sw - 4, bw;
        /* C15: the heart beats the tempo: say so. ST-EASY (speed): the two texts and their widths are kept until the
         * tempo changes (a snprintf and two text measures a frame on every tab) */
        if (ez && ez->bpm_val == SS->bpm && ez->bpm_full[0]) {
            buf = ez->bpm_full; bw = ez->bpm_wf;
            if (sw - 4 - bw <= x + 12) { buf = ez->bpm_short; bw = ez->bpm_ws; }
        } else {
            doomo_snprintf(tmp, sizeof(tmp), "%d bpm", SS->bpm);
            if (ez) {
                doomo_snprintf(ez->bpm_full, sizeof(ez->bpm_full), "%d bpm", SS->bpm);
                doomo_snprintf(ez->bpm_short, sizeof(ez->bpm_short), "%d", SS->bpm);
                ez->bpm_wf = (uint8_t)ui_text_width(ez->bpm_full);
                ez->bpm_ws = (uint8_t)ui_text_width(ez->bpm_short);
                ez->bpm_val = SS->bpm;
                buf = ez->bpm_full; bw = ez->bpm_wf;
                if (sw - 4 - bw <= x + 12) { buf = ez->bpm_short; bw = ez->bpm_ws; }
            } else {
                if (sw - 4 - ui_text_width(tmp) <= x + 12) doomo_snprintf(tmp, sizeof(tmp), "%d", SS->bpm);
                buf = tmp; bw = ui_text_width(tmp);
            }
        }
        rx -= bw;
        if (rx > x + 12) {
            ui_text_outline(rx, y + 3, buf, PAL_WHITE, st->outline);
            ui_heart(rx - 7, y + 7, beat ? 5 : 4, song_playing() ? PAL_PAINT(PAINT_ROSE, 1)
                                                                 : PAL_PAINT(PAINT_BUBBLEGUM, 2));
        }
    }
}

/* Only the insides of opaque panels are covered. Keep their corners and the gap
 * between the list and preview on the SONG and Templates pages visible. */
static int backdrop_holes(StRect r, int holes[8])
{
    int ww = r.w, wh = r.h, second = 0;
    switch (studio.tab) {
    case STAB_SONG:
        ww = st_wide() ? 182 : 146;
        second = !studio.card && r.w - ww - 4 >= 70;  /* tab_song_draw omits a too-narrow preview */
        break;
    case STAB_LYRICS: wh = 8 * (st_wide() ? 13 : 10) + 8; break;
    case STAB_FILE:
        if (studio.fmode == 1) {
            ww = st_wide() ? 170 : 128;
            second = 1;
        }
        break;
    case STAB_NOTES: case STAB_PLAY: case STAB_ORDER: case STAB_CHOIR: case STAB_STAGE: break;
    default: return 0;
    }
    holes[0] = r.x + 4; holes[1] = r.y + 4; holes[2] = r.x + ww - 4; holes[3] = r.y + wh - 4;
    if (!second) return 1;
    /* Between the rounded corners the opaque body extends all the way to each vertical edge. */
    holes[0] = r.x; holes[2] = r.x + ww;
    holes[4] = r.x + ww + 4; holes[5] = holes[1]; holes[6] = r.x + r.w; holes[7] = holes[3];
    return 2;
}

/* floating notes behind everything */
static void draw_backdrop(StRect r)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), i, holes[8], n = backdrop_holes(r, holes);
    uint32_t t = studio.t;
    int span = sh + 20, xpos = 17 % sw, ypos = (int)((t / 2) % (uint32_t)span);
    int dx = 53 % sw, dy = 37 % span;
    ui_backdrop_holes(WIN_CUTE, t, holes, n);
    for (i = 0; i < 7; i++) {
        int y = sh - ypos, x = xpos, j;
        xpos += dx;
        if (xpos >= sw) xpos -= sw;
        ypos += dy;
        if (ypos >= span) ypos -= span;
        if (y + 8 <= 0 || y >= sh) continue;
        /* On the split pages both panels share a height. Skip the wave lookup if
         * the entire six-pixel-wide note stays behind either panel at every offset. */
        if (n == 2 && y >= holes[1] && y + 8 <= holes[3] &&
            ((x - 6 >= holes[0] && x + 12 <= holes[2]) ||
             (x - 6 >= holes[4] && x + 12 <= holes[6]))) continue;
        x += ui_wave((int)t + i * 40, 90, 6);
        for (j = 0; j < n; j++) {
            const int *h = holes + 4 * j;
            if (x >= h[0] && x + 6 <= h[2] && y >= h[1] && y + 8 <= h[3]) break;
        }
        if (j < n) continue;
        st_note_glyph(x, y, PAL_PAINT(i & 1 ? PAINT_LAVENDER : PAINT_ROSE, 2));
    }
}

static void draw_msg(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), w, x, y, age;
    if (!studio.msg_t) return;
    age = 75 - studio.msg_t;
    w = ui_text_width(studio.msg) + 16;
    x = (sw - w) / 2;
    y = sh - 34;
    if (studio.msg_t < 8) y += (8 - studio.msg_t) * 2;
    if (!ui_window_pop(x, y, w, 15, WIN_MINT, age)) return;
    ui_text(x + 8, y + 4, studio.msg, ui_style_text(WIN_MINT));
}

/* ====================================================================== */
/* unlocks                                                                  */
int studio_wave_ok(int wave)
{
    if (wave == WAVE_PULSE12) return unlock_has(UL_STUDIO_WAVE_TINY);
    if (wave == WAVE_SAW) return unlock_has(UL_STUDIO_WAVE_SAW);
    if (wave == WAVE_NOISE) return unlock_has(UL_STUDIO_WAVE_STATIC);
    return 1;
}

int studio_kit_ok(int kit)
{
    switch (kit) {
    case SONG_KIT_TOY: return unlock_has(UL_STUDIO_KIT_TOY);
    case SONG_KIT_BONES: return unlock_has(UL_STUDIO_KIT_BONES);
    case SONG_KIT_808: return unlock_has(UL_STUDIO_KIT_808);
    case SONG_KIT_FORGE: return unlock_has(UL_STUDIO_KIT_FORGE);
    default: return 1;
    }
}

int studio_layout_ok(int layout)
{
    return layout != CHOIR_PYRAMID || unlock_has(UL_STUDIO_LAYOUT_PYRAMID);
}

int studio_template_ok(int t)
{
    int u = studio_template_unlock(t);
    return u < 0 || unlock_has(u);
}

static int popcount16(unsigned v) { int n = 0; while (v) { v &= v - 1; n++; } return n; }

void studio_check_unlocks(void)
{
    const StudioStats *s = &studio_stats;
    if (s->saved >= 1) unlock_grant(UL_STUDIO_WAVE_TINY);
    if (s->saved >= 2) unlock_grant(UL_STUDIO_KIT_TOY);
    if (s->saved >= 3) unlock_grant(UL_STUDIO_TPL_SHANTY);
    if (s->performed >= 1) unlock_grant(UL_STUDIO_WAVE_SAW);
    if (s->performed >= 2) unlock_grant(UL_STUDIO_KIT_808);
    if (s->performed >= 3) unlock_grant(UL_STUDIO_TPL_DISCO);
    if (s->inspired >= 1) unlock_grant(UL_STUDIO_KIT_BONES);
    if (s->inspired >= 3) unlock_grant(UL_STUDIO_TPL_JAZZ);
    if (STUDIO_LINES(s) >= 20) unlock_grant(UL_STUDIO_WAVE_STATIC);
    if (s->encores >= 1) unlock_grant(UL_STUDIO_TPL_SYNTH);
    if (popcount16(s->genres) >= 4) unlock_grant(UL_STUDIO_KIT_FORGE);
    if (s->best_choir >= 10) unlock_grant(UL_STUDIO_LAYOUT_PYRAMID);
    if (s->best_choir >= SONG_SINGERS) unlock_grant(UL_STUDIO_TPL_FORGE);
}

/* ====================================================================== */
/* the scene                                                                */
void studio_edit(const DoomoSong *s)
{
    if (!s) return;
    studio.song = *s;
    song_sanitize(&studio.song);
    studio.song.flags |= SONGF_VALID | SONGF_CUSTOM;
    scene_push(&SCENE_STUDIO, -3);
}

static void new_song(void)
{
    song_clear(SS);
    studio_choir_fill(SS, FILL_CLEAR, -1, 0);
    SS->singer[0] = DOOMO_PLAYER_ID;
    studio.slot = -1;
}

static void studio_enter(int arg)
{
    st_tab_state_drop();                    /* a new visit: the PLAY tab's pads start from their defaults */
    studio_part_memo_reset();
    studio.active = 1;
    studio.t = 0;
    studio.tab_t = 0;
    studio.msg_t = 0;
    studio.pop_n = 0;
    studio.picking = 0;
    studio.show = 0;
    studio.help = 0;
    if (arg != -1) studio.card = 0;        /* (-1: back from a pushed scene: the card stays as it was) */
    studio.sel_held = studio.sel_used = 0;
    studio.prev_music = (int16_t)audio_music_current();
    audio_music(SONG_NONE);
    st_mixer_apply();
    plat_reverb(PLAT_REVERB_ROOM);          /* PS1: the SPU room reverb on the tone voices (MS-S4) */
    if (arg <= STUDIO_ARG_DEMO(0) && arg > STUDIO_ARG_DEMO(STUDIO_TEMPLATES)) {
        /* runner / tests: premade citizens move in, a template is loaded */
        if (!town_count(-1)) town_new(TOWN_FREEPLAY, 1, TOWN_POP_PREMADE);
        studio_template_load(SS, STUDIO_ARG_DEMO(0) - arg);
        st_adv_enter(-1);
        studio.slot = -1;
        studio.tab = STAB_SONG;
        arg = -2;
        ed_reset();
    } else if (arg >= 0 && arg < SONG_BOOK_SIZE) {
        if (doomo_song_book[arg].flags & SONGF_VALID) {
            studio.song = doomo_song_book[arg];
            studio.slot = (int8_t)arg;
            st_adv_enter(arg);             /* its arrangement page, if it has one */
        } else {
            st_adv_enter(-1);
            new_song();
            st_card_open();                /* an empty page: "Start a song" */
        }
        studio.tab = STAB_SONG;
    } else if (arg == -3) {
        studio.slot = -1;                  /* studio_edit() copied it in */
        st_adv_enter(-1);
        studio.tab = STAB_SONG;
    } else if (arg == -2 || !(studio.song.flags & SONGF_VALID)) {
        st_adv_enter(-1);
        new_song();
        studio.tab = STAB_SONG;
        st_card_open();                    /* ST-EASY: an empty song opens on "Start a song" */
    }
    song_sanitize(SS);
    if (arg != -1) {
        ed_reset();
        studio.dirty = arg == -3;
        studio.pat = studio.trk = studio.stp = studio.ntop = 0;
        studio.osel = studio.otop = studio.lsel = studio.ltop = 0;
        studio.csel = 0;
        studio.fsel = studio.ftop = 0;
        studio.srow = studio.stop = 0;
    }
    if (!studio.last[0]) {
        studio.last[0] = 72; studio.last[1] = 64; studio.last[2] = 48;
        studio.last[3] = SONG_DRUM_KICK;
    }
    studio.clip_pat = studio.clip_trk = -1;
    studio.rng_a = -1;
    studio.muse = -1;
    studio.fmode = 0;
    if (arg != -1) {                       /* a new visit: the help line is back (not when a pushed scene returns) */
        StEasy *ez = st_easy();
        if (ez) ez->edited = 0;
        st_help_arm();
    }
}

static void studio_leave(void)
{
    if (studio.tab == STAB_PLAY) tab_play_leave();
    song_stop();
    stage_leave();
    studio.active = 0;
    song_mixer_set(0, -1);
    plat_reverb(PLAT_REVERB_OFF);
    audio_music(studio.prev_music);
}

static void leave_now(void)
{
    if (scene_depth() > 1) scene_pop();
    else scene_set(&SCENE_TITLE, 0);
}

static void leave_choice(int c)
{
    if (c == 1) st_file_open_save();
    else if (c == 2) leave_now();
}

void studio_try_leave(void)
{
    static const char *const items[3] = { "Keep writing", "Save to song book", "Leave (unsaved!)" };
    if (studio.dirty) { st_popup("Leave the studio?", items, 3, 0, leave_choice); return; }
    leave_now();
}

static void global_input(void)
{
    /* SELECT: chords while held, the tab's tools on a clean tap */
    if (btn_pressed(BTN_SELECT)) { studio.sel_held = 1; studio.sel_used = 0; }
    else if (studio.sel_held && !btn_down(BTN_SELECT) && !btn_released(BTN_SELECT)) studio.sel_held = 0;   /* released while the card was up */
    if (studio.sel_held) {
        if (btn_pressed(BTN_L)) { st_set_tab(studio.tab - 1); studio.sel_used = 1; }
        if (btn_pressed(BTN_R)) { st_set_tab(studio.tab + 1); studio.sel_used = 1; }
        if (btn_pressed(BTN_B | BTN_Y | BTN_A | BTN_X | BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT))
            studio.sel_used = 1;
    }
    if ((btn_pressed(BTN_Y) && studio.tab != STAB_PLAY) || (studio.sel_held && btn_pressed(BTN_B | BTN_Y))) {
        if (ed_undo()) { st_msg("Undo! (%d left)", ed_undo_steps()); audio_sfx(SFX_CANCEL); }
        else { st_msg("Nothing to undo"); audio_sfx(SFX_ERROR); }
    }
    /* ST-EASY: redo (SELECT+A reads as X on a GBA), the "?" control card, START = play. PLAY keeps those buttons
     * (X, SELECT+A, SELECT+UP, START, L2 / R2) for its pads and its own prompts. */
    if (studio.tab != STAB_PLAY) {
        if (btn_pressed(BTN_X) || (studio.sel_held && btn_pressed(BTN_A))) {
            if (ed_redo()) { st_msg("Redo! (%d more)", ed_redo_steps()); audio_sfx(SFX_SELECT); }
            else { st_msg(st_easy() && st_easy()->redo_lost ? "Too big to redo" : "Nothing to redo"); audio_sfx(SFX_ERROR); }
        }
        if (studio.sel_held && btn_pressed(BTN_UP)) { st_help_open(); return; }
        if (btn_pressed(BTN_START)) st_start();
        if (btn_pressed(BTN_L2)) st_set_tab(studio.tab - 1);
        if (btn_pressed(BTN_R2)) st_set_tab(studio.tab + 1);
    }
}

int studio_sel_tap;

static void studio_update(void)
{
    studio.t++;
    if (studio.tab_t < 60000) studio.tab_t++;
    if (studio.msg_t) studio.msg_t--;
    {
        /* the one-line help stays on the bar until the first button press on the tab (the switch back to the prompt
         * bar then lands on a frame that has work anyway, not on an idle one), at most 30 s */
        StEasy *ez = st_easy();
        if (ez && ez->help_t) {
            if (btn_pressed(BTN_A | BTN_B | BTN_X | BTN_Y | BTN_L | BTN_R | BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT |
                            BTN_START | BTN_SELECT)) ez->help_t = 0;
            else ez->help_t--;
        }
    }
    song_tick();
    studio_sel_tap = 0;
    if (studio.picking) { st_picker_update(); return; }
    if (studio.pop_n) { popup_update(); return; }
    if (studio.help) { st_help_update(); return; }
    if (studio.tab == STAB_STAGE && stage_fullscreen()) { tab_stage_update(); return; }
    if (studio.t > 8 && tip_once(TIP_STUDIO)) return;               /* CL4: the tabs, once */
    global_input();
    if (btn_released(BTN_SELECT) && studio.sel_held) {
        studio.sel_held = 0;
        if (!studio.sel_used) studio_sel_tap = 1;
    }
    if (!btn_down(BTN_SELECT)) studio.sel_held = 0;
    if (studio.sel_held) {                      /* chords only while SELECT is down */
        if (studio.tab == STAB_PLAY) tab_play_shift();
        return;
    }
    if (!st_tab_needs_select()) {
        if (btn_pressed(BTN_L)) { st_set_tab(studio.tab - 1); return; }
        if (btn_pressed(BTN_R)) { st_set_tab(studio.tab + 1); return; }
    }
    switch (studio.tab) {
    case STAB_SONG: if (studio.card) st_card_update(); else tab_song_update(); break;
    case STAB_NOTES: tab_notes_update(); break;
    case STAB_PLAY: tab_play_update(); break;
    case STAB_ORDER: if (st_adv_on()) tab_order_adv_update(); else tab_order_update(); break;
    case STAB_LYRICS: tab_lyrics_update(); break;
    case STAB_CHOIR: tab_choir_update(); break;
    case STAB_STAGE: tab_stage_update(); break;
    default: tab_file_update(); break;
    }
    if (studio.tab != STAB_NOTES && studio.tab != STAB_PLAY && !studio.pop_n && !studio.picking && btn_pressed(BTN_B) &&
        !st_adv_eats_b() &&
        !(studio.tab == STAB_STAGE && stage_fullscreen()) && scene_top() == &SCENE_STUDIO)
        studio_try_leave();
}

/* S2-1 (docs/GBA.md "Speed wave 2"): a popup or the citizen picker fully popped over the tab, no message strip
 * coming or going: the dimmed tab is held (ui_modal_hold) and only the window repaints. The tab's own motion (the
 * choir's bounce, a playhead) stands still under it. Returns the window rect, 0 when nothing holds. */
static int modal_rect(int *x, int *y, int *w, int *h)
{
    *x = *y = *w = *h = 0;
    if ((studio.tab == STAB_STAGE && stage_fullscreen()) || studio.msg_t || (studio.pop_n && studio.picking)) return 0;
    if (studio.pop_n && studio.pop_t >= 12) { popup_rect(x, y, w, h); return 1; }
    if (studio.help && studio.pop_t >= 12) return st_help_rect(x, y, w, h);
    if (studio.picking && pk.t >= 12) { picker_rect(x, y, w, h); return 1; }
    return 0;
}

/* ST-EASY: the control card, dimmed over the tab like a popup (not again over a held frame) */
static void help_draw(void)
{
    if (!ST_HELD) plat_shade_rect(0, 0, plat_screen_w(), plat_screen_h(), 9);
    st_help_draw();
}

static void studio_draw(void)
{
    StRect r;
    int hx, hy, hw, hh, hold_ok = modal_rect(&hx, &hy, &hw, &hh);
#if !defined(DOOMO_PLATFORM_PS1)
    if (ui_modal_hold(&studio, hold_ok, hx, hy, hw, hh)) {
        st_held = 1;
        if (studio.pop_n) popup_draw();
        else if (studio.help) help_draw();
        else st_picker_draw();
        st_held = 0;
        ui_modal_hold_end();
        return;
    }
#endif
    if (studio.tab == STAB_STAGE && stage_fullscreen()) {
        stage_draw_full();
        draw_msg();
        if (studio.pop_n) popup_draw();
        return;
    }
    r = st_content();
    draw_backdrop(r);
    draw_tabs();
    switch (studio.tab) {
    case STAB_SONG: if (studio.card) st_card_draw(r); else tab_song_draw(r); break;
    case STAB_NOTES: tab_notes_draw(r); break;
    case STAB_PLAY: tab_play_draw(r); break;
    case STAB_ORDER: if (st_adv_on()) tab_order_adv_draw(r); else tab_order_draw(r); break;
    case STAB_LYRICS: tab_lyrics_draw(r); break;
    case STAB_CHOIR: tab_choir_draw(r); break;
    case STAB_STAGE: tab_stage_draw(r); break;
    default: tab_file_draw(r); break;
    }
    st_bar_draw();
    draw_msg();
    if (studio.pop_n) popup_draw();
    if (studio.help) help_draw();
    if (studio.picking) st_picker_draw();
    ui_modal_full(&studio, hold_ok);
}
