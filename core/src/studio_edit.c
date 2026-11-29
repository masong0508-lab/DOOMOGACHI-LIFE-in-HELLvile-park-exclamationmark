/* studio_edit.c - the Music Studio's SONG, NOTES and ORDER tabs (owner:
 * studio).
 *
 * NOTES is a 4-track x 32-step tracker for the current pattern:
 *   D-pad      move (steps scroll)            L / R    pattern A..D
 *   A          place the last note (or pick up the note under the cursor)
 *   hold A +   UP / DOWN  one scale step (drums: next / previous drum)
 *              B + UP / DOWN  one half step (the black keys, off the scale; Free notes: always)
 *              L / R      an octave down / up
 *   B          erase a note; on a rest after a note: a tie (hold)
 *   START      play / stop the pattern from the cursor
 *   SELECT     tools: copy / paste pattern or track, clear, nudge
 * Every new note is snapped to the song's key and scale, previewed on its
 * channel and lights up the mini keyboard.
 */
#include "studio_int.h"
#include "doomo/plat_ext.h"

#define KEY(tab, row) ((tab) * 256 + (row))

/* ====================================================================== */
/* hints                                                                    */
/* C3: the prompt bar of each tab (ui.h ui_prompts: the pad's own button names, "SEL+B Undo" on a GBA,
 * "Triangle Undo" on a PS1). C15: on the SONG tab the left / right verb says what the selected row is. */
static const char *const song_row_verb[] = {
    "Rename", "Style", "Speed (bpm)", "Key (pitch)", "Mood (scale)", "Swing feel", "Once / loop",
    "Instrument", "Loudness", "Instrument", "Loudness", "Instrument", "Loudness", "Drum kit", "Loudness"
};

int tab_prompts(int tab, UiPrompt *p)
{
    int n = 0;
#define PR(b, pr, v) do { p[n].btn = (uint16_t)(b); p[n].prio = (uint8_t)(pr); p[n].verb = (v); n++; } while (0)
    switch (tab) {
    case STAB_SONG:
        if (studio.card) return st_card_prompts(p);              /* ST-EASY: "Start a song" */
        if (studio.srow == 0) PR(BTN_A, 0, "Rename");
        else PR(BTN_LEFT | BTN_RIGHT, 0, song_row_verb[studio.srow % DOOMO_COUNTOF(song_row_verb)]);
        PR(BTN_START, 1, st_play_verb());
        PR(BTN_SELECT, 3, "Tools");
        PR(BTN_B, 2, "Exit");
        break;
    case STAB_NOTES:
        if (studio.sub) return st_sub_prompts(p);
        if (studio.a_edit) { PR(BTN_UP | BTN_DOWN, 0, "Pitch"); PR(BTN_L | BTN_R, 1, "Octave"); PR(BTN_B, 2, "Half step"); break; }
        PR(BTN_A, 0, "Note");
        PR(BTN_START, 1, st_play_verb());
        PR(BTN_SELECT, 2, "Tools");                  /* ST-TOOLS: range tools + helpers live here */
        PR(BTN_B, 3, "Erase / tie");
        PR(BTN_L | BTN_R, 4, "Pattern");
        PR(BTN_Y, 5, "Undo");
        PR(BTN_X, 6, "Redo");
        break;
    case STAB_PLAY:
        n = play_prompts(p);
        break;
    case STAB_ORDER:
        if (st_adv_on()) return st_adv_prompts(p);              /* ST-ADV: the arrangement */
        PR(BTN_LEFT | BTN_RIGHT, 1, "Pattern");
        PR(BTN_A, 0, "Insert");
        PR(BTN_START, 2, st_play_verb());
        PR(BTN_SELECT, 3, "Tools");
        PR(BTN_B, 4, "Exit");
        break;
    case STAB_LYRICS:
        PR(BTN_A, 0, "Write");
        PR(BTN_LEFT | BTN_RIGHT, 1, "Who sings");
        PR(BTN_START, 2, st_play_verb());
        PR(BTN_SELECT, 3, "Tools");
        break;
    case STAB_CHOIR:
        PR(BTN_A, 0, "Pick");
        PR(BTN_SELECT, 1, LCTX("choir", "Tools"));
        PR(BTN_START, 2, st_play_verb());
        PR(BTN_B, 3, "Back");
        break;
    case STAB_STAGE:
        if (stage_fullscreen()) { PR(BTN_B, 0, "Stop the show"); break; }
        PR(BTN_A, 0, "Perform!");
        PR(BTN_START, 3, st_play_verb());
        PR(BTN_SELECT, 2, "Concert Hall");
        PR(BTN_B, 1, "Back");
        break;
    default:
        PR(BTN_A, 0, "Choose");
        PR(BTN_START, 2, st_play_verb());
        PR(BTN_L | BTN_R, 2, "Tabs");
        PR(BTN_Y, 3, "Undo");
        PR(BTN_B, 1, "Back");
        break;
    }
#undef PR
    return n;
}

/* ====================================================================== */
/* SONG                                                                     */
enum { SR_TITLE, SR_GENRE, SR_TEMPO, SR_KEY, SR_SCALE, SR_SWING, SR_LOOP,
       SR_WAVE0, SR_VOL0, SR_WAVE1, SR_VOL1, SR_WAVE2, SR_VOL2, SR_KIT, SR_VOL3,
       SR_COUNT };
static const char *const track_names[SONG_TRACKS] = { "Lead", "Harmony", "Bass", "Drums" };

static void title_done(int ok)
{
    if (!ok) return;
    studio_clean_text(studio.edit, SONG_TITLE_LEN);
    ed_touch(SS->title, SONG_TITLE_LEN);
    memset(SS->title, 0, SONG_TITLE_LEN);
    memcpy(SS->title, studio.edit, strlen(studio.edit) < SONG_TITLE_LEN ? strlen(studio.edit)
                                                                       : SONG_TITLE_LEN - 1);
    if (!SS->title[0]) memcpy(SS->title, "Untitled", 9);
    ed_commit();
    audio_sfx(SFX_HAPPY);
}

static int next_wave(int w, int d, int drums)
{
    int k;
    for (k = 0; k < SONG_WAVES; k++) {
        w = (w + d + SONG_WAVES) % SONG_WAVES;
        if (drums ? studio_kit_ok(w) : studio_wave_ok(w)) return w;
    }
    return w;
}

static void song_value(int row, int d)
{
    DoomoSong *s = SS;
    int t;
    switch (row) {
    case SR_GENRE:
        ed_touch_key(KEY(0, row), &s->genre, 1);
        s->genre = (uint8_t)((s->genre + d + MUSIC_COUNT) % MUSIC_COUNT);
        break;
    case SR_TEMPO:
        ed_touch_key(KEY(0, row), &s->bpm, 1);
        s->bpm = (uint8_t)DOOMO_CLAMP(s->bpm + d * (btn_held_ticks(BTN_LEFT | BTN_RIGHT) > 30 ? 5 : 1),
                                      60, 220);
        break;
    case SR_KEY: {
        /* the notes move with the key */
        int p, k, i, step = d > 0 ? 1 : -1;
        ed_touch(&s->key, 1);
        ed_touch(s->notes, (int)sizeof(s->notes));
        s->key = (uint8_t)((s->key + 12 + step) % 12);
        for (p = 0; p < SONG_PATTERNS; p++)
            for (k = 0; k < 3; k++)
                for (i = 0; i < SONG_STEPS; i++)
                    if (s->notes[p][k][i] >= 2)
                        s->notes[p][k][i] = (uint8_t)DOOMO_CLAMP(s->notes[p][k][i] + step, 2, 127);
        ed_commit();
        return; }
    case SR_SCALE:
        ed_touch_key(KEY(0, row), &s->scale, 1);
        s->scale = (uint8_t)((s->scale + d + SONG_SCALE_COUNT) % SONG_SCALE_COUNT);
        break;
    case SR_SWING:
        ed_touch_key(KEY(0, row), &s->swing, 1);
        s->swing = (uint8_t)DOOMO_CLAMP(s->swing + d, 0, 8);
        break;
    case SR_LOOP:
        ed_touch(&s->flags, 1);
        s->flags ^= SONGF_LOOP;
        break;
    case SR_WAVE0: case SR_WAVE1: case SR_WAVE2: case SR_KIT:
        t = (row - SR_WAVE0) / 2;
        ed_touch_key(KEY(0, row), &s->wave[t], 1);
        s->wave[t] = (uint8_t)next_wave(s->wave[t], d, t == 3);
        song_preview(s, t, t == 3 ? SONG_DRUM_SNARE : studio.last[t]);
        break;
    case SR_VOL0: case SR_VOL1: case SR_VOL2: case SR_VOL3:
        t = (row - SR_VOL0) / 2;
        ed_touch_key(KEY(0, row), &s->vol[t], 1);
        s->vol[t] = (uint8_t)DOOMO_CLAMP(s->vol[t] + d, 0, 15);
        song_preview(s, t, t == 3 ? SONG_DRUM_KICK : studio.last[t]);
        break;
    default:
        return;
    }
    ed_commit_key(KEY(0, row));
    audio_sfx(SFX_CURSOR);
}

