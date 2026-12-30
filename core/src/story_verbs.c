/* story_verbs.c - the side-mission verbs and the story minigame shell
 * (owner: S2; docs/design/story/SPEC.md sec.7 S2, C12, C14; story_final.md
 * sec.14 verbs; the language is in docs/STORY_ENGINE.md).
 *
 * VERBS (`verb KIND [WHO] [cell=x,y] [map=hill|hell|park] [fragile]
 * then=SCRIPT` in a script): one runs at a time on the overworld while the
 * VM stays free, so the plot can still talk; when it ends, SCRIPT runs with
 * v1 = the result. An escort and a find end in the town `map` names, or in
 * the one they began in.
 *
 *   escort   WHO follows you to `cell`; they wait when you get ahead, and
 *            are lost if you leave them far behind for too long (1 / 0)
 *   find     walk onto the hidden `cell`; the HUD says warmer / colder
 *            as you get closer (1)
 *   photo    press A with WHO in front of you, 2-6 cells away: 2 framed
 *            (centred on your line of sight), 1 in the frame, 0 nothing
 *            (try again). `cell` is where the picture is to be taken: they
 *            go there while you do not look (story_side.c verb_cast()), or
 *            come on foot when you are there first
 *   deliver  carry something to WHO: you walk slower; `fragile` also
 *            spills when you run (2 perfect, 1 delivered with spills)
 *
 * The minigame shell SCENE_STORY_MG is story_mg.c.
 *
 * Story group code on the PS1 (the name matches the story regex): every
 * entry point is called from SCENE_STORY.
 */
#include "story_int.h"
#include "overworld_int.h"
#include "doomo/camfx.h"

static int iabs(int v) { return v < 0 ? -v : v; }

/* ---- the rules (pure; tests) ---------------------------------------------------------- */
/* frames and distances live here, in one table (SPEC risk 6: no literal
 * timing in story code outside tables) */
static const struct {
    uint8_t escort_wait, escort_far;      /* cells: the follower waits / is falling behind */
    uint8_t escort_lost_ticks;            /* ticks far behind before they are lost      */
    uint8_t photo_near, photo_far;        /* cells                                       */
    uint8_t heat_hot, heat_warm, heat_cool;   /* cells (max of |dx|, |dy|)               */
    uint8_t walk_q8, fragile_q8;          /* walking speed while delivering              */
} VT = { 3, 9, 150, 2, 6, 2, 5, 9, 200, 160 };

int story_escort_judge(int dist_cells, int far_ticks)
{
    if (far_ticks >= VT.escort_lost_ticks) return ESC_LOST;
    if (dist_cells > VT.escort_far) return ESC_FAR;
    if (dist_cells > VT.escort_wait) return ESC_WAIT;
    return ESC_FOLLOW;
}

/* facing 0 down 1 left 2 right 3 up (the overworld's) */
int story_photo_judge(int px, int py, int facing, int tx, int ty)
{
    static const int8_t fx[4] = { 0, -1, 1, 0 }, fy[4] = { 1, 0, 0, -1 };
    int f = facing & 3, along = (tx - px) * fx[f] + (ty - py) * fy[f];
    int side = fx[f] ? ty - py : tx - px;
    if (side < 0) side = -side;
    if (along < VT.photo_near || along > VT.photo_far) return 0;
    if (side * 2 > along) return 0;                 /* outside the ~53 deg frame */
    return side == 0 ? 2 : 1;
}

int story_find_heat(int dx, int dy)
{
    int d;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    d = dx > dy ? dx : dy;
    if (d == 0) return 4;                            /* found                     */
    if (d <= VT.heat_hot) return 3;
    if (d <= VT.heat_warm) return 2;
    if (d <= VT.heat_cool) return 1;
    return 0;
}

/* ---- the running verb ----------------------------------------------------------------- */
static struct {
    uint8_t  kind, live, heat, spills, ran;
    int16_t  who;
    uint8_t  cx, cy, fragile, town;       /* town: VERB_TOWN_* of the cell               */
    uint16_t then, far_t, t;
} V;

