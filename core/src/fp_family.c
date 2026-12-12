/* fp_family.c - SCENE_FAMILY: the family dashboard, add-member wizard,
 * care-for-everyone and the memorial page (owner: freeplay, F2).
 *
 * Two pages (L / R): Household (member menus, care, starting a family,
 * and shared activities) and
 * Remembered (the memorials family_lose() leaves behind; A leaves flowers,
 * up to three posies each). Pets get their own sprite, Feed and Play (F5).
 * Replaces the weak K0 placeholder in weak_scenes.c.
 * Gentle by design: a minor's memorial never states a cause.
 */
#include "fp_int.h"
#include "doomo/family.h"
#include "doomo/playas.h"
#include "doomo/talk.h"

static struct {
    int tab, sel, top, t;
    int focus;              /* household resident ID or stable action key */
    uint16_t focus_stamp;   /* distinguishes recycled member IDs */
    uint16_t help_stamps[4], trip_stamp;
    /* wizard / menu state */
    int target;            /* member id the menu is about          */
    uint16_t target_stamp; /* identity of the member at menu open */
    uint32_t memorial_target, memorial_focus; /* runtime record stamps */
    int kind;              /* wizard add-member choice               */
    int pick;              /* wizard: chosen resident id            */
    int role, stage, pronoun;
    uint8_t rolectx;        /* 0 wizard, 1 change a role                  */
    uint8_t story_next;     /* story rotation for this dashboard visit  */
    uint8_t choosing_pet, pet_kind; /* preview only until the wizard finishes */
    char name[DOOMO_NAME_LEN];
    int acts[6];           /* member menu: action codes             */
    const char *opts[6];
} W;

enum { WZ_NEIGHBOUR, WZ_PERSON, WZ_PET, WZ_BIRTH, WZ_ADOPT };
enum { MA_CARE, MA_ROLE, MA_RENAME, MA_PROFILE, MA_REMOVE, MA_PLAYAS, MA_FEED, MA_PLAY, MA_UPLIFT, MA_TALK, MA_MANAGE };
enum { CARE_PLAY, CARE_TALK, CARE_CLEAN, CARE_COMFORT };
enum { FT_MEAL, FT_GAME, FT_STORY, FT_CHAT };

static const char *const tabs[2] = { "Household", "Remembered" };
static const char *const role_names[FAMROLE_COUNT] = {
    "-", "Partner", "Child", "Parent", "Sibling", "Grandparent", "Housemate", "Pet"
};
static const uint8_t role_pick[6] = { FAMROLE_PARTNER, FAMROLE_CHILD, FAMROLE_PARENT,
                                      FAMROLE_SIBLING, FAMROLE_GRANDPARENT, FAMROLE_HOUSEMATE };
static const char *const role_opts[6] = { "Partner", "Child", "Parent", "Sibling", "More...",
                                          "Never mind" };
static const char *const role_opts2[3] = { "Grandparent", "Housemate", "Never mind" };
static const uint8_t stage_pick[5] = { LIFE_ADULT, LIFE_TEEN, LIFE_CHILD, LIFE_TODDLER, LIFE_BABY };
static const char *const stage_opts[6] = { "Adult", "Teen", "Child", "Toddler", "Baby", "Never mind" };
static const char *const adopt_stage_opts[5] = { "Baby", "Toddler", "Child", "Teen", "Never mind" };
static const char *const pron_opts[4] = { "they/them", "she/her", "he/him", "Never mind" };
static const uint8_t pron_pick[3] = { PRONOUN_THEY, PRONOUN_SHE, PRONOUN_HE };
static const char *const kind_opts[6] = { "A neighbour moves in", "A new person", "A new pet",
                                          "A baby is born", "Adopt a child", "Never mind" };
static const char *const care_top[6] = { "Quick care", "Choose the care...",
                                         "Check on everyone", "Family free will...", "Helping trips...", "Never mind" };
static const char *const will_opts[5] = { "Off", "Min", "Normal", "High", "Subconscious" };
static const char *const care_opts[5] = { "Play with everyone", "Talk to everyone",
                                          "Clean everyone up", "Comfort everyone", "Never mind" };
static const char *const cause_names[FAMLOSS_COUNT] = {
    "", "Passed peacefully", "Passed after an illness", "Lost to neglect", "Lost to a demon",
    "Moved far away"
};

/* Dialogs copy and measure options before drawing their animated text.
 * Translate static family choices here; resident names use ui_choice directly. */
static const char *const *care_options(const char *const *options, int n)
{
    int i;
    for (i = 0; i < n; i++) W.opts[i] = lang_tr(options[i]);
    return W.opts;
}

/* Keep the original care, add and switch-back rows in their usual order. */
static int time_row(void) { return family_count() + 2 + !playas_is_hero(); }
static int rows(void) { return time_row() + (family_count() > 0); }

static int back_target(void)
{
    int t = playas_recent(0);
    return t != PLAYAS_ID_NONE && playas_can_be(t) ? t : PLAYAS_ID_HERO;
}
static int vis(void) { return fp_big() ? 6 : 4; }

enum { FOCUS_CARE = -1, FOCUS_ADD = -2, FOCUS_SWITCH = -3, FOCUS_TIME = -4 };

static int household_focus(int row)
{
    int m = family_count();
    if (row < m) return family_member(row);
    if (row == m) return FOCUS_CARE;
    if (row == m + 1) return FOCUS_ADD;
    return row == time_row() ? FOCUS_TIME : FOCUS_SWITCH;
}

static void remember_household_focus(void)
{
    W.focus = household_focus(W.sel);
    W.focus_stamp = W.focus >= 0 ? family_member_stamp(W.focus) : 0;
}

/* Autonomous changes can shift both residents and the action rows.
 * Preserve the highlighted identity or verb instead of the row number. */
static int household_restore_focus(void)
{
    int m = family_count(), i;
    if (W.focus >= 0 && (!W.focus_stamp || family_member_stamp(W.focus) != W.focus_stamp)) {
        W.sel = DOOMO_CLAMP(W.sel, 0, rows() - 1);
        return 0;
    }
    if (W.sel < rows() && household_focus(W.sel) == W.focus) return 1;
    switch (W.focus) {
    case FOCUS_CARE: W.sel = m; return 1;
    case FOCUS_ADD: W.sel = m + 1; return 1;
    case FOCUS_SWITCH:
        if (!playas_is_hero()) { W.sel = m + 2; return 1; }
        break;
    case FOCUS_TIME:
        if (m > 0) { W.sel = time_row(); return 1; }
        break;
    default:
        for (i = 0; i < m; i++)
            if (family_member(i) == W.focus) { W.sel = i; return 1; }
        break;
    }
    W.sel = DOOMO_MIN(W.sel, rows() - 1);
    return 0;
}

static const char *member_name(int id, char *buf)
{
    const DoomoResident *r;
    const FamilyIdentity *f;
    buf[0] = 0;
    if ((r = fp_res(id)) != NULL) { fp_strcpy(buf, r->name, DOOMO_NAME_LEN); return buf; }
    if ((f = family_identity(id)) != NULL) { fp_strcpy(buf, f->name, DOOMO_NAME_LEN); return buf; }
    fp_strcpy(buf, "?", DOOMO_NAME_LEN);
    return buf;
}

static const char *err_text(int e)
{
    switch (e) {
    case FAM_ERR_FULL: return "The household is full.";
    case FAM_ERR_DUP: return "They already live with you.";
    case FAM_ERR_ID: return "That isn't possible right now.";
    case FAM_ERR_ROLE: return "That role doesn't work (one partner at most, pets are pets).";
    case FAM_ERR_GATE: return "A partner must be an adult, and not family.";
    case FAM_ERR_NAME: return "That name won't do. Try 1 to 11 plain letters.";
    case FAM_ERR_NOPARTNER: return "A baby needs you to have a partner at home.";
    case FAM_ERR_GUARDIAN: return "You must be an adult to adopt a child.";
    default: return "Something went wrong.";
    }
}

