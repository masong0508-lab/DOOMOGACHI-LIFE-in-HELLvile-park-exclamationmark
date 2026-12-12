/* Shared ray-walk body, included with TRACE_NAME, TRACE_LINKAGE and
 * TRACE_NARROW defined by actor.c. Keep the plane tests, Y-on-tie
 * traversal, collision/mover queries and output rounding in one place.
 * The bounded variant is only entered for nonnegative origins/range. */
/* Grid march along a 2D direction: calls back nothing, returns the world
 * hit distance (fix16) of a ray with slope (dz per unit of distance, fix16)
 * starting at z0 (fix16), stopping at maxd. */
TRACE_LINKAGE fix16 TRACE_NAME(fix16 x0, fix16 y0, fix16 z0, fix16 dx, fix16 dy, fix16 slope,
               fix16 maxd, fix16 *hx, fix16 *hy, fix16 *hz)
{
    int cx = FIX2INT(x0) / CELLU, cy = FIX2INT(y0) / CELLU;
    /* The map is fixed for the duration of a trace. Keep its dimensions
     * and a linear cell index across the DDA walk so normal in-map steps
     * need neither a cross-file map_cell_safe() call nor cy*w multiply.
     * Outside cells still use exactly the original solid sentinel. */
    const DoomoMap *const trace_map = &doomo_map;
    const int trace_w = trace_map->w, trace_h = trace_map->h;
    int trace_index = cy * trace_w + cx;
    int stepx = dx < 0 ? -1 : 1, stepy = dy < 0 ? -1 : 1, i;
    const int ystride = stepy * trace_w;
#if TRACE_NARROW
    uint32_t ddx, ddy, sx, sy, d = 0;
#else
    int64_t adx = dx < 0 ? -(int64_t)dx : dx, ady = dy < 0 ? -(int64_t)dy : dy;
    int64_t ddx = adx ? (((int64_t)CELLU << 32) / adx) : ((int64_t)1 << 40);
    int64_t ddy = ady ? (((int64_t)CELLU << 32) / ady) : ((int64_t)1 << 40);
    int64_t sx, sy, d = 0;
#endif
    int64_t dhit = maxd;
    const DoomoCell *cell = ((unsigned)cx < (unsigned)trace_w &&
                             (unsigned)cy < (unsigned)trace_h)
                                ? &trace_map->cells[trace_index]
                                : map_cell_safe(trace_map, cx, cy);
    int fl = cell_floor(cell, cx, cy), ce = cell_ceil(cell, cx, cy);
    /* Many Hell Breach sight rays travel across dozens of equal-height
     * tiles. A 64-bit division for every one of those tiles is especially
     * costly on ARM7TDMI (the GBA has no hardware divide). The crossing
     * depth depends only on the plane height and this ray, so reuse it
     * while the floor/ceiling stays at the same height. No heap, tables,
     * new persistent memory, or change in ray-hit results on any port. */
#if !TRACE_NARROW
    int last_floor = 0, last_ceil = 0;
    int floor_valid = 0, ceil_valid = 0;
    int64_t floor_cross = 0, ceil_cross = 0;
#endif
    /* Reuse the exact height at this DDA boundary: the end of one
     * iteration is the start of the next. Do not change the plane-hit
     * division or the original open-sky/zero-slope branch. */
    int64_t ray_z = z0;
#if TRACE_NARROW
    trace_axis32(x0, dx, &ddx, &sx);
    trace_axis32(y0, dy, &ddy, &sy);
    /* Level shots and same-height sight rays have no plane crossing
     * between cells. Test the initial height once, then only on cell
     * entry. floor(z0) and ceil(z0) preserve both exact contacts and
     * fractional 16.16 offsets without repeated wide comparisons.
     * Keep the Y-on-tie walk, live mover heights, out-of-map sentinel,
     * iteration limit and the rule that the initial wall is ignored. */
    if (!slope) {
        const int zfloor = FIX2INT(z0);
        const int zceil = zfloor + (((uint32_t)z0 & 65535u) != 0);
        if (zfloor < fl || (ce < SKY_CEIL && zceil > ce)) {
            dhit = 0;
            goto trace_finish;
        }
        for (i = 0; i < 160; ++i) {
            uint32_t dnext = sx < sy ? sx : sy;
            if (dnext >= (uint32_t)maxd) break;
            d = dnext;
            if (sx < sy) {
                sx += ddx;
                cx += stepx;
                trace_index += stepx;
            } else {
                sy += ddy;
                cy += stepy;
                trace_index += ystride;
            }
            cell = ((unsigned)cx < (unsigned)trace_w &&
                    (unsigned)cy < (unsigned)trace_h)
                       ? &trace_map->cells[trace_index]
                       : map_cell_safe(trace_map, cx, cy);
            if (cell->wall) { dhit = d; break; }
            fl = cell_floor(cell, cx, cy);
            ce = cell_ceil(cell, cx, cy);
            if (zfloor < fl || (ce < SKY_CEIL && zceil > ce)) {
                dhit = d;
                break;
            }
        }
        goto trace_finish;
    }
#else
    /* Multiplication rather than a signed left shift also defines the
     * existing wide fallback for negative origins. */
    int64_t cellx0 = (int64_t)cx * CELLU * 65536, celly0 = (int64_t)cy * CELLU * 65536;
    if (dx < 0) sx = adx ? ((int64_t)(x0 - cellx0) * 65536) / adx : ((int64_t)1 << 40);
    else sx = adx ? (((cellx0 + ((int64_t)CELLU << 16)) - x0) * 65536) / adx : ((int64_t)1 << 40);
    if (dy < 0) sy = ady ? ((int64_t)(y0 - celly0) * 65536) / ady : ((int64_t)1 << 40);
    else sy = ady ? (((celly0 + ((int64_t)CELLU << 16)) - y0) * 65536) / ady : ((int64_t)1 << 40);
#endif
    for (i = 0; i < 160; i++) {
#if TRACE_NARROW
        uint32_t dnext = sx < sy ? sx : sy;
#else
        int64_t dnext = sx < sy ? sx : sy;
#endif
        /* (integration) "* 65536" instead of "<< 16" on values that can be
         * negative (UBSan: left shift of negative value); same code. */
        int64_t zf = (int64_t)fl * 65536, zc = (int64_t)ce * 65536;
        /* floor / ceiling planes inside this cell */
#if TRACE_NARROW
        /* A monotone sloped ray can intersect a plane in [d,dnext)
         * only if its exact endpoint height has passed that plane.
         * Compute the next boundary height once and reuse it below.
         * The old divide rounded the intersection distance down.
         * For an upward ray the low sixteen product bits distinguish
         * an endpoint exactly on the ceiling from one just above it.
         * Downward rounding already makes znext < zf equivalent to
         * the exact strict comparison. No divide on non-hit cells. */
        int64_t next_product = (int64_t)slope * dnext;
        int64_t next_z = z0 + (next_product >> 16);
        if (slope < 0) {
            if (ray_z <= zf) { dhit = d; break; }
            if (next_z < zf) {
                int64_t cross = ((zf - z0) * 65536) / slope;
                if (cross >= d && cross < dnext) { dhit = cross; break; }
            }
        } else if (ce < SKY_CEIL) {
            if (ray_z >= zc) { dhit = d; break; }
            if (next_z > zc || (next_z == zc && ((uint64_t)next_product & 65535u))) {
                int64_t cross = ((zc - z0) * 65536) / slope;
                if (cross >= d && cross < dnext) { dhit = cross; break; }
            }
        } else {
            if (z0 < zf) { dhit = d; break; }
        }
#else
        if (slope < 0) {
            if (!floor_valid || fl != last_floor) {
                floor_cross = ((zf - z0) * 65536) / slope; /* identical signed division */
                last_floor = fl;
                floor_valid = 1;
            }
            if (ray_z <= zf) { dhit = d; break; }
            if (floor_cross >= d && floor_cross < dnext) { dhit = floor_cross; break; }
        } else if (slope > 0 && ce < SKY_CEIL) {
            if (!ceil_valid || ce != last_ceil) {
                ceil_cross = ((zc - z0) * 65536) / slope;
                last_ceil = ce;
                ceil_valid = 1;
            }
            if (ray_z >= zc) { dhit = d; break; }
            if (ceil_cross >= d && ceil_cross < dnext) { dhit = ceil_cross; break; }
        } else {
            int64_t zz = z0;
            if (zz < zf || (ce < SKY_CEIL && zz > zc)) { dhit = d; break; }
        }
#endif
#if TRACE_NARROW
        if (dnext >= (uint32_t)maxd) { dhit = maxd; break; }
#else
        if (dnext >= maxd) { dhit = maxd; break; }
#endif
        d = dnext;
        if (sx < sy) {
            sx += ddx;
            cx += stepx;
            trace_index += stepx;
        } else {
            sy += ddy;
            cy += stepy;
            trace_index += ystride;
        }
        cell = ((unsigned)cx < (unsigned)trace_w &&
                (unsigned)cy < (unsigned)trace_h)
                   ? &trace_map->cells[trace_index]
                   : map_cell_safe(trace_map, cx, cy);
        if (cell->wall) { dhit = d; break; }
        fl = cell_floor(cell, cx, cy);
        ce = cell_ceil(cell, cx, cy);
#if TRACE_NARROW
        ray_z = next_z;
#else
        if (slope) ray_z = z0 + (((int64_t)slope * d) >> 16);
#endif
        if (ray_z < ((int64_t)fl * 65536) ||
            (ce < SKY_CEIL && ray_z > ((int64_t)ce * 65536))) { dhit = d; break; }
    }
#if TRACE_NARROW
trace_finish:
#endif
    if (dhit > maxd) dhit = maxd;
    if (dhit < 0) dhit = 0;
    if (hx) *hx = x0 + (fix16)((dx * dhit) >> 16);
    if (hy) *hy = y0 + (fix16)((dy * dhit) >> 16);
    if (hz) *hz = z0 + (fix16)((slope * dhit) >> 16);
    return (fix16)dhit;
}
