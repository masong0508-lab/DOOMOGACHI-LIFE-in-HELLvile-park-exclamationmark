#include "slice.h"
#include "../prototype/world_actions.h"
#include <stddef.h>
#include <string.h>

enum { KIT_STOCK = 14, WORK = 20, STATION_REACH = 40 };
static const char district[HOOF_SLICE_H][HOOF_SLICE_W + 1u] = {
    "########################",
    "#...................~~~#",
    "#~~~~...............~~~#",
    "#~~~~..................#",
    "#~~............,,,,,,..#",
    "#~~....###.....,E,O,,..#",
    "#......###.....,=S,,,..#",
    "#..............,=,=,,..#",
    "#.....::::::::::=.=....#",
    "#.....:..##.....=.=....#",
    "#.....:..##.....=.=....#",
    "#.###.:...M.....=.=###.#",
    "#.###.:.........=.=###.#",
    "#==H===============L====",
    "#............=.........#",
    "#......~~~~..=.........#",
    "#......~~~~..=.........#",
    "#############=##########"
};
static const uint16_t places[HOOF_PLACES][2] = {
    {224, 864}, {1056, 352}, {1184, 352}, {1120, 416}, {1248, 864}, {0,0}, {640,736}
};

#include "town.inc"
#include "town_life.inc"

/* The town map: void (no chunk built) is a wall for walking. */
char hoof_slice_tile(unsigned x, unsigned y)
{
    if (x >= HOOF_TOWN_W || y >= HOOF_TOWN_H) return '#';
    char t = hoof_town_tile((int)x, (int)y);
    return t == ' ' ? '#' : t;
}

int hoof_slice_anchor(HoofSlicePlace place, int *x, int *y)
{
    if ((unsigned)place >= HOOF_PLACES || place == HOOF_PLACE_NONE || !x || !y) return 0;
    *x = places[place][0];
    *y = places[place][1];
    return 1;
}

/* The footprint lies 32 units below the road. A two-cell, one-in-four
 * grade joins the level observation floor to each of the four approaches. */
static int authored_ground(int x, int y);
int hoof_slice_ground(int x, int y)
{
    return authored_ground(x, y) + hoof_town_relief(x, y);
}

/* hoof_slice_ground at the corner of cell (c, r), for views that fill a
 * window of corners. */
int hoof_slice_corner_ground(int c, int r)
{
    return authored_ground(c * HOOF_SLICE_CELL, r * HOOF_SLICE_CELL) + hoof_town_corner_relief(c, r);
}

static int authored_ground(int x, int y)
{
    const int west = 14 * HOOF_SLICE_CELL, east = 22 * HOOF_SLICE_CELL;
    const int north = 3 * HOOF_SLICE_CELL, south = 10 * HOOF_SLICE_CELL;
    int inset;
    if (x <= west || x >= east || y <= north || y >= south) return 0;
    inset = x - west;
    if (east - x < inset) inset = east - x;
    if (y - north < inset) inset = y - north;
    if (south - y < inset) inset = south - y;
    if (inset > 2 * HOOF_SLICE_CELL) inset = 2 * HOOF_SLICE_CELL;
    return -(inset / 4);
}

static int walkable(int x, int y)
{
    char t;
    if (x < 0 || y < 0) return 0;
    t = hoof_slice_tile((unsigned)x / HOOF_SLICE_CELL, (unsigned)y / HOOF_SLICE_CELL);
    return t != '#' && t != '~' && t != 'B' && t != 'T';
}

static int distance(int x, int y, HoofSlicePlace place)
{
    int dx = x - places[place][0], dy = y - places[place][1];
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

HoofSlicePlace hoof_slice_near(const HoofSlice *s)
{
    HoofSlicePlace p;
    if (s) for (p = HOOF_PLACE_HOME; p < HOOF_PLACES; ++p)
        if (p != HOOF_PLACE_NONE && distance(s->x, s->y, p) <= STATION_REACH) return p;
    return HOOF_PLACE_NONE;
}

void hoof_slice_new(HoofSlice *s)
{
    unsigned i;
    if (!s) return;
    memset(s, 0, sizeof *s);
    hoof_score_new(&s->score);
    s->world.household_id = 1;
    s->world.home.count = HOOF_SLICE_PEOPLE;
    s->world.home.funds = 60;
    s->world.home.food = 6;
    s->world.home.materials = 20;
    for (i = 0; i < HOOF_SLICE_PEOPLE; ++i) {
        HoofResident *r = &s->people[i];
        HoofHomeMember *m = &s->world.home.members[i];
        (void)hoof_roster_add(s->people, &s->world.count, HOOF_SLICE_PEOPLE, i,
                              1709u + i, 0, 32 + i, s->world.household_id,
                              HOOF_NONE, HOOF_NONE, 1);
        m->id = i;
        m->peer = HOOF_NONE;
        m->flags = HOOF_HOME_PRESENT | HOOF_HOME_ADULT | HOOF_HOME_JOB;
        m->hunger = m->energy = m->social = m->health = 85;
        r->hunger = r->energy = r->social = r->health = 85;
        m->wage_skill = (uint8_t)(20 + 10 * i);
    }
    (void)hoof_campaign_new(&s->world.campaign, 0, &s->people[0].learned);
    s->x = places[HOOF_PLACE_HOME][0];
    s->y = places[HOOF_PLACE_HOME][1];
    s->collector = s->custodian = s->site = s->analyst = HOOF_NONE;
}

/* Both observations are independent. Collection waits for both, then the
 * institution keeps one ordered archive. Each bit stands for one transaction. */
#define BIT(action) (1u << (action))
static const uint8_t prerequisites[] = {
    0, BIT(HOOF_ACT_KIT), BIT(HOOF_ACT_KIT),
    BIT(HOOF_ACT_EDGE) | BIT(HOOF_ACT_SOIL), BIT(HOOF_ACT_COLLECT),
    BIT(HOOF_ACT_DELIVER), BIT(HOOF_ACT_COMPARE), BIT(HOOF_ACT_SEAL)
};
static const HoofSlicePlace work_at[] = {
    HOOF_PLACE_HOME, HOOF_PLACE_EDGE, HOOF_PLACE_SOIL, HOOF_PLACE_SAMPLE,
    HOOF_PLACE_LAB, HOOF_PLACE_LAB, HOOF_PLACE_LAB, HOOF_PLACE_LAB
};

uint8_t hoof_slice_missing(const HoofSlice *s, HoofSliceAction action)
{
    if (!s || (unsigned)action > HOOF_ACT_REPORT) return 0;
    return (uint8_t)(prerequisites[action] & ~s->flags);
}

uint32_t hoof_slice_credit(const HoofSlice *s, HoofSliceAction action)
{
    if (!s || (unsigned)action > HOOF_ACT_COLLECT || !(s->flags & BIT(action))) return HOOF_NONE;
    if (action == HOOF_ACT_COLLECT) return s->collector;
    return s->field_signatures[action] ? (uint32_t)s->field_signatures[action] - 1u : HOOF_NONE;
}

static const char *bearing_to(const HoofSlice *s, int x, int y)
{
    static const char *const compass[3][3] = {
        {"NW", "N", "NE"}, {"W", "HERE", "E"}, {"SW", "S", "SE"}
    };
    int dx = x - s->x, dy = y - s->y;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax + ay <= STATION_REACH) return "HERE";
    /* The cardinal sectors extend 22.5 degrees either side of an axis.
     * 53/128 approximates tan(22.5 degrees) without floating point. */
    if (ay * 128 < ax * 53) dy = 0;
    if (ax * 128 < ay * 53) dx = 0;
    return compass[1 + (dy > 0) - (dy < 0)][1 + (dx > 0) - (dx < 0)];
}

