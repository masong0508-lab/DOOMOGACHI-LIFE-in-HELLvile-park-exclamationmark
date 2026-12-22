/* test_crowd_pick.c - crowd_pick.h: a capped street crowd cannot flicker, and its order is stable. */
#include <stdio.h>
#include <stdlib.h>
#include "crowd_pick.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static int has(const HoofCrowdCand *c, const uint8_t *out, int m, int id)
{
    for (int i = 0; i < m; i++) if (c[out[i]].id == id) return 1;
    return 0;
}

int main(void)
{
    HoofCrowdCand c[HOOF_CROWD_MAX];
    HoofCrowdPick keep = {0};
    uint8_t out[HOOF_CROWD_MAX];
    int m, i, f;

    /* nearest first, at most the cap, back to front */
    for (i = 0; i < 10; i++) c[i] = (HoofCrowdCand){(int16_t)(100 + i), 1000 + i * 40, 1000 + (i * 7) % 5 * 30};
    m = hoof_crowd_pick(&keep, c, 10, 1000, 1000, 4, HOOF_CROWD_STAY, out);
    CHECK(m == 4);
    for (i = 0; i < 4; i++) CHECK(has(c, out, m, 100 + i));
    for (i = 1; i < m; i++) CHECK(c[out[i - 1]].y <= c[out[i]].y);
    CHECK(keep.dropped == 6);

    /* the candidates' order does not change the choice or the draw order */
    {
        HoofCrowdCand r[10];
        HoofCrowdPick k2 = {0};
        uint8_t o2[HOOF_CROWD_MAX];
        for (i = 0; i < 10; i++) r[i] = c[9 - i];
        CHECK(hoof_crowd_pick(&k2, r, 10, 1000, 1000, 4, HOOF_CROWD_STAY, o2) == 4);
        for (i = 0; i < 4; i++) CHECK(r[o2[i]].id == c[out[i]].id);
    }

    /* equal y: ties by id, every time */
    {
        HoofCrowdCand t[3] = {{7, 10, 50}, {3, 20, 50}, {5, 30, 50}};
        HoofCrowdPick k3 = {0};
        uint8_t o3[3];
        CHECK(hoof_crowd_pick(&k3, t, 3, 0, 0, 3, 0, o3) == 3);
        CHECK(t[o3[0]].id == 3 && t[o3[1]].id == 5 && t[o3[2]].id == 7);
    }

    /* hysteresis: two residents trading distance by a few units every frame at the cap's edge.
     * Without it the drawn one would swap each frame; with it the first choice holds. */
    {
        HoofCrowdPick k4 = {0};
        int swaps = 0, last = -1;
        for (f = 0; f < 60; f++) {
            HoofCrowdCand t[3] = {{1, 0, 0}, {2, 200 + (f & 1 ? 4 : -4), 0}, {3, 200 + (f & 1 ? -4 : 4), 0}};
            uint8_t o4[3];
            CHECK(hoof_crowd_pick(&k4, t, 3, 0, 0, 2, HOOF_CROWD_STAY, o4) == 2);
            int second = t[o4[0]].id == 1 ? t[o4[1]].id : t[o4[0]].id;
            if (last >= 0 && second != last) swaps++;
            last = second;
        }
        CHECK(swaps == 0);
        /* ...and without hysteresis it would have swapped */
        HoofCrowdPick k5 = {0};
        swaps = 0; last = -1;
        for (f = 0; f < 60; f++) {
            HoofCrowdCand t[3] = {{1, 0, 0}, {2, 200 + (f & 1 ? 4 : -4), 0}, {3, 200 + (f & 1 ? -4 : 4), 0}};
            uint8_t o5[3];
            hoof_crowd_pick(&k5, t, 3, 0, 0, 2, 0, o5);
            int second = t[o5[0]].id == 1 ? t[o5[1]].id : t[o5[0]].id;
            if (last >= 0 && second != last) swaps++;
            last = second;
        }
        CHECK(swaps > 50);
    }

    /* a crowd walking past the camera: no resident is dropped for one or two frames and back */
    {
        HoofCrowdPick k6 = {0};
        static uint8_t drawn[400][40];
        enum { N = 40, FR = 400 };
        srand(7);
        int sx[N], sy[N], vx[N];
        for (i = 0; i < N; i++) { sx[i] = rand() % 2000 - 1000; sy[i] = rand() % 600 - 300; vx[i] = rand() % 7 - 3; }
        for (f = 0; f < FR; f++) {
            HoofCrowdCand t[N];
            uint8_t o6[N];
            for (i = 0; i < N; i++) t[i] = (HoofCrowdCand){(int16_t)i, sx[i] + vx[i] * f, sy[i]};
            m = hoof_crowd_pick(&k6, t, N, f * 2, 0, HOOF_CROWD_CAP, HOOF_CROWD_STAY, o6);
            for (i = 0; i < m; i++) drawn[f][t[o6[i]].id] = 1;
        }
        int blinks = 0;
        for (i = 0; i < N; i++)
            for (f = 1; f + 2 < FR; f++)
                if (drawn[f - 1][i] && !drawn[f][i] && (drawn[f + 1][i] || drawn[f + 2][i])) blinks++;
        CHECK(blinks == 0);
        if (blinks) printf("  %d blinks\n", blinks);
    }

    /* over-full calls are counted, not overrun */
    {
        HoofCrowdPick k7 = {0};
        HoofCrowdCand big[HOOF_CROWD_MAX];
        for (i = 0; i < HOOF_CROWD_MAX; i++) big[i] = (HoofCrowdCand){(int16_t)i, i, 0};
        CHECK(hoof_crowd_pick(&k7, big, HOOF_CROWD_MAX + 10, 0, 0, 200, 0, out) == HOOF_CROWD_MAX);
        CHECK(k7.dropped == 10);
    }

    printf("test_crowd_pick: %s\n", fails ? "FAILED" : "all passed");
    return fails != 0;
}