static void result(int r, const char *ok)
{
    if (r < 0) { audio_sfx(SFX_ERROR); ui_say(-1, lang_tr(err_text(r))); return; }
    audio_sfx(SFX_HAPPY);
    fp_fx_burst(fp_sw() / 2, 60, FX_HEART, 10);
    ui_toast(ok);
}

/* ---- add-member wizard ------------------------------------------------- */
/* Explicit creation is different from an autonomous roster change.
 * Preserve the established dashboard journey: when Add completes,
 * focus Care for everyone, immediately below the newly appended member.
 * UP opens the newcomer; A offers group care. A wizard launched directly
 * from a new house keeps its original first-row focus instead.
 * Cancellation and failed creation leave the prior focus untouched. */
static void added_result(int r, const char *ok)
{
    if (r >= 0) {
        if (W.focus == FOCUS_ADD) W.sel = family_count();
        W.sel = DOOMO_CLAMP(W.sel, 0, rows() - 1);
        remember_household_focus();
    }
    result(r, ok);
}

static void wz_finish(void)
{
    int r;
    if (!family_creation_unlocked()) { ui_say(-1, lang_tr(family_creation_hint())); return; }
    if (W.kind == WZ_BIRTH) r = family_birth(W.name, W.pronoun);
    else if (W.kind == WZ_ADOPT) r = family_adopt(W.stage, W.name, W.pronoun);
    else {
        uint32_t seed = (uint32_t)doomo_hash32((uint32_t)fp_t() * 2654435761u ^ (doomo_town.day << 8) ^
                                                (uint32_t)family_count());
        /* The saved identity's remainder is the species. Leave room for
         * any remainder even when the original random seed is 0xffffffffu. */
        if (W.kind == WZ_PET)
            seed = (seed % (0xffffffffu / FAMPET_COUNT)) * FAMPET_COUNT + W.pet_kind;
        r = family_pool_add(W.role, W.stage, seed, W.name, W.pronoun);
    }
    added_result(r, STR_ICON_HEART " Welcome to the family!");
}

static void wz_pron(int c)
{
    if (c < 0 || c > 2) return;      /* 3 = never mind */
    W.pronoun = pron_pick[c];
    wz_finish();
}
static void wz_ask_pron(void)
{
    ui_menu_choice(-1, lang_tr("How should we call them?"), care_options(pron_opts, 4), 4, wz_pron);
}

static void wz_ask_name(void);

static void wz_stage(int c)
{
    if (c < 0 || c > 4) return;
    if (W.kind == WZ_ADOPT) {
        if (c == 4) return;                            /* Never mind */
        W.stage = LIFE_BABY + c;
        wz_ask_name();
    } else {
        W.stage = stage_pick[c];
        wz_ask_pron();
    }
}

static void wz_named(int ok)
{
    if (!ok) return;
    if (W.kind == WZ_PET) { W.stage = LIFE_ADULT; wz_ask_pron(); }
    else if (W.kind == WZ_BIRTH || W.kind == WZ_ADOPT) wz_ask_pron();
    else ui_menu_choice(-1, lang_tr("How old are they?"), care_options(stage_opts, 6), 6, wz_stage);
}
static void wz_ask_name(void)
{
    ui_text_entry(W.kind == WZ_PET ? "Pet's name?" : "Name?", W.name, DOOMO_NAME_LEN, wz_named);
}

static int member_target_current(void)
{
    if (W.target_stamp && family_member_stamp(W.target) == W.target_stamp) return 1;
    audio_sfx(SFX_ERROR);
    ui_toast("The household changed. Please reopen the member menu.");
    return 0;
}

static void role_apply(int role)
{
    W.role = role;
    if (W.rolectx) {
        if (member_target_current()) result(family_set_role(W.target, role), STR_ICON_HEART " Role changed.");
    }
    else if (!family_creation_unlocked()) ui_say(-1, lang_tr(family_creation_hint()));
    else if (W.kind == WZ_NEIGHBOUR) added_result(family_add(W.pick, role, 0), STR_ICON_HEART " Moved in with you!");
    else wz_ask_name();
}
static void role_more(int c)
{
    if (c == 0) role_apply(FAMROLE_GRANDPARENT);
    else if (c == 1) role_apply(FAMROLE_HOUSEMATE);
}
static void role_done(int c)
{
    if (c < 0 || c > 4) return;                 /* 5 = never mind */
    if (c == 4) ui_menu_choice(-1, lang_tr("And...?"), care_options(role_opts2, 3), 3, role_more);
    else role_apply(role_pick[c]);
}
static void ask_role(int ctx, const char *q)
{
    W.rolectx = ctx;
    ui_menu_choice(-1, lang_tr(q), care_options(role_opts, 6), 6, role_done);
}

static void wz_neighbour(int id)
{
    if (id < 0) return;
    W.pick = id;
    ask_role(0, "What are they to you?");
}

static void wz_kind(int c)
{
    if (c < 0 || c > WZ_ADOPT) return;          /* last option cancels */
    if (!family_creation_unlocked()) { ui_say(-1, lang_tr(family_creation_hint())); return; }
    W.kind = c;
    W.name[0] = 0;
    W.pronoun = -1;
    if (family_count() >= family_cap()) { result(FAM_ERR_FULL, ""); return; }
    switch (c) {
    case WZ_NEIGHBOUR: fp_pick("Who moves in?", PICK_LIVING, -1, wz_neighbour); break;
    case WZ_PERSON: ask_role(0, "What are they to you?"); break;
    case WZ_PET: W.role = FAMROLE_PET; W.pet_kind = 0; W.choosing_pet = 1; break;
    case WZ_BIRTH: wz_ask_name(); break;
    case WZ_ADOPT:
        if (!family_adopt_guardian_ok()) result(FAM_ERR_GUARDIAN, "");
        else ui_menu_choice(-1, lang_tr("How old are they?"), care_options(adopt_stage_opts, 5), 5, wz_stage);
        break;
    }
}

static void add_member(void)
{
    char buf[48];
    if (!family_creation_unlocked()) {
        audio_sfx(SFX_ERROR);
        ui_say(-1, lang_tr(family_creation_hint()));
        ui_say(-1, lang_tr("Neighbours can still meet and decide to share a home. Visit their Friends page to help them along."));
        return;
    }
    doomo_snprintf(buf, sizeof(buf), lang_tr("Add to the household (%d/%d)"), family_count(), family_cap());
    ui_menu_choice(-1, buf, care_options(kind_opts, 6), 6, wz_kind);
}

/* ---- care for everyone -------------------------------------------------- */
#define NEED_LOW 40
/* The weakest need of a resident member (0 = none worth mentioning). */
static int weakest_need(const DoomoResident *r, int *value, int quick)
{
    static const uint8_t needs[] = { STAT_HUNGER, STAT_HAPPY, STAT_HYGIENE, STAT_ENERGY,
                                     STAT_HEALTH, STAT_SANITY, STAT_SOCIAL };
    int i, best = -1, bv = 101;
    for (i = 0; i < (int)(sizeof(needs)/sizeof(needs[0])); i++) {
        int s = needs[i];
        if (r->status == RES_GHOST && (s == STAT_HUNGER || s == STAT_HYGIENE)) continue;
        if (quick && (s == STAT_HUNGER || s == STAT_HEALTH || s == STAT_ENERGY)) continue;
        if (r->stat[s] < bv) { bv = r->stat[s]; best = s; }
    }
    if (value) *value = bv;
    return bv < NEED_LOW ? best : -1;
}

/* Days a pool member went without care (0 for anyone else). */
static int days_uncared(int id)
{
    const FamilyMember *m = family_find(id);
    if (!m || id < FAMILY_POOL_FIRST) return 0;
    return (m->flags & FAMILY_FL_NEGLECT) >> FAMILY_NEGLECT_SHIFT;
}

