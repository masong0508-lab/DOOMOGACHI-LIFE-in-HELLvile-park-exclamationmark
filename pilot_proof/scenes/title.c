/* title.c - MAIN TITLE "Huggle Up!" (1:38.0 = 2,940 frames; song: pilot_proof/song/huggle_up.py).
 *
 * 180 BPM: a beat is 10 frames, a bar is 40. Every cut and every hit below sits on that grid.
 *   intro 0 | verse 320 | pre-chorus 960 | chorus 1280 | THE HUGGLE 1920, and again 2160 | turnaround 2400 |
 *   ending bridge 2480 | end pose 2800      (the F_* constants in title_kit.h; one file per section)
 * The board, the lyric and the reasons are in docs/show/INTRO_REDO.md.
 *
 * Acting rules (rig.h): anticipation before a move, squash on a landing, overshoot and settle after;
 * ears, tails and props follow through by themselves; feet stay planted; shadows stay on the ground.
 * Standards: no child in a frame with the truth (red) in it; a hug toward a child is a plain hug
 * the child may decline (Pip salutes instead); white flashes 3 frames at most, at a reduced level.
 */
#include "title_kit.h"
#define SHOTS(X) X(main, 98.0)
#include "scene_tl.h"

#include "title_1_intro.h"
#include "title_2_verse.h"
#include "title_3_pre.h"
#include "title_4_chorus.h"
#include "title_5_huggle.h"
#include "title_6_bridge.h"
#include "title_7_end.h"

