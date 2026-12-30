/* story_questlog.c - SCENE_QUESTLOG: the story's notebook (owner: story).
 * Tabs: Story (chapter, episode, objective and why (SP3), its open tasks or
 * what you did in this chapter), Side (every side
 * quest you can see, with its giver, hint and reward state), Items (the
 * inventory), Map (the current overworld, where you are and where to go),
 * Friends (the cast you've met, friends on both sides) and Trophies (S2,
 * SPEC R8: the trophy of every finished side mission S100..S217, read from
 * STRY.side2; trophies are not unlock ids). arg = first tab. L/R or
 * LEFT/RIGHT switch tabs, B closes.
 */
#include "overworld_int.h"
#include "doomo/talk.h"
#include "doomo/lang.h"
#include "story_ch34.h"

enum { QT_STORY, QT_SIDE, QT_ITEMS, QT_MAP, QT_FRIENDS, QT_TROPHIES, QT_COUNT };
static const char *const tab_names[QT_COUNT] = { "Story", "Side", "Items", "Map", "Friends", "Trophies" };
/* 240 wide: the Trophies tab is its star, so the six tabs fit the window */
static const char *const tab_names_narrow[QT_COUNT] = { "Story", "Side", "Items", "Map", "Friends", STR_ICON_STAR };

static int tab, sel, top;
static uint32_t qt;
/* (S4) one list for the open tab (refilled on every tab change): the Side
 * tab's rows (an old quest q 0..48, or SIDE2_ROW + an S100..S217 row), the
 * Items tab's item ids or the Trophies tab's rows. One buffer instead of
 * three saves ~110 B of .bss (GBA EWRAM). */
#define SIDE2_ROW 64
#define LIST_MAX (STORY_SIDE_MAX + STORY_SIDE2_ROWS)
DOOMO_STATIC_ASSERT(SIDE2_ROW >= STORY_SIDE_MAX && SIDE2_ROW + STORY_SIDE2_ROWS <= 255 &&
                    LIST_MAX >= ITEM_COUNT, questlog_list_fits);
/* TQ-QUESTS: the Side tab also lists the requests residents put to you in Talk (rows TQ_ROW + i, read through
 * talk_quest_log_row; none where Talk is not linked). They share the same list: the story rows leave them room. */
#define TQ_ROW 200
#ifdef DOOMO_HAS_TALK
#define TQ_LOG 1
#else
#define TQ_LOG 0                       /* the PS1 has no Talk: the request code below compiles out (0 B resident) */
#endif
#define TQ_IS(q) (TQ_LOG && (q) >= TQ_ROW)
DOOMO_STATIC_ASSERT(TQ_ROW + TALK_QUEST_LOG_MAX <= 255 && LIST_MAX > TALK_QUEST_LOG_MAX + STORY_SIDE_MAX, questlog_talk_rows_fit);
static uint8_t list[LIST_MAX];
static int nlist;
#define side_ids list
#define item_ids list
#define trophy_ids list
#define nside nlist
#define nitems nlist
#define ntrophies nlist

/* SP4: a mission of the thread (the town's mystery): first in its class, and purple */
static int is_thread(int e)
{
    return !TQ_IS(e) && e >= SIDE2_ROW && doomo_side_rows[e - SIDE2_ROW].kind == SIDEROW_THREAD;
}

/* the side rows by state class: 0 / 1 under way, 2 / 3 on offer, 4 / 5 done; the even ones are the thread's */
enum { SIDE_CLASSES = 6 };
static int side_class(int e)
{
    int st, c;
    if (TQ_IS(e)) return 1;
    if (e >= SIDE2_ROW) {
        st = story_side2_state(e - SIDE2_ROW);
        c = st == 2 ? 0 : st == 3 ? 4 : 2;
    } else {
        st = story_side_state(e);
        c = (st == SIDE_ACTIVE || st == SIDE_READY) ? 0 : st == SIDE_DONE ? 4 : 2;
    }
    return c + !is_thread(e);
}

