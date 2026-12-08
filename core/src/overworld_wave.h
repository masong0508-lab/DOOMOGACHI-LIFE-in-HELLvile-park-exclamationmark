/* Exact ui_wave(t, 40, 3) for the overworld's petals and confetti.
 * Private to their update and its differential test. */
#ifndef DOOMO_OVERWORLD_WAVE_H
#define DOOMO_OVERWORLD_WAVE_H

#include <stdint.h>

static inline int owfx_wave40_3(int t)
{
    /* These are the original ui_wave outputs for signed remainders
     * -39..39, including its angle truncation and arithmetic rounding.
     * Negative clocks must keep C's signed-remainder behavior. */
    static const int8_t samples[79] = {
        0, 0, 1, 1, 2, 2, 2, 2, 2, 3, 2, 2, 2, 2, 2, 1,
        1, 0, 0, 0, -1, -1, -2, -2, -3, -3, -3, -3, -3, -3, -3, -3,
        -3, -3, -3, -2, -2, -1, -1, 0, 0, 0, 1, 1, 2, 2, 2, 2,
        2, 3, 2, 2, 2, 2, 2, 1, 1, 0, 0, 0, -1, -1, -2, -2,
        -3, -3, -3, -3, -3, -3, -3, -3, -3, -3, -3, -2, -2, -1, -1
    };
    uint32_t u = (uint32_t)t, r;
    int rem;
    if (t < 0) u = 0u - u;             /* also defined for INT32_MIN */
    /* 2^16 == 16 (mod 40). Two folds reduce any uint32_t magnitude to
     * <=65775 without division. On that bounded interval, the product
     * below fits uint32_t and its shift is exactly floor(u / 40). */
    u = (u & 65535u) + (u >> 16) * 16u;
    u = (u & 65535u) + (u >> 16) * 16u;
    r = u - ((u * 52429u) >> 21) * 40u;
    rem = t < 0 ? -(int)r : (int)r;
    return samples[39 + rem];
}

#endif
