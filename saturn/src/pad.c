/* saturn/src/pad.c - Saturn pad 1 to the core's BTN_* bits (docs/SATURN.md section 10).
 * A = BTN_A, B = BTN_B, C = BTN_SELECT, X = BTN_X, Y = BTN_Y, Z = BTN_R2, L = BTN_L, R = BTN_R, START = BTN_START. */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/input.h"

uint32_t sat_read_pad(void)
{
    static const struct { int key; uint32_t btn; } map[] = {
        { JO_KEY_UP, BTN_UP }, { JO_KEY_DOWN, BTN_DOWN }, { JO_KEY_LEFT, BTN_LEFT }, { JO_KEY_RIGHT, BTN_RIGHT },
        { JO_KEY_A, BTN_A }, { JO_KEY_B, BTN_B }, { JO_KEY_C, BTN_SELECT },
        { JO_KEY_X, BTN_X }, { JO_KEY_Y, BTN_Y }, { JO_KEY_Z, BTN_R2 },
        { JO_KEY_L, BTN_L }, { JO_KEY_R, BTN_R }, { JO_KEY_START, BTN_START },
    };
    uint32_t b = 0;
    unsigned i;
    if (!jo_is_pad1_available())
        return 0;
    for (i = 0; i < sizeof(map) / sizeof(map[0]); ++i)
        if (jo_is_pad1_key_pressed(map[i].key))
            b |= map[i].btn;
    return b;
}
