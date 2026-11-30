/* Hoof's opening field study. Controller actions enter the same portable
 * model as a host journey, and the renderer consumes its collision map. */
#include "game.h"
#include "slice.h"
#include "park_view.h"
#include "slice_save.h"
#include "hoof_platform.h"
#include "doomo/input.h"
#include "doomo/palette.h"
#include "doomo/portrait.h"
#include "doomo/textures.h"

#define INK PAL_RAMP(RAMP_SKY, 1)
#define PAPER PAL_UI_CREAM
#define GOLD PAL_RAMP(RAMP_CANDY, 6)
#define TEAL PAL_RAMP(RAMP_MINT, 2)
#define MINT PAL_RAMP(RAMP_MINT, 6)
#define DONE(a) ((game.flags & (1u << (a))) != 0)

enum Page { TITLE, FIELD, NOTEBOOK, FINISHED };
static enum Page page;
static HoofSlice game;
static uint32_t previous;
static int load_status, facing, stride;
static const char *notice;
static unsigned notice_ticks;
/* The two named residents have fixed looks. Build their walk cycles at
 * startup so even the first step in a new direction draws in one frame. */
static uint8_t body_pixels[HOOF_SLICE_PEOPLE * 4 * 4][BODYSPR_W * BODYSPR_H];
static DoomoImage bodies[HOOF_SLICE_PEOPLE * 4 * 4];
static const DoomoMapDef district = {
    .name = "United Park", .w = HOOF_SLICE_W, .h = HOOF_SLICE_H,
    .kind = MAP_OVERWORLD, .sky = SKY_PASTEL_DAY, .ambient = 15,
    .cells = doomo_map.cells
};
static const char *const residents[] = { "Riley", "Jules" };
static const char *const markers[] = { "home", "edge", "soil", "sample", "lab", "district" };
static const char *const places[] = { "HOME", "WEST RIM", "EAST SOIL", "SAMPLE SITE", "PARK LAB", "UNITED PARK" };
static const char *const actions[] = {
    "kit", "edge", "soil", "collect", "deliver", "compare", "seal", "report", "switch", "rest"
};
static const char *const activities[] = {
    "Pack kit (14 materials)", "Trace west rim", "Inspect east soil", "Collect specimen",
    "Deliver specimen", "Compare grains", "Seal specimen", "File report"
};
static const char *const objectives[] = {
    "Prepare a kit at home", "Trace the west rim", "Inspect the east soil", "Collect at the south peg",
    "Deliver to Park Lab", "Compare grains at lab", "Seal the lab specimen", "File the lab report"
};
static int overview;

static uint32_t actor(void) { return game.world.campaign.life.actor; }

static const char *resident(uint32_t id)
{
    return id < HOOF_SLICE_PEOPLE ? residents[id] : "--";
}

static void log_state(void)
{
    const HoofResearch *r = &game.world.campaign.research;
    hoof_platform_logf("Hoof: state gen=%u actor=%u flags=%02x x=%u y=%u survey=%u archive=%u stock=%u",
             game.world.generation, actor(), (unsigned)game.flags, (unsigned)game.x, (unsigned)game.y,
             (unsigned)r->work[HOOF_SURVEY], (unsigned)r->work[HOOF_ARCHIVE], (unsigned)r->stock);
    hoof_platform_logf("Hoof: record site=%u collector=%u custodian=%u analyst=%u",
             game.site, game.collector, game.custodian, game.analyst);
}

static void tell(const char *message)
{
    notice = message;
    notice_ticks = 75;
}

static int next_action(void)
{
    int a;
    for (a = 0; a <= HOOF_ACT_REPORT; ++a)
        if (!DONE(a)) break;
    return a;
}

