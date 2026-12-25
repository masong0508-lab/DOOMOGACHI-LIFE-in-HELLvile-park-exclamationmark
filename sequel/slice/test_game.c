/* Drive the real game controller and journal from an existing console save.
 * Rendering captures the same text sent to every port; only platform I/O,
 * pixels and the resident sprite builder are replaced by host doubles. */
/* Dreamcast links both games’ headers into the same main translation unit. */
#include "doomo/home.h"
#include "game.h"
#include "park_camera.h"
#include "home_day.h"
#include "field_toys.h"
#include "doomo/plat_ext.h"
#include "doomo/platform.h"
#include "doomo/lcd48.h"
#include "controls.h"
#include "hoof_platform.h"
#include "doomo/font.h"
#include "doomo/input.h"
#include "doomo/portrait.h"
#include "doomo/look_fields.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks, failures, save_calls, writes;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    if (failures <= 20) fprintf(stderr,"line %d: %s\n",__LINE__,#e); } } while (0)

DoomoMap doomo_map;
static HoofSlice *live;
static uint8_t banks[2][HOOF_SLICE_WIRE];
static int occupied[2], read_error;
static char footer[80],field_message[80];
static int saw_home,rested_meals,health_labels,shop_receipts,work_pages,work_receipts;
static unsigned wage_before,wage_after;
static unsigned preview_day,preview_funds,preview_food;
static int saw_preview;
static char preview_actions[2][32],preview_reason[80],preview_plan[32],work_goal[40];
static unsigned preview_needs[2][3];
static unsigned receipt_skill,receipt_wage;
static int capture_notebook;
static unsigned notebook_text_count;
static struct { int x,y,right; char text[80]; } notebook_text[80];
static const char choose[] = HOOF_A_KEY " Choose  " HOOF_B_KEY " Back  START Save";
static const char next[] = HOOF_A_KEY " Continue  " HOOF_B_KEY " Back  START Save";

static int read_bank(void *ctx,unsigned bank,uint8_t *out,size_t capacity,size_t *size)
{
    (void)ctx;
    if (read_error) return read_error;
    if (!occupied[bank]) return HOOF_SAVE_EMPTY;
    CHECK(bank < 2 && capacity >= HOOF_SLICE_WIRE);
    memcpy(out,banks[bank],HOOF_SLICE_WIRE);
    *size=HOOF_SLICE_WIRE;
    return HOOF_SAVE_LOADED;
}

static int write_bank(void *ctx,unsigned bank,const uint8_t *in,size_t size)
{
    (void)ctx;
    CHECK(bank < 2 && size == HOOF_SLICE_WIRE);
    memcpy(banks[bank],in,size);
    occupied[bank]=1;
    ++writes;
    return 1;
}

static const HoofSliceIO io={NULL,read_bank,write_bank};
int hoof_platform_load(HoofSlice *s) { live=s; return hoof_slice_load(&io,s); }
int hoof_platform_save(HoofSlice *s) { ++save_calls; return hoof_slice_save(&io,s); }
void hoof_platform_log(const char *message) { (void)message; }
void hoof_platform_logf(const char *format,...) { (void)format; }
uint32_t hoof_platform_ticks(void) { return 0; }
void hoof_ground_draw(const DoomoOverworldView *view) { (void)view; }

void textures_init(void) {}
uint32_t doomo_image_new_uid(void) { static uint32_t uid; return ++uid; }
/* No roster here: the town crowd (crowd.inc) finds no citizens and paints nothing. */
const DoomoResident *roster_premade(int id) { (void)id; return NULL; }
int roster_premade_record(int id, DoomoResident *out) { (void)id; memset(out,0,sizeof *out); return 0; }
void res_look(const DoomoResident *r, DoomoLook *out) { (void)r; memset(out,0,sizeof *out); }
uint32_t gene_get(const uint8_t *gene, int field) { (void)gene; (void)field; return 0; }
static unsigned body_renders;
static int body_y;
void bodyspr_render(const DoomoLook *look,int status,int dir,int frame,uint8_t *out)
{
    (void)look; (void)status; (void)dir; (void)frame;
    ++body_renders;
    memset(out,0,BODYSPR_W*BODYSPR_H);
}
void bodyspr_render_deep(const DoomoLook *l,const DoomoDeep *d,int status,int dir,int frame,uint8_t *out)
{
    (void)d;
    bodyspr_render(l,status,dir,frame,out);
}
void figure_render_deep(const DoomoLook *l,const DoomoDeep *d,int status,int expr,int anim,uint8_t *out)
{
    (void)l; (void)d; (void)status; (void)expr; (void)anim;
    memset(out,0,FIGURE_W*FIGURE_H);
}
void portrait_render_deep(const DoomoLook *l,const DoomoDeep *d,int status,int expr,int anim,uint8_t *out)
{
    (void)l; (void)d; (void)status; (void)expr; (void)anim;
    memset(out,0,PORTRAIT_W*PORTRAIT_H);
}
int plat_draw_skipped(void) { return 0; }
void plat_clear(uint8_t color)
{
    (void)color;
    preview_plan[0]=work_goal[0]=0;
    receipt_skill=receipt_wage=UINT32_MAX;
    notebook_text_count=0;
}
void plat_rect(int x,int y,int w,int h,uint8_t color)
{
    (void)h; (void)color;
    /* The 3D field paints its top HUD band first instead of clearing the
     * whole frame (Dec 21): a new screen's text starts there too. */
    if (x==0 && y==0 && w==240) notebook_text_count=0;
}
void plat_checker(int x,int y,int w,int h,uint8_t color)
{
    (void)x; (void)y; (void)w; (void)h; (void)color;
}
void plat_image(int x,int y,const DoomoImage *img,int scale,int flags,uint8_t color)
{
    (void)x; (void)flags; (void)color;
    if (img->w==BODYSPR_W && img->h==BODYSPR_H && scale==1) body_y=y;
}
static unsigned voice_ticks[2],echo_hz;
void plat_tone(int channel,uint16_t hz,uint8_t volume,uint8_t wave)
{
    if (!channel) echo_hz=volume ? hz : 0;
    if (!channel && hz && volume) {
        if (wave==WAVE_PULSE50) ++voice_ticks[0];
        if (wave==WAVE_PULSE25) ++voice_ticks[1];
    }
}
void plat_text(int x,int y,const char *text,uint8_t color)
{
    (void)color;
    /* Hoof uses a 240x160 logical surface; PS1 centers it at (40,40)
     * inside 320x240. Check the entire glyph bounds in both layouts. */
    int right=x+(int)strlen(text)*FONT_ADVANCE-1;
    if(x<0 || right>=240 || y<0 || y+8>160)
        fprintf(stderr,"Text bounds: (%d,%d)..%d: %s\n",x,y,right,text);
    CHECK(x >= 0 && right < 240 && y >= 0 && y+8 <= 160);
    CHECK(x+40 >= 0 && right+40 < 320 && y+40 >= 0 && y+48 <= 240);
    if(capture_notebook && *text) {
        CHECK(notebook_text_count<80 && strlen(text)<80);
        for(unsigned i=0;i<notebook_text_count;i++) {
            int overlaps=x<=notebook_text[i].right && right>=notebook_text[i].x &&
                         y<notebook_text[i].y+8 && y+8>notebook_text[i].y;
            if(overlaps) fprintf(stderr,"Notebook text overlaps: '%s' and '%s'\n",text,notebook_text[i].text);
            CHECK(!overlaps);
        }
        if(notebook_text_count<80) {
            notebook_text[notebook_text_count].x=x;
            notebook_text[notebook_text_count].y=y;
            notebook_text[notebook_text_count].right=right;
            snprintf(notebook_text[notebook_text_count].text,80,"%s",text);
            ++notebook_text_count;
        }
    }
    if (!strcmp(text,"HOME TOGETHER") || !strcmp(text,"HOME PANTRY") || !strcmp(text,"HOME WORK") ||
        !strcmp(text,"HOUSEHOLD PLANS") || !strcmp(text,"PARK MARKET") || !strcmp(text,"PARK LAB WORK") ||
        !strcmp(text,"PARK LAB JOBS") || !strcmp(text,"MARKET KITCHEN") ||
        !strcmp(text,"ST CUDDLES SUPPER") || !strcmp(text,"FERRY CREW") || !strcmp(text,"FARM WORK") ||
        !strcmp(text,"SURVEY HUT") || !strcmp(text,"WASH HOUSE") || !strcmp(text,"THE MILL") ||
        !strcmp(text,"BOAT SHED")) saw_home=1;
    if (!strcmp(text,"HOME WORK")) ++work_pages;
    if (!strcmp(text,"PLAN PREVIEW")) saw_preview=saw_home=1;
    if (saw_preview && x==192 && y==5) preview_day=(unsigned)strtoul(text,NULL,10);
    if (saw_preview && x==8 && y==16) snprintf(preview_plan,sizeof preview_plan,"%s",text);
    if (saw_preview && x==44 && y==121) preview_funds=(unsigned)strtoul(text,NULL,10);
    if (saw_preview && x==160 && y==121) preview_food=(unsigned)strtoul(text,NULL,10);
    if (saw_preview && x==45 && (y==42 || y==81))
        snprintf(preview_actions[y==81],sizeof preview_actions[0],"%s",text);
    if (saw_preview && x==8 && y==60) snprintf(preview_reason,sizeof preview_reason,"%s",text);
    if (saw_preview && (y==53 || y==92) && (x==74 || x==147 || x==211))
        preview_needs[y==92][x==74?0:x==147?1:2]=(unsigned)strtoul(text,NULL,10);
    if (!strcmp(text,"Practiced work")) ++work_receipts;
    if (x==8 && y==43) snprintf(work_goal,sizeof work_goal,"%s",text);
    if (x==80 && y==70) wage_before=(unsigned)strtoul(text,NULL,10);
    if (x==115 && y==70) wage_after=(unsigned)strtoul(text,NULL,10);
    if (x==75 && y==108) receipt_skill=(unsigned)strtoul(text,NULL,10);
    if (x==182 && y==108) receipt_wage=(unsigned)strtoul(text,NULL,10);
    if (!strcmp(text,"Rested and ate")) ++rested_meals;
    if (!strcmp(text,"Health")) ++health_labels;
    if (!strcmp(text,"Bought 2 food for 12 funds.")) ++shop_receipts;
    if (x==5 && y==151) CHECK(right<=174); /* Leave a readable gap before SEL/Y at x186. */
    if (x==5 && y==140) snprintf(field_message,sizeof field_message,"%s",text);
    if (x==8 && y==150) {
        CHECK(strlen(text) < sizeof footer);
        snprintf(footer,sizeof footer,"%s",text);
    }
}

static void press(uint32_t button)
{
    hoof_game_tick(0);
    hoof_game_tick(button);
}

static int notebook_shows(const char *text)
{
    for(unsigned i=0;i<notebook_text_count;i++)
        if(!strcmp(notebook_text[i].text,text)) return 1;
    return 0;
}

static int notebook_number(int x,int y,unsigned value)
{
    char wanted[11];
    snprintf(wanted,sizeof wanted,"%u",value);
    for(unsigned i=0;i<notebook_text_count;i++)
        if(notebook_text[i].x==x && notebook_text[i].y==y &&
           !strcmp(notebook_text[i].text,wanted)) return 1;
    return 0;
}

static void expect_footer(const char *wanted)
{
    footer[0]=0; saw_home=rested_meals=health_labels=shop_receipts=work_pages=work_receipts=0;
    saw_preview=0;
    wage_before=wage_after=UINT32_MAX;
    hoof_game_draw(0);
    CHECK(saw_home);
    if (strcmp(footer,wanted)) {
        ++failures;
        fprintf(stderr,"Home Together footer: expected '%s', got '%s'\n",wanted,footer);
    }
    ++checks;
}

static void save_feedback(int error,const char *controls)
{
    HoofSlice before=*live;
    uint8_t stored[sizeof banks];
    unsigned calls=save_calls, old_writes=writes;
    memcpy(stored,banks,sizeof stored);
    read_error=error;
    press(BTN_START);
    for (unsigned i=0;i<8;i++) hoof_game_tick(BTN_START);
    expect_footer(error ? "Save failed. Progress is in memory." : "Fieldwork saved.");
    CHECK(save_calls == calls+1); /* A held START is one save attempt. */
    CHECK(writes == old_writes+(error ? 0u : 1u));
    if (error) CHECK(!memcmp(stored,banks,sizeof stored));
    else ++before.world.generation;
    CHECK(!memcmp(live,&before,sizeof before));
    read_error=0;
    for (unsigned i=0;i<75;i++) hoof_game_tick(0);
    expect_footer(controls);
    CHECK(save_calls == calls+1 && !memcmp(live,&before,sizeof before));
}

static void controller_walk(int x,int y)
{
    hoof_game_tick(0);
    for (int i=0; i<512 && live->x!=x; ++i) hoof_game_tick(live->x<x?BTN_RIGHT:BTN_LEFT);
    hoof_game_tick(0);
    for (int i=0; i<512 && live->y!=y; ++i) hoof_game_tick(live->y<y?BTN_DOWN:BTN_UP);
    CHECK(live->x==x && live->y==y);
    hoof_game_tick(0);
    CHECK(hoof_slice_valid(live));
}

