/* fp_island.c - SCENE_ISLAND: the free play hub (owner: freeplay).
 *
 * The illustrated map of HaHaland with Hellvile Park in the middle. The
 * D-pad hops between locations (nearest one in that direction), A opens a
 * location's menu: its built-in services (shop, exorcisms, homes, ...)
 * plus every activity registered for it in activities.h (minigames,
 * concerts, fishing, cooking, collections, dreams ...), locked ones greyed
 * with their hint. Thought bubbles mark where citizens need help. The
 * island keeps living (sim_tick) the whole time.
 *
 *   A       visit             START  menu (save, options, unlocks ...)
 *   R       citizens          L      news
 *   SELECT  Family            B      menu
 *
 * (CL5, clarity C9) Every place's menu stays short: Town Hall has at most
 * FP_TOWN_HALL_ROWS rows (Save / Load, Options and Name the island live in the
 * START menu; Music Studio in the Concert Hall, Expand the House with the
 * homes). A locked row says why in its help line, the START menu shows the
 * map's shortcut keys (R, L, SELECT) beside the rows they open, the place's
 * host greeting wraps instead of scrolling, and on a small screen the corner
 * buttons are labelled beside them.
 */
#include "fp_island.h"
#include "doomo/family.h"
#include "doomo/ending.h"
#include "doomo/game.h"
#include "doomo/plat_ext.h"
#include "doomo/library.h"
#include "doomo/portrait.h"
#include "doomo/street.h"    /* one immutable address for every 1000 house slots */
#ifdef DOOMO_HAS_TALK
#include "doomo/talk.h"
#endif

/* ====================================================================== */
/* locations                                                                */
typedef struct {
    const char *name;
    const char *blurb;
    uint8_t kind, mx, my;
    uint8_t actloc;          /* ACTLOC_* or 0xFF                      */
    uint8_t act;             /* ACT_* citizens hang out here, 0xFF none */
    const char *host;        /* roster name of the host, or NULL       */
    const char *greet;
} Loc;

#define NOLOC 0xFF
/* The island's population, counted once every 8 frames (was once a frame, before that three times): town_count() walks all 1000 residents (112 B apart), and the draw and the
 * update asked for it three times a frame. Nothing here depends on a count that is a frame old. */
int fp_island_pop(void)
{
    static uint32_t at = 0xFFFFFFFFu;
    static int pop;
    uint32_t f = doomo_frame_count();
    if (f - at >= 8u) { at = f; pop = town_count(-1); }   /* (perf) 8 frames old at worst: it only gates the nag arrow and the walker count */
    return pop;
}

static const Loc locs[] = {
    { "Hillvile Towers", "500 cozy homes on the good side.", LOC_TOWERS, 30, 70, ACTLOC_APARTMENTS, ACT_HOME,
      "Keysie", "Five hundred doors, five hundred keys!" },
    { "Town Hall", "Make citizens, save, options.", LOC_TOWN_HALL, 66, 64, ACTLOC_TOWN_HALL, NOLOC,
      "Mayor Giggs", "Hee hee! Welcome to Town Hall, friend!" },
    { "Rivet's Workshop", "Weld cute or brutal weapons.", LOC_WORKSHOP, 100, 74, NOLOC, ACT_WORKSHOP,
      "Rivet", "Mind the sparks! Wanna weld something?" },
    { "The Wall & Gate", "The wall between the two sides.", LOC_WALL, 128, 58, NOLOC, NOLOC,
      "Halt", "HALT! ...Oh, it's you. Hi." },
    { "Black Market", "Edgy goods. No refunds.", LOC_BLACK_MARKET, 168, 70, NOLOC, NOLOC,
      "Swipey", "Psst. Fell off a hellwagon. Interested?" },
    { "Hellvile Pits", "500 spooky-cute homes.", LOC_PITS, 222, 70, ACTLOC_APARTMENTS, ACT_HOME,
      "Gutterworth", "Rent's due. Always. Forever. Hehe." },
    { "Shop", "Food, gifts, care and holy stuff.", LOC_SHOP, 26, 114, NOLOC, ACT_SHOP,
      "Bargain Bun", "Welcome, welcome! Today's deals are fresh!" },
    { "Brimstone Bites", "The cafe. Treats and cooking.", LOC_CAFE, 60, 110, ACTLOC_CAFE, ACT_CAFE,
      "Cardamom", "Table for one? The cupcakes are warm!" },
    { "St. Cuddles Church", "Exorcisms with Father Fuzz.", LOC_CHURCH, 96, 116, NOLOC, ACT_CHURCH,
      "Father Fuzz", "Bless your fluffy heart. Need help?" },
    { "Hellvile Square", "The bad side's hangout.", LOC_SQUARE, 172, 116, ACTLOC_HELLVILE, ACT_VAPE_SHOP,
      "DJ Echo", "Echo... echo... welcome to the Square." },
    { "Demon Arena", "Fight waves of demons.", LOC_ARENA, 216, 118, ACTLOC_ARENA, NOLOC,
      "Fangela", "Rrrr. Only the brave get past me." },
    { "Hospital", "Dr. Bloom treats the sick.", LOC_HOSPITAL, 30, 156, NOLOC, ACT_HOSPITAL,
      "Dr. Bloom", "Cold hands, warm heart. Who's sick?" },
    { "Fun Fair", "Minigames and prizes!", LOC_FUN_FAIR, 64, 158, ACTLOC_FUN_FAIR, NOLOC,
      "Ferris", "Step right up! Every ride is a winner!" },
    { "Library", "Collections, records, music.", LOC_LIBRARY, 98, 162, ACTLOC_LIBRARY, NOLOC,
      "Shushana", "Shhh... welcome. Books are friends." },
    { "The Park", "Where both sides could meet.", LOC_PARK, 128, 154, NOLOC, ACT_PARK,
      "Rusty", "Nice day for the park, eh?" },
    { "Lake of Fire", "Toasty fishing on the bad side.", LOC_LAKE, 212, 180, ACTLOC_LAKE, NOLOC,
      "Capt. Hooky", "Arr! The lava's bitin' today!" },
    { "Beach", "Sand, sun and the sea.", LOC_BEACH, 34, 214, ACTLOC_LAKE, ACT_BEACH,
      "Sunny Dunes", "Sunscreen on? Let's play!" },
    { "Concert Hall", "Songs, shows and the studio.", LOC_CONCERT, 80, 206, ACTLOC_CONCERT_HALL, ACT_CONCERT,
      "Maestro Mew", "Mrrrr-aestro! The stage awaits!" },
    { "Graveyard", "Rest, flowers and a ghost or two.", LOC_GRAVEYARD, 166, 208, NOLOC, ACT_HAUNTING,
      "Mr. Solemn", "Welcome. Everyone ends up here... visiting." },
    { "Boreagotchi", "Your tamagotchi pet.", LOC_PET, 14, 236, NOLOC, NOLOC, NULL, NULL },
    { "Citizens", "Everyone on the island.", LOC_ROSTER, 242, 236, NOLOC, NOLOC, NULL, NULL },
};
#define NLOCS DOOMO_COUNTOF(locs)
DOOMO_STATIC_ASSERT(sizeof(locs) / sizeof(locs[0]) <= FP_LOC_MAX, locs_fit);

static const Loc menu_loc = {
    "Menu", "", LOC_MENU, 0, 0, NOLOC, NOLOC, NULL, NULL
};

/* ====================================================================== */
/* menu entries                                                             */
enum { E_APTS, E_MOVE_IN, E_SHOP, E_CAFE_SHOP, E_BLACK_MARKET, E_EXORCISE, E_PRACTICE,
       E_FUZZ_TALK, E_TREAT, E_WORKSHOP, E_ARENA, E_GRAVES, E_STROLL, E_PICNIC,
       E_VISIT_HELL, E_PEEK_WALL, E_CREATE_HILL, E_CREATE_HELL, E_RENT, E_AVATAR,
       E_NAME_ISLAND, E_SAVELOAD, E_OPTIONS, E_UNLOCKS, E_RECORDS, E_TITLE,
       E_NEWS, E_ROSTER, E_FAMILY, E_PET, E_HERE, E_ACTIVITY, E_SOON, E_GENRE, E_CLOSE, E_HELP,
       E_WALK_DISTRICT, E_CITY_ATLAS, E_MEET, E_MOMENT };

#define MENU_MAX 24
typedef struct {
    uint8_t code, icon, enabled;
    int16_t arg;
    const DoomoActivity *act;
    char label[30];
    const char *desc;            /* the help line; for a locked row, why it is locked */
    const char *key;             /* (CL5) the map's shortcut for the same thing ("R"), or NULL */
} Entry;

/* the hub's big state lives in the shared scene scratch (scene.h) */
typedef struct {
    FpIslandGeo geo;
    Entry ent[MENU_MAX];
    FpBCache bc;                 /* (integration, perf) building sprites */
} IslScratch;
DOOMO_STATIC_ASSERT(sizeof(IslScratch) <= DOOMO_SCENE_SCRATCH, island_scratch_fits);
static IslScratch *isp;

static struct {
    int sel;
    uint8_t menu_open;
    uint8_t atlas, atlas_side; /* real cell atlas; exactly same geometry as 3D map */
    uint8_t atlas_homes, atlas_chunk, atlas_lot; /* 50 lots/page, stable permanent addresses */
    uint8_t return_music; /* a 3D visit was pushed: resume hub song on pop */
    const Loc *mloc;
    int menu_t;
    int nent, esel, etop;
    uint8_t menu_dirty;
    uint8_t hold;                /* (perf) 2 = the popped menu's backdrop is the platform's held frame, 3 = the hub's */
    uint8_t hold_full;           /* a full popped frame was drawn: the next update may hold it */
    uint8_t hub_full;            /* (perf) a clean full hub frame was drawn: the next update may hold it */
    int16_t hub_toast;           /* (perf, I8) ui_toast_steady() of that frame (0: no toast on it); the hold lasts while it is unchanged */
    int16_t hub_tip;             /* (CL4) tip_steady() of that frame (0: no tip card on it), the same way */
    uint8_t dirty;               /* (perf) a button went down since the last full hub frame */
    uint8_t bs;                  /* (perf, I10) slices of a refresh built so far (0: not building) */
    uint8_t strip;               /* (perf, I11) the platform has the toast band of the last full hub frame, clean */
    uint8_t strip_dirty;         /* (perf, I11) drawn held ticks that must still put the band back (a toast was on it) */
    uint32_t full_t;             /* the tick of the last full hub frame */
    uint8_t live;                /* island_update ran since the last island_draw (nothing else is on top) */
    uint8_t glines;              /* (CL5, perf) the open menu's greeting lines, measured once (0: not yet) */
    uint8_t prob[FP_LOC_MAX];
    uint16_t here[ACT_COUNT], here_acc[ACT_COUNT];
    int scan;
    uint8_t wait;
    int16_t wait_arg;
    int song;
    int idle;
    char namebuf[FP_ISLAND_NAME_LEN];
    char petname[8];
} I;

static void build_menu(const Loc *L);
static void isl_ready(void);

/* (Re)claim the scratch; after another scene took it the geometry is
 * rebuilt by the gfx module and an open menu is rebuilt here. */
static IslScratch *isl(void)
{
    if (!isp || !scene_scratch_mine(FP_ISLAND_TAG)) {
        isp = (IslScratch *)scene_scratch(FP_ISLAND_TAG, sizeof(IslScratch));
        memset(isp, 0, sizeof(*isp));
        I.nent = 0;
        I.menu_dirty = 1;
    }
    return isp;
}

FpIslandGeo *fp_island_geo(void) { return &isl()->geo; }
FpBCache *fp_island_bcache(void) { return &isl()->bc; }

static int loc_index_of(int kind)
{
    int i;
    for (i = 0; i < NLOCS; i++) if (locs[i].kind == kind) return i;
    return 0;
}

static int arena_locked(void) { return !unlock_mode_ok(MODE_ARENA); }

static Entry *add(int code, int icon, const char *label, const char *desc)
{
    Entry *e;
    if (I.nent >= MENU_MAX) return NULL;
    e = &isl()->ent[I.nent++];
    memset(e, 0, sizeof(*e));
    e->code = (uint8_t)code;
    e->icon = (uint8_t)icon;
    e->enabled = 1;
    fp_strcpy(e->label, label, sizeof(e->label));
    e->desc = desc ? desc : "";
    return e;
}

/* (CL5, C9) why a "make a citizen" row is locked: that side has no free home (a constant string: no RAM) */
DOOMO_STATIC_ASSERT(DOOMO_DISTRICT_SIZE == 500, full_reason_counts_500_homes);
DOOMO_STATIC_ASSERT(!DOOMO_RES_SLOTS || DOOMO_LIVE_PER_DISTRICT == 250, full_reason_counts_250_homes);
static const char *full_reason(int d)
{
    (void)d;
#if DOOMO_RES_SLOTS
    return "Full: 250 of 250 homes. Someone must move out.";   /* GBA-500 (asserted above) */
#else
    return "Full: 500 of 500 homes. Someone must move out.";
#endif
}