const char *hoof_slice_bearing(const HoofSlice *s, HoofSliceAction action)
{
    if (!s || ((unsigned)action > HOOF_ACT_REPORT && action != HOOF_ACT_WATCH)) return "";
    HoofSlicePlace p = action == HOOF_ACT_WATCH ? HOOF_PLACE_SAMPLE : work_at[action];
    return bearing_to(s, places[p][0], places[p][1]);
}

static unsigned relief_station(const HoofSlice *s)
{
    HoofSlicePlace p = hoof_slice_near(s);
    if (p == HOOF_PLACE_HOME) return HOOF_RELIEF_HOME;
    if (p == HOOF_PLACE_LAB) return HOOF_RELIEF_LAB;
    /* The Parks Office keeps the order: the delivery receipt may be filed
     * there as well as at Park Lab. */
    if (s->relief.stage == HOOF_RELIEF_DELIVERED && hoof_town_desk(s->x, s->y) == HOOF_DESK_PARKS)
        return HOOF_RELIEF_LAB;
    /* Match the existing bandstand interaction rectangle. */
    int dx = (int)s->x - HOOF_BANDSTAND_X, dy = (int)s->y - HOOF_BANDSTAND_Y;
    if (dx >= -48 && dx <= 48 && dy >= -40 && dy <= 40) return HOOF_RELIEF_STAGE;
    return HOOF_RELIEF_NOWHERE;
}

int hoof_slice_relief_here(const HoofSlice *s)
{
    return s && s->watch_confirmed && s->relief.stage < HOOF_RELIEF_FILED &&
           relief_station(s) == hoof_relief_destination(&s->relief);
}

const char *hoof_slice_relief_bearing(const HoofSlice *s)
{
    if (!s || !s->watch_confirmed || s->relief.stage >= HOOF_RELIEF_FILED) return "";
    if (hoof_slice_relief_here(s)) return "HERE";
    unsigned dest = hoof_relief_destination(&s->relief);
    if (dest == HOOF_RELIEF_STAGE) return bearing_to(s,HOOF_BANDSTAND_X,HOOF_BANDSTAND_Y);
    HoofSlicePlace p = dest == HOOF_RELIEF_HOME ? HOOF_PLACE_HOME : HOOF_PLACE_LAB;
    return bearing_to(s,places[p][0],places[p][1]);
}

/* Parks loans ten imaging units after the shelter opens. The original
 * household kit is spent. Each of four plates and the overlay uses two. */
enum { PLATE_STOCK = 10 };
static unsigned exposed(const HoofPlates *p)
{
    unsigned count = 0;
    for (unsigned i = 0; i < 4; ++i) if (p->photographer[i]) ++count;
    return count;
}

static int plates_valid(const HoofSlice *s)
{
    const HoofPlates *p = &s->plates;
    int pair = p->photographer[0] && p->photographer[1];
    if (p->stage > HOOF_ROUTE_MAP || (p->stage && s->relief.stage != HOOF_RELIEF_FILED) ||
        p->baseline_day > s->world.home.day || (!pair && p->baseline_day)) return 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (p->photographer[i] > HOOF_SLICE_PEOPLE || (p->photographer[i] && !p->stage)) return 0;
        if (i >= 2 && p->photographer[i] && (!pair || s->world.home.day == p->baseline_day)) return 0;
    }
    return (p->stage < HOOF_PLATES_MATCHED || exposed(p) == 4) &&
           p->analyst <= HOOF_SLICE_PEOPLE && (!!p->analyst == (p->stage >= HOOF_PLATES_MATCHED)) &&
           p->poster <= HOOF_SLICE_PEOPLE && (!!p->poster == (p->stage >= HOOF_ROUTE_CHALK));
}

static int call_valid(const HoofSlice *s)
{
    const HoofNightCall *n = &s->call;
    if (n->stage > HOOF_BELL_CLEAR || (n->stage && s->plates.stage < HOOF_ROUTE_CHALK))
        return 0;
    if (n->stage < HOOF_CALL_SCORED) return !(n->phrase || n->root || n->caller || n->escort);
    return n->phrase < HOOF_PHRASES && n->root < 7 && n->caller && n->caller <= HOOF_SLICE_PEOPLE &&
           n->escort == (n->stage >= HOOF_CALL_EN_ROUTE ? 3u - n->caller : 0u);
}

const char *hoof_call_bearing(const HoofSlice *s)
{
    if (s->call.stage == HOOF_CALL_ANSWERED && s->call.escort != s->world.campaign.life.actor+1)
        return bearing_to(s,places[HOOF_PLACE_HOME][0],places[HOOF_PLACE_HOME][1]);
    if (s->call.stage == HOOF_BELL_WAITING && s->call.caller != s->world.campaign.life.actor+1)
        return bearing_to(s,places[HOOF_PLACE_HOME][0],places[HOOF_PLACE_HOME][1]);
    if (s->call.stage == HOOF_BELL_WAITING || s->call.stage == HOOF_CALL_REQUESTED || (s->call.stage == HOOF_CALL_EN_ROUTE &&
        s->call.escort == s->world.campaign.life.actor+1))
        return relief_station(s) == HOOF_RELIEF_STAGE ? "HERE" : bearing_to(s,HOOF_BANDSTAND_X,HOOF_BANDSTAND_Y);
    HoofSlicePlace p = s->call.stage >= HOOF_CALL_SCORED && s->call.caller == s->world.campaign.life.actor+1 ?
        HOOF_PLACE_HOME : HOOF_PLACE_MARKET;
    return bearing_to(s,places[p][0],places[p][1]);
}

int hoof_call_request(HoofSlice *s)
{
    if (!hoof_slice_valid(s) || s->world.campaign.serial == UINT32_MAX ||
        s->plates.stage < HOOF_ROUTE_CHALK || s->call.stage != HOOF_CALL_IDLE ||
        hoof_slice_near(s) != HOOF_PLACE_MARKET) return 0;
    s->call.stage = HOOF_CALL_REQUESTED;
    ++s->world.campaign.serial;
    return 1;
}

int hoof_call_performance(HoofSlice *s, unsigned voices)
{
    if (!hoof_slice_valid(s) || s->world.campaign.serial == UINT32_MAX ||
        s->call.stage != HOOF_CALL_REQUESTED || relief_station(s) != HOOF_RELIEF_STAGE) return 0;
    for (int line = HOOF_LINES - 1; line >= 0; --line) {
        if (!(s->score.singers[line] & voices)) continue;
        s->call = (HoofNightCall){HOOF_CALL_SCORED,s->score.lyric[line],s->score.root[line],
                                  (uint8_t)(s->world.campaign.life.actor+1),0};
        ++s->world.campaign.serial;
        return 1;
    }
    return 0;
}

int hoof_call_answer(HoofSlice *s, const uint8_t beats[HOOF_BEATS])
{
    if (!hoof_slice_valid(s) || s->world.campaign.serial == UINT32_MAX || !beats ||
        s->call.stage != HOOF_CALL_SCORED || hoof_slice_near(s) != HOOF_PLACE_MARKET ||
        s->call.caller == s->world.campaign.life.actor+1) return 0;
    for (unsigned i=0; i<HOOF_BEATS; ++i) if (beats[i] != i) return 0;
    s->call.stage = HOOF_CALL_EN_ROUTE;
    s->call.escort = (uint8_t)(s->world.campaign.life.actor+1);
    ++s->world.campaign.serial;
    return 1;
}