/* The 3D fields' orbit camera: Up walks away from the lens on every
 * quarter, the camera button holds the pad while it turns the view, and a
 * tap of it swings the lens back behind the walker. */
static void camera_journey(void)
{
    int x0=live->x, y0=live->y;
    hoof_camera_free=1;
    hoof_camera=(HoofCamera){0,1024,0,0};      /* facing east */
    hoof_game_tick(0);
    for (int i=0;i<4;++i) hoof_game_tick(BTN_UP);
    CHECK(live->x>x0 && live->y==y0);
    int x1=live->x;
    hoof_camera.yaw=2048;                        /* facing south: Right walks west */
    hoof_game_tick(0);
    for (int i=0;i<4;++i) hoof_game_tick(BTN_RIGHT);
    CHECK(live->x<x1 && live->y==y0);
    int x2=live->x, yaw=hoof_camera.yaw;
    for (int i=0;i<8;++i) hoof_game_tick(BTN_X|BTN_RIGHT|BTN_UP|BTN_R);
    CHECK(live->x==x2 && live->y==y0);           /* the camera held the pad */
    CHECK(hoof_camera.yaw!=yaw && hoof_camera.tilt<0 && hoof_camera.zoom>0);
    hoof_game_tick(0);
    press(BTN_X);                                /* a tap: back behind the walker */
    for (int i=0;i<60;++i) hoof_game_tick(0);
    CHECK(hoof_camera.yaw==3072 && hoof_camera.tilt==0 && hoof_camera.zoom==0);  /* walking west */
    hoof_camera=(HoofCamera){0,0,0,0};
    hoof_camera_free=0;
    controller_walk(x0,y0);
}

/* The outer districts' desks through the pad: prompt, every choice's page,
 * preview and receipt, with and without the day's help-wanted card. */
static void desk_controller(const HoofSlice *initial)
{
    static const char *const did[]={"Served the supper","Crewed the ferry","Picked at the farm","Worked the survey",
        "Folded the linens","Carried mill sacks","Painted a hull"};
    const char *preview_controls=HOOF_A_KEY "/" HOOF_B_KEY " Back  START Save";
    int carded=0,plain=0;
    for(int desk=HOOF_DESK_TOWN_FIRST;desk<HOOF_DESKS;desk++) for(unsigned day=0;day<16;day++)
        for(unsigned choice=0;choice<=HOOF_DESK_ACTIONS;choice++) {
        int x,y;
        *live=*initial;
        live->world.home.funds=80; live->world.home.food=6; live->world.home.day=day;
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&live->world.home.members[i];
            m->hunger=m->energy=m->social=m->health=80; m->wage_skill=(uint8_t)(day&1?85:20);
        }
        CHECK(hoof_town_desk_spot(desk,&x,&y));
        live->x=(uint16_t)x; live->y=(uint16_t)y;
        live->world.home.members[0].flags&=(uint8_t)~HOOF_HOME_PRESENT;
        int help=hoof_slice_help(live)==desk;
        if(!help&&day>1) continue;
        HoofSliceAction action=hoof_desk_action(desk,choice);
        if(choice&&hoof_desk_action(desk,choice-1u)==HOOF_ACT_SWITCH) continue;
        for(unsigned t=0;t<76;t++) hoof_game_tick(0);   /* the last notice runs out */
        hoof_game_draw(0);
        CHECK(!strncmp(field_message,HOOF_A_KEY " ",strlen(HOOF_A_KEY)+1u));
        HoofSlice before=*live;
        press(BTN_A);
        capture_notebook=1;
        for(unsigned i=0;i<choice;i++) press(BTN_DOWN);
        expect_footer(choose);
        CHECK(notebook_shows("Maybe tomorrow")&&!notebook_shows("Paid shift"));
        CHECK(notebook_shows("Help wanted: +6 funds")==(help&&hoof_desk_works(action)));
        press(BTN_RIGHT); press(BTN_LEFT); press(BTN_L); press(BTN_R);   /* one page: nothing turns */
        expect_footer(choose);
        press(HOOF_VIEW_BUTTON); expect_footer(preview_controls);
        CHECK(!memcmp(live,&before,sizeof before));
        if(action==HOOF_ACT_SWITCH) {
            CHECK(!strcmp(preview_plan,"Maybe tomorrow"));
            press(BTN_A); press(BTN_A);
            CHECK(!memcmp(live,&before,sizeof before));
            capture_notebook=0;
            continue;
        }
        unsigned funds=preview_funds,food=preview_food;
        CHECK(strcmp(preview_plan,"Paid lab shift"));   /* the desk's own words */
        int locked=(action==HOOF_ACT_MAP||action==HOOF_ACT_LEAD)&&!(day&1);
        if(locked) {
            CHECK(!strncmp(preview_reason,"Reach skill",11));
            press(BTN_A); press(BTN_A); capture_notebook=0;
            CHECK(!memcmp(live,&before,sizeof before));
            continue;
        }
        if(hoof_desk_works(action)) CHECK(!strcmp(preview_actions[0],did[desk-HOOF_DESK_TOWN_FIRST]));
        press(BTN_A); press(BTN_A);
        expect_footer(next);
        CHECK(live->world.home.day==day+1u&&live->world.home.funds==funds&&live->world.home.food==food);
        CHECK((notebook_shows("Help wanted paid 6 extra funds.")||notebook_shows("6 extra funds. Kitchen sent 2 food."))==
              (help&&hoof_desk_works(action)));
        if(hoof_desk_works(action)) { if(help) ++carded; else ++plain; }
        capture_notebook=0;
        press(BTN_B);
        /* The field HUD's card and the Parks Office board fit the screen. */
        live->call.stage=HOOF_BELL_CLEAR; live->quiet.stage=HOOF_QUIET_KITCHEN;
        hoof_game_draw(0);
        CHECK(hoof_town_desk_spot(HOOF_DESK_PARKS,&x,&y));
        live->x=(uint16_t)x; live->y=(uint16_t)y;
        press(BTN_A); hoof_game_draw(0);
        CHECK(!strncmp(field_message,"Wanted: ",8));
    }
    CHECK(carded>=7&&plain>=7);
    *live=*initial;
}

static void expanded_controller(const HoofSlice *initial)
{
    static const struct { unsigned section,choice,funds,food; const char *name,*activity; } plans[]={
        {HOOF_HOME_DESK,0,99,8,"Paid lab shift","Worked at Park Lab"},
        {HOOF_HOME_MARKET,1,60,14,"Buy six food","Bought food"},
        {HOOF_HOME_MORE,0,90,7,"Rest and eat for me","Rested and ate"},
        {HOOF_HOME_MORE,1,80,8,"Learn from housemate","Learned work"},
        {HOOF_HOME_MORE,2,80,8,"Walk in the park","Walked together"},
        {HOOF_HOME_KITCHEN,0,85,8,"Hot soup","Ate hot soup"},
        {HOOF_HOME_KITCHEN,1,71,8,"Soup for two","Shared hot soup"},
        {HOOF_HOME_KITCHEN,2,90,10,"Stock shelves","Stocked shelves"},
        {HOOF_HOME_JOBS,0,94,8,"Catalog samples","Cataloged samples"},
        {HOOF_HOME_JOBS,1,103,8,"Map trails","Mapped trails"},
        {HOOF_HOME_JOBS,2,110,8,"Lead a census","Led a census"}
    };
    const char *preview_controls=HOOF_A_KEY "/" HOOF_B_KEY " Back  START Save";
    for(unsigned who=0;who<2;who++) for(unsigned p=0;p<sizeof plans/sizeof plans[0];p++) {
        unsigned section=plans[p].section;
        unsigned place=hoof_home_scene_place(section);
        int second=section==HOOF_HOME_JOBS||section==HOOF_HOME_KITCHEN;
        *live=*initial;
        if(who) press(BTN_L);
        live->world.home.funds=80; live->world.home.food=6;
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&live->world.home.members[i];
            m->hunger=m->energy=m->social=m->health=80;
            m->wage_skill=(uint8_t)(i==who?20:40);
        }
        if(section==HOOF_HOME_JOBS&&plans[p].choice)
            live->world.home.members[who].wage_skill=(uint8_t)(40*plans[p].choice);
        if(place==HOOF_PLACE_LAB) controller_walk(1248,864);
        if(place==HOOF_PLACE_MARKET) controller_walk(640,736);
        occupied[0]=1; occupied[1]=0;
        CHECK(hoof_slice_encode(live,live->world.generation,banks[0],sizeof banks[0]));
        hoof_game_draw(0);
        if(p<2) CHECK(!strcmp(field_message,p?HOOF_A_KEY " Market: choose a food basket":
                                                    HOOF_L_KEY " Route plates  " HOOF_A_KEY " Work desk"));
        HoofSlice before=*live;
        unsigned calls=save_calls;
        uint8_t stored[sizeof banks]; memcpy(stored,banks,sizeof stored);
        press(BTN_A);
        if(section==HOOF_HOME_MORE) press(BTN_R|BTN_A);
        if(second) {
            capture_notebook=1;
            expect_footer(choose);
            CHECK(notebook_shows(section==HOOF_HOME_JOBS?"<> Jobs":"<> Kitchen"));
            press(BTN_RIGHT|BTN_A); press(BTN_DOWN); press(BTN_LEFT);
            expect_footer(choose);
            CHECK(notebook_shows(section==HOOF_HOME_JOBS?"PARK LAB WORK":"PARK MARKET"));
            press(BTN_LEFT);
            expect_footer(choose);
            CHECK(notebook_shows(section==HOOF_HOME_JOBS?"<> Work desk":"<> Baskets"));
        }
        for(unsigned i=0;i<plans[p].choice;i++) press(BTN_DOWN);
        capture_notebook=1;
        expect_footer(choose);
        CHECK(!memcmp(live,&before,sizeof before)&&save_calls==calls);
        press(HOOF_VIEW_BUTTON|BTN_A);
        for(unsigned i=0;i<10;i++) hoof_game_tick(HOOF_VIEW_BUTTON|BTN_A);
        expect_footer(preview_controls);
        CHECK(!strcmp(preview_plan,plans[p].name)&&!strcmp(preview_actions[who],plans[p].activity));
        CHECK(preview_day==1&&preview_funds==plans[p].funds&&preview_food==plans[p].food);
        CHECK(!memcmp(live,&before,sizeof before)&&!memcmp(stored,banks,sizeof stored)&&save_calls==calls);
        if(p==3) CHECK(receipt_skill==30&&receipt_wage==9);
        if(section==HOOF_HOME_JOBS) {
            CHECK(notebook_number(112,108,before.world.home.members[who].wage_skill+5u));
            CHECK(receipt_wage==plans[p].funds-90u);
        }
        if(section==HOOF_HOME_KITCHEN&&plans[p].choice==1)
            CHECK(!strcmp(preview_actions[1u-who],"Shared hot soup"));
        /* Saving a preview commits only the live day, even for offsite
         * work. Going back and holding A cannot confirm a second input. */
        save_feedback(0,preview_controls);
        HoofSlice loaded;
        CHECK(hoof_slice_load(&io,&loaded)==HOOF_SAVE_LOADED);
        CHECK(loaded.world.home.day==0&&loaded.world.home.funds==80&&loaded.world.home.food==6);
        before=*live; calls=save_calls;
        press(BTN_A);
        for(unsigned i=0;i<10;i++) hoof_game_tick(BTN_A);
        expect_footer(choose);
        CHECK(!memcmp(live,&before,sizeof before)&&save_calls==calls);
        press(BTN_A);
        for(unsigned i=0;i<10;i++) hoof_game_tick(BTN_A);
        expect_footer(next);
        CHECK(live->world.home.day==1&&live->world.home.funds==plans[p].funds&&live->world.home.food==plans[p].food);
        CHECK(live->world.home.members[who].flags==(place==HOOF_PLACE_HOME?7:6));
        CHECK(live->world.campaign.serial==before.world.campaign.serial+1u&&save_calls==calls);
        save_feedback(0,next);
        CHECK(hoof_slice_load(&io,&loaded)==HOOF_SAVE_LOADED);
        CHECK(!memcmp(&loaded.world.home,&live->world.home,sizeof loaded.world.home));
        capture_notebook=0;
        press(BTN_B);
        /* Cancel each newly reachable menu after a preview; neither back
         * nor the explicit final choice applies another actual day. */
        before=*live;
        press(BTN_A);
        if(section==HOOF_HOME_MORE) press(BTN_L);
        if(second) press(BTN_RIGHT);
        press(BTN_UP); press(HOOF_VIEW_BUTTON); expect_footer(preview_controls);
        CHECK(!strcmp(preview_plan,"Maybe tomorrow")&&preview_day==1);
        press(BTN_A); press(BTN_A);
        CHECK(!memcmp(live,&before,sizeof before));
    }
    /* The work desk and market must refuse missing opening resources and
     * needs without a partial day; the tutor's real skill gates learning. */
    static const char *const refused[]={"Work needs food, rest and care.","Need 30 funds before shopping.",
        "Need 1 food and an adult at home.","Tutor needs work skill 40.","Both need food, rest and care.",
        "Need 5 funds for one bowl.","Need 9 funds for two bowls.","Need room for two more portions.",
        "Rest first. Need 55 energy.","Reach skill 40 to map trails.","Reach skill 80 to lead a census."};
    for(unsigned p=0;p<sizeof refused/sizeof refused[0];p++) {
        *live=*initial;
        if(p==0) { controller_walk(1248,864); live->world.home.members[0].energy=54; }
        if(p==1) { controller_walk(640,736); live->world.home.funds=29; }
        if(p==2) live->world.home.food=0;
        if(p==4) live->world.home.members[1].energy=54;
        if(plans[p].section==HOOF_HOME_KITCHEN) {
            controller_walk(640,736);
            live->world.home.funds=4; live->world.home.food=98;
        }
        if(plans[p].section==HOOF_HOME_JOBS) {
            controller_walk(1248,864);
            live->world.home.members[0].energy=54;
        }
        HoofSlice before=*live;
        press(BTN_A);
        if(plans[p].section==HOOF_HOME_MORE) press(BTN_R);
        if(plans[p].section==HOOF_HOME_JOBS||plans[p].section==HOOF_HOME_KITCHEN) press(BTN_RIGHT);
        for(unsigned i=0;i<plans[p].choice;i++) press(BTN_DOWN);
        press(HOOF_VIEW_BUTTON); expect_footer(preview_controls);
        CHECK(!strcmp(preview_reason,refused[p])&&preview_day==0&&receipt_skill==UINT32_MAX);
        press(BTN_A); press(BTN_A);
        hoof_game_draw(0);
        CHECK(!strcmp(field_message,refused[p])&&!memcmp(live,&before,sizeof before));
    }
    *live=*initial;
    controller_walk(640,736);
    live->world.home.food=live->world.home.funds=0;
    press(BTN_A); press(BTN_RIGHT); press(BTN_DOWN);
    capture_notebook=1;
    expect_footer(choose);
    CHECK(notebook_shows("Soup for two (shelter pays)"));
    press(BTN_A); expect_footer(next);
    CHECK(live->world.home.funds==0&&live->world.home.day==1);
    press(BTN_B);
    capture_notebook=0;
}

