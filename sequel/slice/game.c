/* Hoof's opening field study. Controller actions enter the same portable
 * model as a host journey, and the renderer consumes its collision map. */
#include "game.h"
#ifdef DOOMO_PLATFORM_GBA
#include "iwram_ovl.h"
#include "gba_plat.h"
#endif
#include "controls.h"
#include "studio.h"
#include "slice.h"
#include "relief_story.h"
#include "home_day.h"
#include "park_view.h"
#include "park_camera.h"
#include "peg_watch.h"
#include "slice_save.h"
#include "hoof_platform.h"
#include "doomo/input.h"
#include "doomo/palette.h"
#include "doomo/portrait.h"
#include "doomo/textures.h"
#include "doomo/look_fields.h"
#include "doomo/part_meta.h"
#include "doomo/gene.h"
#include "voice.h"
#include <string.h>

#define INK PAL_RAMP(RAMP_SKY, 1)
#define PAPER PAL_UI_CREAM
#define GOLD PAL_RAMP(RAMP_CANDY, 6)
#define TEAL PAL_RAMP(RAMP_MINT, 2)
#define MINT PAL_RAMP(RAMP_MINT, 6)
#define DONE(a) ((game.flags & (1u << (a))) != 0)

/* Whole-screen menu pages. The PS1 disc is near its memory floor
 * (docs/PS1.md), so it builds them for size; field code stays fast. */
#ifdef HOOF_PS1_GPU_FIELD
#define HOOF_MENU __attribute__((cold, noinline))
#else
#define HOOF_MENU
#endif
enum Page { TITLE, FIELD, NOTEBOOK, FINISHED, STUDIO, PEG_WATCH, RELIEF_SCENE, HOME_DAY, HOME_PREVIEW, PLATE_SCENE, NIGHT_CALL, BELL_WATCH, WARDROBE, CREATOR, PARK_ARCADE, QUIET_BEAT };
static enum Page page;
static enum Page studio_return;
static HoofCaseStep plate_step;
static unsigned plate_choice;
static struct {
    uint8_t answer[HOOF_BEATS];
    unsigned entered, sound_beat, sound_tick;
    enum { SLIP_QUIET, SLIP_HEAR, SLIP_ESCORT, SLIP_REPLY } replay;
} slip;
static HoofSlice game;
static HoofReliefScene relief_scene;
static HoofHomeScene home_scene;     /* 12 bytes of transient menu state, no save fields */
/* Computed only when requested, using a private copy of the real day action.
 * Drawing or saving this page never advances the live household. */
static HoofHome home_preview;
static int home_preview_result;
static uint32_t previous, pending_presses;
static int load_status, facing, stride;
static int step_x, step_y,field_air,field_dash,field_cool;
#ifdef HOOF_TWO_REFRESHES
static int previous_lift;
static int midway(int from,int to) { return to-(to-from)/2; }
#endif
static const char *notice;
static unsigned notice_ticks;
/* Cache the two residents’ walk cycles at
 * startup so even the first step in a new direction draws in one frame. */
static uint8_t body_pixels[HOOF_SLICE_PEOPLE * 4 * 4][BODYSPR_W * BODYSPR_H];
static DoomoImage bodies[HOOF_SLICE_PEOPLE * 4 * 4];
static const DoomoMapDef district = {
    .name = "United Park", .w = HOOF_SLICE_W, .h = HOOF_SLICE_H,
    .kind = MAP_OVERWORLD, .sky = SKY_PASTEL_DAY, .ambient = 15,
    .cells = doomo_map.cells
};
static char residents[2][6] = { "Riley", "Jules" };
static const char *const markers[] = { "home", "edge", "soil", "sample", "lab", "district", "market" };
static const char *const places[] = { "HOME", "WEST RIM", "EAST SOIL", "SAMPLE SITE", "PARK LAB", "UNITED PARK", "PARK MARKET" };
static const char *const actions[] = {
    "kit", "edge", "soil", "collect", "deliver", "compare", "seal", "report", "switch", "rest", "watch", "supper", "care"
};
static const char *const activities[] = {
    "Pack kit (14 materials)", "Trace west rim", "Inspect east soil", "Collect specimen",
    "Deliver specimen", "Compare grains", "Seal specimen", "File report"
};
static const char *const objectives[] = {
    "Prepare a kit at home", "Trace the west rim", "Inspect the east soil", "Collect at the south peg",
    "Deliver to Park Lab", "Compare grains at lab", "Seal the lab specimen", "File the lab report"
};
enum NotebookPage { CASE_FILE, COLLECTION, WORK_ORDER, RELIEF_ORDER, HOUSEHOLD_NOTES, PLATE_NOTES };
static enum NotebookPage notebook_page;
static int overview;
static int walk_dir = -1, walk_quarter;
static const int8_t walk_dx[4] = {0, 4, 0, -4}, walk_dy[4] = {-4, 0, 4, 0};
static const uint8_t walk_facing[4] = {3, 2, 0, 1};   /* N E S W -> facing */

static uint32_t actor(void) { return game.world.campaign.life.actor; }

static const char *resident(uint32_t id)
{
    return id < HOOF_SLICE_PEOPLE ? residents[id] : "--";
}

/* The same words go on the peg notice and in the household's work order.
 * Older rubbings and cards have no byline, so describe the object itself. */
static const char *byline(unsigned id,const char *line)
{
    static char text[40];
    unsigned n=0;
    const char *name=resident(id);
    while (*name) text[n++]=*name++;
    text[n++]=':'; text[n++]=' ';
    while (*line && n<36) text[n++]=*line++;
    text[n]=0;
    return text;
}

static const char *witnesses(void)
{
    static char text[14];
    unsigned n=0;
    for (unsigned i=0;i<2;++i) {
        const char *name=resident(i);
        if (i) { text[n++]=' '; text[n++]='+'; text[n++]=' '; }
        while (*name) text[n++]=*name++;
    }
    text[n]=0;
    return text;
}

static const char *peg_note(HoofSliceAction a)
{
    static const char *const rim[] = {
        "Two dents. My cart would have to hop.",
        "Two dents. Level soil between them.",
        "Two dents with level soil between."
    };
    static const char *const soil[] = {
        "I flipped my card. Gold grit hung on.",
        "Sand slid off. The gold grit stayed.",
        "Gold grit clings to the tilted card."
    };
    if (!DONE(a)) return a == HOOF_ACT_EDGE ? "Take a rubbing at the west peg." :
                                              "Test the soil at the east peg.";
    uint32_t author = hoof_slice_credit(&game, a);
    const char *const *notes = a == HOOF_ACT_EDGE ? rim : soil;
    return notes[author < HOOF_SLICE_PEOPLE ? author : HOOF_SLICE_PEOPLE];
}

static const char grain_match[] = "Jar and card hold the same gold grit.";