/* ====================================================================== */
/* ST-TOOLS: the shared plumbing of the range tools and the helper tools (the work itself is in studio_tools.c)    */
/* Run an edit that changes only the bytes [reg, reg + len) (at most one pattern) as ONE undo step. It is tried
 * first: when it changes nothing there is no undo step and 0 comes back, so the caller says so instead of
 * pretending. */
int st_tool_apply(void *reg, int len, ToolFn fn, const int *a)
{
    uint8_t keep[SONG_TRACKS * SONG_STEPS];
    int n;
    if (len > (int)sizeof(keep)) return 0;
    memcpy(keep, reg, (size_t)len);
    n = fn(SS, a);
    if (!n) return 0;
    memcpy(reg, keep, (size_t)len);
    ed_touch(reg, len);
    fn(SS, a);
    ed_commit();
    return n;
}

void st_tool_done(int n, const char *ok)
{
    if (n) { st_msg("%s", ok); audio_sfx(SFX_SPARKLE); }
    else { st_msg("Nothing to change there"); audio_sfx(SFX_ERROR); }
}

static int op_balance(DoomoSong *s, const int *a) { (void)a; return tl_mix_balance(s); }

static void tool_balance(void)
{
    int flags = tl_mix_flags(SS), n = st_tool_apply(SS->vol, SONG_TRACKS, op_balance, NULL);
    if (!n) { st_msg("The mix is already balanced"); audio_sfx(SFX_CURSOR); return; }
    st_msg(flags ? "Balanced: the lead is heard" : "Mix balanced by role");
    audio_sfx(SFX_SPARKLE);
}


/* CHOIR "auto-harmony": the harmony line under the lead of every pattern the song plays (kind 0 third, 1 fifth).
 * One undo step; returns the cells changed (0 = nothing to do or no lead anywhere: no step made). */
int st_harmonize_song(int kind)
{
    DoomoSong *s = SS;
    uint8_t keep[SONG_PATTERNS][SONG_STEPS], used = 0;
    int i, p, n = 0;
    for (i = 0; i < s->order_len; i++) used |= (uint8_t)(1u << (s->order[i] & 3));
    for (p = 0; p < SONG_PATTERNS; p++) memcpy(keep[p], s->notes[p][1], SONG_STEPS);
    for (p = 0; p < SONG_PATTERNS; p++) if (used & (1u << p)) n += tl_harmonize(s, p, kind);
    if (!n) return 0;
    for (p = 0; p < SONG_PATTERNS; p++) memcpy(s->notes[p][1], keep[p], SONG_STEPS);
    for (p = 0; p < SONG_PATTERNS; p++) if (used & (1u << p)) ed_touch(s->notes[p][1], SONG_STEPS);
    for (p = 0; p < SONG_PATTERNS; p++) if (used & (1u << p)) tl_harmonize(s, p, kind);
    ed_commit();
    return n;
}

static void song_tools(int c)
{
    DoomoSong *s = SS;
    switch (c) {
    case 0: {                                   /* re-compose, keep the words */
        uint32_t seed = doomo_hash32(studio.t + s->seed * 7u + 1u);
        ed_touch(s, (int)sizeof(*s));
        studio_compose(s, s->genre, seed);
        ed_commit();
        st_msg("Fresh tune in %s!", doomo_music_names[s->genre]);
        break; }
    case 1: case 2: {                           /* transpose */
        int d = c == 1 ? 1 : -1;
        song_value(SR_KEY, d);
        st_msg("Key of %s", doomo_song_key_names[s->key]);
        break; }
    case 3: {                                   /* snap every note to the scale */
        int p, t, i, n = 0;
        ed_touch(s->notes, (int)sizeof(s->notes));
        for (p = 0; p < SONG_PATTERNS; p++)
            for (t = 0; t < 3; t++)
                for (i = 0; i < SONG_STEPS; i++)
                    if (s->notes[p][t][i] >= 2) {
                        int v = song_scale_snap(s, s->notes[p][t][i]);
                        n += v != s->notes[p][t][i];
                        s->notes[p][t][i] = (uint8_t)v;
                    }
        ed_commit();
        st_msg("%d notes snapped to %s", n, doomo_song_scale_names[s->scale]);
        break; }
    case 4: tool_balance(); break;              /* ST-TOOLS: the mix helper */
    default: break;
    }
}

