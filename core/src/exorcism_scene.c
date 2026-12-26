/* exorcism_scene.c - SCENE_EXORCISM: Father Fuzz's ritual at the Church of
 * St. Cuddles (owner: life). arg = resident id (see exorcism.h).
 *
 *   intro    pastel church, Father Fuzz explains, the host's portrait
 *            twitches on the altar
 *   tools    pick holy water / sage / plush cross / rosary / salt / hymn
 *            book from the inventory, with a live odds preview
 *   phase 1  PRAYER RHYTHM - button prompts slide along a ribbon into a
 *            heart-shaped hit zone, on the beat (EXORCISM_BPM)
 *   phase 2  HOLY WATER - aim a heart reticle and lob flasks at the vape
 *            demon darting around the host's (shaking) portrait
 *   phase 3  TRUE NAME - pick the possessor (a real Hellvile citizen) from
 *            clues about their job, personality, cravings and bio
 *   verdict  the holy power meter fills ... success or failure
 *   result   confetti and hearts, or a snuffed candle; at the third
 *            failure "the exorcisms have failed... their soul is lost",
 *            and only then Father Fuzz offers to Lay them to Rest (with
 *            confirmation).
 *
 * The church rots from sugar pastel to blood red ("dread") as the ritual
 * goes on, and the demon taunts in speech bubbles and dialogue.
 */
#include "exorcism_int.h"
#include "sim_int.h"
#include "doomo/tips.h"
#include "doomo/unlocks.h"
#include "doomo/unlock_ids.h"       /* UL_STORY_SONG2 (the failure song's jukebox unlock) */

enum { ST_INTRO, ST_TOOLS, ST_PRAYER, ST_WATER, ST_NAME, ST_VERDICT, ST_RESULT,
       ST_LOST, ST_FAREWELL, ST_NODEMON, ST_WAIT };

#define NOTE_MAX 20
#define PRAYER_NOTES 16
#define TRAVEL 30                       /* ticks a prompt takes to arrive */
#define WATER_TICKS 600

typedef struct { int16_t tick; uint8_t btn; uint8_t judged; } Note;
typedef struct { int16_t t, x, y, active; } Throw;

static const uint32_t note_btn[6] = { BTN_A, BTN_B, BTN_LEFT, BTN_RIGHT, BTN_UP, BTN_DOWN };
static const char *const note_glyph[6] = { "A", "B", STR_ICON_ARROW_L,
                                           STR_ICON_ARROW_R, STR_ICON_ARROW_U, STR_ICON_ARROW_D };

static struct {
    int host, practice, state, st_t, next_state;
    unsigned items;
    int sel, odds, dread, dread_target, shake;
    /* prayer */
    Note notes[NOTE_MAX];
    int nnotes, pt, score, combo, best_combo, perfects, goods, misses, fb, fb_t, rhythm;
    /* holy water */
    int cx, cy, dx, dy, tx, ty, retarget, flasks, hits, need, demon_flash, water, water_done;
    Throw throws[2];
    int splash_x, splash_y, splash_t, splash_hit;
    /* true name */
    int choices[4], correct, clues, name_ok, picked, near;
    /* verdict */
    int chance, success, fails_before;
    char taunt[72];
    int taunt_t;
    DoomoLook dummy;
    int confetti_t;
    char typed[16];                     /* S3: EXS_REVERSE, the typed name */
} X;

/* ---------------------------------------------------------------------- */
/* helpers                                                                  */
static int W(void) { return plat_screen_w(); }
static int H(void) { return plat_screen_h(); }
static int BIG(void) { return plat_screen_h() >= 200; }
static int floor_y(void) { return H() * 62 / 100; }

static int fuzz_id(void)
{
    const DoomoResident *f = town_res(ROSTER_ID_FATHER_FUZZ);
    if (f && f->status == RES_ALIVE &&
        strncmp(f->name, roster_name(ROSTER_ID_FATHER_FUZZ), DOOMO_NAME_LEN) == 0)
        return ROSTER_ID_FATHER_FUZZ;
    return -1;
}

static void fuzz_say(const char *fmt, const char *a, const char *b)
{
    char line[200], buf[200];
    doomo_snprintf(line, sizeof(line), fmt, a ? a : "", b ? b : "");
    if (fuzz_id() >= 0) ui_say(fuzz_id(), line);
    else {
        doomo_snprintf(buf, sizeof(buf), "Father Fuzz: %s", line);
        ui_say(-1, buf);
    }
}

static const char *host_name(void)
{
    if (X.practice) return "Practice Plush";
    return town_res(X.host) ? town_res(X.host)->name : "???";
}

static int host_ref(void) { return X.practice ? -1 - X.host : X.host; }

static const char *demon_name(void)
{
    static char buf[DOOMO_NAME_LEN + 14];
    int ch[4], c;
    const DoomoResident *r;
    const char *n;
    /* --- S3: an authored possessor has its true name --- */
    const DoomoPossessor *ap = exorcism_authored(host_ref());
    if (ap && ap->name) { doomo_snprintf(buf, sizeof(buf), "%s", ap->name); return buf; }
    /* --- end S3 --- */
    c = exorcism_name_choices(host_ref(), ch);
    r = town_res(ch[c]);
    n = (r && r->status != RES_EMPTY) ? r->name : roster_name(ch[c]);
    doomo_snprintf(buf, sizeof(buf), "%s", n && n[0] ? n : "Nameless One");
    return buf;
}

static const DoomoImage *host_image(int expr)
{
    if (X.practice) return figure_image(&X.dummy, X.state == ST_RESULT && X.success ? RES_ALIVE
                                                                                     : RES_POSSESSED, expr);
    return portrait_image(X.host, expr);
}

/* --- S3: the ritual skins of the authored possessors (exorcism.h EXS_*) ---
 *   PRAYER_TIMING  Hattie / HAZE: the prayer is the timing game (A on the
 *                  prayer pattern 4-4, 4-2-2, 2-2-2-2) and the demon heckles
 *   NAME_TOMATO    Grampy / SOOTKIN: the names are tomatoes, one memory each
 *   TWO_FAITH      Lady Smog / FLUFFY: Fuzz's half forwards, then Nox's half
 *                  backwards (every prompt means its mirror: A/B, L/R, U/D)
 *   REVERSE        Sprinklepop: the true name is typed (EXF_TYPE_NAME)
 *   WISP_PROMPT    a rite-less wisp: one prompt, no water, no name
 * PRACTICE and STANDARD are the plain rite. */
static int skin(void)
{
    const DoomoPossessor *ap = exorcism_authored(host_ref());
    return ap ? ap->skin : EXS_STANDARD;
}

static int mirror_btn(int b) { return b ^ 1; }   /* A<->B, L<->R, U<->D (note_btn order) */
static int backwards(int i) { return skin() == EXS_TWO_FAITH && i >= X.nnotes / 2; }
/* --- end S3 --- */

static void taunt(const char *fmt, const char *a)
{
    doomo_snprintf(X.taunt, sizeof(X.taunt), fmt, a ? a : "");
    X.taunt_t = 70;
}

static void random_taunt(void)
{
    static const char *const t[] = {
        "This body is MINE now. So squishy!",
        "Your prayers tickle, little lamb.",
        "Hehehe! %s can't hear you!",
        "Cozy in here. Smells like cupcakes.",
        "Try harder, Fuzzball!",
        "I'll never leave! NEVER!",
        "%s's dreams taste like candy floss."
    };
    taunt(t[rng_range(&doomo_rng, DOOMO_COUNTOF(t))], host_name());
}

static void goto_state(int s)
{
    X.state = s;
    X.st_t = 0;
    X.sel = 0;
}

static void leave_scene(void)
{
    if (scene_depth() > 1) scene_pop();
    else scene_set(&SCENE_TITLE, 0);
}

/* dialogue callbacks */
static void cb_to_tools(void) { goto_state(ST_TOOLS); }
static void cb_exit(void) { leave_scene(); }

/* ---------------------------------------------------------------------- */
/* setup                                                                    */
static void make_dummy(void)
{
    DoomoResident r;
    resident_default(&r);
    RES_SET_SPECIES(&r, SPECIES_PLUSHIE);
    RES_SET_LOOK(&r, GF_SKIN, 8 + PAINT_CARAMEL);
    RES_SET_LOOK(&r, GF_EYE_STYLE, EYE_BUTTON);
    RES_SET_LOOK(&r, GF_EYE_COLOR, PAINT_JET);
    RES_SET_LOOK(&r, GF_MOUTH_STYLE, MOUTH_STITCHED);
    RES_SET_LOOK(&r, GF_EARS, EARS_BEAR);
    RES_SET_LOOK(&r, GF_MARKING, MARK_STITCHES);
    RES_SET_LOOK(&r, GF_MARKING_COLOR, PAINT_ROSE);
    RES_SET_LOOK(&r, GF_HAIR_STYLE, HAIR_BALD);
    RES_SET_LOOK(&r, GF_TOP, TOP_NONE);
    RES_SET_LOOK(&r, GF_ACCESSORY, ACC_BOWTIE);
    RES_SET_LOOK(&r, GF_ACCESSORY_COLOR, PAINT_BUBBLEGUM);
    RES_SET_LOOK(&r, GF_CHEEKS, CHEEK_BLUSH);
    X.dummy = (*RES_LOOK_VIEW(&r));
}

/* --- S3: the prayer pattern (story_vm.h TPAT_PRAYER), all on A --- */
static void build_prayer_notes(int wisp)
{
    static const uint8_t gaps[9] = { 8, 8, 8, 4, 4, 4, 4, 4, 4 };   /* half-beats: 4-4, 4-2-2, 2-2-2-2 */
    int i, beat2 = 8;
    X.nnotes = wisp ? 1 : 10;
    for (i = 0; i < X.nnotes; i++) {
        X.notes[i].tick = (int16_t)(beat2 * EXORCISM_TICKS_PER_BEAT / 2);
        X.notes[i].btn = 0;
        X.notes[i].judged = 0;
        beat2 += gaps[i % 9];
    }
}
/* --- end S3 --- */

static void build_notes(void)
{
    DoomoRng rng;
    int i, beat2 = 8, last = -1, rep = 0;        /* half-beats; 4-beat count-in */
    const DoomoResident *r = town_res(X.host);
    if (skin() == EXS_PRAYER_TIMING || skin() == EXS_WISP_PROMPT) {      /* S3 */
        build_prayer_notes(skin() == EXS_WISP_PROMPT);
        return;
    }
    rng_seed(&rng, 0xBEA7u ^ (uint32_t)X.host * 7919u ^
                   (r && !X.practice ? (uint32_t)r->exorcism * 131u : 77u));
    X.nnotes = PRAYER_NOTES;
    for (i = 0; i < X.nnotes; i++) {
        int b = rng_range(&rng, 6);
        if (b == last && ++rep >= 2) { b = (b + 1 + rng_range(&rng, 5)) % 6; rep = 0; }
        if (b != last) rep = 0;
        last = b;
        X.notes[i].tick = (int16_t)(beat2 * EXORCISM_TICKS_PER_BEAT / 2);
        X.notes[i].btn = (uint8_t)b;
        X.notes[i].judged = 0;
        beat2 += (i % 4 == 3) ? 3 : (rng_range(&rng, 4) == 0 && (beat2 & 1) == 0) ? 1 : 2;
    }
}

/* SP7: the retained stage's records live in the scene scratch (a cache: re-bound, and so
 * forgotten, whenever another scene took the scratch; scene.h) */
#define EXO_SCRATCH_TAG SAVE_EXT_TAG('E', 'X', 'O', 'S')
/* (SP7) the true-name window's clue lines and names, worked out once per host and clue count
 * instead of on every frame the window is drawn (the roster lookups were ~6 ms a GBA frame);
 * kept after the stage's records in the same scratch block */