static void make_district(void)
{
    unsigned x, y;
    /* Assemble the overview in its existing engine cell buffer. */
    doomo_map.def = &district;
    doomo_map.w = district.w;
    doomo_map.h = district.h;
    doomo_map.kind = district.kind;
    doomo_map.sky = district.sky;
    doomo_map.ambient = district.ambient;
    for (y = 0; y < district.h; ++y) {
        for (x = 0; x < district.w; ++x) {
            char tile = hoof_slice_tile(x, y);
            DoomoCell c = { .floor_tex = TEX_GRASS, .ceil_tex = DOOMO_TEX_SKY, .ceil_h = 8, .light = 15 };
            if (tile == '#') {
                if (y >= 11 && y <= 12 && x >= 2 && x <= 4) {
                    c.wall = TEX_APARTMENT_FRONT; c.floor_tex = TEX_ROOF_TILES;
                } else if (y >= 11 && y <= 12 && x >= 19 && x <= 21) {
                    c.wall = TEX_WORKSHOP_FRONT; c.floor_tex = TEX_TILE_FLOOR;
                } else {
                    c.wall = TEX_HEDGE; c.floor_tex = TEX_HEDGE;
                }
            } else if (tile == '~') {
                c.floor_tex = TEX_WATER; c.flags = CELL_WATER;
            } else if (tile == ',' || tile == 'E' || tile == 'O' || tile == 'S') {
                c.floor_tex = TEX_SAND;
            } else if (tile == ':') {
                c.floor_tex = TEX_COBBLE;
            } else if (tile == '=' || tile == 'H' || tile == 'L') {
                c.floor_tex = TEX_PATH;
            } else if ((x * 7 + y * 13) % 11 == 0) {
                c.floor_tex = TEX_FLOWERS;
            }
            doomo_map.cells[y * district.w + x] = c;
        }
    }
}

/* Pixel survey plate, a pair of tapered impressions. The dark upper lip,
 * compressed soil and sunlit lower edge also appear in the field itself. */
enum { A = PAL_RAMP(RAMP_WOOD, 2), B = PAL_RAMP(RAMP_WOOD, 3),
       C = PAL_RAMP(RAMP_PEACH, 4), D = PAL_RAMP(RAMP_WOOD, 1),
       E = PAL_RAMP(RAMP_CANDY, 6) };
static const uint8_t imprint_pixels[15][26] = {
    {0,0,0,0,0,0,0,0,D,A,0,0,0,0,0,0,0,A,D,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,D,B,A,A,0,0,0,0,0,A,A,B,D,0,0,0,0,0,0},
    {0,0,0,0,0,0,D,B,B,B,A,A,0,0,0,A,A,B,B,C,D,0,0,0,0,0},
    {0,0,0,0,0,D,B,B,C,B,B,A,0,0,0,A,B,B,C,C,C,D,0,0,0,0},
    {0,0,0,0,D,B,B,C,C,C,B,B,A,0,A,B,B,C,C,C,B,D,0,0,0,0},
    {0,0,0,D,B,B,C,C,C,C,C,B,A,0,A,B,C,C,C,C,B,C,D,0,0,0},
    {0,0,0,D,B,C,C,C,C,C,C,B,A,0,A,B,C,C,C,C,B,C,D,0,0,0},
    {0,0,D,B,C,C,C,C,C,C,C,B,A,0,A,B,C,C,C,C,C,B,C,D,0,0},
    {0,0,D,B,C,C,E,C,C,C,C,B,A,0,A,B,C,C,C,C,C,B,C,D,0,0},
    {0,0,D,B,C,E,C,C,C,C,B,A,0,0,0,A,B,C,C,C,C,B,C,D,0,0},
    {0,0,D,B,C,E,C,C,C,B,A,0,0,0,0,0,A,B,C,C,C,B,C,D,0,0},
    {0,0,D,B,C,C,C,B,A,A,0,0,0,0,0,0,A,B,C,C,C,B,C,D,0,0},
    {0,0,0,D,B,B,B,A,A,E,0,0,0,0,0,0,0,A,B,B,B,C,D,0,0,0},
    {0,0,0,0,D,A,A,E,E,0,0,0,0,0,0,0,0,0,A,A,C,E,0,0,0,0},
    {0,0,0,0,0,E,E,0,0,0,0,0,0,0,0,0,0,0,0,0,E,0,0,0,0,0},
};
static const DoomoImage imprint = {26, 15, &imprint_pixels[0][0], 1};