/* One read-only answer for care, plans, and the dashboard. A traveller's
 * last saved activity does not put them back in the room. */
static const char *care_status(int id)
{
    const DoomoResident *r;
    if (!family_find(id)) return "No longer in the household";
    if (id == playas_avatar()) return "You're playing as them";
    if (id == family_away_id()) return "Away helping today";
    if (id >= FAMILY_POOL_FIRST) return NULL;
    r = fp_res(id);
    if (!r || (r->status != RES_ALIVE && r->status != RES_GHOST)) return "Unavailable right now";
    if (r->flags & RF_TRAVELER) return "Travelling";
    if (r->activity != ACT_HOME)
        return r->activity < ACT_COUNT ? doomo_activity_names[r->activity] : "Away from home";
    return NULL;
}

static int care_present(int id) { return care_status(id) == NULL; }

static int needs_care(int id)
{
    const DoomoResident *r = id < DOOMO_MAX_RESIDENTS ? fp_res(id) : NULL;
    if (!care_present(id)) return 0;
    if (r) return weakest_need(r, NULL, 0) >= 0;
    return days_uncared(id) >= 2;
}

static int care_one(int id, int kind)
{
    const DoomoResident *r;
    if (!care_present(id)) return 0;
    if (kind == CARE_PLAY && family_role(id) == FAMROLE_PET)
        return family_pet_tend(id, FAMPET_PLAY);
    r = id < DOOMO_MAX_RESIDENTS ? fp_res(id) : NULL;
    if (r) {
        if (kind == CARE_PLAY && r->status != RES_GHOST && r->stat[STAT_ENERGY] < 15) return 0;
        if (kind == CARE_CLEAN && r->status == RES_GHOST) return 0;
        switch (kind) {
        case CARE_PLAY: sim_play(id); break;
        case CARE_TALK: sim_talk(id); break;
        case CARE_CLEAN: sim_clean(id); break;
        default: sim_comfort(id); break;
        }
    }
    family_care(id);
    return 1;
}

static void care_done(int n, int helped, int kind)
{
    char buf[56];
    if (!n) {
        ui_say(-1, lang_tr(family_count() ? "Nobody is home and ready for that care right now." :
                                   "Nobody lives with you yet. Add someone!"));
        return;
    }
    audio_sfx(SFX_HAPPY);
    fp_fx_burst(fp_sw() / 2, 70, kind == CARE_PLAY ? FX_STAR : FX_HEART, 14);
    if (helped) doomo_snprintf(buf, sizeof(buf), lang_tr(STR_ICON_HEART " Cared for %d (%d needs helped)"), n, helped);
    else doomo_snprintf(buf, sizeof(buf), lang_tr(STR_ICON_HEART " Looked after %d of the family"), n);
    ui_toast(buf);
}

static void care_all(int c)
{
    int i, n = 0, helped = 0, m = family_count();
    if (c < 0 || c > 3) return;                 /* 4 = never mind */
    for (i = 0; i < m; i++) {
        int id = family_member(i);
        const DoomoResident *r;
        int need, before;
        if (!care_present(id)) continue;
        r = id < DOOMO_MAX_RESIDENTS ? fp_res(id) : NULL;
        need = r ? weakest_need(r, &before, 0) : -1;
        if (!r) before = days_uncared(id);
        if (!care_one(id, c)) continue;
        if (r ? need >= 0 && r->stat[need] > before : before >= 2 && days_uncared(id) < before) helped++;
        n++;
    }
    care_done(n, helped, c);
}

/* Quick care can clean, play, talk or comfort. Food, medicine and rest
 * need their own actions, so they must not hide a need this menu can help. */
static void care_quick(void)
{
    int i, n = 0, helped = 0, pending = 0, m = family_count();
    for (i = 0; i < m; i++) {
        int id = family_member(i), kind = CARE_TALK, need = -1, before;
        const DoomoResident *r;
        if (!care_present(id)) continue;
        r = id < DOOMO_MAX_RESIDENTS ? fp_res(id) : NULL;
        if (r) {
            need = weakest_need(r, &before, 1);
            switch (need) {
            case STAT_HYGIENE: kind = CARE_CLEAN; break;
            case STAT_HAPPY: kind = r->status != RES_GHOST &&
                (r->stat[STAT_ENERGY] < NEED_LOW || r->stat[STAT_HUNGER] < NEED_LOW) ? CARE_COMFORT : CARE_PLAY; break;
            case STAT_SANITY: kind = CARE_COMFORT; break;
            default: kind = CARE_TALK; break;
            }
        } else {
            before = days_uncared(id);
            kind = CARE_PLAY;
        }
        if (!care_one(id, kind)) continue;
        if (r ? need >= 0 && r->stat[need] > before : before >= 2 && days_uncared(id) < before) helped++;
        if (r && (r->stat[STAT_HEALTH] < NEED_LOW || r->stat[STAT_ENERGY] < NEED_LOW ||
                  (r->status != RES_GHOST && r->stat[STAT_HUNGER] < NEED_LOW))) pending++;
        n++;
    }
    care_done(n, helped, CARE_TALK);
    if (pending) ui_say(-1, lang_tr("Some still need food, medicine or rest. Check on everyone for details."));
}

/* "Check on everyone": who needs what, in a few kind lines. */
static void care_report(void)
{
    int i, m = family_count(), said = 0, fine = 0, unavailable = 0;
    char buf[88], nm[DOOMO_NAME_LEN];
    if (!m) { ui_say(-1, lang_tr("Nobody lives with you yet. Add someone!")); return; }
    for (i = 0; i < m; i++) {
        int id = family_member(i), v = 0, need;
        const DoomoResident *r;
        if (id < 0 || id == playas_avatar()) continue;
        if (!care_present(id)) { unavailable++; continue; }
        member_name(id, nm);
        r = id < DOOMO_MAX_RESIDENTS ? fp_res(id) : NULL;
        if (r && fp_alive(id) && (need = weakest_need(r, &v, 0)) >= 0) {
            if (said < 4) {
                const char *hint = need == STAT_HUNGER ? "Share a meal." :
                    need == STAT_HEALTH ? "Open their profile for care." :
                    need == STAT_ENERGY ? "They need rest." : "Try Quick care.";
                doomo_snprintf(buf, sizeof(buf), lang_tr("%s is low on %s (%d%%). %s"),
                               nm, lang_tr(fp_stat_names[need]), v, lang_tr(hint));
                ui_say(-1, buf);
            }
            said++;
        } else if (!r && days_uncared(id) >= 2) {
            if (said < 4) {
                doomo_snprintf(buf, sizeof(buf), lang_tr("%s hasn't had attention for %d days."), nm, days_uncared(id));
                ui_say(-1, buf);
            }
            said++;
        } else fine++;
    }
    if (said > 4) {
        doomo_snprintf(buf, sizeof(buf), lang_tr("...and %d more could use some love."), said - 4);
        ui_say(-1, buf);
    }
    if (!said && fine) ui_say(-1, lang_tr(unavailable ? "Those at home are doing fine." :
                                               "Everyone is doing fine. What a happy household!"));
    else if (fine) {
        doomo_snprintf(buf, sizeof(buf), lang_tr("The other %d at home are doing fine."), fine);
        ui_say(-1, buf);
    }
    if (unavailable) {
        doomo_snprintf(buf, sizeof(buf), lang_tr("%d away, asleep or unavailable. Check back later."), unavailable);
        ui_say(-1, buf);
    } else if (!said && !fine) ui_say(-1, lang_tr("Nobody else is here to check on."));
}

/* Turning off free will also ends any active helping trip. A stale
 * confirmation must never bring a different helper home. */
static int trip_target_current(void)
{
    if (W.trip_stamp && W.target == family_away_id() &&
        W.trip_stamp == family_away_stamp()) return 1;
    audio_sfx(SFX_ERROR);
    ui_toast("The helping trip changed. Please reopen the plan.");
    return 0;
}