int hoof_call_deliver(HoofSlice *s)
{
    if (!hoof_slice_valid(s) || s->world.campaign.serial == UINT32_MAX ||
        s->call.stage != HOOF_CALL_EN_ROUTE || s->call.escort != s->world.campaign.life.actor+1 ||
        relief_station(s) != HOOF_RELIEF_STAGE) return 0;
    s->call.stage = HOOF_CALL_ANSWERED;
    ++s->world.campaign.serial;
    return 1;
}

/* Each end of the blind bend has one signatory. The outbound cart
 * cannot be waved through until the last wheel has cleared the post. */
int hoof_bell_ring(HoofSlice *s, unsigned rings, unsigned watched)
{
    if (!hoof_slice_valid(s) || s->world.campaign.serial == UINT32_MAX) return 0;
    unsigned who = s->world.campaign.life.actor + 1;
    if (s->call.stage == HOOF_CALL_ANSWERED) {
        if (s->call.escort != who || hoof_slice_near(s) != HOOF_PLACE_MARKET || rings != 1) return 0;
        s->call.stage = HOOF_BELL_WAITING;
    } else if (s->call.stage == HOOF_BELL_WAITING) {
        if (s->call.caller != who || relief_station(s) != HOOF_RELIEF_STAGE ||
            rings != 2 || watched < HOOF_BEND_TICKS) return 0;
        s->call.stage = HOOF_BELL_CLEAR;
    } else return 0;
    ++s->world.campaign.serial;
    return 1;
}

/* Only the route chosen for the carts changes the timing. The cord
 * jumps twice with passing wheels and once on its own after they leave. */
unsigned hoof_quiet_trace(const HoofSlice *s, unsigned beat)
{
    if (!s || s->call.stage != HOOF_BELL_CLEAR || beat >= HOOF_QUIET_BEATS) return 0;
    unsigned front = s->plates.stage == HOOF_ROUTE_MAP ? 2 : 1;
    if (beat == front || beat == front + 2) return 3;
    return beat == front + 4 ? 2 : 0;
}

HoofSlicePlace hoof_quiet_place(const HoofSlice *s)
{
    if (!s || s->call.stage != HOOF_BELL_CLEAR) return HOOF_PLACE_NONE;
    switch (s->quiet.stage) {
    case HOOF_QUIET_TRACE: case HOOF_QUIET_VOTE: return HOOF_PLACE_SAMPLE;
    case HOOF_QUIET_MARKET: case HOOF_QUIET_KITCHEN: return HOOF_PLACE_MARKET;
    default: return HOOF_PLACE_LAB;
    }
}

const char *hoof_quiet_bearing(const HoofSlice *s)
{
    HoofSlicePlace p = hoof_quiet_place(s);
    return p == HOOF_PLACE_NONE ? "" : bearing_to(s,places[p][0],places[p][1]);
}

int hoof_quiet_act(HoofSlice *s, unsigned stage, unsigned answer, uint32_t serial)
{
    if (!hoof_slice_valid(s) || s->call.stage != HOOF_BELL_CLEAR ||
        s->quiet.stage != stage || serial != s->world.campaign.serial || serial == UINT32_MAX ||
        hoof_slice_near(s) != hoof_quiet_place(s)) return 0;
    switch (stage) {
    case HOOF_QUIET_OFFER:
        if (answer) return 0;
        s->quiet.stage = HOOF_QUIET_TRACE;
        break;
    case HOOF_QUIET_TRACE:
        if (hoof_quiet_trace(s,answer) != 2) return 0;
        s->quiet.stage = HOOF_QUIET_VOTE;
        break;
    case HOOF_QUIET_VOTE:
        if (answer > 1) return 0;
        s->quiet.stage = answer ? HOOF_QUIET_LAB : HOOF_QUIET_MARKET;
        s->quiet.proposer = (uint8_t)(s->world.campaign.life.actor+1u);
        break;
    case HOOF_QUIET_MARKET: case HOOF_QUIET_LAB:
        if (answer) return 0;
        s->quiet.stage = stage == HOOF_QUIET_MARKET ? HOOF_QUIET_KITCHEN : HOOF_QUIET_LISTEN;
        break;
    default: return 0;
    }
    ++s->world.campaign.serial;
    return 1;
}

HoofCaseStep hoof_case_step(const HoofSlice *s)
{
    if (!s || s->relief.stage != HOOF_RELIEF_FILED) return HOOF_CASE_NONE;
    const HoofPlates *p = &s->plates;
    if (!p->stage) return HOOF_CASE_BORROW;
    if (p->stage >= HOOF_ROUTE_CHALK) return HOOF_CASE_READ;
    if (p->stage == HOOF_PLATES_MATCHED) return HOOF_CASE_POST;
    unsigned pair = p->photographer[0] && p->photographer[1] ? 2u : 0u;
    if (pair && s->world.home.day == p->baseline_day) return HOOF_CASE_WAIT;
    if (p->photographer[2] && p->photographer[3]) return HOOF_CASE_COMPARE;
    int east = p->photographer[pair] || (!p->photographer[pair+1] &&
               distance(s->x,s->y,HOOF_PLACE_SOIL) < distance(s->x,s->y,HOOF_PLACE_EDGE));
    if (pair) return east ? HOOF_CASE_EAST_AGAIN : HOOF_CASE_WEST_AGAIN;
    return east ? HOOF_CASE_EAST : HOOF_CASE_WEST;
}

static const HoofSlicePlace plate_station[] = {
    HOOF_PLACE_NONE, HOOF_PLACE_LAB, HOOF_PLACE_EDGE, HOOF_PLACE_SOIL, HOOF_PLACE_HOME,
    HOOF_PLACE_EDGE, HOOF_PLACE_SOIL, HOOF_PLACE_LAB
};

int hoof_case_here(const HoofSlice *s, HoofCaseStep step)
{
    if (!s || step == HOOF_CASE_NONE || step != hoof_case_step(s)) return 0;
    if (step >= HOOF_CASE_POST) return relief_station(s) == HOOF_RELIEF_STAGE;
    return hoof_slice_near(s) == plate_station[step];
}

const char *hoof_case_bearing(const HoofSlice *s, HoofCaseStep step)
{
    if (!s || step == HOOF_CASE_NONE || step != hoof_case_step(s)) return "";
    if (hoof_case_here(s, step)) return "HERE";
    if (step >= HOOF_CASE_POST) return bearing_to(s, HOOF_BANDSTAND_X, HOOF_BANDSTAND_Y);
    HoofSlicePlace p = plate_station[step];
    return bearing_to(s, places[p][0], places[p][1]);
}