static void prepare_resident(int id)
{
    DoomoLook look = {
        .species = SPECIES_FOXKIN, .height = 8, .build = 8, .head_size = 9, .eye_style = EYE_ROUND,
        .eye_size = 8, .eye_height = 8, .eye_spacing = 8, .eye_count = 2, .eye_color = PAINT_JET,
        .skin = SKIN_TAN, .hair_style = HAIR_SHORT, .hair_color = PAINT_RUST, .hair_highlight = LOOK_NO_COLOR,
        .ears = EARS_FOX, .tail = TAIL_FOX, .top = TOP_HOODIE, .top_color = PAINT_TEAL,
        .bottom = BOTTOM_PANTS, .bottom_color = PAINT_NAVY
    };
    if (id == 1) {
        look.species = SPECIES_BUNNYKIN; look.ears = EARS_BUNNY; look.tail = TAIL_BUNNY;
        look.skin = SKIN_BROWN; look.hair_style = HAIR_BOB; look.hair_color = PAINT_CHARCOAL;
        look.top_color = PAINT_TANGERINE;
    }
    for (int dir = 0; dir < 4; ++dir) {
        for (int phase = 0; phase < 4; ++phase) {
            int key = (id * 4 + dir) * 4 + phase;
            bodyspr_render(&look, RES_ALIVE, dir, phase, body_pixels[key]);
            bodies[key] = (DoomoImage){BODYSPR_W, BODYSPR_H, body_pixels[key], doomo_image_new_uid()};
        }
    }
}

static void number(int x, int y, unsigned n, uint8_t color)
{
    char buf[11];
    unsigned i = sizeof(buf) - 1;
    buf[i] = 0;
    do { buf[--i] = (char)('0' + n % 10); n /= 10; } while (n);
    plat_text(x, y, buf + i, color);
}

static void title_text(int x, int y, uint8_t color)
{
    plat_text(x, y, "BOREagotchi TIME!", color);
    plat_text(x, y + 12, "at the EDGE of the", color);
    plat_text(x, y + 24, "UNIVERSE'S HOOF...", color);
}

static const char *load_error(void)
{
    if (load_status == HOOF_SAVE_FOREIGN) return "Different game's save found.";
    if (load_status == HOOF_SAVE_CORRUPT) return "No intact Hoof save bank.";
    return "Save storage unavailable.";
}

static void cover(void)
{
    int done = page == FINISHED;
    plat_clear(INK);
    plat_rect(0, 0, 240, 5, MINT);
    plat_text(12, 13, "UNITED PARK   /   FIELD STUDIES", MINT);
    plat_rect(8, 29, 224, 63, PAPER);
    plat_rect(13, 35, 2, 49, GOLD);
    title_text(21, 40, INK);
    plat_rect(151, 35, 74, 50, PAL_RAMP(RAMP_PEACH, 5));
    plat_image(161, 45, &imprint, 2, 0, 0);
    plat_text(12, 103, done ? "PLAYABLE SLICE COMPLETE" : "PLAYABLE SLICE  /  FIRST IMPRESSION", GOLD);
    if (done) {
        plat_text(12, 119, notice_ticks ? notice : "Report filed in the shared archive.", PAPER);
        plat_text(12, 141, "A Field    B Field    START Save", MINT);
    } else if (load_status < 0) {
        plat_text(12, 119, load_error(), PAPER);
        plat_text(12, 141, load_status == HOOF_SAVE_IO ? "A Retry  B Play without saving" : "Storage protected.  A Retry", MINT);
    } else {
        plat_text(12, 119, "A strange track in the park soil.", PAPER);
        plat_text(12, 141, load_status ? "A Continue fieldwork" : "A Begin fieldwork", MINT);
    }
}

