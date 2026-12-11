#ifndef DOOMO_FP_APARTMENT_SPAN_H
#define DOOMO_FP_APARTMENT_SPAN_H

/* y = mid + base - f * fh; keep exactly the old inclusive range
 * top - fh <= y <= bottom. Inputs are bounded UI coordinates and
 * fh > 0. Ascending floor order preserves the original painter order. */
static inline void fp_apartment_span(int mid, int base, int fh, int top,
                                     int bottom, int floors, int *first, int *last)
{
    int lo = mid + base - bottom;
    int hi = mid + base - top + fh;
    *first = lo <= fh ? 1 : (lo + fh - 1) / fh;
    *last = hi / fh;
    if (*last > floors) *last = floors;
}
#endif
