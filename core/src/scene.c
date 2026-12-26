/* scene.c - the scene stack and the scene registry (owner: foundation).
 *
 * Changes take effect immediately (enter/leave run inside the call) and
 * swallow the rest of the tick's input, so a press that opens a screen
 * never also activates something on it. Overlay scenes (modals) draw the
 * scenes below them first.
 */
#include <string.h>
#include "doomo/scene.h"
#include "doomo/ui.h"
#include "doomo/scenes.h"
#include "doomo/input.h"
#include "doomo/platform.h"
#include "doomo/plat_ext.h"
#include "doomo/options_store.h"
#include "doomo/town.h"
#include "doomo/story.h"
#include "doomo/portrait.h"
#include "doomo/tips.h"
#include "fp_int.h"

typedef struct {
    const DoomoScene *s;
    uint32_t ticks;
} SceneSlot;

static SceneSlot stack[SCENE_STACK_MAX];
static int depth;

/* (ps1 overlays) weak defaults: the code of every scene is always there */
__attribute__((weak)) int plat_scene_code(const DoomoScene *s) { (void)s; return 0; }
__attribute__((weak)) void plat_scene_code_end(int token) { (void)token; }
__attribute__((weak)) void plat_scene_push_after_call(const DoomoScene *s, int arg) { scene_push(s, arg); }
__attribute__((weak)) void plat_code_part(int part) { (void)part; }   /* H4: scene.h */

static void call_enter(const DoomoScene *s, int arg)
{
    int t;
    if (!s->enter) return;
    t = plat_scene_code(s);
    s->enter(arg);
    plat_scene_code_end(t);
}

static void call_leave(const DoomoScene *s)
{
    int t;
    if (!s || !s->leave) return;
    t = plat_scene_code(s);
    s->leave();
    plat_scene_code_end(t);
}

const DoomoScene *const doomo_all_scenes[] = {
    &SCENE_BOOT, &SCENE_CONFIRM, &SCENE_TEXT_ENTRY, &SCENE_DIALOG,
    &SCENE_UI_GALLERY,
    &SCENE_TITLE, &SCENE_NEW_ISLAND, &SCENE_ISLAND, &SCENE_APARTMENTS,
    &SCENE_ROSTER, &SCENE_RESIDENT, &SCENE_SHOP, &SCENE_GRAVEYARD,
    &SCENE_NEWS, &SCENE_OPTIONS, &SCENE_SAVELOAD,
    &SCENE_UNLOCKS, &SCENE_PICKER,
    &SCENE_CREATOR,
    &SCENE_EXORCISM, &SCENE_PET,
    &SCENE_COMBAT, &SCENE_WORKSHOP, &SCENE_WELD_GAME, &SCENE_ARENA,
    &SCENE_STORY, &SCENE_QUESTLOG, &SCENE_CUTSCENE, &SCENE_CREDITS,
    &SCENE_MG_CATCH, &SCENE_MG_WHACK, &SCENE_MG_DODGE, &SCENE_MG_GALLERY,
    &SCENE_MG_DERBY, &SCENE_MG_MEMORY, &SCENE_MG_WHEEL,
    &SCENE_CONCERT, &SCENE_DREAM,
    &SCENE_STUDIO,
    &SCENE_LIBRARY, &SCENE_LIB_BESTIARY, &SCENE_LIB_ALMANAC, &SCENE_LIB_WEAPONS,
    &SCENE_LIB_ITEMS, &SCENE_LIB_TROPHIES, &SCENE_LIB_JUKEBOX, &SCENE_LIB_GALLERY,
    &SCENE_LIB_HELP,                                                  /* CL4 */
    &SCENE_FISHING, &SCENE_COOKING,
    &SCENE_LEVEL_SELECT, &SCENE_BREACH, &SCENE_ARENA_MODE,
    /* --- S0: story + house scenes (SPEC sec.4, C14) --- */
    &SCENE_HOME, &SCENE_HOME_MART, &SCENE_STORY_MG, &SCENE_STORY_TIMING,
    /* --- end S0 --- */
    /* --- K0: life sim / play-as / endings / settings (LIFESIM_PLAN R5) --- */
    &SCENE_FAMILY, &SCENE_PLAYAS, &SCENE_ENDING_CARD, &SCENE_MSLOT, &SCENE_LANG_PICK,
    &SCENE_SECURITY_CODE,
#ifdef DOOMO_HAS_TALK
    &SCENE_TALK,
#endif
    /* --- end K0 --- */
    NULL
};