static void notebook(void)
{
    const HoofResearch *r = &game.world.campaign.research;
    int archived = DONE(HOOF_ACT_DELIVER);
    const char *holder = archived ? "Park Lab" : resident(game.custodian);
    plat_clear(PAPER);
    plat_rect(0, 0, 240, 24, INK);
    plat_text(8, 8, "SHARED FIELD NOTEBOOK", PAPER);
    plat_text(188, 8, resident(actor()), MINT);
    plat_text(8, 30, "SPECIMEN", TEAL);
    plat_text(8, 43, "Site", INK);
    plat_text(80, 43, game.site == HOOF_NONE ? "--" : "South peg / United Park", INK);
    plat_text(8, 54, "Collector", INK); plat_text(80, 54, resident(game.collector), INK);
    plat_text(8, 65, "Custody", INK); plat_text(80, 65, holder, INK);
    plat_text(8, 76, "Analyst", INK); plat_text(80, 76, resident(game.analyst), INK);
    plat_rect(8, 88, 224, 1, TEAL);
    plat_text(8, 94, "Survey", INK); number(50, 94, r->work[HOOF_SURVEY], INK); plat_text(65, 94, "/60", INK);
    plat_text(118, 94, "Archive", INK); number(168, 94, r->work[HOOF_ARCHIVE], INK); plat_text(183, 94, "/80", INK);
    plat_text(8, 107, "Lab supplies", TEAL); number(90, 107, r->stock, INK);
    plat_text(132, 107, "Home day", TEAL); number(192, 107, game.world.home.day, INK);
    plat_text(8, 121, "Funds", INK); number(43, 121, game.world.home.funds, INK);
    plat_text(94, 121, "Food", INK); number(121, 121, game.world.home.food, INK);
    plat_text(150, 121, "Materials", INK); number(208, 121, game.world.home.materials, INK);
    plat_rect(0, 139, 240, 21, INK);
    plat_text(8, 146, notice_ticks ? notice : "B Close notebook       START Save", PAPER);
}

static int contextual(HoofSlicePlace p)
{
    if (p == HOOF_PLACE_HOME) return HOOF_ACT_KIT;
    if (p == HOOF_PLACE_EDGE) return HOOF_ACT_EDGE;
    if (p == HOOF_PLACE_SOIL) return HOOF_ACT_SOIL;
    if (p == HOOF_PLACE_SAMPLE) return HOOF_ACT_COLLECT;
    if (p == HOOF_PLACE_LAB) {
        for (int a = HOOF_ACT_DELIVER; a <= HOOF_ACT_REPORT; ++a)
            if (!DONE(a)) return a;
        return HOOF_ACT_REPORT;
    }
    return -1;
}

static const char *direction(int a)
{
    static const char *const compass[3][3] = {
        { "NW", "N", "NE" }, { "W", "HERE", "E" }, { "SW", "S", "SE" }
    };
    int p = a < HOOF_ACT_DELIVER ? a : HOOF_PLACE_LAB;
    int x, y;
    hoof_slice_anchor((HoofSlicePlace)p, &x, &y);
    int dx = x - game.x, dy = y - game.y;
    if (hoof_slice_near(&game) == (HoofSlicePlace)p) return "HERE";
    return compass[1 + (dy > 0) - (dy < 0)][1 + (dx > 0) - (dx < 0)];
}