static int follower(void) { return V.who >= 0 ? ownpc_find(V.who) : -1; }

static int town_here(void)
{
    int m = map_current_id();
    return m == MAPID_HAHALAND || m == MAPID_HAHALAND_INVADED ? VERB_TOWN_HILL :
           m == MAPID_HELLVILE ? VERB_TOWN_HELL : m == MAPID_PARK_UNITED ? VERB_TOWN_PARK : VERB_TOWN_ANY;
}

static const char *town_name(void)
{
    return map_title(V.town == VERB_TOWN_HELL ? MAPID_HELLVILE : V.town == VERB_TOWN_PARK ? MAPID_PARK_UNITED : MAPID_HAHALAND);
}

/* somebody within two cells of where the script wants them */
int story_verb_near_cell(int k)
{
    return iabs((int)(ow_npcs[k].x / OW_CELL) - V.cx) <= 2 && iabs((int)(ow_npcs[k].y / OW_CELL) - V.cy) <= 2;
}

static int at_place(int k) { return !(V.cx | V.cy) || story_verb_near_cell(k); }

void story_verb_beside(int *cx, int *cy)
{
    static const int8_t side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int px, py, i;
    ow_player_cell(&px, &py);
    *cx = px;
    *cy = py;
    for (i = 0; i < 4; i++)
        if (ow_walkable_cell(px + side[i][0], py + side[i][1], ow_floor_h(px, py))) {
            *cx = px + side[i][0];
            *cy = py + side[i][1];
            return;
        }
}

static void verb_end(int result)
{
    uint16_t then = V.then;
    V.live = 0;
    if (then) story_conv_arg(then, 0, result);
    ow_refresh_cast();
}

void story_verb_begin(int kind, int who, int arg, int then)
{
    memset(&V, 0, sizeof(V));
    V.kind = (uint8_t)kind;
    V.who = (int16_t)who;
    V.cx = (uint8_t)(arg & 63);
    V.cy = (uint8_t)((arg >> 8) & 63);
    V.town = (uint8_t)((arg >> VERB_ARG_TOWN) & 3);
    if (!V.town) V.town = (uint8_t)town_here();
    V.fragile = (uint8_t)((arg & VERB_ARG_FRAGILE) != 0);
    V.then = (uint16_t)then;
    V.heat = 0xFF;
    if (kind < 0 || kind >= VERB_COUNT) return;
    V.live = 1;
    if (story_debug_autowin_on() == 1) {             /* scripted playthroughs */
        verb_end(kind == VERB_PHOTO || kind == VERB_DELIVER ? 2 : 1);
        return;
    }
    if (kind == VERB_ESCORT && follower() < 0) {
        int cx, cy;
        story_verb_beside(&cx, &cy);
        ownpc_cast(who, cx | (cy << 8), NPCF_MAIN | OWC_GUEST);
    } else if (kind == VERB_ESCORT) {
        ownpc_lend(who);
    } else if ((kind == VERB_PHOTO || kind == VERB_DELIVER) && (follower() < 0 || !at_place(follower()))) {
        ow_refresh_cast();                           /* side_cast() puts them where the script said */
    }
    audio_sfx(SFX_SELECT);
}

int story_verb_active(void) { return V.live ? V.kind : -1; }

/* --- S4: the overworld keeps a verb's resident on the map (story_side.c
 * side_cast re-places them after every cast refresh) --- */
int story_verb_who(int *cx, int *cy)
{
    *cx = V.cx;
    *cy = V.cy;
    return V.live && V.kind != VERB_FIND ? V.who : -1;
}
/* --- end S4 --- */

/* (clarity C7) While a verb runs, the HUD line is the verb's ("Bring it to Nana"), so the goal arrow and the
 * quest log's "Goal:" follow the verb too (they pointed at the plot's goal, away from the person to bring it
 * to). The find verb has no arrow: warmer / colder is its compass, an arrow would give the cell away. */