int hoof_case_act(HoofSlice *s, HoofCaseStep step, unsigned choice, uint32_t event)
{
    if (!s || !hoof_case_here(s,step) || !hoof_slice_valid(s) ||
        event <= s->world.campaign.serial) return 0;
    HoofCampaign *c = &s->world.campaign;
    HoofPlates *p = &s->plates;
    unsigned who = c->life.actor;
    if (step == HOOF_CASE_POST) {
        if (choice > 1) return 0;
        p->stage = choice ? HOOF_ROUTE_MAP : HOOF_ROUTE_CHALK;
        p->poster = (uint8_t)(who+1);
        c->serial = event;
        return 1;
    }
    if (choice || step == HOOF_CASE_WAIT || step == HOOF_CASE_READ) return 0;
    if (step == HOOF_CASE_BORROW) {
        if (!hoof_campaign_supply(c,event,who,PLATE_STOCK,1)) return 0;
        p->stage = HOOF_PLATES_OPEN;
        return 1;
    }
    if (hoof_campaign_work(c,event,who,HOOF_IMAGING,WORK,1) == HOOF_WORK_REJECTED) return 0;
    if (step == HOOF_CASE_COMPARE) {
        p->stage = HOOF_PLATES_MATCHED;
        p->analyst = (uint8_t)(who+1);
    } else {
        unsigned plate = step <= HOOF_CASE_EAST ? (unsigned)(step - HOOF_CASE_WEST) :
                         2u + (unsigned)(step - HOOF_CASE_WEST_AGAIN);
        p->photographer[plate] = (uint8_t)(who+1);
        if (plate < 2 && p->photographer[0] && p->photographer[1]) p->baseline_day = s->world.home.day;
    }
    return 1;
}

static int profile_valid(const HoofProfile *p);

static int slice_links(const HoofSlice *s)
{
    const HoofCampaign *c = &s->world.campaign;
    const HoofResearch *r = &c->research;
    unsigned i, survey = 0, archive = 0;
    int kit = (s->flags & BIT(HOOF_ACT_KIT)) != 0;
    int collected = (s->flags & BIT(HOOF_ACT_COLLECT)) != 0;
    int delivered = (s->flags & BIT(HOOF_ACT_DELIVER)) != 0;
    int at_home = distance(s->x, s->y, HOOF_PLACE_HOME) <= 64;
    if (s->world.count != HOOF_SLICE_PEOPLE || s->world.home.count != HOOF_SLICE_PEOPLE ||
        c->life.actor >= HOOF_SLICE_PEOPLE || c->life.left != HOOF_LIVES ||
        c->life.pending || c->life.event || !walkable(s->x, s->y)) return 0;
    for (i = 0; i < HOOF_SLICE_PEOPLE; ++i) {
        const HoofHomeMember *m = &s->world.home.members[i];
        unsigned flags = HOOF_HOME_ADULT | HOOF_HOME_JOB;
        if (i != c->life.actor || at_home) flags |= HOOF_HOME_PRESENT;
        if (s->people[i].traits.id != i || m->id != i || m->flags != flags) return 0;
    }
    if (s->watch_signature > HOOF_SLICE_PEOPLE || s->watch_confirmed > 1 ||
        (s->watch_confirmed && !s->watch_signature) ||
        (s->watch_signature && !(s->flags & BIT(HOOF_ACT_REPORT)))) return 0;
    if (s->quiet.stage > HOOF_QUIET_LISTEN ||
        (s->quiet.stage && s->call.stage != HOOF_BELL_CLEAR) ||
        s->quiet.proposer > HOOF_SLICE_PEOPLE ||
        !!s->quiet.proposer != (s->quiet.stage >= HOOF_QUIET_MARKET)) return 0;
    if (s->wardrobe[0] >= HOOF_WARDROBE_COUNT || s->wardrobe[1] >= HOOF_WARDROBE_COUNT ||
        !call_valid(s) || !plates_valid(s) || !hoof_relief_valid(&s->relief,s->watch_confirmed) ||
        (s->relief.stage == HOOF_RELIEF_CARRYING && s->relief.courier != c->life.actor + 1u))
        return 0;
    for (i = HOOF_ACT_KIT; i <= HOOF_ACT_SOIL; ++i) {
        if (s->field_signatures[i] > HOOF_SLICE_PEOPLE ||
            (s->field_signatures[i] && !(s->flags & BIT(i)))) return 0;
    }
    for (i = HOOF_ACT_EDGE; i <= HOOF_ACT_REPORT; ++i) {
        if (!(s->flags & BIT(i))) continue;
        if (hoof_slice_missing(s, (HoofSliceAction)i)) return 0;
        if (i <= HOOF_ACT_COLLECT) ++survey;
        else ++archive;
    }
    unsigned imaging = exposed(&s->plates) + (s->plates.stage >= HOOF_PLATES_MATCHED);
    unsigned stock = (kit ? KIT_STOCK : 0u) + (s->plates.stage ? PLATE_STOCK : 0u);
    if (s->world.home.materials != (kit ? 6u : 20u) ||
        r->work[HOOF_SURVEY] != survey * WORK || r->work[HOOF_ARCHIVE] != archive * WORK ||
        r->work[HOOF_IMAGING] != imaging * WORK || r->stock != stock - 2u * (survey + archive + imaging) ||
        (r->event != 0) != kit || r->event < (unsigned)kit + survey + archive + !!s->plates.stage + imaging ||
        s->world.home.day > c->serial) return 0;
    for (i = HOOF_IMAGING + 1; i < HOOF_PROJECTS; ++i) if (r->work[i]) return 0;
    if (collected) {
        if (s->site != HOOF_PLACE_SAMPLE || s->collector >= HOOF_SLICE_PEOPLE) return 0;
        if (!delivered && s->collector != c->life.actor) return 0;
    } else if (s->site != HOOF_NONE || s->collector != HOOF_NONE) return 0;
    if (s->custodian != (collected && !delivered ? s->collector : HOOF_NONE)) return 0;
    return (s->flags & BIT(HOOF_ACT_COMPARE)) ? s->analyst < HOOF_SLICE_PEOPLE :
                                                s->analyst == HOOF_NONE;
}

int hoof_slice_valid(const HoofSlice *s)
{
    return s && profile_valid(&s->profile[0]) && profile_valid(&s->profile[1]) && slice_links(s) && hoof_score_valid(&s->score,s->watch_signature) && hoof_world_valid(&s->world, s->people, HOOF_SLICE_PEOPLE);
}

int hoof_slice_move(HoofSlice *s, int dx, int dy)
{
    int x, y, present;
    if (!s || dx < -4 || dx > 4 || dy < -4 || dy > 4 ||
        (dx == 0) == (dy == 0) || !slice_links(s)) return 0;
    x = s->x + dx;
    y = s->y + dy;
    if (!walkable(x, y)) return 0;
    /* Ordinary steps touch only position. Validate world commands on actual
     * transitions, avoiding checkpoint serialization every rendered frame. */
    present = distance(x, y, HOOF_PLACE_HOME) <= 64;
    if (present != (distance(s->x, s->y, HOOF_PLACE_HOME) <= 64)) {
        if (!hoof_world_presence(&s->world, s->people, HOOF_SLICE_PEOPLE,
                s->world.campaign.life.actor, s->world.campaign.serial + 1u, present, 1)) return 0;
    }
    s->x = (uint16_t)x;
    s->y = (uint16_t)y;
    int d = hoof_town_district(x, y);
    if (d > HOOF_DISTRICT_PARK) s->seen |= (uint16_t)(1u << d);
    return 1;
}

int hoof_slice_kitchen_return(const HoofSlice *s)
{
    uint32_t x;
    if(!s||s->relief.stage!=HOOF_RELIEF_FILED||!s->world.home.day) return 0;
    x=s->people[0].traits.seed ^ s->people[1].traits.seed * UINT32_C(0x85ebca77) ^
      s->world.home.day * UINT32_C(0x9e3779b1);
    x^=x>>16; x*=UINT32_C(0x7feb352d); x^=x>>15;
    return (x&3u)==0;
}