static void field_map(const DoomoImage *body)
{
    int cx = DOOMO_CLAMP((int)game.x, 480, HOOF_SLICE_W * 64 - 480);
    int cy = DOOMO_CLAMP((int)game.y, 224, HOOF_SLICE_H * 64 - 224);
    DoomoOverworldView view = {
        .map = &doomo_map, .cx = cx * FIX_ONE, .cy = cy * FIX_ONE, .daylight = 15,
        .time = (uint16_t)hoof_platform_ticks()
    };
    int scrollx = (cx / 4 - 120) & ~1, scrolly = cy / 4 - 80;
    hoof_ground_draw(&view);
    /* The track and its three survey pegs lie on the ground, always behind
     * the walker. The rim / soil markers flank the toes; sample is downhill. */
    int west, east, rim_y;
    hoof_slice_anchor(HOOF_PLACE_EDGE, &west, &rim_y);
    hoof_slice_anchor(HOOF_PLACE_SOIL, &east, &rim_y);
    plat_image((west + east) / 8 - scrollx - 13, rim_y / 4 - scrolly - 8, &imprint, 1, 0, 0);
    for (int i = HOOF_PLACE_EDGE; i <= HOOF_PLACE_SAMPLE; ++i) {
        int x, y;
        hoof_slice_anchor((HoofSlicePlace)i, &x, &y);
        int px = x / 4 - scrollx, py = y / 4 - scrolly;
        plat_rect(px - 1, py - 4, 2, 5, INK);
        plat_rect(px, py - 5, 4, 3, i == HOOF_PLACE_SAMPLE ? MINT : GOLD);
    }
    int px = game.x / 4 - scrollx, py = game.y / 4 - scrolly;
    plat_rect(px - 4, py - 1, 8, 2, PAL_RAMP(RAMP_GRASS, 1));
    plat_image(px - BODYSPR_W / 2, py - BODYSPR_H, body, 1, 0, 0);
}

static void field(void)
{
    int action = next_action();
    HoofSlicePlace p = hoof_slice_near(&game);
    const DoomoImage *body = &bodies[(actor() * 4 + facing) * 4 + ((stride / 8) & 3)];
    if (overview) field_map(body);
    else hoof_park_view(game.x, game.y, body);
    plat_rect(0, 0, 240, 15, INK);
    plat_text(6, 4, places[p], MINT);
    plat_text(122, 4, resident(actor()), PAPER);
    plat_text(169, 4, "B Notebook", PAPER);
    plat_rect(0, 124, 240, 36, INK);
    plat_rect(0, 124, 240, 1, MINT);
    if (action <= HOOF_ACT_REPORT) {
        plat_text(5, 129, "NEXT", GOLD);
        plat_text(35, 129, objectives[action], PAPER);
        plat_text(208, 129, direction(action), MINT);
    } else {
        plat_text(5, 129, "Report filed in the shared archive.", GOLD);
    }
    int context = contextual(p);
    if (notice_ticks) {
        plat_text(5, 140, notice, MINT);
    } else if (context >= 0 && !DONE(context)) {
        plat_text(5, 140, "A", MINT); plat_text(17, 140, activities[context], PAPER);
    } else {
        plat_text(5, 140, p == HOOF_PLACE_HOME ? "Household field station" : "D-pad Walk", PAPER);
    }
    plat_text(5, 151, p == HOOF_PLACE_HOME ? "L Switch  R Rest  START Save" : "START Save", PAPER);
    plat_text(186, 151, overview ? "SEL 3D" : "SEL Map", MINT);
}

static const char *rejection(int a, HoofSlicePlace p)
{
    if (a == HOOF_ACT_SWITCH && game.custodian != HOOF_NONE) return "Deliver your sample before switching.";
    if ((a == HOOF_ACT_SWITCH || a == HOOF_ACT_REST) && p != HOOF_PLACE_HOME) return "Return home for this activity.";
    if (a < HOOF_ACT_SWITCH && DONE(a)) return "Already entered in the notebook.";
    if (!DONE(HOOF_ACT_KIT)) return a == HOOF_ACT_KIT ? "Kit needs 14 household materials." : "Prepare your survey kit at home.";
    if (a == HOOF_ACT_COLLECT) return "Inspect both the rim and soil first.";
    if (a == HOOF_ACT_DELIVER) return "Bring the specimen to this lab.";
    return "Activity unavailable. Check notebook.";
}

