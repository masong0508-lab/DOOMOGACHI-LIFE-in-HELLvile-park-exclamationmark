/* story_recap.c - what just happened, and why you do what you do (owner:
 * story; docs/design/story/STORY_SPINE_PLAN.md step SP3). Three helps against
 * "out of nowhere":
 *
 *  - "Last time": right after a load, one narrator line (story_recap_loaded);
 *  - the episode card: when a new episode starts, its number and name rise in
 *    the region ribbon's slot, once the plot has stopped talking
 *    (story_card_tick; overworld_fx.c draws it);
 *  - "Why:" under the goal in the quest log (story_why).
 *
 * "Last time" and "Why" say the same sentence: every main goal has one WHY_*
 * string in its episode's pack, in the past tense, true whichever way you
 * played. It has to fit the dialogue box after "Last time: " and two lines of
 * the quest log (test_story_recap.c measures both, and fails on a goal that
 * has none). The episodes' names are C strings: the story group's own, so they
 * cost the PS1 no resident byte and no disc read.
 */
#include "overworld_int.h"
#include "doomo/lang.h"
#include "doomo/playas.h"
#include "story_ch12.h"
#include "story_ch34.h"

/* ---- the episodes ---------------------------------------------------------- */
static const char *const names[BEAT_EP4_7 - BEAT_EP1_1 + 1] = {
    "Population: 500", "The Key in the Muffin", "Hatch Day", "Three Neighbours", "Housewarming", "The Giggling Fog",
    "Grand Opening", "Grape", "Things Move When You're Not Looking", "Steamy Isn't Home", "The Power of Cuddles",
    "Don't Make It Weird", "The Cellar",
    "The Sky Ripped", "Board Up the Windows", "Four Nests", "Under the Fountain", "Hattie's Last Laugh", "The Climb",
    "The Leftover Breath",
    "The Gate", "Shift Swap", "Mother Nox's Three Favours", "Wisp's Room", "Find the Boreagotchi", "The Summit",
    "Hellvile Park"
};

/* The episode you are in: BEAT_EP1_1 .. BEAT_EP4_7, BEAT_INT3 or BEAT_E1; -1
 * without a story. A flashback or a dream belongs to the episode it is in. */
int story_episode(void)
{
    int b = story_beat(), e;
    if (story_chapter() == STORY_CH_NONE) return -1;
    if (b == BEAT_C2_WEIRD && story_step() >= 3) return BEAT_EP2_3;      /* the night at home */
    e = ch34_beat(b) ? ch34_episode() : story_beat_episode(b);
    switch (e) {
    case BEAT_F3: return BEAT_EP3_4;
    case BEAT_F2: return BEAT_EP3_7;
    case BEAT_D2: return BEAT_EP4_4;
    case BEAT_F4: return BEAT_EP4_6;
    case BEAT_E2: return BEAT_E1;
    default: return e;
    }
}

/* Its name, in English (the text layer translates it); "" for none. */
const char *story_episode_title(int ep)
{
    if (ep >= BEAT_EP1_1 && ep <= BEAT_EP4_7) return names[ep - BEAT_EP1_1];
    return ep == BEAT_INT3 ? "The Empty Room" : ep == BEAT_E1 ? "Happily Ever After (Mostly)" : "";
}

/* "Chapter 1 - Episode 2" (or "Episode 2"), "Interlude", "Epilogue" */
void story_episode_heading(int ep, int with_chapter, char *buf, int cap)
{
    static const uint8_t first[4] = { BEAT_EP1_1, BEAT_EP2_1, BEAT_EP3_1, BEAT_EP4_1 };
    int c = 3, n;
    buf[0] = 0;
    if (ep < BEAT_EP1_1 || ep > BEAT_EP4_7) {
        if (ep == BEAT_INT3 || ep == BEAT_E1)
            doomo_snprintf(buf, cap, "%s", lang_tr(ep == BEAT_INT3 ? "Interlude" : "Epilogue"));
        return;
    }
    while (ep < first[c]) c--;
    n = ep - first[c] + 1;
    if (with_chapter) doomo_snprintf(buf, cap, lang_tr("Chapter %d - Episode %d"), c + 1, n);
    else doomo_snprintf(buf, cap, lang_tr("Episode %d"), n);
}

/* ---- why -------------------------------------------------------------------- */
/* `from`: this reason counts from that step of the beat on (one goal can come
 * back for another reason); of the rows that fit, the last one counts. */