typedef struct {
    int32_t ref;
    int8_t  clues, ok, pad[2];
    char    clue[4][80];
    char    name[4][DOOMO_NAME_LEN + 14];
} NameCache;
static NameCache *exo_nc;
/* the cast out's confetti lies on the kept frame (backdrop.h, StageLitter); the PS1 draws every frame in full */
#if defined(DOOMO_PLATFORM_PS1)
#define EXO_LITTER 0
#else
#define EXO_LITTER 1
static StageLitter *exo_litter;
#endif
static const DoomoImage *ly_host_img, *ly_fuzz_img;   /* the layers' figures of this frame (fetched in the first pass) */
static void *exo_scratch_claim(void)
{
    uint32_t off = (stage_mem_bytes() + 3u) & ~3u, off2 = (off + (uint32_t)sizeof(NameCache) + 3u) & ~3u;
    uint32_t off3 = (off2 + exo_aura_bytes() + 3u) & ~3u;
    uint8_t *p = (uint8_t *)scene_scratch(EXO_SCRATCH_TAG, off3 + (EXO_LITTER ? 2u * (uint32_t)sizeof(StageLitter) : 0u));
#if EXO_LITTER
    exo_litter = p ? (StageLitter *)(void *)(p + off3) : NULL;
    if (exo_litter) exo_litter[0].serial = exo_litter[1].serial = 0;
#endif
    exo_nc = p ? (NameCache *)(void *)(p + off) : NULL;
    if (exo_nc) exo_nc->ok = 0;
    exo_aura_bind(p ? p + off2 : NULL);           /* (G2-EX) after the name cache */
    return p;
}
static void stage_mem(void)
{
    if (!scene_scratch_mine(EXO_SCRATCH_TAG)) stage_bind(exo_scratch_claim());
}

static void exo_enter(int arg)
{
    const DoomoResident *r;
    memset(&X, 0, sizeof(X));
    ly_host_img = ly_fuzz_img = NULL;               /* (G2-EX) the first pictures of a ritual are not held (host_layer) */
    stage_bind(exo_scratch_claim());
    X.host = arg;
    r = town_res(arg);
    make_dummy();
    sim_ensure_init();
    if (arg < 0 || arg >= DOOMO_MAX_RESIDENTS || !r || r->status == RES_EMPTY) {
        X.practice = 1;
        X.host = arg < 0 ? -1 - arg : arg;        /* host_ref() gives a stable id */
        if (X.host < 0 || X.host >= DOOMO_MAX_RESIDENTS) X.host = 0;
    }
    X.cx = W() / 2;
    X.cy = H() / 2;
    audio_music(SONG_CHURCH);
    ui_dialog_style(WIN_CUTE);
    if (!X.practice && r->status == RES_SOUL_LOST) {
        X.dread = X.dread_target = 15;
        goto_state(ST_LOST);
        return;
    }
    if (!X.practice && r->status != RES_POSSESSED) {
        goto_state(ST_NODEMON);
        if (r->status == RES_DEAD)
            fuzz_say("%s rests in the graveyard now. Let's leave flowers instead.", host_name(), NULL);
        else
            fuzz_say("%s is perfectly fine! No demons here, just good vibes.", host_name(), NULL);
        ui_say_done(cb_exit);
        return;
    }
    goto_state(ST_INTRO);
    X.dread = X.dread_target = 2;
    if (X.practice) {
        fuzz_say("Welcome to St. Cuddles! Let's practise the ritual on this old plush.", NULL, NULL);
        fuzz_say("Don't worry, the demon in it is only a teeny one. Probably.", NULL, NULL);
    } else {
        fuzz_say("Oh my stars... %s has a demon inside! Quick, to the altar!", host_name(), NULL);
        if (exorcism_fails(X.host) > 0)
            fuzz_say("It's dug in deeper since last time. %s more failure%s and their soul is lost.",
                     exorcism_tries_left(X.host) == 1 ? "One" : "Two",
                     exorcism_tries_left(X.host) == 1 ? "" : "s");
    }
    fuzz_say("We need faith, holy water and the demon's TRUE NAME. Pick your tools!", NULL, NULL);
    ui_say_done(cb_to_tools);
}

static void exo_leave(void)
{
    ui_dialog_style(WIN_CUTE);
}

/* ---------------------------------------------------------------------- */
/* phase transitions                                                        */
static void begin_prayer(void)
{
    goto_state(ST_PRAYER);
    build_notes();
    X.pt = -1;
    X.dread_target = 5;
    audio_music(SONG_EXORCISM);
}
static void cb_prayer(void) { begin_prayer(); }

/* A failed ritual plays "Prayer of the Dead" (mml_prayer_of_the_dead.c) on its result screen. In Story Mode hearing it puts
 * it on the jukebox shelf: the same quiet unlock as story.c's story_unlock_quiet, done here so the scene calls nothing new. */
static void prayer_heard(void)
{
    int id = UL_STORY_SONG2(SONG_PRAYER_OF_THE_DEAD);
    if (doomo_town.mode == TOWN_STORY && id < DOOMO_UNLOCK_BITS && unlock_by_id(id) && !unlock_has(id))
        doomo_town.unlocks[id >> 3] |= (uint8_t)(1u << (id & 7));
}

static void begin_water(void)
{
    int i;
    goto_state(ST_WATER);
    X.flasks = 6 + ((X.items & (1u << EXI_HOLY_WATER)) ? 3 : 0);
    X.need = 4 - ((X.items & (1u << EXI_PLUSH_CROSS)) ? 1 : 0);
    X.hits = 0;
    X.water_done = 0;
    X.cx = W() / 2;
    X.cy = H() / 2;
    X.dx = (W() / 2) << 8;
    X.dy = (H() / 2 - 20) << 8;
    X.tx = W() / 2;
    X.ty = H() / 2;
    for (i = 0; i < 2; i++) X.throws[i].active = 0;
    X.dread_target = 8;
}
static void cb_water(void) { begin_water(); }

/* --- S3: EXS_REVERSE: the true name is typed, letter by letter --- */
static void same_name(const char *a, const char *b, int *ok)
{
    while (*a && *b) {
        char x = *a++, y = *b++;
        if (x >= 'a' && x <= 'z') x = (char)(x - 32);
        if (y >= 'a' && y <= 'z') y = (char)(y - 32);
        if (x != y) { *ok = 0; return; }
    }
    *ok = !*a && !*b;
}

static void cb_typed(int done)
{
    const DoomoPossessor *ap = exorcism_authored(host_ref());
    int ok = 0;
    if (done && ap && ap->name) same_name(X.typed, ap->name, &ok);
    X.name_ok = ok;
    X.picked = X.st_t;
    X.shake = ok ? 6 : 10;
    audio_sfx(ok ? SFX_DEMON_PAIN : SFX_DEMON_ROAR);
    taunt(ok ? "...You SPELLED it. Nobody spells it." : "Hee. Hee. Close.", NULL);
}
/* --- end S3 --- */

static void begin_name(void)
{
    goto_state(ST_NAME);
    if (skin() == EXS_REVERSE) {                                          /* --- S3 --- */
        X.picked = -1;
        X.correct = -1;
        X.near = -1;
        X.clues = 4;
        X.typed[0] = 0;
        ui_text_entry("Type its true name:", X.typed, (int)sizeof(X.typed), cb_typed);
        return;
    }                                                                     /* --- end S3 --- */
    exorcism_name_choices(host_ref(), X.choices);
    X.correct = exorcism_name_answer(host_ref());          /* S3: -1 = never offered */
    X.near = -1;
    X.clues = 1 + (X.rhythm >= 50) + (X.rhythm >= 85) + ((X.items & (1u << EXI_HYMN_BOOK)) != 0);
    if (X.clues > 4) X.clues = 4;
    X.picked = -1;
    X.dread_target = 11;
}
static void cb_name(void) { begin_name(); }

static void begin_verdict(void)
{
    goto_state(ST_VERDICT);
    X.chance = exorcism_chance(X.odds, X.rhythm, X.water, X.name_ok);
}

static void start_ritual(void)
{
    int i;
    if (!X.practice)
        for (i = 0; i < EXI_COUNT; i++)
            if ((X.items & (1u << i)) && !opt_get(OPT_CHEAT_INFINITE_CANDY))
                inv_take(doomo_exorcism_items[i], 1);
    X.odds = X.practice ? exorcism_odds_with(-1, X.items) : exorcism_odds_with(X.host, X.items);
    goto_state(ST_WAIT);
    audio_sfx(SFX_HOLY);
    switch (skin()) {                                                    /* --- S3 --- */
    case EXS_PRAYER_TIMING:
        fuzz_say("This one heckles. Pray on the beat with " STR_ICON_A " and don't laugh. "
                 "Whatever it says, don't laugh.", NULL, NULL);
        break;
    case EXS_TWO_FAITH:
        fuzz_say("My half goes forwards. Mother Nox's half goes backwards: "
                 "when the prompts turn purple, press the opposite!", NULL, NULL);
        break;
    case EXS_WISP_PROMPT:
        fuzz_say("No rite for a wisp. Just one gentle " STR_ICON_A ", when it reaches the heart.", NULL, NULL);
        break;
    default:
        fuzz_say("Phase one: pray with me! Press each button as it reaches the heart. "
                 "Keep to the beat!", NULL, NULL);
        break;
    }                                                                    /* --- end S3 --- */
    ui_say_done(cb_prayer);
}