void tab_song_update(void)
{
    int vis = (st_content().h - 10) / 12;
    if (btn_repeat(BTN_UP)) { studio.srow = (uint8_t)((studio.srow + SR_COUNT - 1) % SR_COUNT); audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { studio.srow = (uint8_t)((studio.srow + 1) % SR_COUNT); audio_sfx(SFX_CURSOR); }
    if (studio.srow < studio.stop) studio.stop = studio.srow;
    if (studio.srow >= studio.stop + vis) studio.stop = (uint8_t)(studio.srow - vis + 1);
    if (btn_repeat(BTN_LEFT)) song_value(studio.srow, -1);
    if (btn_repeat(BTN_RIGHT)) song_value(studio.srow, 1);
    if (btn_pressed(BTN_A)) {
        if (studio.srow == SR_TITLE) {
            memcpy(studio.edit, SS->title, SONG_TITLE_LEN);
            studio.edit[SONG_TITLE_LEN - 1] = 0;
            ui_text_entry("Song title", studio.edit, SONG_TITLE_LEN, title_done);
        } else {
            song_value(studio.srow, 1);
        }
    }
    if (studio_sel_tap) {
        static const char *const items[5] = { "Re-compose music", "Key up", "Key down",
                                              "Snap notes to scale", "Balance the mix" };
        static const char *const help[5] = { "Compose the music again.", "Raise the whole song a note.",
                                             "Lower the whole song a note.", "Pull every note into the scale.",
                                             "Set each level by its job." };
        st_popup("Song tools", items, 5, 0, song_tools);
        st_popup_help(help);
    }
}

static void song_row_value(int row, char *buf, int cap)
{
    const DoomoSong *s = SS;
    int t;
    switch (row) {
    case SR_TITLE: doomo_snprintf(buf, cap, "%s", s->title); break;
    case SR_GENRE: doomo_snprintf(buf, cap, "%s", doomo_music_names[s->genre % MUSIC_COUNT]); break;
    case SR_TEMPO: doomo_snprintf(buf, cap, "%d bpm", s->bpm); break;
    case SR_KEY: doomo_snprintf(buf, cap, "%s", doomo_song_key_names[s->key % 12]); break;
    case SR_SCALE: doomo_snprintf(buf, cap, "%s", doomo_song_scale_names[s->scale % SONG_SCALE_COUNT]); break;
    case SR_SWING: doomo_snprintf(buf, cap, s->swing ? "%d" : "Straight", s->swing); break;
    case SR_LOOP: doomo_snprintf(buf, cap, "%s", (s->flags & SONGF_LOOP) ? "Loop" : "Once"); break;
    case SR_WAVE0: case SR_WAVE1: case SR_WAVE2: {
        const char *name;
        t = (row - SR_WAVE0) / 2;
        name = plat_tone_name(s->wave[t] % SONG_WAVES);
        if (!name) name = doomo_song_wave_names[s->wave[t] % SONG_WAVES];
        doomo_snprintf(buf, cap, "%s", name);
        break;
    }
    case SR_KIT: doomo_snprintf(buf, cap, "%s", doomo_song_kit_names[s->wave[3] % SONG_KIT_COUNT]); break;
    default:
        t = (row - SR_VOL0) / 2;
        doomo_snprintf(buf, cap, "%d", s->vol[t]);
        break;
    }
}

static void song_row_label(int row, char *buf, int cap)
{
    static const char *const fixed[SR_WAVE0] = { "Title", "Genre", "Tempo", "Key", "Scale",
                                                 "Swing", "Repeat" };
    if (row < SR_WAVE0) { doomo_snprintf(buf, cap, "%s", fixed[row]); return; }
    if (row == SR_KIT) { doomo_snprintf(buf, cap, "Drum kit"); return; }
    doomo_snprintf(buf, cap, "%s %s", track_names[(row - SR_WAVE0) / 2],
                   ((row - SR_WAVE0) & 1) ? "vol" : "sound");
}

/* a spinning record with the title on its label */
/* the record's still part: the shadow, the grooves and the label (a[0] = radius, a[1] = the genre's pattern). On the GBA
 * it is painted once into the studio's bake pool and drawn with one plat_image (7 circles, ~70 rect calls, 5.5 ms:
 * STUDIO-30); the shine that sweeps round is drawn live over it. */
static void record_rects(int ox, int oy, const int *a)
{
    int r = a[0], g = a[1], cx = ox + r + 3, cy = oy + r + 3;      /* (ox, oy): the top-left, so the bake paints on-screen */
    ui_fill_circle(cx + 2, cy + 3, r, PAL_PAINT(PAINT_GRAPE, 0));
    ui_fill_circle(cx, cy, r, PAL_PAINT(PAINT_JET, 1));
    ui_fill_circle(cx, cy, r - 3, PAL_PAINT(PAINT_CHARCOAL, 0));
    ui_fill_circle(cx, cy, r - 5, PAL_PAINT(PAINT_JET, 1));
    ui_fill_circle(cx, cy, r / 2 - 1, st_pattern_color(g, 1));
    ui_fill_circle(cx, cy, r / 2 - 3, st_pattern_color(g, 2));
    ui_fill_circle(cx, cy, 1, PAL_PAINT(PAINT_JET, 1));
}

static void draw_record(int cx, int cy, int r, int t, int playing)
{
    int a = playing ? t * 3 : t / 2, g[2];
    g[0] = r; g[1] = SS->genre & 3;
#if ST_BAKE
    if (!st_bake(0x40u | (uint32_t)r << 8, (uint32_t)g[1], cx - r - 3, cy - r - 3, record_rects, g, 4200))
#endif
        record_rects(cx - r - 3, cy - r - 3, g);
    /* the shine sweeps around */
    {
        int dx = ui_wave(a, 120, r - 3), dy = ui_wave(a + 30, 120, r - 3);
        plat_rect(cx + dx, cy + dy, 2, 1, PAL_GRAY_L);
        plat_rect(cx - dx / 2, cy - dy / 2, 1, 1, PAL_GRAY);
    }
}

void tab_song_draw(StRect r)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    int wide = st_wide(), lw = wide ? 182 : 146, vis = (r.h - 10) / 12, i;
    int cx = r.x + lw + 4, cw = r.w - lw - 4;
    char lab[24], val[24];
    st_panel(r.x, r.y, lw, r.h, WIN_CREAM);
    for (i = 0; i < vis && studio.stop + i < SR_COUNT; i++) {
        int row = studio.stop + i, y = r.y + 5 + i * 12, sel = row == studio.srow;
        song_row_label(row, lab, sizeof(lab));
        song_row_value(row, val, sizeof(val));
        if (row >= SR_WAVE0) {
            int t = (row - SR_WAVE0) / 2;
            plat_rect(r.x + 4, y + 1, 2, 8, st_track_color(t, 1));
        }
        if (row == SR_TITLE) {
            /* the title is typed, not cycled: no arrows */
            if (sel) {
                ui_round_rect(r.x + 7, y - 2, lw - 12, 12, 4, st->accent);
                ui_cursor(r.x + 1, y);
            }
            ui_text(r.x + 12, y, lab, sel ? PAL_WHITE : st->text);
            ui_text(r.x + lw - 10 - ui_text_width(val), y, val, sel ? PAL_WHITE : st->text);
        } else {
            ui_value_row(r.x + 8, y, lw - 14, lab, val, sel);
        }
        /* locked sounds are greyed with a cross */
        if ((row == SR_WAVE0 || row == SR_WAVE1 || row == SR_WAVE2) &&
            !studio_wave_ok(SS->wave[(row - SR_WAVE0) / 2]))
            ui_text(r.x + lw - 14, y + 1, STR_ICON_X, st->text_dim);
    }
    ui_scroll_arrows(r.x + lw / 2, r.y + 1, r.y + r.h - 3, studio.stop > 0,
                     studio.stop + vis < SR_COUNT);
    /* the song card */
    if (cw >= 70) {
        int y = r.y, t = (int)studio.t, playing = song_playing();
        int rr = wide ? 30 : 22, rcx = cx + cw / 2, rcy = y + rr + 26;
        uint32_t len = song_length_ticks(SS) / DOOMO_TICK_HZ;
        st_panel(cx, y, cw, r.h, WIN_MINT);
        ui_text_center(rcx, y + 5, SS->title, ui_style_text(WIN_MINT));
        {
            const char *state = playing ? "PLAYING" : "READY";
            int sw = ui_text_width(state) + 10;
            uint8_t fill = playing ? PAL_PAINT(PAINT_ROSE, 1) : PAL_PAINT(PAINT_MINT, 1);
            ui_round_rect(rcx - sw / 2, y + 14, sw, 9, 4, fill);
            ui_text_center(rcx, y + 15, state, PAL_WHITE);
        }
        draw_record(rcx, rcy, rr, t, playing);
        /* the tone arm */
        plat_line(cx + cw - 8, y + 22, rcx + rr / 2, rcy - rr / 3, PAL_GRAY_D);
        ui_fill_circle(cx + cw - 8, y + 22, 2, PAL_GRAY);
        y = rcy + rr + 4;
        ui_text_center(rcx, y, doomo_music_names[SS->genre % MUSIC_COUNT], st->text);
        doomo_snprintf(val, sizeof(val), "%s %s", doomo_song_key_names[SS->key % 12],
                       doomo_song_scale_names[SS->scale % SONG_SCALE_COUNT]);
        ui_text_center(rcx, y + 10, val, st->text_dim);
        doomo_snprintf(val, sizeof(val), "%u:%02u", (unsigned)(len / 60), (unsigned)(len % 60));
        ui_text_center(rcx, y + 20, val, st->text_dim);
        if (y + 40 < r.y + r.h) {
            int n = song_singer_count(SS);
            doomo_snprintf(val, sizeof(val), STR_ICON_NOTE "%d singer%s", n, n == 1 ? "" : "s");
            ui_text_center(rcx, y + 31, val, st->text_dim);
        }
        /* the four instruments: wave shape + a level that dances */
        if (y + 44 + 4 * 11 < r.y + r.h) {
            int k, my = y + 44;
            for (k = 0; k < SONG_TRACKS; k++) {
                int lvl = SS->vol[k] * 30 / 15, x0 = cx + 8, wx = x0 + 22, j;
                int jig = playing ? ui_wave(t * (3 + k) + k * 17, 20, 4) : 0;
                plat_rect(x0, my + k * 11 + 1, 3, 7, st_track_color(k, 1));
                /* wave shape icon */
                for (j = 0; j < 12; j++) {
                    int wv = k == 3 ? SONG_WAVES - 1 : SS->wave[k], yy;
                    switch (wv) {
                    case WAVE_TRIANGLE: yy = (j % 6 < 3 ? j % 6 : 6 - j % 6) * 2; break;
                    case WAVE_SAW: yy = 6 - (j % 4) * 2; break;
                    case WAVE_NOISE: yy = (int)(doomo_hash32((uint32_t)(j + t / 4)) % 7); break;
                    case WAVE_PULSE12: yy = (j % 6) == 0 ? 0 : 6; break;
                    case WAVE_PULSE25: yy = (j % 6) < 2 ? 0 : 6; break;
                    default: yy = (j % 6) < 3 ? 0 : 6; break;
                    }
                    plat_rect(x0 + 5 + j, my + k * 11 + 1 + yy, 1, 1, st_track_color(k, 0));
                }
                ui_round_rect(wx, my + k * 11 + 2, 30, 5, 2, ui_style(WIN_MINT)->fill_lo);
                if (lvl) ui_round_rect(wx, my + k * 11 + 2, DOOMO_CLAMP(lvl + jig, 3, 30), 5, 2, st_track_color(k, 1));
                ui_text(wx + 34, my + k * 11, track_names[k], st->text_dim);
            }
        }
        if (playing) {
            int k;
            for (k = 0; k < 3; k++)
                st_note_glyph(rcx + rr - 4 + k * 6, rcy - rr - 2 - ((t / 3 + k * 7) % 16),
                              PAL_PAINT(k == 1 ? PAINT_ROSE : PAINT_LAVENDER, 1));
        }
    }
}