static void collect(void)
{
    int q, i, c;
    nlist = 0;
    if (tab == QT_SIDE) {
        uint8_t all[LIST_MAX];
        SideAskers ask;                        /* SP4: on offer is what somebody in town asks now */
        int n = 0, nreq = TQ_LOG ? talk_quest_log_count() : 0;
        if (nreq > TALK_QUEST_LOG_MAX) nreq = TALK_QUEST_LOG_MAX;
        for (q = 0; q < nreq; q++) list[nlist++] = (uint8_t)(TQ_ROW + q);        /* under way, newest talk first */
        side_askers(&ask);
        for (q = 0; q < story_side_count() && q < STORY_SIDE_MAX; q++) {
            int st = story_side_state(q);
            if (st != SIDE_LOCKED && (st != SIDE_OFFERED || side_asks(&ask, story_side_giver(q)))) all[n++] = (uint8_t)q;
        }
        for (q = 0; q < STORY_SIDE2_ROWS && n < LIST_MAX - (TQ_LOG ? TALK_QUEST_LOG_MAX : 0); q++)
            if (story_side2_visible(q) && (story_side2_state(q) >= 2 || side_asks(&ask, doomo_side_rows[q].giver)))
                all[n++] = (uint8_t)(SIDE2_ROW + q);
        for (c = 0; c < SIDE_CLASSES; c++)
            for (i = 0; i < n; i++) if (side_class(all[i]) == c && (!TQ_LOG || nlist < LIST_MAX)) list[nlist++] = all[i];
    } else if (tab == QT_ITEMS) {
        for (i = 1; i < ITEM_COUNT; i++) if (inv_count(i) > 0) item_ids[nitems++] = (uint8_t)i;
    } else if (tab == QT_TROPHIES) {
        ntrophies = story_trophies(doomo_side_rows, story_stry()->side2, trophy_ids, STORY_SIDE2_ROWS);
    }
}

/* tests: the open tab's rows (Side: an errand 0..48, or SIDE2_ROW + an S100..S217 row) */
int story_questlog_rows(const uint8_t **rows) { *rows = list; return nlist; }

static void ql_enter(int arg)
{
    tab = (arg >= 0 && arg < QT_COUNT) ? arg : 0;
    sel = top = 0;
    qt = 0;
    story_why_load();                          /* SP3: the "Why" is in the episode's pack */
    collect();
}

static int list_len(void)
{
    if (tab == QT_SIDE) return nside;
    if (tab == QT_ITEMS) return nitems;
    if (tab == QT_FRIENDS) return 12;
    if (tab == QT_TROPHIES) return ntrophies;
    return 0;
}

static void ql_update(void)
{
    int n = list_len(), vis = plat_screen_h() >= 200 ? 9 : 5;
    qt++;
    if (btn_pressed(BTN_B) || btn_pressed(BTN_START)) {
        audio_sfx(SFX_CANCEL);
        if (scene_depth() > 1) scene_pop(); else scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
        return;
    }
    if (btn_repeat(BTN_L | BTN_LEFT)) { tab = (tab + QT_COUNT - 1) % QT_COUNT; sel = top = 0; qt = 0; audio_sfx(SFX_CURSOR); collect(); }
    if (btn_repeat(BTN_R | BTN_RIGHT)) { tab = (tab + 1) % QT_COUNT; sel = top = 0; qt = 0; audio_sfx(SFX_CURSOR); collect(); }
    n = list_len();
    if (n > 0) {
        if (btn_repeat(BTN_UP)) { sel = (sel + n - 1) % n; audio_sfx(SFX_CURSOR); }
        if (btn_repeat(BTN_DOWN)) { sel = (sel + 1) % n; audio_sfx(SFX_CURSOR); }
        if (sel < top) top = sel;
        if (sel >= top + vis) top = sel - vis + 1;
    }
}

/* ---- tabs ---------------------------------------------------------------------- */
static int style_now(void)
{
    int m = story_map();
    return m == MAPID_HAHALAND_INVADED ? WIN_HELL : m == MAPID_HELLVILE ? WIN_DARK : WIN_CUTE;
}

/* A heading on the window itself. The title colour is made for the name plates: on a light window (white on pale
 * pink) nobody could read it. */
static uint8_t head_color(const UiStyle *st)
{
    return palette_luma(st->fill) > 128 ? st->outline : st->title;
}

/* The case board and other any-order goals use their original saved bits.
 * A street win only opens a Breach. Mark it with an arrow until the rescue.
 * Five rows fit below a two-line objective and its reason even on the 240x160 screen. */
