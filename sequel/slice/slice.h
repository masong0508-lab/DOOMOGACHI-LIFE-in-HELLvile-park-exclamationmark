#ifndef HOOF_SLICE_MODEL_H
#define HOOF_SLICE_MODEL_H

#include "../prototype/world.h"
#include "score.h"
#include "profile.h"
#include "relief.h"
#include "town.h"

#define HOOF_SLICE_PEOPLE 2u
#define HOOF_SLICE_WIRE 512u
#define HOOF_SLICE_W 24u
#define HOOF_SLICE_H 18u
#define HOOF_SLICE_CELL 64
#define HOOF_WARDROBE_CLASSIC 16u
#define HOOF_WARDROBE_COUNT 64u

typedef enum { HOOF_ACT_KIT, HOOF_ACT_EDGE, HOOF_ACT_SOIL,
    HOOF_ACT_COLLECT, HOOF_ACT_DELIVER, HOOF_ACT_COMPARE, HOOF_ACT_SEAL,
    HOOF_ACT_REPORT, HOOF_ACT_SWITCH, HOOF_ACT_REST, HOOF_ACT_WATCH,
    HOOF_ACT_SUPPER, HOOF_ACT_CARE, HOOF_ACT_SHOP, HOOF_ACT_WORK_PRACTICE,
    HOOF_ACT_SHIFT, HOOF_ACT_LEARN, HOOF_ACT_PERSONAL_CARE, HOOF_ACT_OUTING,
    HOOF_ACT_BULK_SHOP, HOOF_ACT_SOUP, HOOF_ACT_TWO_SOUPS, HOOF_ACT_STOCK,
    HOOF_ACT_CATALOG, HOOF_ACT_MAP, HOOF_ACT_LEAD } HoofSliceAction;
typedef enum { HOOF_PLACE_HOME, HOOF_PLACE_EDGE, HOOF_PLACE_SOIL,
    HOOF_PLACE_SAMPLE, HOOF_PLACE_LAB, HOOF_PLACE_NONE, HOOF_PLACE_MARKET,
    HOOF_PLACES } HoofSlicePlace;

/* Two fixed pegs photographed on either side of a household day. */
typedef enum { HOOF_PLATES_CLOSED, HOOF_PLATES_OPEN, HOOF_PLATES_MATCHED,
    HOOF_ROUTE_CHALK, HOOF_ROUTE_MAP } HoofPlateStage;
typedef enum { HOOF_CASE_NONE, HOOF_CASE_BORROW, HOOF_CASE_WEST, HOOF_CASE_EAST,
    HOOF_CASE_WAIT, HOOF_CASE_WEST_AGAIN, HOOF_CASE_EAST_AGAIN,
    HOOF_CASE_COMPARE, HOOF_CASE_POST, HOOF_CASE_READ } HoofCaseStep;
typedef struct {
    uint32_t baseline_day;
    uint8_t stage, photographer[4], analyst, poster; /* one-based resident bylines */
} HoofPlates;

typedef enum { HOOF_CALL_IDLE, HOOF_CALL_REQUESTED, HOOF_CALL_SCORED, HOOF_CALL_EN_ROUTE,
    HOOF_CALL_ANSWERED, HOOF_BELL_WAITING, HOOF_BELL_CLEAR } HoofCallStage;
typedef struct {
    uint8_t stage, phrase, root, caller, escort;
} HoofNightCall;

/* The Quiet Beat starts only after the carts have passed at the bend.
 * The resident who proposed the new use of the shed keeps the byline. */
enum { HOOF_QUIET_OFFER, HOOF_QUIET_TRACE, HOOF_QUIET_VOTE, HOOF_QUIET_MARKET,
       HOOF_QUIET_LAB, HOOF_QUIET_KITCHEN, HOOF_QUIET_LISTEN };
enum { HOOF_QUIET_BEATS = 8, HOOF_QUIET_PAY = 4 };
typedef struct { uint8_t stage, proposer; } HoofQuiet;

typedef struct {
    HoofWorld world;
    HoofResident people[HOOF_SLICE_PEOPLE];
    uint16_t x, y;
    /* First eight action enum values index the eight durable completion bits. */
    uint8_t flags;
    /* site is HOOF_PLACE_SAMPLE once collected. Absent IDs use HOOF_NONE. */
    uint32_t site, collector, custodian, analyst;
    /* Kit, rubbing and soil card in action order. Zero denotes an unsigned
     * entry, including evidence inherited from the original save format. */
    uint8_t field_signatures[3];
    /* One-based observer of the moving track after the fill order was held. */
    uint8_t watch_signature;
    /* Both residents saw the motion independently. The first byline stays. */
    uint8_t watch_confirmed;
    HoofScore score;
    HoofRelief relief;
    HoofPlates plates;
    HoofNightCall call;
    HoofQuiet quiet;
    /* Town districts walked into (bit = district, town.h). The park's bit
     * is implied. Saved under HFXT (slice.c). */
    uint16_t seen;
    /* The household's landform (town.h hoof_town_set_seed); 0 for every
     * save made before it existed: the authored ground. Saved under HFXU. */
    uint32_t terrain_seed;
    /* Per resident: hat in bits 0..1, dye in 2..3, style in 4..5. */
    uint8_t wardrobe[HOOF_SLICE_PEOPLE];
    HoofProfile profile[HOOF_SLICE_PEOPLE];
} HoofSlice;