/* ====================================================================== */
/* NOTES                                                                    */
static uint8_t *cell(int p, int t, int s) { return &SS->notes[p & 3][t & 3][s & 31]; }

static void preview_cell(int t, int v)
{
    if (song_playing()) return;
    song_preview(SS, t, v);
    if (t < 3 && v >= 2) { studio.kb_note = (uint8_t)v; studio.kb_flash = 10; }
}


/* ---- range tools: the marked steps of the track under the cursor (or the cursor's bar) ------------------------- */
static int op_shift(DoomoSong *s, const int *a)   { return tl_shift(s, a[0], a[1], a[2], a[3], a[4]); }
static int op_octave(DoomoSong *s, const int *a)  { return tl_octave(s, a[0], a[1], a[2], a[3], a[4]); }
static int op_repeat(DoomoSong *s, const int *a)  { return tl_repeat(s, a[0], a[1], a[2], a[3]); }
static int op_reverse(DoomoSong *s, const int *a) { return tl_reverse(s, a[0], a[1], a[2], a[3]); }
static int op_stretch(DoomoSong *s, const int *a) { return tl_stretch(s, a[0], a[1], a[2], a[3], a[4]); }
static int op_clear(DoomoSong *s, const int *a)   { return tl_clear(s, a[0], a[1], a[2], a[3]); }

static void hear_first(int p, int t, int from, int to)
{
    int i;
    for (i = from; i < to && i < SONG_STEPS; i++)
        if (SS->notes[p][t][i] >= (t == 3 ? 1 : 2)) { preview_cell(t, SS->notes[p][t][i]); return; }
}

static void range_tools(int c)
{
    static const ToolFn fn[10] = { NULL, op_shift, op_shift, op_octave, op_octave, op_repeat, op_reverse,
                                   op_stretch, op_stretch, op_clear };
    static const int8_t arg[10] = { 0, 1, -1, 1, -1, 0, 0, 1, 0, 0 };
    static const char *const ok[10] = { "", "Up a scale step", "Down a scale step", "Up an octave", "Down an octave",
                                        "Repeated to the end", "Reversed", "Twice as fast", "Half as fast",
                                        "Range cleared" };
    DoomoSong *s = SS;
    int p = studio.pat, t = studio.trk, a[5], from, to, n;
    if (c < 0) return;
    if (c == 0) {
        if (studio.rng_a >= 0) { studio.rng_a = -1; st_msg("Mark cleared: using the bar"); }
        else { studio.rng_a = (int8_t)studio.stp; st_msg("Start at step %d. Now move", studio.stp + 1); }
        audio_sfx(SFX_BLIP);
        return;
    }
    if (c <= 4 && t == 3) { st_msg("Drums have no pitch"); audio_sfx(SFX_ERROR); return; }
    tl_range(studio.rng_a, studio.stp, &from, &to);
    a[0] = p; a[1] = t; a[2] = from; a[3] = to; a[4] = arg[c];
    n = st_tool_apply(s->notes[p], (int)sizeof(s->notes[p]), fn[c], a);
    if (n && c != 9) hear_first(p, t, from, c == 5 ? SONG_STEPS : to);
    st_tool_done(n, ok[c]);
}

/* ---- helper tools (NOTES) --------------------------------------------------------------------------------------- */
static int op_chord(DoomoSong *s, const int *a)   { return tl_chord_write(s, a[0], a[1], a[2]); }
static int op_phrase(DoomoSong *s, const int *a)
{
    uint8_t ph[16];
    tl_phrase(s, a[0], a[1], a[2], ph);
    return tl_phrase_write(s, a[0], a[1], ph);
}
static int op_groove(DoomoSong *s, const int *a)  { return tl_groove_write(s, a[0], a[1], 1); }
static int op_harm(DoomoSong *s, const int *a)    { return tl_harmonize(s, a[0], a[1]); }

static int op_chord_clear(DoomoSong *s, const int *a) { return tl_chord_clear(s, a[0], a[1]); }

/* the half bar under the cursor: the chord's name, or "-" */
static void chord_done_msg(int r, int deg, int h)
{
    char nm[8];
    tl_chord_name(SS, deg, nm, sizeof(nm));
    if (r) {
        st_msg("Chord %s in half bar %d", nm, h + 1);
        audio_sfx(SFX_SPARKLE);
        song_preview(SS, 2, SS->notes[studio.pat][2][h * 8]);
        song_preview(SS, 1, SS->notes[studio.pat][1][h * 8]);
    } else {
        st_msg("%s is already there", nm);
        audio_sfx(SFX_CURSOR);
    }
}

static void chord_write_pick(int deg)
{
    int a[3], h = studio.stp / 8 & 3, r;
    a[0] = studio.pat; a[1] = h; a[2] = deg;
    r = st_tool_apply(SS->notes[studio.pat], (int)sizeof(SS->notes[studio.pat]), op_chord, a);
    chord_done_msg(r, deg, h);
}

static void chord_all_pick(int c)               /* "All chords...": the degrees of the song's scale in order */
{
    if (c >= 0) chord_write_pick(c);
}

static void chord_pick(int c)
{
    uint8_t out[4];
    int h = studio.stp / 8 & 3, n = tl_suggest_chords(SS, studio.pat, h, 4, out);
    if (c < 0) return;
    if (c < n) { chord_write_pick(out[c]); return; }
    if (c == n) {                               /* every chord of the scale, named in the key */
        static const char *const help[7] = { "The home chord: rest here.", "A soft step up.", "A gentle chord.",
                                             "Lifts away from home.", "Wants to go home.", "Sad and sweet.",
                                             "Tense: leads home." };
        const char *items[7];
        int i, at = 0, cnt = 0;
        for (i = 0; i < tl_chord_count(SS); i++) {
            if (at + 4 > (int)sizeof(studio.edit)) break;
            tl_chord_name(SS, i, studio.edit + at, 4);
            items[cnt++] = studio.edit + at;
            at += (int)strlen(studio.edit + at) + 1;
        }
        st_popup("All chords", items, cnt, 0, chord_all_pick);
        st_popup_help(help);
        return;
    }
    {                                           /* "Clear this chord" */
        int a[2], r;
        a[0] = studio.pat; a[1] = h;
        r = st_tool_apply(SS->notes[studio.pat], (int)sizeof(SS->notes[studio.pat]), op_chord_clear, a);
        st_tool_done(r, "Chord cleared");
    }
}

/* Next chord: up to four that fit, then every chord of the scale, then "clear" (the chord screen and NOTES) */
void st_chord_menu(void)
{
    static const char *const help[6] = { "A chord that fits here.", "A chord that fits here.", "A chord that fits here.",
                                         "A chord that fits here.", "Every chord of the song's scale.",
                                         "Rest the bass and harmony here." };
    uint8_t out[4];
    int i, n = tl_suggest_chords(SS, studio.pat, studio.stp / 8 & 3, 4, out), at = 0;
    const char *items[6];
    for (i = 0; i < n; i++) {                       /* the names live in the text entry buffer (idle while a menu is open) */
        tl_chord_name(SS, out[i], studio.edit + at, 6);
        items[i] = studio.edit + at;
        at += (int)strlen(studio.edit + at) + 1;
    }
    items[n] = "All chords...";
    items[n + 1] = "Clear this chord";
    st_popup("Next chord", items, n + 2, 0, chord_pick);
    st_popup_help(help + (4 - n));                  /* n suggestions: the table's tail */
}

static void phrase_pick(int c)
{
    int a[3], n;
    if (c < 0) return;
    a[0] = studio.pat; a[1] = studio.stp >= 16; a[2] = c;
    n = st_tool_apply(SS->notes[studio.pat], (int)sizeof(SS->notes[studio.pat]), op_phrase, a);
    if (n) hear_first(studio.pat, 0, a[1] * 16, a[1] * 16 + 16);
    st_tool_done(n, "Phrase written to the lead");
}

static void groove_pick(int c);
static const char *const groove_help[9] = {      /* every groove comes with its own fill into the next part */
    "Steady kick and snare.", "Laid-back kick and snare.", "Four kicks to the bar.", "Light, ticking beat.",
    "Soft and sparse.", "Loose, swinging beat.", "Foot-stomping beat.", "Disco kick, open hats.", "Seven more beats." };
static const char *const groove_help2[8] = {
    "A rolling sea-shanty beat.", "A pulsing synth beat.", "A slow, dark beat.", "Fast and loud.",
    "Heavy and slow.", "Machine-like clanking.", "A calm hymn beat.", "No drums in this part." };