typedef struct { const char *en, *es; } TaskLabel;
static const TaskLabel neighbours[] = {
    { "Steamy / pond", "Steamy / estanque" }, { "Hattie / open mic", "Hattie / escenario" },
    { "Grampy / tomatoes", "Grampy / tomates" }
};
static const TaskLabel evidence[] = {
    { "Sandwichy / taste test", "Sandwichy / sabores" },
    { "Ribbonetta / voices", "Ribbonetta / voces" },
    { "Bonejangles / photo", "Bonejangles / foto" },
    { "Cantor / bells at night", "Cantor / de noche" },
    { "Lulla / drawings", "Lulla / dibujos" }
};
static const TaskLabel rescues[] = {
    { "Plaza / Nana", "Plaza / Nana" }, { "Beach / Pip", "Playa / Pip" },
    { "Fun Fair", "Feria" }, { "Graveyard / Mayor", "Cementerio / alcalde" }
};
static const TaskLabel pumps[] = {
    { "Clinker", "Clinker" }, { "Ploddy", "Ploddy" }, { "Wheezle", "Wheezle" },
    { "Haze", "Haze" }, { "Thumpkin", "Thumpkin" }
};
static const TaskLabel favours[] = {
    { "Sootkin / flowers", "Sootkin / flores" }, { "Lady Smog / rite", "Lady Smog / rito" },
    { "Anvil / forge", "Anvil / forja" }
};
static const TaskLabel stalls[] = {
    { "Nana / cookies", "Nana / galletas" }, { "Wheezle / fishing", "Wheezle / pesca" },
    { "Shutterbug / photo", "Shutterbug / foto" }, { "Hattie / comedy", "Hattie / comedia" }
};

#define TASK_H (FONT_LINE + 1)
typedef struct { const TaskLabel *row; int n, mask, ready; } Tasks;

/* the open tasks of the current goal (n 0: it has no list) */
static Tasks tasks_now(void)
{
    static const Tasks none = { 0, 0, 0, 0 };
    Tasks t = none;
    int i, step = story_step();
    t.mask = step;
    switch (story_beat()) {
    case BEAT_C1_FRIENDS: t.row = neighbours; t.n = DOOMO_COUNTOF(neighbours); break;
    case BEAT_C2_WEIRD:
        if (step != 1 && step != 2) return none;
        t.mask = story_stry()->clues;
        t.row = evidence; t.n = DOOMO_COUNTOF(evidence); break;
    case BEAT_C3_NESTS:
        if (ch34_episode() != BEAT_EP3_3) return none;
        t.mask = story_stry()->nests;
        for (i = 0; i < STORY_NESTS; i++) t.ready |= story_flag(SF_NEST0 + i) << i;
        t.row = rescues; t.n = DOOMO_COUNTOF(rescues); break;
    case BEAT_C4_PRISONERS: t.row = pumps; t.n = DOOMO_COUNTOF(pumps); break;
    case BEAT_C4_HELP:
        if (ch34_episode() != BEAT_EP4_3 || !step) return none;
        t.mask = story_flag(SF_C4_SOOTKIN) | (story_flag(SF_C4_LADY_SMOG) << 1) |
                 (story_flag(SF_C4_RIVET_HOME) << 2);
        t.row = favours; t.n = DOOMO_COUNTOF(favours); break;
    case BEAT_C4_FESTIVAL: t.row = stalls; t.n = DOOMO_COUNTOF(stalls); break;
    default: return none;
    }
    return t;
}

static void draw_tasks(int x, int y, const UiStyle *st, const Tasks *t)
{
    int i;
    for (i = 0; i < t->n; i++, y += TASK_H) {
        int done = t->mask & (1 << i);
        plat_text(x, y, done ? STR_ICON_CHECK : (t->ready & (1 << i)) ? STR_ICON_ARROW_R : "-",
                  done ? PAL_UI_MINT_D : PAL_UI_GOLD);
        ui_text(x + 12, y, lang_get() == LANG_ES ? t->row[i].es : t->row[i].en, done ? st->text_dim : st->text);
    }
}

/* The Story tab, top down: the chapter, the episode, the goal, why (SP3), then the goal's open tasks or what you
 * have done in this chapter. The bar over the whole story shows when the rows under it still fit. */
