/* Host-only rejection policy for the real GBA portrait-cache branch.
 * No idle work is supplied by this fixture. Forced pieces remain allowed. */
#include <stdint.h>

static unsigned completed_slices;
void body_continuity_timing_reset(void) { completed_slices = 0; }
unsigned body_continuity_timing_count(void) { return completed_slices; }

int plat_portrait_slice_ok(int cls, int waited)
{
    (void)cls;
    return waited < 0;
}

void plat_portrait_slice_done(int cls) { (void)cls; ++completed_slices; }

/* The fixture does not grant portrait_pump() an unbounded wall-clock loop. */
uint32_t gba_work_now(void) { return UINT32_MAX; }