static const char *const groove_page2[8] = { "Shanty", "Synth", "Goth", "Punk", "Doom", "Industrial", "Hymn", "Silence" };
static void groove_page2_pick(int c)
{
    if (c >= 0) groove_pick(c == 7 ? 100 : 9 + c);       /* Shanty..Hymn are grooves 9..15 */
}
static void groove_pick(int c)
{
    int a[2], n, g;
    if (c < 0) return;
    if (c == 8) { st_popup("More grooves", groove_page2, 8, 0, groove_page2_pick); st_popup_help(groove_help2); return; }
    g = c == 100 ? 0 : c < 8 ? c + 1 : c;                /* page 1: Pop..Disco are grooves 1..8; 100 = silence */
    a[0] = studio.pat; a[1] = g;
    n = st_tool_apply(SS->notes[studio.pat], (int)sizeof(SS->notes[studio.pat]), op_groove, a);
    if (n) {
        hear_first(studio.pat, 3, 0, SONG_STEPS);
        st_msg("%s drums in %c", studio_groove_name(g), 'A' + studio.pat);
        audio_sfx(SFX_SPARKLE);
    } else {
        st_msg("%s is already there", studio_groove_name(g));
        audio_sfx(SFX_CURSOR);
    }
}

static void harm_pick(int c)
{
    static const char *const ok[3] = { "Harmony: a third below", "Harmony: a fifth below", "Harmony: an octave below" };
    int a[2], n, i, lead = 0;
    if (c < 0 || c > 2) return;
    for (i = 0; i < SONG_STEPS; i++) lead |= SS->notes[studio.pat][0][i] >= 2;
    if (!lead) { st_msg("Write a lead melody first"); audio_sfx(SFX_ERROR); return; }
    a[0] = studio.pat; a[1] = c;
    n = st_tool_apply(SS->notes[studio.pat], (int)sizeof(SS->notes[studio.pat]), op_harm, a);
    if (n) hear_first(studio.pat, 1, 0, SONG_STEPS);
    st_tool_done(n, ok[c]);
}

static void phrase_menu(void)
{
    static const char *const phrases[4] = { "Idea 1", "Idea 2", "Idea 3", "Idea 4" };
    static const char *const help[4] = { "A tune for this bar. Try it!", "Another tune for this bar.",
                                         "A third tune for this bar.", "A fourth tune for this bar." };
    st_popup("Phrase for this bar", phrases, 4, 0, phrase_pick);
    st_popup_help(help);
}

void st_groove_menu(void)
{
    static const char *const grooves[9] = { "Pop", "Hip-hop", "City", "Chip", "Lullaby", "Jazz", "Folk", "Disco",
                                            "More grooves..." };
    st_popup("Pick a groove", grooves, 9, 0, groove_pick);
    st_popup_help(groove_help);
}

static void helper_tools(int c)
{
    static const char *const harms[3] = { "A third below", "A fifth below", "An octave below" };
    static const char *const harm_help[3] = { "Sing a third under the lead.", "Sing a fifth under the lead.",
                                              "Sing an octave under the lead." };
    switch (c) {
    case 0: st_chord_menu(); break;
    case 1: phrase_menu(); break;
    case 2: st_groove_menu(); break;
    case 3: st_popup("Harmony under the lead", harms, 3, 0, harm_pick); st_popup_help(harm_help); break;
    case 4: tool_balance(); break;
    case 5: st_sub_open(SUB_DRUMS); break;
    case 6: st_sub_open(SUB_CHORDS); break;
    default: break;
    }
}

static const char *const range_help[10] = {
    "Set where the range starts.", "Move the range up the scale.", "Move the range down the scale.",
    "Raise the range one octave.", "Lower the range one octave.", "Copy the range on to the end.",
    "Play the range backwards.", "Squeeze the range to half.", "Stretch the range to double.",
    "Rest for every step of the range." };

static void range_menu(void)
{
    static const char *const items[10] = { "Mark the start", "Up a scale step", "Down a scale step", "Up an octave",
                                           "Down an octave", "Repeat to the end", "Reverse", "Twice as fast",
                                           "Half as fast", "Clear range" };
    st_popup("Range tools", items, 10, 0, range_tools);
    st_popup_help(range_help);
}

static void notes_tools(int c)
{
    DoomoSong *s = SS;
    int p = studio.pat, t = studio.trk, i;
    switch (c) {
    case 0: studio.clip_pat = (int8_t)p; studio.clip_trk = -1; st_msg("Pattern %c copied", 'A' + p); audio_sfx(SFX_BLIP); break;
    case 1:
        if (studio.clip_pat < 0) { st_msg("Copy something first"); break; }
        if (studio.clip_trk >= 0) {
            st_msg("That's a track - paste track");
            break;
        }
        if (studio.clip_pat == p) { st_msg("It's the same pattern!"); break; }
        ed_touch(s->notes[p], (int)sizeof(s->notes[p]));
        memcpy(s->notes[p], s->notes[studio.clip_pat], sizeof(s->notes[p]));
        ed_commit();
        st_msg("Pasted %c into %c", 'A' + studio.clip_pat, 'A' + p);
        audio_sfx(SFX_SPARKLE);
        break;
    case 2: studio.clip_pat = (int8_t)p; studio.clip_trk = (int8_t)t; st_msg("%s %c copied", track_names[t], 'A' + p); audio_sfx(SFX_BLIP); break;
    case 3:
        if (studio.clip_pat < 0 || studio.clip_trk < 0) { st_msg("Copy a track first"); break; }
        if ((studio.clip_trk == 3) != (t == 3)) { st_msg("Drums and notes don't mix!"); break; }
        if (studio.clip_pat == p && studio.clip_trk == t) { st_msg("It's the same track!"); break; }
        ed_touch(s->notes[p][t], SONG_STEPS);
        memcpy(s->notes[p][t], s->notes[studio.clip_pat][studio.clip_trk], SONG_STEPS);
        ed_commit();
        st_msg("Track pasted");
        audio_sfx(SFX_SPARKLE);
        break;
    case 4:
        ed_touch(s->notes[p][t], SONG_STEPS);
        memset(s->notes[p][t], 0, SONG_STEPS);
        ed_commit();
        st_msg("%s cleared", track_names[t]);
        audio_sfx(SFX_BLIP);
        break;
    case 5: case 6:
        if (t == 3) { st_msg("Drums have no pitch"); audio_sfx(SFX_ERROR); break; }
        {
            int a[5];
            a[0] = p; a[1] = t; a[2] = 0; a[3] = SONG_STEPS; a[4] = c == 5 ? 1 : -1;
            i = st_tool_apply(s->notes[p], (int)sizeof(s->notes[p]), op_shift, a);
            if (i) hear_first(p, t, 0, SONG_STEPS);
            st_tool_done(i, c == 5 ? "Track up a scale step" : "Track down a scale step");
        }
        break;
    case 8: range_menu(); break;                /* ST-TOOLS */
    case 9: {
        static const char *const items[7] = { "Suggest a chord", "Suggest a phrase", "Pick a groove",
                                              "Harmonize the lead", "Balance the mix", "Drum editor", "Chord track" };
        static const char *const help[7] = { "Four chords that fit here.", "Four one-bar tunes for the lead.",
                                             "A ready-made beat for this part.", "Add a line under the lead.",
                                             "Set each level by its job.", "Edit the drums on a grid.",
                                             "See and edit every chord." };
        st_popup("Helper tools", items, 7, 0, helper_tools);
        st_popup_help(help);
        break; }
    case 7: {                                   /* ST-PLAY: hear what you change: the bar under the cursor loops */
        int from = studio.stp >= 16 ? 16 : 0;
        song_play_range(s, p, from, from + 16);
        st_msg("Looping bar %d of %c", from / 16 + 1, 'A' + p);
        break; }
    default: break;
    }
}

