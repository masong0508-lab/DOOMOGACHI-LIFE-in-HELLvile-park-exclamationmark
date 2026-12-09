/* Drive the real game controller and journal from an existing console save.
 * Rendering captures the same text sent to every port; only platform I/O,
 * pixels and the resident sprite builder are replaced by host doubles. */
#include "game.h"
#include "controls.h"
#include "hoof_platform.h"
#include "doomo/font.h"
#include "doomo/input.h"
#include "doomo/portrait.h"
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

void palette_init(void) {}
void textures_init(void) {}
uint32_t doomo_image_new_uid(void) { static uint32_t uid; return ++uid; }
void bodyspr_render(const DoomoLook *look,int status,int dir,int frame,uint8_t *out)
{
    (void)look; (void)status; (void)dir; (void)frame;
    memset(out,0,BODYSPR_W*BODYSPR_H);
}
int plat_draw_skipped(void) { return 0; }
void plat_clear(uint8_t color) { (void)color; }
void plat_rect(int x,int y,int w,int h,uint8_t color)
{
    (void)x; (void)y; (void)w; (void)h; (void)color;
}
void plat_image(int x,int y,const DoomoImage *img,int scale,int flags,uint8_t color)
{
    (void)x; (void)y; (void)img; (void)scale; (void)flags; (void)color;
}
void plat_tone(int channel,uint16_t hz,uint8_t volume,uint8_t wave)
{
    (void)channel; (void)hz; (void)volume; (void)wave;
}
void plat_text(int x,int y,const char *text,uint8_t color)
{
    (void)color;
    /* Hoof uses a 240x160 logical surface; PS1 centers it at (40,40)
     * inside 320x240. Check the entire glyph bounds in both layouts. */
    int right=x+(int)strlen(text)*FONT_ADVANCE-1;
    CHECK(x >= 0 && right < 240 && y >= 0 && y+8 <= 160);
    CHECK(x+40 >= 0 && right+40 < 320 && y+40 >= 0 && y+48 <= 240);
    if (!strcmp(text,"HOME TOGETHER") || !strcmp(text,"HOME PANTRY") || !strcmp(text,"HOME WORK")) saw_home=1;
    if (!strcmp(text,"HOME WORK")) ++work_pages;
    if (!strcmp(text,"Practiced work")) ++work_receipts;
    if (x==80 && y==70) wage_before=(unsigned)strtoul(text,NULL,10);
    if (x==115 && y==70) wage_after=(unsigned)strtoul(text,NULL,10);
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

static void expect_footer(const char *wanted)
{
    footer[0]=0; saw_home=rested_meals=health_labels=shop_receipts=work_pages=work_receipts=0;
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
    press(BTN_A); /* Title to field. */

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
        CHECK(!memcmp(live,&before,sizeof before));
        save_feedback(0,choose);
        save_feedback(HOOF_SAVE_IO,choose);
        press(BTN_START); expect_footer("Fieldwork saved.");
        before=*live;
        unsigned calls=save_calls;
        press(BTN_A); expect_footer(next);
        CHECK(work_receipts==1 && live->world.home.day==before.world.home.day+1u);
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
    printf("Hoof Home Together save feedback: %u checks, %u failures\n",checks,failures);
    return failures != 0;
}