static void read_case(HoofCaseStep step)
{
    CHECK(hoof_case_step(live) == step);
    CHECK(hoof_case_here(live,step));
    HoofSlice before = *live;
    press(BTN_L);
    capture_notebook = 1;
    hoof_game_draw(0);
    CHECK(notebook_shows("PARK LAB / THE RIM PATH"));
    capture_notebook = 0;
    CHECK(!memcmp(live,&before,sizeof before));
}

static void check_scene_text(const char *line)
{
    capture_notebook = 1;
    hoof_game_draw(0);
    CHECK(notebook_shows(line));
    capture_notebook = 0;
}

static void wardrobe_journey(void)
{
    unsigned id=live->world.campaign.life.actor;
    uint32_t serial=live->world.campaign.serial;
    press(BTN_B); press(BTN_UP);
    check_scene_text("HOME WARDROBE");
    unsigned built = body_renders;
    press(BTN_RIGHT); press(BTN_UP); press(BTN_R);
    check_scene_text("Route Visor");
    CHECK(body_renders == built+1);
    for (unsigned i=0; i<64; ++i) {
        hoof_game_tick(0);
        hoof_game_draw(0);
    }
    CHECK(body_renders == built+4);
    press(BTN_START); press(BTN_B);
    CHECK(!live->wardrobe[id] && body_renders == built+4);
    press(BTN_UP); press(BTN_LEFT); press(BTN_DOWN); press(BTN_A);
    CHECK(live->wardrobe[id]==15 && !live->wardrobe[1-id]);
    press(BTN_START);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && live->wardrobe[id]==15);
    CHECK(live->world.campaign.serial==serial);
    press(BTN_UP); press(HOOF_VIEW_BUTTON);
    check_scene_text("Field Jacket");
    press(HOOF_VIEW_BUTTON);
    check_scene_text("Market Overalls");
    press(HOOF_VIEW_BUTTON);
    check_scene_text("Choir Cape");
    built = body_renders;
    press(BTN_A);
    CHECK(body_renders == built+12 && live->wardrobe[id]==63 && !live->wardrobe[1-id]);
    press(BTN_START);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && live->wardrobe[id]==63);
    press(BTN_UP); press(BTN_RIGHT); press(BTN_UP);
    check_scene_text("Choir Cape");
    check_scene_text("Bare head");
    check_scene_text("Everyday");
    press(BTN_B);
    CHECK(live->wardrobe[id]==63);
    press(BTN_UP); press(HOOF_VIEW_BUTTON); press(BTN_RIGHT); press(BTN_UP);
    check_scene_text("Park Hoodie");
    press(BTN_A); press(BTN_B);
    CHECK(!live->wardrobe[id] && !live->wardrobe[1-id]);
    CHECK(live->world.campaign.serial==serial);
}
static void night_delivery(unsigned map)
{
    unsigned caller = live->world.campaign.life.actor + 1;
    controller_walk(640,736);
    press(BTN_L);
    check_scene_text(map ? "We copied the map for the driver." : "Chalk gets us there by daylight.");
    press(BTN_B);
    CHECK(live->call.stage == HOOF_CALL_IDLE);
    press(BTN_L); press(BTN_A);
    CHECK(live->call.stage == HOOF_CALL_REQUESTED);
    uint8_t bank[HOOF_SLICE_WIRE];
    CHECK(hoof_slice_encode(live,1,bank,sizeof bank) && !memcmp(bank+460,"HFX7",4));
    controller_walk(640,864); controller_walk(768,864);
    press(BTN_A); press(BTN_A); press(BTN_B);
    CHECK(live->call.stage == HOOF_CALL_REQUESTED);
    /* Two different household arrangements, including a silent final line. */
    memset(live->score.singers,0,sizeof live->score.singers);
    press(BTN_A); press(BTN_A);
    for (int i=0;i<340;++i) hoof_game_tick(0);
    CHECK(live->call.stage == HOOF_CALL_REQUESTED);
    press(BTN_B);
    live->score.lyric[2] = 6;
    live->score.singers[2] = 3;
    live->score.singers[3] = map ? 3 : 0;
    live->score.lyric[3] = 3;
    press(BTN_A); press(BTN_A);
    for (int i=0;i<340;++i) hoof_game_tick(0);
    unsigned phrase = map ? 3 : 6;
    CHECK(live->call.stage == HOOF_CALL_SCORED && live->call.phrase == phrase && live->call.caller == caller);
    press(BTN_B);
    live->score.lyric[map ? 3 : 2] = 1; /* The porter's slip is already inked. */
    controller_walk(640,736);
    press(BTN_L); check_scene_text("Send your housemate with the cart."); press(BTN_B);
    controller_walk(640,864); controller_walk(224,864); press(BTN_L);
    controller_walk(640,736); press(BTN_L);
    check_scene_text(hoof_score_word(phrase,0));
    press(BTN_A);
    for (int i=0;i<61;++i) hoof_game_tick(0);
    unsigned serial = live->world.campaign.serial;
    for (int i=0;i<4;++i) press(BTN_UP);
    CHECK(live->world.campaign.serial == serial);
    check_scene_text("No lamp. Check the slip and retry.");
    const unsigned keys[] = {BTN_UP,BTN_RIGHT,BTN_DOWN,BTN_LEFT};
    const unsigned order[] = {1,3,0,2};
    for (unsigned i=0;i<4;++i) press(keys[(order[i]+4-phrase%4)%4]);
    CHECK(live->call.stage == HOOF_CALL_EN_ROUTE && live->call.escort == 3-caller);
    HoofSlice invalid = *live;
    invalid.call.escort = invalid.call.caller;
    CHECK(!hoof_slice_valid(&invalid) && !hoof_slice_encode(&invalid,1,bank,sizeof bank));
    invalid = *live;
    invalid.call.phrase = HOOF_PHRASES;
    CHECK(!hoof_slice_valid(&invalid));
    check_scene_text("Take the paved road to the stage.");
    press(BTN_START); press(BTN_B);
    CHECK(hoof_platform_load(live) == HOOF_SAVE_LOADED && !hoof_call_deliver(live));
    controller_walk(640,864); controller_walk(768,864);
    press(BTN_R); check_scene_text("Pass the broth through, pot by pot."); press(BTN_A);
    check_scene_text("Night shift / delivery signed in");
    CHECK(live->call.stage == HOOF_CALL_ANSWERED && !hoof_call_deliver(live));
    press(BTN_START); press(BTN_B);
    CHECK(hoof_platform_load(live) == HOOF_SAVE_LOADED && live->call.stage == HOOF_CALL_ANSWERED);
    controller_walk(640,736); press(BTN_L);
    check_scene_text(hoof_score_word(phrase,3));
    check_scene_text(map ? "A broth stain marks the last turn." : "Chalk on my boots. Soup on my cuffs.");
    HoofSlice receipt=*live;
    voice_ticks[0]=voice_ticks[1]=0;
    press(BTN_A);
    for (int i=1;i<60;++i) hoof_game_tick(0);
    CHECK(voice_ticks[2-caller] == 52 && !voice_ticks[caller-1]);
    for (int i=0;i<70;++i) hoof_game_tick(0);
    CHECK(voice_ticks[0]==52 && voice_ticks[1]==52);
    CHECK(!memcmp(&receipt,live,sizeof receipt));
    /* Preserve the duet. The porter only takes a request from its escort. */
    press(BTN_R);
    check_scene_text("The linen cart met us on the bend.");
    press(BTN_RIGHT); press(BTN_A);
    check_scene_text("One ring asks for the lane.");
    CHECK(!memcmp(&receipt,live,sizeof receipt));
    invalid = receipt;
    invalid.world.campaign.serial = UINT32_MAX;
    CHECK(!hoof_bell_ring(&invalid,1,0));
    press(BTN_LEFT); press(BTN_A);
    check_scene_text("One ring. We wait at the stalls.");
    CHECK(live->call.stage == HOOF_BELL_WAITING &&
          live->world.campaign.serial == receipt.world.campaign.serial+1);
    CHECK(hoof_slice_encode(live,1,bank,sizeof bank) && !memcmp(bank+460,"HFX8",4));
    CHECK(!hoof_bell_ring(live,1,0) && !hoof_bell_ring(live,2,HOOF_BEND_TICKS));
    press(BTN_START); press(BTN_B);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && live->call.stage==HOOF_BELL_WAITING);
    controller_walk(768,864);
    press(BTN_R);
    check_scene_text("Switch at home. On duty today");
    CHECK(!hoof_bell_ring(live,2,HOOF_BEND_TICKS));
    press(BTN_B);
    controller_walk(224,864); press(BTN_L);
    CHECK(live->world.campaign.life.actor+1 == caller);
    CHECK(!hoof_bell_ring(live,2,HOOF_BEND_TICKS));
    controller_walk(768,864);
    CHECK(!strcmp(hoof_call_bearing(live),"HERE"));
    HoofSlice pending = *live;
    press(BTN_R); press(BTN_RIGHT); press(BTN_A);
    check_scene_text("Wait for the last wheel.");
    for (int i=0;i<HOOF_BEND_TICKS;++i) hoof_game_tick(0);
    press(BTN_B); press(BTN_R);
    CHECK(!hoof_bell_ring(live,2,HOOF_BEND_TICKS-1));
    for (int i=0;i<HOOF_BEND_TICKS;++i) hoof_game_tick(0);
    check_scene_text("Last wheel past the striped post.");
    press(BTN_A);
    check_scene_text("Two rings to let the cart in.");
    CHECK(!memcmp(&pending,live,sizeof pending));
    press(BTN_RIGHT); press(BTN_A);
    check_scene_text("Two rings. The soup cart rolls.");
    CHECK(live->call.stage==HOOF_BELL_CLEAR &&
          live->world.campaign.serial==pending.world.campaign.serial+1);
    CHECK(!hoof_bell_ring(live,2,HOOF_BEND_TICKS));
    press(BTN_START); press(BTN_B);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && live->call.stage==HOOF_BELL_CLEAR);
    HoofSlice finished = *live;
    press(BTN_R); press(BTN_A);
    for (int i=0;i<120;++i) hoof_game_tick(0);
    check_scene_text(map ? "I ink two bells onto our map." : "I draw it back. Two bells beside it.");
    press(BTN_B);
    CHECK(!memcmp(&finished,live,sizeof finished));
    controller_walk(640,736); press(BTN_L);
    check_scene_text("Night shift / delivery signed in");
    press(BTN_R);
    check_scene_text("Two rings. The soup cart rolls.");
    press(BTN_B);
}

/* Replay the shed on the actual controllers. Every answer stays local to
 * the visit. Both hands can open it regardless of who signed at the peg. */