static void will_recall(int yes)
{
    if (!yes || !trip_target_current() || !family_away_cancel(W.target)) return;
    family_freewill_set(FAMILY_WILL_OFF);
    ui_toast(lang_tr("Free will off. Helping trip cancelled."));
}

static void will_pick(int c)
{
    if (c >= 0 && c < 5) {
        if (c == FAMILY_WILL_OFF && family_away_id() >= 0) {
            char msg[104];
            W.target = family_away_id();
            W.trip_stamp = family_away_stamp();
            doomo_snprintf(msg, sizeof msg, lang_tr("Turn off free will? %s will return without a trip reward."),
                           family_name(W.target));
            ui_confirm(msg, will_recall);
            return;
        }
        family_freewill_set(c);
        ui_toast(lang_tr(STR_ICON_HEART " Family free will set."));
    }
}

static void open_help(void);

static void care_top_pick(int c)
{
    switch (c) {
    case 0: care_quick(); break;
    case 1: ui_menu_choice(-1, lang_tr("Which kind of care?"), care_options(care_opts, 5), 5, care_all); break;
    case 2: care_report(); break;
    case 3: {
        char q[48];
        doomo_snprintf(q, sizeof q, lang_tr("Family free will: %s"), lang_tr(will_opts[family_freewill_level()]));
        ui_menu_choice(-1, q, care_options(will_opts, 5), 5, will_pick);
        break;
    }
    case 4: open_help(); break;
    default: break;
    }
}

/* Deliberate trips use the same saved trip as autonomous help. Merely
 * viewing a plan never starts it or gives an early return reward. */
static int help_unlocked(void)
{
    return doomo_town.mode != TOWN_STORY || story_chapter() == STORY_CH_DONE;
}

static void help_send(int yes)
{
    if (!yes || !member_target_current()) return;
    if (!help_unlocked() || family_freewill_level() == FAMILY_WILL_OFF ||
        !care_present(W.target) || !family_away_start(W.target)) {
        ui_say(-1, lang_tr("They can't leave now. Check who is home and ready."));
        return;
    }
    ui_toast(lang_tr("Away helping until tomorrow."));
}

static void help_page(int start);

static void help_pick(int c)
{
    int id;
    char q[64];
    if (c < 0 || c >= (int)DOOMO_COUNTOF(W.acts)) return;
    id = W.acts[c];
    if (id == -2) { help_page(W.pick); return; }
    if (id < 0 || c >= (int)DOOMO_COUNTOF(W.help_stamps)) return;
    W.target = id;
    W.target_stamp = W.help_stamps[c];
    if (!member_target_current()) return;
    doomo_snprintf(q, sizeof q, lang_tr("Send %s to help until tomorrow?"), family_name(id));
    ui_confirm(q, help_send);
}

static void help_page(int start)
{
    int i, n = 0;
    for (i = start; i < family_count(); i++) {
        int id = family_member(i);
        if (!care_present(id) || !family_away_ready(id)) continue;
        if (n == 4) break;
        W.acts[n] = id;
        W.help_stamps[n] = family_member_stamp(id);
        W.opts[n++] = family_name(id);
    }
    if (!n) { ui_say(-1, lang_tr("Helping needs a teen or adult at home with bond 5+.")); return; }
    if (i < family_count()) {
        W.pick = i;
        W.acts[n] = -2; W.opts[n++] = lang_tr("More members...");
    }
    W.acts[n] = -1; W.opts[n++] = lang_tr("Never mind");
    ui_menu_choice(-1, lang_tr("Who can lend a hand until tomorrow?"), W.opts, n, help_pick);
}

static void help_cancel(int yes)
{
    if (yes && trip_target_current() && family_away_cancel(W.target)) ui_toast(lang_tr("Home again. No trip reward."));
}

static void help_away_pick(int c)
{
    if (c == 0 && trip_target_current()) ui_confirm(lang_tr("Call them home now? There is no trip reward."), help_cancel);
}

static void open_help(void)
{
    static const char *const opts[] = { "Call them home", "Let them finish" };
    char q[48];
    W.target = family_away_id();
    W.trip_stamp = family_away_stamp();
    if (W.target >= 0) {
        doomo_snprintf(q, sizeof q, lang_tr("%s is helping today."), family_name(W.target));
        ui_menu_choice(-1, q, care_options(opts, 2), 2, help_away_pick);
    } else if (!help_unlocked()) ui_say(-1, lang_tr("Helping trips unlock after you finish the story."));
    else if (family_freewill_level() == FAMILY_WILL_OFF)
        ui_say(-1, lang_tr("Turn on Family free will before a helping trip."));
    else help_page(0);
}

/* Snapshot the group on selection. A resident who is out or asleep stays
 * where they are. The household's pool members live at home by design. */
static int family_guests(int activity, uint16_t guests[FAMILY_MAX])
{
    int i, n = 0, avatar = playas_avatar(), away = family_away_id();
    for (i = 0; i < family_count(); i++) {
        int id = family_member(i);
        const FamilyMember *m = family_find(id);
        int stage;
        if (!m || id == avatar || id == away) continue;
        if (m->role == FAMROLE_PET && activity != FT_GAME) continue;
        stage = m->stage;
        if (id < DOOMO_MAX_RESIDENTS) {
            const DoomoResident *r = town_res(id);
            if (!care_present(id) || !r || r->status != RES_ALIVE ||
                (activity == FT_GAME && r->stat[STAT_ENERGY] < 15)) continue;
            stage = sim_life_stage(id);
        }
#ifdef DOOMO_HAS_TALK
        else if (activity == FT_CHAT && !talk_family_ready(id)) continue;
#endif
        if (activity != FT_STORY && stage == LIFE_BABY) continue;
        if ((activity == FT_GAME || activity == FT_CHAT) && stage == LIFE_TODDLER) continue;
        guests[n++] = (uint16_t)id;
    }
    return n;
}

static void family_activity(int activity, int item)
{
    static const char *const stories[2][8] = {
        {
            "You trade stories about the island. The ending with the runaway cake gets the biggest laugh.",
            "An island ferry takes stories as fare. One tale lasts two crossings.",
            "The town bell goes missing. The baker has been using it to keep a pie warm.",
            "An old coat has pockets full of weather. The last one still holds yesterday's rain.",
            "The cemetery votes for a longer night. Three votes come from the same grave.",
            "A jukebox plays a song nobody wrote. By closing time, six people claim the royalties.",
            "The last train leaves without its shadow. The shadow takes a cab and gets there first.",
            "A fortune teller opens a diner. Your usual is waiting on your very first visit."
        },
        {
            "You tell a story about a moth who hid the moon. A pillow plays the moon in the last scene.",
            "A ghost loses its sheet. It borrows a napkin and haunts the bread bin.",
            "A cloud gets stuck in a teacup. It escapes when an imp blows on the tea.",
            "An imp leaves a boot out in the rain. By dawn a frog has lined it with moss.",
            "A pup buries a little bone. In spring, a skeleton tree wags every branch.",
            "A slug wins the island race. It set off last Tuesday, just to be safe.",
            "A bat sleeps in a tiny umbrella. When it opens, the bat calls it a much bigger room.",
            "A crow brings home a shiny star. Nobody needs a night-light for a week."
        }
    };
    uint16_t guests[FAMILY_MAX];
    int n = family_guests(activity, guests), i;
    int cheat = opt_get(OPT_CHEAT_INFINITE_CANDY), young = 0;
    char line[74];
    if (!n) { ui_say(-1, lang_tr("Nobody is home and ready for that right now.")); return; }
    if (activity == FT_MEAL && !cheat && inv_count(item) < n) {
        doomo_snprintf(line, sizeof line, lang_tr("You need %d servings for everyone at the table."), n);
        ui_say(-1, line);
        return;
    }
    for (i = 0; i < n; i++) {
        int id = guests[i];
        if (activity == FT_MEAL) {
            if (id < DOOMO_MAX_RESIDENTS) sim_feed(id, item);
            else {
                if (!cheat) inv_take(item, 1);
                progress_add(PROG_MEALS_SERVED, 1);
            }
            family_care(id);
        } else if (activity == FT_GAME) {
            care_one(id, CARE_PLAY);
        } else {
            int stage = id < DOOMO_MAX_RESIDENTS ? sim_life_stage(id) : family_find(id)->stage;
            care_one(id, CARE_TALK);
            family_mood_add(id, 2);
            if (LIFE_IS_MINOR(stage) && stage != LIFE_TEEN) young = 1;
        }
    }
    audio_sfx(SFX_HAPPY);
    fp_fx_burst(fp_sw() / 2, 66, activity == FT_GAME ? FX_STAR : FX_HEART, 10);
    if (activity == FT_STORY) {
        unsigned story = W.story_next % DOOMO_COUNTOF(stories[0]);
        W.story_next++;
        ui_say(-1, lang_tr(stories[young][story]));
    } else {
        if (activity == FT_MEAL) doomo_snprintf(line, sizeof line, lang_tr("Served %s to %d at home."), lang_tr(doomo_items[item].name), n);
        else doomo_snprintf(line, sizeof line, lang_tr("Game night with %d from the household!"), n);
        ui_toast(line);
    }
}