static int name_eq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

const DoomoScene *scene_by_name(const char *name)
{
    int i;
    if (!name) return NULL;
    if (name[0] == 'S' && name[1] == 'C' && name[2] == 'E' && name[3] == 'N' &&
        name[4] == 'E' && name[5] == '_')
        name += 6;
    for (i = 0; doomo_all_scenes[i]; i++)
        if (doomo_all_scenes[i]->name && name_eq(doomo_all_scenes[i]->name, name))
            return doomo_all_scenes[i];
    return NULL;
}

static void log_scene(const char *what, const DoomoScene *s)
{
    char buf[64];
    int i = 0;
    const char *p = what;
    while (*p && i < 40) buf[i++] = *p++;
    p = s && s->name ? s->name : "?";
    while (*p && i < 63) buf[i++] = *p++;
    buf[i] = 0;
    plat_log(buf);
}

/* ---- the page under a dialogue box (docs/GBA.md "The page under a speech box") --------------------------------
 * SP5's held dialogue backdrop (overworld.c dh_*, plat_hold_band) for the menu pages: while a dialogue box is up,
 * the page under it does not update, and only its idle motion (cursor, tab bob, portrait, backdrop drift) would
 * move. It is drawn in full once for each line, with the box in place. Then both pages keep it, each frame puts
 * back the band the box draws in, and only the box is drawn. Anything else that moves draws in full. */
#if defined(DOOMO_PLATFORM_PS1)
#define under_reset() ((void)0)
#else
static uint8_t un_st;                /* 0 off, 1 the band was kept on the frame just drawn, 2 held */
static int16_t un_top;               /* the band's top row as kept */
static uint16_t un_line;             /* the dialogue line it was kept for */
static uint8_t un_job;               /* a face was still being drawn then: once more when it is done */
static uint32_t un_money;            /* the purse on it */
static PlatBand un_band;
static uint32_t un_frame;            /* doomo_frame_count() of the last draw */
#if defined(DOOMO_PLATFORM_GBA)
static uint8_t un_on = 1;
#else
static uint8_t un_on;
#endif

int scene_under_hold_enable(int on)
{
    int was = un_on;
    if (on >= 0) un_on = (uint8_t)(on != 0);
    return was;
}

/* the stack changed, which released the platform's hold itself */
static void under_reset(void)
{
    if (un_st) plat_hold_band(PLAT_BAND_DROP, NULL);
    un_st = 0;
}

static void under_off(void)
{
    if (un_st == 2) plat_hold_frame(0);
    under_reset();
}

static int under_still(PlatBand *b)
{
    UiDialogTop top;
    int y, x0, y0, x1, y1;
    const DoomoScene *s;
    if (!un_on || depth < 2 || stack[depth - 1].s != &SCENE_DIALOG) return 0;
    s = stack[depth - 2].s;
    if (s != &SCENE_RESIDENT && s != &SCENE_FAMILY) return 0;
    if (!ui_dialog_active() || ui_toast_pending() || tip_active() || fp_money_flashing()) return 0;
    if (!ui_dialog_band(&y, &x0, &y0, &x1, &y1) || !ui_dialog_top(&top)) return 0;
    b->y_need = (int16_t)y;
    b->y_want = (int16_t)y;
    b->cx0 = (int16_t)x0;
    b->cy0 = (int16_t)y0;
    b->cx1 = (int16_t)x1;
    b->cy1 = (int16_t)y1;
    ui_dialog_band_more(b);
    if (un_st && top.serial != un_line) return 0;           /* a line's callback may have changed the page */
    if (un_st && ((un_job && !portrait_job_on()) || doomo_town.money != un_money)) return 0;
    un_line = top.serial;
    return 1;
}