static void draw_story(int x, int y, int w, int h, int style)
{
    static const char *const nice[BEAT_COUNT] = {
        "Arrived in HaHaland", "Met Mayor Giggs", "Got the house key", "Went home", "Hatched @E",
        "Met Pip", "Found Mr. Flops", "Cheered up Pip", "Made friends", "Delivered a cupcake",
        "Saw the purple fog", "Cloud Nine opened", "Folks got weird", "Steamy screamed",
        "Met Father Fuzz", "First exorcism", "Rivet's welding lesson", "The Vape Cellar",
        "The gate erupted", "Cleared the nests", "Cloud Nine Spire", "Crossed the Wall",
        "Met Hellvile", "Helped Hellvile", "The summit", "The festival", "The parade", "Free play!"
    };
    const UiStyle *st = ui_style(style);
    int ch = story_chapter(), b = story_beat(), i, last, yy, rows, rows_h, bottom = y + h + 8;   /* over the prompt bar */
    char buf[112], why[96];
    Tasks tk = tasks_now();
    if (ch == STORY_CH_DONE) doomo_snprintf(buf, sizeof(buf), "Epilogue: %s", story_chapter_title(ch));
    else doomo_snprintf(buf, sizeof(buf), "Chapter %d: %s", ch, story_chapter_title(ch));
    ui_text(x, y, buf, head_color(st));
    yy = y + FONT_LINE + 1;
    if (ch != STORY_CH_DONE) {
        int ep = story_episode();
        story_episode_heading(ep, 0, why, (int)sizeof(why));
        doomo_snprintf(buf, sizeof(buf), "%s: %s", why, lang_tr(story_episode_title(ep)));
        yy += ui_text_wrap(x, yy, w, buf, st->text_dim, 1) * FONT_LINE;
    }
    yy += 3;
    plat_text(x, yy, STR_ICON_STAR, PAL_UI_GOLD);
    yy += ui_text_wrap(x + 9, yy, w - 12, story_objective(), st->text, 1) * FONT_LINE + 1;
    if (story_why(why, (int)sizeof(why))[0]) {
        doomo_snprintf(buf, sizeof(buf), "%s %s", lang_tr("Why:"), why);
        yy += ui_text_wrap(x + 9, yy, w - 9, buf, st->text_dim, 1) * FONT_LINE;
    }
    yy += 3;
    last = b == BEAT_DONE ? b : b - 1;         /* the step you are on is the goal: not done, not in the list */
    for (rows = 0, i = 0; i <= last; i++) rows += story_beat_chapter(i) == ch;
    rows_h = tk.n ? tk.n * TASK_H : rows * FONT_LINE;
    if (yy + 11 + rows_h <= bottom) {          /* progress over the whole story */
        ui_bar(x, yy, w - 4, 6, b, BEAT_COUNT - 1, PAL_UI_PINK);
        yy += 11;
    }
    if (tk.n) { draw_tasks(x + 2, yy, st, &tk); return; }
    rows -= (bottom - yy) / FONT_LINE;         /* of a long list the last ones */
    for (i = 0; i <= last; i++) {
        if (story_beat_chapter(i) != ch || rows-- > 0) continue;
        story_fmt(buf, (int)sizeof(buf), nice[i]);
        plat_text(x + 2, yy, STR_ICON_CHECK, PAL_UI_MINT_D);
        ui_text(x + 11, yy, buf, st->text);
        yy += FONT_LINE;
    }
}

/* (S4) an S100+ row's state as a SIDE_* (on offer / under way / done) */
static int side_state_of(int e)
{
    int st;
    if (TQ_IS(e)) {                                      /* a Talk request: under way, or ready to hand in */
        TalkQuestRow r;
        return talk_quest_log_row(e - TQ_ROW, &r) && r.state == TQS_READY ? SIDE_READY : SIDE_ACTIVE;
    }
    if (e < SIDE2_ROW) return story_side_state(e);
    st = story_side2_state(e - SIDE2_ROW);
    return st == 2 ? SIDE_ACTIVE : st == 3 ? SIDE_DONE : SIDE_OFFERED;
}

/* (S4) an S100+ mission's kind: its first verb (the bit order of
 * core/tools/textpack.py VERBS; every mission talks, "talk" has no bit) */
