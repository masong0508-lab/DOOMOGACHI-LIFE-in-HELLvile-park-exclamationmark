/* vmulcd.c - the VMU's own 48x32 screen (owner: dreamcast).
 *
 * plat_lcd48() sends one picture (doomo/lcd48.h: rows from the top, the
 * leftmost dot in bit 7) to the first VMU with a screen. KallistiOS only
 * queues the Maple frame, so a tick never waits for it; while the card is
 * busy (a save's block transfers) the queue refuses and the caller tries
 * again later. The screen shares the VMU's one frame with the saves: they
 * lock it and wait, so a picture on its way never fails a save.
 * The first game's living pet is dc/src/vmupet.c; Hoof's finder is
 * sequel/slice/field_toys.inc.
 */
#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <string.h>
#include "dc_plat.h"
#include "doomo/lcd48.h"
#include "doomo/plat_ext.h"

int plat_lcd48(const uint8_t *bits)
{
    static uint32_t aligned[LCD48_BYTES / 4];       /* the rotated copy reads words */
    maple_device_t *dev = maple_enum_type(0, MAPLE_FUNC_LCD);
    if (!dev) return 0;
    if (!bits) return 1;
    memcpy(aligned, bits, sizeof aligned);
    switch (vmu_draw_lcd_rotated(dev, aligned)) {
    case MAPLE_EOK: return 1;
    case MAPLE_EAGAIN: return -1;
    default: return 0;
    }
}