static void meal_page(int start);

static void meal_pick(int c)
{
    int item = c >= 0 && c < (int)DOOMO_COUNTOF(W.acts) ? W.acts[c] : -1;
    if (item == ITEM_NONE) meal_page(W.pick);
    else if (item > ITEM_NONE) family_activity(FT_MEAL, item);
}

static void meal_page(int start)
{
    int item, n = 0, cheat = opt_get(OPT_CHEAT_INFINITE_CANDY);
    uint16_t guests[FAMILY_MAX];
    int count = family_guests(FT_MEAL, guests);
    char q[48], dishes[4][28];  /* ui_choice copies the strings before returning */
    if (!count) { ui_say(-1, lang_tr("Nobody is home and ready to eat.")); return; }
    for (item = start; item < ITEM_COUNT; item++) {
        if (doomo_items[item].category != ICAT_FOOD || (!cheat && !inv_count(item))) continue;
        if (n == 4) break;
        W.acts[n] = item;
        if (cheat) W.opts[n] = lang_tr(doomo_items[item].name);
        else {
            doomo_snprintf(dishes[n], sizeof dishes[n], "%d x %s", inv_count(item), lang_tr(doomo_items[item].name));
            W.opts[n] = dishes[n];
        }
        n++;
    }
    if (!n) { ui_say(-1, lang_tr("The pantry is empty. Bring home something to share.")); return; }
    if (item < ITEM_COUNT) {
        W.pick = item;
        W.acts[n] = ITEM_NONE;
        W.opts[n++] = lang_tr("More dishes...");
    }
    W.acts[n] = -1;
    W.opts[n++] = lang_tr("Never mind");
    doomo_snprintf(q, sizeof q, lang_tr("%d at the table. One each."), count);
    ui_menu_choice(-1, q, W.opts, n, meal_pick);
}

#ifdef DOOMO_HAS_TALK
static void open_family_talk(int id)
{
    if (!home_talk_enter(id)) {
        talk_scene_party(NULL, 0);
        if (!home_talk_note()) ui_say(-1, lang_tr("You can try talking again in a little while."));
    }
}

static void family_chat(void)
{
    uint16_t guests[FAMILY_MAX];
    int ids[TALK_PARTS_MAX - 1], i, n = family_guests(FT_CHAT, guests);
    if (!n) { ui_say(-1, lang_tr("Nobody is home and ready to chat.")); return; }
    for (i = 1; i < n && i < TALK_PARTS_MAX; i++) ids[i - 1] = guests[i];
    talk_scene_party(ids, i - 1);
    open_family_talk(guests[0]);
}
#endif

static void family_time_pick(int c)
{
    switch (c) {
    case FT_MEAL: meal_page(ITEM_CUPCAKE); break;
    case FT_GAME: case FT_STORY: family_activity(c, ITEM_NONE); break;
#ifdef DOOMO_HAS_TALK
    case FT_CHAT: family_chat(); break;
#endif
    default: break;
    }
}

static void open_family_time(void)
{
    static const char *const opts[] = { "Share a meal", "Game night", "Story time",
#ifdef DOOMO_HAS_TALK
                                       "Talk together",
#endif
                                       "Never mind" };
    ui_menu_choice(-1, lang_tr("Family time"), care_options(opts, DOOMO_COUNTOF(opts)), DOOMO_COUNTOF(opts), family_time_pick);
}

/* ---- member menu --------------------------------------------------------- */
static void do_remove(int yes)
{
    if (yes && member_target_current() && family_remove(W.target)) { audio_sfx(SFX_CANCEL); ui_toast("They moved out of the household."); }
}

static void do_renamed(int ok)
{
    if (ok && member_target_current()) result(family_set_name(W.target, W.name), STR_ICON_STAR " Renamed.");
}

static void do_uplift(int yes)
{
    if (yes && member_target_current()) family_uplift(W.target);          /* the toast, news and sparkle are family_uplift's */
}

static void ask_uplift(void)
{
    switch (family_uplift_check(W.target)) {
    case FAMUP_OK: ui_confirm("Uplift them? They become a person and can talk. It can't be undone.", do_uplift); break;
    case FAMUP_BOND: ui_say(-1, lang_tr("They need to be closer to you first. Feed them, play with them, spend time together.")); break;
    case FAMUP_LOCKED: ui_say(-1, lang_tr("The uplift unlocks after you finish the story.")); break;
    default: break;
    }
}

static void member_act(int c)
{
    if (c < 0 || c > 5 || W.acts[c] < 0 || !member_target_current()) return;
    switch (W.acts[c]) {
    case MA_CARE:
        if (!care_present(W.target)) {
            char msg[80];
            doomo_snprintf(msg, sizeof msg, lang_tr("%s. Try when they're home and ready."), lang_tr(care_status(W.target)));
            ui_say(-1, W.target == playas_avatar() ? lang_tr("You're already playing as them.") : msg);
            break;
        }
        family_care(W.target);
        if (W.target < DOOMO_MAX_RESIDENTS && fp_alive(W.target)) ui_say(W.target, sim_talk(W.target));
        else { audio_sfx(SFX_SQUEAK); ui_toast(STR_ICON_HEART " A little love goes a long way."); }
        break;
    case MA_FEED:
    case MA_PLAY: {
        int hungry = family_pet_hungry(W.target), feed = W.acts[c] == MA_FEED;
        char nm[DOOMO_NAME_LEN], msg[64];
        if (!family_pet_tend(W.target, feed ? FAMPET_FEED : FAMPET_PLAY)) break;
        member_name(W.target, nm);
        doomo_snprintf(msg, sizeof(msg), lang_tr(feed ? (hungry ? "%s wolfs it all down!" : "%s munches happily.")
                                              : "%s plays until it flops over."), nm);
        audio_sfx(SFX_SQUEAK);
        ui_toast(msg);
        break; }
    case MA_UPLIFT: ask_uplift(); break;
    case MA_ROLE: ask_role(1, "New role?"); break;
    case MA_RENAME:
        member_name(W.target, W.name);
        ui_text_entry("New name?", W.name, DOOMO_NAME_LEN, do_renamed);
        break;
    case MA_PROFILE: fp_open_resident(W.target); break;
    case MA_PLAYAS:
        if (!playas_available()) ui_say(-1, lang_tr("Playing as your family unlocks after you finish the story."));
        else if (!playas_can_be(W.target)) ui_say(-1, lang_tr("You can't play as them right now."));
        else if (playas_switch(W.target, PLAYAS_SWITCH_TAGIN)) ui_toast(STR_ICON_STAR " Now playing as them!");
        break;
#ifdef DOOMO_HAS_TALK
    case MA_TALK:
        talk_scene_party(NULL, 0);
        open_family_talk(W.target);
        break;
    case MA_MANAGE:
        W.acts[0] = MA_RENAME; W.opts[0] = "Rename";
        W.acts[1] = MA_REMOVE; W.opts[1] = "Move out";
        W.acts[2] = -1; W.opts[2] = "Never mind";
        ui_menu_choice(-1, lang_tr("Manage this member"), care_options(W.opts, 3), 3, member_act);
        break;
#endif
    default: ui_confirm("Move them out of the household?", do_remove); break;
    }
}