/* before the page is drawn. 1: it is on screen already, draw only the box */
static int under_held(void)
{
    PlatBand b;
    uint32_t f = doomo_frame_count();
    int ok;
    if (un_st && un_frame + 1 != f) under_off();
    un_frame = f;
    if (!un_st) return 0;
    if (plat_draw_skipped()) return 1;
    ok = under_still(&b) && b.y_need >= un_top && memcmp(&b.cx0, &un_band.cx0, sizeof(b) - 2 * sizeof(b.cx0)) == 0;
    if (ok) ok = un_st == 1 ? plat_hold_frame(2) : plat_hold_frame(4);
    if (ok && plat_hold_band(PLAT_BAND_RESTORE, &un_band)) {
        un_st = 2;
        return 1;
    }
    under_off();
    return 0;
}

/* after the page, before the box */
static void under_keep(void)
{
    PlatBand b;
    int top;
    if (un_st || plat_draw_skipped() || !under_still(&b)) return;
    if (!fp_pictures_ready()) return;
    top = plat_hold_band(PLAT_BAND_SAVE, &b);
    if (top < 0) return;
    un_st = 1;
    un_money = doomo_town.money;
    un_job = (uint8_t)(portrait_job_on() != 0);
    un_top = (int16_t)top;
    un_band = b;
}
#endif

void scene_set(const DoomoScene *s, int arg)
{
    opt_config_flush();                       /* settings changed on the scene being left: written once */
    plat_hold_frame(0);                       /* U4: any scene_set releases a held frame */
    plat_loading();                           /* SP5 G-LD: the next frame may be late */
    ui_modal_reset();                         /* S2-1 */
    under_reset();
    while (depth > 0) {
        const DoomoScene *top = stack[--depth].s;
        call_leave(top);
    }
    if (!s) return;
    ui_toast_scene_change(1);                 /* CL1: the old screen's toasts go (ui.h) */
    stack[0].s = s;
    stack[0].ticks = 0;
    depth = 1;
    log_scene("scene: set ", s);
    input_eat();
    call_enter(s, arg);
}

void scene_push(const DoomoScene *s, int arg)
{
    if (!s) return;
    plat_hold_frame(0);                       /* a held frame (pause, island menu) ends when the stack changes */
    plat_loading();                           /* SP5 G-LD */
    ui_modal_reset();                         /* S2-1 */
    under_reset();
    if (depth >= SCENE_STACK_MAX) {
        plat_log("scene: stack full, replacing top");
        call_leave(stack[depth - 1].s);
        depth--;
    }
    if (!s->overlay) ui_toast_scene_change(0);   /* CL1: a new screen: the old one's hints go */
    stack[depth].s = s;
    stack[depth].ticks = 0;
    depth++;
    log_scene("scene: push ", s);
    input_eat();
    call_enter(s, arg);
}

void scene_pop(void)
{
    const DoomoScene *s;
    if (depth <= 0) return;
    s = stack[depth - 1].s;
    if (!s->overlay)                          /* leaving the Options (or any screen, not a modal over it): */
        opt_config_flush();                   /* the settings changed there, written once */
    plat_hold_frame(0);                       /* ... and so does a pop: the scene below resumes on dirty pages */
    plat_loading();                           /* SP5 G-LD */
    ui_modal_reset();                         /* S2-1 */
    under_reset();
    depth--;
    if (!s->overlay) ui_toast_scene_change(0);   /* CL1: back to the screen below: the popped one's hints go */
    log_scene("scene: pop ", s);
    input_eat();
    call_leave(s);
}