static void shed_journey(unsigned lab)
{
    unsigned signer=live->quiet.proposer;
    HoofSlice before=*live;
    unsigned generation=live->world.generation;
    const char *title=lab ? "TUNE THE FOUR NEEDLES" : "TUNE THE FOUR BOWLS";
    press(BTN_R); press(BTN_R);
    check_scene_text(title);
    press(BTN_A);
    check_scene_text("Match the level to the gold line.");
    press(BTN_DOWN); press(BTN_DOWN); press(BTN_DOWN);
    check_scene_text(lab ? "End of the scale." : "One bowl is empty or full.");
    CHECK(notebook_number(26,85,0) && notebook_number(82,85,lab ? 2 : 4));
    press(BTN_B);
    CHECK(!echo_hz && !memcmp(&before,live,sizeof before));
    press(BTN_R); press(BTN_R); press(BTN_UP);
    press(BTN_START);
    CHECK(live->world.generation==generation+1);
    before.world.generation=live->world.generation;
    CHECK(!memcmp(&before,live,sizeof before));
    press(BTN_B);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && !memcmp(&before,live,sizeof before));

    press(BTN_R); press(BTN_R);
    check_scene_text(title);
    for (int i=0;i<4;++i) CHECK(notebook_number(26+56*i,85,2));
    press(BTN_LEFT); press(BTN_RIGHT);
    if (lab) {
        if (signer==1) {
            press(BTN_DOWN); press(BTN_RIGHT); press(BTN_UP); press(BTN_UP);
            press(BTN_RIGHT); press(BTN_UP);
        } else {
            press(BTN_UP); press(BTN_UP); press(BTN_RIGHT); press(BTN_DOWN);
            press(BTN_RIGHT); press(BTN_RIGHT); press(BTN_UP);
        }
    } else {
        press(signer==1 ? BTN_UP : BTN_DOWN);
        press(BTN_RIGHT); press(BTN_RIGHT);
        press(signer==1 ? BTN_DOWN : BTN_UP);
    }
    press(BTN_A);
    check_scene_text("A SMALLER PAIR OF STEPS");
    check_scene_text(signer==1 ? "I nearly filled their path." : "I only counted one of them.");
    hoof_game_tick(0);
    unsigned first=echo_hz;
    for (int i=0;i<32;++i) hoof_game_tick(0);
    CHECK(first && echo_hz==2*first);
    for (int i=0;i<32;++i) hoof_game_tick(0);
    CHECK(!echo_hz);
    press(BTN_A);
    check_scene_text(lab ? "THE FIRST WARNING" : "FIRST BREAKFAST");
    check_scene_text(lab ? "Every cart waits for your all clear." :
                     "Now the first cart waits for dawn.");
    press(BTN_A);
    check_scene_text(lab ? "LISTENING ROOM" : "MORNING KITCHEN");
    press(BTN_R); check_scene_text(title);
    CHECK(notebook_number(26,85,2));
    press(BTN_B);
    CHECK(!memcmp(&before,live,sizeof before));
}

static void quiet_journey(unsigned map, unsigned lab)
{
    unsigned char wire[HOOF_SLICE_WIRE];
    CHECK(live->call.stage == HOOF_BELL_CLEAR && !live->quiet.stage);
    CHECK(hoof_slice_encode(live,1,wire,sizeof wire) && !memcmp(wire+460,"HFX8",4));
    CHECK(!hoof_quiet_act(live,0,0,live->world.campaign.serial)); /* still at market */
    controller_walk(640,864);
    controller_walk(1248,864);
    HoofSlice before=*live;
    press(BTN_R); check_scene_text("THE QUIET BEAT"); press(BTN_B);
    CHECK(!memcmp(&before,live,sizeof before));
    press(BTN_R); press(BTN_A);
    CHECK(live->quiet.stage==HOOF_QUIET_TRACE);
    CHECK(!hoof_quiet_act(live,0,0,before.world.campaign.serial));
    press(BTN_START);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && live->quiet.stage==HOOF_QUIET_TRACE);
    CHECK(hoof_slice_encode(live,1,wire,sizeof wire) && !memcmp(wire+460,"HFXQ",4));
    CHECK(wire[503]==(HOOF_BELL_CLEAR|(HOOF_QUIET_TRACE<<3)));
    controller_walk(1120,864); controller_walk(1120,416);
    CHECK(!strcmp(hoof_quiet_bearing(live),"HERE"));
    before=*live;
    for(unsigned i=0;i<=8;++i) {
        if (i==5+map) continue;
        CHECK(!hoof_quiet_act(live,HOOF_QUIET_TRACE,i,before.world.campaign.serial));
    }
    CHECK(!hoof_quiet_act(live,HOOF_QUIET_TRACE,5+map,before.world.campaign.serial-1));
    CHECK(!memcmp(&before,live,sizeof before));
    press(BTN_R); press(BTN_A);
    check_scene_text("The cord stayed slack. Try again.");
    for(unsigned i=0;i<map+1;++i) press(BTN_RIGHT);
    press(BTN_A); check_scene_text("A wheel hit that beat. Try again.");
    CHECK(!memcmp(&before,live,sizeof before));
    for(unsigned i=0;i<4;++i) press(BTN_RIGHT);
    check_scene_text("Cord alone"); press(BTN_A);
    check_scene_text("Parks withdraws the fill order.");
    CHECK(live->quiet.stage==HOOF_QUIET_VOTE);
    press(BTN_RIGHT); press(BTN_START); press(BTN_B);
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && !live->quiet.proposer);
    CHECK(live->quiet.stage==HOOF_QUIET_VOTE);
    /* Give each signed plan to each resident in turn. */
    if(live->world.campaign.life.actor!=map) {
        controller_walk(1120,864); controller_walk(224,864); press(BTN_L);
        controller_walk(1120,864); controller_walk(1120,416);
    }
    CHECK(live->world.campaign.life.actor==map);
    press(BTN_R);
    if(lab) press(BTN_RIGHT);
    check_scene_text(lab ? "< Listening room >" : "< Morning kitchen >");
    press(BTN_A);
    unsigned proposer=live->world.campaign.life.actor+1;
    CHECK(live->quiet.proposer==proposer);
    CHECK(live->quiet.stage==(lab ? HOOF_QUIET_LAB : HOOF_QUIET_MARKET));
    CHECK(!hoof_quiet_act(live,live->quiet.stage,0,live->world.campaign.serial));
    controller_walk(1120,864); controller_walk(224,864); press(BTN_L);
    CHECK(live->world.campaign.life.actor+1!=proposer);
    controller_walk(lab ? 1248 : 640,864);
    if(!lab) controller_walk(640,736);
    const char *title=lab ? "LISTENING ROOM" : "MORNING KITCHEN";
    press(BTN_R); check_scene_text(title);
    check_scene_text(map ? "A new door on the shelter map." : "Chalk arrows lead to the old shed.");
    press(BTN_A);
    check_scene_text(lab ? "A third mark rises on the paper." : "The driver sets down two bowls.");
    CHECK(live->quiet.stage==(lab ? HOOF_QUIET_LISTEN : HOOF_QUIET_KITCHEN));
    press(BTN_START); press(BTN_B);
    before=*live;
    CHECK(hoof_platform_load(live)==HOOF_SAVE_LOADED && !memcmp(&before,live,sizeof before));
    CHECK(live->quiet.proposer==proposer);
    CHECK(!hoof_quiet_act(live,live->quiet.stage,0,live->world.campaign.serial));
    press(BTN_R); check_scene_text(title); press(BTN_A);
    CHECK(!memcmp(&before,live,sizeof before));
    shed_journey(lab);
    before=*live;
    HoofSlice invalid=before;
    invalid.quiet.proposer=0;
    CHECK(!hoof_slice_valid(&invalid) && !hoof_slice_encode(&invalid,1,wire,sizeof wire));
    invalid=before; invalid.call.stage=HOOF_BELL_WAITING;
    CHECK(!hoof_slice_valid(&invalid));
    invalid=before; invalid.quiet.stage=7;
    CHECK(!hoof_slice_valid(&invalid));
    /* Both shifts are regular paid household days. The preview may not
     * pay twice, even when the two residents shared the opening. */
    HoofSliceAction act=lab ? HOOF_ACT_CATALOG : HOOF_ACT_STOCK;
    HoofSlice base=*live, expected=*live;
    base.quiet=(HoofQuiet){0};
    CHECK(hoof_slice_act(&base,act,base.world.campaign.serial+1));
    CHECK(hoof_slice_act(&expected,act,expected.world.campaign.serial+1));
    CHECK(expected.world.home.food==base.world.home.food+!lab);
    CHECK(expected.world.home.funds==base.world.home.funds+lab*HOOF_QUIET_PAY);
    press(BTN_A); press(BTN_RIGHT);
    if(!lab) { press(BTN_DOWN); press(BTN_DOWN); }
    check_scene_text(lab ? "Catalog in listening room" : "Stock shelves (earn 3 food)");
    press(HOOF_VIEW_BUTTON);
    check_scene_text("PLAN PREVIEW");
    CHECK(notebook_number(44,121,expected.world.home.funds));
    CHECK(notebook_number(160,121,expected.world.home.food));
    CHECK(!memcmp(&before,live,sizeof before));
    press(BTN_B); press(BTN_A);
    CHECK(!memcmp(&expected,live,sizeof expected));
    check_scene_text(lab ? "Cataloged samples" : "Morning kitchen paid 3 food.");
    press(BTN_B);
    invalid=before;
    if(lab) invalid.world.home.funds=HOOF_HOME_FUNDS_MAX-hoof_lab_jobs[0].wage;
    else invalid.world.home.food=HOOF_HOME_FOOD_MAX-2;
    expected=invalid;
    CHECK(!hoof_slice_act(&invalid,act,invalid.world.campaign.serial+1));
    CHECK(!memcmp(&expected,&invalid,sizeof invalid));
}

static void first_crossing(const HoofSlice *initial, unsigned map)
{
    *live = *initial;
    occupied[0] = 1; occupied[1] = 0;
    CHECK(hoof_slice_encode(live,live->world.generation,banks[0],sizeof banks[0]));
    controller_walk(1248,864);
    read_case(HOOF_CASE_BORROW);
    press(BTN_B);
    CHECK(!live->plates.stage && !live->world.campaign.research.stock);
    read_case(HOOF_CASE_BORROW);
    press(BTN_A);
    CHECK(live->plates.stage == HOOF_PLATES_OPEN && live->world.campaign.research.stock == 10);
    int first = map ? 1056 : 1184, second = map ? 1184 : 1056;
    unsigned who = live->world.campaign.life.actor+1;
    controller_walk(first,864);
    controller_walk(first,352);
    read_case(map ? HOOF_CASE_WEST : HOOF_CASE_EAST); press(BTN_A);
    controller_walk(second,352);
    read_case(map ? HOOF_CASE_EAST : HOOF_CASE_WEST); press(BTN_A);
    CHECK(hoof_case_step(live) == HOOF_CASE_WAIT);
    CHECK(live->plates.photographer[0] == who && live->plates.photographer[1] == who);
    CHECK(!hoof_case_act(live,HOOF_CASE_EAST_AGAIN,0,live->world.campaign.serial+1));
    press(BTN_START);
    CHECK(hoof_platform_load(live) == HOOF_SAVE_LOADED && hoof_case_step(live) == HOOF_CASE_WAIT);
    controller_walk(second,864);
    controller_walk(224,864); press(BTN_L);
    press(BTN_A); press(BTN_A); press(BTN_B); /* An actual supper crosses the night. */
    CHECK(live->world.home.day == initial->world.home.day + 1);
    controller_walk(second,864);
    controller_walk(second,352);
    read_case(map ? HOOF_CASE_EAST_AGAIN : HOOF_CASE_WEST_AGAIN); press(BTN_A);
    controller_walk(first,352);
    read_case(map ? HOOF_CASE_WEST_AGAIN : HOOF_CASE_EAST_AGAIN); press(BTN_A);
    CHECK(live->plates.photographer[2] == 3-who && live->plates.photographer[3] == 3-who);
    controller_walk(first,864); controller_walk(1248,864);
    read_case(HOOF_CASE_COMPARE);
    HoofSlice before = *live;
    press(BTN_A); /* East is the control. Misreading it commits nothing. */
    CHECK(!memcmp(&before,live,sizeof before));
    press(BTN_LEFT); press(BTN_A);
    CHECK(hoof_research_done(&live->world.campaign.research,HOOF_IMAGING) && !live->world.campaign.research.stock);
    controller_walk(HOOF_BANDSTAND_X,HOOF_BANDSTAND_Y);
    read_case(HOOF_CASE_POST);
    if (map) press(BTN_RIGHT);
    press(BTN_A);
    CHECK(live->plates.stage == (map ? HOOF_ROUTE_MAP : HOOF_ROUTE_CHALK));
    CHECK(live->plates.analyst == 3-who && live->plates.poster == 3-who);
    press(BTN_START);
    CHECK(hoof_platform_load(live) == HOOF_SAVE_LOADED);
    before = *live;
    CHECK(!hoof_case_act(live,HOOF_CASE_POST,0,live->world.campaign.serial+1));
    read_case(HOOF_CASE_READ); press(BTN_A);
    CHECK(!memcmp(&before,live,sizeof before) && !memcmp(&live->relief,&initial->relief,sizeof live->relief));
    press(BTN_B); press(BTN_RIGHT); press(BTN_DOWN);
    capture_notebook = 1; hoof_game_draw(0);
    CHECK(notebook_shows("ROUTE PLATES") && notebook_shows(map ?
        "Shelter map shows the road in." : "Chalk arrows lead along the road."));
    capture_notebook = 0;
    press(BTN_B);
    night_delivery(map);
    before=*live;
    for (unsigned lab=0;lab<2;++lab) {
        *live=before;
        occupied[0]=1; occupied[1]=0;
        CHECK(hoof_slice_encode(live,live->world.generation,banks[0],sizeof banks[0]));
        quiet_journey(map,lab);
    }
}

