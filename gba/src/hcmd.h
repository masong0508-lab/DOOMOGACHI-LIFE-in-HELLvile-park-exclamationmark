/* hcmd.h - harness command ids and hooks beyond gba_plat.h's (owner: H2,
 * SPEC R20/C2). gba_plat.h's GBA_HC_* enum stays frozen until the GBA
 * memory pass merges (SPEC G0), so the story/house runner commands
 * continue its numbering here; gba/harness/harness.c mirrors the values.
 */
#ifndef GBA_HCMD_H
#define GBA_HCMD_H

#include <stdint.h>

enum {
    GBA_HC_SEED = 9,          /* arg seed: town seed, doomo_rng, plat_entropy pin  */
    GBA_HC_FLAG = 10,         /* arg flag id -> story_flag(id)                     */
    GBA_HC_TEXT_ARM = 11,     /* name = needle: watch plat_text for it              */
    GBA_HC_TEXT_HIT = 12,     /* -> 1 if the needle was drawn since the arm         */
    GBA_HC_STORY_FP = 13,     /* -> story_fingerprint()                            */
    GBA_HC_ROOM_PARITY = 14,  /* arg view | path: -> FNV of the parity frame (room.c) */
    GBA_HC_ROOM_TEST = 15,    /* arg ROOM_TEST_*: the house test layout (room.c)   */
    GBA_HC_OW_SPRITE_TEST = 16, /* (G2) arg set << 16 | n: n random ow_sprite cases
                                 * against the baseline blit -> mismatches (owtest.c) */
    GBA_HC_OPT = 17,            /* (SP8) arg id << 8 | value: opt_set(id, value)
                                 * -> opt_get(id) (harness "opt ID VALUE") */
    GBA_HC_BREACH_VIEW = 18,    /* cell x | cell y << 8 | degrees << 16 */
    GBA_HC_WELCOME_HOME = 19    /* test fixture: completed Chapter 1 milestone */
};
uint32_t ow_sprite_selftest(uint32_t n);

/* "seed N": plat_entropy() returns the pinned value while gba_entropy_pinned
 * (like the native runner's fixed entropy), so the next town_new() and every
 * later entropy read are reproducible. */
extern uint8_t  gba_entropy_pinned;
extern uint32_t gba_entropy_pin;

/* "expect-text": plat_text / plat_text_outline call gba_text_probe() while
 * gba_text_armed (one byte test per call otherwise). */
extern uint8_t gba_text_armed;
void gba_text_probe(const char *s);

/* harness "sync on" (G1): called at the top of the game loop; while the
 * mailbox's hold_at equals the tick count it waits there, running posted
 * commands, so the harness sets keys and posts commands on an exact tick
 * boundary (one compare per tick otherwise). */
void gba_harness_hold(void);

#endif