/* ---------------------------------------------------------------------- */
/* update                                                                   */
static void update_tools(void)
{
    int rows = EXI_COUNT + 1;
    if (X.st_t > 6 && tip_once(TIP_EXORCISM)) return;               /* CL4: the three phases, once */
    if (btn_repeat(BTN_UP)) { X.sel = (X.sel + rows - 1) % rows; audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { X.sel = (X.sel + 1) % rows; audio_sfx(SFX_CURSOR); }
    if (btn_pressed(BTN_START)) { start_ritual(); return; }
    if (btn_pressed(BTN_B)) {
        audio_sfx(SFX_CANCEL);
        goto_state(ST_WAIT);
        fuzz_say("Come back when you're ready. Hurry though - demons get comfy fast.", NULL, NULL);
        ui_say_done(cb_exit);
        return;
    }
    if (btn_pressed(BTN_A)) {
        if (X.sel == EXI_COUNT) { start_ritual(); return; }
        if (X.items & (1u << X.sel)) { X.items &= ~(1u << X.sel); audio_sfx(SFX_CANCEL); }
        else if (X.practice || opt_get(OPT_CHEAT_INFINITE_CANDY) ||
                 inv_count(doomo_exorcism_items[X.sel]) > 0) {
            X.items |= 1u << X.sel;
            audio_sfx(SFX_SELECT);
        } else {
            audio_sfx(SFX_ERROR);
            ui_toast("You don't have any! (Try the shop)");
        }
    }
    X.odds = X.practice ? exorcism_odds_with(-1, X.items) : exorcism_odds_with(X.host, X.items);
}

static void judge(int i, int kind)
{
    X.notes[i].judged = (uint8_t)kind;
    X.fb = kind;
    X.fb_t = 0;
    if (kind == 1) { X.score += 100; X.perfects++; X.combo++; audio_sfx(SFX_SPARKLE); }
    else if (kind == 2) { X.score += 60; X.goods++; X.combo++; audio_sfx(SFX_BLIP); }
    else {
        X.misses++;
        X.combo = 0;
        X.shake = 6;
        audio_sfx(SFX_DEMON_ROAR);
        if (rng_range(&doomo_rng, 3) == 0) taunt("MISSED! Hahaha!", NULL);
    }
    if (X.combo > X.best_combo) X.best_combo = X.combo;
}

static void update_prayer(void)
{
    int i, perfect = (X.items & (1u << EXI_SAGE)) ? 4 : 3, good = (X.items & (1u << EXI_SAGE)) ? 8 : 6;
    int last_tick = X.notes[X.nnotes - 1].tick;
    X.pt++;
    if (X.pt >= 0 && X.pt % EXORCISM_TICKS_PER_BEAT == 0 && X.pt <= last_tick &&
        (X.pt / EXORCISM_TICKS_PER_BEAT) % 4 == 0)
        audio_sfx(SFX_BELL);
    if (X.pt == 2 * EXORCISM_TICKS_PER_BEAT * 3 && skin() != EXS_PRAYER_TIMING) random_taunt();
    if (skin() == EXS_PRAYER_TIMING && X.pt > 0 && X.pt % (EXORCISM_TICKS_PER_BEAT * 5) == 0) {   /* --- S3: heckles --- */
        static const char *const heckle[6] = { "What's brown and sticky?", "...A stick.", "Hee. Hee.",
                                               "Knock knock.", "You're off the beat!", "Is this thing on?" };
        taunt(heckle[(X.pt / (EXORCISM_TICKS_PER_BEAT * 5) - 1) % 6], NULL);
    }
    if (skin() == EXS_TWO_FAITH && X.nnotes > 1 && X.pt == X.notes[X.nnotes / 2].tick - TRAVEL)
        taunt("NOX: Ours goes backwards.", NULL);                                         /* --- end S3 --- */
    /* button presses: the earliest open note in the window */
    for (i = 0; i < 6; i++) {
        int n, best = -1, bd = 999;
        if (!btn_pressed(note_btn[i])) continue;
        for (n = 0; n < X.nnotes; n++) {
            int d = X.pt - X.notes[n].tick;
            if (X.notes[n].judged) continue;
            if (d < -good || d > good) continue;
            if ((d < 0 ? -d : d) < bd) { bd = d < 0 ? -d : d; best = n; }
        }
        if (best < 0) continue;                     /* a stray press is free */
        if ((backwards(best) ? mirror_btn(X.notes[best].btn) : X.notes[best].btn) != i) judge(best, 3);   /* S3 */
        else judge(best, bd <= perfect ? 1 : 2);
    }
    for (i = 0; i < X.nnotes; i++)
        if (!X.notes[i].judged && X.pt - X.notes[i].tick > good) judge(i, 3);
    if (X.pt > last_tick + EXORCISM_TICKS_PER_BEAT * 2) {
        X.rhythm = X.score / (X.nnotes > 0 ? X.nnotes : 1);
        goto_state(ST_WAIT);
        if (skin() == EXS_WISP_PROMPT) {                         /* S3: no water, no name */
            X.water = 100;
            X.name_ok = 1;
            begin_verdict();
            return;
        }
        if (X.rhythm >= 85) fuzz_say("Beautiful! Your faith is blinding!", NULL, NULL);
        else if (X.rhythm >= 50) fuzz_say("Good, good! The demon is wobbling!", NULL, NULL);
        else fuzz_say("Oh dear, a bit off-key... but it's rattled!", NULL, NULL);
        fuzz_say("Phase two: holy water! Aim with the D-pad, throw with " STR_ICON_A "!", NULL, NULL);
        ui_say_done(cb_water);
    }
}

static void water_geom(int *hx, int *hy, int *hw, int *hh)
{
    *hx = W() / 2;
    *hy = H() / 2 + 6;
    *hw = PORTRAIT_W * (BIG() ? 2 : 1) + 10;
    *hh = PORTRAIT_H * (BIG() ? 2 : 1) + 10;
}

static void end_water(void)
{
    X.water = X.hits >= X.need ? 100 : X.hits * 100 / (X.need > 0 ? X.need : 1);
    X.water_done = 1;
    goto_state(ST_WAIT);
    if (X.hits >= X.need) fuzz_say("It's soaked and shivering! Now for the true name!", NULL, NULL);
    else fuzz_say("Drat, it's still slippery... no matter. Its NAME, quickly!", NULL, NULL);
    ui_say_done(cb_name);
}

static void update_water(void)
{
    int i, hx, hy, hw, hh, spd = BIG() ? 4 : 3, slow = (X.items & (1u << EXI_SALT)) != 0;
    water_geom(&hx, &hy, &hw, &hh);
    if (X.water_done) return;
    if (btn_down(BTN_LEFT)) X.cx -= spd;
    if (btn_down(BTN_RIGHT)) X.cx += spd;
    if (btn_down(BTN_UP)) X.cy -= spd;
    if (btn_down(BTN_DOWN)) X.cy += spd;
    X.cx = DOOMO_CLAMP(X.cx, 8, W() - 8);
    X.cy = DOOMO_CLAMP(X.cy, 16, H() - 12);
    /* the demon darts around the host */
    if (--X.retarget <= 0 || (((X.dx >> 8) - X.tx) * ((X.dx >> 8) - X.tx) +
                              ((X.dy >> 8) - X.ty) * ((X.dy >> 8) - X.ty)) < 16) {
        X.tx = hx - hw / 2 - 30 + rng_range(&doomo_rng, hw + 60);
        X.ty = hy - hh / 2 - 6 + rng_range(&doomo_rng, hh + 12);
        X.retarget = (slow ? 50 : 30) + rng_range(&doomo_rng, 30);
    }
    {
        int div = slow ? 16 : 10;
        if (X.st_t % 90 > 70) div = slow ? 9 : 5;                /* a sudden dash */
        X.dx += (((X.tx << 8) - X.dx) / div);
        X.dy += (((X.ty << 8) - X.dy) / div);
    }
    if (X.demon_flash > 0) X.demon_flash--;
    if (X.st_t % 200 == 100) random_taunt();
    /* throwing */
    if (btn_pressed(BTN_A) && X.flasks > 0) {
        for (i = 0; i < 2; i++)
            if (!X.throws[i].active) {
                X.throws[i].active = 1;
                X.throws[i].t = 0;
                X.throws[i].x = (int16_t)X.cx;
                X.throws[i].y = (int16_t)X.cy;
                X.flasks--;
                audio_sfx(SFX_CURSOR);
                break;
            }
    }
    for (i = 0; i < 2; i++) {
        Throw *th = &X.throws[i];
        if (!th->active) continue;
        if (++th->t >= 12) {
            int ddx = th->x - (X.dx >> 8), ddy = th->y - (X.dy >> 8), r = BIG() ? 18 : 15;
            th->active = 0;
            X.splash_x = th->x;
            X.splash_y = th->y;
            X.splash_t = 1;
            X.splash_hit = ddx * ddx + ddy * ddy <= r * r;
            if (X.splash_hit) {
                X.hits++;
                X.demon_flash = 14;
                X.shake = 5;
                audio_sfx(SFX_DEMON_PAIN);
                taunt(X.hits >= X.need ? "AAARGH! I'M MELTING!" : "EEK! COLD! COLD!", NULL);
                X.tx = (X.dx >> 8) + (ddx > 0 ? -30 : 30);
                X.retarget = 20;
            } else {
                audio_sfx(SFX_SPLASH);
                if (rng_range(&doomo_rng, 3) == 0) taunt("Missed me, missed me!", NULL);
            }
        }
    }
    if (X.splash_t > 0 && ++X.splash_t > 16) X.splash_t = 0;
    if (X.hits >= X.need || X.st_t >= WATER_TICKS ||
        (X.flasks == 0 && !X.throws[0].active && !X.throws[1].active && X.splash_t == 0))
        end_water();
}

static void update_name(void)
{
    if (X.picked >= 0) {
        if (X.st_t > X.picked + 50) begin_verdict();
        return;
    }
    if (skin() == EXS_REVERSE) return;                     /* S3: the text entry answers */
    if (btn_repeat(BTN_LEFT) || btn_repeat(BTN_RIGHT)) { X.sel ^= 1; audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_UP) || btn_repeat(BTN_DOWN)) { X.sel ^= 2; audio_sfx(SFX_CURSOR); }
    if (btn_pressed(BTN_A)) {
        /* --- S3: the board judges authored picks (near miss, herring) --- */
        int res = exorcism_name_pick(host_ref(), X.sel);
        if (res == EXP_NEAR_MISS) {
            X.near = X.sel;                    /* no strike: pick again */
            X.shake = 3;
            audio_sfx(SFX_DEMON_ROAR);
            taunt("That's what I'm WEARING.", NULL);
            return;
        }
        X.name_ok = res == EXP_RIGHT;
        X.picked = X.st_t;
        X.shake = res == EXP_HERRING ? 10 : 6;
        if (X.name_ok) {
            audio_sfx(SFX_DEMON_PAIN);
            taunt("NOOO! How do you know my NAME?!", NULL);
        } else if (res == EXP_HERRING) {
            audio_sfx(SFX_DEMON_ROAR);
            taunt("Hee. Hee. Wrong ghost.", NULL);
        } else {
            audio_sfx(SFX_DEMON_ROAR);
            taunt("WRONG! Hahahaha!", NULL);
        }
        /* --- end S3 --- */
    }
}

static void cb_lost_confirm(int yes)
{
    if (yes && !X.practice && sim_can_lay_to_rest(X.host)) {
        sim_lay_to_rest(X.host, DEATH_LAID_TO_REST);
        audio_sfx(SFX_BELL);
        goto_state(ST_FAREWELL);
        X.dread_target = 6;
    } else {
        leave_scene();
    }
}

static void cb_lost_choice(int c)
{
    char q[96];
    if (c == 0) {
        doomo_snprintf(q, sizeof(q), "Lay %s to rest forever? This cannot be undone.", host_name());
        ui_confirm(q, cb_lost_confirm);
    } else {
        leave_scene();
    }
}

static void lost_talk(void)
{
    static const char *const opts[2] = { "Lay to rest", "Not yet..." };
    fuzz_say("I'm so sorry. The exorcisms have failed... %s's soul is lost.", host_name(), NULL);
    fuzz_say("There is one last kindness. We could lay %s to rest, and let them find peace.",
             host_name(), NULL);
    if (fuzz_id() >= 0) ui_choice(fuzz_id(), "What should we do?", opts, 2, cb_lost_choice);
    else ui_choice(-1, "Father Fuzz: What should we do?", opts, 2, cb_lost_choice);
}

static void exo_update(void)
{
    X.st_t++;
    if (X.shake > 0 && (X.st_t & 1)) X.shake--;
    if (X.taunt_t > 0) X.taunt_t--;
    if (X.fb_t < 60) X.fb_t++;
    if (X.st_t % 5 == 0 && X.dread != X.dread_target) X.dread += X.dread < X.dread_target ? 1 : -1;
    switch (X.state) {
    case ST_TOOLS: update_tools(); break;
    case ST_PRAYER: update_prayer(); break;
    case ST_WATER: update_water(); break;
    case ST_NAME: update_name(); break;
    case ST_VERDICT:
        if (X.st_t == 75) {
            X.success = rng_range(&doomo_rng, 100) < X.chance;
            if (exorcism_forced_result(host_ref()) >= 0) X.success = exorcism_forced_result(host_ref());   /* S3 */
            if (!X.practice) {
                X.fails_before = exorcism_fails(X.host);
                exorcism_apply(X.host, X.success);
            }
            goto_state(ST_RESULT);
            X.dread_target = X.success ? 0 : 12;
            if (X.success) {
                X.dread = 3;
                audio_sfx(SFX_DEMON_DIE);
                audio_music(SONG_VICTORY);
            } else {
                audio_sfx(SFX_SAD);
                audio_music(SONG_PRAYER_OF_THE_DEAD);
                if (!X.practice) prayer_heard();
                X.shake = 8;
            }
        }
        break;
    case ST_RESULT:
        if (X.st_t == 20 && X.success) audio_sfx(SFX_CONFETTI);
        if (!X.success && !X.practice && town_res(X.host)->status == RES_SOUL_LOST) {
            /* the moment it all goes wrong: hold, then the lights go out */
            if (X.st_t == 110) { audio_sfx(SFX_BELL); X.dread_target = 15; }
            if (X.st_t >= 170) { goto_state(ST_LOST); audio_music(SONG_SAD); }
            break;
        }
        if (X.st_t > 30 && btn_pressed(BTN_A | BTN_B | BTN_START)) {
            audio_sfx(SFX_SELECT);
            leave_scene();
        }
        break;
    case ST_LOST:
        if (X.st_t == 1) { audio_music(SONG_SAD); X.dread_target = 15; }
        if (X.st_t == 20 || X.st_t == 50 || X.st_t == 80) audio_sfx(SFX_BELL);
        if (X.st_t == 110) lost_talk();
        if (X.st_t > 120 && btn_pressed(BTN_B)) leave_scene();
        if (X.st_t > 120 && btn_pressed(BTN_A)) lost_talk();
        break;
    case ST_FAREWELL:
        if (X.st_t > 40 && btn_pressed(BTN_A | BTN_B | BTN_START)) leave_scene();
        break;
    default: break;
    }
}