HoofSliceAction hoof_desk_action(int desk, unsigned choice)
{
    static const uint8_t jobs[HOOF_DESK_TOWN][HOOF_DESK_ACTIONS] = {
        {HOOF_ACT_SOUP, HOOF_ACT_TWO_SOUPS, HOOF_ACT_STOCK},          /* St Cuddles */
        {HOOF_ACT_SHIFT, HOOF_ACT_OUTING, HOOF_ACT_SWITCH},           /* ferry */
        {HOOF_ACT_STOCK, HOOF_ACT_BULK_SHOP, HOOF_ACT_SWITCH},        /* farm */
        {HOOF_ACT_MAP, HOOF_ACT_LEAD, HOOF_ACT_SWITCH},               /* survey hut */
        {HOOF_ACT_SHIFT, HOOF_ACT_PERSONAL_CARE, HOOF_ACT_SWITCH},    /* wash house */
        {HOOF_ACT_SHIFT, HOOF_ACT_SHOP, HOOF_ACT_SWITCH},             /* mill */
        {HOOF_ACT_SHIFT, HOOF_ACT_WORK_PRACTICE, HOOF_ACT_SWITCH}     /* boat shed */
    };
    if (desk < HOOF_DESK_TOWN_FIRST || desk >= HOOF_DESKS || choice >= HOOF_DESK_ACTIONS) return HOOF_ACT_SWITCH;
    return (HoofSliceAction)jobs[desk - HOOF_DESK_TOWN_FIRST][choice];
}

int hoof_desk_works(HoofSliceAction action)
{
    return action == HOOF_ACT_SHIFT || action == HOOF_ACT_STOCK || action == HOOF_ACT_MAP || action == HOOF_ACT_LEAD;
}

int hoof_slice_help(const HoofSlice *s)
{
    uint32_t x;
    if (!s || s->relief.stage != HOOF_RELIEF_FILED) return HOOF_DESK_NONE;
    x = (s->people[0].traits.seed ^ s->people[1].traits.seed * UINT32_C(0x85ebca77)) +
        s->world.home.day * UINT32_C(0x9e3779b1);
    x ^= x >> 16; x *= UINT32_C(0x7feb352d); x ^= x >> 15;
    return HOOF_DESK_TOWN_FIRST + (int)((x >> 8) % HOOF_DESK_TOWN);
}

const char *hoof_slice_help_bearing(const HoofSlice *s)
{
    int x, y, desk = hoof_slice_help(s);
    if (!hoof_town_desk_spot(desk, &x, &y)) return "";
    return hoof_town_desk(s->x, s->y) == desk ? "HERE" : bearing_to(s, x, y);
}

int hoof_slice_act(HoofSlice *s, HoofSliceAction action, uint32_t event)
{
    HoofCampaign *c;
    HoofHome *home;
    HoofSlicePlace p;
    if (!s || (unsigned)action > HOOF_ACT_LEAD || event <= s->world.campaign.serial ||
        !hoof_slice_valid(s)) return 0;
    p = hoof_slice_near(s);
    c = &s->world.campaign;
    home = &s->world.home;
    if (action == HOOF_ACT_SWITCH) {
        return p == HOOF_PLACE_HOME && s->custodian == HOOF_NONE &&
            s->relief.stage != HOOF_RELIEF_CARRYING &&
            hoof_world_select(&s->world, s->people, HOOF_SLICE_PEOPLE, 1u - c->life.actor,
                              event, HOOF_HOUSEHOLD, 0, 0, 1);
    }
    if (action == HOOF_ACT_REST || action == HOOF_ACT_SUPPER || action == HOOF_ACT_CARE ||
        action >= HOOF_ACT_SHOP) {
        static const uint8_t plans[]={
            HOOF_HOME_PLAN_SHOP, HOOF_HOME_PLAN_WORK_PRACTICE, HOOF_HOME_PLAN_SHIFT,
            HOOF_HOME_PLAN_LEARN, HOOF_HOME_PLAN_PERSONAL_CARE, HOOF_HOME_PLAN_OUTING,
            HOOF_HOME_PLAN_BULK_SHOP, HOOF_HOME_PLAN_SOUP, HOOF_HOME_PLAN_TWO_SOUPS,
            HOOF_HOME_PLAN_STOCK, HOOF_HOME_PLAN_CATALOG, HOOF_HOME_PLAN_MAP, HOOF_HOME_PLAN_LEAD
        };
        unsigned plan = action == HOOF_ACT_SUPPER ? HOOF_HOME_PLAN_SUPPER :
                        action == HOOF_ACT_CARE ? HOOF_HOME_PLAN_CARE :
                        action == HOOF_ACT_REST ? HOOF_HOME_PLAN_ROUTINE : plans[action-HOOF_ACT_SHOP];
        if (action != HOOF_ACT_REST && s->relief.stage != HOOF_RELIEF_FILED) return 0;
        int market = action>=HOOF_ACT_BULK_SHOP && action<=HOOF_ACT_STOCK;
        int lab = action==HOOF_ACT_SHIFT || action>=HOOF_ACT_CATALOG;
        int desk = hoof_town_desk(s->x, s->y);
        int visiting = (p==HOOF_PLACE_MARKET && (market||action==HOOF_ACT_SHOP)) ||
                       (p==HOOF_PLACE_LAB && (lab||action==HOOF_ACT_WORK_PRACTICE)) ||
                       /* The grocer: the market's provisions trips; the
                        * clinic: a personal care day. */
                       (desk==HOOF_DESK_GROCER && (action==HOOF_ACT_SHOP||action==HOOF_ACT_BULK_SHOP)) ||
                       (desk==HOOF_DESK_CLINIC && action==HOOF_ACT_PERSONAL_CARE);
        /* The outer districts: each desk's own short list. */
        for (unsigned i = 0; i < HOOF_DESK_ACTIONS; ++i) if (hoof_desk_action(desk, i) == action) visiting = 1;
        if (!visiting && (p!=HOOF_PLACE_HOME || market || lab)) return 0;
        /* Offsite shopping/work is a real featured activity for the visitor.
         * Stage participation privately, then retain their actual location;
         * the other resident follows the ordinary home routine. */
        HoofHome proposed=*home;
        uint8_t presence=proposed.members[c->life.actor].flags;
        if(visiting) proposed.members[c->life.actor].flags|=HOOF_HOME_PRESENT;
        /* Reserve the extra pay before the regular job and housemate
         * simulation. A rejected day or a read-only preview awards nothing. */
        if (desk == hoof_slice_help(s) && hoof_desk_works(action)) {
            if (proposed.funds > HOOF_HOME_FUNDS_MAX - HOOF_HELP_PAY) return 0;
            proposed.funds += HOOF_HELP_PAY;
        }
        if (action == HOOF_ACT_STOCK && p == HOOF_PLACE_MARKET && s->quiet.stage == HOOF_QUIET_KITCHEN) {
            if (proposed.food > HOOF_HOME_FOOD_MAX - 3u) return 0;
            ++proposed.food;
        }
        if (action == HOOF_ACT_CATALOG && s->quiet.stage == HOOF_QUIET_LISTEN) {
            if (proposed.funds > HOOF_HOME_FUNDS_MAX - HOOF_QUIET_PAY) return 0;
            proposed.funds += HOOF_QUIET_PAY;
        }
        if(!hoof_home_day_plan(&proposed,c,home->day+1u,HOOF_PROJECTS,plan)) return 0;
        proposed.members[c->life.actor].flags=presence;
        *home=proposed;
        if (hoof_slice_kitchen_return(s))
            home->food = (uint16_t)(home->food > HOOF_HOME_FOOD_MAX - 2u ? HOOF_HOME_FOOD_MAX : home->food + 2u);
        c->serial = event;
        return 1;
    }
    if (action == HOOF_ACT_WATCH) {
        if (!(s->flags & BIT(HOOF_ACT_REPORT)) || p != HOOF_PLACE_SAMPLE ||
            hoof_slice_watch_signed_by(s, c->life.actor)) return 0;
        if (s->watch_signature) s->watch_confirmed = 1;
        else s->watch_signature = (uint8_t)(c->life.actor + 1u);
        c->serial = event;
        return 1;
    }
    if (p != work_at[action] || (s->flags & BIT(action)) ||
        hoof_slice_missing(s, action)) return 0;
    if (action == HOOF_ACT_KIT) {
        if (!hoof_home_supply(home, c, event, KIT_STOCK, 1)) return 0;
    } else {
        unsigned project = action <= HOOF_ACT_COLLECT ? HOOF_SURVEY : HOOF_ARCHIVE;
        if (hoof_campaign_work(c, event, c->life.actor, project, WORK, 1) == HOOF_WORK_REJECTED) return 0;
        if (action == HOOF_ACT_COLLECT) {
            s->site = HOOF_PLACE_SAMPLE;
            s->collector = s->custodian = c->life.actor;
        } else if (action == HOOF_ACT_DELIVER) s->custodian = HOOF_NONE;
        else if (action >= HOOF_ACT_COMPARE) s->analyst = c->life.actor;
    }
    if (action <= HOOF_ACT_SOIL) s->field_signatures[action] = (uint8_t)(c->life.actor + 1u);
    s->flags |= (uint8_t)BIT(action);
    return 1;
}