#ifdef HOOF_TWO_REFRESHES
static void jump_refresh(void)
{
    /* The second refresh is a presentation operation, including when
     * the camera is stationary. There must be only one jump per press. */
    controller_walk(384,864);
    CHECK(hoof_slice_near(live)==HOOF_PLACE_NONE);
    CHECK(!hoof_game_needs_endpoint());
    body_y=-1;
    hoof_game_draw(0);
    int ground=body_y;
    CHECK(ground>0);
    press(BTN_A);
    HoofSlice takeoff=*live;
    CHECK(hoof_game_needs_endpoint());
    hoof_game_draw(1);
    int middle=body_y;
    hoof_game_draw(0);
    int end=body_y;
    CHECK(end<middle && middle<ground);
    hoof_game_draw(1);
    CHECK(body_y==middle && !memcmp(&takeoff,live,sizeof takeoff));
    for (int tick=0;tick<24;++tick) hoof_game_tick(BTN_A);
    hoof_game_draw(0);
    CHECK(body_y==ground && !hoof_game_needs_endpoint());
    controller_walk(224,864);
}
#endif

/* Skipping stones at a pond: L by the water aims, L again throws, and
 * the mark's distance from the gold middle sets 0 to 7 skips. */
static void field_line(const char *wanted)
{
    field_message[0]=0;
    hoof_game_draw(0);
    if (strcmp(field_message,wanted)) {
        ++failures;
        fprintf(stderr,"Field line: expected '%s', got '%s'\n",wanted,field_message);
    }
    ++checks;
}