/* ---------------------------------------------------------------------- */
/* drawing                                                                  */
/* ---- SP7: the frame as layers over the kept church (backdrop.h, docs/EXORCISM_SPEED.md) ----
 * exo_draw runs twice: pass 1 declares every layer's box and key (and fetches the portrait
 * images, once, in the old order), pass 2 draws the layers the stage asks for (all of them when
 * the platform keeps no backdrop: the old picture, call for call). A layer's box holds every
 * pixel it draws, shading and shadows included; its key changes whenever its pixels do. */
enum { LY_AURA = EXO_PARTS, LY_HOST, LY_CANDLES, LY_FUZZ, LY_DEMON, LY_U0 };
static int lpass;                               /* 1: declare, 2: draw */
static int ly_fetch;                            /* this pass fetches the portrait images */
/* (ly_host_img, ly_fuzz_img: the host's and Fuzz's pictures of this frame, above exo_enter) */

static uint32_t hk(uint32_t h, uint32_t v)
{
    h = (h ^ v) * 16777619u;
    return h ^ (h >> 15);
}

static uint32_t hk_str(uint32_t h, const char *s)
{
    while (s && *s) h = hk(h, (uint8_t)*s++);
    return h;
}

static uint32_t hk_img(uint32_t h, const DoomoImage *img)
{
    return img ? hk(hk(h, (uint32_t)(uintptr_t)img->pix), img->uid ^ (uint32_t)img->w << 16 ^ img->h)
               : hk(h, 0x5EEDu);
}

/* pass 1: declare layer id and return 0; pass 2: 1 when it is to be drawn. (G2-EX) clip = 1 for a layer that
 * draws only with plat_rect, plat_shade_rect and plat_image at scale 1 (no text, lines or scaled images): the
 * stage may draw it clipped to the part of the dirty set in its box, which is what CLIPPED does (backdrop.h).
 * One function, and callers never take its address (a taken address would make it resident on the PS1). */
static int LX(int clip, int id, int x, int y, int w, int h, uint32_t key)
{
    if (lpass == 1) {
        key = hk(key, (uint32_t)X.state * 131u + (uint32_t)id);
        if (clip) stage_layer_clip(id, x, y, w, h, key);
        else stage_layer(id, x, y, w, h, key);
        return 0;
    }
    return stage_draw(id);
}
#define L(...)  LX(0, __VA_ARGS__)
#define LC(...) LX(1, __VA_ARGS__)
#define CLIPPED(id, call)                                                   \
    do {                                                                    \
        int cn_ = stage_clip_open(id), ck_;                                 \
        if (cn_ <= 0) {                                                     \
            call;                                                           \
        } else {                                                            \
            for (ck_ = 0; ck_ < cn_; ck_++) {                               \
                stage_clip_pass(ck_, cn_);                                  \
                call;                                                       \
            }                                                               \
            stage_clip_close();                                             \
        }                                                                   \
    } while (0)

/* pass 1: layer id paints the window or button at x, y, w, h over whatever is under it but for its round corners
 * (radius 4 or less) */
static void solid(int id, int x, int y, int w, int h)
{
    if (lpass != 1) return;
    stage_solid(id, x, y + 4, w, h - 8);
    stage_solid(id, x + 4, y, w - 8, h);
}

/* the host's frame at (cx, cy) (exo_host_frame), its outer w / h in *w, *h */
static void host_layer(int cx, int cy, int scale, int expr, uint32_t t, int *w, int *h)
{
    const DoomoImage *img;
    int sh = X.shake + (X.dread >= 8 && (t & 31) < 3 ? 1 : 0), fw, fh, dx = 0, dy = 0, pulse = 0;
    uint32_t k;
    if (ly_fetch) {
        /* (G2-EX) the host holds one pose (no blink, breath or aura frames; not on the PS1: exorcism_int.h). The
         * ritual's first picture is fetched as before: a held pose with no picture of this look to stand in is
         * drawn at once and its sliced job run in the same frame too (+43 ms on the GBA's first frame) */
        int hold = EXO_HOLD_STILL && ly_host_img;
        if (hold) portrait_hold(1);
        ly_host_img = host_image(expr);
        if (hold) portrait_hold(0);
    }
    img = ly_host_img;
    fw = (img ? img->w : PORTRAIT_W) * scale + 10;
    fh = (img ? img->h : PORTRAIT_H) * scale + 10;
    if (sh > 0) {                                   /* exo_host_frame's shake */
        uint32_t hsh = doomo_hash32(t * 2654435761u);
        dx = (int)(hsh % (uint32_t)(sh * 2 + 1)) - sh;
        dy = (int)((hsh >> 8) % (uint32_t)(sh + 1)) - sh / 2;
    }
    if (X.dread > 3) pulse = ui_wave((int)t, 24, 2) + 3;   /* the aura (0: none) */
    k = hk(hk(0x405Bu, (uint32_t)(cx & 1023) | (uint32_t)(cy & 1023) << 10 | (uint32_t)scale << 20),
           (uint32_t)(dx + 64) | (uint32_t)(dy + 64) << 8 | (uint32_t)((X.dread > 10) | (X.dread < 6) << 1 | (X.dread < 11) << 2) << 20);
    /* the aura (radii up to w / 2 + 7, h / 2 + 6) breathes around a frame that stands still over it */
    if (LX(1, LY_AURA, cx + dx - fw / 2 - 8, cy + dy - fh / 2 - 7, pulse ? fw + 17 : 0, pulse ? fh + 15 : 0,
           hk(hk(k, (uint32_t)pulse), (uint32_t)fw | (uint32_t)fh << 16)))
        CLIPPED(LY_AURA, exo_host_frame(cx, cy, img, scale, sh, X.dread, t, w, h, HOST_AURA));
    /* the frame; its shadow 3 px down-right */
    if (LX(img && scale == 1, LY_HOST, cx + dx - fw / 2, cy + dy - fh / 2, fw + 3, fh + 3, hk_img(k, img)))
        CLIPPED(LY_HOST, exo_host_frame(cx, cy, img, scale, sh, X.dread, t, w, h, HOST_FRAME));
    if (img && scale == 1) solid(LY_HOST, cx - fw / 2 + dx, cy - fh / 2 + dy, fw, fh);
    *w = fw;
    *h = fh;
}

static void candles_layer(int cx, int y, int lit, int total, uint32_t t, int big)
{
    int sp = big ? 14 : 10, x0 = cx - (total - 1) * sp / 2, ch = big ? 12 : 9;
    /* flames step every 3 ticks; the smoke of a snuffed one moves every tick */
    uint32_t k = hk(hk(0xCA9Du, (uint32_t)(cx & 1023) | (uint32_t)(y & 1023) << 10 | (uint32_t)lit << 20 |
                                (uint32_t)total << 24 | (uint32_t)big << 28),
                    lit < total ? t : t / 3);
    if (LC(LY_CANDLES, x0 - 5, y - 15, (total - 1) * sp + 11, ch + 18, k))
        CLIPPED(LY_CANDLES, exo_candles(cx, y, lit, total, t, big));
}

static void fuzz_layer(int cx, int foot, uint32_t t, int expr)
{
    const DoomoImage *img;
    int hw;
    if (ly_fetch) {                                 /* (G2-EX) Fuzz holds one pose per expression too (as the host) */
        int hold = EXO_HOLD_STILL && ly_fuzz_img;
        if (hold) portrait_hold(1);
        ly_fuzz_img = exo_fuzz_image(expr);
        if (hold) portrait_hold(0);
    }
    img = ly_fuzz_img;
    if (!img) { L(LY_FUZZ, 0, 0, 0, 0, 0); return; }
    hw = DOOMO_MAX(14, img->w / 2 + 1) + 1;
    if (LC(LY_FUZZ, cx - hw, foot - img->h - 2, 2 * hw + 1, img->h + 5,
           hk_img(hk(0xF022u, (uint32_t)(cx & 1023) | (uint32_t)(foot & 1023) << 10 |
                              (uint32_t)(ui_wave((int)t, 48, 1) + 2) << 20), img)))
        CLIPPED(LY_FUZZ, exo_fuzz_draw(cx, foot, t, img));
}

static void demon_layer(int x, int y, uint32_t t, int flash, int scale)
{
    const DoomoImage *img = sprite_image(SPR_VAPE_WRAITH, flash > 0 ? DFRAME_PAIN : (int)((t / 8) & 1));
    int sil = flash > 0 && (flash & 2), w, h;
    if (!img) { L(LY_DEMON, 0, 0, 0, 0, 0); return; }
    w = img->w * scale;
    h = img->h * scale;
    if (LX(scale == 1, LY_DEMON, x - w / 2 - 1, y - h / 2 - 2, w + scale + 3, h + scale + 4,
          hk_img(hk(0xDE30u, (uint32_t)(x & 1023) | (uint32_t)(y & 1023) << 10 | (uint32_t)scale << 20 |
                             (uint32_t)sil << 24 | (uint32_t)(sil ? 0 : ui_wave((int)t, 20, 1) + 2) << 26), img)))
        CLIPPED(LY_DEMON, exo_demon(x, y, t, flash, scale));
}

/* exo_bubble's box: the bubble, its outline and the tail from (tx, ty) */
static void bubble_layer(int id, int x, int y, int w, const char *text, int tx, int ty, int creepy)
{
    int bh, bx = DOOMO_CLAMP(x, 2, W() - w - 2), x0, y0, x1, y1;
    if (lpass == 2 && !stage_draw(id)) return;
    bh = ui_text_wrap(0, 0, w - 8, text, 0, 0) * FONT_LINE + 6;
    x0 = DOOMO_MIN(bx - 1, tx - 1); y0 = DOOMO_MIN(y - 1, ty - 1);
    x1 = DOOMO_MAX(bx + w + 1, tx + 2); y1 = DOOMO_MAX(y + bh + 1, ty + 2);
    if (LC(id, x0, y0, x1 - x0, y1 - y0,
          hk_str(hk(0xB0B1u, (uint32_t)(x & 1023) | (uint32_t)(y & 1023) << 10 | (uint32_t)(w & 255) << 20 |
                             (uint32_t)creepy << 30), text) ^ ((uint32_t)(tx & 1023) | (uint32_t)(ty & 1023) << 10)))
        CLIPPED(id, exo_bubble(x, y, w, text, tx, ty, creepy, bh, stage_clip_wants(bx - 1, y - 1, bx + w + 1, y + bh + 1)));
    solid(id, bx - 1, y - 1, w + 2, bh + 2);
}

/* the lane in three parts (SP7 layers that do not overlap): LANE_RIBBON the ribbon, its beat
 * ticks, the heart and the prompts; LANE_POP the feedback pop and the combo above it;
 * LANE_COUNT the count-in */
enum { LANE_RIBBON = 1, LANE_POP = 2, LANE_COUNT = 4 };
static void lane_geom(int *ly, int *lane_h, int *hx)
{
    *lane_h = BIG() ? 26 : 20;
    *ly = H() - *lane_h - (BIG() ? 10 : 6);
    *hx = BIG() ? 52 : 36;
}