static void open_member(int id)
{
    const FamilyMember *m = family_find(id);
    int n = 0, can_talk = 0;
    char q[64], nm[DOOMO_NAME_LEN], uplift[28];
    if (!m) return;
    W.target = id;
    W.target_stamp = family_member_stamp(id);
    if (m->role == FAMROLE_PET) {              /* F5: a pet is fed and played with, never "played as" */
        W.acts[n] = MA_FEED; W.opts[n++] = family_pet_hungry(id) ? "Feed (hungry!)" : "Feed";
        W.acts[n] = MA_PLAY; W.opts[n++] = "Play";
        if (family_uplift_unlocked()) {        /* F5: the late-game uplift */
            W.acts[n] = MA_UPLIFT;
            if (family_uplift_check(id) == FAMUP_OK) W.opts[n++] = "Uplift";
            else {
                doomo_snprintf(uplift, sizeof uplift, lang_tr("Uplift (bond %d/%d)"), family_bond(id), FAMILY_UPLIFT_BOND);
                W.opts[n++] = uplift;
            }
        }
    } else {
        W.acts[n] = MA_CARE; W.opts[n++] = "Spend time together";
#ifdef DOOMO_HAS_TALK
        can_talk = talk_family_ready(id);
        if (can_talk) { W.acts[n] = MA_TALK; W.opts[n++] = "Talk to them"; }
#endif
        W.acts[n] = MA_ROLE; W.opts[n++] = "Change role";
    }
    if (can_talk) { W.acts[n] = MA_MANAGE; W.opts[n++] = "Manage..."; }
    else if (id >= FAMILY_POOL_FIRST) { W.acts[n] = MA_RENAME; W.opts[n++] = "Rename"; }
    else { W.acts[n] = MA_PROFILE; W.opts[n++] = "Open profile"; }
    if (id != playas_avatar() && m->role != FAMROLE_PET) {
        /* say up front when the story still locks it, instead of a dialog after the pick */
        W.acts[n] = MA_PLAYAS;
        W.opts[n++] = playas_available() ? "Play as them" : "Play as them (locked)";
    }
    if (!can_talk) { W.acts[n] = MA_REMOVE; W.opts[n++] = "Move out"; }
    W.acts[n] = -1; W.opts[n++] = "Never mind";
    if (m->role == FAMROLE_PET)
        doomo_snprintf(q, sizeof q, lang_tr("Fed %d%%   Bond %d/%d"),
                       family_pet_fed(id), family_bond(id), FAMILY_BOND_MAX);
    else doomo_snprintf(q, sizeof q, "%s (%s)", member_name(id, nm), lang_tr(role_names[m->role % FAMROLE_COUNT]));
    ui_menu_choice(id < DOOMO_MAX_RESIDENTS ? id : -1, q, care_options(W.opts, n), n, member_act);
}

/* ---- the Remembered page: leave flowers (F6) --------------------------------- */
static int memorial_restore_focus(void)
{
    int idx = family_memorial_index(W.memorial_focus);
    if (idx >= 0) { W.sel = idx; return 1; }
    W.sel = DOOMO_CLAMP(W.sel, 0, DOOMO_MAX(0, family_memorial_count() - 1));
    return !W.memorial_focus && !family_memorial_count();
}

static void mem_flowers(int c)
{
    int idx;
    if (c != 0) return;
    idx = family_memorial_index(W.memorial_target);
    if (idx < 0) { audio_sfx(SFX_ERROR); ui_toast("Please reopen the memorial."); return; }
    if (family_memorial_flowers(idx) >= FAMILY_MEM_FLOWERS_MAX) { ui_toast("Their memorial is covered in flowers already."); return; }
    if (inv_count(ITEM_FLOWERS) <= 0 && !opt_get(OPT_CHEAT_INFINITE_CANDY)) {
        audio_sfx(SFX_ERROR);
        ui_toast("You need Flowers (the shop sells them).");
        return;
    }
    if (!family_memorial_leave_flowers(idx)) return;
    if (!opt_get(OPT_CHEAT_INFINITE_CANDY)) inv_take(ITEM_FLOWERS, 1);
    audio_sfx(SFX_SPARKLE);
    fp_fx_burst(fp_sw() / 2, fp_sh() / 2, FX_PETAL, 14);
    fp_achieve(UL_FP_GARDENER);
    ui_toast(STR_ICON_HEART " You leave a little posy.");
}

static void open_memorial(int idx)
{
    static const char *const opts[2] = { "Leave flowers", "Never mind" };
    char nm[DOOMO_NAME_LEN], q[48];
    const FamilyMemorial *m = family_memorial(idx);
    int role = family_memorial_role(idx);
    if (!m) return;
    W.memorial_target = family_memorial_stamp(idx);
    if (!family_memorial_name(idx, nm))
        fp_strcpy(nm, role == FAMROLE_PET ? "Your pet" : role == FAMROLE_CHILD ? "Your child" : "Someone dear",
                  DOOMO_NAME_LEN);
    W.target = idx;
    doomo_snprintf(q, sizeof(q), lang_tr("In memory of %s."), nm);
    ui_menu_choice(-1, q, care_options(opts, 2), 2, mem_flowers);
}

/* ---- scene --------------------------------------------------------------- */
static void fam_enter(int arg)
{
    memset(&W, 0, sizeof(W));
    W.story_next = (uint8_t)doomo_town.day;
    remember_household_focus();
    if (arg == 1 && family_count() < family_cap()) add_member();   /* from a new house: build the family */
}

