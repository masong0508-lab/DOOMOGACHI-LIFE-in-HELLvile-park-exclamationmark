/* lcd48.h - a 48x32 one-bit picture (the Dreamcast VMU's screen).
 *
 * Portable, shared by both games: rows from the top, six bytes a row, the
 * leftmost dot in bit 7, 1 = a dark dot. It is upright as the player sees
 * it with the VMU in the controller; the port turns it for the hardware. */
#ifndef DOOMO_LCD48_H
#define DOOMO_LCD48_H

#include <stdint.h>
#include <string.h>

enum { LCD48_W = 48, LCD48_H = 32, LCD48_BYTES = 192 };

static inline void lcd48_dot(uint8_t *p, int x, int y, int on)
{
    if ((unsigned)x >= (unsigned)LCD48_W || (unsigned)y >= (unsigned)LCD48_H) return;
    if (on) p[y * 6 + x / 8] |= (uint8_t)(0x80 >> (x & 7));
    else p[y * 6 + x / 8] &= (uint8_t)~(0x80 >> (x & 7));
}

static inline int lcd48_get(const uint8_t *p, int x, int y)
{
    return (unsigned)x < (unsigned)LCD48_W && (unsigned)y < (unsigned)LCD48_H &&
           (p[y * 6 + x / 8] & (0x80 >> (x & 7))) != 0;
}

static inline void lcd48_rect(uint8_t *p, int x, int y, int w, int h, int on)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) lcd48_dot(p, x + i, y + j, on);
}

static inline void lcd48_line(uint8_t *p, int x0, int y0, int x1, int y1)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x1 > x0 ? 1 : -1, sy = y1 > y0 ? 1 : -1, e = dx - dy;
    for (;;) {
        lcd48_dot(p, x0, y0, 1);
        if (x0 == x1 && y0 == y1) break;
        int e2 = e * 2;
        if (e2 > -dy) { e -= dy; x0 += sx; }
        if (e2 < dx) { e += dx; y0 += sy; }
    }
}

/* rows of up to 8 dots, the leftmost in bit w-1 */
static inline void lcd48_bits(uint8_t *p, int x, int y, const uint8_t *rows, int h, int w)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            if (rows[j] & (1 << (w - 1 - i))) lcd48_dot(p, x + i, y + j, 1);
}

/* a 3x5 digit, or '/' for anything past 9 */
static inline void lcd48_digit(uint8_t *p, int x, int y, int n)
{
    static const uint8_t rows[11][5] = {
        {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1}, {7,4,7,1,7},
        {7,4,7,5,7}, {7,1,1,2,2}, {7,5,7,5,7}, {7,5,7,1,7}, {1,1,2,4,4}
    };
    lcd48_bits(p, x, y, rows[(unsigned)n < 10u ? n : 10], 5, 3);
}

#endif
