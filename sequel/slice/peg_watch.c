/* At the south peg the player can line up the two toes against a fixed
 * survey cord. Each toe heaves separately, then settles into its print. */
#include "peg_watch.h"
#include "controls.h"
#include "doomo/input.h"
#include "doomo/palette.h"
#include "doomo/platform.h"
#include <string.h>

enum { WEST, EAST, NO_PICK, TOE_W = 13, TOE_H = 15, WATCH_END = 96 };
enum { NIGHT = PAL_RAMP(RAMP_SKY,1), CREAM = PAL_UI_CREAM,
       SAND = PAL_RAMP(RAMP_PEACH,5), BANK = PAL_RAMP(RAMP_PEACH,4),
       SHADE = PAL_RAMP(RAMP_WOOD,2), TWINE = PAL_RAMP(RAMP_MINT,2),
       MINT = PAL_RAMP(RAMP_MINT,6), GOLD = PAL_RAMP(RAMP_CANDY,6) };

static uint8_t toe_pixels[2][TOE_W * TOE_H];
static DoomoImage toe[2];
static unsigned elapsed, pick;
static int retry;

void hoof_watch_prepare(const DoomoImage *imprint)
{
    for (unsigned side = WEST; side <= EAST; ++side) {
        for (unsigned row = 0; row < TOE_H; ++row)
            memcpy(&toe_pixels[side][row * TOE_W], imprint->pix + row * imprint->w + side * TOE_W, TOE_W);
        toe[side] = (DoomoImage){TOE_W, TOE_H, toe_pixels[side], doomo_image_new_uid()};
    }
}

void hoof_watch_open(int signed_already)
{
    elapsed = signed_already ? WATCH_END : 0;
    pick = NO_PICK;
    retry = 0;
}

int hoof_watch_tick(uint32_t pressed, int signed_already)
{
    if (elapsed < WATCH_END) { ++elapsed; return 0; }
    if (!signed_already) {
        if (pressed & BTN_LEFT) pick = WEST;
        else if (pressed & BTN_RIGHT) pick = EAST;
    }
    if (!(pressed & BTN_A)) return 0;
    if (!signed_already && pick == WEST) return 1;
    int missed = pick == EAST;
    hoof_watch_open(0);
    retry = missed;
    return 0;
}

static unsigned rise(unsigned start)
{
    if (elapsed <= start || elapsed >= start + 33) return 0;
    unsigned age = elapsed - start;
    if (age < 10) return age;
    return age < 23 ? 10 : 33 - age;
}

static void draw_site(void)
{
    plat_rect(6,26,228,81,SAND);
    plat_rect(6,93,228,14,BANK);
    /* Ground and peg heads are fixed reference points. */
    for (unsigned i=0; i<28; ++i) {
        unsigned x=11+(i*57)%215, y=32+(i*19)%67;
        plat_rect(x,y,2+(i%3),1,BANK);
    }
    for (unsigned side=WEST; side<=EAST; ++side) {
        const int peg = side == WEST ? 26 : 209;
        const int x = side == WEST ? 66 : 125;
        int lift = (int)rise(side == WEST ? 12 : 52);
        /* Expose a strip of darker earth at the lower lip as the soil lifts. */
        for (int depth=0; depth<lift; ++depth) {
            int taper = depth / 2;
            plat_rect(x+8+taper,78-lift+depth,20-2*taper,1,
                      depth<lift/2 ? SHADE : BANK);
        }
        plat_image(x,39-lift,&toe[side],3,0,0);
        plat_rect(peg,63,4,31,SHADE);
        plat_rect(peg-2,62,8,3,CREAM);
    }
    plat_rect(30,67,179,1,TWINE);
    for (unsigned x=47; x<206; x+=18) plat_rect(x,66,2,3,CREAM);
    plat_text(67,96,"WEST",NIGHT);
    plat_text(135,96,"EAST",NIGHT);
}

void hoof_watch_draw(const char *witness, const char *notice)
{
    plat_clear(NIGHT);
    plat_text(8,8,"SOUTH PEG / PEG WATCH",MINT);
    draw_site();
    if (elapsed < WATCH_END) {
        plat_text(8,117,retry ? "Watch each toe against the cord." : "The cord is tied to both pegs.",CREAM);
        plat_text(8,144,HOOF_B_KEY " Field",MINT);
    } else if (witness) {
        plat_text(8,114,"West lifted first. Then east.",CREAM);
        plat_text(8,128,"Traced by",MINT);
        plat_text(72,128,witness,GOLD);
        plat_text(8,138,"Studio lyric: West lifts east follows",CREAM);
        plat_text(8,148,notice ? notice : HOOF_A_KEY " Replay   " HOOF_B_KEY " Field   START Save",MINT);
    } else {
        plat_text(8,114,"Which toe lifted first?",CREAM);
        for (unsigned side=WEST; side<=EAST; ++side) {
            int x=8+(int)side*72;
            if (pick==side) plat_rect(x,125,66,13,MINT);
            plat_text(x+4,128,side==WEST ? "< West" : "East >",pick==side ? NIGHT : CREAM);
        }
        plat_text(8,148,pick==NO_PICK ? HOOF_A_KEY " Replay   " HOOF_B_KEY " Field" : HOOF_A_KEY " Sign tracing   " HOOF_B_KEY " Field",MINT);
    }
}
