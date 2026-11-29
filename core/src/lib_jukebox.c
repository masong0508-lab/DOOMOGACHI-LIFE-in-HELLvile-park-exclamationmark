/* lib_jukebox.c - SCENE_LIB_JUKEBOX: Jukebox & Sound Test (owner: library).
 *
 * Unlocked by MODE_JUKEBOX (unlocks_library.c). The SONGS shelf plays any
 * SONG_* on a spinning record with a four-channel level meter fed by the
 * real sequencer (audio_channel_state) and a Boreagotchi dancing to the
 * beat; the SOUND FX shelf plays every SFX_* and draws its waveform from
 * the PCM. In Story Mode a song has to be heard first (its jukebox unlock
 * from unlocks_story.c); in free play every song is on the shelf. The
 * music that was playing comes back when you leave.
 */
#include "lib_int.h"
#include "doomo/song_ext.h"

#define J (lib_w.juke)
enum { TAB_SONGS, TAB_SFX, N_TABS };
static const char *const tab_names[N_TABS] = { "Songs", "Sound FX" };

static const char *const song_notes[] = {
    "",
    "The theme! Hum it and a Boreagotchi hatches somewhere.",
    "Sunshine, sprinkles and a bassline that skips.",
    "Fireflies, porch lights and sleepy bunnies.",
    "Make a friend! Or forty. The tune won't judge.",
    "Mintworth's till goes ka-ching right on the beat.",
    "Father Fuzz wrote it. The choir is plushies. Union rates unclear.",
    "Beep. Boop. Beep. Feed me. Beep.",
    "Saxophone, fog and somebody's bad decisions.",
    "Ominous chanting, but make it catchy.",
    "Clang! Hiss! Rivet sings along, badly.",
    "The day the music turned metal. Your pet filed a complaint.",
    "Shotgun shells for a drum kit.",
    "Three phases. Three key changes. Zero chill.",
    "Ta-daa! Short, sweet and a little smug.",
    "For goodbyes. Have a tissue. Have two.",
    "Everybody, both sides of the Wall, dancing at last.",
    "A thousand citizens, one very long parade.",
    "Too smooth. Too lilac. Needs salt.",
    "The Wall hums this at night. Please stop listening closely.",
};

static int song_ok(int s)
{
    if (s <= SONG_NONE || s >= SONG_COUNT) return 0;
    if (lib_b.demo || doomo_town.mode != TOWN_STORY) return 1;
    return unlock_ok(UL_CAT_GALLERY, GAL_JUKEBOX, s);
}

int lib_jukebox_pct(void)
{
    int s, n = 0, have = 0;
    if (!library_wing_open(LIB_WING_JUKEBOX)) return 0;
    for (s = SONG_NONE + 1; s < SONG_COUNT; s++) {
        n++;
        if (doomo_town.mode != TOWN_STORY || unlock_ok(UL_CAT_GALLERY, GAL_JUKEBOX, s)) have++;
    }
    lib_have = (int16_t)have;
    lib_total = (int16_t)n;
    return lib_pct(have, n);
}

static int sfx_tab(void) { return lib_b.tab == TAB_SFX; }

/* Only an Advanced favorite needs this extra part of the scene arena.
 * The player holds a pointer to the decoded page until playback stops. */
typedef struct JukeboxScratch {
    LibWingData wing;
    SongExt arrangement;
} JukeboxScratch;
DOOMO_STATIC_ASSERT(sizeof(JukeboxScratch) <= DOOMO_SCENE_SCRATCH, jukebox_arrangement_fits);

static const SongExt *load_arrangement(int slot)
{
    JukeboxScratch *scratch;
    if (!songx_book_has(slot)) return NULL;
    scratch = scene_scratch(LIB_SCRATCH_TAG, sizeof(JukeboxScratch));
    if (!songx_book_get(slot, &doomo_song_book[slot], &scratch->arrangement)) return NULL;
    return &scratch->arrangement;
}

static int is_favorite(int slot)
{
    return (doomo_song_book[slot].flags & (SONGF_VALID | SONGF_FAVORITE)) == (SONGF_VALID | SONGF_FAVORITE);
}