void tab_notes_update(void)
{
    DoomoSong *s = SS;
    int t = studio.trk, vis;
    uint8_t *c = cell(studio.pat, t, studio.stp);
    if (studio.sub) { st_sub_update(); return; }          /* ST-TOOLS: the drum editor / the chord track */
    {
        StRect r = st_content();
        vis = (r.h - 46) / 9;
        if (vis < 4) vis = 4;
    }
    if (studio.kb_flash) studio.kb_flash--;
    if (studio.a_edit) {
        int v = *c, nv = v;
        if (!btn_down(BTN_A)) {
            studio.a_edit = 0;
            ed_commit();
            studio.stp = (uint8_t)((studio.stp + 1) % SONG_STEPS);
        } else if (t == 3) {
            if (btn_repeat(BTN_UP)) nv = v % (SONG_DRUM_COUNT - 1) + 1;
            if (btn_repeat(BTN_DOWN)) nv = (v + SONG_DRUM_COUNT - 3) % (SONG_DRUM_COUNT - 1) + 1;
        } else {
            /* hold B (or the Expert "Free notes" switch) for a half step: the black keys, notes off the scale */
            int half = btn_down(BTN_B) || st_adv_free();
            if (btn_repeat(BTN_UP)) nv = half ? v + 1 : song_scale_shift(s, v, 1);
            if (btn_repeat(BTN_DOWN)) nv = half ? v - 1 : song_scale_shift(s, v, -1);
            if (btn_repeat(BTN_L)) nv = v - 12 >= SONG_NOTE_MIN ? v - 12 : v;
            if (btn_repeat(BTN_R)) nv = v + 12 <= SONG_NOTE_MAX ? v + 12 : v;
            nv = DOOMO_CLAMP(nv, SONG_NOTE_MIN, SONG_NOTE_MAX);
        }
        if (nv != v && studio.a_edit) {
            *c = (uint8_t)nv;
            studio.last[t] = (uint8_t)nv;
            preview_cell(t, nv);
        }
    } else {
        if (btn_repeat(BTN_UP)) studio.stp = (uint8_t)((studio.stp + SONG_STEPS - 1) % SONG_STEPS);
        if (btn_repeat(BTN_DOWN)) studio.stp = (uint8_t)((studio.stp + 1) % SONG_STEPS);
        if (btn_repeat(BTN_LEFT)) studio.trk = (uint8_t)((studio.trk + 3) % 4);
        if (btn_repeat(BTN_RIGHT)) studio.trk = (uint8_t)((studio.trk + 1) % 4);
        if (btn_pressed(BTN_L)) { studio.pat = (uint8_t)((studio.pat + 3) % 4); studio.rng_a = -1; audio_sfx(SFX_CURSOR); }
        if (btn_pressed(BTN_R)) { studio.pat = (uint8_t)((studio.pat + 1) % 4); studio.rng_a = -1; audio_sfx(SFX_CURSOR); }
        t = studio.trk;
        c = cell(studio.pat, t, studio.stp);
        if (btn_pressed(BTN_A)) {
            ed_touch(c, 1);
            if (t == 3) {
                if (!*c) *c = studio.last[3] ? studio.last[3] : SONG_DRUM_KICK;
                studio.last[3] = *c;
            } else if (*c >= 2) {
                studio.last[t] = *c;                      /* pick it up */
            } else {
                {
                    int base = studio.last[t] >= 2 ? studio.last[t] : 72;
                    *c = (uint8_t)(st_adv_free() ? base : song_scale_snap(s, base));    /* Advanced "Free notes": any pitch */
                }
                studio.last[t] = *c;
            }
            studio.a_edit = 1;
            preview_cell(t, *c);
        } else if (btn_pressed(BTN_B)) {
            int above = studio.stp ? *cell(studio.pat, t, studio.stp - 1) : 0;
            ed_touch(c, 1);
            if (t == 3) *c = 0;
            else if (*c == SONG_REST && above >= 1) *c = SONG_HOLD;    /* tie */
            else *c = SONG_REST;
            ed_commit();
            audio_sfx(SFX_BLIP);
        }
        if (studio_sel_tap) {
            static const char *const items[10] = { "Copy pattern", "Paste pattern", "Copy track",
                                                   "Paste track", "Clear track", "Track up a step",
                                                   "Track down a step", "Loop this bar", "Range tools...",
                                                   "Helper tools..." };
            static const char *const help[10] = {
                "Remember this whole pattern.", "Put the copied pattern here.", "Remember this one track.",
                "Put the copied track here.", "Empty this track here.", "Move the track up the scale.",
                "Move the track down the scale.", "Hear this bar again and again.", "Edit marked steps or the bar.",
                "Chords, tunes, beats, editors." };
            st_popup("Pattern tools", items, 10, 0, notes_tools);
            st_popup_help(help);
        }
    }
    if (studio.stp < studio.ntop) studio.ntop = studio.stp;
    if (studio.stp >= studio.ntop + vis) studio.ntop = (uint8_t)(studio.stp - vis + 1);
}

static const char *const drum_short[SONG_DRUM_COUNT] = {
    "", "Kik", "Snr", "Hat", "Opn", "Clp", "Tom", "Crs", "Cow"
};

static void mini_keyboard(int x, int y, int w, int note)
{
    static const int8_t white_of[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    static const uint8_t black_semis[5] = { 1, 3, 6, 8, 10 };
    static const uint8_t black_after[5] = { 0, 1, 3, 4, 5 };
    int kw = w >= 160 ? 8 : 6, oct0, o, k, base, flash = studio.kb_flash;
    const DoomoSong *s = SS;
    if (note < 2) note = studio.last[studio.trk < 3 ? studio.trk : 0];
    if (note < 2) note = 72;
    oct0 = note / 12;
    if (note % 12 < 6 && oct0 > 1) oct0--;
    base = oct0 * 12;
    plat_rect(x - 1, y - 1, kw * 14 + 2, 16, PAL_PAINT(PAINT_GRAPE, 0));
    for (o = 0; o < 2; o++)
        for (k = 0; k < 12; k++) {
            int wi = white_of[k], m = base + o * 12 + k, kx;
            if (wi < 0) continue;
            kx = x + (o * 7 + wi) * kw;
            plat_rect(kx, y, kw - 1, 14,
                      m == note ? (flash & 2 ? PAL_PAINT(PAINT_ROSE, 2) : PAL_PAINT(PAINT_ROSE, 1))
                                : PAL_WHITE);
            plat_rect(kx, y + 12, kw - 1, 2, m == note ? PAL_PAINT(PAINT_ROSE, 0) : PAL_GRAY_L);
            if (song_scale_snap(s, m) == m) plat_rect(kx + kw / 2 - 1, y + 9, 2, 2, PAL_PAINT(PAINT_MINT, 0));
        }
    for (o = 0; o < 2; o++)
        for (k = 0; k < 5; k++) {
            int m = base + o * 12 + black_semis[k];
            int kx = x + (o * 7 + black_after[k] + 1) * kw - kw / 3 - 1;
            plat_rect(kx, y, kw / 2 + 2, 8, m == note ? PAL_PAINT(PAINT_ROSE, 0) : PAL_PAINT(PAINT_JET, 1));
            if (song_scale_snap(s, m) == m) plat_rect(kx + 1, y + 5, 2, 1, PAL_PAINT(PAINT_MINT, 1));
        }
    {
        char nm[6];
        song_note_name(note, nm);
        ui_text_outline(x + kw * 14 + 6, y + 3, nm, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 0));
    }
}

void st_pattern_pills(int x, int y)
{
    int p, b = ui_wave((int)studio.t, 20, 1) > 0;
    for (p = 0; p < SONG_PATTERNS; p++) {
        char nm[2] = { (char)('A' + p), 0 };
        int sel = p == studio.pat, px = x + p * 18, py = y - (sel ? 1 + b : 0);
        ui_round_rect(px, py, 16, 12, 4, st_pattern_color(p, sel ? 0 : 1));
        ui_round_rect(px + 1, py + 1, 14, 10, 3, st_pattern_color(p, sel ? 1 : 2));
        ui_text(px + 5, py + 2, nm, sel ? PAL_WHITE : st_pattern_color(p, 0));
    }
}

static const char step_num[SONG_STEPS][3] = {
    " 1", " 2", " 3", " 4", " 5", " 6", " 7", " 8", " 9", "10", "11", "12", "13", "14", "15", "16",
    "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32"
};

