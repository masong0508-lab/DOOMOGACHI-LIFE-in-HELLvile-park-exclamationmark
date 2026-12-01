/* et_divtest.c - checks the IWRAM division helpers (src/div.s) against a
 * plain shift-subtract reference at engine-test boot (owner: gba).
 * Logs "ET divtest ok (N cases)" or "ET divtest FAIL ...". */
#include "gba_plat.h"
#include "enginetest.h"

static uint32_t rng = 0x12345678u;
static uint32_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

static uint64_t ref_udiv64(uint64_t n, uint64_t d, uint64_t *r)
{
    uint64_t q = 0, rem = 0;
    int i;
    for (i = 63; i >= 0; i--) {
        rem = (rem << 1) | ((n >> i) & 1);
        if (rem >= d) { rem -= d; q |= (uint64_t)1 << i; }
    }
    *r = rem;
    return q;
}

static int64_t ref_sdiv64(int64_t n, int64_t d, int64_t *r)
{
    uint64_t un = n < 0 ? (uint64_t)0 - (uint64_t)n : (uint64_t)n;
    uint64_t ud = d < 0 ? (uint64_t)0 - (uint64_t)d : (uint64_t)d, ur;
    uint64_t q = ref_udiv64(un, ud, &ur);
    *r = n < 0 ? -(int64_t)ur : (int64_t)ur;
    return (n < 0) != (d < 0) ? -(int64_t)q : (int64_t)q;
}

/* (G9) the low 64 bits of a product by shift-and-add (src/div.s has the
 * ARM __aeabi_lmul) */
static uint64_t ref_mul64(uint64_t a, uint64_t b)
{
    uint64_t r = 0;
    while (b) {
        if (b & 1) r += a;
        a <<= 1;
        b >>= 1;
    }
    return r;
}

/* operands of assorted magnitudes */
static uint32_t pick(void)
{
    uint32_t v = next();
    switch (next() & 7) {
    case 0: return v & 0xF;
    case 1: return v & 0xFF;
    case 2: return v & 0xFFF;
    case 3: return v & 0xFFFF;
    case 4: return v >> (next() & 31);
    case 5: return (uint32_t)-(int32_t)(v & 0xFFF);
    case 6: return 0x80000000u | (v & 7);
    default: return v;
    }
}

/* Same ARM routine used by the original game's billboard collector. */
extern int32_t gba_bb_depth(int32_t rx, int32_t ry, int32_t fx, int32_t fy);
extern uint64_t gba_bb_sq(int32_t dx, int32_t dy);