static int favorite_count(void)
{
    int i, n = 0;
    for (i = 0; i < SONG_BOOK_SIZE; i++)
        if (is_favorite(i)) n++;
    return n;
}

static int favorite_slot(int n)
{
    int i;
    for (i = 0; i < SONG_BOOK_SIZE; i++)
        if (is_favorite(i) && n-- == 0) return i;
    return -1;
}

/* Built-in entries are their SONG_* id; Studio favorites are 0x80 | slot. */
static int entry(int i)
{
    if (sfx_tab() || i < SONG_COUNT - 1) return i + 1;
    return 0x80 | favorite_slot(i - (SONG_COUNT - 1));
}
static int custom_entry(int e) { return (e & 0x80) != 0; }
static int custom_slot(int e) { return e & 0x7F; }

static void rebuild(void)
{
    lib_b.count = (int16_t)(sfx_tab() ? SFX_COUNT - 1 : SONG_COUNT - 1 + favorite_count());
    lib_clamp();
}

static int bits_count(uint32_t v)
{
    int n = 0;
    while (v) { n += (int)(v & 1); v >>= 1; }
    return n;
}

/* Waveform columns (min / max) of the selected sound. */
static void build_wave(int sfx)
{
    uint32_t len = 0, rate = 0, i;
    const int8_t *pcm;
    int c;
    if (J.wave_for == sfx) return;
    J.wave_for = (int16_t)sfx;
    memset(J.lo, 0, sizeof(J.lo));
    memset(J.hi, 0, sizeof(J.hi));
    pcm = audio_sfx_pcm(sfx, &len, &rate);
    if (!pcm || len == 0) return;
    for (c = 0; c < LIB_WAVE_COLS; c++) {
        uint32_t a = len * (uint32_t)c / LIB_WAVE_COLS, b = len * (uint32_t)(c + 1) / LIB_WAVE_COLS;
        int lo = 0, hi = 0;
        if (b <= a) b = a + 1;
        for (i = a; i < b && i < len; i += 2) {          /* every other sample */
            if (pcm[i] < lo) lo = pcm[i];
            if (pcm[i] > hi) hi = pcm[i];
        }
        J.lo[c] = (int8_t)lo;
        J.hi[c] = (int8_t)hi;
    }
}

/* ---- scene ------------------------------------------------------------------ */
static uint8_t juke_pct;

static void juke_enter(int arg)
{
    int i;
    lib_wing_enter(LIB_WING_JUKEBOX, arg);
    if (lib_b.tab >= N_TABS) lib_b.tab = 0;
    J.prev_song = (uint8_t)audio_music_current();
    J.playing = 0;
    J.wave_for = -1;
    juke_pct = (uint8_t)lib_jukebox_pct();
    /* Browsing another page during playback must leave the sounding arrangement intact. */
    for (i = 0; i < SONG_BOOK_SIZE; i++) {
        const DoomoSong *s = &doomo_song_book[i];
        if (is_favorite(i)) {
            const SongExt *x = load_arrangement(i);
            J.favorite_ticks[i] = x ? songx_ticks(s, x) : song_length_ticks(s);
        }
    }
    rebuild();
    /* start on the song that is playing */
    if (!sfx_tab() && J.prev_song > SONG_NONE && J.prev_song < SONG_COUNT) {
        lib_b.sel = (int16_t)(J.prev_song - 1);
        lib_clamp();
    }
}

static void juke_leave(void)
{
    if (song_playing()) song_stop();
    if (scene_scratch_mine(LIB_SCRATCH_TAG)) {
        audio_music(J.prev_song);
    }
}

static void play_selected(void)
{
    int e = entry(lib_b.sel);
    if (sfx_tab()) {
        audio_sfx(e);
        J.last_sfx = (uint8_t)e;
        J.play_t = 0;
        J.sfx_played[e >> 5] |= 1u << (e & 31);
        return;
    }
    if (!custom_entry(e) && !song_ok(e)) { audio_sfx(SFX_ERROR); return; }
    if (J.playing == e) {                  /* press again: stop */
        if (custom_entry(e)) song_stop(); else audio_music(SONG_NONE);
        J.playing = 0;
        return;
    }
    if (song_playing()) song_stop();
    if (custom_entry(e)) {
        int slot = custom_slot(e);
        audio_music(SONG_NONE);
        if (slot < 0 || slot >= SONG_BOOK_SIZE || !(doomo_song_book[slot].flags & SONGF_VALID)) return;
        song_mixer_set(0, -1);
        song_play_ext(&doomo_song_book[slot], load_arrangement(slot), -1);
    } else audio_music(e);
    J.playing = (uint8_t)e;
    J.play_t = 0;
    if (!custom_entry(e)) J.played |= 1u << e;
    if (bits_count(J.played) >= 10) unlock_grant(LIB_UL_DJ);
}