const DoomoScene *scene_top(void)
{
    return depth > 0 ? stack[depth - 1].s : NULL;
}

int scene_depth(void) { return depth; }

/* A dependable way out even when a scene's normal Back button is lost.
 * Prefer unwinding to the actual hub instance, retaining camera/cursor
 * state; do not create a fresh island if that instance still exists.
 * In a root hub, a second recovery goes to title. No heap or scene
 * allocation and only called on a deliberate long key combination. */
int scene_recover_to_hub(void)
{
    const DoomoScene *hub = doomo_town.mode == TOWN_STORY ? &SCENE_STORY : &SCENE_ISLAND;
    int i, target = -1;
    if (depth == 0 || scene_top() == &SCENE_BOOT) return 0;
    for (i = depth - 1; i >= 0; i--)
        if (stack[i].s == hub) { target = i; break; }
    if (target < 0)
        for (i = depth - 1; i >= 0; i--)
            if (stack[i].s == &SCENE_TITLE) { target = i; break; }
    if (target >= 0 && target < depth - 1) {
        while (depth > target + 1) scene_pop();
        return 1;
    }
    if (target >= 0 && stack[target].s == hub) {
        scene_set(&SCENE_TITLE, 0);
        return 1;
    }
    if (scene_top() == &SCENE_TITLE) return 0;
    if (hub == &SCENE_STORY && doomo_town.story.chapter == STORY_CH_NONE)
        scene_set(&SCENE_TITLE, 0);
    else
        scene_set(hub, hub == &SCENE_STORY ? STORY_ARG_CONTINUE : 0);
    return 1;
}

/* G0 (scene.h): the code of the first non-overlay scene of the stack, for
 * a modal's callback */
int scene_callback_begin(void)
{
    int i = depth - 1;
    while (i > 0 && stack[i].s->overlay) i--;
    return plat_scene_code(i >= 0 ? stack[i].s : NULL);
}

void scene_callback_end(int token) { plat_scene_code_end(token); }

uint32_t scene_ticks(void)
{
    return depth > 0 ? stack[depth - 1].ticks : 0;
}

void scene_update(void)
{
    const DoomoScene *s;
    if (depth <= 0) return;
    s = stack[depth - 1].s;
    stack[depth - 1].ticks++;
    if (s->update) {
        int t = plat_scene_code(s);
        s->update();
        plat_scene_code_end(t);
    }
}

/* SP5: while scene_draw() draws a scene, the stack's real depth (0 outside a draw) */
static int draw_real;

const DoomoScene *scene_drawn_above(void)
{
    return (draw_real && depth < draw_real) ? stack[depth].s : NULL;
}

/* While a lower scene of the stack is drawn, the stack is temporarily
 * cut above it, so scene_top()/scene_ticks() describe the scene drawing. */
void scene_draw(void)
{
    int first, i, real = depth;
    if (depth <= 0) return;
    draw_real = real;
    first = depth - 1;
    while (first > 0 && stack[first].s->overlay) {
#ifdef DOOMO_HAS_TALK
        /* A house visit intentionally shows the room, but talking from a
         * care screen, city street or direct menu is a complete screen.
         * Do not render an expensive unrelated interface behind it. */
        if (stack[first].s == &SCENE_TALK &&
            stack[first - 1].s != &SCENE_HOME && stack[first - 1].s != &SCENE_FAMILY)
            break;
#endif
        first--;
    }
#if !defined(DOOMO_PLATFORM_PS1)
    if (under_held()) first = real - 1;
#endif
    for (i = first; i < real; i++) {
        if (!stack[i].s->draw) continue;
#if !defined(DOOMO_PLATFORM_PS1)
        if (i == real - 1 && i > first) under_keep();
#endif
        depth = i + 1;
        {
            int t = plat_scene_code(stack[i].s);
            stack[i].s->draw();
            plat_scene_code_end(t);
        }
        depth = real;
    }
    draw_real = 0;
}