/* (CL5) a row that cannot be used now: greyed, and its help line says why */
static void lock_row(Entry *e, int locked, const char *why)
{
    if (!e || !locked) return;
    e->enabled = 0;
    e->desc = why;
}

static void add_here(int act)
{
    Entry *e;
    char buf[30];
    if (act == NOLOC) return;
    doomo_snprintf(buf, sizeof(buf), "Who's here? (%d)", I.here[act % ACT_COUNT]);
    e = add(E_HERE, ICON_SMILE, buf, "See who's hanging out here right now.");
    if (e) e->arg = (int16_t)act;
    lock_row(e, I.here[act % ACT_COUNT] == 0, "Nobody is hanging out here right now.");
    /* Optional, opt-in observation, not another forced player task. The
     * background roster scan already counted visitors. Only pressing the
     * option selects real on-site witnesses; there is no draw/tick scan. */
    if (I.here[act % ACT_COUNT] > 0) {
        e = add(E_MOMENT, ICON_SPARK, "Catch a little moment",
                "Listen to residents who are really here.");
        if (e) e->arg = (int16_t)act;
    }
}

/* the activities registered at this location (activities.h): the ones
 * open right now first, then the locked / night-only ones, greyed with
 * their hint */
static void add_activities(int actloc, int soon)
{
    const DoomoActivity *open[16];
    int i, n = activity_count(), shown = 0, nopen;
    if (actloc == NOLOC) return;
    nopen = activities_at(actloc, open, 16);
    for (i = 0; i < nopen; i++) {
        Entry *e = add(E_ACTIVITY, open[i]->icon, open[i]->name, open[i]->desc);
        if (!e) break;
        e->act = open[i];
        shown++;
    }
    for (i = 0; i < n; i++) {
        const DoomoActivity *a = activity_at(i);
        Entry *e;
        if (!a || a->location != actloc || !fp_activity_visible(a) || activity_available(a)) continue;
        e = add(E_ACTIVITY, a->icon, a->name, a->desc);
        if (!e) break;
        e->act = a;
        e->enabled = 0;
        shown++;
    }
    if (!shown && soon) add(E_SOON, ICON_SPARK, "Coming soon!", "Something fun is being built here. Check back later!");
}


static void build_menu(const Loc *L)
{
    Entry *e;
    int free_hill = town_alloc_peek(0) >= 0, free_hell = town_alloc_peek(1) >= 0;
    I.nent = 0;
    switch (L->kind) {
    case LOC_TOWERS: case LOC_PITS: {
        int d = L->kind == LOC_PITS;
        add(E_APTS, ICON_HOUSE, "Browse homes", d ? "Peek into the windows of the Pits." :
            "Peek into the windows of the Towers.")->arg = (int16_t)d;
        e = add(E_MOVE_IN, ICON_EGG, "Move someone in", "Create a brand new citizen for a free home.");
        if (e) e->arg = (int16_t)d;
        lock_row(e, !(d ? free_hell : free_hill), full_reason(d));
        lock_row(e, !family_creation_unlocked(), family_creation_hint());
        /* The 3D neighborhood portal opens on the walkable path directly
         * outside this very apartment block, not a random city spawn. */
        add(E_WALK_DISTRICT, ICON_ARROW_R, "Walk the 3D district",
            "Visit 3D streets. SEL+B exits.")->arg = (int16_t)d;
        add(E_CITY_ATLAS, ICON_CHECK, "View true street map",
            "Real streets and doors.")->arg = (int16_t)d;
        add_activities(ACTLOC_APARTMENTS, 1);
        break; }
    case LOC_TOWN_HALL:
        /* (CL5, C9) at most FP_TOWN_HALL_ROWS rows with Leave: the civic things only. Save / Load, Options and
         * Name the island are in the START menu, Music Studio in the Concert Hall, Expand the House with the
         * homes (Towers / Pits). Rows keep their order, so Create is still the first row. */
        e = add(E_CREATE_HILL, ICON_HEART, "Create (Hillvile)", "A new citizen for the sweet side (Hillvile).");
        lock_row(e, !free_hill, full_reason(0));
        lock_row(e, !family_creation_unlocked(), family_creation_hint());
        e = add(E_CREATE_HELL, ICON_PENTAGRAM, "Create (Hellvile)", "A new citizen for the spooky side (Hellvile).");
        lock_row(e, !free_hell, full_reason(1));
        lock_row(e, !family_creation_unlocked(), family_creation_hint());
        add(E_RENT, ICON_COIN, "Collect rent", fp_rent_day() == doomo_town.day + 1 ?
            "Done for today. It comes in by itself each day." : "Once a day: everyone chips in a little.");
        e = add(E_FAMILY, ICON_HOUSE, "Family", "Your household. SELECT on the map opens it too.");
        if (e) e->key = "SEL";
        add(E_AVATAR, ICON_SMILE, "Your avatar", "Your own look (it fights in the Arena).");
        add(E_RECORDS, ICON_CHECK, "Town records", "Population, couples, exorcisms...");
        add_activities(ACTLOC_TOWN_HALL, 0);
        break;
    case LOC_SHOP:
        add(E_SHOP, ICON_COIN, "Go shopping", "Food, gifts, care, holy things and welding parts.");
        add_here(L->act);
        break;
    case LOC_BLACK_MARKET:
        add(E_BLACK_MARKET, ICON_SKULL, "Browse the stall", "Edgier stuff. Cheaper scrap. No holy water.");
        break;
    case LOC_CAFE:
        add(E_CAFE_SHOP, ICON_FOOD, "Order treats", "Fresh cakes and snacks for your citizens.");
        add_here(L->act);
        add_activities(ACTLOC_CAFE, 1);
        break;
    case LOC_CHURCH: {
        int n = 0, i;
        /* Sparse GBA towns have 500 physical resident slots, not 1000
         * active people. Count only occupied slots; the picker still
         * receives the canonical resident ID. */
        for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
            int id = town_slot_id(i);
            if (id >= 0 && fp_pick_match(PICK_POSSESSED, id)) n++;
        }
        e = add(E_EXORCISE, ICON_CROSS, n ? "Exorcise someone!" : "Exorcise someone",
                "Father Fuzz's ritual: prayer, holy water, true name.");
        lock_row(e, n == 0, "Nobody is possessed right now. Praise be!");
        add(E_PRACTICE, ICON_HEART, "Practice ritual", "Rehearse on a plush dummy. No stakes!");
        add(E_FUZZ_TALK, ICON_SMILE, "Talk to Father Fuzz", "Ask how the island's souls are doing.");
        add(E_SHOP, ICON_DROP, "Holy supplies", "Holy water, sage, salt and friends.")->arg = 3;
        add_here(L->act);
        break; }
    case LOC_HOSPITAL: {
        int n = 0, i;
        for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
            int id = town_slot_id(i);
            if (id >= 0 && fp_pick_match(PICK_SICK, id)) n++;
        }
        e = add(E_TREAT, ICON_CROSS, "Treat someone (H$40)", "Dr. Bloom patches up a sick citizen.");
        lock_row(e, n == 0, "Nobody is sick right now. Come back later!");
        add_here(L->act);
        break; }
    case LOC_WORKSHOP:
        add(E_WORKSHOP, ICON_WRENCH, "Weld & armory", "Rivet's welding bench and your weapons.");
        add_here(L->act);
        break;
    case LOC_ARENA:
        e = add(E_ARENA, ICON_GUN, "Enter the Demon Arena", "Survive wave after wave. Brutal or cute.");
        if (e) e->enabled = (uint8_t)!arena_locked();
        add_activities(ACTLOC_ARENA, 1);
        break;
    case LOC_GRAVEYARD:
        add(E_GRAVES, ICON_SKULL, "Visit the graves", "Flowers, memories, and the ghost rite.");
        add_here(L->act);
        break;
    case LOC_PARK:
        add(E_STROLL, ICON_ARROW_R, unlock_mode_ok(MODE_UNITED_PARK) ? "Stroll the park" : "Walk around HaHaland",
            "Walk around the town yourself.");
        add(E_PICNIC, ICON_FOOD, "Picnic (H$120)", "Everyone at the park gets snacks and smiles.");
        add_here(L->act);
        break;
    case LOC_WALL:
        e = add(E_VISIT_HELL, ICON_PENTAGRAM, "Visit Hellvile", "Cross the gate and walk the bad side.");
        if (e) e->enabled = (uint8_t)unlock_mode_ok(MODE_HELLVILE_VISITS);
        add(E_PEEK_WALL, ICON_CLOUD, "Peek over the Wall", "What's going on over there?");
        break;
    case LOC_SQUARE:
        add_here(L->act);
        add_activities(ACTLOC_HELLVILE, 1);
        break;
    case LOC_LAKE: case LOC_BEACH:
        add_here(L->act);
        add_activities(ACTLOC_LAKE, 1);
        break;
    case LOC_FUN_FAIR:
        add_activities(ACTLOC_FUN_FAIR, 1);
        break;
    case LOC_LIBRARY:
        add_activities(ACTLOC_LIBRARY, 1);
        add(E_UNLOCKS, ICON_STAR, "Unlocks gallery", "Everything you've earned, and how to get the rest.");
        e = add(E_NEWS, ICON_CLOUD, "News archive", "Everything that's happened lately.");
        if (e) e->key = "L";
        e = add(E_ROSTER, ICON_SMILE, "Citizen records", "Look up any citizen.");
        if (e) e->key = "R";
        break;
    case LOC_CONCERT:
        add_activities(ACTLOC_CONCERT_HALL, 1);
        add_here(L->act);
        doomo_snprintf(fp_tmp, sizeof(fp_tmp), "Tonight: %s", doomo_music_names[sim_concert_genre() % MUSIC_COUNT]);
        add(E_GENRE, ICON_NOTE, fp_tmp, "Fans of tonight's genre flock to the hall.");
        break;
    case LOC_MENU:
        /* (CL5, C9) the rows keep their places (scripts and journeys count them); the map's shortcut keys are
         * shown beside the rows they open, Name the island moved here from Town Hall (above CL4's Help, which keeps
         * its place three rows up from the bottom: clarity_tips.txt reaches it with UP x3), and the menu has one
         * way out to the title ("Quit to title"); the last row only closes the menu */
        e = add(E_ROSTER, ICON_SMILE, "Citizens", "Browse every citizen on the island. (R on the map)");
        if (e) e->key = "R";
        e = add(E_NEWS, ICON_CLOUD, "News", "The island's news feed. (L on the map)");
        if (e) e->key = "L";
        add(E_PET, ICON_EGG, "Boreagotchi", "Your tamagotchi pet.");
        add(E_SAVELOAD, ICON_HEART, "Save / Load", "Keep your island safe. (START in this menu saves.)");
        add(E_OPTIONS, ICON_WRENCH, "Options", "Settings for everything.");
        e = add(E_FAMILY, ICON_HOUSE, "Family", "Your household. SELECT on the map opens it too.");
        if (e) e->key = "SEL";
        add(E_UNLOCKS, ICON_STAR, "Unlocks", "Everything you've earned.");
        add(E_RECORDS, ICON_CHECK, "Town records", "Island statistics.");
        add(E_NAME_ISLAND, ICON_STAR, "Name the island", "Give your island a name of its own.");
        /* Above Help/Title/Close: this tail stays fixed for legacy
         * START, UP x3 -> Help and the no-dead-end Close key. */
        add(E_CITY_ATLAS, ICON_CHECK, "City Atlas", "Real 3D streets and doors.")->arg = 0;
        add(E_HELP, ICON_CHECK, "Help", "The Field Guide: every rule and word, explained.");   /* CL4 */
        add(E_TITLE, ICON_ARROW_L, "Quit to title", "Back to the title screen. Save first: START here saves.");
        add(E_CLOSE, ICON_X, "Close", "Back to the map (B does it too).");
        return;
    default: break;
    }
#ifdef DOOMO_HAS_TALK
    /* An accepted invitation now has a clear arrival point even for
     * Free Play users who never open the 3D Story street/door menu.
     * Query only on menu construction (and its existing 32-frame refresh),
     * never during island rendering or in the population scan. */
    if (L->act != NOLOC && L->act < ACT_COUNT) {
        int guests[TALK_CAP_INVITE_TOWN], i;
        int count = talk_outcome_meet_guests(L->act, guests, TALK_CAP_INVITE_TOWN);
        for (i = 0; i < count && I.nent < MENU_MAX - 1; i++) {
            const DoomoResident *friend = town_res(guests[i]);
            char label[30];
            doomo_snprintf(label, sizeof label, "Meet %s here!", friend->name);
            e = add(E_MEET, ICON_HEART, label,
                    "Your friend arrived! Chat or share an activity.");
            if (e) e->arg = (int16_t)guests[i];
        }
    }
#endif
    add(E_CLOSE, ICON_X, "Leave", "Back to the map (B does it too).");
}

/* ====================================================================== */
/* callbacks                                                                */
static void cb_title(int yes) { if (yes) scene_set(&SCENE_TITLE, 0); }

/* U3c: quick save closes the START menu on success. J7 keeps its two presses
 * when the island owns the slot or the player has erased it. */
