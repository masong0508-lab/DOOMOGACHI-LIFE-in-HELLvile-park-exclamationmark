/* wallclock.c - the PlayStation 2's own clock, for the pet's clock screen
 * (plat_ext.h plat_wall_clock; core/src/pet_extra.inc).
 *
 * The console keeps Japanese time; the SDK turns it into the player's time
 * zone and summer time from the system settings. The fields are BCD. A
 * console whose clock was never set, or a failed read, says "no clock" and
 * the pet offers none. */
#include <tamtypes.h>
#include <libcdvd.h>
#include <osd_config.h>
#include "doomo/plat_ext.h"
#include "bcd.h"

int plat_wall_clock(PlatClock *out)
{
    sceCdCLOCK c;
    if (!out || !sceCdReadClock(&c) || c.stat) return 0;
    configConvertToLocalTime(&c);
    return ps2_clock_from_bcd(out, c.year, (uint8_t)(c.month & 0x1F), c.day, c.hour, c.minute, c.second);
}