int story_verb_target(int *map_id, int *cx, int *cy)
{
    int k, m = -1, x = 0, y = 0, id = -1;
    if (!V.live) return -2;
    if (V.kind == VERB_ESCORT) {
        if (V.town == town_here()) {
            m = map_current_id();
            x = V.cx;
            y = V.cy;
        }
    } else if (V.kind == VERB_DELIVER || V.kind == VERB_PHOTO) {
        k = follower();
        if (k >= 0) {                                  /* on this map: where they stand now */
            m = map_current_id();
            x = (int)(ow_npcs[k].x / OW_CELL);
            y = (int)(ow_npcs[k].y / OW_CELL);
            id = V.who;
            if (V.kind == VERB_PHOTO && !at_place(k)) {        /* or where the picture is to be taken */
                x = V.cx;
                y = V.cy;
                id = -1;
            }
        }
    }
    if (map_id) *map_id = m;
    if (cx) *cx = x;
    if (cy) *cy = y;
    return id;
}

void story_verb_cancel(void) { V.live = 0; }

/* You are where the picture is to be taken and they are not: they come, on foot if there is a way. */
static void photo_tick(int px, int py)
{
    int k = follower(), cx = V.cx, cy = V.cy;
    if (k < 0 || at_place(k) || V.town != town_here() || iabs(px - cx) > 4 || iabs(py - cy) > 4) { V.far_t = 0; return; }
    if (++V.far_t < 20) return;
    V.far_t = 0;
    if (ownpc_come(V.who, cx, cy)) return;
    if (px == cx && py == cy) story_verb_beside(&cx, &cy);
    ownpc_cast(V.who, cx | (cy << 8), NPCF_FIXED | OWC_GUEST);
    ownpc_act(V.who, NACT_HOP, 0);
    ownpc_act(V.who, NACT_EMOTE, EMO_BANG);
}

void story_verbs_tick(void)
{
    int px, py;
    if (!V.live) return;
    ow_player_cell(&px, &py);
    V.t++;
    if (V.kind == VERB_ESCORT) {
        int k = follower(), nx, ny, d, s;
        if (k < 0) { verb_end(0); return; }
        nx = (int)(ow_npcs[k].x / OW_CELL);
        ny = (int)(ow_npcs[k].y / OW_CELL);
        d = DOOMO_MAX(iabs(nx - px), iabs(ny - py));
        V.far_t = (uint16_t)(d > VT.escort_far ? V.far_t + 1 : 0);
        s = story_escort_judge(d, V.far_t);
        if (s == ESC_LOST) {
            ui_toast(STR_ICON_HEART " You lost them...");
            verb_end(0);
            return;
        }
        /* the follower walks to the cell behind you (re-aimed twice a second) */
        if (s == ESC_FOLLOW && d > 1 && (V.t & 15) == 0) ownpc_act(V.who, NACT_WALK_TO, px | (py << 8));
        if (s == ESC_FAR && (V.t & 63) == 0) ui_toast("Wait up! (they're falling behind)");
        if (V.town == town_here() && iabs(nx - V.cx) <= 1 && iabs(ny - V.cy) <= 1 && d <= VT.escort_wait) {
            ui_toast(STR_ICON_CHECK " Made it!");
            verb_end(1);
        }
    } else if (V.kind == VERB_PHOTO) {
        photo_tick(px, py);
    } else if (V.kind == VERB_DELIVER && V.fragile) {
        if (btn_down(BTN_B) && (btn_down(BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN))) {
            if (!V.ran) {
                V.ran = 1;
                V.spills++;
                audio_sfx_synth(SFX_BOING);
                ui_toast("Careful! It's fragile!");
            }
        } else {
            V.ran = 0;
        }
    }
}