static void quick_save(void)
{
    char buf[96];
    if (save_game(1)) {
        fp_autosave_bind();
        I.menu_open = 0;
        doomo_snprintf(buf, sizeof(buf), STR_ICON_HEART " Saved! (%u KB)", (unsigned)((save_last_size() + 1023) / 1024));
        ui_toast(buf);
        audio_sfx(SFX_SPARKLE);
        fp_fx_burst(fp_sw() / 2, fp_sh() / 2, FX_HEART, 12);
    } else {
        audio_sfx(SFX_ERROR);
        doomo_snprintf(buf, sizeof(buf), "Couldn't save: %s. Your old save is safe.",
                       save_last_error()[0] ? save_last_error() : "unknown error");
        ui_say(-1, buf);
    }
}

static void cb_quick_save(int yes) { if (yes) quick_save(); }

static void cb_name_island(int ok)
{
    if (!ok) return;
    fp_set_island_name(I.namebuf);
    if (I.namebuf[0]) fp_achieve(UL_FP_NAMER);
    audio_sfx(SFX_SPARKLE);
    doomo_snprintf(fp_tmp, sizeof(fp_tmp), STR_ICON_STAR " Welcome to %s!", I.namebuf[0] ? I.namebuf : "Hellvile Park");
    ui_toast(fp_tmp);
}

static void cb_pet_name(int ok)
{
    if (!ok) return;
    pet_new(I.petname[0] ? I.petname : "Mochi");
    audio_sfx(SFX_EGG_CRACK);
    scene_push(&SCENE_PET, 0);
}

static void cb_exorcise(int id)
{
    if (id < 0) return;
    I.wait = FP_WAIT_EXORCISM;
    scene_push(&SCENE_EXORCISM, id);
}

static void cb_open(int id) { if (id >= 0) fp_open_resident(id); }

static void cb_treat(int id)
{
    const char *line;
    if (id < 0) return;
    if (doomo_town.money < 40) { ui_say(-1, "Dr. Bloom: \"That's H$40, dear. Come back with coins.\""); return; }
    doomo_town.money -= 40;
    inv_add(ITEM_MEDICINE, 1);
    line = sim_heal(id, ITEM_MEDICINE);
    audio_sfx(SFX_HOLY);
    ui_say(id, line);
    fp_achieve(UL_FP_HEALER);
}

static void open_pet(void)
{
    if (pet_exists()) { scene_push(&SCENE_PET, 0); return; }
    fp_strcpy(I.petname, "Mochi", sizeof(I.petname));
    ui_say(-1, "A mysterious egg is wobbling on your doorstep... It's a Boreagotchi! Give it a name!");
    ui_say_done(NULL);
    ui_text_entry("Name your Boreagotchi", I.petname, sizeof(I.petname), cb_pet_name);
}

static void town_records(void)
{
    int i, hill = 0, hell = 0, poss = 0, lost = 0, ghosts = 0, couples = 0, cross = 0;
    char buf[160];
    const DoomoSimStats *s = sim_stats();
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
        int id = town_slot_id(i);
        int st = doomo_town.res[i].status;
        if (id < 0 || st == RES_EMPTY || st == RES_DEAD) continue;
        if (RES_DISTRICT(id)) hell++; else hill++;
        if (st == RES_POSSESSED) poss++;
        if (st == RES_SOUL_LOST) lost++;
        if (st == RES_GHOST) ghosts++;
    }
    for (i = 0; i < doomo_town.edge_count; i++) {
        const DoomoEdge *e = &doomo_town.edges[i];
        int k = e->kind & REL_KIND_MASK;
        if (k == REL_DATING || k == REL_MARRIED) couples++;
        if (e->a < DOOMO_MAX_RESIDENTS && e->b < DOOMO_MAX_RESIDENTS &&
            RES_DISTRICT(e->a) != RES_DISTRICT(e->b) && (k == REL_FRIEND || k == REL_BEST_FRIEND))
            cross++;
    }
    doomo_snprintf(buf, sizeof(buf), "Population: %d in Hillvile, %d in Hellvile. %d ghosts float about.",
                   hill, hell, ghosts);
    ui_say(-1, buf);
    doomo_snprintf(buf, sizeof(buf), "Couples: %d. Cross-border friendships: %d. Graves: %d.",
                   couples, cross, doomo_town.grave_count);
    ui_say(-1, buf);
    doomo_snprintf(buf, sizeof(buf), "Possessed right now: %d. Lost souls: %d. Exorcisms won: %u.",
                   poss, lost, (unsigned)progress_get(PROG_EXORCISMS_WON));
    ui_say(-1, buf);
    doomo_snprintf(buf, sizeof(buf), "Since you arrived: %u weddings, %u babies, %u breakups, %u news stories.",
                   (unsigned)s->marriages, (unsigned)s->babies, (unsigned)s->breakups, (unsigned)s->news);
    ui_say(-1, buf);
    if (doomo_town.monster_meter)
        ui_say(-1, "...and people whisper about a MONSTER. Everyone remembers.");
}

static void fuzz_talk(void)
{
    int i, poss = 0, lost = 0, dark = 0, fuzz = loc_index_of(LOC_CHURCH);
    int speaker = fp_host_in_town(roster_find("Father Fuzz")) ? roster_find("Father Fuzz") : -1;
    char buf[160];
    (void)fuzz;
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
        const DoomoResident *r = &doomo_town.res[i];
        if (r->status == RES_POSSESSED) poss++;
        else if (r->status == RES_SOUL_LOST) lost++;
        else if (r->status == RES_ALIVE && r->stat[STAT_CORRUPTION] >= 70) dark++;
    }
    if (!poss && !lost && !dark) {
        ui_say(speaker, "All the island's souls are bright and fluffy today. Praise be! Keep them happy and clean.");
        return;
    }
    doomo_snprintf(buf, sizeof(buf), "%d possessed, %d teetering on the edge... and %d lost souls.",
                   poss, dark, lost);
    ui_say(speaker, buf);
    ui_say(speaker, "Holy water, sage and a well-rested host help the ritual. Three failures and a soul is lost.");
    if (lost) ui_say(speaker, "A lost soul can only be laid to rest. It's... a kindness. I'll be with you.");
}

static void peek_wall(void)
{
    int i, hell = 0, poss = 0, cross = 0;
    char buf[160];
    for (i = DOOMO_LIVE_PER_DISTRICT; i < DOOMO_LIVE_RESIDENTS; i++) {
        int st = doomo_town.res[i].status;
        if (fp_living_status(st)) hell++;
        if (st == RES_POSSESSED) poss++;
    }
    for (i = 0; i < doomo_town.edge_count; i++) {
        const DoomoEdge *e = &doomo_town.edges[i];
        if (e->a < DOOMO_MAX_RESIDENTS && e->b < DOOMO_MAX_RESIDENTS &&
            RES_DISTRICT(e->a) != RES_DISTRICT(e->b) && e->value > 15) cross++;
    }
    if (!hell) {
        ui_say(-1, "You climb up and peek over... Hellvile is empty. Just a few tumbleweeds and a sad bat.");
        return;
    }
    doomo_snprintf(buf, sizeof(buf), "Over the Wall: %d Hellvile citizens. Purple lights, loud music, smells like toast.",
                   hell);
    ui_say(-1, buf);
    doomo_snprintf(buf, sizeof(buf), "%d friendships cross the Wall already. %s", cross,
                   poss ? "Something is possessing folks over there..." : "Maybe one day it'll come down.");
    ui_say(-1, buf);
}

static void picnic(void)
{
    int i, n = 0;
    char buf[80];
    if (doomo_town.money < 120) { audio_sfx(SFX_ERROR); ui_toast("A picnic costs H$120."); return; }
    doomo_town.money -= 120;
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
        DoomoResident *r = &doomo_town.res[i];
        if (r->status != RES_ALIVE && r->status != RES_GHOST) continue;
        if (r->activity != ACT_PARK && r->activity != ACT_WANDERING) continue;
        r->stat[STAT_HUNGER] = (uint8_t)DOOMO_MIN(100, r->stat[STAT_HUNGER] + 30);
        r->stat[STAT_HAPPY] = (uint8_t)DOOMO_MIN(100, r->stat[STAT_HAPPY] + 15);
        r->stat[STAT_SOCIAL] = (uint8_t)DOOMO_MIN(100, r->stat[STAT_SOCIAL] + 15);
        n++;
    }
    progress_add(PROG_MEALS_SERVED, n);
    doomo_snprintf(buf, sizeof(buf), "Picnic in the park! %d citizens munched sandwiches.", n);
    sim_news_push(buf);
    audio_sfx(SFX_HAPPY);
    fp_fx_burst(fp_mx(128), fp_my(140), FX_CONFETTI, 24);
    ui_toast(STR_ICON_HEART " What a lovely picnic!");
    fp_achieve(UL_FP_PICNIC);
}

/* LS-QA: rent collects itself once a day, a moment after the hub is idle (RENT_AUTO_IDLE ticks with
 * no menu open); the Town Hall row still works, and says so when today's is already in. */
#define RENT_AUTO_IDLE 90

static void collect_rent_now(void)
{
    int i, n = 0, amount;
    char buf[64];
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
        int st = doomo_town.res[i].status;
        if (st == RES_ALIVE || st == RES_GHOST) n++;
    }
#if DOOMO_RES_SLOTS
    /* GBA-500: half the citizens chip in twice as much, so a full town pays what it pays elsewhere */
    amount = 50 + n * (2 * DOOMO_MAX_RESIDENTS / DOOMO_LIVE_RESIDENTS);
#else
    amount = 50 + n * 2;
#endif
    doomo_town.money += (uint32_t)amount;
    progress_add(PROG_MONEY_EARNED, amount);
    fp_set_rent_day(doomo_town.day + 1);
    doomo_snprintf(buf, sizeof(buf), STR_ICON_COIN " Rent collected: +%d H$", amount);
    ui_toast(buf);
    audio_sfx(SFX_PICKUP);
    fp_fx_burst(fp_sw() / 2, fp_sh() / 2, FX_COIN, 16);
    fp_achieve(UL_FP_LANDLORD);
}

static void collect_rent(void)
{
    if (fp_rent_day() == doomo_town.day + 1) {
        ui_say(-1, "You've already collected today's rent. Come back tomorrow!");
        return;
    }
    collect_rent_now();
}

#define HUB_HOLD 8                       /* ticks between two hub pictures (was 6; the GBA draws every 3rd tick) */
/* (perf, I10) On a platform that can build a frame over several ticks (plat_build_frame: the GBA) the new picture
 * is drawn in HUB_SLICES ticks, the last HUB_SLICES of every HUB_HOLD, into the hidden page while the old one stays
 * shown, so no tick draws the whole ~70 ms frame. Slice 0..2 draw the map in phases, the last one everything over
 * it and ends the build. Anything that changes the picture (a press, a toast changing, a dialogue, a particle, a
 * menu) ends the build and draws the frame in one go as before. */
#define HUB_SLICES 4
#define HUB_CUT0 FP_MAP_ROADS            /* slice 0: clear + sea, land, patches */
#define HUB_CUT1 FP_MAP_BUILDINGS        /* slice 1: roads, decos, walkers; slice 2: buildings, weather */
static int hub_held;                     /* hub frames held so far (test hook) */
int fp_island_hub_held(void) { return hub_held; }
static int hub_hold_off;                 /* test hook: never hold the hub (every frame drawn in full) */
void fp_island_hub_hold_off(int off) { hub_hold_off = off; }

/* (CL4) a toast is not drawn (and its timer waits) while a tip card is up (game.c): only a toast that is drawn
 * matters to a kept frame */
static int toast_shown(void)
{
    return ui_toast_pending() && !tip_active();
}

/* (CL4) the same for a tip card: one that was steady on the kept frame is still the same card; without one, none
 * may have appeared. The card sits above the news strip (tips.c), which repaints itself on kept frames. */
static int hub_tip_same(void)
{
    return I.hub_tip ? tip_steady() == I.hub_tip : !tip_active();
}

/* (perf, I8 + I11) what a held hub tick does about the toast:
 *   1  nothing: the toast that was steady when the kept frame was drawn is on both pages and still the same steady
 *      toast (only its timer runs, I8), or no toast is drawn at all;
 *   2  (I11) the toast moves over the kept frame (slides in or out, scrolls, a new line) or has just gone: the
 *      toast's band is put back from the clean copy the platform kept of the last full frame (plat_strip) and the
 *      toast draws itself on it, so a slide costs a band copy and a toast instead of a full ~70 ms frame;
 *   0  the frame must be drawn in full (a platform without the band copy: as before I11). */
static int hub_toast_mode(void)
{
    if (I.hub_toast && ui_toast_steady() == I.hub_toast) return 1;
    if (!I.hub_toast && !toast_shown() && !I.strip_dirty) return 1;
    return I.strip ? 2 : 0;
}

/* (I11) the toast holds still on the screen: a refresh may be built over several ticks (the shown page is presented
 * again meanwhile, so a moving toast would stop); while it moves, the refresh waits */