static const char *side2_kind_name(int sid)
{
    static const char *const names[16] = {
        "Fetch", "Deliver", "Find", "Photo", "Fight", "Exorcism", "Weld", "Pet",
        "Minigame", "Fishing", "Cooking", "Music", "Housing", "Creator", "Escort", "Timing"
    };
    unsigned v = doomo_side_rows[sid].verbs;
    int k = 0;
    if (!v) return "Talk";
    while (!(v & 1u)) { v >>= 1; k++; }
    return names[k & 15];
}

static void draw_side(int x, int y, int w, int h, int style)
{
    const UiStyle *st = ui_style(style);
    int vis = plat_screen_h() >= 200 ? 9 : 5, i, list_h;
    char buf[64];
    if (!nside) {
        ui_text_wrap(x, y + 10, w, "No side quests yet. Look for a ? over somebody's head. A purple ? is part of the mystery!", st->text, 1);
        return;
    }
    list_h = vis * 11;
    for (i = top; i < nside && i < top + vis; i++) {
        int q = side_ids[i], s = side_state_of(q), yy = y + (i - top) * 11;
        const char *icon = s == SIDE_DONE ? STR_ICON_CHECK : s == SIDE_READY ? STR_ICON_HEART : s == SIDE_ACTIVE ? STR_ICON_STAR : "?";
        if (i == sel) {
            ui_round_rect(x - 2, yy - 1, w, 10, 3, st->accent);
            ui_cursor(x - 6, yy + 3);
        }
        plat_text(x, yy, icon, s == SIDE_DONE ? PAL_UI_MINT_D : s == SIDE_READY ? PAL_UI_RED :
                  is_thread(q) ? OWFX_THREAD_COL : PAL_UI_GOLD);
        if (TQ_IS(q)) {
            TalkQuestRow r;
            doomo_snprintf(buf, sizeof(buf), "%s", talk_quest_log_row(q - TQ_ROW, &r) ? r.goal : "?");
        } else
        doomo_snprintf(buf, sizeof(buf), "%s", q >= SIDE2_ROW ? story_side2_title(q - SIDE2_ROW) : story_side_title(q));
        ui_text(x + 9, yy, buf, s == SIDE_DONE ? st->text_dim : st->text);
    }
    ui_scroll_arrows(x + w - 6, y - 2, y + list_h - 6, top > 0, top + vis < nside);
    /* details */
    if (sel < nside) {
        int q = side_ids[sel], s = side_state_of(q), dy = y + list_h + 4;
        TalkQuestRow tr;
        int g, tq = TQ_IS(q) && talk_quest_log_row(q - TQ_ROW, &tr);
        const DoomoResident *gr;
        const char *kind;
        char tq_hint[40];
        if (TQ_IS(q) && !tq) return;
        g = tq ? tr.giver : q >= SIDE2_ROW ? (int)doomo_side_rows[q - SIDE2_ROW].giver : story_side_giver(q);
        gr = town_res(g);
        kind = tq ? "Request" : is_thread(q) ? "Mystery" : q >= SIDE2_ROW ? side2_kind_name(q - SIDE2_ROW) : story_side_kind_name(story_side_kind(q));
        if (tq) doomo_snprintf(tq_hint, sizeof(tq_hint), "Reward H$%d. %d day%s left.", tr.reward, tr.days, tr.days == 1 ? "" : "s");
        plat_rect(x, dy - 2, w - 4, 1, st->outline);
        ui_portrait(x, dy + 1, g, 1, s == SIDE_DONE ? EXPR_HAPPY : EXPR_NEUTRAL);
        doomo_snprintf(buf, sizeof(buf), "%s (%s)", gr ? gr->name : "?", kind);
        ui_text(x + PORTRAIT_W + 9, dy + 2, buf, head_color(st));        /* the frame is 6 px wider than the picture */
        ui_text_wrap(x + PORTRAIT_W + 9, dy + 12, w - PORTRAIT_W - 11,
                     s == SIDE_DONE ? "All done! Thank you!" : s == SIDE_READY ? "Done! Go back and tell them." :
                     tq ? tq_hint : q >= SIDE2_ROW ? story_side2_hint(q - SIDE2_ROW) : story_side_hint(q), st->text, 1);
        (void)h;
    }
}