static void draw_lane(uint32_t t, int part)
{
    int w = W(), lane_h = BIG() ? 26 : 20, ly = H() - lane_h - (BIG() ? 10 : 6);
    int hx = BIG() ? 52 : 36, i, spawn_x = w - 10;
    int beat = X.pt >= 0 ? X.pt % EXORCISM_TICKS_PER_BEAT : 0;
    int pulse = beat < 3 ? 3 - beat : 0;
    uint8_t ribbon = X.dread < 8 ? PAL_RAMP(RAMP_PASTEL_PINK, 5) : PAL_RAMP(RAMP_VAPE, 3);
    if (part & LANE_RIBBON) {
    /* ribbon (SP7 holes: a pill of radius h / 2 covers every row between x + r and x + w - r,
     * so the shadow and the outer pill leave out what the next pill paints) */
    exo_shade_hole(4, ly - 3, w - 8, lane_h + 6, 9, 6 + lane_h / 2, ly, w - 6 - lane_h / 2, ly + lane_h);
    exo_hole(7 + lane_h / 2, ly + 1, w - 7 - lane_h / 2, ly + lane_h - 1);
    ui_round_rect(6, ly, w - 12, lane_h, lane_h / 2, ui_darker(ribbon));
    exo_hole_off();
    ui_round_rect(7, ly + 1, w - 14, lane_h - 2, lane_h / 2 - 1, ribbon);
    plat_rect(12, ly + 2, w - 24, 1, ui_lighter(ribbon));
    /* beat ticks along the ribbon */
    for (i = 0; i < 8; i++) {
        int bx = hx + ((i * EXORCISM_TICKS_PER_BEAT - beat + EXORCISM_TICKS_PER_BEAT) %
                       (8 * EXORCISM_TICKS_PER_BEAT)) * (spawn_x - hx) / TRAVEL;
        if (bx > hx && bx < w - 10) plat_rect(bx, ly + lane_h / 2 - 2, 1, 4, ui_darker(ribbon));
    }
    /* the heart hit zone, thumping on the beat */
    ui_heart(hx, ly + lane_h / 2, (BIG() ? 11 : 8) + pulse, PAL_PAINT(PAINT_BUBBLEGUM, 1));
    ui_heart(hx, ly + lane_h / 2, (BIG() ? 6 : 4), PAL_PAINT(PAINT_BUBBLEGUM, 2));
    /* prompts */
    for (i = 0; i < X.nnotes; i++) {
        const Note *n = &X.notes[i];
        int dt = n->tick - X.pt, x, y = ly + lane_h / 2, r = BIG() ? 9 : 7;
        uint8_t c;
        if (dt > TRAVEL + 4 || (n->judged && n->judged != 3 && dt < -4)) continue;
        if (n->judged == 3 && dt < -20) continue;
        x = hx + dt * (spawn_x - hx) / TRAVEL;
        if (x > w + r) continue;
        c = n->btn == 0 ? PAL_PAINT(PAINT_ROSE, 1) : n->btn == 1 ? PAL_PAINT(PAINT_MINT, 1)
                                                                : PAL_PAINT(PAINT_LAVENDER, 1);
        if (backwards(i)) c = PAL_RAMP(RAMP_VAPE, 2);           /* S3: Nox's half, backwards */
        if (n->judged == 3) { c = PAL_GRAY; y += (-dt) / 2; }
        if (n->judged == 1 || n->judged == 2) {
            ui_sparkle(x, y, (-dt) * 3, PAL_UI_GOLD);
            continue;
        }
        ui_fill_circle(x, y, r + 1, ui_darker(c));
        ui_fill_circle(x, y, r, c);
        plat_rect(x - r / 2, y - r + 2, r / 2 + 1, 1, ui_lighter(c));
        ui_text_outline(x - 2, y - 3, note_glyph[n->btn], PAL_WHITE, ui_darker(c));
    }
    }
    /* feedback pop */
    if ((part & LANE_POP) && X.fb && X.fb_t < 24) {
        static const char *const fbt[4] = { "", "PERFECT!", "GOOD", "MISS..." };
        int sc = ui_pop_scale(X.fb_t);
        int fy = ly - 14 - X.fb_t / 3;
        uint8_t fc = X.fb == 1 ? PAL_UI_GOLD : X.fb == 2 ? PAL_UI_MINT : PAL_GRAY_L;
        if (sc > 200 || X.fb_t > 6)
            ui_text_outline(hx - ui_text_width(fbt[X.fb]) / 2 + 8, fy, fbt[X.fb], fc, PAL_BLACK);
    }
    if ((part & LANE_POP) && X.combo >= 3) {
        char b[24];
        doomo_snprintf(b, sizeof(b), "%d combo!", X.combo);
        ui_text_outline(w - ui_text_width(b) - 12, ly - 11, b, PAL_UI_GOLD, PAL_RAMP(RAMP_PASTEL_PINK, 1));
    }
    if ((part & LANE_COUNT) && X.pt < 4 * EXORCISM_TICKS_PER_BEAT && X.pt >= 0) {
        static const char *const cnt[4] = { "4", "3", "2", "1" };
        int k = X.pt / EXORCISM_TICKS_PER_BEAT;
        ui_text_big(w / 2 - 6, ly - 34, cnt[k], 2, PAL_WHITE, PAL_RAMP(RAMP_PASTEL_PINK, 1));
    }
    (void)t;
}

static void draw_faith_meter(int x, int y, int h, int value)
{
    int fill = h * DOOMO_CLAMP(value, 0, 100) / 100;
    ui_round_rect(x - 1, y - 1, 9, h + 2, 3, PAL_RAMP(RAMP_CANDY, 1));
    plat_rect(x + 1, y + 1, 5, h - 2, PAL_RAMP(RAMP_VAPE, 1));
    plat_rect(x + 1, y + h - 1 - fill, 5, fill, PAL_UI_GOLD);
    plat_rect(x + 1, y + h - 1 - fill, 2, fill, PAL_RAMP(RAMP_CANDY, 7));
    ui_heart(x + 3, y - 5, 3, PAL_PAINT(PAINT_BUBBLEGUM, 1));
}

static void draw_tools(uint32_t t)
{
    int w = BIG() ? 180 : 150, rowh = BIG() ? 15 : 12, h = (EXI_COUNT + 1) * rowh + (BIG() ? 50 : 44);
    int x = W() - w - (BIG() ? 14 : 4), y = BIG() ? 18 : 4, i;
    char buf[48];
    if (!ui_window_pop(x, y, w, h, WIN_CREAM, (int)X.st_t)) return;
    ui_text(x + 8, y + 4, STR_ICON_CROSS " Ritual tools", PAL_UI_PINK_D);
    for (i = 0; i <= EXI_COUNT; i++) {
        int ry = y + 18 + i * rowh, sel = X.sel == i;
        if (sel) {
            ui_round_rect(x + 4, ry - 2, w - 8, rowh, 4, ui_style(WIN_CREAM)->accent);
            ui_cursor(x + 6, ry);
        }
        if (i == EXI_COUNT) {
            ui_text(x + 18, ry + 1, STR_ICON_STAR " Begin the ritual!", sel ? PAL_WHITE : PAL_UI_PINK_D);
            continue;
        }
        {
            int it = doomo_exorcism_items[i], on = (X.items >> i) & 1;
            int have = X.practice ? 9 : inv_count(it);
            buf[0] = (char)doomo_items[it].icon;
            buf[1] = 0;
            ui_text(x + 18, ry + 1, buf, sel ? PAL_WHITE : PAL_UI_PURPLE);
            ui_text(x + 27, ry + 1, doomo_items[it].name, sel ? PAL_WHITE : (have ? PAL_GRAY_D : PAL_GRAY));
            doomo_snprintf(buf, sizeof(buf), "x%d", have);
            ui_text(x + w - 18 - ui_text_width(buf), ry + 1, buf, sel ? PAL_WHITE : PAL_GRAY);
            ui_round_rect(x + w - 15, ry, 9, 9, 2, on ? PAL_UI_PINK_D : PAL_GRAY);
            ui_round_rect(x + w - 14, ry + 1, 7, 7, 2, on ? PAL_UI_PINK : PAL_WHITE);
            if (on) ui_text(x + w - 14, ry + 1, STR_ICON_CHECK, PAL_WHITE);
        }
    }
    /* help + odds */
    {
        int oy = y + 18 + (EXI_COUNT + 1) * rowh + 2;
        const char *help = X.sel < EXI_COUNT ? doomo_exorcism_item_help[X.sel] : "Father Fuzz is ready.";
        ui_text(x + 8, oy, help, PAL_GRAY_D);
        doomo_snprintf(buf, sizeof(buf), "Odds %d%%", X.odds);
        ui_text(x + 8, oy + 11, buf, X.odds >= 60 ? PAL_UI_MINT_D : X.odds >= 35 ? PAL_RAMP(RAMP_CANDY, 2) : PAL_UI_RED);
        ui_bar(x + 62, oy + 12, w - 72, 6, X.odds, 100,
               X.odds >= 60 ? PAL_UI_MINT : X.odds >= 35 ? PAL_UI_GOLD : PAL_UI_RED);
    }
    (void)t;
}

static void draw_water_hud(uint32_t t)
{
    int i, x = BIG() ? 34 : 24, y = BIG() ? 10 : 6, left = WATER_TICKS - X.st_t;
    char b[32];
    plat_shade_rect(x - 4, y - 3, W() - 2 * x + 8, 14, 9);
    for (i = 0; i < X.flasks && i < 12; i++) {
        int fx = x + i * 9;
        ui_fill_circle(fx + 3, y + 5, 3, PAL_PAINT(PAINT_SKY, 1));
        plat_rect(fx + 2, y, 3, 3, PAL_PAINT(PAINT_WHITE, 1));
        plat_rect(fx + 2, y + 4, 1, 1, PAL_WHITE);
    }
    for (i = 0; i < X.need; i++)
        ui_heart(W() - x - i * 11, y + 4, 4, i < X.hits ? PAL_UI_GOLD : PAL_GRAY);
    if (left < 0) left = 0;
    doomo_snprintf(b, sizeof(b), "%d", left / 30);
    ui_text_outline(W() / 2 - 6, y + 1, b, left < 150 ? PAL_UI_RED : PAL_WHITE, PAL_BLACK);
    (void)t;
}

static void draw_reticle(int x, int y, uint32_t t)
{
    int r = (BIG() ? 9 : 7) + ui_wave((int)t, 20, 1);
    plat_line(x - r - 3, y, x - r + 2, y, PAL_WHITE);
    plat_line(x + r - 2, y, x + r + 3, y, PAL_WHITE);
    plat_line(x, y - r - 3, x, y - r + 2, PAL_WHITE);
    plat_line(x, y + r - 2, x, y + r + 3, PAL_WHITE);
    ui_heart_flat(x, y, 3, PAL_PAINT(PAINT_BUBBLEGUM, 1));
    plat_rect(x - r, y - r, 1, 1, PAL_UI_PINK);
    plat_rect(x + r, y - r, 1, 1, PAL_UI_PINK);
    plat_rect(x - r, y + r, 1, 1, PAL_UI_PINK);
    plat_rect(x + r, y + r, 1, 1, PAL_UI_PINK);
}

static void name_geom(int *px, int *py, int *pw, int *ph, int *hx, int *hy)
{
    int big = BIG();
    *px = big ? 8 : 4;
    *py = big ? 6 : 3;
    *pw = W() - *px * 2;
    *ph = big ? 4 * 12 + 18 : 4 * 10 + 15;
    *hx = big ? 58 : 36;
    *hy = *py + *ph + (big ? 46 : 36);
}

/* the names and clues, worked out once per host and clue count */
static void name_cache(void)
{
    int i;
    if (!exo_nc || (exo_nc->ok && exo_nc->ref == host_ref() && exo_nc->clues == X.clues)) return;
    for (i = 0; i < 4; i++) {
        const char *n = exorcism_name_text(host_ref(), i, exo_nc->name[i], (int)sizeof(exo_nc->name[i]));
        if (n != exo_nc->name[i]) doomo_snprintf(exo_nc->name[i], sizeof(exo_nc->name[i]), "%s", n ? n : "");
        if (i < X.clues) exorcism_clue(host_ref(), i, exo_nc->clue[i], (int)sizeof(exo_nc->clue[i]));
        else exo_nc->clue[i][0] = 0;
    }
    exo_nc->ref = host_ref();
    exo_nc->clues = (int8_t)X.clues;
    exo_nc->ok = 1;
}