/* Each resident can sign once. A corroboration never replaces the first byline. */
static inline int hoof_slice_watch_signed_by(const HoofSlice *s, uint32_t actor)
{
    return s && actor < HOOF_SLICE_PEOPLE && s->watch_signature &&
           (s->watch_confirmed || s->watch_signature == actor + 1u);
}

void hoof_slice_new(HoofSlice *s);
int hoof_slice_valid(const HoofSlice *s);
int hoof_slice_move(HoofSlice *s, int dx, int dy);
int hoof_slice_act(HoofSlice *s, HoofSliceAction action, uint32_t event);
/* A stable daily encounter after the relief order is filed. Only a
 * successfully completed home day applies its two portions; asking or
 * loading never applies it. Existing food/day fields save the result. */
int hoof_slice_kitchen_return(const HoofSlice *s);
/* The outer districts' desks (town.h) offer up to three of the household
 * plans each; HOOF_ACT_SWITCH past the last one. */
enum { HOOF_DESK_ACTIONS = 3, HOOF_HELP_PAY = 6 };
HoofSliceAction hoof_desk_action(int desk, unsigned choice);
/* Work, not a meal or a trip: what a help-wanted card pays for. */
int hoof_desk_works(HoofSliceAction action);
/* Today's help-wanted card: the outer desk that adds HOOF_HELP_PAY funds to
 * a day's work there. HOOF_DESK_NONE before the relief order is filed. It
 * follows from the day and the residents, so nothing new is saved. */
int hoof_slice_help(const HoofSlice *s);
const char *hoof_slice_help_bearing(const HoofSlice *s);
/* The post-survey relief order is separate from the seven research jobs. */
int hoof_slice_relief_here(const HoofSlice *s);
int hoof_slice_relief_act(HoofSlice *s, uint32_t event);
const char *hoof_slice_relief_bearing(const HoofSlice *s);
/* The suggested station follows the nearest outstanding exposure. */
HoofCaseStep hoof_case_step(const HoofSlice *s);
int hoof_case_here(const HoofSlice *s, HoofCaseStep step);
const char *hoof_case_bearing(const HoofSlice *s, HoofCaseStep step);
int hoof_case_act(HoofSlice *s, HoofCaseStep step, unsigned choice, uint32_t event);
int hoof_call_request(HoofSlice *s);
int hoof_call_performance(HoofSlice *s, unsigned voices);
int hoof_call_answer(HoofSlice *s, const uint8_t beats[HOOF_BEATS]);
int hoof_call_deliver(HoofSlice *s);
/* Time spent watching belongs to the current visit, never the save record. */
enum { HOOF_BEND_TICKS = 90 };
int hoof_bell_ring(HoofSlice *s, unsigned rings, unsigned watched);
const char *hoof_call_bearing(const HoofSlice *s);
HoofSlicePlace hoof_quiet_place(const HoofSlice *s);
const char *hoof_quiet_bearing(const HoofSlice *s);
/* Bit 0 is a wheel impact. Bit 1 is a tug on the survey cord. */
unsigned hoof_quiet_trace(const HoofSlice *s, unsigned beat);
int hoof_quiet_act(HoofSlice *s, unsigned stage, unsigned answer, uint32_t serial);
/* For the kit, rim rubbing, soil card and specimen, HOOF_NONE denotes
 * unknown credit. The completion flags determine whether the item exists. */
uint32_t hoof_slice_credit(const HoofSlice *s, HoofSliceAction action);
/* Bits for direct prerequisites still missing from a research activity. */
uint8_t hoof_slice_missing(const HoofSlice *s, HoofSliceAction action);
HoofSlicePlace hoof_slice_near(const HoofSlice *s);
/* Eight-point compass bearing to a research activity, or HERE in station range. */
const char *hoof_slice_bearing(const HoofSlice *s, HoofSliceAction action);
char hoof_slice_tile(unsigned x, unsigned y);
/* Shared world coordinates for interaction sites and the field camera. */
int hoof_slice_anchor(HoofSlicePlace place, int *x, int *y);
int hoof_slice_ground(int x, int y);
int hoof_slice_corner_ground(int c, int r);

/* Exact size, non-overlapping buffers. Encoding does not advance live generation.
 * Decoding commits only after verifying the complete envelope and its joins. */
int hoof_slice_encode(const HoofSlice *s, uint32_t generation, uint8_t *out, size_t size);
int hoof_slice_decode(HoofSlice *s, const uint8_t *in, size_t size);
/* The bank journal protects an intact checkpoint written with an unknown
 * format, even if the other bank has a supported generation. */
typedef enum { HOOF_RECORD_DAMAGED, HOOF_RECORD_VALID, HOOF_RECORD_UNKNOWN } HoofRecordStatus;
HoofRecordStatus hoof_slice_read_record(HoofSlice *s, const uint8_t *in, size_t size);

#endif