void tab_notes_draw(StRect r)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    const DoomoSong *s = SS;
    int wide = st_wide(), colw = (r.w - 24) / 4, gx = r.x + 20, gy = r.y + 26;
    int vis = (r.h - 46) / 9, i, t, playing_here, ps = song_pos_step();
    char buf[24];
    int rfrom = -1, rto = 0;                     /* ST-TOOLS: the marked range, drawn as a mint bar left of the steps */
    if (studio.sub) { st_sub_draw(r); return; }
    if (vis < 4) vis = 4;
    if (studio.rng_a >= 0) tl_range(studio.rng_a, studio.stp, &rfrom, &rto);
    playing_here = song_playing() && (song_pos_order() < 0 ? 0 : 1);
    /* header: patterns, where this one plays */
    st_panel(r.x, r.y, r.w, r.h, WIN_CREAM);
    st_pattern_pills(r.x + 6, r.y + 4);
    {
        /* ST-EASY (speed): the slot list is built when the order or the pattern changes, not every frame */
        StEasy *ez = st_easy();
        char *ord = ez ? ez->ord : buf;          /* the text lives in the cache when there is one (both 24 bytes) */
        int k, n = 0, x = r.x + 84;
        uint32_t key = 0x80000000u | (uint32_t)studio.pat;
        for (k = 0; k < s->order_len && n < 6; k++)
            if (s->order[k] == studio.pat) { key = key * 33u + (uint32_t)(k + 1); n++; }
        if (!ez || ez->ord_key != key) {
            int m = 0;
            ord[0] = 0;
            for (k = 0; k < s->order_len && m < 6; k++)
                if (s->order[k] == studio.pat) {
                    char one[5];
                    doomo_snprintf(one, sizeof(one), m ? ",%d" : "%d", k + 1);
                    if ((int)strlen(ord) + 4 < 24) memcpy(ord + strlen(ord), one, strlen(one) + 1);
                    m++;
                }
            if (ez) ez->ord_key = key;
        }
        ui_text(x, r.y + 6, n ? "in Order" : "not in the song", st->text_dim);   /* C15: its slots in the ORDER tab */
        if (n) ui_text(x + 54, r.y + 6, ord, st_pattern_color(studio.pat, 0));
    }
    /* track headers */
    for (t = 0; t < 4; t++) {
        int x = gx + t * colw;
        ui_round_rect(x + 1, r.y + 16, colw - 2, 9, 3, st_track_color(t, t == studio.trk ? 1 : 2));
        ui_text(x + 4, r.y + 17, track_names[t], t == studio.trk ? PAL_WHITE : st_track_color(t, 0));
    }
    /* the grid */
    for (i = 0; i < vis && studio.ntop + i < SONG_STEPS; i++) {
        int stp = studio.ntop + i, y = gy + i * 9;
        int head = playing_here && ps == stp;
        uint8_t rowbg = (stp & 3) == 0 ? st->fill_lo : st->fill;
        plat_rect(gx, y, colw * 4, 9, head ? PAL_PAINT(PAINT_LEMON, 2) : rowbg);
        /* Quarter-note boundaries are visible between the shaded rows; bar
         * starts stay stronger so the two-bar pattern reads at a glance. */
        if ((stp & 3) == 0)
            plat_rect(gx, y, colw * 4, 1, (stp & 15) == 0 ? st->outline : st->fill_hi);
        ui_text(r.x + 5, y + 1, step_num[stp & 31], (stp & 3) == 0 ? st->text : st->text_dim);   /* "%2d" of stp + 1 */
        if (rfrom >= 0 && stp >= rfrom && stp < rto) plat_rect(gx - 3, y, 2, 9, PAL_PAINT(PAINT_MINT, 1));
        for (t = 0; t < 4; t++) {
            int x = gx + t * colw, v = s->notes[studio.pat][t][stp];
            int cur = t == studio.trk && stp == studio.stp;
            if (cur) {
                ui_round_rect(x + 1, y, colw - 2, 9, 2, studio.a_edit ? PAL_PAINT(PAINT_ROSE, 1)
                                                                      : st_track_color(t, 1));
                plat_rect(x + 2, y, colw - 4, 1, PAL_WHITE);
                plat_rect(x + 2, y + 8, colw - 4, 1, st_track_color(t, 0));
            }
            if (t == 3) {
                if (v > 0 && v < SONG_DRUM_COUNT) {
                    st_drum_icon(v, x + 7, y + 4, (int)studio.t);
                    if (colw > 30) ui_text(x + 14, y + 1, drum_short[v], cur ? PAL_WHITE : st->text);
                } else {
                    plat_rect(x + colw / 2, y + 4, 1, 1, st->text_dim);
                }
            } else if (v >= 2) {
                song_note_name(v, buf);
                ui_text(x + 4, y + 1, buf, cur ? PAL_WHITE : st_track_color(t, 0));
                if (colw > 40) ui_fill_circle(x + colw - 6, y + 4, 2, st_track_color(t, 1));
            } else if (v == SONG_HOLD) {
                plat_rect(x + 8, y, 2, 9, cur ? PAL_WHITE : st_track_color(t, 1));
            } else {
                plat_rect(x + colw / 2, y + 4, 1, 1, st->text_dim);
            }
        }
    }
    /* column rules */
    for (t = 1; t < 4; t++) plat_rect(gx + t * colw, gy, 1, vis * 9, st->fill_hi);
    /* the cursor heart bounces next to the cell */
    {
        int cy = gy + (studio.stp - studio.ntop) * 9;
        if (studio.stp >= studio.ntop && studio.stp < studio.ntop + vis)
            ui_heart(gx + studio.trk * colw - 1, cy + 4 + ui_wave((int)studio.t, 16, 1),
                     3, PAL_PAINT(PAINT_ROSE, 1));
    }
    ui_scroll_arrows(r.x + 10, gy, gy + vis * 9 - 4, studio.ntop > 0, studio.ntop + vis < SONG_STEPS);
    /* ST-EASY: the cursor's cell on one line, under the grid (studio_play.c; the text is cached, rebuilt when the cell moves) */
    {
        int ly = gy + vis * 9;
        if (ly + 9 <= r.y + r.h - 18) ui_text(r.x + 6, ly, st_describe_cell(studio.pat, studio.trk, studio.stp), st->text_dim);
    }
    /* mini keyboard */
    {
        int v = s->notes[studio.pat][studio.trk][studio.stp];
        int ky = r.y + r.h - 18;
        if (studio.trk == 3) {
            int d = v ? v : studio.last[3];
            st_drum_icon(d, r.x + 14, ky + 7, (int)studio.t);
            ui_text(r.x + 24, ky + 3, doomo_song_drum_names[d % SONG_DRUM_COUNT], st->text);
            ui_text(r.x + (wide ? 120 : 90), ky + 3, doomo_song_kit_names[s->wave[3] % SONG_KIT_COUNT],
                    st->text_dim);
        } else {
            mini_keyboard(r.x + 8, ky, r.w, studio.kb_flash ? studio.kb_note : (v >= 2 ? v : 0));
        }
    }
}

/* ====================================================================== */
/* ORDER                                                                    */
static void order_insert(int at, int pat)
{
    DoomoSong *s = SS;
    if (s->order_len >= SONG_ORDER_MAX) { st_msg("The song is full (16)"); audio_sfx(SFX_ERROR); return; }
    ed_touch(&s->order_len, 1 + SONG_ORDER_MAX);
    memmove(s->order + at + 1, s->order + at, (size_t)(s->order_len - at));
    s->order[at] = (uint8_t)pat;
    s->order_len++;
    ed_commit();
    audio_sfx(SFX_SELECT);
}

static void order_delete(int at)
{
    DoomoSong *s = SS;
    if (s->order_len <= 1) { st_msg("A song needs one pattern"); audio_sfx(SFX_ERROR); return; }
    ed_touch(&s->order_len, 1 + SONG_ORDER_MAX);
    memmove(s->order + at, s->order + at + 1, (size_t)(s->order_len - at - 1));
    s->order_len--;
    s->order[s->order_len] = 0;
    ed_commit();
    if (studio.osel >= s->order_len) studio.osel = (uint8_t)(s->order_len - 1);
    audio_sfx(SFX_CANCEL);
}

static void order_move(int d)
{
    DoomoSong *s = SS;
    int a = studio.osel, b = a + d;
    uint8_t tmp;
    if (b < 0 || b >= s->order_len) return;
    ed_touch(s->order, SONG_ORDER_MAX);
    tmp = s->order[a]; s->order[a] = s->order[b]; s->order[b] = tmp;
    ed_commit();
    studio.osel = (uint8_t)b;
    audio_sfx(SFX_CURSOR);
}


/* ARRANGE "section copier": the pattern of the selected pass copied into a free pattern (shifted `shift` scale steps,
 * the drums swapped when `swap`), and a pass using it added below: one undo step. */