/* ============================================================== timeline */
typedef void (*ShotFn)(float t, float len);
typedef struct { int f0; ShotFn fn; } Shot;
static const Shot CUT[] = {
    { 0, s_wall }, { 80, s_mayor_sun }, { 160, s_land }, { 240, s_logo },
    { 320, s_plaza }, { 380, s_fountain }, { 400, s_candy }, { 450, s_mascotty }, { 480, s_nana }, { 520, s_hugs },
    { 560, s_paint }, { 610, s_balloon }, { 640, s_bus }, { 700, s_hello }, { 720, s_muffin }, { 800, s_egg_gift },
    { 880, s_lean_in }, { 920, s_egg_knock },
    { 960, s_knock_wall }, { 1000, s_nobody }, { 1040, s_knock_gate }, { 1080, s_weather },
    { 1120, s_knock_egg }, { 1130, s_knock_egg }, { 1140, s_knock_egg }, { 1150, s_knock_egg }, { 1160, s_split_listen },
    { 1200, s_oh_wait }, { 1210, s_oh_wait }, { 1220, s_oh_wait }, { 1230, s_oh_wait }, { 1240, s_crack },
    { 1280, s_hatch }, { 1320, s_feed }, { 1330, s_feed }, { 1340, s_feed }, { 1360, s_run }, { 1400, s_two_halves },
    { 1440, s_smile }, { 1450, s_smile }, { 1460, s_smile }, { 1475, s_corridor }, { 1520, s_lovely }, { 1560, s_peek },
    { 1600, s_toy }, { 1640, s_clean }, { 1650, s_clean }, { 1660, s_clean }, { 1680, s_bubbles }, { 1720, s_bite },
    { 1760, s_dusk }, { 1800, s_out }, { 1840, s_sleeves }, { 1880, s_arms },
    { F_HUG, s_hug1 }, { F_HUG + 30, s_hug2 }, { F_HUG + 60, s_hug3 }, { F_HUG + 90, s_hug4 }, { F_HUG + 120, s_hug5 }, { F_HUG + 150, s_hug6 }, { F_HUG + 180, s_hug7 }, { F_HUG + 210, s_hug8 },
    { F_HUG2, s_hugpair }, { F_HUG2 + 30, s_hugpair }, { F_HUG2 + 60, s_hugpair }, { F_HUG2 + 90, s_hugpair }, { F_HUG2 + 120, s_hug13 }, { F_HUG2 + 150, s_hug14 }, { F_HUG2 + 180, s_hug15 }, { F_HUG2 + 210, s_hug16 },
    { F_TURN, s_brick },
    { F_BRIDGE, s_alone }, { F_BRIDGE + 80, s_answer }, { F_BRIDGE + 160, s_place }, { F_BRIDGE + 200, s_table },
    { F_FLASH, s_flash }, { F_FLASH + 10, s_flash }, { F_FLASH + 20, s_flash }, { F_FLASH + 30, s_flash }, { F_FLASH + 40, s_flash }, { F_FLASH + 50, s_flash }, { F_FLASH + 60, s_flash }, { F_FLASH + 70, s_flash },
    { F_END, s_jump }, { F_POSE, s_pose },
    { F_TOTAL, NULL },
};
#define NCUT ((int)(sizeof CUT / sizeof CUT[0]) - 1)
void scene_main(int f, int n) {
    (void)n; int i = 0;
    while (i + 1 < NCUT && f >= CUT[i + 1].f0) i++;
    if (f >= CUT[NCUT].f0) { tk_clear(PAL_PAINT(PAINT_JET, 2)); return; }
    G0 = (float)CUT[i].f0; rig_shadow = 0; bubble_side = 0;
    wd_cam(0, 0, 1);                                   /* every frame starts from the same camera: a still and the video agree */
    rig_lod = -1; rig_lod_z = 0; mayor_lod = -1; bones_lod = -1;   /* each shot chooses its own detail; nothing carries over a cut */
    CUT[i].fn((float)(f - CUT[i].f0), (float)(CUT[i + 1].f0 - CUT[i].f0));
}
void scene_main_audio(double t0, double dur) { (void)t0; (void)dur; }
/* The song is mixed in by assemble_title.sh. These are only the picture's own sounds, each on its frame. */
void tk_music(void) {
    static const struct { int f, sfx; float vol; } FX[] = {
        { 0, SFX_POP, 0.5f }, { 0, SFX_THUD, 0.5f },                                  /* the crack */
        { 388, SFX_SPARKLE, 0.25f }, { 398, SFX_SPARKLE, 0.25f },                    /* the fountain, late */
        { 579, SFX_SQUEAK, 0.4f }, { 628, SFX_POP, 0.3f },                           /* the roller, the balloon */
        { 648, SFX_WHOOSH, 0.35f }, { 676, SFX_BOING, 0.45f },                       /* the bus, the suitcase */
        { 754, SFX_THUD, 0.3f }, { 766, SFX_BLIP, 0.35f },                           /* the crunch, the x-ray */
        { 940, SFX_THUD, 0.5f },
        { 960, SFX_THUD, 0.55f }, { 970, SFX_THUD, 0.55f }, { 1040, SFX_THUD, 0.55f }, { 1050, SFX_THUD, 0.55f },
        { 1090, SFX_WHOOSH, 0.35f }, { 1120, SFX_THUD, 0.4f }, { 1130, SFX_THUD, 0.45f }, { 1140, SFX_THUD, 0.5f }, { 1150, SFX_THUD, 0.55f },
        { 1280, SFX_POP, 0.6f }, { 1280, SFX_SPARKLE, 0.4f }, { 1310, SFX_BEEP, 0.5f },
        { 1326, SFX_POP, 0.4f }, { 1480, SFX_SPLAT, 0.55f }, { 1500, SFX_THUD, 0.6f }, { 1500, SFX_POP, 0.5f }, { 1510, SFX_SPARKLE, 0.3f },
        { 1700, SFX_POP, 0.45f }, { 1710, SFX_POP, 0.45f }, { 1720, SFX_POP, 0.45f }, { 1750, SFX_THUD, 0.5f }, { 1756, SFX_POP, 0.35f },
        { 1800, SFX_WHOOSH, 0.2f }, { 1810, SFX_WHOOSH, 0.2f }, { 1820, SFX_WHOOSH, 0.2f }, { 1830, SFX_WHOOSH, 0.2f },
        { F_HUG + 20, SFX_SPARKLE, 0.3f }, { F_HUG + 158, SFX_BEEP, 0.45f }, { F_HUG + 220, SFX_SPARKLE, 0.3f },
        { F_HUG2 + 158, SFX_BEEP, 0.45f }, { F_HUG2 + 160, SFX_BLIP, 0.3f }, { F_HUG2 + 217, SFX_SPARKLE, 0.3f },
        { F_POSE, SFX_THUD, 0.6f }, { F_POSE + 22, SFX_SQUEAK, 0.4f }, { F_POSE + 50, SFX_BLIP, 0.35f },
    };
    for (unsigned i = 0; i < sizeof FX / sizeof FX[0]; i++) tk_sfx(FX[i].f / 30.0, FX[i].sfx, FX[i].vol);
}