void et_div_test(void)
{
    volatile uint32_t a, b;
    volatile int64_t la, lb;
    int i, n = 0;
    for (i = 0; i < 3000; i++) {
        uint32_t x = pick(), y = pick();
        uint64_t ur;
        int64_t sr;
        if (!y) y = 1 + (next() & 3);
        a = x; b = y;
        /* unsigned 32 */
        {
            uint32_t q = ref_udiv64(x, y, &ur);
            if (a / b != q || a % b != (uint32_t)ur) goto fail_u;
        }
        /* signed 32 (skip INT_MIN / -1) */
        if (!(x == 0x80000000u && y == 0xFFFFFFFFu)) {
            int32_t q = (int32_t)ref_sdiv64((int32_t)x, (int32_t)y, &sr);
            if ((int32_t)a / (int32_t)b != q || (int32_t)a % (int32_t)b != (int32_t)sr)
                goto fail_s;
        }
        /* signed 64: 32-bit range and wide values */
        {
            int64_t nx = (int32_t)x, ny = (int32_t)y, q;
            if (i & 1) nx = (int64_t)(((uint64_t)next() << 32) | x);
            if ((i & 3) == 3) ny = (int64_t)(((uint64_t)(next() & 0xFF) << 32) | y);
            if (!ny) ny = 3;
            la = nx; lb = ny;
            q = ref_sdiv64(nx, ny, &sr);
            if (la / lb != q || la % lb != sr) goto fail_l;
            /* (G9) 64 by 32 (the raycast steps' (CELLU << 32) / dx) */
            la = (int64_t)(((uint64_t)(next() & 0xFFFFF) << 32) | next());
            if (i & 4) la = -la;
            lb = (int32_t)y;
            q = ref_sdiv64(la, lb, &sr);
            if (la / lb != q || la % lb != sr) goto fail_l;
            /* (G9) 64-bit products */
            la = nx; lb = ny;
            if ((uint64_t)(la * lb) != ref_mul64((uint64_t)nx, (uint64_t)ny)) goto fail_m;
            la = (int32_t)x; lb = (int32_t)y;
            if ((uint64_t)(la * lb) != ref_mul64((uint64_t)(int64_t)(int32_t)x, (uint64_t)(int64_t)(int32_t)y))
                goto fail_m;
        }
        n++;
    }
    /* Directed carry, sign and high-limb cases for the unrolled 64/32
     * path. Include divisors on either side of 16-bit boundaries and
     * above INT32_MAX; all signed inputs/quotients remain representable. */
    {
        static const uint32_t den[] = {
            1u, 2u, 3u, 63u, 64u, 65535u, 65536u, 65537u,
            0x7fffffffu, 0x80000000u, 0x80000001u, 0xffffffffu
        };
        for (i = 0; i < 192; ++i) {
            int64_t sr, q;
            uint64_t hi = (i & 4) ? 0x7fffffffu : 0u;
            uint64_t lo = (i & 8) ? 0xffffffffu : next();
            la = (int64_t)((hi << 32) | lo);
            lb = (int64_t)den[(unsigned)i / 16u];
            if (i & 1) la = -la;
            if (i & 2) lb = -lb;
            q = ref_sdiv64(la, lb, &sr);
            if (la / lb != q || la % lb != sr) goto fail_l;
            ++n;
        }
    }
    /* Independent rounding is observable: two -1/65536 products must
     * yield -2, not the -1 from shifting the sum of the products. */
    if (gba_bb_depth(-1, -1, 1, 1) != -2) {
        gba_logf("ET divtest FAIL billboard negative fraction");
        return;
    }
    for (i = 0; i < 512; ++i) {
        int32_t rx = (int32_t)(next() & 0x0fffffffu) - 0x08000000;
        int32_t ry = (int32_t)(next() & 0x0fffffffu) - 0x08000000;
        int32_t fx = (int32_t)(next() % 131073u) - 65536;
        int32_t fy = (int32_t)(next() % 131073u) - 65536;
        int32_t want = (int32_t)(((int64_t)rx * fx) >> 16) +
                       (int32_t)(((int64_t)ry * fy) >> 16);
        if (gba_bb_depth(rx, ry, fx, fy) != want) {
            gba_logf("ET divtest FAIL billboard projection case %d", i);
            return;
        }
    }
    gba_logf("ET bb projection ok (513 cases)");
    /* The same routine is now used in demon AI range decisions. Compare
     * to shift-and-add, including the unsigned sum at signed extremes. */
    {
        static const int32_t edge[] = { 0, 1, -1, 65535, -65535, 65536,
                                       -65536, INT32_MAX, INT32_MIN };
        for (i = 0; i < 209; ++i) {
            int32_t x = i < 81 ? edge[i / 9] : (int32_t)next();
            int32_t y = i < 81 ? edge[i % 9] : (int32_t)next();
            uint64_t ux = (uint64_t)(int64_t)x, uy = (uint64_t)(int64_t)y;
            uint64_t want = ref_mul64(ux, ux) + ref_mul64(uy, uy);
            if (gba_bb_sq(x, y) != want) {
                gba_logf("ET actor range square FAIL case %d", i);
                return;
            }
        }
    }
    gba_log("ET actor range square ok (209 cases)");
    /* division by zero must not hang or crash */
    a = 1234; b = 0;
    (void)(a / b);
    (void)((int32_t)a / (int32_t)b);
    gba_logf("ET divtest ok (%d cases)", n);
    return;
fail_u:
    gba_logf("ET divtest FAIL u32 %u / %u", (unsigned)a, (unsigned)b);
    return;
fail_s:
    gba_logf("ET divtest FAIL s32 %d / %d", (int)(int32_t)a, (int)(int32_t)b);
    return;
fail_m:
    gba_logf("ET divtest FAIL mul64 %08x%08x * %08x%08x",
             (unsigned)((uint64_t)la >> 32), (unsigned)la,
             (unsigned)((uint64_t)lb >> 32), (unsigned)lb);
    return;
fail_l:
    gba_logf("ET divtest FAIL s64 %08x%08x / %08x%08x",
             (unsigned)((uint64_t)la >> 32), (unsigned)la,
             (unsigned)((uint64_t)lb >> 32), (unsigned)lb);
}