static void fam_update(void)
{
    int n, focus_ok = 1;
    fp_live();
    W.t++;
    if (W.choosing_pet) {
        int k = W.pet_kind;
        if (btn_pressed(BTN_B)) { W.choosing_pet = 0; audio_sfx(SFX_CANCEL); return; }
        if (btn_pressed(BTN_A)) { W.choosing_pet = 0; audio_sfx(SFX_SELECT); wz_ask_name(); return; }
        if (btn_repeat(BTN_LEFT | BTN_RIGHT)) k ^= 1;
        if (btn_repeat(BTN_UP)) k = (k + FAMPET_COUNT - 2) % FAMPET_COUNT;
        if (btn_repeat(BTN_DOWN)) k = (k + 2) % FAMPET_COUNT;
        if (k != W.pet_kind) { W.pet_kind = (uint8_t)k; audio_sfx(SFX_CURSOR); }
        return;
    }
    if (W.t > 6 && tip_once(TIP_FAMILY)) return;                      /* CL4 */
    if (btn_pressed(BTN_L | BTN_R | BTN_SELECT)) {
        W.tab ^= 1; W.sel = W.top = 0; remember_household_focus();
        W.memorial_focus = family_memorial_stamp(0);
        audio_sfx(SFX_BLIP); return;
    }
    if (W.tab == 0) focus_ok = household_restore_focus();
    else focus_ok = memorial_restore_focus();
    n = W.tab == 0 ? rows() : family_memorial_count();
    if (n) {
        if (btn_repeat(BTN_UP)) { W.sel = (W.sel + n - 1) % n; audio_sfx(SFX_CURSOR); }
        if (btn_repeat(BTN_DOWN)) { W.sel = (W.sel + 1) % n; audio_sfx(SFX_CURSOR); }
        if (n > vis() && btn_repeat(BTN_LEFT | BTN_RIGHT)) {
            int jump = btn_repeat(BTN_LEFT) ? -vis() : vis();
            W.sel = DOOMO_MAX(0, W.sel + jump);
            W.top = DOOMO_MAX(0, W.top + jump);
            audio_sfx(SFX_CURSOR);
        }
        W.sel = DOOMO_MIN(W.sel, n - 1);
        W.top = DOOMO_MIN(W.top, DOOMO_MAX(0, n - vis()));
        if (W.sel < W.top) W.top = W.sel;
        if (W.sel >= W.top + vis()) W.top = W.sel - vis() + 1;
    } else W.sel = W.top = 0;
    if (W.tab == 0) remember_household_focus();
    else W.memorial_focus = family_memorial_stamp(W.sel);
    if (W.tab == 0 && btn_pressed(BTN_A)) {
        int m = family_count();
        /* Do not confirm a replacement row on the frame a member leaves. */
        if (!focus_ok) { audio_sfx(SFX_ERROR); return; }
        audio_sfx(SFX_SELECT);
        if (W.sel < m) open_member(family_member(W.sel));
        else if (W.sel == m) ui_menu_choice(-1, lang_tr("Care for everyone"), care_options(care_top, 6), 6, care_top_pick);
        else if (W.sel == m + 1) add_member();
        else if (W.sel == time_row()) open_family_time();
        else if (playas_switch(back_target(), PLAYAS_SWITCH_TAGIN)) ui_toast(STR_ICON_STAR " Switched back!");
        return;
    }
    if (W.tab == 1 && n && btn_pressed(BTN_A)) {
        if (!focus_ok) { audio_sfx(SFX_ERROR); return; }
        audio_sfx(SFX_SELECT); open_memorial(W.sel); return;
    }
    if (btn_pressed(BTN_B)) {
        audio_sfx(SFX_CANCEL);
        if (scene_depth() > 1) scene_pop();
        else fp_goto_island(FP_ISLAND_ARG_RETURN);
    }
}

static uint8_t role_icon(int role)
{
    switch (role) {
    case FAMROLE_PARTNER: return ICON_HEART;
    case FAMROLE_CHILD: return ICON_EGG;
    case FAMROLE_PET: return ICON_STAR;
    case FAMROLE_HOUSEMATE: return ICON_SMILE;
    default: return ICON_HOUSE;
    }
}

/* F5: a 12 x 10 pixel pet for the household rows, one look per kind, bobbing a little. */
static int row_pet = -1;           /* set before draw_row: draw this pet kind instead of the icon */

static void pet_sprite(int x, int y, int kind, int t)
{
    uint8_t eye = PAL_RAMP(RAMP_STONE, 0), pale = PAL_WHITE;
    uint8_t body;
    y += ui_wave(t + kind * 9, 40, 1);
    switch (kind) {
    case FAMPET_IMPCAT:                       /* pink cat with little horns and a curly tail */
        body = PP(PAINT_ROSE, 1);
        plat_rect(x + 2, y + 4, 8, 5, body);  plat_rect(x + 3, y + 1, 6, 4, body);
        plat_rect(x + 3, y, 1, 1, PAL_UI_RED); plat_rect(x + 8, y, 1, 1, PAL_UI_RED);
        plat_rect(x + 10, y + 3, 1, 5, body); plat_rect(x + 9, y + 3, 1, 1, body);
        break;
    case FAMPET_HOUND:                        /* brown pup, floppy ears, a red collar */
        body = PAL_RAMP(RAMP_WOOD, 3);
        plat_rect(x + 1, y + 4, 9, 5, body);  plat_rect(x + 3, y + 1, 6, 4, body);
        plat_rect(x + 2, y + 1, 1, 3, PAL_RAMP(RAMP_WOOD, 1)); plat_rect(x + 9, y + 1, 1, 3, PAL_RAMP(RAMP_WOOD, 1));
        plat_rect(x + 4, y + 5, 4, 1, PAL_UI_RED); plat_rect(x + 10, y + 4, 1, 2, body);
        break;
    case FAMPET_BAT:                          /* grey bat, wings out */
        body = PAL_RAMP(RAMP_STONE, 3);
        plat_rect(x + 4, y + 2, 4, 6, body);
        plat_rect(x, y + 3, 4, 3, PAL_RAMP(RAMP_STONE, 2)); plat_rect(x + 8, y + 3, 4, 3, PAL_RAMP(RAMP_STONE, 2));
        plat_rect(x + 4, y + 1, 1, 1, body); plat_rect(x + 7, y + 1, 1, 1, body);
        break;
    case FAMPET_SLUG:                         /* a yellow slug with feelers */
        body = PP(PAINT_LEMON, 1);
        plat_rect(x + 1, y + 6, 10, 3, body); plat_rect(x + 8, y + 3, 3, 4, body);
        plat_rect(x + 8, y + 1, 1, 2, body);  plat_rect(x + 10, y + 1, 1, 2, body);
        break;
    case FAMPET_CROW:                         /* black crow with a gold beak */
        body = PAL_RAMP(RAMP_STONE, 1);
        plat_rect(x + 3, y + 4, 7, 5, body);  plat_rect(x + 2, y + 1, 5, 4, body);
        plat_rect(x, y + 3, 2, 1, PAL_UI_GOLD); plat_rect(x + 9, y + 6, 3, 1, body);
        pale = PAL_UI_GOLD;
        break;
    default:                                  /* bone hamster: round, pink, holding a bone */
        body = PP(PAINT_BUBBLEGUM, 1);
        plat_rect(x + 2, y + 3, 8, 6, body);  plat_rect(x + 3, y + 2, 6, 1, body);
        plat_rect(x + 2, y + 1, 2, 2, body);  plat_rect(x + 8, y + 1, 2, 2, body);
        plat_rect(x + 4, y + 8, 4, 1, pale);
        break;
    }
    plat_rect(x + 4, y + 3, 1, 1, eye);
    plat_rect(x + 7, y + 3, 1, 1, eye);
    if (kind == FAMPET_BAT || kind == FAMPET_SLUG) plat_rect(x + 5, y + 5, 2, 1, pale);
}

static void draw_row(int x, int y, int w, int rh, int sel, uint8_t icon, uint8_t color,
                     const char *line1, const char *line2)
{
    const UiStyle *st = ui_style(WIN_CUTE);
    if (sel) {
        fp_pill(x + 6, y, w - 8, rh - 2, st->accent_d, ui_darker(st->accent_d), ui_lighter(st->accent_d));
        ui_cursor(x - 2, y + 4);
    }
    if (row_pet >= 0) pet_sprite(x + 8, y + 3, row_pet, W.t);
    else fp_icon(x + 10, y + 3, icon, color);
    row_pet = -1;
    ui_text(x + 22, y + 1, line1, st->text);
    if (line2) ui_text(x + 22, y + 11, line2, st->text_dim);
}