static void juke_update(void)
{
    if (lib_w_lost(1)) return;
    if (J.play_t < 60000) J.play_t++;
    J.spin = (uint8_t)(J.spin + (J.playing ? 1 : 0));
    if (J.playing && custom_entry(J.playing)) {
        song_tick();
        if (!song_playing()) J.playing = 0;
    }
    switch (lib_nav(N_TABS, 0)) {
    case LIBE_TAB: rebuild(); break;
    case LIBE_OPEN:
        /* A plays instead of opening a page */
        lib_b.detail = 0;
        play_selected();
        break;
    case LIBE_FILTER:          /* SELECT: stop the music */
        if (song_playing()) song_stop();
        audio_music(SONG_NONE);
        J.playing = 0;
        break;
    case LIBE_BACK: lib_wing_leave(); break;
    default: break;
    }
}

/* ---- drawing -------------------------------------------------------------------- */
static void row(int i, int x, int y, int w, int sel)
{
    const UiStyle *st = ui_style(WIN_DARK);
    int e = entry(i);
    char buf[48];
    (void)sel;
    if (sfx_tab()) {
        int heard = (J.sfx_played[e >> 5] >> (e & 31)) & 1;
        doomo_snprintf(buf, sizeof(buf), "SE-%02d", e);
        ui_text(x, y + 2, buf, st->text_dim);
        ui_text(x + 36, y + 2, lib_fit(audio_sfx_name(e), w - 44, buf, sizeof(buf)), st->text);
        if (heard) plat_text(x + w - 6, y + 2, STR_ICON_CHECK, PAL_PAINT(PAINT_LIME, 1));
        return;
    }
    if (custom_entry(e)) {
        int slot = custom_slot(e);
        const DoomoSong *s = slot >= 0 && slot < SONG_BOOK_SIZE ? &doomo_song_book[slot] : NULL;
        doomo_snprintf(buf, sizeof(buf), "ST-%d", slot + 1);
        ui_text(x, y + 2, buf, J.playing == e ? PAL_UI_GOLD : st->text_dim);
        ui_text(x + 28, y + 2, lib_fit(s && s->title[0] ? s->title : "Studio favorite", w - 38, buf, sizeof(buf)), st->text);
        if (J.playing == e) plat_text(x + w - 6, y + 2, STR_ICON_NOTE, PAL_UI_GOLD);
        return;
    }
    if (!song_ok(e)) {
        doomo_snprintf(buf, sizeof(buf), "%02d", e);
        ui_text(x, y + 2, buf, st->text_dim);
        ui_text(x + 16, y + 2, "? ? ? ? ?", st->text_dim);
        lib_padlock(x + w - 8, y + 2, st->text_dim);
        return;
    }
    doomo_snprintf(buf, sizeof(buf), "%02d", e);
    ui_text(x, y + 2, buf, J.playing == e ? PAL_UI_GOLD : st->text_dim);
    ui_text(x + 16, y + 2, lib_fit(audio_song_name(e), w - 26, buf, sizeof(buf)), st->text);
    if (J.playing == e)
        plat_text(x + w - 6, y + 2 - ((lib_b.t / 8) & 1), STR_ICON_NOTE, PAL_UI_GOLD);
}

static void record_disc(int cx, int cy, int r, uint8_t label)
{
    int k;
    ui_fill_circle(cx + 1, cy + 2, r, PAL_RAMP(RAMP_STONE, 0));
    ui_fill_circle(cx, cy, r, PAL_GRAY_D);
    ui_fill_circle(cx, cy, r - 1, PAL_BLACK);
    for (k = r - 4; k > r / 2; k -= 3) {
        ui_fill_circle(cx, cy, k, PAL_RAMP(RAMP_STONE, 1));
        ui_fill_circle(cx, cy, k - 1, PAL_BLACK);
    }
    ui_fill_circle(cx, cy, r / 2 - 2, ui_darker(label));
    ui_fill_circle(cx, cy, r / 2 - 3, label);
    ui_fill_circle(cx, cy, 2, PAL_WHITE);
}