void story_verbs_cell(int cx, int cy)
{
    int h;
    if (!V.live || V.kind != VERB_FIND) return;
    if (V.town != town_here()) { V.heat = 0xFF; return; }
    h = story_find_heat(cx - V.cx, cy - V.cy);
    if (h == 4) {
        audio_sfx(SFX_SPARKLE);
        ui_toast(STR_ICON_SPARK " Found it!");
        verb_end(1);
        return;
    }
    if (h != V.heat) {
        static const char *const msg[4] = { "Cold...", "Getting warmer...", "Warmer!", "Hot! It's right here somewhere!" };
        if (V.heat != 0xFF) ui_toast(msg[h]);
        V.heat = (uint8_t)h;
    }
}

int story_verbs_press_a(void)
{
    int px, py, k, r;
    if (!V.live || V.kind != VERB_PHOTO) return 0;
    ow_player_cell(&px, &py);
    k = follower();
    if (k < 0 || !at_place(k)) return 0;
    /* only with the subject on screen: elsewhere A talks and opens doors */
    if (iabs((int)(ow_npcs[k].x / OW_CELL) - px) > VT.photo_far + 2 ||
        iabs((int)(ow_npcs[k].y / OW_CELL) - py) > VT.photo_far + 2) return 0;
    r = story_photo_judge(px, py, ow_player_facing(), (int)(ow_npcs[k].x / OW_CELL), (int)(ow_npcs[k].y / OW_CELL));
    audio_sfx_synth(SFX_SHWIP);
    camfx_flash(PAL_WHITE, 10, 4);
    if (!r) {
        ui_toast("*click* ...just a picture of the sky.");
        return 1;
    }
    ui_toast(r == 2 ? STR_ICON_STAR " Perfectly framed!" : STR_ICON_CHECK " Got the shot!");
    verb_end(r);
    return 1;
}

int story_verbs_npc(int id)
{
    if (!V.live || V.kind != VERB_DELIVER || id != V.who) return 0;
    audio_sfx(SFX_HAPPY);
    ui_toast(V.spills ? STR_ICON_CHECK " Delivered! (a little spilled)" : STR_ICON_STAR " Delivered perfectly!");
    verb_end(V.spills ? 1 : 2);
    return 1;
}

int story_verbs_walk_q8(void)
{
    if (!V.live || V.kind != VERB_DELIVER) return 256;
    return V.fragile ? VT.fragile_q8 : VT.walk_q8;
}

const char *story_verbs_objective(void)
{
    static char buf[64];
    const DoomoResident *r;
    const char *where;
    if (!V.live) return NULL;
    r = town_res(V.who);
    /* (clarity C7) every line says where: "arrow" while the goal arrow points at the place or the person
     * (story_verb_target), else the map they live on; the find verb's compass is warmer / colder. Two pill
     * lines at 240x160 with an 11-letter name (test_clarity_cl6.c) */
    where = follower() >= 0 ? "arrow" : map_title(V.who >= 0 && RES_DISTRICT(V.who) ? MAPID_HELLVILE : MAPID_HAHALAND);
    switch (V.kind) {
    case VERB_ESCORT:
        if (V.town != town_here()) doomo_snprintf(buf, sizeof(buf), "Walk %s to %s (stay close!)", r ? r->name : "them", town_name());
        else doomo_snprintf(buf, sizeof(buf), "Walk %s there (arrow, stay close!)", r ? r->name : "them");
        break;
    case VERB_FIND:
        if (V.town != town_here()) doomo_snprintf(buf, sizeof(buf), "Find it! (in %s)", town_name());
        else doomo_snprintf(buf, sizeof(buf), "Find it! %s", V.heat == 3 ? "(hot!)" : V.heat == 2 ? "(warmer)" :
                            V.heat == 1 ? "(getting warmer)" : "(look around: hot / cold)");
        break;
    case VERB_PHOTO:
        doomo_snprintf(buf, sizeof(buf), "Photo of %s (%s): step back, A", r ? r->name : "them", where);
        break;
    default:
        doomo_snprintf(buf, sizeof(buf), "Bring it to %s (%s%s)", r ? r->name : "them", where, V.fragile ? ", don't run!" : "");
        break;
    }
    return buf;
}