int hoof_slice_relief_act(HoofSlice *s, uint32_t event)
{
    if (!s || event <= s->world.campaign.serial || !hoof_slice_valid(s) ||
        !hoof_slice_relief_here(s)) return 0;
    if (!hoof_relief_step(&s->relief,s->watch_confirmed,s->world.campaign.life.actor,
                          relief_station(s))) return 0;
    if (s->relief.stage == HOOF_RELIEF_FILED) {
        uint32_t room = HOOF_HOME_FUNDS_MAX - s->world.home.funds;
        s->world.home.funds += room < HOOF_RELIEF_REWARD ? room : HOOF_RELIEF_REWARD;
    }
    s->world.campaign.serial = event;
    return 1;
}

/* HFS1 | HFW1 | x,y (LE16) | flags | three zero bytes | four LE32 IDs |
 * 48-byte extension | standard reflected IEEE CRC32 over bytes 0..507.
 * Original records have an all-zero extension. HFX1 records start with a
 * four-byte tag, three field signatures, one zero byte and the 16-byte
 * score. HFX2 uses that zero byte for the one-based witness to the peg
 * watch. HFX3 appends one packed drum byte per line, with or without a
 * witness. HFX4 holds the complete score plus a corroboration byte.
 * It also protects appended lyric IDs from older readers. Older HFX1-3
 * records (including the first expanded-lyrics build) still decode.
 * HFX5 adds the relief stage, courier and filer after the confirmation byte.
 * HFXT (the town, docs/sequel/OPEN_WORLD.md) writes every extension field
 * (zero where unused), the plates' baseline day in two bytes and the town
 * districts seen in the two after it. Older builds see an unknown tag and
 * keep the record safe; records without a district seen keep their tag.
 * HFXU (per-save terrain, OPEN_WORLD.md 7.1) is HFXT with the four IDs
 * packed one byte each (0xFF none) and the terrain seed in the four bytes
 * after them. Written once a district has been seen (the landform is
 * fixed from the household's first walk into the town). */
enum { WORLD_AT = 4, WORLD_SIZE = 432, X_AT = WORLD_AT + WORLD_SIZE,
       Y_AT = X_AT + 2, FLAGS_AT = Y_AT + 2, IDS_AT = FLAGS_AT + 4,
       EXT_AT = IDS_AT + 16, SIGNATURES_AT = EXT_AT + 4, SCORE_AT = EXT_AT + 8,
       BASE_SCORE_SIZE = 16, CONFIRM_AT = SCORE_AT + BASE_SCORE_SIZE + HOOF_LINES,
       RELIEF_AT = CONFIRM_AT + 1, PLATES_AT = RELIEF_AT + 3, CALL_AT = PLATES_AT + 11, CRC_AT = HOOF_SLICE_WIRE - 4 };
typedef char call_wire_layout[(sizeof(HoofNightCall) == 5 && CALL_AT + 5 == CRC_AT) ? 1 : -1];
typedef char score_wire_layout[(offsetof(HoofScore, drums) == BASE_SCORE_SIZE &&
                                sizeof(HoofScore) == BASE_SCORE_SIZE + HOOF_LINES) ? 1 : -1];

static uint32_t read_le(const uint8_t *p, unsigned n)
{
    uint32_t v = 0;
    unsigned i;
    for (i = 0; i < n; ++i) v |= (uint32_t)p[i] << (8u * i);
    return v;
}

static void write_le(uint8_t *p, uint32_t v, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; ++i) p[i] = (uint8_t)(v >> (8u * i));
}

static uint32_t checksum(const uint8_t *p, size_t size)
{
    uint32_t v = UINT32_MAX;
    unsigned i;
    while (size--) {
        v ^= *p++;
        for (i = 0; i < 8; ++i) v = (v >> 1) ^ ((v & 1u) ? UINT32_C(0xedb88320) : 0);
    }
    return ~v;
}

#include "profile_codec.inc"