static void record(int cx, int cy, int r, int song, int playing)
{
    uint8_t label = PAL_PAINT((song * 7 + 4) % PAL_PAINT_COUNT, 1);
    int a = J.spin * 6;
#if defined(DOOMO_PLATFORM_GBA)
    /* Keep the fixed groove and label artwork in the shared image pool.
     * The glint and arm still animate over the same pixel positions. */
    int w = 2 * r + 4, h = 2 * r + 4, fresh;
    const DoomoImage *disc = portrait_pool_big(0x4A554B00u | label, w, h, &fresh);
    if (disc) {
        if (fresh) {
            uint8_t *pixels = (uint8_t *)disc->pix;
            memset(pixels, 0, (size_t)w * h);
            ui_raster_target(pixels, cx - r, cy - r, w, h);
            record_disc(cx, cy, r, label);
            ui_raster_target_off();
        }
        plat_image(cx - r, cy - r, disc, 1, 0, 0);
    } else
#endif
        record_disc(cx, cy, r, label);
    /* a glint sweeping round as it spins */
    {
        int gx = ui_wave(a, 256, r - 4), gy = ui_wave(a + 64, 256, r - 4);
        plat_rect(cx + gx, cy + gy, 2, 2, PAL_GRAY);
        plat_rect(cx + gx / 2, cy + gy / 2, 1, 1, PAL_GRAY_D);
        gx = ui_wave(a, 256, r / 2 - 5);
        gy = ui_wave(a + 64, 256, r / 2 - 5);
        plat_rect(cx + gx, cy + gy, 2, 2, PAL_WHITE);
    }
    /* the tonearm */
    {
        int px = cx + r + 4, py = cy - r + 2;
        int nx = playing ? cx + r / 2 + 2 : cx + r + 2, ny = playing ? cy + 2 : cy - r / 2 + 6;
        ui_fill_circle(px, py, 4, PAL_RAMP(RAMP_STEEL, 3));
        ui_fill_circle(px, py, 2, PAL_RAMP(RAMP_STEEL, 6));
        plat_line(px, py, nx, ny, PAL_RAMP(RAMP_STEEL, 6));
        plat_line(px + 1, py, nx + 1, ny, PAL_RAMP(RAMP_STEEL, 4));
        plat_rect(nx - 1, ny - 1, 4, 3, PAL_RAMP(RAMP_STEEL, 5));
    }
}

static void meters(int x, int y, int w, int h)
{
    int ch, bw = (w - 6) / 4;
    static const uint8_t cols[4] = { PAINT_BUBBLEGUM, PAINT_SKY, PAINT_LIME, PAINT_LEMON };
    for (ch = 0; ch < 4; ch++) {
        DoomoToneState ts;
        int bh, bx = x + ch * (bw + 2), seg;
        audio_channel_state(ch, &ts);
        bh = ts.freq ? (int)ts.vol * h / 15 : 0;
        ui_round_rect(bx, y, bw, h, 2, PAL_RAMP(RAMP_STONE, 1));
        for (seg = 0; seg < bh; seg += 3) {
            uint8_t c = seg > h * 3 / 4 ? PAL_PAINT(PAINT_CHERRY, 1) : PAL_PAINT(cols[ch], 1);
            plat_rect(bx + 1, y + h - 2 - seg, bw - 2, 2, c);
        }
    }
}