/* the clue window; only the lines that some piece of it reaches */
static void draw_clues(void)
{
    int big = BIG(), i, px, py, pw, ph, hx, hy;
    char buf[80];
    name_geom(&px, &py, &pw, &ph, &hx, &hy);
    ui_window(px, py, pw, ph, WIN_DARK);
    if (stage_clip_wants(px, py + 2, px + pw, py + 16))
        ui_text(px + 6, py + 4, skin() == EXS_NAME_TOMATO ? STR_ICON_PENTA " Hand him a memory" :   /* S3 */
                                STR_ICON_PENTA " Clues about the demon", PAL_UI_GOLD);
    for (i = 0; i < 4; i++) {
        int cy = py + 15 + i * (big ? 12 : 10);
        if (!stage_clip_wants(px, cy - 1, px + pw, cy + 10)) continue;
        if (i < X.clues) {
            char line[64];
            int k, maxc = (pw - 12) / FONT_ADVANCE;
            if (exo_nc && exo_nc->ok) doomo_snprintf(buf, sizeof(buf), "%s", exo_nc->clue[i]);
            else exorcism_clue(host_ref(), i, buf, sizeof(buf));
            for (k = 0; k < maxc && k < 63 && buf[k]; k++) line[k] = buf[k];
            line[k] = 0;
            if (buf[k] && k > 3) { line[k - 1] = '.'; line[k - 2] = '.'; }
            ui_text(px + 6, cy, line, PAL_WHITE);
        } else {
            ui_text(px + 6, cy, "??? (pray better for more clues)", PAL_GRAY);
        }
    }
}

/* name i's button at (bx, yy) (a tomato for S3), or its cursor */
enum { NAME_BUTTON = 1, NAME_CURSOR = 2 };
static int name_lift(int i, uint32_t t) { return X.sel == i && X.picked < 0 ? 1 + (int)((t / 8) & 1) : 0; }
static void name_at(int i, int *bx, int *yy, int *bw, int *bh)
{
    int px, py, pw, ph, hx, hy, big = BIG(), gx;
    name_geom(&px, &py, &pw, &ph, &hx, &hy);
    gx = hx + (big ? 44 : 34);
    *bh = big ? 22 : 18;
    *bw = (W() - gx - (big ? 12 : 6) - 4) / 2;
    *bx = gx + (i & 1) * (*bw + 4);
    *yy = hy - (big ? 26 : 20) + (i >> 1) * (*bh + 5);
}
static void draw_name_button(int i, uint32_t t, int part)
{
    int bx, yy, bw, bh, sel = X.sel == i, shown = X.picked >= 0, lift = name_lift(i, t);
    char nb[DOOMO_NAME_LEN + 14];
    const char *n;
    uint8_t fill = sel ? PAL_UI_PURPLE : PAL_RAMP(RAMP_VAPE, 2);
    name_at(i, &bx, &yy, &bw, &bh);
    if (part & NAME_BUTTON) {
    n = exo_nc && exo_nc->ok ? exo_nc->name[i] : exorcism_name_text(host_ref(), i, nb, sizeof(nb));   /* S3 */
    if (shown && i == X.correct) fill = PAL_UI_MINT_D;
    else if (i == X.near) fill = PAL_GRAY;                             /* S3: worn, not named */
    else if (shown && sel) fill = PAL_UI_RED;
    if (skin() == EXS_NAME_TOMATO) {                  /* --- S3: a tomato, one memory each --- */
        int tr = bh / 2 + 1, tx = bx + tr + 2, ty = yy + bh / 2 - lift;
        uint8_t tc = fill == PAL_UI_MINT_D ? PAL_UI_MINT_D : fill == PAL_UI_RED ? PAL_GRAY : PAL_RAMP(RAMP_BLOOD, 4);
        ui_fill_circle(tx, ty, tr + 1, PAL_RAMP(RAMP_BLOOD, 1));
        ui_fill_circle(tx, ty, tr, tc);
        plat_rect(tx - 2, ty - tr - 1, 5, 2, PAL_RAMP(RAMP_GRASS, 3));
        plat_rect(tx - 1, ty - 2, 3, 3, PAL_WHITE);                      /* the eye */
        plat_rect(tx, ty - 1, 1, 1, PAL_BLACK);
        ui_text(tx + tr + 3, ty - 4, n && n[0] ? n : "???", sel ? PAL_UI_GOLD : PAL_WHITE);
    } else {                                          /* --- end S3 --- */
        plat_shade_rect(bx + 2, yy + 3, bw, bh, 10);
        ui_round_rect(bx, yy - lift, bw, bh, 6, ui_darker(fill));
        ui_round_rect(bx + 1, yy + 1 - lift, bw - 2, bh - 2, 5, fill);
        plat_rect(bx + 6, yy + 2 - lift, bw - 12, 1, ui_lighter(fill));
        ui_text_center(bx + bw / 2, yy + bh / 2 - 4 - lift, n && n[0] ? n : "???", PAL_WHITE);
    }
    }
    if ((part & NAME_CURSOR) && sel && !shown) ui_cursor(bx - 4, yy + bh / 2 - 4);
}

/* The clue window, its glint, the four names and the cursor, each a clippable layer: a mote that drifts by, the
 * demon's bob and the cursor's then redraw only the bits they touch. */
static void name_layers(int u, uint32_t t)
{
    int px, py, pw, ph, hx, hy, i, g, bx, yy, bw, bh;
    uint32_t k = hk(hk(0x4A3Eu, (uint32_t)X.clues | (uint32_t)skin() << 4), (uint32_t)host_ref());
    name_geom(&px, &py, &pw, &ph, &hx, &hy);
    name_cache();
    if (LC(u, px, py, pw + 2, ph + 3, k)) CLIPPED(u, draw_clues());
    solid(u, px, py, pw, ph);
    /* the glint is drawn by the window: its layer only says which bit of it changed */
    g = ui_window_glint(px, py, pw, ph);
    (void)LC(u + 1, px + 4 + g, py + 2, g >= 0 ? 5 : 0, g >= 0 ? 3 : 0, 0x611u);
    for (i = 0; i < 4; i++) {
        int lift = name_lift(i, t), tw = 0;
        name_at(i, &bx, &yy, &bw, &bh);
        if (skin() == EXS_NAME_TOMATO) tw = W() - bx - bw;          /* (a memory may be longer than a button) */
        if (LC(u + 2 + i, bx, yy - 5, bw + 2 + tw, bh + 9,
               hk(hk(k, (uint32_t)(X.sel == i) | (uint32_t)(X.picked >= 0) << 1 | (uint32_t)(i == X.near) << 2 |
                        (uint32_t)(X.picked >= 0 && i == X.correct) << 3 | (uint32_t)lift << 4), (uint32_t)i)))
            CLIPPED(u + 2 + i, draw_name_button(i, t, NAME_BUTTON));
        if (skin() != EXS_NAME_TOMATO && lpass == 1) stage_solid(u + 2 + i, bx, yy - lift + 6, bw, bh - 12);
    }
    name_at(X.sel, &bx, &yy, &bw, &bh);
    if (LC(u + 6, bx - 9, yy + bh / 2 - 6, X.picked < 0 ? 18 : 0, X.picked < 0 ? 14 : 0,
           hk(0xC0u + (uint32_t)opt_get(OPT_CURSOR), (uint32_t)(ui_wave((int)t, 20, 2) + 2) |
              (uint32_t)(opt_get(OPT_CURSOR) == 3 ? (t / 6) % 3 : 0) << 4)))
        CLIPPED(u + 6, draw_name_button(X.sel, t, NAME_CURSOR));
}

/* The verdict screen in four layers (G2-EX), in the order the one layer drew them: the dim of the whole
 * screen, the holy heart with its sparkles, the swelling percentage, the caption. The dim is a clippable
 * layer with a key that never changes: when something under it changes only that part is dimmed again, the
 * rest of the screen keeps the dim it had. */
static void verdict_heart(int cx, int cy, int size, int gold, uint32_t t)
{
    int i;
    /* the holy heart swells with the power you gathered */
    ui_heart(cx, cy, size + 3, PAL_RAMP(RAMP_VAPE, 0));
    ui_heart(cx, cy, size + 1, PAL_RAMP(RAMP_VAPE, 2));
    ui_heart(cx, cy, gold + (X.st_t >= 45 ? ui_wave((int)t, 16, 1) : 0), PAL_UI_GOLD);
    for (i = 0; i < 6; i++) {
        int a = (int)t * 30 + i * (DOOMO_ANG_FULL / 6), rr = size + 10;
        ui_sparkle(cx + ((fx_cos(a) * rr) >> 16), cy + ((fx_sin(a) * rr) >> 16),
                   (int)((t / 2 + (uint32_t)i * 3) & 15), PAL_UI_GOLD);
    }
}

static void verdict_pct(int cx, int cy, const char *b)
{
    ui_text_big(cx - ui_text_big_width(b, 2) / 2, cy - 8, b, 2, PAL_WHITE, PAL_RAMP(RAMP_CANDY, 1));
}

static void verdict_caption(int cx, int cy, int size)
{
    ui_text_outline(cx - ui_text_width("Holy power...") / 2, cy + size + 10, "Holy power...",
                    PAL_WHITE, PAL_RAMP(RAMP_VAPE, 0));
}

#if EXO_LITTER
#define LITTER(x, y, w, h) (!exo_litter || stage_litter_add(exo_litter, x, y, w, h))
#else
#define LITTER(x, y, w, h) 1
#endif
static void draw_confetti(uint32_t t)
{
    int i;
    for (i = 0; i < 40; i++) {
        uint32_t h = doomo_hash32((uint32_t)i * 977u);
        int x = (int)(h % (uint32_t)W()) + ui_wave((int)t + i * 7, 40, 4);
        int y = (int)(((h >> 8) % 60) + t * (1 + (h >> 20) % 3)) % (H() + 20) - 10;
        static const uint8_t cols[5] = { PAL_UI_PINK, PAL_UI_MINT, PAL_UI_GOLD, PAL_UI_PURPLE, PAL_WHITE };
        if (i % 6 == 0) {
            if (LITTER(x - 2, y - 2, 6, 5)) ui_heart(x, y, 2, PAL_PAINT(PAINT_BUBBLEGUM, 1));
        } else if (LITTER(x, y, 2 + (i & 1), 2)) {
            plat_rect(x, y, 2 + (i & 1), 2, cols[i % 5]);
        }
    }
}