static int hub_toast_still(void)
{
    return toast_shown() ? ui_toast_steady() != 0 : !I.strip_dirty;
}

/* (I11) a held tick in mode 2: the band back to the kept frame's, clean; 0 when the platform lost it */
static int hub_band_back(void)
{
    int by, bh;
    if (plat_draw_skipped()) return 1;           /* nothing is drawn on a catch-up tick */
    ui_toast_band(&by, &bh);
    if (!plat_strip(PLAT_STRIP_RESTORE, by, bh)) return 0;
    /* a toast draws now, or the kept picture had one on both pages (a steady one that just went): this page, then
     * the other one, need the band back */
    if (toast_shown() || I.hub_toast) I.strip_dirty = 2;
    else if (I.strip_dirty) I.strip_dirty--;
    I.hub_toast = 0;                             /* the toast is not part of the kept picture any more */
    return 1;
}

/* (perf) let go of the held menu backdrop: whatever an entry does (money, citizens, a new scene) shows
 * behind the menu again, drawn in full, and the next popped frame is held anew */
static void hold_drop(void)
{
    if (I.hold) plat_hold_frame(0);
    I.hold = 0;
    I.hold_full = 0;
    I.hub_full = 0;
    I.bs = 0;
    I.strip = 0;
    I.strip_dirty = 0;
}

/* A physical city atlas, derived from the same DoomoMap as the console's
 * 3D renderer. Switch sides without another copy of the 64x64 map: only
 * one live DoomoMap is loaded, with no extra saved state or bitmap. */
static void atlas_load(int side)
{
    I.atlas = 1;
    I.atlas_side = (uint8_t)(side != 0);
    I.atlas_homes = 0;
    I.menu_open = 0;
    I.hub_full = 0;
    /* The atlas is a mode of SCENE_ISLAND, not a scene_push, so the
     * old island hint toast otherwise floats over its physical map/title.
     * Clear it once on entry, never every draw (proof runner capture). */
    ui_toast_clear();
    map_load(side ? MAPID_HELLVILE : MAPID_HAHALAND);
}

#ifdef DOOMO_HAS_TALK
/* The same day-scoped reservation the 3D place door uses. There is
 * never a separate hub-only date, resident duplicate or phantom meetup. */
static const char *meet_options[3] = {
    "Catch up (free)", "Spend time together", "Maybe later"
};
static int16_t meet_guest;

static const char *meet_activity_name(int venue)
{
    switch (venue) {
    case ACT_CAFE: return "Share snacks (6 H$)";
    case ACT_PARK: return "Take a walk";
    case ACT_BEACH: return "Enjoy the sea air";
    case ACT_CONCERT: return "Hear the concert";
    case ACT_WORKSHOP: return "Tinker together";
    case ACT_SHOP: return "Browse the shelves";
    case ACT_CHURCH: return "Reflect together";
    default: return "Spend time together";
    }
}

/* Shared visit dialogue belongs to Talk outcome, not to this map renderer.
 * Story doors and the City Map now speak the very same resident language. */

static void meet_pick(int choice)
{
    int venue = I.mloc ? I.mloc->act : -1, guest = meet_guest, kind, done;
    if (choice < 0 || choice >= 2 || venue < 0 || venue >= ACT_COUNT) return;
    kind = choice == 0 ? TALK_MEET_CHAT : TALK_MEET_ACTIVITY;
    if (!talk_outcome_meet_present(guest, venue)) {
        ui_toast("Your selected guest isn't here right now.");
        I.menu_dirty = 1;
        return;
    }
    if (kind == TALK_MEET_ACTIVITY && venue == ACT_CAFE && doomo_town.money < 6u) {
        ui_say(guest, "We can still talk for free. Two snacks cost 6 H$.");
        return; /* not charged, not consumed */
    }
    done = talk_outcome_meet_kind(guest, venue, kind);
    if (done < 0) {
        ui_toast("The planned meetup is no longer available.");
        I.menu_dirty = 1;
        return;
    }
    I.menu_dirty = 1; /* remove the consumed invite before the next menu draw */
    audio_sfx(SFX_HAPPY);
    fp_fx_burst(fp_sw() / 2, fp_sh() / 2, FX_HEART, 8);
    ui_say(done, talk_outcome_meet_reply(done, venue, kind));
}

static void open_meet(int guest)
{
    int venue = I.mloc ? I.mloc->act : -1;
    if (!talk_outcome_meet_present(guest, venue)) {
        ui_toast("Your invited friend isn't here now.");
        I.menu_dirty = 1;
        return;
    }
    meet_guest = (int16_t)guest;
    meet_options[1] = meet_activity_name(venue);
    ui_choice(guest, "What shall we do together?", meet_options, 3, meet_pick);
}
#endif

/* Small, occasional comedy emerging from actual co-location.
 * Listening is read-only: no free relationship, news or item reward.
 * A second resident is found only on a deliberate button press.
 * If one or both moved since the menu snapshot, the observation is
 * revalidated rather than teleporting them back for a scene. */
/* A tiny rotating *view* into the actual local social graph. The first
 * two IDs gave every player the same daily vignette forever and sometimes
 * asked a possessed resident to tell a fluffy joke. Anchor selection at
 * this game-hour/place, prefer an existing meaningful bond among up to 24
 * present citizens, and leave the sim completely untouched. This scan
 * runs only on an explicit menu choice, never on frame/tick/draw. */
static void moment_people(int act, int *a, int *b, int *unwell)
{
    uint32_t start = ((uint32_t)act * 73u + doomo_town.day * 101u +
                      (uint32_t)town_hour() * 37u) % DOOMO_LIVE_RESIDENTS;
    int k, i, fallback = -1, considered = 0;
    *a = *b = *unwell = -1;
    for (k = 0; k < DOOMO_LIVE_RESIDENTS; k++) {
        const DoomoResident *r;
        int kind, slot = (int)((start + (uint32_t)k) % DOOMO_LIVE_RESIDENTS);
        i = town_slot_id(slot);
        if (i < 0) continue;
        r = &doomo_town.res[slot];
        if (!r || r->activity != act) continue;
        if (r->status != RES_ALIVE) {
            if (*unwell < 0 && (r->status == RES_GHOST ||
                                r->status == RES_SOUL_LOST ||
                                r->status == RES_POSSESSED))
                *unwell = i;
            continue;
        }
        if (*a < 0) { *a = i; continue; }
        if (fallback < 0) fallback = i;
        kind = rel_kind(*a, i);
        if (kind == REL_FRIEND || kind == REL_BEST_FRIEND ||
            kind == REL_RIVAL || kind == REL_NEMESIS ||
            kind == REL_FAMILY || kind == REL_DATING ||
            kind == REL_MARRIED) {
            *b = i; break;
        }
        if (++considered >= 24) break; /* bound edge lookups */
    }
    if (*b < 0) *b = fallback;
}

static void observe_moment(int act)
{
    int a, b, unwell, kind;
    const DoomoResident *r;
    char line[112];
    if (act < 0 || act >= ACT_COUNT) return;
    moment_people(act, &a, &b, &unwell);
    if (a < 0) {
        if (unwell >= 0) {
            r = town_res(unwell);
            ui_say(unwell, r->status == RES_GHOST ?
                   "I used to come here when the streetlights were brighter." :
                   r->status == RES_POSSESSED ?
                   "Something else keeps trying to speak through me." :
                   "I remember this place, but everything feels far away.");
        } else {
            ui_toast("Everyone wandered off. Try again later.");
            I.menu_dirty = 1;
        }
        return;
    }
    if (b < 0) {
        r = town_res(a);
        if (r && r->mood == MOOD_SAD)
            ui_say(a, "I came outside to clear my head. It's taking a while.");
        else if (act == ACT_CONCERT)
            ui_say(a, "Do you think the floorboards can hear the music?");
        else {
            doomo_snprintf(line, sizeof line,
                           "I think a cloud is practicing %s up there.",
                           doomo_hobby_names[RES_LIKE_HOBBY(r) % HOBBY_COUNT]);
            ui_say(a, line);
        }
        return;
    }
    kind = rel_kind(a, b);
    r = town_res(a);
    if (kind == REL_RIVAL || kind == REL_NEMESIS) {
        doomo_snprintf(line, sizeof line,
                       "I came to %s to relax. Then you arrived!",
                       I.mloc ? I.mloc->name : "town");
        ui_say(a, line);
        ui_say(b, "I was relaxing first!");
    } else if (kind == REL_FRIEND || kind == REL_BEST_FRIEND ||
               kind == REL_FAMILY || kind == REL_DATING || kind == REL_MARRIED) {
        doomo_snprintf(line, sizeof line,
                       "I want to start a club for %s. Will you join?",
                       doomo_hobby_names[RES_LIKE_HOBBY(r) % HOBBY_COUNT]);
        ui_say(a, line);
        ui_say(b, "Only if we get a tiny flag.");
    } else if (act == ACT_CAFE) {
        doomo_snprintf(line, sizeof line,
                       "Does %s need its own little chair?",
                       doomo_food_names[RES_LIKE_FOOD(r) % FOOD_COUNT]);
        ui_say(a, line);
        ui_say(b, "Maybe. Ask the waiter.");
    } else {
        doomo_snprintf(line, sizeof line,
                       "If %s was a sport, would you watch?",
                       doomo_hobby_names[RES_LIKE_HOBBY(r) % HOBBY_COUNT]);
        ui_say(a, line);
        ui_say(b, "Only if the clouds are on our team.");
    }
}

static void run_entry(const Entry *e)
{
    hold_drop();
    if (!e->enabled) {
        audio_sfx(SFX_ERROR);
        if (e->code == E_ACTIVITY) ui_toast(fp_activity_reason(e->act));
        else if (e->code == E_ARENA) {
            const DoomoUnlock *u = unlock_find(UL_CAT_MODE, 0, MODE_ARENA);
            ui_toast(u && u->how ? u->how : "Locked!");
        } else if (e->code == E_VISIT_HELL) {
            const DoomoUnlock *u = unlock_find(UL_CAT_MODE, 0, MODE_HELLVILE_VISITS);
            ui_toast(u && u->how ? u->how : "The gate is locked tight.");
        } else if (e->desc && e->desc[0]) ui_toast(e->desc);    /* (CL5) the reason its help line gives */
        return;
    }
    if (e->code != E_CLOSE) audio_sfx(SFX_SELECT);
    switch (e->code) {
    case E_CLOSE: I.menu_open = 0; audio_sfx(SFX_CANCEL); break;
    case E_APTS: scene_push(&SCENE_APARTMENTS, e->arg); break;
    case E_CITY_ATLAS: atlas_load(e->arg); break;
    case E_WALK_DISTRICT:
        I.menu_open = 0;  /* return to the visible city map, not a stale menu */
        I.return_music = 1;
        scene_push(&SCENE_STORY, e->arg ? STORY_ARG_VISIT_HELL_HOMES :
                                     STORY_ARG_VISIT_HILL_HOMES);
        break;
    case E_MOVE_IN: case E_CREATE_HILL: case E_CREATE_HELL: {
        int d = e->code == E_CREATE_HELL || (e->code == E_MOVE_IN && e->arg);
        if (!family_creation_unlocked()) { ui_say(-1, family_creation_hint()); break; }
        I.wait = FP_WAIT_CREATOR;
        scene_push(&SCENE_CREATOR, d ? -2 : -1);
        break; }
    case E_AVATAR: I.wait = FP_WAIT_OTHER; scene_push(&SCENE_CREATOR, -3); break;
    case E_SHOP: scene_push(&SCENE_SHOP, FP_SHOP_ARG_SHOP | (e->arg << 4)); break;
    case E_CAFE_SHOP: scene_push(&SCENE_SHOP, FP_SHOP_ARG_CAFE); break;
    case E_BLACK_MARKET: scene_push(&SCENE_SHOP, FP_SHOP_ARG_BLACK_MARKET); break;
    case E_EXORCISE: fp_pick("Who needs saving?", PICK_POSSESSED, -1, cb_exorcise); break;
    case E_PRACTICE: I.wait = FP_WAIT_EXORCISM; scene_push(&SCENE_EXORCISM, -1); break;
    case E_FUZZ_TALK: fuzz_talk(); break;
    case E_TREAT: fp_pick("Who's feeling sick?", PICK_SICK, -1, cb_treat); break;
    case E_WORKSHOP: scene_push(&SCENE_WORKSHOP, 0); break;
    case E_ARENA: scene_push(&SCENE_ARENA, 0); break;
    case E_GRAVES: scene_push(&SCENE_GRAVEYARD, 0); break;
    case E_STROLL:
        I.menu_open = 0; I.return_music = 1;
        scene_push(&SCENE_STORY, unlock_mode_ok(MODE_UNITED_PARK) ? STORY_ARG_VISIT_PARK : STORY_ARG_VISIT_HAHALAND);
        break;
    case E_PICNIC: picnic(); break;
    case E_VISIT_HELL:
        I.menu_open = 0; I.return_music = 1;
        scene_push(&SCENE_STORY, STORY_ARG_VISIT_HELLVILE);
        break;
    case E_PEEK_WALL: peek_wall(); break;
    case E_RENT: collect_rent(); break;
    case E_NAME_ISLAND:
        fp_strcpy(I.namebuf, fp_island_name(), sizeof(I.namebuf));
        ui_text_entry("Name your island", I.namebuf, FP_ISLAND_NAME_LEN, cb_name_island);
        break;
    case E_SAVELOAD: scene_push(&SCENE_SAVELOAD, FP_SL_ARG_MANAGE); break;
    case E_OPTIONS: scene_push(&SCENE_OPTIONS, 0); break;
    case E_UNLOCKS: scene_push(&SCENE_UNLOCKS, 0); break;
    case E_RECORDS: town_records(); break;
    case E_HELP: scene_push(&SCENE_LIB_HELP, 0); break;                 /* CL4: the Field Guide */
    case E_TITLE: ui_confirm("Back to the title screen? Unsaved changes will be lost!", cb_title); break;
    case E_NEWS: scene_push(&SCENE_NEWS, 0); break;
    case E_ROSTER: scene_push(&SCENE_ROSTER, FP_ROSTER_ARG_BROWSE); break;
    case E_FAMILY: scene_push(&SCENE_FAMILY, 0); break;
    case E_PET: open_pet(); break;
#ifdef DOOMO_HAS_TALK
    case E_MEET: open_meet(e->arg); break;
#endif
    case E_MOMENT: observe_moment(e->arg); break;
    case E_HERE:
        doomo_snprintf(fp_tmp, sizeof(fp_tmp), "%s", fp_activity_name(e->arg));
        fp_pick_act(fp_tmp, e->arg, cb_open);
        break;
    case E_ACTIVITY: activity_launch(e->act); break;
    case E_SOON: fp_fx_burst(fp_sw() / 2, fp_sh() / 2, FX_STAR, 8); audio_sfx(SFX_SQUEAK); break;
    case E_GENRE:
        doomo_snprintf(fp_tmp, sizeof(fp_tmp), "Tonight is %s night! Fans are lining up.",
                       doomo_music_names[sim_concert_genre() % MUSIC_COUNT]);
        ui_say(-1, fp_tmp);
        break;
    default: break;
    }
}