static void stone_journey(void)
{
    int x0=live->x, y0=live->y;
    controller_walk(424,1024);
    CHECK(hoof_slice_near(live)==HOOF_PLACE_NONE);
    for (unsigned i=0;i<80;i++) hoof_game_tick(0);
    field_line(HOOF_L_KEY " Skip a stone  " HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash");
    HoofSlice before=*live;
    press(BTN_L);                         /* aim: the mark starts at 0 */
    field_line(HOOF_L_KEY " Throw");
    for (unsigned i=0;i<8;i++) hoof_game_tick(BTN_RIGHT);   /* no walking while aiming */
    CHECK(live->x==424 && live->y==1024);
    hoof_game_tick(0);                    /* the mark reaches the middle */
    hoof_game_tick(BTN_L);
    field_line("Seven skips! Perfect throw.");
    CHECK(!memcmp(live,&before,sizeof before));   /* nothing saved or moved */
    for (unsigned i=0;i<80;i++) hoof_game_tick(0);
    hoof_game_tick(BTN_L); hoof_game_tick(0); hoof_game_tick(BTN_L);
    field_line("One skip.");
    for (unsigned i=0;i<80;i++) hoof_game_tick(0);
    hoof_game_tick(BTN_L);
    for (unsigned i=0;i<4;i++) hoof_game_tick(0);
    hoof_game_tick(BTN_L);
    field_line("3 skips!");
    for (unsigned i=0;i<80;i++) hoof_game_tick(0);
    hoof_game_tick(BTN_L);
    for (unsigned i=0;i<170;i++) hoof_game_tick(0);
    field_line("The stone stays in your pocket.");
    for (unsigned i=0;i<80;i++) hoof_game_tick(0);
    /* Away from the water L is the household switch as before. */
    controller_walk(384,864);
    field_line(HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk");
    controller_walk(x0,y0);
}

/* The console-only field toys (field_toys.inc). Host builds hold all four;
 * none may move the walker or touch the save. */
static int zoom_calls, zoom_q8, zoom_cx, zoom_cy, reverb_mode, rumbles, lcd_present, lcd_draws;
static uint8_t lcd[LCD48_BYTES];
void plat_post_scale(int sx,int sy,int cx,int cy) { CHECK(sx==sy); ++zoom_calls; zoom_q8=sx; zoom_cx=cx; zoom_cy=cy; }
void plat_reverb(int mode) { reverb_mode=mode; }
void plat_rumble(int strength,int ticks) { CHECK(strength>0 && strength<=255 && ticks>0); ++rumbles; }
int plat_lcd48(const uint8_t *bits)
{
    if (bits && lcd_present) { memcpy(lcd,bits,sizeof lcd); ++lcd_draws; }
    return lcd_present;
}

static void idle(unsigned ticks) { while (ticks--) hoof_game_tick(0); }

static void loupe_journey(void)
{
    static const uint16_t stand[5][2]={{352,900},{352,360},{800,780},{1264,620},{768,1080}};
    static const char ready[]=HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk  " HOOF_L_KEY " Loupe";
    HoofSlice saved=*live;
    hoof_toy_kind=HOOF_TOY_LOUPE;
    for (unsigned i=0;i<5;++i) {
        live->x=stand[i][0]; live->y=stand[i][1];
        CHECK(hoof_slice_tile(stand[i][0]/64u,stand[i][1]/64u)!='#' && hoof_slice_tile(stand[i][0]/64u,stand[i][1]/64u)!='~');
        HoofSlice before=*live;
        idle(80);
        for (int k=0;k<60;++k) hoof_game_draw(0);        /* the camera settles */
        field_line(ready);
        press(BTN_L);
        zoom_calls=0; hoof_game_draw(0);
        CHECK(zoom_calls==1 && zoom_q8==512);
        press(BTN_R); press(BTN_R); hoof_game_draw(0);
        CHECK(zoom_q8==1024);
        /* The scaled window never leaves the picture, wherever it looks. */
        for (int k=0;k<200;++k) hoof_game_tick(k<100 ? BTN_LEFT|BTN_UP : BTN_RIGHT|BTN_DOWN);
        hoof_game_draw(0);
        CHECK(zoom_cx==240 && zoom_cy>0 && zoom_cy<=160);
        /* Look at the grain and wait. */
        int seen=0;
        static const uint16_t grain[5][2]={{352,780},{352,232},{800,656},{1290,500},{768,1040}};
        int sx=0,sy=0;
        CHECK(hoof_park_point(grain[i][0],grain[i][1],&sx,&sy) && sx>8 && sx<232 && sy>22 && sy<118);
        /* From the bottom right corner: 210, 104 at 4x. */
        int px=210,py=104;
        for (int k=0;k<200 && !seen;++k) {
            uint32_t b=0;
            if (px>sx+1) { b|=BTN_LEFT; px-=2; }
            if (py>sy+1 && py>35) { b|=BTN_UP; py-=2; }
            hoof_game_tick(b); hoof_game_draw(0);
            seen=!b && k>150;
        }
        idle(20);
        hoof_game_tick(BTN_START);                         /* START does not save here */
        CHECK(!memcmp(live,&before,sizeof before));
        press(BTN_L);
        zoom_calls=0; hoof_game_draw(0);
        CHECK(!zoom_calls);
        if (i<4) field_line(ready);
        else field_line("All five star grains, from a pocket!");
        CHECK(!memcmp(live,&before,sizeof before));
    }
    hoof_toy_kind=0;
    *live=saved;
    idle(80);
}

static uint32_t echo_heard(void)
{
    return echo_hz==392 ? BTN_A : echo_hz==523 ? BTN_B : echo_hz==659 ? BTN_X : echo_hz==784 ? BTN_Y : 0;
}

static void echo_journey(void)
{
    static const char ready[]=HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk  " HOOF_L_KEY " Echo";
    HoofSlice saved=*live;
    live->x=384; live->y=864;
    HoofSlice before=*live;
    hoof_toy_kind=HOOF_TOY_ECHO;
    idle(80);
    field_line(ready);
    press(BTN_L);
    CHECK(reverb_mode==PLAT_REVERB_HALL);
    for (unsigned len=3;len<=8;++len) {
        uint32_t song[8]; unsigned heard=0,quiet=1;
        for (unsigned t=0;t<len*16;++t) {
            hoof_game_tick(0);
            if (t%16==4) hoof_game_draw(0);
            if (quiet && echo_heard() && heard<8) song[heard++]=echo_heard();
            quiet=!echo_hz;
        }
        CHECK(heard==len);
        for (unsigned i=0;i<len;++i) { idle(4); hoof_game_tick(song[i]); CHECK(echo_heard()==song[i]); hoof_game_draw(0); }
        for (unsigned t=0;t<30;++t) hoof_game_tick(0);
    }
    field_line("Eight notes! The hill has no more.");
    CHECK(reverb_mode==PLAT_REVERB_HALL);
    idle(80);
    CHECK(reverb_mode==PLAT_REVERB_OFF);
    /* A wrong answer, a long silence and L each end it. */
    press(BTN_L); idle(50);
    hoof_game_tick(BTN_A); idle(1); hoof_game_tick(BTN_B); idle(1); hoof_game_tick(BTN_X); idle(1);
    hoof_game_tick(BTN_Y); idle(1); hoof_game_tick(BTN_A);
    idle(230);
    field_line(ready);
    press(BTN_L); idle(4); press(BTN_L);
    field_line("The echo fades away.");
    CHECK(!memcmp(live,&before,sizeof before));
    /* The three shapes shared with the notebook work again. */
    idle(80);
    press(BTN_B); press(BTN_B);
    field_line(ready);
    hoof_toy_kind=0;
    *live=saved;
}

static void thumb_journey(void)
{
    HoofSlice saved=*live;
    live->x=424; live->y=1024;
    HoofSlice before=*live;
    hoof_toy_kind=HOOF_TOY_THUMB;
    idle(80);
    /* A pad that never shows a graded press keeps the timing bar. */
    press(BTN_L); field_line(HOOF_L_KEY " Throw");
    for (unsigned i=0;i<9;i++) hoof_game_tick(0);
    hoof_game_tick(BTN_L);
    field_line("Seven skips! Perfect throw.");
    idle(80);
    /* A graded pad: follow the drifting gold for a second, then let go. */
    hoof_press_graded=1; hoof_press_l=40;
    press(BTN_L);
    field_line(HOOF_L_KEY " Hold");
    for (int t=0;t<50;++t) {
        int at=6+(t<48 ? t : 96-t)/6;
        hoof_press_l=(at*255+19)/20;
        hoof_game_tick(BTN_L);
        hoof_game_draw(0);
    }
    hoof_press_l=0; hoof_game_tick(0);
    field_line("Seven skips! Perfect throw.");
    idle(80);
    /* Squeezing flat out is no throw at all. */
    hoof_press_l=255; press(BTN_L);
    for (int t=0;t<20;++t) hoof_game_tick(BTN_L);
    hoof_press_l=0; hoof_game_tick(0);
    field_line("Plop. No skips.");
    idle(80);
    hoof_press_graded=0;
    press(BTN_L); field_line(HOOF_L_KEY " Throw"); hoof_game_tick(0); hoof_game_tick(BTN_L);
    idle(80);
    CHECK(!memcmp(live,&before,sizeof before));
    hoof_toy_kind=0;
    *live=saved;
}

static void finder_journey(void)
{
    static const uint16_t at[6][2]={{160,440},{544,160},{928,220},{1376,640},{1152,1000},{320,1000}};
    static const char ready[]=HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk  " HOOF_L_KEY " Dig";
    HoofSlice saved=*live;
    controller_walk(384,864);
    hoof_toy_kind=HOOF_TOY_FINDER;
    idle(80);
    field_line(HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk");   /* no VMU, no finder */
    lcd_present=1; idle(8);
    field_line(ready);
    CHECK(lcd_draws>0);
    press(BTN_L); field_line("Just dirt. Follow the VMU needle.");
    idle(80);
    for (unsigned i=0;i<6;++i) {
        CHECK(hoof_slice_tile(at[i][0]/64u,at[i][1]/64u)!='#' && hoof_slice_tile(at[i][0]/64u,at[i][1]/64u)!='~');
        live->x=(uint16_t)at[i][0]; live->y=(uint16_t)(at[i][1]+56);
        if (hoof_slice_tile(live->x/64u,live->y/64u)=='#') live->y=(uint16_t)(at[i][1]-56);
        CHECK(hoof_slice_near(live)==HOOF_PLACE_NONE);
        int north=live->y>at[i][1];
        idle(8);
        /* The needle points the way the TV's camera would walk there. */
        CHECK(lcd48_get(lcd,15,north ? 4 : 26));
        rumbles=0;
        for (int k=0;k<6;++k) hoof_game_tick(north ? BTN_UP : BTN_DOWN);
        idle(8);
        CHECK(rumbles>0 && lcd48_get(lcd,11,11) && !lcd48_get(lcd,15,15));   /* the X */
        HoofSlice before=*live;
        press(BTN_L);
        hoof_game_draw(0);
        CHECK(!strncmp(field_message,"Dug up ",7));
        CHECK(!memcmp(live,&before,sizeof before));
        idle(80);
    }
    press(BTN_L); field_line("Every keepsake is home.");
    /* A pulled VMU takes the finder with it. */
    idle(80); lcd_present=0; idle(8);
    field_line(HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk");
    hoof_toy_kind=0;
    *live=saved;
}

static void park_journey(void)
{
    unsigned id=live->world.campaign.life.actor;
    HoofSlice before=*live;
    press(BTN_B); press(BTN_UP); press(BTN_START);
    check_scene_text("CREATOR");
    press(BTN_RIGHT);
    check_scene_text("NAME");
    press(BTN_R); press(BTN_A); press(BTN_RIGHT); press(BTN_A); press(BTN_START);
    press(BTN_UP); press(BTN_LEFT); press(HOOF_VIEW_BUTTON);
    for (unsigned i=0;i<16;++i) {
        check_scene_text("CREATOR");
        press(BTN_START); press(BTN_DOWN); press(BTN_A);
        press(HOOF_VIEW_BUTTON); press(BTN_R);
    }
    press(BTN_START); press(BTN_UP); press(BTN_A);
    check_scene_text("PLAYER CARD");
    press(BTN_B); press(BTN_B); press(BTN_B);
    CHECK(!memcmp(&before,live,sizeof before));

    press(BTN_B); press(BTN_UP); press(BTN_START);
    press(BTN_RIGHT); press(BTN_R); press(BTN_A); press(BTN_RIGHT); press(BTN_A); press(BTN_START);
    press(BTN_R); press(BTN_RIGHT); press(BTN_A); press(BTN_B);
    CHECK(!strcmp(live->profile[id].name,"AB") && !live->profile[1-id].name[0]);
    CHECK(hoof_slice_valid(live));
    unsigned painted=body_renders;
    press(BTN_B); press(BTN_UP); press(BTN_START); press(BTN_A); press(BTN_B);
    CHECK(body_renders==painted);
    press(BTN_B); press(HOOF_VIEW_BUTTON);
    check_scene_text("UNITED PARK / PLAY");
    for (unsigned i=0;i<3;++i) {
        press(BTN_A); press(BTN_B);
        check_scene_text("PAUSED");
        for (int k=0;k<1210;++k) hoof_game_tick(BTN_UP);
        check_scene_text("PAUSED");
        CHECK(!hoof_game_needs_endpoint());
        press(BTN_A);
        CHECK(!hoof_game_needs_endpoint());
        for (int k=0;k<1210;++k) {
            uint32_t pad=i==0 ? BTN_UP : i==1 ? BTN_RIGHT : 0;
            if (i==1 && k>=10) pad=k<19 ? BTN_UP : 0;
            if (k==22) pad|=BTN_A|BTN_R;
            hoof_game_tick(pad);
#ifdef HOOF_TWO_REFRESHES
            if (k==2 || k==22) CHECK(hoof_game_needs_endpoint());
            if (k<45 && hoof_game_needs_endpoint()) {
                hoof_game_draw(1);
                int mid_y=body_y;
                hoof_game_draw(0);
                if (k==22) CHECK(mid_y>body_y);
            }
#else
            CHECK(!hoof_game_needs_endpoint());
#endif
            if (k%32==0) hoof_game_draw(0);
        }
        check_scene_text("PERSONAL BEST");
        CHECK(!hoof_game_needs_endpoint());
        CHECK(live->profile[id].best[i]>=100 && !live->profile[1-id].best[i]);
        press(BTN_A); press(BTN_B); press(BTN_B);
        press(BTN_RIGHT);
    }
    press(BTN_B); press(BTN_B);
    before.profile[id]=live->profile[id];
    CHECK(!memcmp(&before,live,sizeof before));
}

static void gallery_match(void)
{
    HoofSlice before=*live;
    unsigned id=live->world.campaign.life.actor;
    press(BTN_B); press(BTN_UP); press(BTN_START);
    press(BTN_UP);
    for (int i=0;i<16;++i) {
        press(BTN_START); press(BTN_START);
        check_scene_text("GALLERY");
        for (int j=0;j<9;++j) { hoof_game_tick(0); hoof_game_draw(0); }
        press(BTN_LEFT); press(BTN_R); press(BTN_DOWN);
        press(HOOF_VIEW_BUTTON);
        check_scene_text("GALLERY");
        press(HOOF_VIEW_BUTTON); press(BTN_L); press(BTN_UP);
        check_scene_text("GALLERY");
        press(i%2 ? BTN_B : BTN_A);
        check_scene_text("CREATOR");
        press(BTN_R);
    }
    press(BTN_B); press(BTN_B);
    CHECK(!memcmp(&before,live,sizeof before));

    press(BTN_B); press(HOOF_VIEW_BUTTON);
    press(HOOF_VIEW_BUTTON);
    check_scene_text("Player 1 goes first");
    press(BTN_A); press(BTN_B); press(BTN_B);
    check_scene_text("UNITED PARK / PLAY");
    CHECK(!memcmp(&before,live,sizeof before));
    for (int round=0;round<3;++round) {
        press(HOOF_VIEW_BUTTON);
        check_scene_text("PARK RIVALS");
        for (int turn=0;turn<2;++turn) {
            press(BTN_A);
            for (int k=0;k<1202;++k) {
                hoof_game_tick(turn==round && k<20 ? BTN_UP : 0);
                if (k==26) check_scene_text(turn ? "P2" : "P1");
            }
            if (!turn) check_scene_text("Pass the pad to Player 2");
        }
        check_scene_text(!round ? "Player 1 wins!" : round==1 ? "Player 2 wins!" : "Tie game!");
        press(BTN_A); check_scene_text("Player 1 goes first");
        press(BTN_B);
    }
    press(BTN_B); press(BTN_B);
    CHECK(live->world.campaign.life.actor==id);
    CHECK(live->profile[0].best[0]>=100 && live->profile[1].best[0]>=100);
    before.profile[0].best[0]=live->profile[0].best[0];
    before.profile[1].best[0]=live->profile[1].best[0];
    CHECK(!memcmp(&before,live,sizeof before));
}

/* A complete controller route. The test never edits a pickup or a clock.
 * Repeat from a timeout, pass the baton once, then check campaign isolation. */
static void last_light_relay(void)
{
    static const struct { uint8_t held, ticks; } route[] = {
        {BTN_A,1},
        {BTN_UP,12}, {BTN_UP|BTN_LEFT,15}, {BTN_UP,13}, {BTN_UP|BTN_A,1},
        {BTN_UP,5}, {BTN_UP|BTN_RIGHT,40}, {BTN_UP,3}, {BTN_UP|BTN_LEFT,8},
        {BTN_UP,3}, {BTN_UP|BTN_A,1}, {BTN_UP,5}, {BTN_UP|BTN_LEFT,40},
        {BTN_UP,3}, {BTN_UP|BTN_RIGHT,12}, {BTN_UP|BTN_RIGHT|BTN_A,1}, {BTN_UP|BTN_RIGHT,9},
        {0,1},{BTN_R,1},
        {0,1}, {BTN_UP|BTN_LEFT,8}, {BTN_LEFT|BTN_A,1}, {BTN_LEFT,3},
        {BTN_UP|BTN_LEFT,3}, {BTN_UP,10}, {0,3}, {BTN_UP,5},
        {BTN_UP|BTN_RIGHT,1}, {BTN_UP,4}, {BTN_UP|BTN_RIGHT,1}, {BTN_RIGHT,8},
        {BTN_UP|BTN_RIGHT,1}, {BTN_RIGHT,3}, {BTN_UP|BTN_RIGHT|BTN_A,1}, {BTN_RIGHT,3},
        {BTN_DOWN|BTN_RIGHT,2}, {BTN_DOWN,3}, {BTN_DOWN|BTN_RIGHT,1}, {BTN_DOWN,1},
        {BTN_DOWN|BTN_RIGHT,1}, {BTN_DOWN,1}, {BTN_DOWN|BTN_RIGHT,1}, {BTN_DOWN,1},
        {BTN_RIGHT,1}, {0,1}, {BTN_RIGHT,1}, {0,1},
        {BTN_DOWN|BTN_RIGHT,3}, {BTN_DOWN,5}, {BTN_DOWN|BTN_RIGHT,1}, {BTN_DOWN,1},
        {0,1},{BTN_A,1},
        {0,41}, {BTN_LEFT,7}, {0,22}, {BTN_RIGHT,18},
        {BTN_LEFT,7}, {0,33}, {BTN_RIGHT,6}, {0,23},
        {BTN_LEFT,2}, {0,27}, {BTN_LEFT,5}, {0,24},
        {BTN_LEFT,12}, {0,17}, {BTN_RIGHT,25}, {0,4},
    };
    HoofSlice before=*live;
    unsigned saves=save_calls;
    press(BTN_L); press(BTN_START);
    check_scene_text("LAST LIGHT RELAY");
    press(BTN_A);
    press(BTN_START);
    for (unsigned i=0;i<2200;i++) hoof_game_tick(0);
    check_scene_text("PAUSED");
    press(BTN_START);
    for (unsigned i=0;i<2110;i++) hoof_game_tick(0);
    check_scene_text("Time ran out");
    press(BTN_A);
    check_scene_text("Wind tore down the market lights.");
    hoof_game_tick(0);
    for (unsigned j=0; j<sizeof route / sizeof *route; ++j) {
        for (unsigned k=0; k<route[j].ticks; ++k) hoof_game_tick(route[j].held);
        capture_notebook=1;
        hoof_game_draw(0);
        capture_notebook=0;
    }
    check_scene_text("All three lamps restored!");
    check_scene_text("4545");
    press(BTN_A);
    press(BTN_LEFT);
    check_scene_text("LAST LIGHT / STORM");
    check_scene_text("45");
    press(BTN_RIGHT);
    check_scene_text("70");
    press(BTN_LEFT);
    hoof_game_tick(0);
    for (unsigned j=0; j<sizeof route / sizeof *route; ++j) {
        unsigned held=route[j].held;
        if (held&(BTN_LEFT|BTN_RIGHT)) held^=BTN_LEFT|BTN_RIGHT;
        for (unsigned k=0; k<route[j].ticks; ++k) hoof_game_tick(held);
        capture_notebook=1;
        hoof_game_draw(0);
        capture_notebook=0;
    }
    check_scene_text("The last shift gets a ride home.");
    CHECK(!notebook_shows("4545")); /* Different courses keep separate records. */
    press(BTN_A);
    check_scene_text("LAST LIGHT / STORM");
    press(BTN_RIGHT);
    press(BTN_A);
    for (unsigned k=0;k<2101;k++) hoof_game_tick(0);
    check_scene_text("Time ran out");
    check_scene_text("4545");
    press(BTN_B); press(BTN_B);
    CHECK(save_calls==saves && !memcmp(live,&before,sizeof before));
}

int main(int argc,char **argv)
{
    FILE *fixture=argc==2 ? fopen(argv[1],"rb") : NULL;
    if (!fixture) { fprintf(stderr,"Pass the existing home-plan HFS1 fixture.\n"); return 2; }
    CHECK(fread(banks[0],1,HOOF_SLICE_WIRE,fixture) == HOOF_SLICE_WIRE);
    CHECK(fgetc(fixture) == EOF);
    fclose(fixture);
    occupied[0]=1;
    hoof_game_init();
    CHECK(live && live->relief.stage == HOOF_RELIEF_FILED);
    CHECK(live->world.home.day == 0 && hoof_slice_near(live) == HOOF_PLACE_HOME);
    HoofSlice initial=*live;
    last_light_relay();
    press(BTN_A); /* Title to field. */
    camera_journey();
    wardrobe_journey();
#ifdef HOOF_TWO_REFRESHES
    jump_refresh();
#endif
    stone_journey();
    loupe_journey();
    echo_journey();
    thumb_journey();
    finder_journey();
    park_journey();
    gallery_match();
    *live=initial;
    occupied[0]=1; occupied[1]=0;
    CHECK(hoof_slice_encode(live,live->world.generation,banks[0],sizeof banks[0]));

    /* Repaint both cached actors from the restored record. */
    hoof_game_init();
    check_scene_text("Riley");

    /* All selected plans and actual results share the same feedback
     * path. Real journal scanning rejects absent and foreign media. */
    for (unsigned plan=0;plan<4;plan++) {
        HoofSlice before=*live;
        unsigned calls=save_calls;
        press(BTN_A);
        if (plan==3) {
            press(BTN_RIGHT|BTN_A); /* Same-sample paging cannot also confirm. */
            for (unsigned i=0;i<8;i++) hoof_game_tick(BTN_RIGHT|BTN_A);
        }
        else for (unsigned i=0;i<plan;i++) press(BTN_DOWN);
        expect_footer(choose);
        CHECK(!memcmp(live,&before,sizeof before) && save_calls == calls);
        save_feedback(0,choose);
        save_feedback(HOOF_SAVE_IO,choose);
        save_feedback(HOOF_SAVE_FOREIGN,choose);

        /* A later confirmation creates an unsaved day. It must clear the
         * earlier successful-save notice, without silently writing again. */
        press(BTN_START);
        expect_footer("Fieldwork saved.");
        uint8_t stored[sizeof banks];
        memcpy(stored,banks,sizeof stored);
        before=*live; calls=save_calls;
        press(BTN_A);
        expect_footer(next);
        CHECK(live->world.home.day == before.world.home.day+1u);
        CHECK(live->world.generation == before.world.generation);
        CHECK(live->x == before.x && live->y == before.y);
        CHECK(save_calls == calls && !memcmp(stored,banks,sizeof stored));
        if (!plan) CHECK(live->world.home.members[0].action == HOOF_HOME_SOCIAL);
        else if (plan==1) CHECK(live->world.home.members[0].action == HOOF_HOME_WORK);
        else if (plan==2) {
            CHECK(rested_meals==2 && health_labels==2);
            CHECK(live->world.home.members[0].action == HOOF_HOME_REST &&
                  live->world.home.members[1].action == HOOF_HOME_REST);
            CHECK(live->world.home.funds==before.world.home.funds);
            CHECK(live->world.home.members[0].energy==before.world.home.members[0].energy+25);
            CHECK(live->world.home.members[0].health==before.world.home.members[0].health+4);
        }
        if (plan==3) {
            CHECK(shop_receipts==1);
            CHECK(live->world.home.members[0].action==HOOF_HOME_SHOP);
            CHECK(live->world.home.members[1].action==HOOF_HOME_WORK);
            CHECK(live->world.home.funds==before.world.home.funds-12u+9u);
            CHECK(live->world.home.members[0].energy==before.world.home.members[0].energy-15u);
            CHECK(live->world.home.food>=before.world.home.food+2u);
        }
        save_feedback(0,next);
        save_feedback(HOOF_SAVE_IO,next);
        save_feedback(HOOF_SAVE_FOREIGN,next);
        before=*live; calls=save_calls;
        press(BTN_A);
        for (unsigned i=0;i<8;i++) hoof_game_tick(BTN_A);
        CHECK(!memcmp(live,&before,sizeof before) && save_calls == calls);
    }

    /* Save feedback never consumes cancel/back or changes the selected
     * Maybe tomorrow plan into a household action. */
    for (unsigned section=0;section<3;section++) for (unsigned back=0;back<2;back++) {
        HoofSlice before=*live;
        unsigned calls=save_calls;
        press(BTN_A);
        for (unsigned i=0;i<section;i++) press(BTN_RIGHT);
        press(BTN_UP);
        save_feedback(HOOF_SAVE_IO,choose);
        press(back ? BTN_B : BTN_A);
        CHECK(!memcmp(live,&before,sizeof before) && save_calls == calls+1);
    }
    /* Refused purchases keep both the live state and saved card intact;
     * the exact reason appears through the real field message path. */
    HoofSlice healthy=*live;
    static const char *const refusals[]={"Need 12 funds before the workday.",
        "Pantry needs room for two portions.","Shopper needs more rest or care."};
    for (unsigned reason=0;reason<3;reason++) {
        *live=healthy;
        if (!reason) live->world.home.funds=11;
        else if (reason==1) live->world.home.food=98;
        else live->world.home.members[0].energy=39;
        HoofSlice before=*live;
        uint8_t stored[sizeof banks];
        memcpy(stored,banks,sizeof stored);
        unsigned calls=save_calls;
        press(BTN_A); press(BTN_RIGHT); press(BTN_A);
        for (unsigned i=0;i<8;i++) hoof_game_tick(BTN_A);
        field_message[0]=0; hoof_game_draw(0);
        CHECK(!strcmp(field_message,refusals[reason]));
        CHECK(!memcmp(live,&before,sizeof before) && save_calls==calls && !memcmp(stored,banks,sizeof stored));
    }
    *live=healthy;
    /* Work practice has its own page, preserves save feedback, and quotes
     * the actual integer wage. Riley's 20->30 has no immediate raise;
     * Jules's 30->40 raises the next completed work activity from 9 to 10. */
    for (unsigned learner=0;learner<2;learner++) {
        if (live->world.campaign.life.actor!=learner) press(BTN_L);
        for (unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&live->world.home.members[i];
            m->hunger=m->energy=m->social=m->health=80;
            m->wage_skill=(uint8_t)(20+10*i);
        }
        live->world.home.funds=60; live->world.home.food=5;
        HoofSlice before=*live;
        press(BTN_A); press(BTN_LEFT|BTN_A);
        for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_LEFT|BTN_A);
        expect_footer(choose);
        CHECK(work_pages==1 && wage_before==9 && wage_after==(learner?10u:9u));
        CHECK(!strcmp(work_goal,learner?"Next raise: 1 practice.":"Next raise: 2 practices."));
        CHECK(!memcmp(live,&before,sizeof before));
        save_feedback(0,choose);
        save_feedback(HOOF_SAVE_IO,choose);
        press(BTN_START); expect_footer("Fieldwork saved.");
        before=*live;
        unsigned calls=save_calls;
        press(BTN_A); expect_footer(next);
        CHECK(work_receipts==1 && live->world.home.day==before.world.home.day+1u);
        CHECK(receipt_skill==30u+10u*learner && receipt_wage==(learner?10u:9u));
        CHECK(live->world.home.funds==63 && save_calls==calls);
        CHECK(live->world.home.members[learner].action==HOOF_HOME_RESEARCH);
        CHECK(live->world.home.members[learner].wage_skill==30u+10u*learner);
        CHECK(live->world.home.members[learner].energy==58);
        CHECK(live->world.home.members[1u-learner].action==HOOF_HOME_WORK);
        CHECK(live->world.home.members[1u-learner].energy==52);
        before=*live;
        for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_A);
        CHECK(!memcmp(live,&before,sizeof before));
        save_feedback(0,next);
        save_feedback(HOOF_SAVE_IO,next);
        press(BTN_B);
    }
    /* Practice refusals are atomic through the real controller too. A
     * simultaneous navigation/confirm sample must only change the page. */
    healthy=*live;
    static const char *const work_refusals[]={"Need 6 funds before practice.",
        "Work skill is already at its limit.","Practice needs food, rest and care."};
    for (unsigned reason=0;reason<6;reason++) {
        *live=healthy;
        HoofHomeMember *m=&live->world.home.members[live->world.campaign.life.actor];
        m->hunger=m->energy=m->social=m->health=80;
        if (!reason) live->world.home.funds=5;
        else if(reason==1) m->wage_skill=100;
        else if(reason==2) m->hunger=56;
        else if(reason==3) m->energy=54;
        else if(reason==4) m->health=34;
        else m->flags&=(uint8_t)~HOOF_HOME_JOB;
        HoofSlice before=*live;
        uint8_t stored[sizeof banks]; memcpy(stored,banks,sizeof stored);
        unsigned calls=save_calls;
        press(BTN_A); press(BTN_LEFT|BTN_RIGHT|BTN_A);
        for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_LEFT|BTN_RIGHT|BTN_A);
        expect_footer(choose); CHECK(work_pages==1);
        CHECK(!memcmp(live,&before,sizeof before));
        press(BTN_A);
        for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_A);
        field_message[0]=0; hoof_game_draw(0);
        CHECK(!strcmp(field_message,work_refusals[reason<2?reason:2]));
        CHECK(!memcmp(live,&before,sizeof before) && save_calls==calls && !memcmp(stored,banks,sizeof stored));
    }
    *live=healthy;
    press(BTN_A); press(BTN_LEFT);
    ++live->world.campaign.serial; /* An intervening event invalidates the open plan. */
    HoofSlice stale=*live;
    unsigned stale_calls=save_calls;
    press(BTN_A);
    for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_A);
    field_message[0]=0; hoof_game_draw(0);
    CHECK(!strcmp(field_message,"Plans changed. Let's ask again."));
    CHECK(!memcmp(live,&stale,sizeof stale) && save_calls==stale_calls);
    hoof_game_draw(0); /* The home field footer also fits the port labels. */
    /* Looking ahead must run the real selected plan on a private snapshot.
     * SELECT/Y plus A cannot confirm, and returning with A cannot spend a day. */
    *live=initial;
    live->world.home.funds=60; live->world.home.food=5;
    for(unsigned i=0;i<2;i++) {
        HoofHomeMember *m=&live->world.home.members[i];
        m->hunger=m->energy=m->social=m->health=80;
        m->wage_skill=(uint8_t)(20+10*i);
    }
    press(BTN_A); press(BTN_LEFT);
    HoofSlice before_preview=*live;
    unsigned preview_calls=save_calls;
    uint8_t preview_banks[sizeof banks]; memcpy(preview_banks,banks,sizeof banks);
    press(HOOF_VIEW_BUTTON|BTN_A);
    for(unsigned i=0;i<8;i++) hoof_game_tick(HOOF_VIEW_BUTTON|BTN_A);
    saw_preview=0; preview_day=preview_funds=preview_food=UINT32_MAX;
    work_receipts=0; hoof_game_draw(0);
    CHECK(saw_preview && preview_day==1 && preview_funds==63 && preview_food==7);
    CHECK(work_receipts==1);
    CHECK(!strcmp(preview_plan,"Practice work") && receipt_skill==30 && receipt_wage==9);
    CHECK(!memcmp(live,&before_preview,sizeof before_preview) && save_calls==preview_calls);
    CHECK(!memcmp(banks,preview_banks,sizeof banks));
    press(BTN_A); expect_footer(choose);
    for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_A);
    CHECK(!memcmp(live,&before_preview,sizeof before_preview));
    press(BTN_A); expect_footer(next);
    CHECK(live->world.home.day==1 && live->world.home.funds==63 && live->world.home.food==7);
    CHECK(live->world.home.members[0].wage_skill==30);
    press(BTN_B);
    /* Each plan quotes hand-derived day-one outcomes for either resident,
     * including the existing two-portion kitchen return. Back and held
     * controls leave both the live household and physical journal unchanged. */
    static const unsigned plan_funds[]={60,78,60,57,63};
    static const unsigned plan_food[]={5,7,5,9,7};
    static const unsigned plan_full[]={100,68,100,68,68};
    static const unsigned plan_social_health[]={97,72,84,72,72};
    static const unsigned plan_rest[]={66,52,100,65,58};
    static const char *const plan_activities[]={"Spent time together","Went to work",
        "Rested and ate","Bought food","Practiced work"};
    static const char *const plan_names[]={"Share supper","Usual routine","Rest and eat","Buy food","Practice work"};
    for(unsigned who=0;who<2;who++) for(unsigned plan=0;plan<5;plan++) {
        *live=initial;
        if(who) CHECK(hoof_slice_act(live,HOOF_ACT_SWITCH,live->world.campaign.serial+1u));
        live->world.home.funds=60; live->world.home.food=5;
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&live->world.home.members[i];
            m->hunger=m->energy=m->social=m->health=80;
            m->wage_skill=(uint8_t)(20+10*i);
        }
        press(BTN_A);
        if(plan>=3) press(plan==3?BTN_RIGHT:BTN_LEFT);
        else for(unsigned i=0;i<plan;i++) press(BTN_DOWN);
        before_preview=*live; preview_calls=save_calls;
        memcpy(preview_banks,banks,sizeof banks);
        press(HOOF_VIEW_BUTTON|BTN_A);
        for(unsigned i=0;i<8;i++) hoof_game_tick(HOOF_VIEW_BUTTON|BTN_A);
        saw_preview=0; memset(preview_actions,0,sizeof preview_actions);
        hoof_game_draw(0);
        CHECK(saw_preview && preview_day==1 && preview_funds==plan_funds[plan] && preview_food==plan_food[plan]);
        CHECK(!strcmp(preview_plan,plan_names[plan]));
        CHECK(receipt_skill==(plan==4?30u+10u*who:UINT32_MAX));
        CHECK(receipt_wage==(plan==4?9u+who:UINT32_MAX));
        CHECK(!strcmp(preview_actions[who],plan_activities[plan]));
        CHECK(!strcmp(preview_actions[1u-who],plan>=3?"Went to work":plan_activities[plan]));
        for(unsigned i=0;i<2;i++) {
            CHECK(preview_needs[i][0]==plan_full[plan]);
            CHECK(preview_needs[i][1]==plan_social_health[plan]);
            CHECK(preview_needs[i][2]==(plan>=3 && i!=who?52u:plan_rest[plan]));
        }
        CHECK(!memcmp(live,&before_preview,sizeof before_preview) && save_calls==preview_calls);
        CHECK(!memcmp(banks,preview_banks,sizeof banks));
        uint32_t back=plan%3==0?BTN_A:plan%3==1?BTN_B:HOOF_VIEW_BUTTON;
        press(back);
        for(unsigned i=0;i<8;i++) hoof_game_tick(back);
        expect_footer(choose);
        CHECK(!memcmp(live,&before_preview,sizeof before_preview));
        press(BTN_A); expect_footer(next);
        CHECK(live->world.home.day==1 && live->world.home.funds==plan_funds[plan] && live->world.home.food==plan_food[plan]);
        press(BTN_B);
    }
    /* The preview of cancellation never quotes or commits a new day. */
    for(unsigned section=0;section<3;section++) {
        *live=initial; before_preview=*live;
        press(BTN_A);
        for(unsigned i=0;i<section;i++) press(BTN_RIGHT);
        press(BTN_UP); press(HOOF_VIEW_BUTTON);
        saw_preview=0; hoof_game_draw(0);
        CHECK(saw_preview && preview_day==before_preview.world.home.day);
        CHECK(!strcmp(preview_plan,"Maybe tomorrow"));
        CHECK(receipt_skill==UINT32_MAX && receipt_wage==UINT32_MAX);
        CHECK(preview_funds==before_preview.world.home.funds && preview_food==before_preview.world.home.food);
        CHECK(!memcmp(live,&before_preview,sizeof before_preview));
        press(BTN_A); press(BTN_A);
        CHECK(!memcmp(live,&before_preview,sizeof before_preview));
    }
    /* A refusal stays a refusal, without showing a successful future day. */
    *live=initial; live->world.home.funds=5;
    before_preview=*live;
    press(BTN_A); press(BTN_LEFT); press(HOOF_VIEW_BUTTON);
    saw_preview=0; preview_reason[0]=0; hoof_game_draw(0);
    CHECK(saw_preview && preview_day==0 && preview_funds==5);
    CHECK(!strcmp(preview_reason,"Need 6 funds before practice."));
    CHECK(!strcmp(preview_plan,"Practice work") && receipt_skill==UINT32_MAX && receipt_wage==UINT32_MAX);
    CHECK(!memcmp(live,&before_preview,sizeof before_preview));
    press(BTN_B); press(BTN_B);
    /* A hungry housemate eats instead of earning the wage shown in the
     * healthy fixture. The preview must use their actual needs. */
    *live=initial;
    live->world.home.funds=60; live->world.home.food=5;
    for(unsigned i=0;i<2;i++) {
        HoofHomeMember *m=&live->world.home.members[i];
        m->hunger=m->energy=m->social=m->health=80;
    }
    live->world.home.members[1].hunger=40;
    before_preview=*live;
    press(BTN_A); press(BTN_LEFT); press(HOOF_VIEW_BUTTON);
    saw_preview=0; hoof_game_draw(0);
    CHECK(preview_funds==54 && preview_food==6);
    CHECK(!strcmp(preview_actions[1],"Ate a meal") && preview_needs[1][0]==68 && preview_needs[1][2]==70);
    CHECK(!memcmp(live,&before_preview,sizeof before_preview));
    press(BTN_A); press(BTN_A); press(BTN_B);
    CHECK(live->world.home.funds==54 && live->world.home.food==6 && live->world.home.members[1].action==HOOF_HOME_EAT);
    /* An intervening event invalidates the selected plan before preview
     * and again after returning from a successful preview. */
    for(unsigned after=0;after<2;after++) {
        *live=initial; press(BTN_A);
        if(after) press(HOOF_VIEW_BUTTON);
        ++live->world.campaign.serial;
        before_preview=*live;
        if(!after) {
            press(HOOF_VIEW_BUTTON); saw_preview=0; hoof_game_draw(0);
            CHECK(!strcmp(preview_reason,"Plans changed. Let's ask again."));
        }
        press(BTN_A); press(BTN_A);
        CHECK(!memcmp(live,&before_preview,sizeof before_preview));
        field_message[0]=0; hoof_game_draw(0);
        CHECK(!strcmp(field_message,"Plans changed. Let's ask again."));
    }
    *live=initial;
    live->world.home.day=live->world.campaign.serial=UINT32_MAX;
    live->world.home.funds=HOOF_HOME_FUNDS_MAX;
    live->world.home.food=HOOF_HOME_FOOD_MAX;
    press(BTN_A); hoof_game_draw(0);
    press(HOOF_VIEW_BUTTON); saw_preview=0; hoof_game_draw(0);
    CHECK(saw_preview && preview_day==99999u); /* Bounded 99999+ label fits beside paging. */
    press(BTN_B); press(BTN_B);
    /* START in the preview commits only the current day, including failures
     * on absent/foreign media; a cold load cannot contain the projection. */
    *live=initial;
    occupied[0]=1; occupied[1]=0;
    CHECK(hoof_slice_encode(live,live->world.generation,banks[0],sizeof banks[0]));
    press(BTN_A); press(HOOF_VIEW_BUTTON);
    const char *preview_controls=HOOF_A_KEY "/" HOOF_B_KEY " Back  START Save";
    save_feedback(0,preview_controls);
    save_feedback(HOOF_SAVE_IO,preview_controls);
    save_feedback(HOOF_SAVE_FOREIGN,preview_controls);
    HoofSlice cold;
    CHECK(hoof_slice_load(&io,&cold)==HOOF_SAVE_LOADED);
    CHECK(cold.world.home.day==initial.world.home.day);
    CHECK(!memcmp(&cold.world.home,&initial.world.home,sizeof cold.world.home));
    press(BTN_B); press(BTN_B);
    /* The work goal counts only the successful practices needed to reach
     * the next wage tier. The receipt quotes the actual private/committed
     * skill, including a practice with no raise and the final capped gain.
     * At the cap, refusal must not display a fictitious training receipt. */
    static const struct { unsigned skill,next_skill,wage,next_wage,practices; } training[]={
        {0,10,8,8,2}, {9,19,8,8,2}, {10,20,8,9,1}, {19,29,8,9,1},
        {20,30,9,9,2}, {30,40,9,10,1}, {89,99,12,12,2}, {90,100,12,13,1},
        {99,100,12,13,1}, {100,100,13,13,0}
    };
    for(unsigned who=0;who<2;who++) for(unsigned t=0;t<sizeof training/sizeof training[0];t++) {
        *live=initial;
        if(who) CHECK(hoof_slice_act(live,HOOF_ACT_SWITCH,live->world.campaign.serial+1u));
        live->world.home.funds=60; live->world.home.food=5;
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&live->world.home.members[i];
            m->hunger=m->energy=m->social=m->health=80;
        }
        live->world.home.members[who].wage_skill=(uint8_t)training[t].skill;
        press(BTN_A); press(BTN_LEFT); expect_footer(choose);
        CHECK(wage_before==training[t].wage && wage_after==training[t].next_wage);
        CHECK(!strcmp(work_goal,training[t].practices==2?"Next raise: 2 practices.":
            training[t].practices==1?"Next raise: 1 practice.":"Work skill complete."));
        before_preview=*live; preview_calls=save_calls;
        memcpy(preview_banks,banks,sizeof banks);
        press(HOOF_VIEW_BUTTON); expect_footer(preview_controls);
        CHECK(!strcmp(preview_plan,"Practice work"));
        CHECK(!memcmp(live,&before_preview,sizeof before_preview) && save_calls==preview_calls);
        CHECK(!memcmp(banks,preview_banks,sizeof banks));
        if(training[t].skill==100) {
            CHECK(!strcmp(preview_reason,"Work skill is already at its limit."));
            CHECK(receipt_skill==UINT32_MAX && receipt_wage==UINT32_MAX);
            press(BTN_A); press(BTN_B);
        } else {
            CHECK(receipt_skill==training[t].next_skill && receipt_wage==training[t].next_wage);
            press(BTN_A); press(BTN_A); expect_footer(next);
            CHECK(live->world.home.members[who].wage_skill==training[t].next_skill);
            CHECK(receipt_skill==training[t].next_skill && receipt_wage==training[t].next_wage);
            press(BTN_B);
        }
    }
    /* The notebook's household page reads the real residents anywhere,
     * including maximum counters, an unemployed/away member and either
     * active resident. Navigation and returning from the studio must not
     * apply a day, mutate the score or write a checkpoint. */
    for(unsigned who=0;who<2;who++) {
        *live=initial;
        if(who) CHECK(hoof_slice_act(live,HOOF_ACT_SWITCH,live->world.campaign.serial+1u));
        live->world.home.day=who?UINT32_MAX:123u;
        live->world.home.funds=HOOF_HOME_FUNDS_MAX;
        live->world.home.food=HOOF_HOME_FOOD_MAX;
        for(unsigned i=0;i<2;i++) {
            HoofHomeMember *m=&live->world.home.members[i];
            m->hunger=(uint8_t)(41+5*i); m->social=(uint8_t)(63+5*i);
            m->energy=(uint8_t)(52+5*i); m->health=(uint8_t)(74+5*i);
            m->wage_skill=(uint8_t)(85+5*i);
            m->action=i?HOOF_HOME_RESEARCH:HOOF_HOME_WORK;
        }
        live->world.home.members[1u-who].flags&=(uint8_t)~(HOOF_HOME_JOB|HOOF_HOME_PRESENT);
        HoofSlice before=*live;
        unsigned calls=save_calls, old_writes=writes;
        uint8_t stored[sizeof banks]; memcpy(stored,banks,sizeof stored);
        capture_notebook=1;
        press(BTN_B); press(BTN_LEFT);
        for(unsigned i=0;i<8;i++) hoof_game_tick(BTN_LEFT);
        hoof_game_draw(0);
        CHECK(notebook_shows("HOUSEHOLD") && notebook_shows("< Case file"));
        CHECK(notebook_shows("Riley") && notebook_shows("Jules"));
        CHECK(notebook_shows("Active") && notebook_shows("Away") && notebook_shows("--"));
        CHECK(notebook_shows("Lead"));
        CHECK(notebook_shows("Went to work") && notebook_shows("Studied"));
        CHECK(notebook_number(134,16,before.world.home.day));
        CHECK(notebook_number(44,123,HOOF_HOME_FUNDS_MAX));
        CHECK(notebook_number(160,123,HOOF_HOME_FOOD_MAX));
        for(unsigned i=0;i<2;i++) {
            int y=30+(int)i*47;
            const HoofHomeMember *m=&before.world.home.members[i];
            CHECK(notebook_number(74,y+22,m->hunger));
            CHECK(notebook_number(147,y+22,m->social));
            CHECK(notebook_number(211,y+22,m->energy));
            CHECK(notebook_number(87,y+33,m->health));
            CHECK(notebook_number(150,y+33,m->wage_skill));
            if(i==who) CHECK(notebook_number(208,y+33,8+m->wage_skill/20));
        }
        press(BTN_A); hoof_game_draw(0); CHECK(notebook_shows("FIELD COLLECTION"));
        press(BTN_LEFT); press(BTN_R); hoof_game_draw(0); CHECK(notebook_shows("PARKS WORK ORDER"));
        press(BTN_LEFT); press(BTN_RIGHT); hoof_game_draw(0); CHECK(notebook_shows("RELIEF ORDER"));
        CHECK(notebook_shows(HOOF_B_KEY " Close  START Save  > Case"));
        press(BTN_RIGHT); hoof_game_draw(0); CHECK(notebook_shows("SHARED FIELD NOTEBOOK"));
        if(who) CHECK(notebook_shows("99999+"));
        press(BTN_LEFT); press(BTN_L); press(BTN_B); hoof_game_draw(0);
        CHECK(notebook_shows("HOUSEHOLD"));
        press(BTN_LEFT); press(BTN_B);
        capture_notebook=0;
        CHECK(!memcmp(live,&before,sizeof before));
        CHECK(save_calls==calls && writes==old_writes && !memcmp(stored,banks,sizeof stored));
    }
    *live=initial;
    capture_notebook=1;
    press(BTN_B); press(BTN_LEFT);
    static const unsigned rank_boundaries[]={39,40,79,80};
    for(unsigned i=0;i<sizeof rank_boundaries/sizeof rank_boundaries[0];i++) {
        unsigned skill=rank_boundaries[i];
        live->world.home.members[1].wage_skill=(uint8_t)skill;
        hoof_game_draw(0);
        CHECK(notebook_shows("Trainee"));
        CHECK(notebook_shows("Surveyor")==(skill>=40 && skill<80));
        CHECK(notebook_shows("Lead")==(skill>=80));
    }
    live->world.home.members[1].flags&=(uint8_t)~HOOF_HOME_JOB;
    hoof_game_draw(0);
    CHECK(!notebook_shows("Lead"));
    live->relief.stage=0;
    hoof_game_draw(0);
    CHECK(!notebook_shows("Trainee"));
    press(BTN_LEFT); press(BTN_B);
    capture_notebook=0;
    expanded_controller(&initial);
    desk_controller(&initial);
    first_crossing(&initial,0);
    first_crossing(&initial,1);
    printf("Hoof Home Together and district plans: %u checks, %u failures\n",checks,failures);
    return failures != 0;
}