static void draw_grave(uint32_t t)
{
    int cx = W() / 2, by = H() * 3 / 4, gw = BIG() ? 60 : 44, gh = BIG() ? 70 : 52, i;
    char b[48];
    plat_rect(0, 0, W(), H(), PAL_RAMP(RAMP_SKY, 1));
    for (i = 0; i < 30; i++) {
        uint32_t h = doomo_hash32((uint32_t)i * 4099u);
        ui_sparkle((int)(h % (uint32_t)W()), (int)((h >> 10) % (uint32_t)(by - 20)),
                   (int)((t / 4 + h) & 15), PAL_WHITE);
    }
    ui_fill_circle(W() - 40, 30, 14, PAL_RAMP(RAMP_CANDY, 7));
    ui_fill_circle(W() - 34, 26, 12, PAL_RAMP(RAMP_SKY, 1));
    plat_rect(0, by, W(), H() - by, PAL_RAMP(RAMP_GRASS, 2));
    plat_rect(0, by, W(), 2, PAL_RAMP(RAMP_GRASS, 4));
    /* the headstone */
    ui_round_rect(cx - gw / 2 - 1, by - gh - 1, gw + 2, gh + 4, gw / 2, PAL_RAMP(RAMP_STONE, 2));
    ui_round_rect(cx - gw / 2, by - gh, gw, gh + 2, gw / 2 - 1, PAL_RAMP(RAMP_STONE, 5));
    plat_rect(cx - gw / 2 + 4, by - gh + 10, 2, gh - 14, PAL_RAMP(RAMP_STONE, 6));
    ui_heart(cx, by - gh + 14, 4, PAL_PAINT(PAINT_ROSE, 1));
    ui_text_center(cx, by - gh / 2, host_name(), PAL_RAMP(RAMP_STONE, 1));
    /* flowers */
    for (i = -3; i <= 3; i++) {
        int fx = cx + i * 9, fy = by + 4 + (i & 1) * 3;
        plat_rect(fx, fy, 1, 5, PAL_RAMP(RAMP_GRASS, 5));
        ui_fill_circle(fx, fy, 2, (i & 1) ? PAL_PAINT(PAINT_BUBBLEGUM, 1) : PAL_PAINT(PAINT_LEMON, 1));
        plat_rect(fx, fy, 1, 1, PAL_WHITE);
    }
    /* a little wisp floating up and away */
    {
        int wy = by - gh - 10 - (int)(t % 90) / 2, wx = cx + ui_wave((int)t, 50, 6);
        ui_fill_circle(wx, wy, 4, PAL_PAINT(PAINT_ECTOPLASM, 2));
        ui_fill_circle(wx, wy + 4, 2, PAL_PAINT(PAINT_ECTOPLASM, 1));
        plat_rect(wx - 2, wy - 1, 1, 2, PAL_RAMP(RAMP_SKY, 0));
        plat_rect(wx + 1, wy - 1, 1, 2, PAL_RAMP(RAMP_SKY, 0));
    }
    doomo_snprintf(b, sizeof(b), "Rest well, %s.", host_name());
    ui_text_outline(cx - ui_text_width(b) / 2, BIG() ? 20 : 10, b, PAL_WHITE, PAL_RAMP(RAMP_SKY, 0));
    if (X.st_t > 40) ui_hint(STR_ICON_A " Leave flowers and go", WIN_DARK);
}

/* the foreground of every state, pass 1 (declare) or pass 2 (draw) */
static void exo_layers(uint32_t t)
{
    int fy = floor_y(), big = BIG(), hw = 0, hh = 0, w = W(), h = H();
    int fuzz_x = big ? 62 : 44, fuzz_foot = fy + (big ? 52 : 40);
    char b[96];

    switch (X.state) {
    case ST_INTRO: case ST_TOOLS: case ST_NODEMON: case ST_WAIT: {
        int hx = (X.state == ST_TOOLS) ? (big ? 92 : 64) : w / 2;
        int hy = fy - (big ? 44 : 30);
        if (X.state == ST_WAIT && (X.water_done || X.rhythm)) hx = w / 2;
        host_layer(hx, hy, 1, EXPR_POSSESSED, t, &hw, &hh);
        candles_layer(hx, hy + hh / 2 + 4, X.practice ? 3 : exorcism_tries_left(X.host), 3, t, big);
        if (X.state != ST_TOOLS) fuzz_layer(fuzz_x, fuzz_foot, t, EXPR_HAPPY);
        if (X.state != ST_NODEMON)
            demon_layer(X.state == ST_TOOLS ? hx - hw / 2 - 2 : hx + hw / 2 + 4, hy - hh / 2 + 4, t, 0, 1);
        if (X.state == ST_TOOLS) {
            int tw = big ? 180 : 150, rowh = big ? 15 : 12, th = (EXI_COUNT + 1) * rowh + (big ? 50 : 44);
            int tx = w - tw - (big ? 14 : 4), ty = big ? 18 : 4, i;
            uint32_t k = hk(hk(hk(0x7001u, (uint32_t)X.sel | X.items << 8 | (uint32_t)X.odds << 16),
                               (uint32_t)DOOMO_MIN(X.st_t, 40) | (uint32_t)(ui_window_glint(tx, ty, tw, th) + 1) << 8),
                            (uint32_t)(ui_wave((int)t, 20, 2) + 2) | (uint32_t)X.practice << 4);
            for (i = 0; i < EXI_COUNT && !X.practice; i++) k = hk(k, (uint32_t)inv_count(doomo_exorcism_items[i]));
            /* the window's drop shadow reaches 2 right, 3 down (ui_window_shadow); while it pops in
             * (ui_pop_scale, up to 300/256) it overshoots its rect */
            if (X.st_t < 16) {
                int nw = tw * 300 / 256, nh = th * 300 / 256;
                if (L(LY_U0, tx + (tw - nw) / 2 - 4, ty + (th - nh) / 2 - 4, nw + 10, nh + 10, k)) draw_tools(t);
            } else if (L(LY_U0, tx - 4, ty - 4, tw + 10, th + 10, k)) {
                draw_tools(t);
            }
        }
        break;
    }
    case ST_PRAYER: {
        int hy = fy - (big ? 46 : 34), ly, lane_h, lhx, fx = w - (big ? 28 : 22), fyy = big ? 26 : 16, fh = big ? 70 : 46;
        int faith = X.pt > 0 ? (X.score / DOOMO_MAX(1, X.perfects + X.goods + X.misses)) : 0;
        host_layer(w / 2, hy, 1, EXPR_POSSESSED, t, &hw, &hh);
        candles_layer(w / 2, hy + hh / 2 + 3, X.practice ? 3 : exorcism_tries_left(X.host), 3, t, big);
        fuzz_layer(fuzz_x, fuzz_foot, t, EXPR_TALK);
        demon_layer(w / 2 + hw / 2 + 10, hy - hh / 2 + ui_wave((int)t, 40, 4), t, X.shake > 3 ? X.shake : 0, 1);
        if (LC(LY_U0, fx - 2, fyy - 10, 12, fh + 12, hk(0xFA17u, (uint32_t)faith | (uint32_t)(X.dread < 8) << 16)))
            CLIPPED(LY_U0, draw_faith_meter(fx, fyy, fh, faith));
        lane_geom(&ly, &lane_h, &lhx);
        /* the ribbon and its prompts (a missed prompt sinks 10 px; sparkles, outlines) */
        if (L(LY_U0 + 1, 0, ly - 4, w, lane_h + 32, hk(0x1A9Eu, (uint32_t)X.pt ^ (uint32_t)(X.dread < 8) << 20)))
            draw_lane(t, LANE_RIBBON);
        /* (G2-EX) a part that draws nothing has no box: a box that lies on the dirty ones of every
         * tick (the full-width pop strip over the host, Fuzz and the curtains) would drag the whole
         * stage into the redraw */
        {
            int pop = (X.fb && X.fb_t < 24) || X.combo >= 3, cnt = X.pt < 4 * EXORCISM_TICKS_PER_BEAT && X.pt >= 0;
            if (L(LY_U0 + 2, 0, ly - 24, pop ? w : 0, pop ? 21 : 0,
                  hk(0x90Bu, (X.fb && X.fb_t < 24 ? (uint32_t)X.fb | (uint32_t)X.fb_t << 4 : 0u) |
                             (uint32_t)(X.combo >= 3 ? X.combo : 0) << 12)))
                draw_lane(t, LANE_POP);
            if (L(LY_U0 + 3, w / 2 - 10, ly - 36, cnt ? 34 : 0, cnt ? 22 : 0,
                  hk(0xC0u, cnt ? (uint32_t)(X.pt / EXORCISM_TICKS_PER_BEAT) + 1 : 0u)))
                draw_lane(t, LANE_COUNT);
        }
        if (X.taunt_t > 0)
            bubble_layer(LY_U0 + 4, w / 2 + hw / 2 - (big ? 10 : 30), big ? 6 : 2, big ? 120 : 96, X.taunt,
                         w / 2 + hw / 2 + 10, hy - hh / 2 - 6, 1);
        else
            L(LY_U0 + 4, 0, 0, 0, 0, 0);
        break;
    }
    case ST_WATER: {
        int hx, hy, i, xx = big ? 34 : 24, yy = big ? 10 : 6, left = DOOMO_MAX(0, WATER_TICKS - X.st_t);
        water_geom(&hx, &hy, &hw, &hh);
        host_layer(hx, hy, big ? 2 : 1, EXPR_POSSESSED, t, &hw, &hh);
        demon_layer(X.dx >> 8, X.dy >> 8, t, X.demon_flash, 1);
        for (i = 0; i < 2; i++) {
            const Throw *th = &X.throws[i];
            int u, x, y, arc;
            if (!th->active) { L(LY_U0 + i, 0, 0, 0, 0, 0); continue; }
            u = th->t * 256 / 12;
            x = w / 2 + (th->x - w / 2) * u / 256;
            y = h + 4 + (th->y - h - 4) * u / 256;
            arc = (big ? 50 : 34) * u * (256 - u) / 65536 * 4;
            if (!L(LY_U0 + i, x - 4, y - arc - 6, 9, 10, hk(0x7400u, (uint32_t)(x & 1023) | (uint32_t)((y - arc) & 1023) << 10)))
                continue;
            ui_fill_circle(x, y - arc, 3, PAL_PAINT(PAINT_SKY, 1));
            plat_rect(x - 1, y - arc - 5, 3, 3, PAL_PAINT(PAINT_WHITE, 1));
            plat_rect(x - 1, y - arc - 1, 1, 1, PAL_WHITE);
        }
        if (X.splash_t > 0) {
            const DoomoImage *sp = sprite_image(SPR_HOLY_SPLASH, X.splash_t / 4);
            int sx0 = X.splash_x - 14, sy0 = X.splash_y - 37, sx1 = X.splash_x + 15, sy1 = X.splash_y + 1;
            if (sp) {
                sx0 = DOOMO_MIN(sx0, X.splash_x - sp->w / 2 - 1); sy0 = DOOMO_MIN(sy0, X.splash_y - sp->h / 2 - 1);
                sx1 = DOOMO_MAX(sx1, X.splash_x - sp->w / 2 + sp->w + 1); sy1 = DOOMO_MAX(sy1, X.splash_y - sp->h / 2 + sp->h + 1);
            }
            if (L(LY_U0 + 2, sx0, sy0, sx1 - sx0, sy1 - sy0,
                  hk(hk(0x5A1u, (uint32_t)(X.splash_x & 1023) | (uint32_t)(X.splash_y & 1023) << 10),
                     (uint32_t)X.splash_t | (uint32_t)X.splash_hit << 8 | (uint32_t)(uintptr_t)sp << 9))) {
                if (sp) plat_image(X.splash_x - sp->w / 2, X.splash_y - sp->h / 2, sp, 1, 0, 0);
                if (X.splash_hit && X.splash_t < 12)
                    ui_text_outline(X.splash_x - 12, X.splash_y - 18 - X.splash_t, "HIT!", PAL_UI_GOLD, PAL_BLACK);
            }
        } else {
            L(LY_U0 + 2, 0, 0, 0, 0, 0);
        }
        if (!X.water_done) {
            int r = (big ? 9 : 7) + 2;
            if (L(LY_U0 + 3, X.cx - r - 4, X.cy - r - 4, 2 * r + 9, 2 * r + 9,
                  hk(0x4E7u, (uint32_t)(X.cx & 1023) | (uint32_t)(X.cy & 1023) << 10 |
                             (uint32_t)(ui_wave((int)t, 20, 1) + 2) << 20)))
                draw_reticle(X.cx, X.cy, t);
        } else {
            L(LY_U0 + 3, 0, 0, 0, 0, 0);
        }
        if (L(LY_U0 + 4, xx - 7, yy - 5, w - 2 * xx + 14, 20,
              hk(0xADu, (uint32_t)X.flasks | (uint32_t)X.need << 5 | (uint32_t)X.hits << 10 |
                        (uint32_t)(left / 30) << 15 | (uint32_t)(left < 150) << 25)))
            draw_water_hud(t);
        if (X.taunt_t > 0)
            bubble_layer(LY_U0 + 5, (X.dx >> 8) - 50, DOOMO_MAX(18, (X.dy >> 8) - 40), 100, X.taunt,
                         X.dx >> 8, (X.dy >> 8) - 8, 1);
        else
            L(LY_U0 + 5, 0, 0, 0, 0, 0);
        break;
    }
    case ST_NAME: {
        int px, py, pw, ph, hx, hy;
        name_geom(&px, &py, &pw, &ph, &hx, &hy);
        host_layer(hx, hy, 1, EXPR_POSSESSED, t, &hw, &hh);
        demon_layer(hx + hw / 2 - 2, hy - hh / 2 + 4 + ui_wave((int)t, 30, 3), t,
                    X.picked >= 0 && X.name_ok ? X.st_t - X.picked : 0, 1);
        name_layers(LY_U0, t);
        if (X.taunt_t > 0)
            bubble_layer(LY_U0 + 7, hx + hw / 2 + 6, h - (big ? 34 : 26), big ? 150 : 130, X.taunt,
                         hx + hw / 2, hy - hh / 2 + 10, 1);
        else if (X.picked < 0)
            bubble_layer(LY_U0 + 7, hx + hw / 2 + 6, h - (big ? 34 : 26), big ? 150 : 130,
                         "You'll NEVER guess my true name!", hx + hw / 2, hy - hh / 2 + 10, 1);
        else
            L(LY_U0 + 7, 0, 0, 0, 0, 0);
        break;
    }
    case ST_VERDICT: {
        int hy = fy - (big ? 48 : 34), cx = w / 2, cy = h / 2 + 4, size = big ? 30 : 22, tw, rr = size + 14;
        int shown = X.st_t < 45 ? X.chance * X.st_t / 45 : X.chance;
        int gold = DOOMO_MAX(2, size * shown / 100);
        host_layer(w / 2, hy, 1, EXPR_POSSESSED, t, &hw, &hh);
        if (LC(LY_U0, 0, 0, w, h, 0xD1u)) CLIPPED(LY_U0, plat_shade_rect(0, 0, w, h, 8));   /* the whole screen dims */
        /* the heart (its extent is its size) and the sparkles on their ring (up to 3 px arms) lie in rr */
        if (LC(LY_U0 + 1, cx - rr, cy - rr, 2 * rr + 1, 2 * rr + 1, hk(hk(0x4EA7u, (uint32_t)gold), t)))
            CLIPPED(LY_U0 + 1, verdict_heart(cx, cy, size, gold, t));
        doomo_snprintf(b, sizeof(b), "%d%%", shown);
        tw = ui_text_big_width(b, 2);
        if (LC(LY_U0 + 2, cx - tw / 2 - 3, cy - 11, tw + 6, 28, hk(0xB16u, (uint32_t)shown)))
            CLIPPED(LY_U0 + 2, verdict_pct(cx, cy, b));
        tw = ui_text_width("Holy power...");
        if (LC(LY_U0 + 3, cx - tw / 2 - 3, cy + size + 7, tw + 6, 17, 0xCA97u))
            CLIPPED(LY_U0 + 3, verdict_caption(cx, cy, size));
        break;
    }
    case ST_RESULT: {
        /* (G2-EX) in layers, in the order the one layer drew them: the cloud (a cast out) or
         * the demon (a failure), the title, the line under it, the strip with the figures, the hint and, last,
         * the failure's slow fade to black (a clippable layer: only what changed under it is dimmed again) */
        int hy = fy - (big ? 40 : 30), ty = big ? 8 : 4, ly2 = big ? 30 : 22, sy = h - (big ? 34 : 26), tw, lw;
        int expr = X.success ? EXPR_HAPPY : EXPR_POSSESSED;
        int tries = X.practice ? 3 : exorcism_tries_left(X.host);
        int fade_on = !X.success && X.st_t > 110, fade = fade_on ? DOOMO_MIN(14, (X.st_t - 110) / 4) : 0;   /* (level 0 is black) */
        int hint = X.st_t > 30 && !(!X.success && !X.practice && town_res(X.host)->status == RES_SOUL_LOST);
        /* (pass 2 only makes the texts of the layers it draws) */
        int line = lpass == 1 || stage_draw(LY_U0 + 2), figs = lpass == 1 || stage_draw(LY_U0 + 3);
        char s[64];
        b[0] = s[0] = 0;
        host_layer(w / 2, hy, 1, expr, t, &hw, &hh);
        candles_layer(w / 2, hy + hh / 2 + 4, tries, 3, t, big);
        if (X.success) fuzz_layer(fuzz_x, fuzz_foot, t, EXPR_HAPPY);
        if (X.success) {
            const DoomoImage *p = X.st_t < 24 ? sprite_image(SPR_PUFF, X.st_t / 6) : NULL;      /* the cloud */
            int cx = w / 2 + hw / 2 - (p ? p->w / 2 : 0), cy = hy - hh / 2 - (p ? p->h / 2 : 0);
            if (L(LY_U0, cx, cy, p ? p->w * 2 : 0, p ? p->h * 2 : 0, hk_img(0x9FFu, p)) && p) plat_image(cx, cy, p, 2, 0, 0);
            if (line) doomo_snprintf(b, sizeof(b), "%s fled from %s!", demon_name(), host_name());
        } else {
            demon_layer(w / 2 + hw / 2 + 6, hy - hh / 2 + ui_wave((int)t, 20, 3), t, 0, 1);
            if (!line) {}
            else if (X.practice) doomo_snprintf(b, sizeof(b), "Just practice! Try again anytime.");
            else if (tries > 0) doomo_snprintf(b, sizeof(b), "%d %s left before the soul is lost.",
                                               tries, tries == 1 ? "try" : "tries");
            else doomo_snprintf(b, sizeof(b), "The last candle goes out...");
        }
        tw = ui_text_big_width(X.success ? "CAST OUT!" : "IT HOLDS ON...", 2);
        if (LC(LY_U0 + 1, w / 2 - tw / 2 - 3, ty - 3, tw + 6, 25, hk(0x7171u, (uint32_t)X.success))) {
            if (X.success)
                CLIPPED(LY_U0 + 1, ui_text_big(w / 2 - tw / 2, ty, "CAST OUT!", 2, PAL_UI_GOLD, PAL_RAMP(RAMP_PASTEL_PINK, 1)));
            else
                CLIPPED(LY_U0 + 1, ui_text_big(w / 2 - tw / 2, ty, "IT HOLDS ON...", 2, PAL_UI_RED, PAL_BLACK));
        }
        lw = ui_text_width(b);
        if (LC(LY_U0 + 2, w / 2 - lw / 2 - 3, ly2 - 3, lw + 6, 16, hk_str(hk(0x11E5u, (uint32_t)X.success), b)))
            CLIPPED(LY_U0 + 2, ui_text_outline(w / 2 - lw / 2, ly2, b, PAL_WHITE,
                                               X.success ? PAL_RAMP(RAMP_PASTEL_PINK, 1) : PAL_BLACK));
        if (figs && big) doomo_snprintf(s, sizeof(s), "Prayer %d%%  Water %d%%  Name %s  Chance %d%%",
                       X.rhythm, X.water, X.name_ok ? STR_ICON_CHECK : STR_ICON_X, X.chance);
        else if (figs) doomo_snprintf(s, sizeof(s), "Pray %d%% Water %d%% Name %s",
                                 X.rhythm, X.water, X.name_ok ? STR_ICON_CHECK : STR_ICON_X);
        if (LC(LY_U0 + 3, 0, sy, w, 11, hk_str(0x57A1u, s))) {
            CLIPPED(LY_U0 + 3, (plat_shade_rect(0, sy, w, 11, 9), ui_text_center(w / 2, h - (big ? 32 : 24), s, PAL_WHITE)));
        }
        /* the hint is a pill over the middle of the bottom row */
        /* (a layer with no box draws nothing, but a platform without the stage asks every layer) */
        if (L(LY_U0 + 4, w / 2 - 90, h - 14, hint ? 180 : 0, hint ? 14 : 0, hk(0x417u, (uint32_t)X.success)) && hint)
            ui_hint(STR_ICON_A " Done", X.success ? WIN_CUTE : WIN_HELL);
        if (LC(LY_U0 + 5, 0, 0, fade_on ? w : 0, fade_on ? h : 0, hk(0xFADEu, (uint32_t)fade)) && fade_on)
            CLIPPED(LY_U0 + 5, plat_shade_rect(0, 0, w, h, fade));
        if (X.success && lpass == 2) draw_confetti(t);          /* over everything: no layer is redrawn for it */
        break;
    }
    case ST_LOST: {
        int hy = fy - (big ? 48 : 34), lv;
        host_layer(w / 2, hy, 1, EXPR_SAD, t, &hw, &hh);
        candles_layer(w / 2, hy + hh / 2 + 4, 0, 3, t, big);
        if (!L(LY_U0, 0, 0, w, h, t)) break;                   /* the dim and the texts: everything */
        lv = X.st_t < 30 ? 14 - X.st_t / 4 : 7;
        plat_shade_rect(0, 0, w, h, DOOMO_MAX(lv, 7));
        if (X.st_t > 25) {
            ui_text_outline(w / 2 - ui_text_width("The exorcisms have failed...") / 2, big ? 14 : 6,
                            "The exorcisms have failed...", PAL_GRAY_L, PAL_BLACK);
        }
        if (X.st_t > 60) {
            doomo_snprintf(b, sizeof(b), "%s's soul is lost.", host_name());
            ui_text_big(w / 2 - ui_text_big_width(b, big ? 2 : 1) / 2, big ? 30 : 18, b, big ? 2 : 1,
                        PAL_WHITE, PAL_UI_RED_D);
        }
        if (X.st_t > 120) ui_hint(STR_ICON_A " Talk to Father Fuzz  " STR_ICON_B " Leave", WIN_DARK);
        break;
    }
    default: break;
    }
}

