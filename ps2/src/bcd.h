/* The clock chip's BCD fields to a PlatClock; 0 when a field is not a time. Portable (host-tested). */
#ifndef PS2_BCD_H
#define PS2_BCD_H
#include "doomo/plat_ext.h"

static inline int ps2_bcd(uint8_t v) { return (v & 15) > 9 || (v >> 4) > 9 ? -1 : (v >> 4) * 10 + (v & 15); }

static inline int ps2_clock_from_bcd(PlatClock *o, uint8_t year, uint8_t month, uint8_t day,
                                     uint8_t hour, uint8_t minute, uint8_t second)
{
    int y = ps2_bcd(year), mo = ps2_bcd(month), d = ps2_bcd(day);
    int h = ps2_bcd(hour), mi = ps2_bcd(minute), s = ps2_bcd(second);
    if (y < 0 || mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) return 0;
    o->year = (uint16_t)(2000 + y);
    o->month = (uint8_t)mo; o->day = (uint8_t)d;
    o->hour = (uint8_t)h; o->minute = (uint8_t)mi; o->second = (uint8_t)s;
    return 1;
}
#endif