typedef struct { uint16_t goal, why; uint8_t from; } GoalWhy;
static const GoalWhy whys[] = {
    { TXT_OBJ_C1_MAYOR, TXT_WHY_C1_MAYOR, 0 },
    { TXT_OBJ_C1_KEY, TXT_WHY_C1_KEY, 0 },
    { TXT_OBJ_C1_HOME, TXT_WHY_C1_HOME, 0 },
    { TXT_OBJ_C1_HATCH, TXT_WHY_C1_HATCH, 0 },
    { TXT_OBJ_C1_PIP, TXT_WHY_C1_PIP, 0 },
    { TXT_OBJ_C1_BUNNY, TXT_WHY_C1_BUNNY, 0 },
    { TXT_OBJ_C1_BUNNY_RETURN, TXT_WHY_C1_RETURN, 0 },
    { TXT_OBJ_C1_FRIENDS, TXT_WHY_C1_FRIENDS, 0 },
    { TXT_OBJ_C1_FRIENDS_DONE, TXT_WHY_C1_CUPCAKE, 0 },
    { TXT_OBJ_C1_CUPCAKE_LULLA, TXT_WHY_C1_LULLA, 0 },
    { TXT_OBJ_C1_PARTY, TXT_WHY_C1_PARTY, 0 },
    { TXT_OBJ_C1_HOME_NIGHT, TXT_WHY_C1_QUIET, 0 },          /* the party is over ... */
    { TXT_OBJ_C1_WALL, TXT_WHY_C1_WALL, 0 },
    { TXT_OBJ_C1_HOME_NIGHT, TXT_WHY_C1_BED, 2 },            /* ... and after the fog */
    { TXT_OBJ_C2_VAPOR, TXT_WHY_C2_VAPOR, 0 },
    { TXT_OBJ_C2_BLOOM, TXT_WHY_C2_BLOOM, 0 },
    { TXT_OBJ_C2_CLUES, TXT_WHY_C2_CLUES, 0 },
    { TXT_OBJ_C2_REPORT, TXT_WHY_C2_REPORT, 0 },
    { TXT_OBJ_C2_NIGHT, TXT_WHY_C2_NIGHT, 0 },
    { TXT_OBJ_C2_NIGHT2, TXT_WHY_C2_NIGHT2, 0 },
    { TXT_OBJ_C2_NIGHT3, TXT_WHY_C2_NIGHT3, 0 },
    { TXT_OBJ_C2_SCREAM, TXT_WHY_C2_SCREAM, 0 },
    { TXT_OBJ_C2_FUZZ, TXT_WHY_C2_FUZZ, 0 },
    { TXT_OBJ_C2_EXORCISE, TXT_WHY_C2_EXORCISE, 0 },
    { TXT_OBJ_C2_EXORCISE, TXT_WHY_C2_STEAMY, 1 },           /* Sprinklepop's rite failed */
    { TXT_OBJ_C2_RIVET, TXT_WHY_C2_RIVET, 0 },
    { TXT_OBJ_C2_REST, TXT_WHY_C2_REST, 0 },
    { TXT_OBJ_C2_CELLAR, TXT_WHY_C2_CELLAR, 0 },
    { TXT_O31_WAKE, TXT_WHY_31_WAKE, 0 },
    { TXT_O31_RUN, TXT_WHY_31_RUN, 0 },
    { TXT_O31_CHURCH, TXT_WHY_31_CHURCH, 0 },
    { TXT_O31_RIVET, TXT_WHY_31_RIVET, 0 },
    { TXT_O32_BOARD, TXT_WHY_32_BOARD, 0 },
    { TXT_O33_NESTS, TXT_WHY_33_NESTS, 0 },
    { TXT_O33_HEART, TXT_WHY_33_HEART, 0 },
    { TXT_O33_RIVET, TXT_WHY_33_RIVET, 0 },
    { TXT_O34_FOUNTAIN, TXT_WHY_34_FOUNTAIN, 0 },
    { TXT_O35_RITES, TXT_WHY_35_RITES, 0 },
    { TXT_O36_SPIRE, TXT_WHY_36_SPIRE, 0 },
    { TXT_O37_PARTY, TXT_WHY_37_PARTY, 0 },
    { TXT_O37_TRAIL, TXT_WHY_37_TRAIL, 0 },
    { TXT_OI3_HOME, TXT_WHY_I3_HOME, 0 },
    { TXT_OI3_KNOCK, TXT_WHY_I3_KNOCK, 0 },
    { TXT_O41_GATE, TXT_WHY_41_GATE, 0 },
    { TXT_O41_TALLY, TXT_WHY_41_TALLY, 0 },
    { TXT_O42_SWAP, TXT_WHY_42_SWAP, 0 },
    { TXT_O43_NOX, TXT_WHY_43_NOX, 0 },
    { TXT_O43_FAVOURS, TXT_WHY_43_FAVOURS, 0 },
    { TXT_O43_FLOWERS, TXT_WHY_43_FLOWERS, 0 },
    { TXT_O43_BACK, TXT_WHY_43_BACK, 0 },
    { TXT_O44_PITS, TXT_WHY_44_PITS, 0 },
    { TXT_O44_SLEEP, TXT_WHY_44_SLEEP, 0 },
    { TXT_O45_GATE, TXT_WHY_45_GATE, 0 },
    { TXT_O45_BOTTOM, TXT_WHY_45_BOTTOM, 0 },
    { TXT_OF4_FETCH, TXT_WHY_F4_FETCH, 0 },
    { TXT_O46_SUMMIT, TXT_WHY_46_SUMMIT, 0 },
    { TXT_O47_STALLS, TXT_WHY_47_STALLS, 0 },
    { TXT_O47_STAGE, TXT_WHY_47_STAGE, 0 },
    { TXT_OE2_SUITCASE, TXT_WHY_E2_SUITCASE, 0 }
};