static void draw_items(int x, int y, int w, int h, int style)
{
    const UiStyle *st = ui_style(style);
    int vis = plat_screen_h() >= 200 ? 9 : 5, i;
    char buf[48];
    if (!nitems) { ui_text(x, y + 10, "Your bag is empty!", st->text); return; }
    for (i = top; i < nitems && i < top + vis; i++) {
        int it = item_ids[i], yy = y + (i - top) * 11;
        char icon[2] = { (char)doomo_items[it].icon, 0 };
        if (i == sel) { ui_round_rect(x - 2, yy - 1, w, 10, 3, st->accent); ui_cursor(x - 6, yy + 3); }
        plat_text(x, yy, icon[0] ? icon : STR_ICON_STAR, PAL_UI_GOLD);
        doomo_snprintf(buf, sizeof(buf), "%s", doomo_items[it].name);
        ui_text(x + 9, yy, buf, st->text);
        doomo_snprintf(buf, sizeof(buf), "x%d", inv_count(it));
        ui_text(x + w - 8 - ui_text_width(buf), yy, buf, st->text_dim);
    }
    ui_scroll_arrows(x + w - 6, y - 2, y + vis * 11 - 6, top > 0, top + vis < nitems);
    if (sel < nitems) {
        int dy = y + vis * 11 + 4;
        plat_rect(x, dy - 2, w - 4, 1, st->outline);
        ui_text_wrap(x, dy + 2, w - 4, doomo_items[item_ids[sel]].desc, st->text, 1);
    }
    (void)h;
}

static void draw_map(int x, int y, int w, int h, int style)
{
    const UiStyle *st = ui_style(style);
    int s = (h >= 140 && w >= 140) ? 2 : 1, mw = doomo_map.w * s, mh = doomo_map.h * s;
    int mx = x + (w - mw) / 2, my = y + 2;
    const char *t = map_title(story_map());
    char goal[48], buf[64];
    int threads;
    if (mh > h - 32) { s = 1; mw = doomo_map.w; mh = doomo_map.h; mx = x + (w - mw) / 2; }
    threads = owfx_minimap(mx, my, s, story_map());
    ui_text_center(x + w / 2, my + mh + 4, t && t[0] ? t : "", head_color(st));
    /* (clarity C7) the goal by name, and where SELECT shows this map while walking */
    if (story_goal_place(goal, (int)sizeof(goal))[0]) {
        doomo_snprintf(buf, sizeof(buf), STR_ICON_STAR " Goal: %s", goal);
        if (ui_text_width(buf) > w) doomo_snprintf(buf, sizeof(buf), "Goal: %s", goal);
        ui_text_center(x + w / 2, my + mh + 4 + FONT_LINE, buf, st->text);
    }
    ui_text_center(x + w / 2, my + mh + 4 + 2 * FONT_LINE, "SEL while walking: mini-map", st->text_dim);
    if (mx > x + 50) {
        /* the legend draws the markers the map uses */
        ui_star(x + 3, y + 7, 3, PAL_UI_GOLD);
        ui_text(x + 9, y + 4, "goal", st->text);
        owfx_you_marker(x + 3, y + 17, 1, doomo_frame_count());
        ui_text(x + 9, y + 14, "you", st->text);
        if (threads) {                                      /* SP4: somebody here has a piece of the mystery */
            owfx_thread_dot(x + 3, y + 27, 1);
            ui_text(x + 9, y + 24, "mystery", st->text);
        }
    }
}