static void perform(int a, HoofSlicePlace p)
{
    static const char *const outcome[] = {
        "Kit ready. Follow the east path.", "Rim traced in the notebook.", "Soil layers noted.",
        "Specimen secured in your kit.", "Lab custody recorded.", "Soil grains compared.",
        "Specimen sealed.", "Report filed.", "Resident switched.", "One household day has passed."
    };
    if (a < 0) { tell("Walk up to a survey peg or station."); return; }
    if (!hoof_slice_act(&game, (HoofSliceAction)a, game.world.campaign.serial + 1)) {
        tell(rejection(a, p));
        hoof_platform_logf("Hoof: %s rejected: %s", actions[a], notice);
        return;
    }
    tell(outcome[a]);
    hoof_platform_logf("Hoof: %s ok", actions[a]);
    log_state();
    if (a == HOOF_ACT_REPORT) { page = FINISHED; notice_ticks = 0; }
}

static void save(void)
{
    if (load_status >= 0 && hoof_platform_save(&game)) {
        tell("Fieldwork saved.");
        hoof_platform_log("Hoof: save ok");
        log_state();
    } else {
        tell("Save failed. Progress is in memory.");
        hoof_platform_log("Hoof: save rejected");
    }
    hoof_platform_stack("save");
}

static void load(void)
{
    load_status = hoof_platform_load(&game);
    if (load_status == HOOF_SAVE_EMPTY) hoof_slice_new(&game);
    hoof_platform_logf("Hoof: title load=%d", load_status);
    hoof_platform_stack("load");
}

void hoof_game_init(void)
{
    palette_init();
    textures_init();
    make_district();
    for (unsigned i = 0; i < HOOF_SLICE_PEOPLE; ++i) prepare_resident(i);
    hoof_park_prepare();
    load();
}

static void walk(uint32_t pad)
{
    int dx = 0, dy = 0;
    if (pad & BTN_UP) { dy = -4; facing = 3; }
    else if (pad & BTN_DOWN) { dy = 4; facing = 0; }
    else if (pad & BTN_LEFT) { dx = -4; facing = 1; }
    else if (pad & BTN_RIGHT) { dx = 4; facing = 2; }
    if ((dx || dy) && hoof_slice_move(&game, dx, dy)) stride = (stride + 1) & 31;
    else stride = 0;
}

void hoof_game_frame(uint32_t buttons)
{
    uint32_t pressed = buttons & ~previous;
    previous = buttons;
    if (notice_ticks) --notice_ticks;
    if (page == TITLE) {
        if (load_status < 0) {
            if (pressed & BTN_START) save();
            if (pressed & BTN_A) load();
            else if (load_status == HOOF_SAVE_IO && (pressed & BTN_B)) {
                hoof_slice_new(&game);
                page = FIELD;
                tell("Playing without saving.");
                hoof_platform_log("Hoof: guest fieldwork");
            }
        } else if (pressed & (BTN_START | BTN_A)) {
            page = FIELD;
            hoof_platform_logf("Hoof: enter %s", markers[hoof_slice_near(&game)]);
            log_state();
        }
    } else if (pressed & BTN_START) {
        save();
    } else if (page == FINISHED) {
        if (pressed & (BTN_A | BTN_B)) { page = FIELD; notice_ticks = 0; }
    } else if (pressed & BTN_B) {
        page = page == FIELD ? NOTEBOOK : FIELD;
        notice_ticks = 0;
        if (page == NOTEBOOK) { hoof_platform_log("Hoof: notebook"); log_state(); }
    } else if (page == FIELD) {
        HoofSlicePlace p = hoof_slice_near(&game);
        if (pressed & BTN_SELECT) overview = !overview;
        else if (pressed & BTN_A) perform(contextual(p), p);
        else if (pressed & BTN_L) perform(HOOF_ACT_SWITCH, p);
        else if (pressed & BTN_R) perform(HOOF_ACT_REST, p);
        else walk(buttons);
    }
    if (plat_draw_skipped()) return;
    if (page == FIELD) field();
    else if (page == NOTEBOOK) notebook();
    else cover();
}