unsigned story_why_of(unsigned goal, int step)
{
    unsigned why = TXT_NONE;
    int i;
    for (i = 0; i < DOOMO_COUNTOF(whys); i++)
        if (whys[i].goal == goal && step >= whys[i].from) why = whys[i].why;
    return why;
}

/* The text id of the main goal on screen; TXT_NONE while an escort, a delivery
 * or a side quest has the goal line, and without a story. */
unsigned story_goal(void)
{
    int b = story_beat(), n0;
    if (story_chapter() == STORY_CH_NONE || story_verbs_objective()) return TXT_NONE;
    return ch12_beat(b) ? ch12_goal(&n0) : ch34_beat(b) ? ch34_goal(&n0) : TXT_NONE;
}

/* The reason of the goal on screen into buf ("" if it has none). It never
 * reads a disc: story_why_load() does, where a short wait does no harm. */
const char *story_why(char *buf, int cap)
{
    char raw[80];
    unsigned why = story_why_of(story_goal(), story_step());
    buf[0] = 0;
    if (why != TXT_NONE && txt_get((uint16_t)why, raw, (int)sizeof(raw)) > 0) story_fmt(buf, cap, raw);
    return buf;
}

void story_why_load(void)
{
    unsigned why = story_why_of(story_goal(), story_step());
    /* a running script keeps its own pack (the PS1 holds one episode at a time) */
    if (why != TXT_NONE && !txt_pack_is_live(TXT_PACK(why)) && !vm_running()) txt_pack_load(TXT_PACK(why));
}

/* ---- when ------------------------------------------------------------------- */
static uint8_t carded = 0xFF;          /* the episode whose card was shown last (it outlives the scene) */

void story_card_reset(void) { carded = 0xFF; }
void story_card_mark(void) { carded = (uint8_t)story_episode(); }
void story_card_heading(char *buf, int cap) { story_episode_heading(carded, 1, buf, cap); }

/* SCENE_STORY's update: a new episode has started and nobody is talking any
 * more, so its name may rise. */
void story_card_tick(void)
{
    int e = story_episode();
    if (e < 0 || e == carded || ow.fade || !playas_is_hero() || story_talking()) return;
    carded = (uint8_t)e;
    ow_card(story_episode_title(e), 0);
}

/* A saved story was just loaded and its map is up: where we are, what
 * happened, what now (the card, the line, the goal in the HUD). A plot moment
 * that starts by itself waits for the line. Nothing once the story is over.
 * The line comes when the picture has faded in: until then the GBA draws the
 * whole world again under a box, on every frame. */
void story_recap_loaded(void)
{
    char why[96];
    story_card_mark();
    if (story_chapter() == STORY_CH_DONE || !playas_is_hero()) return;
    story_why_load();
    if (!story_why(why, (int)sizeof(why))[0]) return;
    ow_card(story_episode_title(carded), 1);
    story_objective_refresh();                 /* the goal's pill is up from the first picture */
}

int story_recap_waits(void) { return OW_CARD_STILL(); }

/* SCENE_STORY's update while that card is up: 1 = the world waits */
int story_recap_tick(void)
{
    char why[96], line[128];
    if (ow.card == OW_CARD_HELD) {             /* the box is closed: the card, read by now, sinks away */
        ow.card = OW_CARD_EPISODE;
        ow.banner_t = OW_CARD_SINK;
        return 0;
    }
    if (ow.fade) return 1;
    ow.card = OW_CARD_HELD;
    doomo_snprintf(line, sizeof(line), "{d}%s %s", lang_tr("Last time:"),    /* {d}: up at once, one press closes it */
                   story_why(why, (int)sizeof(why)));
    ui_say(-1, line);
    return 1;
}
