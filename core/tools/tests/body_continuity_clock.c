/* Host-only rejection policy for the real GBA portrait-cache branch.
 * No idle work is supplied by this fixture. Forced pieces remain allowed. */
#include <stdint.h>

void body_continuity_timing_reset(void) {}

int plat_portrait_slice_ok(int cls, int waited)
{
    (void)cls;
    return waited < 0;
}

void plat_portrait_slice_done(int cls) { (void)cls; }

/* The fixture does not grant portrait_pump() an unbounded wall-clock loop. */
uint32_t gba_work_now(void) { return UINT32_MAX; }
