/* Pure rectangle union for the small retained overworld HUD lists.
 * Capture-time work only; pixel drawing and the redraw hole are unchanged. */
#ifndef DOOMO_GBA_PANEL_UNION_H
#define DOOMO_GBA_PANEL_UNION_H
#include <stdint.h>

typedef struct { uint8_t x0, y0, x1, y1; } PnRect;
#define PN_UNION_MAX 16

/* Return non-overlapping bands covering exactly the same integer pixels.
 * A result never has more records than the input. Return zero when the
 * input is unsupported or would need more records; callers retain it.
 * Input/output must be separate arrays, each with n valid records. */
static int pn_rect_union(const PnRect *in, unsigned n, PnRect *out)
{
    uint8_t ys[PN_UNION_MAX * 2], starts[PN_UNION_MAX], ends[PN_UNION_MAX];
    unsigned ny = 0, count = 0, i, j, band;
    if (!n || n > PN_UNION_MAX) return 0;
    for (i = 0; i < n; i++) {
        unsigned edge;
        if (in[i].x0 >= in[i].x1 || in[i].y0 >= in[i].y1) return 0;
        for (edge = 0; edge < 2; edge++) {
            uint8_t y = edge ? in[i].y1 : in[i].y0;
            for (j = 0; j < ny && ys[j] < y; j++) {}
            if (j < ny && ys[j] == y) continue;
            {
                unsigned k = ny;
                while (k > j) { ys[k] = ys[k - 1]; k--; }
            }
            ys[j] = y;
            ny++;
        }
    }
    for (band = 0; band + 1 < ny; band++) {
        uint8_t y0 = ys[band], y1 = ys[band + 1];
        unsigned active = 0;
        /* Every original vertical edge is in ys, so one row interval
         * has a constant active set. Sort only its horizontal intervals. */
        for (i = 0; i < n; i++) {
            if (in[i].y0 > y0 || in[i].y1 < y1) continue;
            for (j = active; j && starts[j - 1] > in[i].x0; j--) {
                starts[j] = starts[j - 1];
                ends[j] = ends[j - 1];
            }
            starts[j] = in[i].x0;
            ends[j] = in[i].x1;
            active++;
        }
        for (i = 0; i < active;) {
            uint8_t x0 = starts[i], x1 = ends[i];
            i++;
            while (i < active && starts[i] <= x1) {
                if (ends[i] > x1) x1 = ends[i];
                i++;
            }
            /* Join equal intervals in adjacent vertical bands. Searching
             * at most sixteen output records avoids a second work buffer. */
            for (j = 0; j < count; j++)
                if (out[j].x0 == x0 && out[j].x1 == x1 && out[j].y1 == y0) break;
            if (j < count) out[j].y1 = y1;
            else {
                if (count == n) return 0;
                out[count].x0 = x0; out[count].y0 = y0;
                out[count].x1 = x1; out[count].y1 = y1;
                count++;
            }
        }
    }
    return (int)count;
}
#endif
