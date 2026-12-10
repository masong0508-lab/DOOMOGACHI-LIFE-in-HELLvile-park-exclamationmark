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
    "#==H===============L===#",
    "#......................#",
    "#......~~~~............#",
    "#......~~~~............#",
    "########################"
};
static const uint16_t places[HOOF_PLACES][2] = {
    {224, 864}, {1056, 352}, {1184, 352}, {1120, 416}, {1248, 864}, {0,0}, {640,736}
};

char hoof_slice_tile(unsigned x, unsigned y)
{
    if (x >= HOOF_SLICE_W || y >= HOOF_SLICE_H) return '#';
    return district[y][x];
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
int hoof_slice_ground(int x, int y)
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
    return t != '#' && t != '~';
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
    if (!hoof_relief_valid(&s->relief,s->watch_confirmed) ||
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
    if (s->world.home.materials != (kit ? 6u : 20u) ||
        r->work[HOOF_SURVEY] != survey * WORK || r->work[HOOF_ARCHIVE] != archive * WORK ||
        r->stock != (kit ? KIT_STOCK : 0u) - 2u * (survey + archive) ||
        (r->event != 0) != kit || r->event < (unsigned)kit + survey + archive ||
        s->world.home.day > c->serial) return 0;
    for (i = HOOF_IMAGING; i < HOOF_PROJECTS; ++i) if (r->work[i]) return 0;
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
    return s && slice_links(s) && hoof_score_valid(&s->score,s->watch_signature) && hoof_world_valid(&s->world, s->people, HOOF_SLICE_PEOPLE);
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

int hoof_slice_act(HoofSlice *s, HoofSliceAction action, uint32_t event)
{
    HoofCampaign *c;
    HoofHome *home;
    HoofSlicePlace p;
    if (!s || (unsigned)action > HOOF_ACT_BULK_SHOP || event <= s->world.campaign.serial ||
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
        unsigned plan = action == HOOF_ACT_SUPPER ? HOOF_HOME_PLAN_SUPPER :
                        action == HOOF_ACT_CARE ? HOOF_HOME_PLAN_CARE :
                        action == HOOF_ACT_SHOP ? HOOF_HOME_PLAN_SHOP :
                        action == HOOF_ACT_WORK_PRACTICE ? HOOF_HOME_PLAN_WORK_PRACTICE :
                        action == HOOF_ACT_SHIFT ? HOOF_HOME_PLAN_SHIFT :
                        action == HOOF_ACT_LEARN ? HOOF_HOME_PLAN_LEARN :
                        action == HOOF_ACT_PERSONAL_CARE ? HOOF_HOME_PLAN_PERSONAL_CARE :
                        action == HOOF_ACT_OUTING ? HOOF_HOME_PLAN_OUTING :
                        action == HOOF_ACT_BULK_SHOP ? HOOF_HOME_PLAN_BULK_SHOP : HOOF_HOME_PLAN_ROUTINE;
        if (action != HOOF_ACT_REST && s->relief.stage != HOOF_RELIEF_FILED) return 0;
        int visiting = (p==HOOF_PLACE_MARKET && (action==HOOF_ACT_SHOP||action==HOOF_ACT_BULK_SHOP)) ||
                       (p==HOOF_PLACE_LAB && (action==HOOF_ACT_SHIFT||action==HOOF_ACT_WORK_PRACTICE));
        if ((!visiting && p!=HOOF_PLACE_HOME) || (action==HOOF_ACT_SHIFT && p!=HOOF_PLACE_LAB) ||
            (action==HOOF_ACT_BULK_SHOP && p!=HOOF_PLACE_MARKET)) return 0;
        /* Offsite shopping/work is a real featured activity for the visitor.
         * Stage participation privately, then retain their actual location;
         * the other resident follows the ordinary home routine. */
        HoofHome proposed=*home;
        uint8_t presence=proposed.members[c->life.actor].flags;
        if(visiting) proposed.members[c->life.actor].flags|=HOOF_HOME_PRESENT;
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
 * HFX5 adds the relief stage, courier and filer after the confirmation byte. */
enum { WORLD_AT = 4, WORLD_SIZE = 432, X_AT = WORLD_AT + WORLD_SIZE,
       Y_AT = X_AT + 2, FLAGS_AT = Y_AT + 2, IDS_AT = FLAGS_AT + 4,
       EXT_AT = IDS_AT + 16, SIGNATURES_AT = EXT_AT + 4, SCORE_AT = EXT_AT + 8,
       BASE_SCORE_SIZE = 16, CONFIRM_AT = SCORE_AT + BASE_SCORE_SIZE + HOOF_LINES,
       RELIEF_AT = CONFIRM_AT + 1, CRC_AT = HOOF_SLICE_WIRE - 4 };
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

int hoof_slice_encode(const HoofSlice *s, uint32_t generation, uint8_t *out, size_t size)
{
    HoofWorld w;
    if (!s || !out || size != HOOF_SLICE_WIRE || !generation ||
        !slice_links(s) || !hoof_score_valid(&s->score,s->watch_signature)) return 0;
    w = s->world;
    w.generation = generation;
    if (!hoof_world_encode(&w, s->people, HOOF_SLICE_PEOPLE, out + WORLD_AT, WORLD_SIZE)) return 0;
    memcpy(out, "HFS1", 4);
    memset(out + X_AT, 0, CRC_AT - X_AT);
    write_le(out + X_AT, s->x, 2);
    write_le(out + Y_AT, s->y, 2);
    out[FLAGS_AT] = s->flags;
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
    memcpy(out + EXT_AT, tag, 4);
    out[SCORE_AT - 1] = s->watch_signature;
    memcpy(out + SIGNATURES_AT, s->field_signatures, sizeof s->field_signatures);
    memcpy(out + SCORE_AT, &s->score, score_size);
    write_le(out + CRC_AT, checksum(out, CRC_AT), 4);
    return 1;
}

HoofRecordStatus hoof_slice_read_record(HoofSlice *s, const uint8_t *in, size_t size)
{
    HoofSlice saved = {0};
    size_t i;
    if (!s || !in || size != HOOF_SLICE_WIRE ||
        read_le(in + CRC_AT, 4) != checksum(in, CRC_AT)) return HOOF_RECORD_DAMAGED;
    if (memcmp(in, "HFS1", 4) || memcmp(in + WORLD_AT, "HFW1", 4)) return HOOF_RECORD_UNKNOWN;
    for (i = FLAGS_AT + 1; i < IDS_AT; ++i) if (in[i]) return HOOF_RECORD_UNKNOWN;
    int watch_format = !memcmp(in + EXT_AT, "HFX2", 4);
    int drum_format = !memcmp(in + EXT_AT, "HFX3", 4);
    int relief_format = !memcmp(in + EXT_AT, "HFX5", 4);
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
    } else {
        i = EXT_AT;
    }
    for (; i < CRC_AT; ++i) if (in[i]) return HOOF_RECORD_UNKNOWN;
    if (!hoof_score_valid(&saved.score,saved.watch_signature) ||
        !hoof_world_decode(&saved.world, saved.people, HOOF_SLICE_PEOPLE,
                           in + WORLD_AT, WORLD_SIZE)) return HOOF_RECORD_DAMAGED;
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