int hoof_slice_encode(const HoofSlice *s, uint32_t generation, uint8_t *out, size_t size)
{
    HoofWorld w;
    if (!s || !out || size != HOOF_SLICE_WIRE || !generation ||
        !profile_valid(&s->profile[0]) || !profile_valid(&s->profile[1]) ||
        !slice_links(s) || !hoof_score_valid(&s->score,s->watch_signature)) return 0;
    w = s->world;
    w.generation = generation;
    if (!hoof_world_encode(&w, s->people, HOOF_SLICE_PEOPLE, out + WORLD_AT, WORLD_SIZE)) return 0;
    memcpy(out, "HFS1", 4);
    memset(out + X_AT, 0, CRC_AT - X_AT);
    write_le(out + X_AT, s->x, 2);
    write_le(out + Y_AT, s->y, 2);
    out[FLAGS_AT] = s->flags;
    if (s->wardrobe[0] || s->wardrobe[1]) {
        /* Older readers recognise W. Leave their bytes unchanged whenever possible. */
        out[FLAGS_AT+1] = (s->wardrobe[0] | s->wardrobe[1]) < HOOF_WARDROBE_CLASSIC ? 'W' : 'F';
        memcpy(out+FLAGS_AT+2,s->wardrobe,sizeof s->wardrobe);
    }
    if (profile_used(&s->profile[0]) || profile_used(&s->profile[1])) {
        out[FLAGS_AT+1] = 'P';
        for (unsigned i=0;i<HOOF_SLICE_PEOPLE;++i)
            if (!profile_write(out+PROFILE_AT+i*PROFILE_BYTES,&s->profile[i])) return 0;
    }
    write_le(out + IDS_AT, s->site, 4);
    write_le(out + IDS_AT + 4, s->collector, 4);
    write_le(out + IDS_AT + 8, s->custodian, 4);
    write_le(out + IDS_AT + 12, s->analyst, 4);
    const char *tag = s->watch_signature ? "HFX2" : "HFX1";
    size_t score_size = BASE_SCORE_SIZE;
    for (unsigned line = 0; line < HOOF_LINES; ++line) {
        if (s->score.drums[line] != HOOF_DRUM_DEFAULT) {
            tag = "HFX3";
            score_size = sizeof s->score;
            break;
        }
    }
    /* A distinct tag prevents older releases from treating a supported
     * newer checkpoint as damaged and falling back to an older bank. */
    int extended = s->watch_confirmed;
    for (unsigned line = 0; line < HOOF_LINES; ++line)
        if (s->score.lyric[line] > HOOF_TRACING_PHRASE) extended = 1;
    if (extended) {
        tag = "HFX4";
        score_size = sizeof s->score;
        out[CONFIRM_AT] = s->watch_confirmed;
    }
    if (s->relief.stage) {
        tag = "HFX5";
        out[RELIEF_AT] = s->relief.stage;
        out[RELIEF_AT + 1] = s->relief.courier;
        out[RELIEF_AT + 2] = s->relief.filer;
    }
    if (s->plates.stage) {
        tag = "HFX6";
        out[PLATES_AT] = s->plates.stage;
        memcpy(out + PLATES_AT + 1, s->plates.photographer, 4);
        out[PLATES_AT + 5] = s->plates.analyst;
        out[PLATES_AT + 6] = s->plates.poster;
        write_le(out + PLATES_AT + 7, s->plates.baseline_day, 4);
    }
    if (s->call.stage) {
        tag = s->call.stage >= HOOF_BELL_WAITING ? "HFX8" : "HFX7";
        memcpy(out + CALL_AT,&s->call,sizeof s->call);
        /* HFXQ keeps the bell in bits 0..2. Older readers protect the
         * unfamiliar bank. A declined offer keeps the exact HFX8 record. */
        if (s->quiet.stage) {
            tag = "HFXQ";
            out[CALL_AT] |= (uint8_t)(s->quiet.stage << 3 | s->quiet.proposer << 6);
        }
    }
    uint16_t seen = (uint16_t)(s->seen & ~1u);
    /* The landform is kept from the household's first walk into the town:
     * a park-only record keeps its older tag (and older cartridges read it). */
    if (seen && s->plates.baseline_day <= 0xFFFFu) {
        tag = "HFXU";
        const uint32_t ids[4] = {s->site, s->collector, s->custodian, s->analyst};
        memset(out + IDS_AT, 0, 16);
        for (unsigned i = 0; i < 4; ++i) out[IDS_AT + i] = ids[i] == HOOF_NONE ? 0xFFu : (uint8_t)ids[i];
        write_le(out + IDS_AT + 4, s->terrain_seed, 4);
        score_size = sizeof s->score;
        out[CONFIRM_AT] = s->watch_confirmed;
        out[RELIEF_AT] = s->relief.stage;
        out[RELIEF_AT + 1] = s->relief.courier;
        out[RELIEF_AT + 2] = s->relief.filer;
        out[PLATES_AT] = s->plates.stage;
        memcpy(out + PLATES_AT + 1, s->plates.photographer, 4);
        out[PLATES_AT + 5] = s->plates.analyst;
        out[PLATES_AT + 6] = s->plates.poster;
        write_le(out + PLATES_AT + 7, s->plates.baseline_day, 2);
        write_le(out + PLATES_AT + 9, seen, 2);
        memcpy(out + CALL_AT, &s->call, sizeof s->call);
        out[CALL_AT] = (uint8_t)(s->call.stage | s->quiet.stage << 3 | s->quiet.proposer << 6);
    }
    memcpy(out + EXT_AT, tag, 4);
    out[SCORE_AT - 1] = s->watch_signature;
    memcpy(out + SIGNATURES_AT, s->field_signatures, sizeof s->field_signatures);
    memcpy(out + SCORE_AT, &s->score, score_size);
    write_le(out + CRC_AT, checksum(out, CRC_AT), 4);
    return 1;
}

/* HFXT: every extension field is present and may be zero. */
static HoofRecordStatus read_town_record(HoofSlice *s, const uint8_t *in, unsigned tag, int packed)
{
    HoofSlice saved;
    memset(&saved, 0, sizeof saved);
    if (tag == 'P') {
        memcpy(saved.wardrobe,in+FLAGS_AT+2,sizeof saved.wardrobe);
        for (unsigned person=0;person<HOOF_SLICE_PEOPLE;++person) {
            HoofRecordStatus status=profile_read(&saved.profile[person],in+PROFILE_AT+person*PROFILE_BYTES);
            if (status!=HOOF_RECORD_VALID) return status;
        }
    } else if (tag == 'W' || tag == 'F') {
        memcpy(saved.wardrobe,in+FLAGS_AT+2,sizeof saved.wardrobe);
        unsigned combined = saved.wardrobe[0] | saved.wardrobe[1];
        if (combined >= (tag == 'W' ? HOOF_WARDROBE_CLASSIC : HOOF_WARDROBE_COUNT)) return HOOF_RECORD_UNKNOWN;
    } else {
        for (size_t i = FLAGS_AT + 1; i < IDS_AT; ++i) if (in[i]) return HOOF_RECORD_UNKNOWN;
    }
    hoof_score_new(&saved.score);
    memcpy(saved.field_signatures, in + SIGNATURES_AT, sizeof saved.field_signatures);
    saved.watch_signature = in[SCORE_AT - 1];
    memcpy(&saved.score, in + SCORE_AT, sizeof saved.score);
    saved.watch_confirmed = in[CONFIRM_AT];
    saved.relief.stage = in[RELIEF_AT];
    saved.relief.courier = in[RELIEF_AT + 1];
    saved.relief.filer = in[RELIEF_AT + 2];
    saved.plates.stage = in[PLATES_AT];
    memcpy(saved.plates.photographer, in + PLATES_AT + 1, 4);
    saved.plates.analyst = in[PLATES_AT + 5];
    saved.plates.poster = in[PLATES_AT + 6];
    saved.plates.baseline_day = read_le(in + PLATES_AT + 7, 2);
    saved.seen = (uint16_t)read_le(in + PLATES_AT + 9, 2);
    memcpy(&saved.call, in + CALL_AT, sizeof saved.call);
    saved.quiet.proposer = saved.call.stage >> 6;
    saved.quiet.stage = (saved.call.stage >> 3) & 7u;
    saved.call.stage &= 7u;
    if (saved.quiet.stage > HOOF_QUIET_LISTEN || saved.call.stage > HOOF_BELL_CLEAR ||
        (saved.seen & ~((1u << HOOF_DISTRICTS) - 2u))) return HOOF_RECORD_UNKNOWN;
    if ((!packed && !saved.seen) || !hoof_score_valid(&saved.score,saved.watch_signature) ||
        !(tag=='P' ? decode_profile_world(&saved,in) :
          hoof_world_decode(&saved.world,saved.people,HOOF_SLICE_PEOPLE,in+WORLD_AT,WORLD_SIZE))) return HOOF_RECORD_DAMAGED;
    saved.x = (uint16_t)read_le(in + X_AT, 2);
    saved.y = (uint16_t)read_le(in + Y_AT, 2);
    saved.flags = in[FLAGS_AT];
    if (packed) {
        uint32_t *ids[4] = {&saved.site, &saved.collector, &saved.custodian, &saved.analyst};
        for (unsigned i = 0; i < 4; ++i) *ids[i] = in[IDS_AT + i] == 0xFFu ? HOOF_NONE : in[IDS_AT + i];
        saved.terrain_seed = read_le(in + IDS_AT + 4, 4);
        for (unsigned i = 8; i < 16; ++i) if (in[IDS_AT + i]) return HOOF_RECORD_UNKNOWN;
        if (!saved.seen) return HOOF_RECORD_DAMAGED;
    } else {
        saved.site = read_le(in + IDS_AT, 4);
        saved.collector = read_le(in + IDS_AT + 4, 4);
        saved.custodian = read_le(in + IDS_AT + 8, 4);
        saved.analyst = read_le(in + IDS_AT + 12, 4);
    }
    if (!slice_links(&saved)) return HOOF_RECORD_DAMAGED;
    *s = saved;
    return HOOF_RECORD_VALID;
}