static void song_panel(int x, int y, int w, int h)
{
    const UiStyle *st = ui_style(WIN_DARK);
    int e = entry(lib_b.sel), big = lib_big(), r = big ? 34 : 24;
    int cx = x + r + 8, cy = y + r + 6, ok = custom_entry(e) || song_ok(e);
    const DoomoSong *custom = custom_entry(e) ? &doomo_song_book[custom_slot(e)] : NULL;
    char buf[48];
    record(cx, cy, r, ok ? (custom ? custom->genre + 1 : e) : 0, J.playing == e);
    /* the dancing Boreagotchi */
    {
        int beat = J.playing ? (int)(audio_music_ticks() / 8) : (int)(lib_b.t / 30);
        const DoomoImage *img = sprite_image(SPR_PET, beat & 3);
        int px = x + w - 30, hop = J.playing ? ((beat & 1) ? 4 : 0) : 0;
        if (img) {
            ui_fill_ellipse(px + img->w / 2, y + 2 * r - 2, 10, 2, PAL_RAMP(RAMP_STONE, 0));
            plat_image(px, y + 2 * r - 2 - img->h - hop, img, 1, (beat & 2) ? IMG_FLIPX : 0, 0);
        }
        if (J.playing) {
            int k;
            for (k = 0; k < 3; k++) {
                int t = (int)((J.play_t + k * 20) % 60);
                plat_text(px - 6 + k * 9 + ui_wave(t, 30, 2), y + 2 * r - 24 - t / 2, STR_ICON_NOTE,
                          PAL_PAINT((k * 9 + 7) % PAL_PAINT_COUNT, 2));
            }
        }
    }
    {
        int ty = y + 2 * r + 12;
        ui_text_shadow(x + 6, ty, ok ? lib_fit(custom ? custom->title : audio_song_name(e), w - 12, buf, sizeof(buf)) : "Locked song",
                       st->accent, PAL_BLACK);
        ty += 11;
        if (ok) {
            uint32_t len = custom ? J.favorite_ticks[custom_slot(e)] : audio_song_length(e);
            uint32_t at = J.playing == e ? (custom ? song_pos_ticks() : audio_music_ticks()) % (len ? len : 1) : 0;
            doomo_snprintf(buf, sizeof(buf), "%d:%02d / %d:%02d", (int)(at / 30 / 60), (int)(at / 30 % 60),
                           (int)(len / 30 / 60), (int)(len / 30 % 60));
            ui_text(x + 6, ty, buf, st->text_dim);
            ui_bar(x + 6, ty + 10, w - 12, 5, (int)at, (int)(len ? len : 1), PAL_PAINT(PAINT_LAVENDER, 1));
            ty += 19;
            if (ty + 2 * FONT_LINE < y + h - (big ? 34 : 4)) {
                if (custom) {
                    doomo_snprintf(buf, sizeof(buf), "Your Studio favorite - %s, %d bpm",
                                   doomo_music_names[custom->genre % MUSIC_COUNT], custom->bpm);
                    ui_text_wrap(x + 6, ty, w - 12, buf, st->text, 1);
                } else if (e < (int)DOOMO_COUNTOF(song_notes)) ui_text_wrap(x + 6, ty, w - 12, song_notes[e], st->text, 1);
            }
        } else {
            const DoomoUnlock *u = unlock_find(UL_CAT_GALLERY, GAL_JUKEBOX, e);
            ui_text_wrap(x + 6, ty, w - 12, u ? u->how : "Keep playing!", st->text_dim, 1);
        }
    }
    if (big) meters(x + 6, y + h - 30, w - 12, 24);
    else meters(x + 2 * r + 18, y + 6, 26, 2 * r - 12);
}