static const char *filed_note(void)
{
    return game.analyst == 0 ? "Shovel's back on its hook. Pegs stay." :
                               "Crossed out FILL. Left CAUSE blank.";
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

static int map_district = -1;
/* The overview of one district (town.h): the park, or a town chunk. */
static void make_district(int d)
{
    unsigned x, y;
    int ox = d % HOOF_TOWN_COLS * HOOF_CHUNK_W, oy = d / HOOF_TOWN_COLS * HOOF_CHUNK_H;
    map_district = d;
    /* Assemble the overview in its existing engine cell buffer. */
    doomo_map.def = &district;
    doomo_map.w = district.w;
    doomo_map.h = district.h;
    doomo_map.kind = district.kind;
    doomo_map.sky = district.sky;
    doomo_map.ambient = district.ambient;
    for (y = 0; y < district.h; ++y) {
        for (x = 0; x < district.w; ++x) {
            char tile = hoof_slice_tile(ox + x, oy + y);
            DoomoCell c = { .floor_tex = TEX_GRASS, .ceil_tex = DOOMO_TEX_SKY, .ceil_h = 8, .light = 15 };
            if (d) {
                if (tile == '#' || tile == 'T') { c.wall = TEX_HEDGE; c.floor_tex = TEX_HEDGE; }
                else if (tile == 'B') { c.wall = TEX_SHOP_FRONT; c.floor_tex = TEX_ROOF_TILES; }
                else if (tile == '~') { c.floor_tex = TEX_WATER; c.flags = CELL_WATER; }
                else if (tile == 'w') c.floor_tex = TEX_WOOD_FLOOR;
                else if (tile == ',') c.floor_tex = TEX_SAND;
                else if (tile == ':' || tile == 'r') c.floor_tex = TEX_COBBLE;
                else if (tile == '=') c.floor_tex = TEX_PATH;
            } else if (tile == '#') {
                if (y >= 11 && y <= 12 && x >= 2 && x <= 4) {
                    c.wall = TEX_APARTMENT_FRONT; c.floor_tex = TEX_ROOF_TILES;
                } else if (y >= 11 && y <= 12 && x >= 19 && x <= 21) {
                    c.wall = TEX_WORKSHOP_FRONT; c.floor_tex = TEX_TILE_FLOOR;
                } else if (y >= 9 && y <= 10 && x >= 9 && x <= 10) {
                    c.wall = TEX_SHOP_FRONT; c.floor_tex = TEX_ROOF_TILES;
                } else {
                    c.wall = TEX_HEDGE; c.floor_tex = TEX_HEDGE;
                }
            } else if (tile == '~') {
                c.floor_tex = TEX_WATER; c.flags = CELL_WATER;
            } else if (tile == ',' || tile == 'E' || tile == 'O' || tile == 'S') {
                c.floor_tex = TEX_SAND;
            } else if (tile == ':') {
                c.floor_tex = TEX_COBBLE;
            } else if (tile == '=' || tile == 'H' || tile == 'L' || tile == 'M') {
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

static const char *const hats[] = {"Bare head","Route Visor","Porter Peak","Choir Rosette"};
static const char *const dyes[] = {"Everyday","Mint","Cherry","Grape"};
static const char *const styles[] = {"Park Hoodie","Field Jacket","Market Overalls","Choir Cape"};
static const uint8_t cloth[] = {0,PAINT_MINT,PAINT_CHERRY,PAINT_GRAPE};
static const uint8_t trim[] = {PAINT_LEMON,PAINT_NAVY,PAINT_WHITE,PAINT_ROSE};
static unsigned fitting, fitting_dir, fitting_tick;

static uint8_t fabric(int id, unsigned dye)
{
    return dye ? cloth[dye] : (id ? PAINT_TANGERINE : PAINT_TEAL);
}

static DoomoLook resident_look(int id, unsigned outfit)
{
    DoomoLook look = {
        .species = SPECIES_FOXKIN, .height = 8, .build = 8, .head_size = 9, .eye_style = EYE_ROUND,
        .eye_size = 8, .eye_height = 8, .eye_spacing = 8, .eye_count = 2, .eye_color = PAINT_JET,
        .skin = SKIN_TAN, .hair_style = HAIR_SHORT, .hair_color = PAINT_RUST, .hair_highlight = LOOK_NO_COLOR,
        .ears = EARS_FOX, .tail = TAIL_FOX, .top = TOP_HOODIE,
        .bottom = BOTTOM_PANTS, .bottom_color = PAINT_NAVY
    };
    if (id == 1) {
        look.species = SPECIES_BUNNYKIN; look.ears = EARS_BUNNY; look.tail = TAIL_BUNNY;
        look.skin = SKIN_BROWN; look.hair_style = HAIR_BOB; look.hair_color = PAINT_CHARCOAL;
    }
    static const uint8_t hat_ids[] = {HAT_NONE,HAT_ROUTE_VISOR,HAT_PORTER_PEAK,HAT_CHOIR_ROSETTE};
    unsigned dye = (outfit >> 2) & 3u;
    look.hat = hat_ids[outfit & 3u];
    look.hat_color = look.top_color = fabric(id,dye);
    look.accessory_color = trim[dye];
    switch (outfit >> 4) {
    case 1:
        look.top = TOP_LEATHER_JACKET;
        look.bottom = BOTTOM_CARGO;
        look.bottom_color = PAINT_CARAMEL;
        look.shoes = SHOES_BOOTS;
        look.shoes_color = PAINT_CHOCOLATE;
        break;
    case 2:
        look.top = TOP_OVERALLS;
        look.bottom_color = look.top_color;
        look.shoes = SHOES_CLOGS;
        look.shoes_color = PAINT_RUST;
        break;
    case 3:
        look.top = TOP_CLOAK;
        look.bottom = BOTTOM_LEGGINGS;
        look.shoes = SHOES_SLIPPERS;
        look.shoes_color = trim[dye];
        break;
    }
    return look;
}

/* Capture builds can pin the landform's seed (a header found on the
 * include path; never in the repository), as town_life.inc pins the hour. */
#if defined(__has_include)
#if __has_include("hoof_life_capture.h")
#include "hoof_life_capture.h"
#endif
#endif
#include "character.inc"
#include "crowd.inc"
static unsigned fitting_revision;

static void prepare_resident(int id, unsigned outfit)
{
    DoomoLook look;
    DoomoDeep details;
    static struct {
        DoomoLook look;
        DoomoDeep details;
        int valid;
    } painted[HOOF_SLICE_PEOPLE];
    hoof_short_name(&game.profile[id],(unsigned)id,residents[id]);
    field_look((unsigned)id,outfit,&look,&details);
    /* Names, voice, records and reloading the same outfit do not alter
     * any body pixels. Leave the platform's texture UIDs intact too. */
    if (painted[id].valid && !memcmp(&look,&painted[id].look,sizeof look) &&
        !memcmp(&details,&painted[id].details,sizeof details)) return;
    painted[id].valid=1;
    painted[id].look=look;
    painted[id].details=details;
    ++fitting_revision;
    for (int dir = 0; dir < 4; ++dir) {
        for (int phase = 0; phase < 4; ++phase) {
            int key = (id * 4 + dir) * 4 + phase;
            /* Both side views use the same yaw. The right-facing frame is
             * the finished left-facing frame flipped after outlining. */
            if (dir==2) {
                const uint8_t *left=body_pixels[key-4];
                for (int y=0;y<BODYSPR_H;++y)
                    for (int x=0;x<BODYSPR_W;++x)
                        body_pixels[key][y*BODYSPR_W+x]=left[y*BODYSPR_W+BODYSPR_W-1-x];
            } else paint_field((unsigned)id,&look,&details,dir,phase,body_pixels[key]);
            bodies[key] = (DoomoImage){BODYSPR_W, BODYSPR_H, body_pixels[key], doomo_image_new_uid()};
        }
    }
}

/* The fitting never overwrites a field pose. Build one frame on demand,
 * then reuse that walk loop until the resident, clothes or view changes. */
static const DoomoImage *fitting_pose(unsigned id)
{
    static uint8_t pixels[4][BODYSPR_W * BODYSPR_H];
    static DoomoImage poses[4];
    static unsigned cached_id, cached_outfit, cached_dir, revision, ready;
    unsigned phase = (fitting_tick / 8) & 3u;
    if (fitting == game.wardrobe[id]) return &bodies[(id*4+fitting_dir)*4+phase];
    if (revision != fitting_revision || cached_id != id || cached_outfit != fitting || cached_dir != fitting_dir) {
        ready = 0;
        cached_id = id;
        revision = fitting_revision;
        cached_outfit = fitting;
        cached_dir = fitting_dir;
    }
    if (!(ready & (1u << phase))) {
        DoomoLook look;
        DoomoDeep details;
        field_look(id,fitting,&look,&details);
        paint_field(id,&look,&details,(int)fitting_dir,(int)phase,pixels[phase]);
        poses[phase] = (DoomoImage){BODYSPR_W,BODYSPR_H,pixels[phase],doomo_image_new_uid()};
        ready |= 1u << phase;
    }
    return &poses[phase];
}

/* Twin windows onto the same park skyline. Keep the feet on the same
 * floor line so it is easy to compare the edges of the two silhouettes. */
static void fitting_window(int x, const DoomoImage *pose, int dusk)
{
    uint8_t sky = dusk ? PAL_RAMP(RAMP_VAPE,2) : PAL_RAMP(RAMP_SKY,6);
    uint8_t hill = dusk ? PAL_RAMP(RAMP_VAPE,1) : PAL_RAMP(RAMP_MINT,4);
    uint8_t floor = dusk ? PAL_RAMP(RAMP_STONE,4) : PAL_RAMP(RAMP_PEACH,6);
    uint8_t shadow = dusk ? INK : PAL_RAMP(RAMP_PEACH,4);
    plat_rect(x,28,56,85,INK);
    plat_rect(x+1,29,54,57,sky);
    plat_rect(x+42,34,7,9,GOLD);
    plat_rect(x+41,35,9,7,GOLD);
    if (dusk) {
        plat_rect(x+40,33,7,6,sky);
        plat_rect(x+41,38,5,2,sky);
        plat_rect(x+46,34,2,3,sky);
        plat_rect(x+9,48,1,1,PAPER);
        plat_rect(x+35,44,1,1,PAPER);
        plat_rect(x+49,56,1,1,PAPER);
    } else {
        plat_rect(x+6,48,13,2,PAPER);
        plat_rect(x+9,46,6,2,PAPER);
    }
    plat_rect(x+1,70,54,16,hill);
    plat_rect(x+1,65,16,5,hill);
    plat_rect(x+5,61,8,4,hill);
    plat_rect(x+41,64,14,6,hill);
    plat_rect(x+44,60,8,4,hill);
    plat_rect(x+1,81,54,31,floor);
    plat_rect(x+1,81,54,2,shadow);
    plat_rect(x+12,101,32,5,shadow);
    plat_rect(x+16,100,24,7,shadow);
    plat_text(x+7,35,dusk ? "DUSK" : "DAY",dusk ? PAPER : INK);
    plat_image(x+28-BODYSPR_W,104-2*BODYSPR_H,pose,2,0,0);
}

static HOOF_MENU void draw_wardrobe(void)
{
    unsigned id = actor(), dye = (fitting >> 2) & 3u;
    const DoomoImage *pose = fitting_pose(id);
    plat_clear(PAPER);
    plat_rect(0,0,240,22,INK);
    plat_text(8,7,"HOME WARDROBE",PAPER);
    plat_text(201,7,resident(id),MINT);
    fitting_window(7,pose,0);
    fitting_window(63,hoof_park_evening_pose(pose),1);
    plat_text(127,29,"Style",TEAL);
    plat_text(127,40,styles[fitting >> 4],INK);
    plat_text(127,55,"Headwear",TEAL);
    plat_text(127,66,hats[fitting & 3u],INK);
    plat_text(127,81,"Dye",TEAL);
    plat_text(157,81,dyes[dye],INK);
    for (unsigned i=0; i<4; ++i) {
        int x = 127 + 27*i;
        if (i == dye) plat_rect(x-2,93,26,19,INK);
        plat_rect(x,95,22,11,PAL_PAINT(fabric(id,i),1));
        plat_rect(x,106,22,4,PAL_PAINT(trim[i],1));
    }
    plat_text(8,120,"<> Hat   Up/down Dye   START Creator",INK);
    plat_rect(0,133,240,27,INK);
    plat_text(8,142,HOOF_VIEW_KEY " Style " HOOF_LINE_KEYS " Turn " HOOF_A_KEY " Wear " HOOF_B_KEY " Cancel",PAPER);
}

static void wardrobe_input(uint32_t pressed)
{
    unsigned id = actor();
    ++fitting_tick;
    if (pressed & (BTN_A|BTN_B)) {
        if ((pressed & BTN_A) && fitting != game.wardrobe[id]) {
            if (game.profile[id].name[0]) {
                DoomoLook l;
                DoomoDeep details;
                field_look(id,fitting,&l,&details);
                profile_store_look(&game.profile[id],&l);
                memcpy(game.profile[id].v+HP_pupil,details.v,DF_COUNT);
            }
            game.wardrobe[id] = (uint8_t)fitting;
            prepare_resident(id,fitting);
        }
        hoof_platform_logf("Hoof: wardrobe resident=%u outfit=%u",id,(unsigned)game.wardrobe[id]);
        page = NOTEBOOK;
        notice_ticks = 0;
        return;
    }
    if (pressed & (BTN_LEFT|BTN_RIGHT))
        fitting = (fitting & ~3u) | ((fitting + (pressed & BTN_LEFT ? 3u : 1u)) & 3u);
    else if (pressed & (BTN_UP|BTN_DOWN))
        fitting = (fitting & ~12u) | ((fitting + (pressed & BTN_UP ? 4u : 12u)) & 12u);
    else if (pressed & HOOF_VIEW_BUTTON)
        fitting = (fitting + HOOF_WARDROBE_CLASSIC) % HOOF_WARDROBE_COUNT;
    else if (pressed & (BTN_L|BTN_R)) {
        static const uint8_t left[] = {2,0,3,1}, right[] = {1,3,0,2};
        fitting_dir = (pressed & BTN_L ? left : right)[fitting_dir];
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

#include "creator.inc"

static void compact_day(int x,int y,unsigned day,uint8_t color)
{
    if(day>99999u) plat_text(x,y,"99999+",color);
    else number(x,y,day,color);
}

static void draw_home_resources(const HoofHome *home,int y)
{
    plat_text(8,y,"Funds",TEAL); number(44,y,home->funds,INK);
    plat_text(124,y,"Food",TEAL); number(160,y,home->food,INK);
}

static const char *home_activity(unsigned action)
{
    static const char *const names[]={"Waiting","Away","Ate a meal","Bought food","Rested",
        "Spent time together","Went to work","Did research","Needs food","A quiet day"};
    return action<HOOF_HOME_ACTIONS?names[action]:names[HOOF_HOME_NONE];
}

static void title_text(int x, int y, uint8_t color)
{
    plat_text(x, y, "BOREagotchi TIME!", color);
    plat_text(x, y + 12, "at the EDGE of the", color);
    plat_text(x, y + 24, "UNIVERSE'S HOOF...", color);
}

static const char *load_error(void)
{
    if (load_status == HOOF_SAVE_FOREIGN) return "Unrecognized save format.";
    if (load_status == HOOF_SAVE_CORRUPT) return "No intact Hoof save bank.";
    return "Save storage unavailable.";
}

#include "quiet_beat.inc"

static const char *field_headline(void)
{
    if (game.call.stage == HOOF_BELL_CLEAR)
        return game.quiet.stage >= HOOF_QUIET_KITCHEN ? "THE SHOVEL SHED  /  OPEN" : "THE QUIET BEAT";
    if (game.call.stage >= HOOF_CALL_ANSWERED) return "THE SECOND BELL";
    if (game.plates.stage >= HOOF_ROUTE_CHALK) return "THE NIGHT CALL";
    if (game.relief.stage == HOOF_RELIEF_FILED) return "THE RIM PATH";
    if (game.watch_confirmed) return "SHELTER UNDER THE STAGE";
    if (DONE(HOOF_ACT_REPORT)) return "TWO WITNESSES";
    return "FIRST IMPRESSION  /  THE TWO PEGS";
}

static const char *field_lead(void)
{
    if (game.call.stage == HOOF_BELL_CLEAR) return quiet_goal();
    if (game.call.stage >= HOOF_CALL_ANSWERED) return "Two carts. One blind bend.";
    if (game.plates.stage >= HOOF_ROUTE_CHALK) return "Who opens the hatch after dark?";
    if (game.relief.stage == HOOF_RELIEF_FILED) return "A wheel wiped out our chalk line.";
    if (game.watch_confirmed) return "The crew needs a dry place to sleep.";
    if (DONE(HOOF_ACT_REPORT)) return "The print moved. Get two witnesses.";
    if (DONE(HOOF_ACT_COLLECT)) return "Can this jar stop the fill order?";
    if (DONE(HOOF_ACT_KIT)) return "A wheel would leave a single rut.";
    return "They'll fill the print by morning.";
}

static void cover(void)
{
    int done = page == FINISHED;
    plat_clear(INK);
    plat_rect(0, 0, 240, 5, MINT);
    plat_text(12, 13, done ? "PARK LAB  /  REPORT FILED" :
                             "UNITED PARK   /   FIELD STUDIES", MINT);
    plat_rect(8, 29, 224, 63, PAPER);
    plat_rect(13, 35, 2, 49, GOLD);
    title_text(21, 40, INK);
    plat_rect(151, 35, 74, 50, PAL_RAMP(RAMP_PEACH, 5));
    plat_image(161, 45, &imprint, 2, 0, 0);
    plat_text(12, 103, done ? "FILL ORDER HELD   /   KEEP BOTH PEGS" : field_headline(), GOLD);
    if (done) {
        plat_text(12, 117, "Sample", MINT); plat_text(59, 117, resident(game.collector), PAPER);
        plat_text(116, 117, "Analyst", MINT); plat_text(168, 117, resident(game.analyst), PAPER);
        plat_text(8, 129, filed_note(), PAPER);
        plat_text(8, 139, "A peg just moved. Go back south.", MINT);
        plat_text(12, 148, notice_ticks ? notice : HOOF_A_KEY "/" HOOF_B_KEY " Back to field    START Save", MINT);
    } else if (load_status < 0) {
        plat_text(12, 119, load_error(), PAPER);
        plat_text(12, 141, load_status == HOOF_SAVE_IO ? HOOF_A_KEY " Retry  " HOOF_B_KEY " Play without saving" : "Storage protected.  " HOOF_A_KEY " Retry", MINT);
    } else {
        plat_text(12, 119, field_lead(), PAPER);
        plat_text(12,130,HOOF_R_KEY " Creator   " HOOF_L_KEY " Park games",MINT);
        plat_text(12, 141, load_status ? HOOF_A_KEY " Continue fieldwork" : HOOF_A_KEY " Begin fieldwork", MINT);
    }
}

static HOOF_MENU void field_collection(void)
{
    static const char *const items[] = { "Survey kit", "Rim rubbing", "Soil card", "Specimen" };
    static const char *const sites[] = { "Home", "West rim", "East soil", "South peg" };
    unsigned found = 0;
    plat_text(8, 30, "ITEM", TEAL);
    plat_text(102, 30, "STATION", TEAL);
    plat_text(174, 30, "CREDIT", TEAL);
    for (int a = HOOF_ACT_KIT; a <= HOOF_ACT_COLLECT; ++a) {
        int y = 44 + a * 14;
        int present = DONE(a);
        uint32_t signer = hoof_slice_credit(&game, (HoofSliceAction)a);
        const char *credit = present && signer == HOOF_NONE ? "Unsigned" : resident(signer);
        if (present) ++found;
        plat_rect(8, y + 1, 5, 5, TEAL);
        if (!present) plat_rect(9, y + 2, 3, 3, PAPER);
        plat_text(18, y, items[a], INK);
        plat_text(102, y, sites[a], INK);
        plat_text(174, y, credit, INK);
    }
    if (DONE(HOOF_ACT_REPORT)) {
        plat_rect(8,101,5,5,TEAL);
        if (!game.watch_signature) plat_rect(9,102,3,3,PAPER);
        plat_text(18,100,"Peg tracing",INK);
        plat_text(102,100,"South peg",INK);
        plat_text(174,100,game.watch_confirmed ? "Both" :
                  game.watch_signature ? resident(game.watch_signature-1u) : "--",INK);
        plat_rect(8,114,224,1,TEAL);
        plat_text(8,121,"Collected",TEAL);
        number(74,121,found + (game.watch_signature != 0),INK);
        plat_text(83,121,"/5",INK);
        plat_text(107,121,"Jar at Park Lab",INK);
        return;
    }
    plat_rect(8, 100, 224, 1, TEAL);
    plat_text(8, 106, "Collected", TEAL);
    number(74, 106, found, INK); plat_text(83, 106, "/4", INK);
    if (DONE(HOOF_ACT_SEAL)) plat_text(8, 120, "Specimen sealed at Park Lab", INK);
    else if (DONE(HOOF_ACT_DELIVER)) plat_text(8, 120, "Specimen deposited at Park Lab", INK);
    else if (DONE(HOOF_ACT_COLLECT)) {
        plat_text(8, 120, "Specimen carried by", INK);
        plat_text(132, 120, resident(game.custodian), INK);
    } else plat_text(8, 120, "Specimen still at the south peg", INK);
}

static void case_file(void)
{
    const HoofResearch *r = &game.world.campaign.research;
    const char *holder = DONE(HOOF_ACT_DELIVER) ? "Park Lab" : resident(game.custodian);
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
    plat_text(132, 107, "Home day", TEAL); compact_day(192, 107, game.world.home.day, INK);
    plat_text(8, 121, "Funds", INK); number(43, 121, game.world.home.funds, INK);
    plat_text(94, 121, "Food", INK); number(121, 121, game.world.home.food, INK);
    plat_text(150, 121, "Materials", INK); number(208, 121, game.world.home.materials, INK);
}

static const char *lab_rank(unsigned skill)
{
    if(skill>=hoof_lab_jobs[2].minimum) return "Lead";
    if(skill>=hoof_lab_jobs[1].minimum) return "Surveyor";
    return "Trainee";
}

/* Read the live household only. Opening the notebook never predicts or
 * commits a plan; recorded actions describe the last household day. */
static HOOF_MENU void household_notes(void)
{
    const HoofHome *home=&game.world.home;
    plat_text(106,16,"Day",MINT); number(134,16,home->day,PAPER);
    for(unsigned i=0;i<HOOF_SLICE_PEOPLE;i++) {
        const HoofHomeMember *m=&home->members[i];
        int y=30+(int)i*47;
        plat_image(9,y,&bodies[i*16u],1,0,0);
        plat_text(45,y,residents[i],TEAL);
        if(game.relief.stage==HOOF_RELIEF_FILED && (m->flags&HOOF_HOME_JOB))
            plat_text(100,y,lab_rank(m->wage_skill),INK);
        plat_text(181,y,!(m->flags&HOOF_HOME_PRESENT)?"Away":i==actor()?"Active":"Present",TEAL);
        plat_text(45,y+11,"Last:",TEAL);
        plat_text(81,y+11,!home->day?"No day yet":m->action==HOOF_HOME_RESEARCH?
            "Studied":home_activity(m->action),INK);
        plat_text(45,y+22,"Full",INK); number(74,y+22,m->hunger,INK);
        plat_text(105,y+22,"Social",INK); number(147,y+22,m->social,INK);
        plat_text(180,y+22,"Rest",INK); number(211,y+22,m->energy,INK);
        plat_text(45,y+33,"Health",INK); number(87,y+33,m->health,INK);
        plat_text(116,y+33,"Skill",INK); number(150,y+33,m->wage_skill,INK);
        plat_text(178,y+33,"Wage",INK);
        if(m->flags&HOOF_HOME_JOB) number(208,y+33,8+m->wage_skill/20,INK);
        else plat_text(208,y+33,"--",INK);
    }
    draw_home_resources(home,123);
}

static void order_peg(int y, HoofSliceAction action, const char *place)
{
    uint32_t author = hoof_slice_credit(&game, action);
    const char *byline = DONE(action) && author == HOOF_NONE ? "Unsigned" : resident(author);
    plat_text(8, y, place, TEAL);
    plat_text(174, y, byline, TEAL);
    plat_text(8, y + 11, peg_note(action), INK);
}

static HOOF_MENU void work_order(void)
{
    plat_text(8, 28, game.quiet.stage >= HOOF_QUIET_VOTE ? "FILL ORDER WITHDRAWN  /  TRACK KEPT" :
                       DONE(HOOF_ACT_REPORT) ? "FILL ORDER HELD  /  KEEP BOTH PEGS" :
                                            "JOB  /  FILL CART RUT IN SURVEY BASIN", INK);
    order_peg(43, HOOF_ACT_EDGE, "WEST RIM");
    order_peg(69, HOOF_ACT_SOIL, "EAST SOIL");
    plat_rect(8, 91, 224, 1, TEAL);
    plat_text(8, 95, "Sample", TEAL); plat_text(59, 95, resident(game.collector), INK);
    plat_text(116, 95, "Analyst", TEAL); plat_text(168, 95, resident(game.analyst), INK);
    if (DONE(HOOF_ACT_COMPARE)) plat_text(8, 107, grain_match, INK);
    else if (DONE(HOOF_ACT_DELIVER)) plat_text(8, 107, "Jar at Park Lab. Compare to soil card.", INK);
    else if (DONE(HOOF_ACT_COLLECT)) plat_text(8, 107, "Take the south-peg jar to Park Lab.", INK);
    if (game.quiet.stage >= HOOF_QUIET_VOTE) plat_text(8,120,"Cord moved after both wheels passed.",INK);
    else if (DONE(HOOF_ACT_REPORT)) plat_text(8, 120, filed_note(), INK);
    else if (DONE(HOOF_ACT_SEAL)) plat_text(8, 120, "Sealed. The fill order needs a reply.", INK);
}

static const char *const relief_objectives[] = {
    "Accept relief order at lab", "Collect linens at home",
    "Deliver to the bandstand", "File receipt: Lab or Parks"
};
/* The outer districts' desks, in HOOF_DESK_* order from the chapel. Choices
 * follow hoof_desk_action; "did" is the day's work as a receipt line. */
typedef struct { const char *prompt, *title, *line, *wanted, *did, *choice[HOOF_DESK_ACTIONS]; } DeskText;
static const DeskText desk_texts[HOOF_DESK_TOWN] = {
    {HOOF_A_KEY " St Cuddles: supper or lend a hand", "ST CUDDLES SUPPER",
     "Long tables. Nobody asks your parish.", "Supper hands at St Cuddles", "Served the supper",
     {"One bowl (5 funds)", "Two bowls (9 funds)", "Serve supper (earn 2 food)"}},
    {HOOF_A_KEY " Ferry: crew a shift or ride", "FERRY CREW",
     "The rope burns are complimentary.", "A deckhand on the ferry", "Crewed the ferry",
     {"Crew the ferry (paid)", "Ride across together", NULL}},
    {HOOF_A_KEY " Farm: pick rows or buy a sack", "FARM WORK",
     "The scarecrow has better benefits.", "Pickers at the farm", "Picked at the farm",
     {"Pick rows (earn 2 food)", "Buy 6 food (30 funds)", NULL}},
    {HOOF_A_KEY " Survey hut: skilled work", "SURVEY HUT",
     "Count the hooves. Divide by regret.", "Surveyors at the hut", "Worked the survey",
     {"Map trails (skill 40)", "Lead a census (skill 80)", NULL}},
    {HOOF_A_KEY " Wash house: work or rest", "WASH HOUSE",
     "Forty sheets. One of them bit someone.", "Folders at the wash house", "Folded the linens",
     {"Fold linens (paid)", "Rest and eat for me (1 food)", NULL}},
    {HOOF_A_KEY " Mill: carry sacks or buy food", "THE MILL",
     "The wheel turns. So does the miller.", "Strong backs at the mill", "Carried mill sacks",
     {"Carry sacks (paid)", "Buy 2 food (12 funds)", NULL}},
    {HOOF_A_KEY " Boat shed: work or practice", "BOAT SHED",
     "It floats if you say it kindly.", "Hull painters, far bank", "Painted a hull",
     {"Paint hulls (paid)", "Practice work (6 funds)", NULL}}
};
static const DeskText *desk_text(int desk)
{
    return desk >= HOOF_DESK_TOWN_FIRST && desk < HOOF_DESKS ? &desk_texts[desk - HOOF_DESK_TOWN_FIRST] : NULL;
}

static const char *const relief_prompts[] = {
    HOOF_A_KEY " Read relief order", HOOF_A_KEY " Collect donated linens",
    HOOF_A_KEY " Deliver linen bundle", HOOF_A_KEY " File delivery receipt"
};

static HOOF_MENU void relief_order(void)
{
    static const char *const tasks[] = {
        "Accept order at Park Lab", "Collect donated linens at home",
        "Deliver to the bandstand", "File receipt: lab or Parks Office"
    };
    plat_text(8,29,"UNITED PARK / SHELTER SUPPLIES",TEAL);
    for (unsigned i=0;i<4;++i) {
        int y=43+(int)i*14;
        plat_rect(8,y+1,5,5,TEAL);
        if (game.relief.stage <= i) plat_rect(9,y+2,3,3,PAPER);
        plat_text(18,y,tasks[i],INK);
    }
    plat_rect(8,101,224,1,TEAL);
    plat_text(8,106,"Courier",TEAL);
    plat_text(62,106,resident(game.relief.courier ? game.relief.courier-1u : HOOF_NONE),INK);
    plat_text(122,106,"Filed",TEAL);
    plat_text(162,106,resident(game.relief.filer ? game.relief.filer-1u : HOOF_NONE),INK);
    plat_text(8,121,game.relief.stage==HOOF_RELIEF_FILED ?
        "Order complete. Household paid." : "One delivery. 20 funds on filing.",INK);
}

static const char *studio_destination(void)
{
    static const char *const labels[] = {"Home studio", "Bandstand", "Jukebox"};
    return labels[hoof_music_place(&game)];
}

static const char *const plate_goal[] = {
    "", "Ask Park Lab about the path", "Set west rim plate", "Set east soil plate",
    "Spend a household day", "Retake the west plate", "Retake the east plate",
    "Compare plates at Park Lab", "Mark the bandstand route", "Read the shelter route"
};
static const char *route_notice(void)
{
    return game.plates.stage == HOOF_ROUTE_CHALK ?
        "Chalk arrows lead along the road." : "Shelter map shows the road in.";
}

static HOOF_MENU void plate_notes(void)
{
    static const char *const labels[] = {"West / first","East / first","West / return","East / return"};
    plat_text(8,30,"THE RIM PATH",TEAL);
    for (unsigned i=0; i<4; ++i) {
        int y = 44 + (int)i*12;
        plat_text(8,y,labels[i],INK);
        plat_text(110,y,resident(game.plates.photographer[i]-1u),INK);
    }
    plat_text(8,94,"Overlay",TEAL);
    plat_text(58,94,resident(game.plates.analyst-1u),INK);
    plat_text(118,94,"Posted",TEAL);
    plat_text(168,94,resident(game.plates.poster-1u),INK);
    plat_text(8,112,game.plates.stage >= HOOF_ROUTE_CHALK ? route_notice() :
              plate_goal[hoof_case_step(&game)],INK);
    if (game.call.stage==HOOF_BELL_CLEAR) {
        plat_text(8,124,quiet_goal(),TEAL);
        if (game.quiet.proposer) plat_text(186,124,resident(game.quiet.proposer-1u),INK);
    }
}

static HOOF_MENU void notebook(void)
{
    plat_clear(PAPER);
    plat_rect(0, 0, 240, 24, INK);
    static const char *const titles[] = {"SHARED FIELD NOTEBOOK", "FIELD COLLECTION", "PARKS WORK ORDER", "RELIEF ORDER", "HOUSEHOLD", "ROUTE PLATES"};
    /* two-line header: the first line at 5 leaves four clear rows above the
     * second line's capitals at 16 (at 8 the two lines nearly touched) */
    plat_text(8, 5, titles[notebook_page], PAPER);
    plat_text(188, 5, resident(actor()), MINT);
    if (notebook_page!=HOUSEHOLD_NOTES) plat_text(78,16,HOOF_VIEW_KEY " Play",GOLD);
    if (notebook_page == RELIEF_ORDER && game.relief.stage == HOOF_RELIEF_FILED)
        plat_text(130,16,"Down: Route plates",MINT);
    else if (notebook_page != HOUSEHOLD_NOTES && hoof_slice_near(&game) == HOOF_PLACE_HOME)
        plat_text(140,16,"Up: Wardrobe",MINT);
    plat_text(8,16,notebook_page==HOUSEHOLD_NOTES?"< Case file":"< Household",MINT);
    if (notebook_page == HOUSEHOLD_NOTES) household_notes();
    else if (notebook_page == RELIEF_ORDER) relief_order();
    else if (notebook_page == PLATE_NOTES) plate_notes();
    else if (notebook_page == WORK_ORDER) work_order();
    else if (notebook_page == COLLECTION) field_collection();
    else case_file();
    plat_rect(0, 134, 240, 26, INK);
    plat_text(8, 137, notebook_page == COLLECTION ? HOOF_A_KEY " Case file" : HOOF_A_KEY " Collection", PAPER);
    plat_text(88, 137, notebook_page == WORK_ORDER ? HOOF_R_KEY " Case" : HOOF_R_KEY " Order", PAPER);
    plat_text(145, 137, HOOF_L_KEY, MINT); plat_text(160, 137, studio_destination(), PAPER);
    plat_text(8, 149, notice_ticks ? notice : game.watch_confirmed ?
        (notebook_page==RELIEF_ORDER?HOOF_B_KEY " Close  START Save  > Case":
         HOOF_B_KEY " Close  START Save  > Relief") : HOOF_B_KEY " Close      START Save", PAPER);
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

static int at_bandstand(HoofSlicePlace place)
{
    return place == HOOF_PLACE_NONE && hoof_music_place(&game) == HOOF_BANDSTAND;
}

#include "field_toys.inc"

/* Skipping stones at the three ponds (Dec 20). L by the water starts a
 * throw; a mark swings along a bar and L again throws. The closer the
 * mark is to the gold middle, the more skips (0 to 7). Nothing is saved:
 * the best count lasts until the game is switched off. */
#include "park_scene.h"
static struct { uint8_t aim, mark, waited, plinks, plink_tick, pitch, feel, hold, steady; int8_t best; } stone;
static char stone_note[32];

static int by_pond(void)
{
    /* The ponds are the park's: the town costs no search (GBA frame time). */
    if (game.x >= HOOF_SLICE_W * HOOF_SLICE_CELL || game.y >= HOOF_SLICE_H * HOOF_SLICE_CELL) return 0;
    for (unsigned i = 0; i < hoof_park_pond_count(); ++i) {
        int tx, ty, near_y = 1 << 30, near_l = 0, near_r = 0;
        unsigned n;
        if (!hoof_park_pond(i, &tx, &ty, &n)) continue;
        for (unsigned k = 0; k < n; ++k) {
            int y, l, r;
            if (!hoof_park_pond_section(i, k, &y, &l, &r)) continue;
            int d = y > (int)game.y ? y - (int)game.y : (int)game.y - y;
            if (d < near_y) { near_y = d; near_l = l; near_r = r; }
        }
        if (near_y <= 40 && (int)game.x >= near_l - 40 && (int)game.x <= near_r + 40) return 1;
    }
    return 0;
}

static int stone_ready(HoofSlicePlace p)
{
    return p == HOOF_PLACE_NONE && !at_bandstand(p) && !overview && !field_air &&
        !hoof_case_here(&game, hoof_case_step(&game)) && by_pond();
}

/* The thumb throw (PS2): the mark is how hard L1 is squeezed. Keep it in
 * the gold, which drifts, and let go: a second held steady is a perfect
 * throw. Any other pad keeps the timing bar. */
static int stone_gold(void)
{
    if (!stone.feel) return 10;
    int t = stone.waited % 96;
    return 6 + (t < 48 ? t : 96 - t) / 6;      /* 6..14 and back in 3.2 s */
}

static int stone_position(void)
{
    /* 0..20 and back over 40 ticks; the gold middle is 10. */
    return stone.mark <= 20 ? stone.mark : 40 - stone.mark;
}

static void stone_throw(void)
{
    int d = stone_position() - 10;
    if (d < 0) d = -d;
    int skips = 7 - (d * 7 + 5) / 10;
    if (stone.feel) skips = stone.steady >= 30 ? 7 : stone.steady * 7 / 30;
    stone.aim = 0;
    stone.plinks = (uint8_t)skips;
    stone.plink_tick = 6;
    stone.pitch = 0;
    int best = skips > stone.best;
    if (best) stone.best = (int8_t)skips;
    /* "N skips! Best yet." without stdio. */
    char *o = stone_note;
    const char *tail = skips == 0 ? "Plop. No skips." : skips == 7 ? "Seven skips! Perfect throw." :
                       best ? " skips! Best yet." : " skips!";
    if (skips == 1) tail = "One skip.";
    else if (skips > 1 && skips < 7) *o++ = (char)('0' + skips);
    while (*tail && o < stone_note + sizeof stone_note - 1) *o++ = *tail++;
    *o = 0;
    tell(stone_note);
    hoof_platform_logf("Hoof: stone skips=%d best=%d", skips, stone.best);
}

static void stone_tick(void)
{
    if (stone.aim && TOY_KIND == HOOF_TOY_THUMB && (stone.feel || hoof_press_graded)) {
        stone.feel = 1;
        stone.mark = (uint8_t)(hoof_press_l * 20 / 255);
        int off = stone.mark - stone_gold();
        stone.hold = off >= -2 && off <= 2 ? (uint8_t)DOOMO_MIN(stone.hold + 1, 60) : 0;
        if (stone.hold > stone.steady) stone.steady = stone.hold;
        if (!hoof_press_l && stone.waited > 2) stone_throw();     /* let go */
        else if (++stone.waited >= 240) {
            stone.aim = 0;
            tell("The stone stays in your pocket.");
        }
    } else if (stone.aim) {
        stone.mark = (uint8_t)((stone.mark + 1) % 40);
        if (++stone.waited >= 160) {
            stone.aim = 0;
            tell("The stone stays in your pocket.");
        }
    }
    if (stone.plink_tick && !--stone.plink_tick) {
        if (stone.plinks) {
            --stone.plinks;
            /* Each skip a little higher and quieter. */
            plat_tone(0, (uint16_t)(880 + 110 * stone.pitch), (uint8_t)(10 - stone.pitch), WAVE_TRIANGLE);
            ++stone.pitch;
            stone.plink_tick = 6;
        } else plat_tone(0, 0, 0, 0);
    } else if (stone.plink_tick == 3) plat_tone(0, 0, 0, 0);
}

static void stone_bar(void)
{
    plat_text(5, 140, stone.feel ? HOOF_L_KEY " Hold" : HOOF_L_KEY " Throw", PAPER);
    plat_rect(48, 142, 84, 5, TEAL);
    if (stone.feel) {
        plat_rect(40 + stone_gold() * 4, 141, 20, 7, GOLD);
        plat_rect(140, 142, 62, 5, TEAL);          /* a second held steady */
        plat_rect(141, 143, stone.steady >= 30 ? 60 : stone.steady * 2, 3, MINT);
    } else plat_rect(88, 141, 4, 7, GOLD);
    plat_rect(48 + stone_position() * 4, 140, 4, 9, PAPER);
}

static int field_verse_ready(void)
{
    for (int line = 0; line < HOOF_LINES; ++line)
        if (game.score.lyric[line] >= HOOF_TRACING_PHRASE && game.score.singers[line]) return 1;
    return 0;
}

static void field_map(const DoomoImage *body)
{
    int d = hoof_town_district(game.x, game.y);
    if (d < 0) d = 0;
    if (d != map_district) make_district(d);
    int ox = d % HOOF_TOWN_COLS * HOOF_CHUNK_W * 64, oy = d / HOOF_TOWN_COLS * HOOF_CHUNK_H * 64;
    int gx = (int)game.x - ox, gy = (int)game.y - oy;
    int cx = DOOMO_CLAMP(gx, 480, (int)HOOF_SLICE_W * 64 - 480);
    int cy = DOOMO_CLAMP(gy, 224, (int)HOOF_SLICE_H * 64 - 224);
    DoomoOverworldView view = {
        .map = &doomo_map, .cx = cx * FIX_ONE, .cy = cy * FIX_ONE, .daylight = 15,
        .time = (uint16_t)hoof_platform_ticks()
    };
    int scrollx = (cx / 4 - 120) & ~1, scrolly = cy / 4 - 80;
    hoof_ground_draw(&view);
    if (d) {
        /* A town district: its name, then the walker. */
        plat_rect(4,18,72,9,TEAL);
        plat_text(8,18,hoof_town_district_name(d),PAPER);
        /* Districts walked so far (saved under HFXT). */
        int seen = 0, built = 0;
        for (int i = 1; i < HOOF_DISTRICTS; ++i) if (hoof_town_built(i)) { ++built; seen += (game.seen >> i) & 1; }
        static char line[16] = "SEEN 0 OF 0";
        line[5] = (char)('0' + seen); line[10] = (char)('0' + built);
        plat_rect(4,28,72,9,INK);
        plat_text(8,28,line,MINT);
        int px = gx / 4 - scrollx, py = gy / 4 - scrolly;
        plat_rect(px - 4, py - 1, 8, 2, PAL_RAMP(RAMP_GRASS, 1));
        plat_image(px - BODYSPR_W / 2, py - BODYSPR_H, body, 1, 0, 0);
        return;
    }
    int mx,my;
    hoof_slice_anchor(HOOF_PLACE_MARKET,&mx,&my);
    mx=mx/4-scrollx; my=my/4-scrolly;
    if(mx>=21&&mx<219&&my>=36&&my<118) {
        plat_rect(mx-21,my-21,42,9,TEAL);
        plat_text(mx-19,my-21,"MARKET",PAPER);
    }
    int sx = HOOF_BANDSTAND_X / 4 - scrollx, sy = HOOF_BANDSTAND_Y / 4 - scrolly;
    plat_rect(sx-12,sy-16,24,9,PAL_RAMP(RAMP_WOOD,4));
    plat_rect(sx-10,sy-15,2,7,MINT);
    plat_rect(sx+8,sy-15,2,7,MINT);
    plat_rect(sx-12,sy-18,24,3,PAL_RAMP(RAMP_PASTEL_PINK,4));
    if (game.relief.stage >= HOOF_RELIEF_DELIVERED) {
        /* The donated bundle stays at the shelter after saving or changing
         * residents. Leave the center of the music stage clear. */
        plat_rect(sx+3,sy-12,6,4,PAL_RAMP(RAMP_WOOD,2));
        plat_rect(sx+3,sy-14,6,3,PAPER);
        plat_rect(sx+3,sy-12,6,1,MINT);
    }
    if (game.plates.stage == HOOF_ROUTE_CHALK) {
        for (int i = 0; i < 3; ++i) {
            int ax = sx + 12 + i*12;
            plat_rect(ax,sy+3,6,1,PAPER);
            plat_rect(ax,sy+2,2,3,PAPER);
        }
    } else if (game.plates.stage == HOOF_ROUTE_MAP) {
        plat_rect(sx-11,sy-13,8,6,PAPER);
        plat_rect(sx-10,sy-11,5,1,TEAL);
        plat_rect(sx-6,sy-11,1,3,TEAL);
    }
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

static const char *field_requirement(int action)
{
    uint8_t missing = hoof_slice_missing(&game, (HoofSliceAction)action);
    if (!missing) return NULL;
    if (!DONE(HOOF_ACT_KIT)) return "Pack the survey kit at home.";
    if (action == HOOF_ACT_COLLECT) {
        if (missing == (1u << HOOF_ACT_EDGE)) return "Need the rubbing from the west rim.";
        if (missing == (1u << HOOF_ACT_SOIL)) return "Need the card from the east soil.";
        return "Need the rim rubbing and soil card.";
    }
    return "Bring the south-peg specimen here.";
}

#ifdef DOOMO_PLATFORM_GBA
/* A HUD cache for the field (GBA): the HUD bands cost about 4 ms a frame
 * in text and fills. Ops are recorded with a hash of their content; a
 * page that already shows the same hash keeps its bands. Any other screen
 * forgets both pages (hud_forget). */
typedef struct { int16_t x, y, w, h; const char *s; uint8_t c; } HudOp;
enum { HUD_OPS = 32 };
static HudOp hud_ops[HUD_OPS];
static unsigned hud_n;
static uint32_t hud_hash, hud_page_hash[2];
static int hud_recording, hud_live;
static void hud_forget(void) { hud_page_hash[0] = hud_page_hash[1] = 0; }
static void hud_mix(uint32_t v) { hud_hash = (hud_hash ^ v) * 16777619u; }
static void hud_rect(int x, int y, int w, int h, uint8_t c)
{
    if (hud_n >= HUD_OPS) { hud_live = 1; return; }
    hud_ops[hud_n++] = (HudOp){(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, NULL, c};
    hud_mix((uint32_t)x); hud_mix((uint32_t)y); hud_mix((uint32_t)w); hud_mix((uint32_t)h); hud_mix(c);
}
static void hud_text(int x, int y, const char *s, uint8_t c)
{
    if (hud_n >= HUD_OPS) { hud_live = 1; return; }
    hud_ops[hud_n++] = (HudOp){(int16_t)x, (int16_t)y, 0, 0, s, c};
    hud_mix((uint32_t)x); hud_mix((uint32_t)y); hud_mix(c);
    for (const char *t = s; *t; ++t) hud_mix((uint8_t)*t);
}
static void hud_stone(void)
{
    hud_live = 1;   /* the aiming bar moves every frame */
    if (hud_n < HUD_OPS) hud_ops[hud_n++] = (HudOp){0, 0, -1, 0, NULL, 0};
}
#define plat_rect hud_rect
#define plat_text hud_text
#define HUD_STONE_BAR() hud_stone()
#else
#define HUD_STONE_BAR() stone_bar()
#endif
/* The HUD bands: top line, objective, prompt and keys. */
static void field_hud(HoofSlicePlace p, int stage, HoofCaseStep step, int sing, int action)
{
    plat_rect(0, 0, 240, 15, INK);
    const char *where = hoof_town_place(game.x, game.y);
    plat_text(6, 4, stage ? "BANDSTAND" : p != HOOF_PLACE_NONE || !where ? places[p] : where, MINT);
    plat_text(122, 4, resident(actor()), PAPER);
    plat_text(169, 4, HOOF_B_KEY " Notebook", PAPER);
    plat_rect(0, 124, 240, 36, INK);
    plat_rect(0, 124, 240, 1, MINT);
    if (action <= HOOF_ACT_REPORT) {
        plat_text(5, 129, "NEXT", GOLD);
        plat_text(35, 129, objectives[action], PAPER);
        plat_text(208, 129, hoof_slice_bearing(&game, (HoofSliceAction)action), MINT);
    } else if (!game.watch_signature) {
        plat_text(5,129,"NEXT",GOLD);
        plat_text(35,129,"Watch from the south peg",PAPER);
        plat_text(208,129,hoof_slice_bearing(&game,HOOF_ACT_WATCH),MINT);
    } else if (!game.watch_confirmed) {
        int signed_here = hoof_slice_watch_signed_by(&game, actor());
        plat_text(5,129,"NEXT",GOLD);
        plat_text(35,129,signed_here ? "Switch witness at home" : "Verify at the south peg",PAPER);
        plat_text(208,129,hoof_slice_bearing(&game,
            signed_here ? HOOF_ACT_KIT : HOOF_ACT_WATCH),MINT);
    } else if (game.watch_confirmed && game.relief.stage < HOOF_RELIEF_FILED) {
        plat_text(5,129,"NEXT",GOLD);
        plat_text(35,129,relief_objectives[game.relief.stage],PAPER);
        plat_text(208,129,hoof_slice_relief_bearing(&game),MINT);
    } else if (step && step != HOOF_CASE_READ) {
        plat_text(5,129,"NEXT",GOLD);
        plat_text(35,129,plate_goal[step],PAPER);
        plat_text(208,129,hoof_case_bearing(&game,step),MINT);
    } else if (step == HOOF_CASE_READ && game.call.stage < HOOF_BELL_CLEAR) {
        const char *goal = game.call.stage == HOOF_BELL_WAITING ?
                (game.call.caller == actor()+1 ? "Watch the bandstand bend" : "Switch to singer at home") :
            game.call.stage == HOOF_CALL_ANSWERED ?
                (game.call.escort == actor()+1 ? "Ask porter about the bend" : "Switch to escort at home") :
            game.call.stage == HOOF_CALL_IDLE ? "Meet the market night porter" :
            game.call.stage == HOOF_CALL_REQUESTED ? "Sing the call at bandstand" :
            game.call.caller == actor()+1 ? "Switch escort at home" :
            game.call.stage == HOOF_CALL_EN_ROUTE ? "Cart to bandstand shelter" : "Answer at the market";
        plat_text(5,129,"NEXT",GOLD);
        plat_text(35,129,goal,PAPER);
        plat_text(208,129,hoof_call_bearing(&game),MINT);
    } else if (game.call.stage==HOOF_BELL_CLEAR && game.quiet.stage<HOOF_QUIET_KITCHEN) {
        plat_text(5,129,"NEXT",GOLD);
        plat_text(35,129,quiet_goal(),PAPER);
        plat_text(208,129,hoof_quiet_bearing(&game),MINT);
    } else if (game.quiet.stage >= HOOF_QUIET_KITCHEN) {
        /* The story's jobs are done: the town's own daily card. */
        plat_text(5,129,"HELP",GOLD);
        plat_text(35,129,desk_text(hoof_slice_help(&game))->wanted,PAPER);
        plat_text(208,129,hoof_slice_help_bearing(&game),MINT);
    } else {
        plat_text(5, 129, sing ? "Sing field verse at the bandstand" :
                                 "Arrange a field verse in the studio", GOLD);
    }
    int context = contextual(p);
    if (stone.aim) {
        HUD_STONE_BAR();
    } else if (toy_open()) {
        /* The toy draws its own line (toy_draw). */
    } else if (notice_ticks) {
        plat_text(5, 140, notice, MINT);
    } else if (quiet_here(p)) {
        plat_text(5,140,p==HOOF_PLACE_SAMPLE ? HOOF_R_KEY " Quiet Beat  " HOOF_A_KEY " Tracing" :
            p==HOOF_PLACE_MARKET ? HOOF_R_KEY " Kitchen  " HOOF_A_KEY " Shop  " HOOF_L_KEY " Porter" :
            HOOF_R_KEY " Quiet Beat  " HOOF_A_KEY " Work desk",PAPER);
    } else if (stage && game.call.stage == HOOF_CALL_EN_ROUTE && game.call.escort == actor()+1) {
        plat_text(5,140,HOOF_R_KEY " Unload cart  " HOOF_L_KEY " Route  " HOOF_A_KEY " Stage",PAPER);
    } else if (stage && game.call.stage >= HOOF_BELL_WAITING) {
        plat_text(5,140,HOOF_R_KEY " Bell  " HOOF_L_KEY " Route  " HOOF_A_KEY " Stage",PAPER);
    } else if (step == HOOF_CASE_READ && p == HOOF_PLACE_MARKET) {
        plat_text(5,140,HOOF_L_KEY " Night porter  " HOOF_A_KEY " Market",PAPER);
    } else if (step != HOOF_CASE_WAIT && hoof_case_here(&game,step)) {
        plat_text(5,140,stage ? HOOF_L_KEY " Route  " HOOF_A_KEY " Stage  " HOOF_R_KEY " Shelter" :
            p == HOOF_PLACE_LAB ? HOOF_L_KEY " Route plates  " HOOF_A_KEY " Work desk" :
            HOOF_L_KEY " Sight along the peg",PAPER);
    } else if (hoof_slice_relief_here(&game)) {
        plat_text(5,140,relief_prompts[game.relief.stage],PAPER);
    } else if (p == HOOF_PLACE_SAMPLE && DONE(HOOF_ACT_REPORT)) {
        const char *prompt = !game.watch_signature ? HOOF_A_KEY " Watch the footprint" :
            !hoof_slice_watch_signed_by(&game, actor()) ? HOOF_A_KEY " Verify the other tracing" :
            HOOF_A_KEY " Read the signed tracing";
        plat_text(5,140,prompt,PAPER);
    } else if (context >= 0 && !DONE(context)) {
        const char *required = field_requirement(context);
        if (required) plat_text(5, 140, required, PAPER);
        else {
            plat_text(5, 140, HOOF_A_KEY, MINT);
            plat_text(17, 140, activities[context], PAPER);
        }
    } else if (stage) {
        plat_text(5, 140, game.relief.stage == HOOF_RELIEF_FILED ?
            HOOF_A_KEY " Stage  " HOOF_R_KEY " Shelter note" : HOOF_A_KEY " Take the stage", PAPER);
    } else if (p == HOOF_PLACE_HOME && game.relief.stage == HOOF_RELIEF_FILED) {
        plat_text(5,140,HOOF_A_KEY " Home plans: meals, care, supplies",PAPER);
    } else if (p == HOOF_PLACE_LAB && game.relief.stage == HOOF_RELIEF_FILED) {
        plat_text(5,140,HOOF_A_KEY " Work desk: paid shift or practice",PAPER);
    } else if (p == HOOF_PLACE_NONE && hoof_town_desk(game.x, game.y) != HOOF_DESK_NONE) {
        int desk = hoof_town_desk(game.x, game.y);
        plat_text(5,140,game.relief.stage!=HOOF_RELIEF_FILED ?
            (desk==HOOF_DESK_PARKS ? "Parks Office: relief orders." : "Opens after the relief order.") :
            desk==HOOF_DESK_GROCER ? HOOF_A_KEY " Stores: provisions" :
            desk==HOOF_DESK_CLINIC ? HOOF_A_KEY " Clinic: personal care day" :
            desk_text(desk) ? desk_text(desk)->prompt :
            HOOF_A_KEY " Parks Office: help wanted",PAPER);
    } else if (p == HOOF_PLACE_MARKET) {
        plat_text(5,140,game.relief.stage==HOOF_RELIEF_FILED?
            HOOF_A_KEY " Market: choose a food basket":"Market opens after the relief order.",PAPER);
    } else if (p == HOOF_PLACE_HOME && game.watch_signature) {
        if (!game.watch_confirmed)
            plat_text(5, 140, hoof_slice_watch_signed_by(&game, actor()) ?
                      HOOF_L_KEY " Switch for second witness" : "Return to south peg to verify.", PAPER);
        else
            plat_text(5, 140, sing ? "Bandstand east, halfway to Park Lab." :
                                    HOOF_B_KEY " Notebook then " HOOF_L_KEY " Home studio", PAPER);
    } else if (stone_ready(p)) {
        plat_text(5, 140, HOOF_L_KEY " Skip a stone  " HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash", PAPER);
    } else if (toy_ready(p)) {
        plat_text(5, 140, toy_prompt(), PAPER);
    } else {
        plat_text(5, 140, p == HOOF_PLACE_HOME ? "Household field station" : HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk", PAPER);
    }
    plat_text(5, 151, p == HOOF_PLACE_HOME ? HOOF_L_KEY " Switch  " HOOF_R_KEY " Day START Save" : "START Save", PAPER);
    plat_text(186, 151, overview ? HOOF_VIEW_KEY " 3D" :
              !hoof_camera.lower ? HOOF_VIEW_KEY " Low" : HOOF_VIEW_KEY " Map", MINT);
}
#ifdef DOOMO_PLATFORM_GBA
#undef plat_rect
#undef plat_text
#endif

static void field(int x, int y, int lift)
{
    int action = next_action();
    HoofSlicePlace p = hoof_slice_near(&game);
    int stage = at_bandstand(p);
    HoofCaseStep step = hoof_case_step(&game);
    int sing = game.watch_signature && field_verse_ready();
    /* The pose faces the way the walker goes as the camera sees it. */
    static const uint8_t world_dir[4] = {2, 3, 1, 0};   /* facing -> N E S W */
    int shown = walk_facing[(world_dir[facing & 3] - hoof_camera_quarter(hoof_camera.yaw)) & 3];
    const DoomoImage *body = &bodies[(actor() * 4 + shown) * 4 + (field_air ? 1 : (stride / 8) & 3)];
#ifdef DOOMO_PLATFORM_GBA
    /* Record the HUD first: when this page already shows the same HUD
     * (two frames ago), the field and the HUD leave its bands alone. */
    hud_n = 0; hud_hash = 2166136261u; hud_live = 0; hud_recording = 1;
    field_hud(p, stage, step, sing, action);
    hud_recording = 0;
    int page_index = gba_back == (uint16_t *)VRAM_PAGE1;
    int kept = !hud_live && !overview && hud_page_hash[page_index] == hud_hash;
    hoof_park_hud_kept = kept;
#endif
    if (overview) field_map(body);
    else {
        static ParkPlay motion;
        motion.mode=FREE_WALK;
        motion.dash=field_dash;
        motion.trail=hoof_trail(&game.profile[actor()]);
        motion.ticks=stride;
        motion.dx=step_x;
        motion.dy=step_y;
        hoof_park_phase((unsigned)stride);
        crowd_prepare(x, y, game.call.stage == HOOF_CALL_EN_ROUTE || hoof_life_light() >= HOOF_LIGHT_DUSK);
        hoof_park_view(x, y, body, game.relief.stage >= HOOF_RELIEF_DELIVERED,
            game.plates.stage, game.call.stage,
            game.call.stage == HOOF_CALL_EN_ROUTE && game.call.escort == actor()+1, facing,
            game.world.home.members[1-actor()].flags & HOOF_HOME_PRESENT ? &bodies[(1-actor())*16] : NULL,
            field_dash || (motion.trail && (step_x || step_y)) ? &motion : NULL,lift);
    }
#ifdef DOOMO_PLATFORM_GBA
    hoof_park_hud_kept = 0;
    if (!overview) crowd_paint_slices();
    if (!kept) {
        for (unsigned i = 0; i < hud_n; ++i) {
            const HudOp *o = &hud_ops[i];
            if (o->s) plat_text(o->x, o->y, o->s, o->c);
            else if (o->w < 0) stone_bar();
            else plat_rect(o->x, o->y, o->w, o->h, o->c);
        }
        hud_page_hash[page_index] = hud_live || overview ? 0 : hud_hash;
    }
    if (!overview) {
        extern uint32_t gba_work_now(void);
        crowd_frame_time(gba_work_now());
    }
#else
    field_hud(p, stage, step, sing, action);
#endif
    if (toy_open()) toy_draw();
}

static const char *rejection(int a, HoofSlicePlace p)
{
    if (a == HOOF_ACT_SWITCH && game.custodian != HOOF_NONE) return "Deliver your sample before switching.";
    if (a == HOOF_ACT_SWITCH && game.relief.stage == HOOF_RELIEF_CARRYING)
        return "Deliver the linens before switching.";
    if ((a == HOOF_ACT_SWITCH || a == HOOF_ACT_REST) && p != HOOF_PLACE_HOME) return "Return home for this activity.";
    if (a < HOOF_ACT_SWITCH && DONE(a)) {
        static const char *const repeats[] = {
            "Survey kit already packed.", "Rim rubbing already filed.",
            "Soil card already filed.", "Specimen already collected."
        };
        return a <= HOOF_ACT_COLLECT ? repeats[a] : "Already entered in the notebook.";
    }
    const char *required = field_requirement(a);
    if (required) return required;
    return "Activity unavailable. Check notebook.";
}

static void perform(int a, HoofSlicePlace p)
{
    static const char *const outcome[] = {
        "Leave the shovel. Check both pegs.", NULL, NULL,
        "South-peg jar snug in the kit.", "Jar on the bench beside the soil card.", NULL,
        "Jar sealed. Reply to the fill order.", "Report filed.", "Resident switched.", "One household day has passed."
    };
    if (a < 0) { tell("Walk up to a survey peg or station."); return; }
    if (!hoof_slice_act(&game, (HoofSliceAction)a, game.world.campaign.serial + 1)) {
        tell(rejection(a, p));
        hoof_platform_logf("Hoof: %s rejected: %s", actions[a], notice);
        return;
    }
    if (a == HOOF_ACT_EDGE || a == HOOF_ACT_SOIL) tell(peg_note((HoofSliceAction)a));
    else if (a == HOOF_ACT_COMPARE) tell(grain_match);
    else if (a == HOOF_ACT_REST && hoof_slice_kitchen_return(&game))
        tell("Shelter kitchen sent two portions.");
    else tell(outcome[a]);
    hoof_platform_logf("Hoof: %s ok", actions[a]);
    log_state();
    if (a == HOOF_ACT_REPORT) { page = FINISHED; notice_ticks = 0; }
}

static void perform_relief(void)
{
    static const char *const outcomes[] = {
        "Collect donated linens at home.", "Bundle packed for the bandstand.",
        "Shelter has its first clean sheets.", "Receipt filed. Household paid."
    };
    if (!hoof_slice_relief_act(&game,game.world.campaign.serial+1u)) {
        tell("Relief task unavailable.");
        return;
    }
    tell(outcomes[game.relief.stage-1u]);
    hoof_platform_logf("Hoof: relief stage=%u courier=%u filer=%u funds=%u",
        (unsigned)game.relief.stage,(unsigned)game.relief.courier,(unsigned)game.relief.filer,
        game.world.home.funds);
    log_state();
}

/* The Parks Office board: "Wanted: a deckhand on the ferry SW". */
static void tell_help(void)
{
    static char line[48];
    const char *part[]={"Wanted: ",desk_text(hoof_slice_help(&game))->wanted," ",hoof_slice_help_bearing(&game)};
    unsigned n=0;
    for(unsigned i=0;i<4;i++) for(const char *c=part[i];*c&&n<sizeof line-1u;c++) line[n++]=*c;
    line[n]=0;
    tell(line);
}

static void open_home_day(unsigned section)
{
    if(!hoof_home_scene_begin_at(&home_scene,&game,section)) return;
    page=HOME_DAY;
    notice_ticks=0;
    hoof_platform_logf("Hoof: home plans opened day=%u actor=%u serial=%u",
        game.world.home.day,actor(),game.world.campaign.serial);
}

static unsigned lab_pay(unsigned job)
{
    return hoof_lab_jobs[job].wage +
        (!job && game.quiet.stage == HOOF_QUIET_LISTEN ? HOOF_QUIET_PAY : 0u);
}

/* Funds a day's work brings in before any help-wanted card. */
static unsigned hoof_desk_wage(HoofSliceAction action)
{
    return action==HOOF_ACT_SHIFT?8u+game.world.home.members[actor()].wage_skill/20u:
           action==HOOF_ACT_MAP||action==HOOF_ACT_LEAD?hoof_lab_jobs[action-HOOF_ACT_CATALOG].wage:0u;
}

static const char *home_plan_refusal(void)
{
    HoofSliceAction action=hoof_home_scene_action(&home_scene);
    const HoofHome *home=&game.world.home;
    const HoofHomeMember *m=&home->members[actor()];
    if(home_scene.help&&hoof_desk_works(action)&&home->funds>HOOF_HOME_FUNDS_MAX-HOOF_HELP_PAY-hoof_desk_wage(action))
        return "No room for today's wage.";
    if(action==HOOF_ACT_SOUP) return "Need 5 funds for one bowl.";
    if(action==HOOF_ACT_TWO_SOUPS) return "Need 9 funds for two bowls.";
    if(action==HOOF_ACT_STOCK && !home_scene.desk && game.quiet.stage==HOOF_QUIET_KITCHEN && home->food>96)
        return "Need room for three more portions.";
    if(action==HOOF_ACT_STOCK) return home->food>97?"Need room for two more portions.":
        "Stocking needs rest and health.";
    if(action>=HOOF_ACT_CATALOG&&action<=HOOF_ACT_LEAD) {
        const HoofLabJob *job=&hoof_lab_jobs[action-HOOF_ACT_CATALOG];
        if(m->wage_skill<job->minimum) return action==HOOF_ACT_MAP?
            "Reach skill 40 to map trails.":"Reach skill 80 to lead a census.";
        if(home->funds>HOOF_HOME_FUNDS_MAX-lab_pay(action-HOOF_ACT_CATALOG)) return "No room for today's wage.";
        if(m->hunger<57) return "Eat first. Need 57 fullness.";
        if(m->health<35) return "Recover first. Need 35 health.";
        return action==HOOF_ACT_CATALOG?"Rest first. Need 55 energy.":
               action==HOOF_ACT_MAP?"Rest first. Need 65 energy.":"Rest first. Need 75 energy.";
    }
    if(action==HOOF_ACT_SHIFT) return game.world.home.funds>HOOF_HOME_FUNDS_MAX-(8u+game.world.home.members[actor()].wage_skill/20u)?
        "No room for today's wage.":"Work needs food, rest and care.";
    if(action==HOOF_ACT_LEARN) {
        unsigned skill=game.world.home.members[actor()].wage_skill;
        unsigned tutor=game.world.home.members[1u-actor()].wage_skill;
        return tutor<40?"Tutor needs work skill 40.":tutor<=skill?"Tutor must have higher work skill.":
            "Both need food, rest and care.";
    }
    if(action==HOOF_ACT_PERSONAL_CARE) return "Need 1 food and an adult at home.";
    if(action==HOOF_ACT_OUTING) return "Both need food, rest and care.";
    if(action==HOOF_ACT_BULK_SHOP) return game.world.home.funds<30?"Need 30 funds before shopping.":
        game.world.home.food>93?"Pantry needs room for six portions.":"Shopper needs more rest or care.";
    return action==HOOF_ACT_WORK_PRACTICE?
        (game.world.home.funds<6?"Need 6 funds before practice.":
         game.world.home.members[actor()].wage_skill==100?"Work skill is already at its limit.":
         "Practice needs food, rest and care."):
        action==HOOF_ACT_SHOP?
        (game.world.home.funds<12?"Need 12 funds before the workday.":
         game.world.home.food>97?"Pantry needs room for two portions.":
         "Shopper needs more rest or care."):
        action==HOOF_ACT_CARE?"Need 2 food and two adults at home.":
        "Need 2 food and two rested adults.";
}

static void open_home_preview(void)
{
    HoofSlice proposed=game;
    HoofHomeScene selection=home_scene;
    home_preview_result=hoof_home_scene_commit(&selection,&proposed);
    home_preview=proposed.world.home;
    page=HOME_PREVIEW;
    notice_ticks=0;
    hoof_platform_logf("Hoof: home preview result=%u day=%u funds=%u food=%u",
        (unsigned)home_preview_result,home_preview.day,home_preview.funds,(unsigned)home_preview.food);
}

static void home_day_counter(unsigned day)
{
    plat_text(166,5,"Day",MINT);
    compact_day(192,5,day,PAPER);
}

static const char *home_plan_name(void)
{
    if(home_scene.desk&&home_scene.choice+1u<hoof_home_scene_count(&home_scene))
        return desk_text(home_scene.desk)->choice[home_scene.choice];
    switch(hoof_home_scene_action(&home_scene)) {
    case HOOF_ACT_SUPPER:return "Share supper";
    case HOOF_ACT_REST:return "Usual routine";
    case HOOF_ACT_CARE:return "Rest and eat";
    case HOOF_ACT_SHOP:return "Buy food";
    case HOOF_ACT_WORK_PRACTICE:return "Practice work";
    case HOOF_ACT_SHIFT:return "Paid lab shift";
    case HOOF_ACT_LEARN:return "Learn from housemate";
    case HOOF_ACT_PERSONAL_CARE:return "Rest and eat for me";
    case HOOF_ACT_OUTING:return "Walk in the park";
    case HOOF_ACT_BULK_SHOP:return "Buy six food";
    case HOOF_ACT_SOUP:return "Hot soup";
    case HOOF_ACT_TWO_SOUPS:return "Soup for two";
    case HOOF_ACT_STOCK:return "Stock shelves";
    case HOOF_ACT_CATALOG:return "Catalog samples";
    case HOOF_ACT_MAP:return "Map trails";
    case HOOF_ACT_LEAD:return "Lead a census";
    default:return "Maybe tomorrow";
    }
}

static HOOF_MENU void draw_home_members(const HoofHome *home,int result)
{
    int care=result==HOOF_HOME_SCENE_CARE||result==HOOF_HOME_SCENE_PERSONAL_CARE;
    int soup=result==HOOF_HOME_SCENE_SOUP||result==HOOF_HOME_SCENE_TWO_SOUPS;
    int work=result==HOOF_HOME_SCENE_WORK_PRACTICE;
    for(unsigned i=0;i<HOOF_SLICE_PEOPLE;i++) {
        const HoofHomeMember *m=&home->members[i];
        int y=31+(int)i*39;
        plat_image(9,y,&bodies[i*16u],1,0,0);
        plat_text(45,y,residents[i],TEAL);
        const char *activity=home_activity(m->action);
        if((care&&i==actor())||result==HOOF_HOME_SCENE_CARE) activity="Rested and ate";
        else if(work&&i==actor()) activity="Practiced work";
        else if(result==HOOF_HOME_SCENE_LEARN) activity=i==actor()?"Learned work":"Taught work";
        else if(result==HOOF_HOME_SCENE_SHIFT&&i==actor()) activity="Worked at Park Lab";
        else if(result==HOOF_HOME_SCENE_OUTING) activity="Walked together";
        else if(result==HOOF_HOME_SCENE_TWO_SOUPS) activity="Shared hot soup";
        else if(i==actor()&&result==HOOF_HOME_SCENE_SOUP) activity="Ate hot soup";
        else if(i==actor()&&result==HOOF_HOME_SCENE_STOCK) activity="Stocked shelves";
        else if(i==actor()&&result==HOOF_HOME_SCENE_CATALOG) activity="Cataloged samples";
        else if(i==actor()&&result==HOOF_HOME_SCENE_MAP) activity="Mapped trails";
        else if(i==actor()&&result==HOOF_HOME_SCENE_LEAD) activity="Led a census";
        if(home_scene.desk&&i==actor()&&m->action==HOOF_HOME_WORK) activity=desk_text(home_scene.desk)->did;
        else if(home_scene.desk==HOOF_DESK_FERRY&&result==HOOF_HOME_SCENE_OUTING) activity="Rode the ferry together";
        plat_text(45,y+11,activity,INK);
        plat_text(45,y+22,"Full",INK); number(74,y+22,m->hunger,INK);
        plat_text(105,y+22,care||soup?"Health":"Social",INK); number(147,y+22,care||soup?m->health:m->social,INK);
        plat_text(180,y+22,"Rest",INK); number(211,y+22,m->energy,INK);
    }
}

static void draw_home_work_gain(const HoofHome *home)
{
    unsigned skill=home->members[actor()].wage_skill;
    plat_text(8,108,"Work skill",TEAL); number(75,108,skill,INK);
    plat_text(118,108,"Next wage",TEAL); number(182,108,8+skill/20,INK);
}

static HOOF_MENU void draw_station_result(const HoofHome *home,int result)
{
    if(result>=HOOF_HOME_SCENE_CATALOG) {
        unsigned skill=home->members[actor()].wage_skill;
        plat_text(8,108,lab_rank(skill),TEAL);
        plat_text(76,108,"Skill",TEAL); number(112,108,skill,INK);
        plat_text(150,108,"Pay",TEAL);
        number(182,108,lab_pay(result-HOOF_HOME_SCENE_CATALOG),INK);
    } else {
        plat_text(8,108,result==HOOF_HOME_SCENE_SOUP?"One bowl for 5 funds.":
            result==HOOF_HOME_SCENE_TWO_SOUPS?"Two bowls. Both spent the day.":
            !home_scene.desk && game.quiet.stage==HOOF_QUIET_KITCHEN ? "Morning kitchen paid 3 food." :
            "Earned 2 food instead of a wage.",TEAL);
    }
}

/* Keep station-specific details off the original basket and shift pages.
 * All thresholds here are opening needs, before the ordinary daily costs. */
static HOOF_MENU void draw_station_choices(int jobs)
{
    static const char *const lab[]={"Catalog samples","Map trails","Lead a census","Maybe tomorrow"};
    static const char *const meals[]={"Hot soup (5 funds)","Soup for two (9 funds)",
        "Stock shelves (earn 2 food)","Maybe tomorrow"};
    static const char *const kitchen_hints[]={"One day. Housemate keeps a routine.",
        "One day together. Both skip work.","One day. Food replaces your wage.","Keep today as it is."};
    const HoofHome *home=&game.world.home;
    const HoofHomeMember *m=&home->members[actor()];
    unsigned choice=home_scene.choice;
    int covered=hoof_home_soup_price(home)==0;
    const char *hint="Keep today as it is.";
    plat_text(8,31,resident(actor()),TEAL);
    if(jobs) {
        plat_text(76,31,lab_rank(m->wage_skill),TEAL);
        plat_text(150,31,"Skill",TEAL); number(190,31,m->wage_skill,INK);
        if(choice<3) {
            const HoofLabJob *job=&hoof_lab_jobs[choice];
            plat_text(8,43,"Need skill",INK); number(74,43,job->minimum,INK);
            plat_text(104,43,"Pay",INK); number(130,43,lab_pay(choice),INK);
            plat_text(148,43,"funds",INK);
            plat_text(8,55,"Full",INK); number(38,55,57,INK);
            plat_text(68,55,"Health",INK); number(110,55,35,INK);
            plat_text(144,55,"Rest",INK); number(176,55,job->energy+10u,INK);
            plat_text(8,67,"Now",TEAL);
            number(38,67,m->hunger,m->hunger<57?INK:TEAL);
            number(110,67,m->health,m->health<35?INK:TEAL);
            number(176,67,m->energy,m->energy<job->energy+10u?INK:TEAL);
            hint=m->wage_skill<job->minimum?"Locked. Raise your work skill.":
                m->wage_skill>=job->ceiling?"One day. Pay only at this skill.":
                choice==0?"Gain up to 5 skill. Limit 40.":
                choice==1?"Gain up to 5 skill. Limit 80.":"Gain up to 5 skill. Limit 100.";
        } else {
            plat_text(8,48,"Same desks tomorrow.",INK);
            draw_home_resources(home,67);
        }
    } else {
        plat_text(8,43,choice==2?"Start with 40 rest and 35 health.":
            choice==3?"The kettle stays on until late.":"Each bowl adds 50 full and 20 rest.",INK);
        plat_text(8,55,choice==2 && game.quiet.stage==HOOF_QUIET_KITCHEN ?
            "Make room for three in the pantry." : choice==2?"Make room for two in the pantry.":
            choice==1?"Both gain 8 health and 15 social.":choice==0?
            "Gain 8 health. No food fee.":"No day will pass.",INK);
        draw_home_resources(home,67);
        hint=kitchen_hints[choice];
    }
    for(unsigned i=0;i<4;i++) {
        int y=83+(int)i*13;
        if(choice==i) plat_rect(5,y-2,230,13,MINT);
        plat_text(8,y,choice==i?">":" ",INK);
        plat_text(20,y,jobs ? (i==0 && game.quiet.stage==HOOF_QUIET_LISTEN ? "Catalog in listening room" : lab[i]) :
            i==1&&covered?"Soup for two (shelter pays)":
            i==2 && game.quiet.stage==HOOF_QUIET_KITCHEN ? "Stock shelves (earn 3 food)" : meals[i],INK);
    }
    plat_text(8,136,hint,TEAL);
}

/* An outer district's desk: one line of place, what the picked choice pays,
 * the household's means, then its short list. */
static HOOF_MENU void draw_desk_choices(void)
{
    const DeskText *t=desk_text(home_scene.desk);
    const HoofHomeMember *m=&game.world.home.members[actor()];
    HoofSliceAction action=hoof_home_scene_action(&home_scene);
    unsigned count=hoof_home_scene_count(&home_scene),wage=hoof_desk_wage(action);
    int works=hoof_desk_works(action);
    plat_text(8,31,resident(actor()),TEAL);
    plat_text(116,31,"Skill",TEAL); number(150,31,m->wage_skill,INK);
    plat_text(8,43,t->line,INK);
    if(works) {
        plat_text(8,55,"Pays",TEAL);
        if(wage) { number(38,55,wage,INK); plat_text(54,55,"funds",INK); }
        else plat_text(38,55,"2 food",INK);
        if(home_scene.help) plat_text(92,55,"Help wanted: +6 funds",TEAL);
    } else plat_text(8,55,action==HOOF_ACT_SOUP||action==HOOF_ACT_TWO_SOUPS?"A bowl: 50 full, 20 rest, 8 health.":
        action==HOOF_ACT_OUTING?"Both gain 35 social.":
        action==HOOF_ACT_PERSONAL_CARE?"Gain 40 full, 35 rest, 4 health.":
        action==HOOF_ACT_WORK_PRACTICE?"Gain up to 10 skill.":
        action==HOOF_ACT_SWITCH?"No day will pass.":"It all goes in the pantry.",INK);
    draw_home_resources(&game.world.home,67);
    for(unsigned i=0;i<count;i++) {
        int y=83+(int)i*13;
        if(home_scene.choice==i) plat_rect(5,y-2,230,13,MINT);
        plat_text(8,y,home_scene.choice==i?">":" ",INK);
        plat_text(20,y,i==count-1u?"Maybe tomorrow":
            i==1&&home_scene.desk==HOOF_DESK_CHAPEL&&!hoof_home_soup_price(&game.world.home)?
            "Two bowls (shelter pays)":t->choice[i],INK);
    }
    plat_text(8,136,action==HOOF_ACT_SWITCH?"Keep today as it is.":
        action==HOOF_ACT_MAP&&m->wage_skill<40?"Locked. Reach work skill 40.":
        action==HOOF_ACT_LEAD&&m->wage_skill<80?"Locked. Reach work skill 80.":
        action==HOOF_ACT_TWO_SOUPS||action==HOOF_ACT_OUTING?"One day together. Both skip work.":
        "One day. Housemate keeps a routine.",TEAL);
}

static HOOF_MENU void draw_home_preview(void)
{
    plat_clear(PAPER);
    plat_rect(0,0,240,24,INK);
    plat_text(8,5,"PLAN PREVIEW",PAPER);
    /* The plan names include descenders, so their eight-pixel cells must
     * end inside the existing header rather than spill onto the body. */
    plat_text(8,16,home_plan_name(),MINT);
    home_day_counter(home_preview.day);
    if(home_preview_result==HOOF_HOME_SCENE_NEEDS || home_preview_result==HOOF_HOME_SCENE_STALE) {
        plat_text(8,41,"This plan is not ready.",TEAL);
        plat_text(8,60,home_preview_result==HOOF_HOME_SCENE_NEEDS?
            home_plan_refusal():"Plans changed. Let's ask again.",INK);
        plat_text(8,84,"Go back to choose another plan.",INK);
    } else if(home_preview_result==HOOF_HOME_SCENE_CANCEL) {
        plat_text(8,41,"Maybe tomorrow.",TEAL);
        plat_text(8,60,"No day will pass.",INK);
        plat_text(8,84,"Food, funds and needs stay the same.",INK);
    } else {
        draw_home_members(&home_preview,home_preview_result);
        if(home_preview_result>=HOOF_HOME_SCENE_SOUP)
            draw_station_result(&home_preview,home_preview_result);
        else if(home_preview_result==HOOF_HOME_SCENE_WORK_PRACTICE||home_preview_result==HOOF_HOME_SCENE_LEARN)
            draw_home_work_gain(&home_preview);
        else if(home_preview_result==HOOF_HOME_SCENE_SHIFT) {
            plat_text(8,108,"Shift wage",TEAL);
            number(75,108,8+home_preview.members[actor()].wage_skill/20,INK);
        }
    }
    draw_home_resources(&home_preview,121);
    plat_text(8,134,"Preview only. Nothing spent.",TEAL);
    plat_rect(0,146,240,14,INK);
    plat_text(8,150,notice_ticks?notice:HOOF_A_KEY "/" HOOF_B_KEY " Back  START Save",PAPER);
}

/* The last line of a day's receipt. */
static const char *receipt_note(void)
{
    return home_scene.help&&game.world.home.members[actor()].action==HOOF_HOME_WORK?
               hoof_slice_kitchen_return(&game)?"6 extra funds. Kitchen sent 2 food.":"Help wanted paid 6 extra funds.":
           hoof_slice_kitchen_return(&game)?"Shelter kitchen sent two portions.":
               "Today's food and needs are updated.";
}

static HOOF_MENU void draw_home_day(void)
{
    static const char *const choices[]={"Share supper (2 food)","Usual routine",
        "Rest and eat (2 food)","Maybe tomorrow"};
    static const char *const hints[]={"One day. Share food and company.","One day. Needs come before plans.",
        "One day. Food and rest. No wages.","Keep today as it is."};
    static const char *const pantry_choices[]={"Buy 2 food (12 funds)","Maybe tomorrow"};
    static const char *const work_choices[]={"Practice work (6 funds)","Maybe tomorrow"};
    static const char *const more_choices[]={"Rest for me (1 food)","Learn from housemate","Walk in the park","Maybe tomorrow"};
    static const char *const more_hints[]={"One day. Housemate keeps a routine.","One day. Both study; neither works.",
        "One day. Company, no food or wages.","Keep today as it is."};
    static const char *const market_choices[]={"Buy 2 food (12 funds)","Buy 6 food (30 funds)","Maybe tomorrow"};
    static const char *const desk_choices[]={"Work a paid shift","Practice work (6 funds)","Maybe tomorrow"};
    static const char *const titles[]={"HOME TOGETHER","HOME PANTRY","HOME WORK","",
        "HOUSEHOLD PLANS","PARK MARKET","PARK LAB WORK","MARKET KITCHEN","PARK LAB JOBS",""};
    int town=home_scene.section==HOOF_HOME_TOWN;
    plat_clear(PAPER);
    plat_rect(0,0,240,24,INK);
    plat_text(8,5,town?desk_text(home_scene.desk)->title:titles[home_scene.section],PAPER);
    if(home_scene.open) {
        if(home_scene.section<HOOF_HOME_SECTIONS) {
            plat_text(1,5,"<",MINT); plat_text(232,5,">",MINT);
        }
        plat_text(8,16,HOOF_VIEW_KEY " Preview",MINT);
        if(home_scene.section<HOOF_HOME_SECTIONS||home_scene.section==HOOF_HOME_MORE)
            plat_text(126,16,home_scene.section==HOOF_HOME_MORE?HOOF_LINE_KEYS " Home":HOOF_LINE_KEYS " More",MINT);
        else if(!town) plat_text(126,16,home_scene.section==HOOF_HOME_MARKET?"<> Kitchen":
            home_scene.section==HOOF_HOME_KITCHEN?"<> Baskets":
            home_scene.section==HOOF_HOME_DESK?"<> Jobs":"<> Work desk",MINT);
    }
    home_day_counter(game.world.home.day);
    if(home_scene.open&&(home_scene.section==HOOF_HOME_JOBS||home_scene.section==HOOF_HOME_KITCHEN))
        draw_station_choices(home_scene.section==HOOF_HOME_JOBS);
    else if(home_scene.open&&town) draw_desk_choices();
    else if(home_scene.open) {
        int pantry=home_scene.section==HOOF_HOME_PANTRY;
        int work=home_scene.section==HOOF_HOME_WORK_PAGE;
        int more=home_scene.section==HOOF_HOME_MORE;
        int market=home_scene.section==HOOF_HOME_MARKET;
        int desk=home_scene.section==HOOF_HOME_DESK;
        int care=!home_scene.section&&home_scene.choice==HOOF_HOME_CHOICE_CARE;
        if(work) {
            unsigned skill=game.world.home.members[actor()].wage_skill;
            unsigned next_skill=skill>90?100:skill+10;
            plat_text(8,32,resident(actor()),TEAL);
            plat_text(8,43,skill==100?"Work skill complete.":
                skill%20<10?"Next raise: 2 practices.":"Next raise: 1 practice.",INK);
            plat_text(8,57,"Work skill",TEAL); number(80,57,skill,INK);
            plat_text(101,57,">",INK); number(115,57,next_skill,INK);
            plat_text(8,70,"Usual wage",TEAL); number(80,70,8+skill/20,INK);
            plat_text(101,70,">",INK); number(115,70,8+next_skill/20,INK);
            plat_text(8,83,"Funds",TEAL); number(44,83,game.world.home.funds,INK);
        } else if(more) {
            plat_text(8,32,resident(actor()),TEAL);
            plat_text(8,43,home_scene.choice==1?"Tutor: skill 40 and more than mine.":
                home_scene.choice==2?"We can share the paths for a day.":"One bowl, a blanket, a quiet day.",INK);
            plat_text(8,57,"Market: by the stage. Work: Park Lab.",INK);
            plat_text(8,68,"In town: ask at the Parks Office.",INK);
        } else if(desk) {
            unsigned skill=game.world.home.members[actor()].wage_skill;
            plat_text(8,32,resident(actor()),TEAL);
            plat_text(8,43,"Sort the lab's field receipts.",INK);
            plat_text(8,57,"Work skill",TEAL); number(80,57,skill,INK);
            plat_text(8,70,"Shift wage",TEAL); number(80,70,8+skill/20,INK);
            plat_text(8,83,"Funds",TEAL); number(44,83,game.world.home.funds,INK);
        } else if(market) {
            plat_text(8,32,"The shelter's provisions counter",TEAL);
            plat_text(8,43,"Two portions or a larger basket.",INK);
            plat_text(8,57,"Pay before the day's wages arrive.",INK);
            plat_text(8,68,"Housemate follows their own routine.",INK);
        } else {
            plat_text(8,32,resident(0),TEAL);
            plat_text(8,43,pantry?(actor()==0?"I'll take the basket to the shop.":"Two portions should tide us over."):
                care?"We can let the kettle simmer.":
                actor()==0?"The kettle's back on the stove.":"The big saucepan still has sand.",INK);
            plat_text(8,57,resident(1),TEAL);
            plat_text(8,68,pantry?(actor()==0?"I'll see what needs doing here.":"All right. My turn with the basket."):
                care?"I'll bring two bowls to the sofa.":
                actor()==0?"Nobody is measuring the soup.":"Then I'll take the smaller one.",INK);
        }
        if(pantry||market) draw_home_resources(&game.world.home,83);
        for(unsigned i=0;i<hoof_home_scene_choices(home_scene.section);i++) {
            int y=(!home_scene.section||more?83:99)+(int)i*13;
            if(home_scene.choice==i) plat_rect(5,y-2,230,13,MINT);
            plat_text(8,y,home_scene.choice==i?">":" ",INK);
            plat_text(20,y,work?work_choices[i]:pantry?pantry_choices[i]:more?more_choices[i]:
                market?market_choices[i]:desk?desk_choices[i]:choices[i],INK);
        }
        plat_text(8,136,more?more_hints[home_scene.choice]:
            market?(home_scene.choice==2?"Keep today as it is.":"One day. Shopper earns no wages."):
            desk?(home_scene.choice==2?"Keep today as it is.":home_scene.choice?
                "One day. Practice earns no wages.":"One day. Paid at your current skill."):
            work?(home_scene.choice?"Keep today as it is.":"One day. Practice earns no wages."):
            pantry?(home_scene.choice?"Keep today as it is.":"One day. Shopper earns no wages."):
            hints[home_scene.choice],TEAL);
    } else {
        int care=home_scene.result==HOOF_HOME_SCENE_CARE;
        int work=home_scene.result==HOOF_HOME_SCENE_WORK_PRACTICE||home_scene.result==HOOF_HOME_SCENE_LEARN;
        draw_home_members(&game.world.home,home_scene.result);
        if(home_scene.result>=HOOF_HOME_SCENE_SOUP) {
            draw_station_result(&game.world.home,home_scene.result);
            draw_home_resources(&game.world.home,121);
            plat_text(8,134,receipt_note(),TEAL);
        } else if(work) {
            draw_home_work_gain(&game.world.home);
            draw_home_resources(&game.world.home,121);
            plat_text(8,134,hoof_slice_kitchen_return(&game)?"Shelter kitchen sent two portions.":
                home_scene.result==HOOF_HOME_SCENE_LEARN?"Both studied. No wages today.":"Practice earns no wages today.",TEAL);
        } else if(home_scene.result==HOOF_HOME_SCENE_SHOP||home_scene.result==HOOF_HOME_SCENE_BULK_SHOP) {
            draw_home_resources(&game.world.home,108);
            plat_text(8,121,home_scene.result==HOOF_HOME_SCENE_BULK_SHOP?
                "Bought 6 food for 30 funds.":"Bought 2 food for 12 funds.",INK);
            plat_text(8,134,hoof_slice_kitchen_return(&game)?"Shelter kitchen sent two portions.":
                "Funds include today's real wages.",TEAL);
        } else if(home_scene.result==HOOF_HOME_SCENE_SHIFT||home_scene.result==HOOF_HOME_SCENE_PERSONAL_CARE||
                  home_scene.result==HOOF_HOME_SCENE_OUTING) {
            draw_home_resources(&game.world.home,108);
            if(home_scene.result==HOOF_HOME_SCENE_SHIFT) {
                plat_text(8,121,"Paid shift",TEAL); number(80,121,8+game.world.home.members[actor()].wage_skill/20,INK);
                plat_text(99,121,"funds",INK);
            } else plat_text(8,121,home_scene.result==HOOF_HOME_SCENE_PERSONAL_CARE?
                "One recovery meal. One food used.":"Shared paths. No food or wages.",INK);
            plat_text(8,134,receipt_note(),TEAL);
        } else {
            plat_text(8,113,home_scene.result==HOOF_HOME_SCENE_SUPPER?
            (actor()==0?byline(0,"Two bowls. No forms to file."):byline(1,"Sit down while it's warm.")):
            care?(actor()==0?byline(0,"The forms can wait a day."):byline(1,"I'll put another kettle on.")):
            "The household found its own rhythm.",INK);
            plat_text(8,128,hoof_slice_kitchen_return(&game)?"Shelter kitchen sent two portions.":
                "Today's food and needs are updated.",TEAL);
        }
    }
    plat_rect(0,146,240,14,INK);
    plat_text(8,150,notice_ticks?notice:home_scene.open?
        HOOF_A_KEY " Choose  " HOOF_B_KEY " Back  START Save":
        HOOF_A_KEY " Continue  " HOOF_B_KEY " Back  START Save",PAPER);
}

/* The dark vertical line is the peg bolted into the path. The mint
 * notches belong to the rim. Each row is one exposure at that peg. */
static void draw_plate(int x, int y, int offset)
{
    plat_rect(x,y,64,14,INK);
    plat_rect(x+28,y+1,2,12,PAPER);
    plat_rect(x+26+offset,y+5,6,4,MINT);
    plat_rect(x+22+offset,y+8,6,3,MINT);
}

/* The porter's cue slip keeps the performed tune even if the household
 * edits its song. The four word tiles stay put during playback and entry. */
static unsigned slip_beat(unsigned direction)
{
    static const uint8_t order[4] = {2,0,3,1};
    return order[(direction + game.call.phrase) % HOOF_BEATS];
}

static void slip_sound(void)
{
    if (slip.sound_tick >= 15) return;
    HoofScore cue;
    hoof_score_new(&cue);
    cue.root[0] = game.call.root;
    cue.lyric[0] = game.call.phrase;
    /* A delivery receipt is a duet across the shutters. Use the signed
     * roles even if the player has switched residents or edited the song. */
    cue.cast[0] = (uint8_t)(slip.replay == SLIP_ESCORT ? game.call.escort-1u :
                            slip.replay == SLIP_REPLY ? game.call.caller-1u : actor());
    cue.cast[1] = 1u-cue.cast[0];
    HoofChord chord;
    hoof_score_chord(&cue,0,slip.sound_beat,slip.sound_tick,1,&chord);
    HoofTone t = hoof_voice(&game.profile[cue.cast[0]],chord.tone[0],slip.sound_tick);
    plat_tone(0,t.hz,t.vol,t.wave);
    if (++slip.sound_tick == 15 && slip.replay) {
        if (++slip.sound_beat == HOOF_BEATS) {
            if (slip.replay != SLIP_ESCORT) {
                slip.replay = SLIP_QUIET;
                return;
            }
            slip.replay = SLIP_REPLY;
            slip.sound_beat = 0;
        }
        slip.sound_tick = 0;
    }
}

static void bell_open(void);

static void night_input(uint32_t pressed)
{
    if (pressed & BTN_B) {
        plat_tone(0,0,0,0);
        page = FIELD;
        notice_ticks = 0;
        return;
    }
    if (game.call.stage == HOOF_CALL_IDLE && (pressed & BTN_A)) {
        if (hoof_call_request(&game)) {
            page = FIELD;
            tell("The porter heads for the bandstand.");
            hoof_platform_log("Hoof: night call requested");
        }
    } else if (game.call.stage == HOOF_CALL_EN_ROUTE && (pressed & BTN_A)) {
        if (hoof_call_deliver(&game)) hoof_platform_log("Hoof: night cart received");
    } else if (game.call.stage >= HOOF_CALL_ANSWERED && (pressed & BTN_R) &&
               hoof_slice_near(&game) == HOOF_PLACE_MARKET) {
        bell_open();
        return;
    } else if (game.call.stage >= HOOF_CALL_ANSWERED && (pressed & BTN_A)) {
        slip.sound_tick = slip.sound_beat = 0;
        slip.replay = SLIP_ESCORT;
        notice_ticks = 0;
    } else if (game.call.stage == HOOF_CALL_SCORED && game.call.caller != actor()+1) {
        if (pressed & BTN_A) {
            slip.entered = slip.sound_tick = slip.sound_beat = 0;
            slip.replay = SLIP_HEAR;
            notice_ticks = 0;
        } else {
            static const unsigned keys[] = {BTN_UP,BTN_RIGHT,BTN_DOWN,BTN_LEFT};
            for (unsigned i=0; i<4; ++i) if (pressed & keys[i]) {
                slip.replay = SLIP_QUIET;
                slip.sound_beat = slip_beat(i);
                slip.sound_tick = 0;
                slip.answer[slip.entered++] = (uint8_t)slip.sound_beat;
                notice_ticks = 0;
                if (slip.entered == HOOF_BEATS) {
                    if (hoof_call_answer(&game,slip.answer))
                        hoof_platform_log("Hoof: night cart dispatched");
                    else tell("No lamp. Check the slip and retry.");
                    slip.entered = 0;
                }
                break;
            }
        }
    }
    slip_sound();
}

static HOOF_MENU void draw_night_call(void)
{
    static const char *const directions[] = {"Up","Right","Down","Left"};
    plat_clear(PAPER);
    plat_rect(0,0,240,22,INK);
    plat_text(8,7,"THE NIGHT CALL",MINT);
    plat_text(140,7,at_bandstand(hoof_slice_near(&game)) ? "Shelter hatch" : "Market porter",PAPER);
    switch (game.call.stage) {
    case HOOF_CALL_IDLE:
        plat_text(8,32,"The night cart carries hot broth.",INK);
        plat_text(8,48,game.plates.stage == HOOF_ROUTE_CHALK ?
            "Chalk gets us there by daylight." : "We copied the map for the driver.",TEAL);
        plat_text(8,64,"After dark the shelter shutters up.",INK);
        plat_text(8,80,"Sing to them. A lamp means come in.",INK);
        plat_text(8,101,"Sing at the stage. I'll copy the last",INK);
        plat_text(8,115,"sung line for the cart escort.",INK);
        break;
    case HOOF_CALL_REQUESTED:
        plat_text(8,38,"My slip is blank until you sing.",INK);
        plat_text(8,58,"Sing all four passages on stage.",INK);
        plat_text(8,77,"I need one line with a voice in it.",TEAL);
        plat_text(8,100,"You can set voices at home.",INK);
        break;
    case HOOF_CALL_SCORED:
        if (game.call.caller == actor()+1) {
            plat_text(8,40,"Answer from inside the shelter.",INK);
            plat_text(8,60,"Send your housemate with the cart.",INK);
            plat_text(8,86,HOOF_L_KEY " at home changes residents.",TEAL);
        } else {
            plat_text(8,28,"At the cart / sing these in order",TEAL);
            for (unsigned i=0;i<4;++i) {
                int x=8+(int)i*57;
                int sounding = slip.replay && slip.sound_beat == i;
                plat_rect(x,46,54,18,sounding ? GOLD : INK);
                plat_text(x+2,51,hoof_score_word(game.call.phrase,i),sounding ? INK : PAPER);
                plat_text(x,79,directions[i],TEAL);
                plat_text(x,93,hoof_score_word(game.call.phrase,slip_beat(i)),INK);
                if (i < slip.entered) plat_text(x,111,hoof_score_word(game.call.phrase,slip.answer[i]),TEAL);
            }
        }
        break;
    case HOOF_CALL_EN_ROUTE:
        plat_text(8,38,"One lamp lifts at the shelter door.",TEAL);
        if (at_bandstand(hoof_slice_near(&game))) {
            plat_text(8,62,"The hatch opens beside the stage.",INK);
            plat_text(8,83,"Pass the broth through, pot by pot.",INK);
        } else if (game.call.escort != actor()+1) {
            plat_text(8,62,"Your housemate has the cart.",INK);
            plat_text(8,83,"Switch back at home to finish.",INK);
        } else {
            plat_text(8,62,"They sang it back. Hear that?",INK);
            plat_text(8,83,"Take the paved road to the stage.",INK);
        }
        break;
    case HOOF_BELL_CLEAR:
    case HOOF_BELL_WAITING:
    case HOOF_CALL_ANSWERED:
        plat_text(8,28,"Night shift / delivery signed in",TEAL);
        plat_text(8,42,game.plates.stage == HOOF_ROUTE_CHALK ?
            "Chalk on my boots. Soup on my cuffs." : "A broth stain marks the last turn.",INK);
        plat_text(8,54,game.quiet.stage==HOOF_QUIET_KITCHEN ? "I take breakfast down to the shed." :
                  game.quiet.stage==HOOF_QUIET_LISTEN ? "I mark each turn for the recorders." :
                  "We heard you through the shutters.",INK);
        plat_text(8,71,"Sang from the cart",slip.replay==SLIP_ESCORT ? INK : TEAL);
        plat_text(160,71,resident(game.call.escort-1u),INK);
        plat_text(8,84,"Answered inside",slip.replay==SLIP_REPLY ? INK : TEAL);
        plat_text(160,84,resident(game.call.caller-1u),INK);
        for (unsigned i=0; i<HOOF_BEATS; ++i) {
            int x=8+(int)i*57;
            int sounding=slip.replay && slip.sound_beat==i;
            uint8_t accent=slip.replay==SLIP_REPLY ? MINT : GOLD;
            plat_rect(x,101,54,18,sounding ? accent : INK);
            plat_text(x+2,106,hoof_score_word(game.call.phrase,i),sounding ? INK : PAPER);
        }
        break;
    }
    plat_rect(0,130,240,30,INK);
    if (game.call.stage == HOOF_CALL_EN_ROUTE && at_bandstand(hoof_slice_near(&game)))
        plat_text(8,136,HOOF_A_KEY " Hand over broth",MINT);
    if (game.call.stage >= HOOF_CALL_ANSWERED) {
        plat_text(8,136,HOOF_A_KEY " Hear both voices",MINT);
        if (hoof_slice_near(&game) == HOOF_PLACE_MARKET) plat_text(128,136,HOOF_R_KEY " Bell",GOLD);
    }
    if (game.call.stage == HOOF_CALL_IDLE) plat_text(8,136,HOOF_A_KEY " Take the job",MINT);
    if (game.call.stage == HOOF_CALL_SCORED && game.call.caller != actor()+1)
        plat_text(8,136,HOOF_A_KEY " Hear line  D-pad Sing",MINT);
    plat_text(180,136,HOOF_B_KEY " Leave",PAPER);
    if (notice_ticks) plat_text(8,149,notice,MINT);
}

static HOOF_MENU void draw_plates(void)
{
    plat_clear(PAPER);
    plat_rect(0,0,240,24,INK);
    plat_text(8,8,"PARK LAB / THE RIM PATH",MINT);
    plat_text(190,8,resident(actor()),PAPER);
    const char *button = "Sign plate";
    if (plate_step == HOOF_CASE_BORROW) {
        plat_text(10,31,"A wheel in the chalk",TEAL);
        plat_text(10,49,"A linen cart cut across the rim.",INK);
        plat_text(10,62,"Its wheel wiped out our chalk line.",INK);
        plat_text(10,79,"Did the rim shift, or just the chalk?",INK);
        plat_text(10,92,"Parks lends glass plates. Each peg",INK);
        plat_text(10,105,"has a notch bolted into the path.",INK);
        plat_text(10,120,actor() ? byline(1,"I want a mark we can trust.") :
                  byline(0,"That cart still has to get in."),TEAL);
        button = "Take the plates";
    } else if (plate_step == HOOF_CASE_COMPARE) {
        plat_text(10,29,"Which rim moved against its peg?",INK);
        plat_text(84,45,"WEST",TEAL); plat_text(164,45,"EAST",TEAL);
        plat_text(10,64,"First",INK); plat_text(10,85,"Return",INK);
        draw_plate(71,61,0); draw_plate(151,61,0);
        draw_plate(71,82,11); draw_plate(151,82,0);
        plat_text(10,110,plate_choice ? "<  East  >" : "<  West  >",TEAL);
        button = "File finding";
    } else if (plate_step == HOOF_CASE_POST) {
        plat_text(10,32,"The linen cart is due back.",TEAL);
        plat_text(10,51,"The west edge crept past its peg.",INK);
        plat_text(10,65,"East lined up on both visits.",INK);
        plat_text(10,82,"Use the paved road for deliveries.",INK);
        plat_text(10,96,"How will the next driver find it?",INK);
        plat_text(10,115,plate_choice ? "< Pin a shelter map >" : "< Chalk road arrows >",TEAL);
        button = "Mark route";
    } else if (plate_step == HOOF_CASE_READ) {
        plat_text(10,32,"Shelter delivery board",TEAL);
        plat_text(10,53,route_notice(),INK);
        plat_text(10,72,game.plates.stage == HOOF_ROUTE_CHALK ?
            "White dust rings the cart wheels." : "A driver traced the turn in pencil.",INK);
        plat_text(10,88,game.quiet.stage==HOOF_QUIET_KITCHEN ? "Breakfast before the first delivery." :
                  game.quiet.stage==HOOF_QUIET_LISTEN ? "The lab logs every wheel we hear." :
                  "The driver left a note: 'Dry sheets!'",INK);
        plat_text(10,108,"Route signed by",TEAL);
        plat_text(112,108,resident(game.plates.poster-1u),INK);
        button = "Close";
    } else {
        int west = plate_step == HOOF_CASE_WEST || plate_step == HOOF_CASE_WEST_AGAIN;
        int later = plate_step >= HOOF_CASE_WEST_AGAIN;
        plat_text(10,31,west ? "West rim / peg W" : "East soil / peg E",TEAL);
        plat_text(10,48,later ? "Same peg. The notch faces the road." :
                  "Line the rim up with the fixed peg.",INK);
        draw_plate(82,70,west && later ? 11 : 0);
        plat_text(10,99,later ? "Keep the first plate for comparison." :
                  "Leave the peg here between visits.",INK);
        plat_text(10,114,"Photographer",TEAL); plat_text(100,114,resident(actor()),INK);
    }
    plat_rect(0,134,240,26,INK);
    plat_text(8,138,HOOF_A_KEY,MINT);
    plat_text(25,138,button,PAPER);
    plat_text(173,138,HOOF_B_KEY " Leave",PAPER);
    plat_text(8,150,notice_ticks ? notice : "START Save",MINT);
}

static void log_relief_scene(void)
{
    hoof_platform_logf("Hoof: relief scene stage=%u page=%u actor=%u",
        (unsigned)relief_scene.stage, (unsigned)relief_scene.page, (unsigned)relief_scene.actor);
}

static void open_relief_scene(void)
{
    if (!hoof_relief_scene_begin(&relief_scene, &game.relief, game.watch_confirmed, actor())) return;
    page = RELIEF_SCENE;
    notice_ticks = 0;
    log_relief_scene();
}

/* The two spare dinner bells guard the one-cart bend. This is a view
 * of a shift, not a clock in the world model. Leaving the watch means
 * checking the whole lane again. Once clear there is no time limit. */
static struct {
    unsigned ticks, rings, chime;
} bell;

static void bell_open(void)
{
    plat_tone(0,0,0,0);
    slip.replay = SLIP_QUIET;
    slip.sound_tick = 15;
    page = BELL_WATCH;
    notice_ticks = 0;
    bell.ticks = 0;
    bell.rings = 1;
    bell.chime = 0;
}

static void bell_input(uint32_t pressed)
{
    int shelter = at_bandstand(hoof_slice_near(&game));
    unsigned stage = game.call.stage;
    if (pressed & BTN_B || (shelter && (pressed & BTN_R))) {
        plat_tone(0,0,0,0);
        notice_ticks = 0;
        page = FIELD;
        if (!(pressed & BTN_B)) open_relief_scene();
        return;
    }
    if (bell.ticks < HOOF_BEND_TICKS) ++bell.ticks;
    if (pressed & (BTN_LEFT | BTN_RIGHT)) {
        bell.rings = pressed & BTN_LEFT ? 1 : 2;
        notice_ticks = 0;
    }
    if (pressed & BTN_A) {
        if (stage == HOOF_BELL_CLEAR) {
            bell.ticks = 0;
            bell.chime = 2;
        } else if (stage == HOOF_BELL_WAITING && !shelter) {
            tell("The shelter answers this one.");
        } else if (stage == HOOF_BELL_WAITING && bell.ticks < HOOF_BEND_TICKS) {
            tell("Wait for the last wheel.");
        } else if (hoof_bell_ring(&game,bell.rings,bell.ticks)) {
            bell.ticks = 0;
            bell.chime = bell.rings;
            notice_ticks = 0;
            hoof_platform_log(shelter ? "Hoof: bend cleared" : "Hoof: lane requested");
        } else if (actor()+1 != (shelter ? game.call.caller : game.call.escort)) {
            tell("Switch residents at home.");
        } else {
            tell(shelter ? "Two rings to let the cart in." : "One ring asks for the lane.");
        }
    }
    if (bell.chime) {
        unsigned age = bell.ticks % 15;
        if (bell.ticks >= 15 * bell.chime) {
            plat_tone(0,0,0,0);
            bell.chime = 0;
        } else {
            plat_tone(0,bell.ticks < 15 ? 784 : 1175,(uint8_t)(12 - age*4/5),WAVE_TRIANGLE);
        }
    }
}

/* A miniature elevation of the two sidings. The last wheel crosses the
 * striped post at the same tick that enables the two-ring answer. */
static void bell_cart(int x, int y, int linen)
{
    uint8_t paint = linen ? PAL_RAMP(RAMP_PASTEL_PINK,4) : GOLD;
    plat_rect(x-12,y-8,25,7,INK);
    plat_rect(x-10,y-12,21,8,paint);
    plat_rect(x-8,y-14,17,3,PAPER);
    plat_rect(x-9,y-8,19,2,PAPER);
    plat_rect(x-2,y-12,4,8,TEAL);
    for (int k=-7; k<=7; k+=14) {
        plat_rect(x+k-3,y-3,7,6,INK);
        plat_rect(x+k-1,y-1,3,2,PAPER);
    }
}

static HOOF_MENU void draw_bell(void)
{
    int shelter = at_bandstand(hoof_slice_near(&game));
    int clear = game.call.stage == HOOF_BELL_CLEAR;
    int ask = game.call.stage == HOOF_CALL_ANSWERED;
    int watch = shelter && !clear;
    int ready = bell.ticks == HOOF_BEND_TICKS;
    int travel = (int)bell.ticks * 120 / HOOF_BEND_TICKS;
    int signed_in = actor()+1 == (shelter ? game.call.caller : game.call.escort);
    plat_clear(INK);
    plat_text(8,6,"THE SECOND BELL",MINT);
    plat_text(154,6,shelter ? "Shelter" : "Market",PAPER);
    plat_rect(0,19,240,49,PAL_RAMP(RAMP_SKY,3));
    /* The mill ridge, a crescent and the windows beyond the lane. */
    plat_rect(173,22,10,9,PAPER);
    plat_rect(170,21,10,7,PAL_RAMP(RAMP_SKY,3));
    for (int i=0;i<11;++i) {
        int x=29+17*i, y=33+((i*7)%9);
        plat_rect(x,y,17,43-y,PAL_RAMP(RAMP_SKY,2));
        for (int w=2;w<14;w+=5) plat_rect(x+w,y+2,2,2,(i+w)%3 ? GOLD : TEAL);
        plat_rect(x+4,y-2,9,2,TEAL);
        if (!(i%3)) plat_rect(x+8,y-6,2,5,INK);
    }
    plat_rect(0,42,240,26,TEAL);
    plat_rect(0,53,240,6,PAL_RAMP(RAMP_WOOD,3));
    plat_rect(0,58,240,2,GOLD);
    for (int i=6;i<235;i+=15) plat_rect(i,55,7,1,PAPER);
    for (int x=18;x<240;x+=204) {
        int strike = bell.chime && bell.ticks%15 < 7 && ((x == 18) == (bell.chime == 1));
        int offset = strike ? 3 : 0;
        plat_rect(x-11,24,3,35,INK);
        plat_rect(x+9,24,3,35,INK);
        plat_rect(x-14,23,29,4,TEAL);
        plat_rect(x-10,21,21,3,MINT);
        plat_rect(x-1,27,3,5,INK);
        plat_rect(x-5+offset,31,11,9,GOLD);
        plat_rect(x-8+offset,38,17,3,strike ? PAPER : GOLD);
        plat_rect(x-2+offset,41,5,3,INK);
        plat_rect(x-3+offset,32,3,5,PAPER);
        if (strike) plat_rect(x-14,33,4,2,PAPER);
    }
    plat_rect(73,36,3,24,INK);
    for (int y=36;y<58;y+=6) plat_rect(73,y,3,3,PAPER);
    if (watch) bell_cart(182-travel,50,1);
    bell_cart(45+(clear ? travel : 0),61,0);
    plat_rect(0,68,240,62,PAPER);
    if (clear) {
        plat_text(8,74,"Two rings. The soup cart rolls.",TEAL);
        plat_text(8,87,game.plates.stage == HOOF_ROUTE_CHALK ?
            "A wheel smudges my last arrow." : "I ink two bells onto our map.",INK);
        plat_text(8,99,game.plates.stage == HOOF_ROUTE_CHALK ?
            "I draw it back. Two bells beside it." : "There's a soup ring round the lab.",INK);
        plat_text(8,115,"Market",TEAL);
        plat_text(52,115,resident(game.call.escort-1u),INK);
        plat_text(125,115,"Shelter",TEAL);
        plat_text(177,115,resident(game.call.caller-1u),INK);
    } else if (!ask && !shelter) {
        plat_text(8,75,"One ring. We wait at the stalls.",INK);
        plat_text(8,89,"Send the singer to the shelter.",INK);
        plat_text(8,106,resident(game.call.caller-1u),TEAL);
        plat_text(60,106,signed_in ? "Switch at home" : "On shelter duty",INK);
    } else {
        plat_text(8,74,ask ? "The linen cart met us on the bend." :
            ready ? "Last wheel past the striped post." : "Linen cart coming down the bend.",INK);
        plat_text(8,86,ask ? "We need a bell at each end." :
            "The soup cart waits for your sign.",INK);
        plat_text(8,99,signed_in ? "One bell asks. Two let a cart in." :
            "Switch at home. On duty today",TEAL);
        if (signed_in) {
            plat_rect(bell.rings==1 ? 8 : 122,111,108,15,TEAL);
            plat_text(15,115,"<  ONE   Ask",bell.rings==1 ? PAPER : INK);
            plat_text(130,115,"TWO   Clear  >",bell.rings==2 ? PAPER : INK);
        } else plat_text(8,114,resident((shelter ? game.call.caller : game.call.escort)-1u),INK);
    }
    if (clear) plat_text(8,135,HOOF_A_KEY " Replay",MINT);
    else if ((ask || watch) && signed_in) plat_text(8,135,HOOF_A_KEY " Ring",MINT);
    if (shelter) plat_text(78,135,HOOF_R_KEY " Receipt",PAPER);
    plat_text(178,135,HOOF_B_KEY " Leave",PAPER);
    if (notice_ticks) plat_text(8,148,notice,GOLD);
}

static HOOF_MENU void draw_relief_scene(void)
{
    static const char *const confirm[] = {
        "Accept order", "Pack linens", "Hand over sheets", "File receipt", "Back to field"
    };
    const HoofReliefPage *text = hoof_relief_scene_content(&relief_scene);
    plat_clear(PAPER);
    if (!text) return;
    plat_rect(0,0,240,24,INK);
    plat_text(8,8,"RELIEF / UNITED PARK",MINT);
    plat_text(214,8,relief_scene.page ? "2/2" : "1/2",PAPER);
    plat_text(12,34,text->title,TEAL);
    for (unsigned line = 0; line < 3; ++line) {
        int y = 52 + (int)line * 13;
        plat_text(12,y,text->line[line],INK);
        if (relief_scene.stage == HOOF_RELIEF_FILED && relief_scene.page && line) {
            unsigned credit = line == 1 ? game.relief.courier : game.relief.filer;
            plat_text(108,y,resident(credit ? credit-1u : HOOF_NONE),TEAL);
        }
    }
    plat_rect(12,93,216,1,TEAL);
    plat_image(14,101,&bodies[relief_scene.actor * 16u],1,0,0);
    plat_text(40,99,resident(relief_scene.actor),TEAL);
    plat_text(40,113,text->reply[relief_scene.actor],INK);
    plat_rect(0,134,240,26,INK);
    plat_text(8,138,HOOF_A_KEY,MINT);
    plat_text(20,138,relief_scene.page ? confirm[relief_scene.stage] : "Read on",PAPER);
    plat_text(174,138,HOOF_B_KEY " Leave",PAPER);
    plat_text(8,151,notice_ticks ? notice : "START Save",MINT);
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

/* The household's landform (OPEN_WORLD.md 7.1): drawn when a household
 * that has never walked into the town enters the field, and kept in the
 * save from its first walk into the town. Households that walked the town
 * before landforms existed keep seed 0, the authored ground. */
static void apply_terrain(void)
{
    hoof_town_set_seed(game.terrain_seed);
    hoof_platform_logf("Hoof: terrain seed=%08x hash=%08x", (unsigned)game.terrain_seed,
                       (unsigned)hoof_town_height_hash());
}

static void new_terrain(void)
{
    if (game.terrain_seed || game.seen) return;
    uint32_t t = (uint32_t)hoof_platform_ticks() * 0x9E3779B1u ^ (uint32_t)stride * 0x85EBCA77u;
    t ^= t >> 16; t *= 0x7feb352du; t ^= t >> 15;
    game.terrain_seed = t ? t : 1u;
#ifdef HOOF_LIFE_CAPTURE_SEED
    game.terrain_seed = HOOF_LIFE_CAPTURE_SEED;   /* capture builds only (town_life.inc) */
#endif
    /* The walker starts in the park, which the landform never touches.
     * The GBA (about 29 ms in all) and the PS1 build it over the first
     * ticks, so it is done within a second; the Dreamcast, the PS2 and
     * the PS1's 3D field build it now, before the field builds any
     * district (a landform that arrived later built them all twice). */
#if defined(DOOMO_PLATFORM_GBA) || (defined(HOOF_PS1_SOFT_FILL) && !defined(HOOF_PS1_GPU_FIELD))
    hoof_town_begin_seed(game.terrain_seed);
#else
    hoof_town_set_seed(game.terrain_seed);
#endif
}

static void load(void)
{
    load_status = hoof_platform_load(&game);
    if (load_status == HOOF_SAVE_EMPTY) hoof_slice_new(&game);
    apply_terrain();
    if (load_status >= 0) {
        for (unsigned i=0;i<HOOF_SLICE_PEOPLE;++i) prepare_resident(i,game.wardrobe[i]);
    }
    hoof_platform_logf("Hoof: title load=%d", load_status);
    hoof_platform_stack("load");
}

#include "park_play.inc"

static void open_studio(void)
{
    studio_return = page;
    hoof_studio_open(&game);
    page = STUDIO;
    notice_ticks = 0;
}

void hoof_game_init(void)
{
    /* The seed-independent part of every landform, once (GBA about
     * 0.1 s at boot); a seed then costs only its noise. */
    hoof_town_prepare();
#ifdef DOOMO_PLATFORM_GBA
    iwram_ovl_use(OVL_UI);
#endif
    field_air=field_dash=field_cool=0;
    palette_init();
    textures_init();
    make_district(0);
    hoof_park_prepare();
    hoof_watch_prepare(&imprint);
    load();
}

/* Walking is camera-relative: Up walks away from the camera. The park is
 * walked on its four axes, so the pad turns by the quarter the camera
 * faces. The quarter is kept while a direction is held, and only follows
 * an orbit that passes it by 56 degrees, so a slow orbit never swaps the
 * walker's axis mid-step. The software field never turns (quarter 0). */
static void walk(uint32_t pad)
{
    int dx = 0, dy = 0, dir = -1;
    if (pad & BTN_UP) dir = 0;
    else if (pad & BTN_DOWN) dir = 2;
    else if (pad & BTN_LEFT) dir = 3;
    else if (pad & BTN_RIGHT) dir = 1;
    int off = ((hoof_camera.yaw - walk_quarter * (HOOF_CAM_TURN / 4)) & (HOOF_CAM_TURN - 1));
    if (off > HOOF_CAM_TURN / 2) off = HOOF_CAM_TURN - off;
    if (dir != walk_dir || off > HOOF_CAM_TURN * 56 / 360)
        walk_quarter = hoof_camera_quarter(hoof_camera.yaw);
    walk_dir = dir;
    if (dir >= 0) {
        int w = (dir + walk_quarter) & 3;
        dx = walk_dx[w]; dy = walk_dy[w]; facing = walk_facing[w];
    }
    int old_x = game.x, old_y = game.y;
    if ((dx || dy) && hoof_slice_move(&game, dx, dy)) {
        if (field_dash) (void)hoof_slice_move(&game,dx,dy);
        stride = (stride + 1) & 31;
        step_x = game.x - old_x;
        step_y = game.y - old_y;
        hoof_life_awake = 1;   /* the town wakes with the first step */
    } else stride = 0;
}

/* The 3D fields' camera (park_camera.h). The right stick and L2 / R2
 * orbit; holding the camera button (BTN_X: Square, Dreamcast X) turns the
 * D-pad into orbit (Left / Right) and tilt (Up looks up, Down looks
 * down) and L / R into zoom; a tap of it, or R3, swings the camera back
 * behind the walker at the chase height. Speeds ease in and out, so a
 * tap nudges and a hold sweeps. Returns 1 while the camera button holds
 * the pad, so nothing else reads it. */
static int cam_turn, cam_lift, cam_reach, cam_button, cam_used, cam_homing, cam_home_yaw;
static int cam_goal = HOOF_CAM_RANGE + 1;   /* a tilt the view button asked for; out of range = none */
static int ease_speed(int speed, int want)
{
    if (want > speed) return speed + (want - speed + 3) / 4;
    if (want < speed) return speed - (speed - want + 3) / 4;
    return speed;
}
static int camera_input(uint32_t held, uint32_t pressed)
{
    HoofCamera *c = &hoof_camera;
    int turn = 0, lift = 0, reach = 0;
    int took = (held & BTN_X) != 0;
    int rx = hoof_camera_rx, ry = hoof_camera_ry;
    rx = rx > 24 ? rx - 24 : rx < -24 ? rx + 24 : 0;   /* dead zone of 24 of 128 */
    ry = ry > 24 ? ry - 24 : ry < -24 ? ry + 24 : 0;
    turn += rx * 56 / 104;
    lift += ry * 14 / 104;
    if (held & BTN_L2) turn -= 48;
    if (held & BTN_R2) turn += 48;
    if (took) {
        if (held & BTN_LEFT) turn -= 48;
        if (held & BTN_RIGHT) turn += 48;
        if (held & BTN_UP) lift -= 14;
        if (held & BTN_DOWN) lift += 14;
        if (held & BTN_L) reach -= 14;
        if (held & BTN_R) reach += 14;
        if (held & (BTN_UP|BTN_DOWN|BTN_LEFT|BTN_RIGHT|BTN_L|BTN_R|BTN_L2|BTN_R2)) cam_used = 1;
    }
    if (pressed & BTN_X) cam_used = 0;
    int home = (pressed & BTN_R3) || (cam_button && !took && !cam_used);
    cam_button = took;
    if (home) {
        static const uint8_t world_dir[4] = {2, 3, 1, 0};
        cam_homing = 1;
        cam_home_yaw = world_dir[facing & 3] * (HOOF_CAM_TURN / 4);
    }
    if (turn || lift || reach) cam_homing = 0;
    if (lift) cam_goal = HOOF_CAM_RANGE + 1;
    if (cam_goal <= HOOF_CAM_RANGE) {
        int gap = cam_goal - c->tilt, step = gap / 4 + (gap > 0 ? 4 : gap < 0 ? -4 : 0);
        if (gap > 0 ? step > gap : step < gap) step = gap;
        c->tilt += step;
        if (c->tilt == cam_goal) cam_goal = HOOF_CAM_RANGE + 1;
    }
    cam_turn = ease_speed(cam_turn, turn);
    cam_lift = ease_speed(cam_lift, lift);
    cam_reach = ease_speed(cam_reach, reach);
    if (cam_homing) {
        int gap = ((cam_home_yaw - c->yaw + HOOF_CAM_TURN / 2) & (HOOF_CAM_TURN - 1)) - HOOF_CAM_TURN / 2;
        int step = gap / 5 + (gap > 0 ? 8 : gap < 0 ? -8 : 0);
        if (gap > 0 ? step > gap : step < gap) step = gap;
        c->yaw += step;
        c->tilt -= c->tilt / 5 + (c->tilt > 0 ? 2 : c->tilt < 0 ? -2 : 0);
        if (c->tilt > -3 && c->tilt < 3) c->tilt = 0;
        c->zoom -= c->zoom / 5 + (c->zoom > 0 ? 2 : c->zoom < 0 ? -2 : 0);
        if (c->zoom > -3 && c->zoom < 3) c->zoom = 0;
        if (!gap && !c->tilt && !c->zoom) cam_homing = 0;
    }
    c->yaw = (c->yaw + cam_turn) & (HOOF_CAM_TURN - 1);
    c->tilt += cam_lift;
    c->zoom += cam_reach;
    if (c->tilt < -HOOF_CAM_RANGE) c->tilt = -HOOF_CAM_RANGE;
    if (c->tilt > HOOF_CAM_RANGE) c->tilt = HOOF_CAM_RANGE;
    if (c->zoom < -HOOF_CAM_RANGE) c->zoom = -HOOF_CAM_RANGE;
    if (c->zoom > HOOF_CAM_RANGE) c->zoom = HOOF_CAM_RANGE;
    return took;
}

void hoof_game_sample(uint32_t buttons)
{
    pending_presses |= buttons & ~previous;
    previous = buttons;
}

void hoof_game_tick(uint32_t buttons)
{
    /* A new landform is built a few rows a tick, then logged: on the GBA
     * in the wait before each flip that has room (hoof_game_idle), and a
     * row a tick (about 0.5 ms) only once four seconds have gone by (the
     * household starts in the park, which the landform never touches, and
     * needs about six seconds to leave it); elsewhere eight rows a tick. */
#ifdef DOOMO_PLATFORM_GBA
    static unsigned building;
    int built = hoof_town_terrain_step(0);
    if (built) building = 0;
    else if (++building > 120u) built = hoof_town_terrain_step(1);
    if (built) {
#else
    if (hoof_town_terrain_step(8)) {
#endif
        static unsigned logged;
        if (logged != hoof_town_terrain_generation() && game.terrain_seed) {
            logged = hoof_town_terrain_generation();
            hoof_platform_logf("Hoof: terrain seed=%08x hash=%08x", (unsigned)game.terrain_seed,
                               (unsigned)hoof_town_height_hash());
        }
    }
#if defined(DOOMO_PLATFORM_PS2) && defined(DOOMO_HOOF_SLICE)
    hoof_park_ps2_tick();
#endif
    hoof_game_sample(buttons);
    uint32_t pressed = pending_presses;
    pending_presses = 0;
    step_x = step_y = 0;
#ifdef HOOF_TWO_REFRESHES
    previous_lift=park_lift(field_air);
    play_moved=0;
#endif
    if (notice_ticks) --notice_ticks;
    if (page == FIELD) {
        hoof_life_day = game.world.home.day;
        if (!overview) hoof_life_advance();
        if (field_air) --field_air;
        if (field_dash) --field_dash;
        if (field_cool) --field_cool;
        stone_tick();
    } else if (stone.aim || stone.plink_tick) {
        stone.aim = stone.plinks = stone.plink_tick = 0;
    }
    if (page == TITLE) {
        if (load_status < 0) {
            if (pressed & BTN_START) save();
            if (pressed & BTN_A) load();
            else if (load_status == HOOF_SAVE_IO && (pressed & BTN_B)) {
                hoof_slice_new(&game);
                for (unsigned i=0;i<HOOF_SLICE_PEOPLE;++i) prepare_resident(i,0);
                new_terrain();
                page = FIELD;
                tell("Playing without saving.");
                hoof_platform_log("Hoof: guest fieldwork");
            }
        } else if (pressed & BTN_R) open_creator(TITLE);
        else if (pressed & BTN_L) play_open(TITLE);
        else if (pressed & (BTN_START | BTN_A)) {
            page = FIELD;
            new_terrain();
            hoof_platform_logf("Hoof: enter %s", markers[hoof_slice_near(&game)]);
            log_state();
        }
    } else if (page == PARK_ARCADE) {
        play_input(pressed,buttons|pressed);
    } else if (page == CREATOR) {
        creator_input(pressed,buttons);
    } else if (page == WARDROBE) {
        if (pressed & BTN_START) open_creator(NOTEBOOK);
        else wardrobe_input(pressed);
    } else if (page == STUDIO) {
        if (pressed & BTN_START) {
            hoof_studio_stop();
            save();
        } else if (!hoof_studio_input(&game, pressed)) {
            page = studio_return;
            notice_ticks = 0;
        }
    } else if (page == FIELD && toy_open()) {
        toy_input(pressed, buttons);           /* the loupe or the echo holds the pad */
    } else if (pressed & BTN_START) {
        save();
    } else if (page == QUIET_BEAT) {
        quiet_input(pressed);
    } else if (page == BELL_WATCH) {
        bell_input(pressed);
    } else if (page == NIGHT_CALL) {
        night_input(pressed);
    } else if (page == PLATE_SCENE) {
        if (pressed & BTN_B) { page = FIELD; notice_ticks = 0; }
        else if ((pressed & (BTN_LEFT|BTN_RIGHT)) &&
                 (plate_step == HOOF_CASE_COMPARE || plate_step == HOOF_CASE_POST)) {
            plate_choice ^= 1u;
            notice_ticks = 0;
        } else if (pressed & BTN_A) {
            if (plate_step == HOOF_CASE_READ) { page = FIELD; notice_ticks = 0; }
            else if (plate_step == HOOF_CASE_COMPARE && plate_choice)
                tell("East still meets the same notch.");
            else if (hoof_case_act(&game,plate_step,plate_choice,game.world.campaign.serial+1u)) {
                page = FIELD;
                tell(plate_step == HOOF_CASE_POST ? route_notice() :
                     plate_step == HOOF_CASE_COMPARE ? "West shifted. Tell the shelter." :
                     plate_step == HOOF_CASE_BORROW ? "Plates checked out. Visit both pegs." : "Plate signed and filed.");
                hoof_platform_logf("Hoof: route plates step=%u stage=%u", (unsigned)plate_step,(unsigned)game.plates.stage);
            }
        }
    } else if (page == RELIEF_SCENE) {
        if (pressed & BTN_B) {
            hoof_platform_logf("Hoof: relief scene closed stage=%u", (unsigned)relief_scene.stage);
            hoof_relief_scene_leave(&relief_scene);
            page = FIELD;
            notice_ticks = 0;
        } else if (pressed & BTN_A) {
            int result = hoof_relief_scene_next(&relief_scene, &game.relief, actor());
            if (result == HOOF_SCENE_PAGE) log_relief_scene();
            else if (result == HOOF_SCENE_COMMIT || result == HOOF_SCENE_CLOSE) {
                page = FIELD;
                notice_ticks = 0;
                if (result == HOOF_SCENE_COMMIT) perform_relief();
            }
        }
    } else if(page==HOME_PREVIEW) {
        if(pressed&(BTN_A|BTN_B|HOOF_VIEW_BUTTON)) {
            page=HOME_DAY;
            notice_ticks=0;
        }
    } else if(page==HOME_DAY) {
        if(pressed&BTN_B) {
            hoof_home_scene_leave(&home_scene);
            page=FIELD;
        } else if(!home_scene.open) {
            if(pressed&BTN_A) page=FIELD;
        } else if(pressed&HOOF_VIEW_BUTTON) {
            open_home_preview();
        } else if(pressed&(BTN_L|BTN_R)) {
            hoof_home_scene_more(&home_scene);
            notice_ticks=0;
        } else if(pressed&(BTN_LEFT|BTN_RIGHT)) {
            hoof_home_scene_page(&home_scene,(pressed&BTN_LEFT)?-1:1);
        } else if(pressed&(BTN_UP|BTN_DOWN)) {
            hoof_home_scene_pick(&home_scene,(pressed&BTN_UP)?-1:1);
        } else if(pressed&BTN_A) {
            notice_ticks=0; /* A saved plan does not save the new household day. */
            int result=hoof_home_scene_commit(&home_scene,&game);
            if(hoof_home_scene_success(result)) {
                hoof_platform_logf("Hoof: home day plan=%s day=%u food=%u serial=%u kitchen=%u",
                    result==HOOF_HOME_SCENE_SUPPER?"supper":result==HOOF_HOME_SCENE_CARE?"care":
                    result==HOOF_HOME_SCENE_SHOP?"shop":result==HOOF_HOME_SCENE_WORK_PRACTICE?"practice":
                    result==HOOF_HOME_SCENE_SHIFT?"shift":result==HOOF_HOME_SCENE_LEARN?"learn":
                    result==HOOF_HOME_SCENE_PERSONAL_CARE?"personal":result==HOOF_HOME_SCENE_OUTING?"outing":
                    result==HOOF_HOME_SCENE_BULK_SHOP?"bulk":result==HOOF_HOME_SCENE_SOUP?"soup":
                    result==HOOF_HOME_SCENE_TWO_SOUPS?"two-soups":result==HOOF_HOME_SCENE_STOCK?"stock":
                    result==HOOF_HOME_SCENE_CATALOG?"catalog":result==HOOF_HOME_SCENE_MAP?"map":
                    result==HOOF_HOME_SCENE_LEAD?"lead":"routine",
                    game.world.home.day,
                    (unsigned)game.world.home.food,game.world.campaign.serial,
                    (unsigned)hoof_slice_kitchen_return(&game));
                log_state();
            } else {
                page=FIELD;
                if(result==HOOF_HOME_SCENE_NEEDS) tell(home_plan_refusal());
                else if(result==HOOF_HOME_SCENE_STALE) tell("Plans changed. Let's ask again.");
            }
        }
    } else if (page == PEG_WATCH) {
        if (pressed & BTN_B) { page=FIELD; notice_ticks=0; }
        else if (hoof_watch_tick(pressed,hoof_slice_watch_signed_by(&game,actor())) &&
                 hoof_slice_act(&game,HOOF_ACT_WATCH,game.world.campaign.serial+1u)) {
            if (game.watch_confirmed) {
                tell("Both witnesses signed.");
                hoof_platform_logf("Hoof: peg watch confirmed by %s",resident(actor()));
            } else hoof_platform_logf("Hoof: peg watch signed by %s",resident(actor()));
            log_state();
        }
    } else if (page == FINISHED) {
        if (pressed & (BTN_A | BTN_B)) { page = FIELD; notice_ticks = 0; }
    } else if (pressed & BTN_B) {
        page = page == FIELD ? NOTEBOOK : FIELD;
        notice_ticks = 0;
        if (page == NOTEBOOK) { hoof_platform_log("Hoof: notebook"); log_state(); }
    } else if (page == NOTEBOOK && (pressed & HOOF_VIEW_BUTTON)) {
        play_open(NOTEBOOK);
    } else if (page == NOTEBOOK && (pressed & BTN_UP) && hoof_slice_near(&game) == HOOF_PLACE_HOME) {
        fitting = game.wardrobe[actor()];
        fitting_dir = fitting_tick = 0;
        page = WARDROBE;
        notice_ticks = 0;
    } else if (page == NOTEBOOK && (pressed & BTN_L)) {
        open_studio();
    } else if (page == NOTEBOOK && (pressed & BTN_A)) {
        notebook_page = notebook_page == COLLECTION ? CASE_FILE : COLLECTION;
        notice_ticks = 0;
    } else if (page == NOTEBOOK && (pressed & BTN_LEFT)) {
        notebook_page = notebook_page == HOUSEHOLD_NOTES ? CASE_FILE : HOUSEHOLD_NOTES;
        notice_ticks = 0;
    } else if (page == NOTEBOOK && (pressed & BTN_DOWN) && game.relief.stage == HOOF_RELIEF_FILED &&
               (notebook_page == RELIEF_ORDER || notebook_page == PLATE_NOTES)) {
        notebook_page = notebook_page == RELIEF_ORDER ? PLATE_NOTES : RELIEF_ORDER;
        notice_ticks = 0;
    } else if (page == NOTEBOOK && game.watch_confirmed && (pressed & BTN_RIGHT)) {
        notebook_page = notebook_page == RELIEF_ORDER ? CASE_FILE : RELIEF_ORDER;
        notice_ticks = 0;
    } else if (page == NOTEBOOK && (pressed & BTN_R)) {
        notebook_page = notebook_page == WORK_ORDER ? CASE_FILE : WORK_ORDER;
        notice_ticks = 0;
    } else if (page == FIELD) {
        HoofSlicePlace p = hoof_slice_near(&game);
        if (hoof_camera_free && camera_input(buttons | pressed, pressed)) {
            /* The camera button holds the pad: no walking or actions. */
        } else if (pressed & HOOF_VIEW_BUTTON) {
            /* Raised -> lower -> map. On a 3D field "lower" swings the orbit
             * camera down over the shoulder and the map returns to the
             * chase height; the turn is kept. */
            if (overview) {
                overview = 0; hoof_camera.lower = 0;
                if (hoof_camera_free) cam_goal = 0;
            } else if (!hoof_camera.lower) {
                hoof_camera.lower = 1;
                if (hoof_camera_free) cam_goal = -HOOF_CAM_RANGE;
            } else overview = 1;
        }
        else if (stone.aim) {
            /* Stand still while aiming; L throws. */
            if ((pressed & BTN_L) && !stone.feel) stone_throw();
        } else if ((pressed & BTN_L) && stone_ready(p)) {
            stone.aim = 1;
            stone.mark = 0;
            stone.waited = 0;
            stone.feel = TOY_KIND == HOOF_TOY_THUMB && hoof_press_graded;
            stone.hold = stone.steady = 0;
            notice_ticks = 0;
            hoof_platform_log("Hoof: stone aim");
        } else if ((pressed & BTN_L) && toy_ready(p)) {
            notice_ticks = 0;
            toy_begin();
        }
        else if (p==HOOF_PLACE_NONE && !at_bandstand(p) && !overview &&
                 ((pressed&BTN_R) || ((pressed&BTN_A) && hoof_town_desk(game.x,game.y)==HOOF_DESK_NONE))) {
            if ((pressed&BTN_A) && !field_air) field_air=23;
            if ((pressed&BTN_R) && !field_cool) { field_dash=8; field_cool=34; }
            walk(buttons|pressed);
        } else if ((pressed & BTN_A) && hoof_slice_relief_here(&game)) open_relief_scene();
        else if ((pressed & BTN_A) && p == HOOF_PLACE_SAMPLE && DONE(HOOF_ACT_REPORT)) {
            int signed_here = hoof_slice_watch_signed_by(&game,actor());
            hoof_watch_open(signed_here);
            page=PEG_WATCH;
            notice_ticks=0;
            if (signed_here)
                hoof_platform_logf("Hoof: peg watch read by %s",resident(game.watch_signature-1u));
            else if (game.watch_signature) hoof_platform_log("Hoof: second witness opened");
            else hoof_platform_log("Hoof: peg watch opened");
        } else if (pressed & BTN_A) {
            if (at_bandstand(p)) open_studio();
            else if(game.relief.stage==HOOF_RELIEF_FILED && p==HOOF_PLACE_NONE &&
                    hoof_town_desk(game.x,game.y)==HOOF_DESK_GROCER)
                open_home_day(HOOF_HOME_MARKET);
            else if(game.relief.stage==HOOF_RELIEF_FILED && p==HOOF_PLACE_NONE &&
                    hoof_town_desk(game.x,game.y)==HOOF_DESK_CLINIC)
                open_home_day(HOOF_HOME_MORE);
            else if(p==HOOF_PLACE_NONE && hoof_town_desk(game.x,game.y)!=HOOF_DESK_NONE &&
                    game.relief.stage!=HOOF_RELIEF_FILED)
                tell("Open after the relief order is filed.");
            else if(p==HOOF_PLACE_NONE && hoof_town_desk(game.x,game.y)==HOOF_DESK_PARKS)
                tell_help();
            else if(p==HOOF_PLACE_NONE && desk_text(hoof_town_desk(game.x,game.y)))
                open_home_day(HOOF_HOME_TOWN);
            else if(game.relief.stage==HOOF_RELIEF_FILED &&
                (p==HOOF_PLACE_HOME||p==HOOF_PLACE_MARKET||p==HOOF_PLACE_LAB))
                open_home_day(p==HOOF_PLACE_MARKET?HOOF_HOME_MARKET:
                              p==HOOF_PLACE_LAB?HOOF_HOME_DESK:HOOF_HOME_TOGETHER);
            else if(p==HOOF_PLACE_MARKET) tell("File the shelter receipt first.");
            else perform(contextual(p), p);
        }
        else if ((pressed & BTN_L) && p == HOOF_PLACE_MARKET && game.plates.stage >= HOOF_ROUTE_CHALK) {
            page = NIGHT_CALL;
            slip.entered = 0;
            slip.replay = SLIP_QUIET;
            slip.sound_tick = 15;
            notice_ticks = 0;
        } else if ((pressed & BTN_L) && p != HOOF_PLACE_HOME && hoof_case_here(&game,hoof_case_step(&game))) {
            plate_step = hoof_case_step(&game);
            plate_choice = plate_step == HOOF_CASE_COMPARE ? 1u : 0u;
            page = PLATE_SCENE;
            notice_ticks = 0;
        } else if (pressed & BTN_L) perform(HOOF_ACT_SWITCH, p);
        else if ((pressed & BTN_R) && quiet_here(p)) quiet_open();
        else if ((pressed & BTN_R) && at_bandstand(p) && game.call.stage == HOOF_CALL_EN_ROUTE &&
                 game.call.escort == actor()+1) {
            page = NIGHT_CALL;
            slip.replay = SLIP_QUIET;
            slip.sound_tick = 15;
            notice_ticks = 0;
        } else if ((pressed & BTN_R) && at_bandstand(p) && game.call.stage >= HOOF_BELL_WAITING)
            bell_open();
        else if ((pressed & BTN_R) && at_bandstand(p) && game.relief.stage == HOOF_RELIEF_FILED)
            open_relief_scene();
        else if (pressed & BTN_R) perform(HOOF_ACT_REST, p);
        else walk(buttons | pressed);
    }
    toy_tick(page == FIELD);      /* after the walk: the finder beats on steps */
}

int hoof_game_needs_endpoint(void)
{
#ifdef HOOF_TWO_REFRESHES
    if (page==PARK_ARCADE) return play.state==RUNNING && play_moved;
    int lift=park_lift(field_air);
    return page==FIELD && !overview &&
        (step_x/2 || step_y/2 || midway(previous_lift,lift)!=lift);
#else
    return 0;
#endif
}

void hoof_game_draw(int halfway)
{
    if (plat_draw_skipped()) return;
#ifdef DOOMO_PLATFORM_GBA
    if (page != FIELD || overview) hud_forget();
#endif
    if (page == FIELD) {
        int x = game.x, y = game.y;
        int lift=park_lift(field_air);
#ifdef HOOF_TWO_REFRESHES
        if (halfway && !overview) {
            x-=step_x/2;
            y-=step_y/2;
            lift=midway(previous_lift,lift);
        }
#endif
        field(x,y,lift);
    }
    else if (page == NOTEBOOK) notebook();
    else if (page == PARK_ARCADE) draw_play(halfway);
    else if (page == CREATOR) {
        draw_creator();
#ifdef DOOMO_PLATFORM_GBA
        if (maker.mode!=EDIT_GALLERY && maker.mode!=EDIT_NAME) refresh_preview();
#endif
    }
    else if (page == WARDROBE) draw_wardrobe();
    else if (page == RELIEF_SCENE) draw_relief_scene();
    else if (page == PLATE_SCENE) draw_plates();
    else if (page == QUIET_BEAT) draw_quiet();
    else if (page == BELL_WATCH) draw_bell();
    else if (page == NIGHT_CALL) draw_night_call();
    else if (page == HOME_DAY) draw_home_day();
    else if (page == HOME_PREVIEW) draw_home_preview();
    else if (page == PEG_WATCH) {
        const char *witness = !hoof_slice_watch_signed_by(&game,actor()) ? NULL :
            game.watch_confirmed ? witnesses() : resident(game.watch_signature - 1u);
        hoof_watch_draw(witness,notice_ticks ? notice : NULL);
    }
    else if (page == STUDIO) {
        const DoomoImage *portraits[] = {&bodies[0], &bodies[16]};
        hoof_studio_draw(&game, portraits, notice_ticks ? notice : NULL);
    }
    else cover();
}

/* Spare time before a flip: build a row of a new landform while at least
 * lines_left scanlines (of 228 a vblank) remain. GBA only. */
void hoof_game_idle(int (*lines_left)(void))
{
    while (lines_left() > 48 && !hoof_town_terrain_step(1)) { }
}

void hoof_game_frame(uint32_t buttons)
{
    hoof_game_tick(buttons);
    hoof_game_draw(0);
}