static void fam_draw(void)
{
    int sw = fp_sw(), big = fp_big(), i, k, x = 8, w = sw - 16;
    int y0 = big ? 50 : 40, rh = 24, n = W.tab == 0 ? rows() : family_memorial_count();
    const UiStyle *st = ui_style(WIN_CUTE);
    char buf[64], nm[DOOMO_NAME_LEN], l2[48];
    ui_backdrop(WIN_CUTE, (uint32_t)fp_t());
    if (W.choosing_pet) {
        int cw = w / 2, ch = big ? 46 : 34, y = (fp_sh() - 3 * ch) / 2;
        ui_window(x - 2, y - 24, w + 4, 3 * ch + 27, WIN_CUTE);
        ui_text_center(sw / 2, y - 16, "Choose a pet", st->text);
        for (i = 0; i < FAMPET_COUNT; i++) {
            int cx = x + (i % 2) * cw, cy = y + (i / 2) * ch;
            if (i == W.pet_kind) {
                fp_pill(cx + 2, cy, cw - 4, ch - 2, st->accent_d, ui_darker(st->accent_d), ui_lighter(st->accent_d));
                ui_cursor(cx + 8, cy + ch / 2 - 6);
            }
            pet_sprite(cx + cw / 2 - 6, cy + ch / 2 - 13, i, W.t);
            ui_text_center(cx + cw / 2, cy + ch / 2 + 1, family_pet_kind_name(i), st->text);
        }
        ui_hint(STR_ICON_A " Choose  " STR_ICON_B " Back", WIN_CUTE);
        return;
    }
    ui_window(4, 2, sw - 8, big ? 30 : 24, WIN_CUTE);   /* ends above the tabs (y0 - 13) at both sizes */
    ui_text_center(sw / 2, 8, "Family", st->text);
    doomo_snprintf(buf, sizeof(buf), lang_tr("Household: %d of %d"), family_count(), family_cap());
    ui_text_center(sw / 2, big ? 22 : 17, buf, st->text_dim);
    ui_tabs(x, y0 - 13, tabs, 2, W.tab, WIN_CUTE);
    ui_window(x - 2, y0 - 2, w + 4, vis() * rh + 4, WIN_CUTE);
    if (W.tab == 1 && !n)
        ui_text_center(sw / 2, y0 + 20, "Nobody to remember. Hug your family!", st->text_dim);
    for (i = 0; i < vis() && W.top + i < n; i++) {
        int idx = W.top + i, y = y0 + i * rh, sel = idx == W.sel;
        if (W.tab == 0) {
            int m = family_count();
            if (idx < m) {
                int id = family_member(idx);
                const FamilyMember *f = family_find(id);
                int left, uplift;
                const char *status;
                if (!f) continue;
                left = family_stage_days_left(id);
                uplift = family_uplifted_kind(id);
                doomo_snprintf(l2, sizeof(l2), "%s - %s", lang_tr(role_names[f->role % FAMROLE_COUNT]),
                               lang_tr(f->role == FAMROLE_PET ? "Pet" : doomo_life_stage_names[f->stage % LIFE_COUNT]));
                if (left > 0)
                    doomo_snprintf(l2, sizeof(l2), lang_tr("%s - %s in %dd"), lang_tr(doomo_life_stage_names[f->stage % LIFE_COUNT]),
                                   lang_tr(doomo_life_stage_names[life_stage_next(f->stage) % LIFE_COUNT]), left);
                if (uplift >= 0)
                    doomo_snprintf(l2, sizeof(l2), lang_tr("Uplifted %s"), lang_tr(family_pet_kind_name(uplift)));
                if (f->role == FAMROLE_PET)
                    doomo_snprintf(l2, sizeof(l2), "%s - %s", lang_tr(family_pet_kind_name(family_pet_kind(id))),
                                   lang_tr(family_pet_hungry(id) ? "Hungry!" :
                                   family_uplift_check(id) == FAMUP_OK ? "Uplift ready" :
                                   family_pet_old(id) ? "Old" : "Fed"));
                status = care_status(id);
                if (status) doomo_snprintf(l2, sizeof(l2), "%s", status);
                else if (f->role != FAMROLE_PET) {
                    const DoomoResident *r = id < DOOMO_MAX_RESIDENTS ? fp_res(id) : NULL;
                    int need, value;
                    if (r && (need = weakest_need(r, &value, 0)) >= 0)
                        doomo_snprintf(l2, sizeof(l2), lang_tr("%s %d%% - needs care"), lang_tr(fp_stat_names[need]), value);
                    else if (days_uncared(id) >= 2)
                        doomo_snprintf(l2, sizeof(l2), lang_tr("Needs attention (%dd)"), days_uncared(id));
                    else if (family_bond_line(id)) doomo_snprintf(l2, sizeof(l2), "%s", family_bond_line(id));
                    else if (family_close_line(id)) doomo_snprintf(l2, sizeof(l2), "%s", family_close_line(id));
                }
                member_name(id, nm);
                if (f->role == FAMROLE_PET) {
                    row_pet = family_pet_kind(id);
                    doomo_snprintf(buf, sizeof buf, "%s  %dd", nm, family_pet_age_days(id));
                }
                draw_row(x, y, w, rh, sel, role_icon(f->role), PP(PAINT_ROSE, 1), row_pet >= 0 ? buf : nm, l2);
                if (id == playas_avatar()) fp_tag(x + w - 30, y + 3, "you", PAL_UI_GOLD, PAL_WHITE);
                else if (needs_care(id) || family_pet_hungry(id)) fp_bubble(x + w - 16, y + 12, ICON_CLOUD, PAL_UI_RED, W.t / 6);
            } else if (idx == m) {
                draw_row(x, y, w, rh, sel, ICON_HEART, PAL_UI_RED, "Care for everyone", "Play, talk, clean, comfort");
            } else if (idx == m + 1) {
                int full = family_count() >= family_cap();
                draw_row(x, y, w, rh, sel, ICON_STAR, PAL_UI_GOLD, "Add a member",
                         !family_creation_unlocked() ? "Finish Chapter 1: Welcome Home" :
                         full ? "The household is full" : "Move in, adopt, baby or pet");
            } else if (idx == time_row()) {
                draw_row(x, y, w, rh, sel, ICON_SMILE, PAL_UI_GOLD, lang_tr("Family time"), "Share a meal, play, tell stories");
            } else {
                member_name(back_target(), nm);
                draw_row(x, y, w, rh, sel, ICON_SMILE, PAL_UI_GOLD, "Switch back", nm);
            }
        } else {
            const FamilyMemorial *mm = family_memorial(idx);
            int stage = family_memorial_stage(idx), role = family_memorial_role(idx);
            if (!mm) continue;
            if (!family_memorial_name(idx, nm))
                fp_strcpy(nm, role == FAMROLE_PET ? "Your pet" : role == FAMROLE_CHILD ? "Your child" : "Someone dear",
                          DOOMO_NAME_LEN);
            if (LIFE_IS_MINOR(stage) || role == FAMROLE_PET)
                doomo_snprintf(l2, sizeof(l2), lang_tr("Day %u - always remembered"), (unsigned)mm->day);
            else
                doomo_snprintf(l2, sizeof(l2), lang_tr("Day %u - %s"), (unsigned)mm->day,
                               lang_tr(cause_names[mm->cause < FAMLOSS_COUNT ? mm->cause : 0]));
            draw_row(x, y, w, rh, sel, ICON_GHOST, PP(PAINT_CYAN, 0), nm, l2);
            for (k = 0; k < family_memorial_flowers(idx); k++) {        /* the posies left here */
                plat_rect(x + w - 14 + k * 4, y + 12, 1, 4, PAL_RAMP(RAMP_GRASS, 4));
                plat_rect(x + w - 15 + k * 4, y + 10, 3, 2, k == 1 ? PP(PAINT_LEMON, 1) : PP(PAINT_BUBBLEGUM, 1));
            }
        }
    }
    if (n > vis()) {
        ui_scroll_arrows(x + w - 4, y0 - 6, y0 + vis() * rh - 2, W.top > 0, W.top + vis() < n);
        ui_hint(W.tab ? STR_ICON_A " Flowers  " STR_ICON_ARROW_L STR_ICON_ARROW_R " Jump  L/R Tab  " STR_ICON_B " Back" :
                        STR_ICON_A " Open  " STR_ICON_ARROW_L STR_ICON_ARROW_R " Jump  L/R Tab  " STR_ICON_B " Back", WIN_CUTE);
    } else ui_hint(W.tab ? STR_ICON_A " Flowers  L/R Page  " STR_ICON_B " Back" : STR_ICON_A " Open  L/R Page  " STR_ICON_B " Back", WIN_CUTE);
    fp_fx_draw();
}

const DoomoScene SCENE_FAMILY = { "FAMILY", fam_enter, NULL, fam_update, fam_draw, 0 };