static void exo_draw(void)
{
    uint32_t t = doomo_frame_count();
    uint32_t bk;
    int p, retained;

    if (X.state == ST_FAREWELL) { draw_grave(t); return; }
    /* SP7: the church is a kept backdrop where the platform has it (the GBA's ROM); every
     * moving thing is a layer the stage redraws only when it changed (backdrop.h) */
    bk = exo_church_key(X.dread, t);
    stage_mem();
    retained = stage_begin(DOOMO_BACKDROP_EXO_CHURCH, bk, exo_church_backdrop);
    if (!retained) {
        /* no kept backdrop (PS1, native, a skipped tick): one pass, as before the stage */
        lpass = 2;
        ly_fetch = 1;
        if (plat_draw_skipped()) { lpass = 1; exo_layers(t); return; }   /* (the portraits still tick) */
        exo_church_backdrop(bk);
        for (p = 0; p < EXO_PARTS; p++) exo_church_part_draw(p, X.dread, t);
        exo_layers(t);
        return;
    }
#if EXO_LITTER
    if (exo_litter) stage_litter_undo(exo_litter);
#endif
    lpass = 1;                                     /* boxes and keys; the portraits are fetched */
    ly_fetch = 1;
    for (p = 0; p < EXO_PARTS; p++) {
        int16_t box[4];
        uint32_t key;
        exo_church_part(p, X.dread, t, box, &key);
        stage_layer_clip(p, box[0], box[1], box[2], box[3], hk(key, (uint32_t)p));
    }
    exo_layers(t);
    stage_resolve();
    lpass = 2;
    ly_fetch = 0;
    for (p = 0; p < EXO_PARTS; p++) {
        if (!stage_draw(p)) continue;
        CLIPPED(p, exo_church_part_draw(p, X.dread, t));
    }
    exo_layers(t);
    stage_end();
}

const DoomoScene SCENE_EXORCISM = { "EXORCISM", exo_enter, exo_leave, exo_update, exo_draw, 0 };
#ifdef DOOMO_HITCHECK
/* tests (the native build): the ritual ended in a cast out / the figure count of the result screen; the host's
 * picture of the last frame */
int exo_probe_result(void) { return X.state == ST_RESULT ? 1 + X.success : 0; }
uint32_t exo_probe_host_uid(void) { return ly_host_img ? ly_host_img->uid : 0; }
#endif
