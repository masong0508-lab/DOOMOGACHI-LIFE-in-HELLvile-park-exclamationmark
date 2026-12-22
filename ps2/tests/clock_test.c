/* The PS2 clock's BCD fields (src/bcd.h). */
#include <assert.h>
#include <stdio.h>
#include "bcd.h"
int main(void)
{
    PlatClock c = {0};
    assert(ps2_clock_from_bcd(&c, 0x26, 0x12, 0x25, 0x23, 0x59, 0x07));
    assert(c.year == 2026 && c.month == 12 && c.day == 25 && c.hour == 23 && c.minute == 59 && c.second == 7);
    assert(!ps2_clock_from_bcd(&c, 0x26, 0x13, 0x25, 0x23, 0x59, 0x07));
    assert(!ps2_clock_from_bcd(&c, 0x26, 0x0A, 0x25, 0x23, 0x59, 0x07));
    assert(!ps2_clock_from_bcd(&c, 0x26, 0x00, 0x00, 0x00, 0x00, 0x00));
    assert(!ps2_clock_from_bcd(&c, 0x26, 0x01, 0x01, 0x24, 0x00, 0x00));
    assert(!ps2_clock_from_bcd(&c, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF));
    printf("PS2 clock fields: passed\n");
    return 0;
}