/* ====================================================================== */
/* problems / crowds                                                        */
static void count_problems(void)
{
    int i, n = sim_problem_count();
    memset(I.prob, 0, sizeof(I.prob));
    for (i = 0; i < n; i++) {
        const DoomoProblem *p = sim_problem(i);
        int k;
        if (!p) continue;
        switch (p->kind) {
        case PROB_POSSESSED: case PROB_CORRUPTION: case PROB_NIGHTMARE: k = LOC_CHURCH; break;
        case PROB_SICK: k = LOC_HOSPITAL; break;
        case PROB_HUNGRY: k = LOC_CAFE; break;
        default: k = RES_DISTRICT(p->resident) ? LOC_PITS : LOC_TOWERS; break;
        }
        k = loc_index_of(k);
        if (I.prob[k] < 255) I.prob[k]++;
    }
}

/* The map needs one fresh crowd snapshot about every eight frames.
 * Scan the actual resident storage, not all 1000 possible IDs: on
 * GBA-500 this halves both lookups and slot visits, while consoles with
 * 1000 live records retain exactly the old 125-per-frame cadence.
 * Saturation prevents a concert of >255 citizens wrapping back to 0
 * (which would incorrectly hide the "Catch a little moment" action).
 * No resident state is changed, no new arrays or frame allocations. */
static void scan_crowds(void)
{
    int k;
    const int budget = (DOOMO_LIVE_RESIDENTS + 7) / 8;
    for (k = 0; k < budget; k++) {
        const DoomoResident *r = &doomo_town.res[I.scan];
        if (fp_living_status(r->status) && r->activity < ACT_COUNT &&
            I.here_acc[r->activity] < 255)
            I.here_acc[r->activity]++;
        if (++I.scan >= DOOMO_LIVE_RESIDENTS) {
            I.scan = 0;
            memcpy(I.here, I.here_acc, sizeof(I.here));
            memset(I.here_acc, 0, sizeof(I.here_acc));
        }
    }
}

static void full_scan(void)
{
    int i;
    memset(I.here_acc, 0, sizeof(I.here_acc));
    I.scan = 0;
    for (i = 0; i < 8; i++) scan_crowds();
    count_problems();
}

/* ====================================================================== */
/* navigation                                                               */
static void loc_screen(int i, int *x, int *y)
{
    *x = fp_mx(locs[i].mx);
    *y = fp_my(locs[i].my);
}

static int move_dir(int from, int dx, int dy)
{
    int i, best = -1, best_s = 1 << 30, fx, fy;
    loc_screen(from, &fx, &fy);
    for (i = 0; i < NLOCS; i++) {
        int x, y, ax, ay, along, side, s;
        if (i == from) continue;
        loc_screen(i, &x, &y);
        ax = x - fx;
        ay = y - fy;
        along = dx ? ax * dx : ay * dy;
        side = dx ? (ay < 0 ? -ay : ay) : (ax < 0 ? -ax : ax);
        if (along <= 0 || side > along * 2 + 8) continue;
        s = along + side * 2;
        if (s < best_s) { best_s = s; best = i; }
    }
    return best < 0 ? from : best;
}

static void open_menu(const Loc *L)
{
    hold_drop();
    I.mloc = L;
    I.menu_open = 1;
    I.glines = 0;
    I.menu_t = 0;
    I.esel = 0;
    I.etop = 0;
    full_scan();
    build_menu(L);
    audio_sfx(SFX_DOOR);
}

/* ====================================================================== */
/* scene                                                                    */
static void island_enter(int arg)
{
    int keep = I.sel;
    memset(&I, 0, sizeof(I));
    isp = NULL;
    isl_ready();
    I.sel = (keep > 0 && keep < NLOCS) ? keep : loc_index_of(LOC_TOWN_HALL);
    fp_island_geometry();
    full_scan();
    fp_money_flash_reset();
    I.song = fp_island_song();
    audio_music(I.song);
    if (arg == FP_ISLAND_ARG_WELCOME) {
        char nm[24];
        fp_island_title(nm, sizeof(nm));
        if (town_count(-1) == 0) {
            doomo_snprintf(fp_tmp, sizeof(fp_tmp), "Welcome to %s! It's very quiet... nobody lives here yet.", nm);
            ui_say(-1, fp_tmp);
            if (family_creation_unlocked()) {
                ui_say(-1, DOOMO_RES_SLOTS ? "Let's create your very first citizen! You can make up to 250 on each side."
                                           : "Let's create your very first citizen! You can make up to 500 on each side.");
                I.wait = FP_WAIT_CREATOR;
                I.wait_arg = 1;
            } else {
                ui_say(-1, family_creation_hint());
                ui_say(-1, "START opens the menu. Save this island, then choose Story from the title. A populated island lets neighbours meet while you explore.");
            }
        } else {
            doomo_snprintf(fp_tmp, sizeof(fp_tmp), "Welcome to %s! %d citizens live here. Visit them, feed them, love them!",
                           nm, town_count(-1));
            ui_say(-1, fp_tmp);
            /* one dialogue press fewer: the controls hint is a toast, not a second box. CL1: a hint toast, so it
             * goes when the hub does (it used to scroll on over the shop, the apartments and the title).
             * CL4: or the island's first-time tip card, which has the whole button map */
            if (!tips_enabled() || tip_seen(TIP_ISLAND))
                ui_toast_kind(STR_ICON_A " Visit a place  START Menu", UI_TOAST_HINT);
        }
        fp_fx_burst(fp_sw() / 2, fp_sh() / 3, FX_CONFETTI, 30);
    }
}

static void after_wait(void)
{
    int w = I.wait, first = I.wait_arg;
    hold_drop();
    I.wait = FP_WAIT_NONE;
    I.wait_arg = 0;
    full_scan();
    if (I.menu_open) build_menu(I.mloc);
    if (w == FP_WAIT_CREATOR) {
        int id = first ? -1 : creator_last_result();
        if (first) {
            if (!family_creation_unlocked()) { ui_say(-1, family_creation_hint()); return; }
            /* the welcome dialogue is over: off to the creator */
            I.wait = FP_WAIT_CREATOR;
            scene_push(&SCENE_CREATOR, -1);
            return;
        }
        if (id >= 0 && id < DOOMO_MAX_RESIDENTS) {
            doomo_snprintf(fp_tmp, sizeof(fp_tmp), STR_ICON_HEART " %s moved in!", TOWN_RES(id)->name);
            ui_toast(fp_tmp);
            fp_fx_burst(fp_sw() / 2, fp_sh() / 2, FX_CONFETTI, 24);
            audio_sfx(SFX_HAPPY);
            if (fp_is_freeplay()) fp_achieve(UL_FP_FIRST_CITIZEN);
            fp_check_island_achievements();
            if (town_count(-1) == 1)
                ui_say(-1, "Your first citizen! Visit them in their home, or make some friends for them.");
        }
    }
}