static void order_copy_section(int shift, int swap)
{
    DoomoSong *s = SS;
    int src = s->order[studio.osel] & 3, dst = tl_free_pattern(s, src), g = -1, i, taken = 0;
    if (s->order_len >= SONG_ORDER_MAX) { st_msg("The song is full (16)"); audio_sfx(SFX_ERROR); return; }
    if (swap) {
        int sum = 0;
        for (i = 0; i < SONG_STEPS; i++) sum += s->notes[src][3][i] * (i + 1);
        g = 1 + (sum + dst) % (studio_groove_count() - 1);
    }
    for (i = 0; i < s->order_len; i++) taken |= s->order[i] == dst;     /* every part is in use: the copy replaces one */
    ed_touch(s->notes[dst], (int)sizeof(s->notes[dst]));
    ed_touch(&s->order_len, 1 + SONG_ORDER_MAX);
    tl_section_copy(s, src, dst, shift, g);
    memmove(s->order + studio.osel + 2, s->order + studio.osel + 1, (size_t)(s->order_len - studio.osel - 1));
    s->order[studio.osel + 1] = (uint8_t)dst;
    s->order_len++;
    ed_commit();
    studio.osel++;
    if (taken) st_msg("Part %c replaced by the copy", 'A' + dst);
    else st_msg(swap ? "Part %c copied, new drums" : shift ? "Part %c copied, a step higher" : "Part %c copied below", 'A' + dst);
    audio_sfx(SFX_SPARKLE);
}

static void order_tools(int c)
{
    switch (c) {
    case 0: order_insert(studio.osel + 1, SS->order[studio.osel]); studio.osel++; break;
    case 1: order_delete(studio.osel); break;
    case 2: order_move(-1); break;
    case 3: order_move(1); break;
    case 4:
        ed_touch(&SS->flags, 1);
        SS->flags ^= SONGF_LOOP;
        ed_commit();
        st_msg((SS->flags & SONGF_LOOP) ? "The song loops forever" : "The song plays once");
        break;
    case 5: order_copy_section(0, 0); break;     /* ST-TOOLS: the section copier */
    case 6: order_copy_section(1, 0); break;
    case 7: order_copy_section(0, 1); break;
    default: break;
    }
}

void tab_order_update(void)
{
    DoomoSong *s = SS;
    int n = s->order_len, vis = (st_content().h - 40) / (st_wide() ? 15 : 12);
    if (studio.osel >= n) studio.osel = (uint8_t)(n - 1);
    if (btn_pressed(BTN_A)) { studio.a_edit = 0; studio.o_a = 1; }
    if (btn_down(BTN_A)) {
        /* hold A + up / down: carry the entry */
        if (btn_held_ticks(BTN_A) > 6) {
            if (btn_repeat(BTN_UP)) { order_move(-1); studio.a_edit = 1; }
            if (btn_repeat(BTN_DOWN)) { order_move(1); studio.a_edit = 1; }
        }
    } else {
        if (btn_repeat(BTN_UP)) { studio.osel = (uint8_t)((studio.osel + n - 1) % n); audio_sfx(SFX_CURSOR); }
        if (btn_repeat(BTN_DOWN)) { studio.osel = (uint8_t)((studio.osel + 1) % n); audio_sfx(SFX_CURSOR); }
    }
    if (btn_released(BTN_A) && !studio.a_edit && studio.o_a) {
        /* a tap inserts a copy below (only a tap that started here: the A that chose a menu item must not insert one) */
        order_insert(studio.osel + 1, s->order[studio.osel]);
        if (studio.osel + 1 < s->order_len) studio.osel++;
    }
    if (btn_released(BTN_A)) { studio.a_edit = 0; studio.o_a = 0; }
    if (btn_repeat(BTN_LEFT) || btn_repeat(BTN_RIGHT)) {
        int d = btn_repeat(BTN_LEFT) ? 3 : 1;
        ed_touch_key(KEY(2, studio.osel), &s->order[studio.osel], 1);
        s->order[studio.osel] = (uint8_t)((s->order[studio.osel] + d) % SONG_PATTERNS);
        ed_commit_key(KEY(2, studio.osel));
        audio_sfx(SFX_CURSOR);
    }
    if (studio_sel_tap) {
        static const char *const items[8] = { "Insert a copy", "Delete", "Move up", "Move down",
                                              "Repeat on/off", "Copy as new part", "Copy a step higher",
                                              "Copy, other drums" };
        static const char *const help[8] = { "Copy this pass just below it.", "Take this pass out.",
                                             "Swap it with the pass above.", "Swap it with the pass below.",
                                             "Play once, or over and over.", "A new part from this part.",
                                             "A new part, a step higher.", "A new part, with another beat." };
        st_popup("Arrange", items, 8, 0, order_tools);
        st_popup_help(help);
    }
    if (vis < 3) vis = 3;
    if (studio.osel < studio.otop) studio.otop = studio.osel;
    if (studio.osel >= studio.otop + vis) studio.otop = (uint8_t)(studio.osel - vis + 1);
}

void tab_order_draw(StRect r)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    const DoomoSong *s = SS;
    int rh = st_wide() ? 15 : 12, vis = (r.h - 40) / rh, i, n = s->order_len, po = song_playing() ? song_pos_order() : -1;
    char buf[40];
    uint32_t len = song_length_ticks(s) / DOOMO_TICK_HZ;
    if (vis < 3) vis = 3;
    st_panel(r.x, r.y, r.w, r.h, WIN_CREAM);
    for (i = 0; i < vis && studio.otop + i < n; i++) {
        int pos = studio.otop + i, y = r.y + 5 + i * rh + (rh - 12) / 2, p = s->order[pos] & 3, sel = pos == studio.osel;
        const char *ly = s->lyrics[SONG_LINE_OF(pos)];
        char pl[2] = { (char)('A' + p), 0 };
        if (sel) {
            ui_round_rect(r.x + 4, y - 1, r.w - 8, 12, 4, st->accent);
            ui_cursor(r.x + 5, y + 1);
        }
        doomo_snprintf(buf, sizeof(buf), "%2d", pos + 1);
        ui_text(r.x + 16, y + 1, buf, sel ? PAL_WHITE : st->text_dim);
        ui_round_rect(r.x + 32, y, 14, 10, 3, st_pattern_color(p, 0));
        ui_round_rect(r.x + 33, y + 1, 12, 8, 2, st_pattern_color(p, pos == po ? 2 : 1));
        ui_text(r.x + 36, y + 1, pl, PAL_WHITE);
        if (pos == po) ui_heart(r.x + 54, y + 5, 3 + (song_beat_age() < 3), PAL_PAINT(PAINT_ROSE, 1));
        if (ly[0]) {
            ui_text(r.x + 62, y + 1, ly, sel ? PAL_WHITE : st->text);
        } else {
            ui_text(r.x + 62, y + 1, "~ instrumental ~", sel ? ui_lighter(st->accent) : st->text_dim);
        }
    }
    ui_scroll_arrows(r.x + r.w - 10, r.y + 3, r.y + 5 + vis * rh - 6, studio.otop > 0,
                     studio.otop + vis < n);
    /* the timeline: one block per pass, the playhead walks it */
    {
        int bh = st_wide() ? 16 : 10, ty = r.y + r.h - 20 - bh, tw = r.w - 16, bw = tw / SONG_ORDER_MAX, x0 = r.x + 8;
        for (i = 0; i < SONG_ORDER_MAX; i++) {
            int x = x0 + i * bw;
            if (i < n) {
                int p = s->order[i] & 3, lift = (i == po) ? 2 : 0;
                ui_round_rect(x, ty - lift, bw - 1, bh, 2, st_pattern_color(p, i == studio.osel ? 0 : 1));
                if (i == studio.osel && bw > 4) {
                    plat_rect(x, ty - lift, bw - 1, 1, PAL_WHITE);
                    plat_rect(x, ty + bh - 1 - lift, bw - 1, 1, PAL_WHITE);
                }
                if (i > 0 && (s->order[i] & 3) != (s->order[i - 1] & 3))
                    plat_rect(x, ty - lift, 1, bh, PAL_WHITE);
                if (bh > 12) {
                    char pl[2] = { (char)('A' + p), 0 };
                    ui_text(x + bw / 2 - 3, ty + 2 - lift, pl, PAL_WHITE);
                }
                if (s->lyrics[SONG_LINE_OF(i)][0]) plat_rect(x + 2, ty + bh - 3 - lift, bw - 5, 1, PAL_WHITE);
            } else {
                plat_rect(x + bw / 2 - 1, ty + bh / 2 - 1, 2, 2, st->fill_hi);
            }
        }
        if (po >= 0) {
            int px = x0 + po * bw + (song_pos_step() * (bw - 1)) / SONG_STEPS;
            plat_rect(px, ty - 3, st_wide() ? 2 : 1, bh + 5, PAL_PAINT(PAINT_ROSE, 0));
        }
        doomo_snprintf(buf, sizeof(buf), "%d passes  %u:%02u  %s", n, (unsigned)(len / 60),
                       (unsigned)(len % 60), (s->flags & SONGF_LOOP) ? "(loops)" : "");
        ui_text(x0, ty + bh + 3, buf, st->text_dim);
    }
}