HoofRecordStatus hoof_slice_read_record(HoofSlice *s, const uint8_t *in, size_t size)
{
    HoofSlice saved = {0};
    size_t i;
    if (!s || !in || size != HOOF_SLICE_WIRE ||
        read_le(in + CRC_AT, 4) != checksum(in, CRC_AT)) return HOOF_RECORD_DAMAGED;
    if (memcmp(in, "HFS1", 4) || memcmp(in + WORLD_AT, "HFW1", 4)) return HOOF_RECORD_UNKNOWN;
    unsigned tag = in[FLAGS_AT+1];
    if (tag == 'P') {
        memcpy(saved.wardrobe,in+FLAGS_AT+2,sizeof saved.wardrobe);
        for (unsigned person=0;person<HOOF_SLICE_PEOPLE;++person) {
            HoofRecordStatus status=profile_read(&saved.profile[person],in+PROFILE_AT+person*PROFILE_BYTES);
            if (status!=HOOF_RECORD_VALID) return status;
        }
        if (!profile_used(&saved.profile[0]) && !profile_used(&saved.profile[1])) return HOOF_RECORD_DAMAGED;
    } else if (tag == 'W' || tag == 'F') {
        unsigned limit = tag == 'W' ? HOOF_WARDROBE_CLASSIC : HOOF_WARDROBE_COUNT;
        memcpy(saved.wardrobe,in+FLAGS_AT+2,sizeof saved.wardrobe);
        unsigned combined = saved.wardrobe[0] | saved.wardrobe[1];
        if (combined >= limit) return HOOF_RECORD_UNKNOWN;
        if (!combined || (tag == 'F' && combined < HOOF_WARDROBE_CLASSIC)) return HOOF_RECORD_DAMAGED;
    } else {
        for (i = FLAGS_AT + 1; i < IDS_AT; ++i) if (in[i]) return HOOF_RECORD_UNKNOWN;
    }
    if (!memcmp(in + EXT_AT, "HFXT", 4)) return read_town_record(s, in, tag, 0);
    if (!memcmp(in + EXT_AT, "HFXU", 4)) return read_town_record(s, in, tag, 1);
    int watch_format = !memcmp(in + EXT_AT, "HFX2", 4);
    int drum_format = !memcmp(in + EXT_AT, "HFX3", 4);
    int quiet_format = !memcmp(in + EXT_AT, "HFXQ", 4);
    int bell_format = quiet_format || !memcmp(in + EXT_AT, "HFX8", 4);
    int call_format = bell_format || !memcmp(in + EXT_AT, "HFX7", 4);
    int plate_format = call_format || !memcmp(in + EXT_AT, "HFX6", 4);
    int relief_format = plate_format || !memcmp(in + EXT_AT, "HFX5", 4);
    int extended = relief_format || !memcmp(in + EXT_AT, "HFX4", 4);
    hoof_score_new(&saved.score);
    if (extended || drum_format || watch_format || !memcmp(in + EXT_AT, "HFX1", 4)) {
        size_t score_size = (extended || drum_format) ? sizeof saved.score : BASE_SCORE_SIZE;
        saved.watch_signature = in[SCORE_AT - 1];
        if ((extended || watch_format) && !saved.watch_signature) return HOOF_RECORD_DAMAGED;
        if (!extended && !watch_format && !drum_format && saved.watch_signature) return HOOF_RECORD_UNKNOWN;
        memcpy(saved.field_signatures, in + SIGNATURES_AT, sizeof saved.field_signatures);
        memcpy(&saved.score, in + SCORE_AT, score_size);
        i = SCORE_AT + score_size;
        if (extended) {
            saved.watch_confirmed = in[CONFIRM_AT];
            ++i;
        }
        if (relief_format) {
            saved.relief.stage = in[RELIEF_AT];
            saved.relief.courier = in[RELIEF_AT+1];
            saved.relief.filer = in[RELIEF_AT+2];
            if (!saved.relief.stage) return HOOF_RECORD_DAMAGED;
            i += 3;
        }
        if (plate_format) {
            saved.plates.stage = in[PLATES_AT];
            if (!saved.plates.stage) return HOOF_RECORD_DAMAGED;
            memcpy(saved.plates.photographer, in + PLATES_AT + 1, 4);
            saved.plates.analyst = in[PLATES_AT + 5];
            saved.plates.poster = in[PLATES_AT + 6];
            saved.plates.baseline_day = read_le(in + PLATES_AT + 7, 4);
            i += 11;
        }
        if (call_format) {
            memcpy(&saved.call,in + CALL_AT,sizeof saved.call);
            if (quiet_format) {
                saved.quiet.proposer = saved.call.stage >> 6;
                saved.quiet.stage = (saved.call.stage >> 3) & 7u;
                saved.call.stage &= 7u;
                if (saved.quiet.stage > HOOF_QUIET_LISTEN) return HOOF_RECORD_UNKNOWN;
                if (!saved.quiet.stage) return HOOF_RECORD_DAMAGED;
            }
            if (saved.call.stage > HOOF_BELL_CLEAR) return HOOF_RECORD_UNKNOWN;
            if (!saved.call.stage || bell_format != (saved.call.stage >= HOOF_BELL_WAITING))
                return HOOF_RECORD_DAMAGED;
            i += sizeof saved.call;
        }
    } else {
        i = EXT_AT;
    }
    for (; i < CRC_AT; ++i) if (in[i]) return HOOF_RECORD_UNKNOWN;
    if (!hoof_score_valid(&saved.score,saved.watch_signature) ||
        !(tag=='P' ? decode_profile_world(&saved,in) :
          hoof_world_decode(&saved.world,saved.people,HOOF_SLICE_PEOPLE,in+WORLD_AT,WORLD_SIZE))) return HOOF_RECORD_DAMAGED;
    saved.x = (uint16_t)read_le(in + X_AT, 2);
    saved.y = (uint16_t)read_le(in + Y_AT, 2);
    saved.flags = in[FLAGS_AT];
    saved.site = read_le(in + IDS_AT, 4);
    saved.collector = read_le(in + IDS_AT + 4, 4);
    saved.custodian = read_le(in + IDS_AT + 8, 4);
    saved.analyst = read_le(in + IDS_AT + 12, 4);
    if (!slice_links(&saved)) return HOOF_RECORD_DAMAGED;
    *s = saved;
    return HOOF_RECORD_VALID;
}

int hoof_slice_decode(HoofSlice *s, const uint8_t *in, size_t size)
{
    return hoof_slice_read_record(s, in, size) == HOOF_RECORD_VALID;
}