static void menu_update(void)
{
    int vis = fp_big() ? 11 : 7;
    I.menu_t++;
    /* (perf) the pop-in is over and a full frame was shown: keep it as the backdrop (docs/ISLAND_SPEED.md I6) */
    if (!I.hold && I.hold_full && plat_hold_frame(2)) I.hold = 2;
    /* CL4: the Town Hall card; the tick it shows, nothing of this tick's press reaches the menu */
    if (I.mloc && I.mloc->kind == LOC_TOWN_HALL && I.menu_t > 8 && tip_once(TIP_TOWN_HALL)) return;
    if (btn_repeat(BTN_UP)) { I.esel = (I.esel + I.nent - 1) % I.nent; audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { I.esel = (I.esel + 1) % I.nent; audio_sfx(SFX_CURSOR); }
    if (I.esel < I.etop) I.etop = I.esel;
    if (I.esel >= I.etop + vis) I.etop = I.esel - vis + 1;
    if (btn_pressed(BTN_A)) { run_entry(&isl()->ent[I.esel]); return; }
    if (btn_pressed(BTN_START) && I.mloc == &menu_loc && fp_is_freeplay()) {
        if (fp_quick_save_needs_confirmation())
            ui_confirm("Overwrite the save in this slot?", cb_quick_save);
        else quick_save();
        return;
    }
    if (btn_pressed(BTN_B)) { I.menu_open = 0; audio_sfx(SFX_CANCEL); return; }
    /* Act on the row the player saw before refreshing the live guest list. */
    if ((I.menu_t & 31) == 0) { int s = I.esel; build_menu(I.mloc); I.esel = DOOMO_MIN(s, I.nent - 1); }
}

/* Make sure the scratch is ours and an open menu has its entries. */
static void isl_ready(void)
{
    isl();
    if (I.menu_dirty) {
        I.menu_dirty = 0;
        if (I.menu_open && I.mloc) {
            int s = I.esel;
            build_menu(I.mloc);
            I.esel = DOOMO_MIN(s, I.nent - 1);
        }
    }
}

/* LS-QA: B on the hub opens the next citizen with a problem (round robin); 0 if nobody has one,
 * and B then opens the START menu as before. */
static int open_next_problem(void)
{
    static uint16_t last = 0xFFFF;
    int i, n = sim_problem_count(), best = -1, first = -1;
    for (i = 0; i < n; i++) {
        const DoomoProblem *p = sim_problem(i);
        if (!p || p->resident >= DOOMO_MAX_RESIDENTS) continue;
        if (first < 0 || p->resident < first) first = p->resident;
        if (p->resident > (int)last && (best < 0 || p->resident < best)) best = p->resident;
    }
    if (best < 0) best = first;
    if (best < 0) return 0;
    last = (uint16_t)best;
    I.idle = 0;
    audio_sfx(SFX_SELECT);
    fp_open_resident(best);
    return 1;
}

/* Controls are identical on every console: L/R switches district,
 * A walks into the corresponding landmark, B/START returns to the hub. */
static void atlas_update(void)
{
    int side = I.atlas_side;
    if (I.atlas_homes) {
        /* Direct-access 1000-house directory: fifty lots per window, two
         * sides of the boulevard, ten windows per district. No resident
         * sprites loaded until A opens a particular existing apartment
         * scene. Empty future lot addresses stay visible even on GBA. */
        int old = I.atlas_lot, ch = I.atlas_chunk;
        if (btn_pressed(BTN_START)) {
            I.atlas = I.atlas_homes = 0; I.dirty = 1; I.hub_full = 0;
            audio_sfx(SFX_CANCEL); return;
        }
        if (btn_pressed(BTN_SELECT | BTN_B)) {
            I.atlas_homes = 0; audio_sfx(SFX_CANCEL); return;
        }
        if (btn_pressed(BTN_L)) ch = (ch + STREET_CHUNKS_MAX - 1) % STREET_CHUNKS_MAX;
        if (btn_pressed(BTN_R)) ch = (ch + 1) % STREET_CHUNKS_MAX;
        if (btn_repeat(BTN_LEFT)) I.atlas_lot = (uint8_t)((old + 49) % 50);
        if (btn_repeat(BTN_RIGHT)) I.atlas_lot = (uint8_t)((old + 1) % 50);
        if (btn_repeat(BTN_UP)) I.atlas_lot = (uint8_t)((I.atlas_lot + 40) % 50);
        if (btn_repeat(BTN_DOWN)) I.atlas_lot = (uint8_t)((I.atlas_lot + 10) % 50);
        if (ch != I.atlas_chunk || old != I.atlas_lot) {
            I.atlas_chunk = (uint8_t)ch; audio_sfx(SFX_CURSOR);
        }
        if (btn_pressed(BTN_A)) {
            int id = street_slot(side, I.atlas_chunk, I.atlas_lot);
            if (id >= 0) {
                audio_sfx(SFX_SELECT);
                scene_push(&SCENE_APARTMENTS, id + 2);
            }
        }
        return;
    }
    if (btn_pressed(BTN_SELECT)) {
        I.atlas_homes = 1; I.atlas_chunk = 0; I.atlas_lot = 0;
        audio_sfx(SFX_SELECT); return;
    }
    if (btn_pressed(BTN_B | BTN_START)) {
        I.atlas = 0;
        I.dirty = 1;
        I.hub_full = 0;
        audio_sfx(SFX_CANCEL);
        return;
    }
    if (btn_pressed(BTN_LEFT | BTN_RIGHT | BTN_L | BTN_R)) {
        side ^= 1;
        atlas_load(side);
        audio_sfx(SFX_CURSOR);
        return;
    }
    if (btn_pressed(BTN_A)) {
        audio_sfx(SFX_SELECT);
        I.return_music = 1;
        scene_push(&SCENE_STORY, side ? STORY_ARG_VISIT_HELL_HOMES :
                                          STORY_ARG_VISIT_HILL_HOMES);
    }
}

static void island_update(void)
{
    int old = I.sel;
    isl_ready();
    I.live = 1;
    fp_live();
    if (I.return_music) {
        /* Story visit switches to outdoor music; returning by scene_pop
         * retains the original hub instead of calling island_enter().
         * Restore the right track once, not through per-frame polls. */
        I.return_music = 0;
        audio_music(I.song);
    }
    if (I.atlas) { atlas_update(); return; }
    if (I.wait) { after_wait(); if (I.wait) return; }
    scan_crowds();
    if ((fp_t() & 15) == 0) count_problems();
    if ((fp_t() % 300) == 7) {
        fp_check_island_achievements();
        if (fp_is_freeplay() && town_hour() < 4) fp_achieve(UL_FP_NIGHT_OWL);
    }
    if (fp_island_song() != I.song) { I.song = fp_island_song(); audio_music(I.song); }
    /* (perf, docs/ISLAND_SPEED.md I7) a clean full hub frame was shown: hold it, see island_draw */
    if (!I.menu_open && !I.hold && I.hub_full && plat_hold_frame(2)) { I.hold = 3; I.hub_full = 0; }
    if (btn_down(0xFFFFFFFFu)) I.dirty = 1;
    if (fp_money_flash()) I.dirty = 1;          /* CL1 (1.6f): the purse flashes on a money change; no kept frame */
    if (I.menu_open) { menu_update(); return; }
    if (fp_is_freeplay() && tip_once(TIP_ISLAND)) return;        /* CL4: the button map, once (the press waits) */
    I.idle++;
    if (I.idle == RENT_AUTO_IDLE && fp_rent_day() != doomo_town.day + 1) collect_rent_now();   /* LS-QA */
    if (btn_repeat(BTN_LEFT)) I.sel = move_dir(I.sel, -1, 0);
    if (btn_repeat(BTN_RIGHT)) I.sel = move_dir(I.sel, 1, 0);
    if (btn_repeat(BTN_UP)) I.sel = move_dir(I.sel, 0, -1);
    if (btn_repeat(BTN_DOWN)) I.sel = move_dir(I.sel, 0, 1);
    if (I.sel != old) { audio_sfx(SFX_CURSOR); I.idle = 0; }
    if (btn_pressed(BTN_A)) {
        const Loc *L = &locs[I.sel];
        I.idle = 0;
        if (L->kind == LOC_PET) { audio_sfx(SFX_SELECT); open_pet(); return; }
        if (L->kind == LOC_ROSTER) { audio_sfx(SFX_SELECT); scene_push(&SCENE_ROSTER, 0); return; }
        open_menu(L);
        return;
    }
    if (btn_pressed(BTN_B) && open_next_problem()) return;     /* LS-QA: B = the next problem */
    if (btn_pressed(BTN_START | BTN_B)) { open_menu(&menu_loc); return; }
    if (btn_pressed(BTN_R)) { audio_sfx(SFX_SELECT); scene_push(&SCENE_ROSTER, 0); return; }
    if (btn_pressed(BTN_L)) { audio_sfx(SFX_SELECT); scene_push(&SCENE_NEWS, 0); return; }
    if (btn_pressed(BTN_SELECT)) { audio_sfx(SFX_SELECT); scene_push(&SCENE_FAMILY, 0); return; }
    if (fp_is_freeplay() && !btn_down(0xFFFFFFFFu) && ending_pending() != ENDING_NONE &&
        scene_top() == &SCENE_ISLAND && !tip_active()) {
        hold_drop();
        scene_push(&SCENE_ENDING_CARD, ending_take_pending());
    }
}

/* ====================================================================== */
/* drawing                                                                  */
static void draw_round_button(int cx, int cy, int icon, const char *label, int sel, int alert)
{
    const UiStyle *st = ui_style(WIN_CREAM);
    int t = fp_t(), b = sel ? (ui_wave(t, 20, 2) > 0) * 2 : 0;
    char g[2] = { (char)icon, 0 };
    if (alert) b += (t / 4) % 4 == 0;
    ui_fill_circle(cx + 1, cy + 2, 10, PAL_RAMP(RAMP_SKY, 3));
    ui_fill_circle(cx, cy - b, 10, sel ? st->accent : st->outline);
    ui_fill_circle(cx, cy - b, 9, sel ? ui_lighter(st->accent) : st->fill_hi);
    ui_fill_circle(cx - 3, cy - 4 - b, 3, PAL_WHITE);
    ui_text_big(cx - 6, cy - 8 - b, g, 2, sel ? PAL_WHITE : st->accent, st->outline);
    if (fp_big()) {
        int w = ui_text_width(label);
        ui_text_outline(cx - w / 2, cy + 10, label, PAL_WHITE, st->outline);
    } else {
        /* (CL5, C9 1.6d) 240x160 has no room under the button (the news bar): the label sits beside it, always,
         * on the side that faces the map (the left button's on its right, the right button's on its left) */
        int w = ui_text_width(label);
        ui_text_outline(cx < fp_sw() / 2 ? cx + 12 : cx - 12 - w, cy - 4 - b, label, PAL_WHITE, st->outline);
    }
    if (alert) {
        ui_fill_circle(cx + 8, cy - 8 - b, 4, PAL_UI_RED_D);
        ui_fill_circle(cx + 8, cy - 8 - b, 3, PAL_UI_RED);
        plat_text(cx + 6, cy - 12 - b, "!", PAL_WHITE);
    }
}

static void draw_plate(int i)
{
    const Loc *L = &locs[i];
    const UiStyle *st = ui_style(WIN_CUTE);
    int x, y, w, px, py, t = fp_t(), sw = fp_sw();
    char buf[48];
    loc_screen(i, &x, &y);
    if (L->kind == LOC_ARENA && arena_locked())
        doomo_snprintf(buf, sizeof(buf), "%s " STR_ICON_X, L->name);
    else if (L->kind == LOC_TOWN_HALL && fp_island_pop() == 0)
        doomo_snprintf(buf, sizeof(buf), "%s: make citizens!", L->name);
    else if (L->kind == LOC_PET)
        doomo_snprintf(buf, sizeof(buf), "%s", pet_exists() ? doomo_town.pet.name : "Adopt a pet!");
    else if (L->kind == LOC_ROSTER)
        doomo_snprintf(buf, sizeof(buf), "%s (R)", L->name);     /* (CL5) R opens them from anywhere on the map */
    else
        doomo_snprintf(buf, sizeof(buf), "%s", L->name);
    w = ui_text_width(buf) + 14;
    px = DOOMO_CLAMP(x - w / 2, 2, sw - w - 2);
    py = y - (L->kind >= LOC_COUNT ? 30 : 38);
    if (py < 18) py = y + 4;
    fp_shadow(px, py, w, 12);
    fp_pill(px, py, w, 12, st->title_bg, st->outline, ui_lighter(st->title_bg));
    ui_text_shadow(px + 7, py + 2, buf, st->title, st->outline);
    ui_cursor(px - 9, py + 2);
    ui_sparkle(px + w - 2, py, (t / 3) & 15, PAL_WHITE);
}

static void draw_bubbles(const FpLocDraw *ld)
{
    int i, t = fp_t();
    for (i = 0; i < NLOCS; i++) {
        int n = I.prob[i], x = ld[i].x, y = ld[i].y;
        char num[6];
        if (!n || ld[i].kind >= LOC_COUNT) continue;
        fp_bubble(x + 6, y - 20, n > 1 ? ICON_CLOUD : ICON_HEART,
                  locs[i].kind == LOC_CHURCH ? PAL_UI_RED : PP(PAINT_ROSE, 1), t + i * 9);
        doomo_snprintf(num, sizeof(num), "%d", n);
        if (n > 1) ui_text_outline(x + 17, y - 30 + ui_wave(t + i * 9, 40, 1), num, PAL_WHITE, PAL_UI_RED_D);
    }
}

/* the help line under the list: what the row does, or for a locked row why it is locked (in red) */
static const char *entry_help(const Entry *e)
{
    if (!e->enabled && e->code == E_ACTIVITY) return fp_activity_reason(e->act);
    if (!e->enabled && (e->code == E_ARENA || e->code == E_VISIT_HELL)) {
        const DoomoUnlock *u = unlock_find(UL_CAT_MODE, 0, e->code == E_ARENA ? MODE_ARENA : MODE_HELLVILE_VISITS);
        if (u && u->how) return u->how;
    }
    return e->desc ? e->desc : "";
}

static void menu_rect(int *x, int *y, int *w, int *h)
{
    int sw = fp_sw(), big = fp_big();
    *w = DOOMO_MIN(sw - 12, 300);
    *h = big ? 190 : 136;            /* (CL5) 240x160: 8 px taller (was 128 at y 18), room for a two-line greeting */
    *x = (sw - *w) / 2;
    *y = big ? 26 : 16;
}

/* (CL5, C9 / C13) the menu window's inner layout, shared by the drawing and the text-fit check: the list's left
 * edge and width, the first row's y, the host greeting's line count and the help pill's text width. */
typedef struct { int x, y, w, h, lx, lw, ly, glines, gw, dw; } MenuGeom;

static const char *greet_text(const Loc *L, char *g, int cap)
{
    doomo_snprintf(g, cap, "%s: %s", L->host, L->greet ? L->greet : "Hi!");
    return g;
}

static void menu_geom(const Loc *L, MenuGeom *m)
{
    menu_rect(&m->x, &m->y, &m->w, &m->h);
    m->lx = m->x + 8;
    m->lw = m->w - 16;
    m->glines = 0;
    m->gw = m->w - 22;
    m->ly = m->y + 12;
    if (L->host) {
        char g[96];
        m->lx = m->x + FIGURE_W + 12;
        m->lw = m->w - FIGURE_W - 18;
        /* the greeting wraps (it used to scroll by, its first words often missed): two lines at most; measured
         * once a menu (wrap_core was 3.7% of the GBA town hall menu when it ran every tick) */
        if (L == I.mloc && I.menu_open && I.glines) m->glines = I.glines;
        else {
            m->glines = DOOMO_CLAMP(ui_text_wrap(0, 0, m->gw, greet_text(L, g, sizeof(g)), 0, 0), 1, 2);
            if (L == I.mloc && I.menu_open) I.glines = (uint8_t)m->glines;
        }
        m->ly = m->y + (m->glines > 1 ? 32 : 25);
    }
    m->dw = m->lw - 8;
}

/* the widest label a row can show: the selection pill ends at lx + lw, a locked row keeps 12 px for its padlock */
static int label_box(const MenuGeom *m, int enabled)
{
    return m->lw - (enabled ? 26 : 36);
}

/* held = 1: the platform's held frame already has the dimmed island and the window's shadow, so only the
 * window and the title pill are repainted (every UI shade is cut to the window, as in the overworld's pause) */
static void draw_menu(int held)
{
    const Loc *L = I.mloc;
    int sw = fp_sw(), sh = fp_sh(), big = fp_big(), w, h, x, y;
    int has_host = L->host != NULL, lx, lw, vis = big ? 11 : 7, i, t = fp_t();
    int style = (L->kind == LOC_PITS || L->kind == LOC_BLACK_MARKET || L->kind == LOC_SQUARE ||
                 L->kind == LOC_ARENA || L->kind == LOC_LAKE || L->kind == LOC_GRAVEYARD) ? WIN_DARK : WIN_CUTE;
    const UiStyle *st = ui_style(style);
    MenuGeom m;
    menu_geom(L, &m);
    x = m.x; y = m.y; w = m.w; h = m.h;
    if (held) {
        ui_shade_clip(x, y, w, h);
    } else if (I.menu_t >= 0 && ui_pop_scale(I.menu_t) == 256) {
        /* (perf) the fully popped window is opaque 4 px in from its rim and is drawn over the dimmed screen, so
         * shading under it is wasted (vid_shade_words was 10% of this scene): dim the four bands around it,
         * same pixels as before (the same inside the occluder island_draw uses) */
        int ix = x + 4, iy = y + 4, iw = w - 8, ih = h - 8;
        if (iy > 0) plat_shade_rect(0, 0, sw, iy, 11);
        if (sh - (iy + ih) > 0) plat_shade_rect(0, iy + ih, sw, sh - (iy + ih), 11);
        if (ix > 0) plat_shade_rect(0, iy, ix, ih, 11);
        if (sw - (ix + iw) > 0) plat_shade_rect(ix + iw, iy, sw - (ix + iw), ih, 11);
    } else {
        plat_shade_rect(0, 0, sw, sh, 11);
    }
    if (!ui_window_pop(x, y, w, h, style, I.menu_t)) { if (held) ui_shade_clip_off(); return; }
    /* title */
    ui_title(x + w / 2, y - 7, L->name, style);
    lx = m.lx;
    lw = m.lw;
    if (has_host) {
        int rid = roster_find(L->host), fx = x + 6, fy = y + h - FIGURE_H - 6;
        if (rid >= 0) {
            const DoomoLook *look = fp_host_look(rid);
            ui_fill_ellipse(fx + FIGURE_W / 2, y + h - 9, 20, 3, st->fill_lo);
            /* G-T1: a continuously changing blink/breath/wag phase
             * invalidated the one-image portrait cache before its
             * sliced GBA render had finished. Hold the host's figure in
             * one expressive pose while this menu is visible. The host
             * still bobs and switches TALK -> HAPPY, but a steady menu
             * no longer churns portrait jobs every few ticks. The hold
             * is scoped to this draw so dialogue/creator animations are
             * unaffected on every port. No additional image memory. */
            portrait_hold(1);
            fp_figure(fx, fy + (ui_wave(t, 60, 1) > 0), look, RES_ALIVE,
                      I.menu_t < 40 ? EXPR_TALK : EXPR_HAPPY);
            portrait_hold(0);
        }
        /* the host's greeting, wrapped on up to two lines (CL5: it scrolled by as a marquee) */
        {
            char g[96];
            int gy = m.glines > 1 ? y + 6 : y + 8;
            fp_pill(x + 6, gy, w - 12, 3 + m.glines * 9, st->fill_hi, st->outline, PAL_WHITE);
            ui_text_wrap(x + 11, gy + 2, m.gw, greet_text(L, g, sizeof(g)), st->text_dim, 1);
        }
    }
    {
        int ly = m.ly;
        for (i = 0; i < vis && I.etop + i < I.nent; i++) {
            const Entry *e = &isl()->ent[I.etop + i];
            int ry = ly + i * 11, sel = I.etop + i == I.esel, box = label_box(&m, e->enabled);
            uint8_t tc = e->enabled ? st->text : st->text_dim;
            if (sel) {
                fp_pill(lx + 8, ry - 1, lw - 8, 11, st->accent_d, ui_darker(st->accent_d), ui_lighter(st->accent_d));
                ui_cursor(lx - 1, ry + 1);
            }
            fp_icon(lx + 11, ry + 1, e->icon, e->enabled ? st->accent : st->text_dim);
            if (e->key) {
                /* (CL5) the map's shortcut for this row, right-aligned in the row */
                int kw = ui_text_width(e->key);
                ui_text(lx + lw - 6 - kw, ry + 1, e->key, sel ? st->text : st->text_dim);
                box -= kw + 6;
            }
            fp_marquee(lx + 20, ry + 1, box, e->label, tc, sel ? t : 0);
            if (!e->enabled) {
                int kx = lx + lw - 9;
                plat_rect(kx + 1, ry + 1, 3, 1, st->text_dim);
                plat_rect(kx, ry + 2, 1, 2, st->text_dim);
                plat_rect(kx + 4, ry + 2, 1, 2, st->text_dim);
                plat_rect(kx - 1, ry + 4, 7, 4, st->text_dim);
            }
        }
        if (I.nent > vis)
            ui_scroll_arrows(lx + lw - 3, ly - 5, ly + vis * 11 - 2, I.etop > 0, I.etop + vis < I.nent);
    }
    /* the selected entry's description (or why it's locked, in red) */
    {
        const Entry *e = &isl()->ent[I.esel];
        uint8_t c = e->enabled ? st->text_dim : PAL_UI_RED;
        const char *d = entry_help(e);
        /* (CL5) 20 px tall: two lines sit inside the rim (at 18 the second line's descenders touched it) */
        fp_pill(lx, y + h - 24, lw, 20, st->fill_lo, st->outline, st->fill);
        /* one line: centred in the pill; the line count is found without a second pass over the text */
        ui_text_wrap(lx + 4, y + h - 22 + (ui_text_width(d) > m.dw ? 0 : 4), m.dw, d, c, 1);
    }
    if (held) ui_shade_clip_off();
}

static void hub_locs(FpLocDraw *ld)
{
    int i;
    for (i = 0; i < NLOCS; i++) {
        loc_screen(i, &ld[i].x, &ld[i].y);
        ld[i].kind = locs[i].kind;
        ld[i].locked = (uint8_t)(locs[i].kind == LOC_ARENA && arena_locked());
    }
}

/* everything drawn over the map, in the order of a full frame (the last slice of a built refresh draws just this) */
static void hub_over_map(FpLocDraw *ld, int style)
{
    int i, sw = fp_sw(), sh = fp_sh();
    fp_island_occluder(0, 0, 0, 0);
    draw_bubbles(ld);
    /* the corner buttons */
    for (i = 0; i < NLOCS; i++) {
        if (locs[i].kind == LOC_PET)
            draw_round_button(ld[i].x, ld[i].y - 10, ICON_EGG, "Pet", i == I.sel && !I.menu_open,
                              pet_exists() && pet_calling());
        else if (locs[i].kind == LOC_ROSTER) {
            const char *rk = btn_name(BTN_R);
            draw_round_button(ld[i].x, ld[i].y - 10, ICON_SMILE, "Folks", i == I.sel && !I.menu_open, 0);
            /* C3: R opens the citizens from anywhere on the hub: its key on the button */
            if (rk && !I.menu_open) ui_text_outline(ld[i].x - 12 - ui_text_width(rk), ld[i].y - 22, rk, PAL_WHITE, ui_style(WIN_CREAM)->outline);
        }
    }
    /* an arrow that nags toward Town Hall on an empty island */
    if (!I.menu_open && locs[I.sel].kind != LOC_TOWN_HALL && fp_island_pop() == 0) {
        int k = loc_index_of(LOC_TOWN_HALL), b = ui_wave(fp_t(), 24, 2);
        plat_text(ld[k].x - 3, ld[k].y - 42 + b, STR_ICON_ARROW_D, PAL_UI_RED);
    }
    if (!I.menu_open) draw_plate(I.sel);
    fp_hud(style);
    {
        char nm[24];
        if (fp_island_name()[0] && fp_big()) {
            fp_island_title(nm, sizeof(nm));
            ui_text_outline(sw / 2 - ui_text_width(nm) / 2, 18, nm, PAL_WHITE, PAL_RAMP(RAMP_SKY, 2));
        }
    }
    if (!I.menu_open) {
        /* Single primary-action trail. News already carries its L badge on
         * the ticker and Folks its R badge by the citizen icon, so repeating
         * both in the bottom bar used width and draw calls without helping
         * navigation. Keep their button shortcuts unchanged on every port. */
        static const UiPrompt hub_bar[] = {
            { BTN_A, 0, "Go" }, { BTN_START, 1, "Menu" }, { BTN_SELECT, 2, "Family" }
        };
        ui_prompts_at(hub_bar, (int)DOOMO_COUNTOF(hub_bar), style, sh - 27, sw - 2 * (fp_big() ? 50 : 34) - 12);
        fp_ticker(sh - 13, style);
    }
    if (I.menu_open) draw_menu(0);
    fp_fx_draw();
}

/* a full hub frame was just drawn (in one go, or its last slice): what the next updates and draws may keep of it */
static void hub_frame_done(void)
{
    /* a full frame with the menu fully popped, drawn on this tick and clean of overlays: the next update holds it */
    if (I.menu_open && I.menu_t >= 12 && ui_pop_scale(I.menu_t) == 256 && !plat_draw_skipped() &&
        !ui_toast_pending() && !ui_dialog_active() && !fp_fx_any() && !tip_active() && !fp_money_flash())
        I.hold_full = 1;
    if (!I.menu_open && !plat_draw_skipped()) {
        int by, bh;
        I.full_t = doomo_frame_count();
        I.hub_toast = (int16_t)(tip_active() ? 0 : ui_toast_steady());   /* (CL4) under a card no toast is drawn */
        I.hub_tip = (int16_t)tip_steady();
        /* (I11) the toast's band (at the hub's lane, set by island_draw) as drawn so far: clean, as the toast and a
         * tip card are drawn after the scene (game.c) */
        ui_toast_band(&by, &bh);
        I.strip = (uint8_t)plat_strip(PLAT_STRIP_SAVE, by, bh);
        /* a toast that moves is drawn on this frame after the scene (its last slide-out tick included): it is on the
         * kept picture, both pages once held, until the band is put back on each */
        I.strip_dirty = (uint8_t)(I.strip && toast_shown() && !I.hub_toast ? 2 : 0);
        I.hub_full = (uint8_t)(!hub_hold_off && !I.dirty && (!toast_shown() || I.hub_toast || I.strip) &&
                               (!tip_active() || I.hub_tip) && !ui_dialog_active() && !fp_fx_any() &&
                               !fp_money_flash());
        I.dirty = 0;
    }
}

static int hub_built;                    /* hub refreshes built over several ticks so far (test hook) */

/* (I10) slice 0..HUB_SLICES - 2 of a refresh built over several ticks: the map in phases, into the hidden page */
static void hub_slice(FpLocDraw *ld, int slice)
{
    if (slice == 0) {
        fp_island_clear_outside(PAL_RAMP(RAMP_SKY, 5));
        fp_island_draw_map_part(ld, NLOCS, I.sel, 0, HUB_CUT0);
    } else if (slice == 1) {
        fp_island_draw_map_part(ld, NLOCS, I.sel, HUB_CUT0, HUB_CUT1);
    } else {
        fp_island_draw_map_part(ld, NLOCS, I.sel, HUB_CUT1, FP_MAP_PHASES);
    }
}
int fp_island_hub_built(void) { return hub_built; }

/* Small, literal physical map of the 3D city. Every pixel's source
 * cell is the SAME cell the renderer and collision read. Horizontal
 * identical-colour spans are merged so 64x64 never means 4096 draw calls.
 * No map image, no extra framebuffer, no resident geometry cache. */
static int atlas_tile_color(const DoomoCell *c, int side)
{
    if (c->tag >= STORY_TAG_DOOR && c->tag < STORY_TAG_DOOR + PLACE_COUNT)
        return PAL_UI_GOLD;
    if (c->wall) return side ? PAL_RAMP(RAMP_BONE, 5) : PAL_RAMP(RAMP_PASTEL_PINK, 5);
    if (c->flags & CELL_LAVA) return PAL_RAMP(RAMP_LAVA, 6);
    if (c->flags & CELL_WATER) return PAL_RAMP(RAMP_SKY, 6);
    if (c->floor_tex == TEX_PATH || c->floor_tex == TEX_TILE_FLOOR ||
        c->floor_tex == TEX_COBBLE || c->floor_tex == TEX_HELL_ROCK ||
        c->floor_tex == TEX_METAL_FLOOR)
        return side ? PAL_RAMP(RAMP_STEEL, 4) : PAL_RAMP(RAMP_STONE, 5);
    return side ? PAL_RAMP(RAMP_VAPE, 3) : PAL_RAMP(RAMP_GRASS, 5);
}

/* Streamed-house design preview and an immediately useful 1000-address
 * index. 10 chunks per side, 50 lots per chunk, rendered on demand as
 * simple facade symbols; this NEVER spawns 1000 actors/house instances.
 * GBA has 250 LIVE residents per side, but addresses 0..499 still exist
 * and remain selectable (empty houses explain when capacity is full). */
static void atlas_draw_homes(void)
{
    int side = I.atlas_side, ch = I.atlas_chunk, lot = I.atlas_lot;
    int sw = fp_sw(), sh = fp_sh(), step = fp_big() ? 19 : 15;
    int sx = (sw - (10 * step + 8)) / 2, sy = fp_big() ? 66 : 43;
    int x, y, id = street_slot(side, ch, lot), count;
    char buf[80];
    ui_backdrop(WIN_CUTE, fp_t());
    ui_title(sw / 2, 3, side ? "Hellvile Home Row" : "Hillvile Home Row", WIN_CUTE);
    doomo_snprintf(buf, sizeof(buf), "Street %d/10  %d numbered lots", ch + 1,
                   STREET_LOTS_PER_CHUNK);
    ui_text_center(sw / 2, fp_big() ? 36 : 22, buf, PAL_WHITE);
    /* Road strip down the center. Ten house slots per numbered block,
     * five on either side, so block and room always agree with
     * the existing apartment facade and creator address. */
    plat_rect(sx + 5 * step - 2, sy - 3, 8, 5 * step + 6,
              side ? PAL_RAMP(RAMP_STEEL, 5) : PAL_RAMP(RAMP_STONE, 5));
    for (y = 0; y < 5; y++) for (x = 0; x < 10; x++) {
        int n = y * 10 + (x < 5 ? x * 2 : (x - 5) * 2 + 1);
        int addr = street_slot(side, ch, n);
        int occupied = addr >= 0 && TOWN_RES(addr)->status != RES_EMPTY;
        int selected = n == lot, px = sx + x * step + (x >= 5 ? 8 : 0);
        int py = sy + y * step, size = fp_big() ? 14 : 10;
        int col = occupied ? (side ? PAL_RAMP(RAMP_LAVA, 5) : PAL_RAMP(RAMP_MINT, 6)) :
                             (side ? PAL_RAMP(RAMP_VAPE, 3) : PAL_RAMP(RAMP_STONE, 4));
        plat_rect(px - (selected ? 1 : 0), py - (selected ? 1 : 0),
                  size + (selected ? 2 : 0), size + (selected ? 2 : 0),
                  selected ? PAL_UI_GOLD : PAL_BLACK);
        plat_rect(px + 1, py + 1, size - 2, size - 2, col);
        if (occupied) plat_rect(px + size / 2 - 1, py + size / 2, 2, 2, PAL_WHITE);
    }
    count = town_count_district(side, -1);
    doomo_snprintf(buf, sizeof(buf), "Home %d  B%d/R%d  %s",
                   id, street_block(id), street_room(id),
                   TOWN_RES(id)->status == RES_EMPTY ? "Empty" : "Lived-in");
    ui_text_center(sw / 2, sh - (fp_big() ? 38 : 28), buf, PAL_WHITE);
    doomo_snprintf(buf, sizeof(buf), "Residents %d/%d  |  500 lots", count,
                   DOOMO_LIVE_PER_DISTRICT);
    ui_text_center(sw / 2, sh - (fp_big() ? 26 : 18), buf, PAL_UI_GOLD);
    ui_text_center(sw / 2, sh - 9, "Pad Move  L/R Street  A Open  B Map", PAL_WHITE);
}

static void atlas_draw(void)
{
    int side = I.atlas_side, w, h, x0, y0, sc, x, y;
    const int wanted = side ? MAPID_HELLVILE : MAPID_HAHALAND;
    const DoomoMap *m;
    if (I.atlas_homes) { atlas_draw_homes(); return; }
    if (map_current_id() != wanted) map_load(wanted);  /* only on return from other scenes */
    m = &doomo_map;
    w = m->w; h = m->h;
    sc = fp_big() ? 3 : 2;
    x0 = (fp_sw() - w * sc) / 2;
    y0 = (fp_sh() - h * sc) / 2;
    ui_backdrop(WIN_CUTE, fp_t());
    ui_title(fp_sw() / 2, 2, side ? "Hellvile: real streets" : "Hillvile: real streets", WIN_CUTE);
    for (y = 0; y < h; y++) {
        const DoomoCell *line = &m->cells[y * w];
        for (x = 0; x < w;) {
            int col = atlas_tile_color(&line[x], side);
            int n = 1;
            while (x + n < w && atlas_tile_color(&line[x + n], side) == col) n++;
            plat_rect(x0 + x * sc, y0 + y * sc, n * sc, sc, (uint8_t)col);
            x += n;
        }
    }
    /* Door and walking-entry are the exact same map coordinates as the
     * physical district portal (authored door 41,7 / 19,8). */
    x = side ? 19 : 41; y = side ? 8 : 7;
    plat_rect(x0 + x * sc - 2, y0 + y * sc - 2, sc + 4, sc + 4, PAL_BLACK);
    plat_rect(x0 + x * sc - 1, y0 + y * sc - 1, sc + 2, sc + 2, PAL_UI_GOLD);
    ui_text_center(fp_sw() / 2, fp_sh() - 13,
                   "L/R District  A Walk  SEL Homes  B Back", PAL_WHITE);
}

static void island_draw(void)
{
    FpLocDraw ld[FP_LOC_MAX];
    int sh = fp_sh(), style = WIN_CUTE, slice = -1;
    isl_ready();
    if (I.atlas) { atlas_draw(); I.live = 0; return; }
    /* CL1 (clarity C1): with the map showing, toasts slide in under the HUD row (the day, the clock and the purse:
     * "Rent collected" must not hide the money it changes); over a place's menu they keep the top row. The lane
     * is the same on every hub frame, so a kept frame's toast is where this frame's would be. */
    if (!I.menu_open) ui_toast_lane(fp_big() && fp_island_name()[0] ? 29 : 17);
    /* (perf) a held menu backdrop: nothing but the window moves, so the island is not drawn at all. Anything
     * else on screen (a toast, a dialogue or modal on top, a particle, the menu closing) or a platform that
     * lost the hold gives it up and the frame is drawn in full, as before. */
    /* (perf, I7) the hub holds its last clean full frame for HUB_HOLD ticks: the map, plate and HUD cannot change
     * without a press, a toast, a dialogue, a particle or the clock, so only the news strip (which refills its own
     * bar) is repainted. The hub's animation therefore steps every HUB_HOLD ticks. */
    if (I.hold == 3) {
        int tm = hub_toast_mode();
        if (!I.menu_open && I.live && !I.dirty && tm && hub_tip_same() && !ui_dialog_active() && !fp_fx_any() &&
            plat_hold_frame(4)) {
            int age = (int)(doomo_frame_count() - I.full_t);
            int still = tm == 1 || hub_toast_still();
            int held = 0;
            if (!I.bs && (age < HUB_HOLD - HUB_SLICES + 1 || !still)) held = 1; /* not time to build yet (I11: or the toast moves) */
            else if (plat_draw_skipped()) { I.live = 0; return; }              /* a catch-up tick: the build waits for a drawn one */
            else if (I.bs || plat_build_frame(PLAT_BUILD_START)) slice = I.bs;  /* I10 */
            else if (age < HUB_HOLD) held = 1;                                 /* this platform cannot build */
            if (held && (tm == 1 || hub_band_back())) {
                I.live = 0;
                hub_held++;
                if (tm == 1 && I.hub_toast) ui_toast_hold();   /* it is on the kept page: only its timer runs */
                if (I.hub_tip) tip_hold();             /* (CL4) and so is the tip card */
                fp_ticker(sh - 13, style);
                return;
            }
            if (held) slice = -1;                      /* the band is gone: draw in full */
        }
        if (slice < 0) hold_drop();
    }
    if (I.hold && slice < 0) {
        if (I.menu_open && I.live && !ui_toast_pending() && !ui_dialog_active() && !fp_fx_any() && !tip_active() &&
            !fp_money_flash() && plat_hold_frame(4)) {
            I.live = 0;
            draw_menu(1);
            return;
        }
        hold_drop();
    }
    I.live = 0;
    hub_locs(ld);
    if (slice >= 0) {
        int last = slice == HUB_SLICES - 1;
        if (!last && !hub_toast_still()) {
            /* (I11) the toast started to move (its slide-out, a new line): the shown page cannot follow it, so the
             * rest of the refresh is drawn now and this tick flips, the toast on the new picture */
            for (; slice < HUB_SLICES - 1; slice++) hub_slice(ld, slice);
            last = 1;
        }
        /* the toast holds still on the shown page (I8, I11: a build only starts under a still toast); the new
         * picture gets it on the last slice */
        if (toast_shown() && !last) ui_toast_hold();
        if (I.hub_tip && !last) tip_hold();           /* (CL4) the same for a steady tip card */
        if (!last) {
            /* the shown page's news strip keeps moving: drawn first, before the beam gets down to it */
            plat_build_frame(PLAT_BUILD_SHOWN);
            fp_ticker(sh - 13, style);
            plat_build_frame(PLAT_BUILD_HIDDEN);
            hub_slice(ld, slice);
            I.bs = (uint8_t)(slice + 1);
            return;
        }
        /* the last slice: end the build (this tick flips), the rest of the picture goes on top */
        hold_drop();
        hub_built++;
        hub_over_map(ld, style);
        hub_frame_done();
        return;
    }
    fp_island_clear_outside(PAL_RAMP(RAMP_SKY, 5));
    /* (perf) a fully popped menu window hides most of the map: skip what
     * lies under its opaque inside (4 px in from the rounded rim) */
    if (I.menu_open && I.menu_t >= 0 && ui_pop_scale(I.menu_t) == 256) {
        int mx, my, mw, mh;
        menu_rect(&mx, &my, &mw, &mh);
        fp_island_occluder(mx + 4, my + 4, mw - 8, mh - 8);
    }
    fp_island_draw_map(ld, NLOCS, I.menu_open ? -1 : I.sel);
    hub_over_map(ld, style);
    hub_frame_done();
}

/* (CL4, PS1 RAM) The scene's name is a named array, not a literal: the resident scene struct would
 * otherwise pull this file's whole string section (the menus' rows and lines, 1.7 KB) into resident RAM on the PS1
 * (ovl_plan.py; lib_help.c does the same). */
static const char island_scene_name[] = "ISLAND";
const DoomoScene SCENE_ISLAND = { island_scene_name, island_enter, NULL, island_update, island_draw, 0 };

/* ---- test hooks ------------------------------------------------------------ */
int fp_island_select_kind(int kind) { I.sel = loc_index_of(kind); return I.sel; }
int fp_island_menu_open(void) { return I.menu_open; }
int fp_island_menu_count(void) { return I.nent; }
const char *fp_island_menu_label(int i) { return (i >= 0 && i < I.nent) ? isl()->ent[i].label : ""; }
int fp_island_menu_select(const char *label)
{
    int i;
    for (i = 0; i < I.nent; i++) if (strcmp(isl()->ent[i].label, label) == 0) { I.esel = i; return 1; }
    return 0;
}

/* (CL5, clarity C13) text fit of the open menu at the current screen size: every row's label inside its box (the
 * padlock and the shortcut key keep their room), every help line (or lock reason) in the pill's two lines, the host
 * greeting in two lines. Returns how many things do not fit; the first is described in why. */
int fp_island_menu_overflow(char *why, int cap)
{
    MenuGeom m;
    int i, bad = 0;
    char g[96];
    if (why && cap) why[0] = 0;
    if (!I.menu_open || !I.mloc) return 0;
    menu_geom(I.mloc, &m);
#define BAD(...) do { int l_ = why ? (int)strlen(why) : 0; bad++; \
        if (why && l_ < cap - 8) { \
            if (l_) { doomo_snprintf(why + l_, cap - l_, " | "); l_ += 3; } \
            doomo_snprintf(why + l_, cap - l_, __VA_ARGS__); } } while (0)
    if (I.mloc->host && ui_text_wrap(0, 0, m.gw, greet_text(I.mloc, g, sizeof(g)), 0, 0) > 2)
        BAD("%s: the greeting needs %d lines", I.mloc->name, ui_text_wrap(0, 0, m.gw, g, 0, 0));
    for (i = 0; i < I.nent; i++) {
        const Entry *e = &isl()->ent[i];
        int box = label_box(&m, e->enabled) - (e->key ? ui_text_width(e->key) + 6 : 0);
        if (ui_text_width(e->label) > box)
            BAD("%s: \"%s\" is %d px, its box %d", I.mloc->name, e->label, ui_text_width(e->label), box);
        if (ui_text_wrap(0, 0, m.dw, entry_help(e), 0, 0) > 2)
            BAD("%s: help of \"%s\" needs %d lines: %s", I.mloc->name, e->label,
                ui_text_wrap(0, 0, m.dw, entry_help(e), 0, 0), entry_help(e));
    }
#undef BAD
    return bad;
}
/* Native regression hook only: caller can request an exact point-in-time
 * full crowd snapshot. No runtime code or RAM cost on the handhelds,
 * PS1, or Dreamcast. */
#if !defined(DOOMO_PLATFORM_GBA) && !defined(DOOMO_PLATFORM_PS1) && !defined(DOOMO_PLATFORM_DC)
int fp_island_crowd_snapshot(int act)
{
    if (act < 0 || act >= ACT_COUNT) return -1;
    full_scan();
    return I.here[act];
}
#endif
int fp_island_menu_enabled(int i) { return (i >= 0 && i < I.nent) ? isl()->ent[i].enabled : 0; }
const char *fp_island_menu_help(int i) { return (i >= 0 && i < I.nent) ? entry_help(&isl()->ent[i]) : ""; }
const char *fp_island_menu_key(int i) { return (i >= 0 && i < I.nent && isl()->ent[i].key) ? isl()->ent[i].key : ""; }