static void sfx_panel(int x, int y, int w, int h)
{
    const UiStyle *st = ui_style(WIN_DARK);
    int e = entry(lib_b.sel), c, wh = lib_big() ? 60 : 40, wy = y + 18, cols = LIB_WAVE_COLS;
    int cw = (w - 12) / cols, ox, flash = J.last_sfx == e && J.play_t < 30;
    uint32_t len = 0, rate = 0;
    char buf[48];
    if (cw < 1) cw = 1;
    ox = x + (w - cw * cols) / 2;
    if (lib_b.rest >= 2) build_wave(e);
    audio_sfx_pcm(e, &len, &rate);
    ui_text_shadow(x + 6, y + 5, lib_fit(audio_sfx_name(e), w - 12, buf, sizeof(buf)), st->accent, PAL_BLACK);
    ui_round_rect(x + 5, wy, w - 10, wh, 3, PAL_RAMP(RAMP_STONE, 0));
    plat_rect(x + 7, wy + wh / 2, w - 14, 1, PAL_RAMP(RAMP_STONE, 2));
    if (J.wave_for == e) {
        for (c = 0; c < cols; c++) {
            int lo = J.lo[c] * (wh / 2 - 2) / 128, hi = J.hi[c] * (wh / 2 - 2) / 128;
            int played = flash && c * 30 < (int)J.play_t * cols;
            uint8_t col = played ? PAL_UI_GOLD : PAL_PAINT(PAINT_LIME, 1);
            if (hi - lo < 1) hi = lo + 1;
            plat_rect(ox + c * cw, wy + wh / 2 - hi, cw, hi - lo, col);
        }
    }
    doomo_snprintf(buf, sizeof(buf), "%u ms  %u Hz", (unsigned)(rate ? len * 1000u / rate : 0), (unsigned)rate);
    ui_text(x + 6, wy + wh + 4, buf, st->text_dim);
    doomo_snprintf(buf, sizeof(buf), "Heard %d of %d", bits_count(J.sfx_played[0]) + bits_count(J.sfx_played[1]),
                   SFX_COUNT - 1);
    if (wy + wh + 4 + FONT_LINE * 2 < y + h) ui_text(x + 6, wy + wh + 4 + FONT_LINE, buf, st->text_dim);
    /* a little speaker that thumps while the sound plays */
    if (wy + wh + 4 + FONT_LINE * 2 + 40 < y + h) {
        int sx = x + w / 2, sy = y + h - 26, pump = flash ? ((J.play_t / 2) & 1) * 2 : 0, r = 10 + pump;
        ui_round_rect(sx - 18, sy - 18, 36, 38, 4, PAL_RAMP(RAMP_WOOD, 1));
        ui_round_rect(sx - 17, sy - 17, 34, 36, 3, PAL_RAMP(RAMP_WOOD, 3));
        ui_fill_circle(sx, sy + 4, r, PAL_GRAY_D);
        ui_fill_circle(sx, sy + 4, r - 3, PAL_BLACK);
        ui_fill_circle(sx, sy + 4, 3, PAL_GRAY);
        ui_fill_circle(sx, sy - 11, 3, PAL_GRAY_D);
        if (flash) {
            plat_text(sx + 22, sy - 6 - (J.play_t & 3), STR_ICON_NOTE, PAL_UI_GOLD);
            plat_text(sx - 28, sy - 2 - ((J.play_t + 2) & 3), STR_ICON_NOTE, PAL_PAINT(PAINT_LIME, 2));
        }
    }
    if (flash) {
        int k;
        for (k = 0; k < 3; k++)
            ui_sparkle(x + 12 + k * (w - 24) / 2, wy - 2 + (k & 1) * (wh + 2), (int)(J.play_t + k * 5) & 15, PAL_UI_GOLD);
    }
}

static void juke_draw(void)
{
    int sw = lib_sw(), sh = lib_sh(), y, lw;
    if (lib_w_lost(0)) return;
    lib_chrome(LIB_WING_JUKEBOX, juke_pct);
    if (plat_draw_skipped()) return;
    y = 18;
    y += lib_tab_pill(sw / 2, y, tab_names[lib_b.tab], lib_b.count, lib_b.tab, N_TABS, WIN_DARK);
    {
        char b[24];
        doomo_snprintf(b, sizeof(b), STR_ICON_NOTE " %d played", bits_count(J.played));
        ui_text_outline(6, 5, b, PAL_WHITE, PAL_RAMP(RAMP_VAPE, 1));
    }
    lw = lib_big() ? 150 : 112;
    lib_list(4, y + 1, lw, sh - y - 16, 12, WIN_DARK, row);
    ui_window(lw + 8, y + 1, sw - lw - 12, sh - y - 16, WIN_DARK);
    if (lib_b.count > 0) {
        if (sfx_tab()) sfx_panel(lw + 8, y + 1, sw - lw - 12, sh - y - 16);
        else song_panel(lw + 8, y + 1, sw - lw - 12, sh - y - 16);
    }
    lib_hint(STR_ICON_A " Play  L/R Shelf  SEL Stop  " STR_ICON_B " Back", WIN_DARK);
}

const DoomoScene SCENE_LIB_JUKEBOX = { "LIB_JUKEBOX", juke_enter, juke_leave, juke_update, juke_draw, 0 };