static void draw_friends(int x, int y, int w, int h, int style)
{
    static const int16_t cast[12] = { ID_MAYOR, ID_NANA, ID_PIP, ID_FUZZ, ID_RIVET, ID_BLOOM,
                                      ID_VEX, ID_LULLA, ID_MOTHER_NOX, ID_SOOTKIN, ID_ANVIL, ID_TALLYWORN };
    const UiStyle *st = ui_style(style);
    int i, cols = w >= 260 ? 6 : 4, cw = w / cols, rows = (12 + cols - 1) / cols;
    char buf[48];
    doomo_snprintf(buf, sizeof(buf), STR_ICON_HEART " Hillvile %d  " STR_ICON_HEART " Hellvile %d",
                   story_friend_count(0), story_friend_count(1));
    ui_text(x, y, buf, st->text);
    for (i = 0; i < 12; i++) {
        int cx = x + (i % cols) * cw, cy = y + 12 + (i / cols) * ((h - 14) / rows);
        const DoomoResident *r = town_res(cast[i]);
        const DoomoImage *im;
        int met = r && r->level > 0;
        if (!r) continue;
        im = bodyspr_image_ui(cast[i], 0, 0);   /* S3-2: one a few ticks, never five at once */
        if (i == sel) ui_round_rect(cx, cy, cw - 2, (h - 14) / rows - 2, 3, st->accent);
        if (im) plat_image(cx + (cw - BODYSPR_W) / 2, cy + 2, im, 1, met ? 0 : IMG_SILHOUETTE, st->text_dim);
        ui_text_center(cx + cw / 2, cy + BODYSPR_H + 4, met ? r->name : "???", met ? st->text : st->text_dim);
    }
}

/* S2 (R8): one row per trophy; the selected one shows its mission */
static void draw_trophies(int x, int y, int w, int h, int style)
{
    const UiStyle *st = ui_style(style);
    int vis = plat_screen_h() >= 200 ? 9 : 5, i;
    char buf[64];
    doomo_snprintf(buf, sizeof(buf), STR_ICON_STAR " %d %s", ntrophies, ntrophies == 1 ? "trophy" : "trophies");
    ui_text(x, y, buf, st->text);
    if (!ntrophies) {
        ui_text_wrap(x, y + 14, w, "No trophies yet. Every side mission you finish puts one on your shelf!",
                     st->text, 1);
        return;
    }
    y += 12;
    for (i = top; i < ntrophies && i < top + vis; i++) {
        const StorySideRow *r = &doomo_side_rows[trophy_ids[i]];
        int yy = y + (i - top) * 11;
        if (i == sel) { ui_round_rect(x - 2, yy - 1, w, 10, 3, st->accent); ui_cursor(x - 6, yy + 3); }
        plat_text(x, yy, STR_ICON_STAR, PAL_UI_GOLD);
        if (txt_get(r->trophy, buf, (int)sizeof(buf)) < 0) buf[0] = 0;
        ui_text(x + 9, yy, buf, st->text);
    }
    ui_scroll_arrows(x + w - 6, y - 2, y + vis * 11 - 6, top > 0, top + vis < ntrophies);
    if (sel < ntrophies) {
        const StorySideRow *r = &doomo_side_rows[trophy_ids[sel]];
        char t[64];
        int dy = y + vis * 11 + 4;
        if (txt_get(r->title, t, (int)sizeof(t)) < 0) t[0] = 0;
        doomo_snprintf(buf, sizeof(buf), "S%d %s", 100 + r->sid, t);
        plat_rect(x, dy - 2, w - 4, 1, st->outline);
        ui_text_wrap(x, dy + 2, w - 4, buf, st->text_dim, 1);
    }
    (void)h;
}

static void ql_draw(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), style = style_now();
    int x = 6, y = 22, w = sw - 12, h = sh - 30;
    if (plat_draw_skipped()) return;
    ui_backdrop(style, qt);
    if (!ui_window_pop(x, y, w, h, style, (int)qt + 12)) return;
    ui_tabs(x + 4, y - 14, sw >= 300 ? tab_names : tab_names_narrow, QT_COUNT, tab, style);
    switch (tab) {
    case QT_STORY: draw_story(x + 10, y + 8, w - 20, h - 24, style); break;
    case QT_SIDE: draw_side(x + 10, y + 8, w - 20, h - 24, style); break;
    case QT_ITEMS: draw_items(x + 10, y + 8, w - 20, h - 24, style); break;
    case QT_MAP: draw_map(x + 10, y + 6, w - 20, h - 22, style); break;
    case QT_FRIENDS: draw_friends(x + 10, y + 8, w - 20, h - 24, style); break;
    case QT_TROPHIES: draw_trophies(x + 10, y + 8, w - 20, h - 24, style); break;
    default: break;
    }
    ui_hint(STR_ICON_ARROW_L STR_ICON_ARROW_R " Tabs  " STR_ICON_B " Back", style);
}

const DoomoScene SCENE_QUESTLOG = {
    "QUESTLOG", ql_enter, NULL, ql_update, ql_draw, 0
};
