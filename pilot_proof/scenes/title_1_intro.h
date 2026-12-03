/* title_1_intro.h - main title "Huggle Up!": the intro (bars 1-8). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length.
 * Helpers of this section are named t1_*.
 * One place for the four shots: the Wall's town end. The Wall runs from its end to the right; at x T1_BX its long arm
 * leaves it and runs straight away to the horizon, dividing the land: HaHaland to the left of the arm (and in front of
 * the Wall), the other side to the right of the arm (behind the Wall). Seen from the Wall's top (S1's end, S2) both lie
 * far below, to one horizon at eye level: bright fields on the left, the other side's dark land, its smog and smoke on
 * the right (no people: CAST_MODELS 4.5). From the plaza (S3) the arm runs off behind the town. Nobody looks at the
 * other side but Nana, once. 180 BPM: a beat is 10 frames, a bar 40; every pose lands ON its beat.
 * Mouths sing the choir's syllables (title_lip.h, CHOIR); from 210 nobody on screen sings. */
#include "title_lip.h"

/* ============================================================== INTRO (bars 1-8): the slow fuse */
/* ---------------------------------------------------------------- shared helpers */
static const uint8_t T1_B4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
/* a disc in screen space, dithered: `level` of 16 pixels drawn (16 = solid) */
static void t1_ddisc(float cx, float cy, float r, uint8_t c, int level) {
    if (level <= 0 || r <= 0.3f) return;
    int x0 = (int)floorf(cx - r), x1 = (int)ceilf(cx + r), y0 = (int)floorf(cy - r), y1 = (int)ceilf(cy + r);
    x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0; x1 = x1 > TW - 1 ? TW - 1 : x1; y1 = y1 > TH - 1 ? TH - 1 : y1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            if (dx * dx + dy * dy <= r * r && (level >= 16 || T1_B4[y & 3][x & 3] < level)) tk_fb[y][x] = c;
        }
}
/* the Mayor's beak on the choir's "Hee"s (CHOIR track): open on the note, shut for the breath before the next one.
 * The notes are 20 frames long on 0-79 and 10 on 80-119; 117-119 is the breath before HA! */
static float t1_lip_beak(int f) {
    int len = f < 80 ? 20 : 10, ph = f % len;
    if (f >= 117 && f < 120) return 0;
    if (ph >= len - 3) return 0.02f;
    return 0.05f + 0.42f * lip_open(LIPO_CHOIR, f) * (ph == 0 ? 0.6f : 1.0f);
}
/* a rig character sings the choir's line: the track's shape and openness on the mouth (act_lip), shut between lines */
static void t1_lip_choir(Pose *p, int f) {
    if (lip_shape(LIPV_CHOIR, f) == LV_REST) { p->mshape = MO_SMILE; p->mouth = 0; return; }
    act_lip(p, lip_shape(LIPV_CHOIR, f), lip_open(LIPO_CHOIR, f));
}
/* a paint roller on a long pole: the hand at (hx, hy), the roller's head at (rx, ry); s = its size (1 = the Mayor at s 1) */
static void t1_roller(float hx, float hy, float rx, float ry, float s) {
    float ang = atan2f(ry - hy, rx - hx), ex = rx - cosf(ang) * 2.5f * s, ey = ry - sinf(ang) * 2.5f * s;
    float mx = hx + (ex - hx) * 0.74f, my = hy + (ey - hy) * 0.74f;
    wd_tube(mx, my, rx, ry, 0.55f * s, 0.55f * s, PAL_GRAY_D, PAL_GRAY, PAL_GRAY_L, PAL_WHITE);
    wd_tube(hx, hy, mx, my, 1.2f * s, 1.0f * s, PAL_PAINT(PAINT_CHOCOLATE, 1), PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_HONEY, 2));
    wd_rect(rx - 6 * s, ry - 2.2f * s, 12 * s, 4.4f * s, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0));
    for (int k = 0; k < 6; k++) wd_line(rx + (k * 2 - 5) * s, ry - 1.6f * s, rx + (k * 2 - 5.6f) * s, ry + 1.6f * s, 0.35f * s, PAL_PAINT(PAINT_ROSE, 1));
    wd_rect(rx - 7 * s, ry - 1.4f * s, 1.2f * s, 2.8f * s, PAL_GRAY_L, PAL_GRAY_D);
    wd_rect(rx + 5.8f * s, ry - 1.4f * s, 1.2f * s, 2.8f * s, PAL_GRAY_L, PAL_GRAY_D);
}
/* the sun at dawn: a warm disc with a honey rim and one ring of glow (it stays warm at every darken level) */
static void t1_sun(float x, float y, float r) {
    t1_ddisc(wd_sx(x), wd_sy(y), (r + 6) * wd_z, PAL_PAINT(PAINT_HONEY, 2), 5);
    wd_blob_ol(x, y, r, r, 0, PAL_PAINT(PAINT_TANGERINE, 2), PAL_PAINT(PAINT_HONEY, 2), WB_OUT);
}
/* the sun in screen space (it is at infinity: a crane or a pedestal does not move it), centre (sx, sy), radius rp px */
static void t1_sun_scr(float sx, float sy, float rp) {
    float wx = wd_cx + (sx - TW * 0.5f) / wd_z, wy = wd_cy + (sy - TH * 0.5f) / wd_z;
    t1_sun(wx, wy, rp / wd_z);
}
/* a dark smoke plume of the other side in screen space: from its base (bx, by), s = its size in px, leaning right
 * with the wind (away from the town). Puffs born every 3 frames, so it reads as one column that rolls and thins */
static void t1_plume(float t, float bx, float by, float s, uint32_t seed) {
    const float per = 3;
    int n1 = (int)floorf(t / per);
    for (int n = n1 - 30; n <= n1; n++) {
        float a = t - n * per;
        if (a < 0) continue;
        float r = s * (0.9f + 0.035f * a) * (0.8f + 0.4f * hashf(seed * 31u + (uint32_t)n));
        float px = bx + s * (0.0022f * a * a + 0.5f * sinf(a * 0.09f + n * 0.9f)), py = by - s * 0.55f * a;
        int lv = a < 24 ? 12 : (int)(12 - (a - 24) * 0.2f);
        if (lv <= 0) continue;
        t1_ddisc(px, py, r, a < 10 ? PAL_PAINT(PAINT_JET, 2) : PAL_PAINT(PAINT_CHARCOAL, 0), lv);
        if (a > 6) t1_ddisc(px - 0.3f * r, py - 0.3f * r, r * 0.45f, PAL_RAMP(RAMP_VAPE, 1), lv / 2);   /* its lit top, a little lighter */
    }
}
/* Both sides seen from above the Wall, to the horizon. The Wall we face runs from its town end (screen x ex) to the
 * right; at the junction (screen x bx, world x T1_BX in S1) its long arm leaves it and runs straight away from us to the
 * vanishing point (vx, hy) on the horizon, dividing the land: HaHaland to its left (bright fields, a far town; the
 * camera is on this side, so we see the arm's town face), the other side to its right, seen over the arm's top (dark
 * fields, a crooked far skyline, smoke: no people). csy = the Wall's top on screen; kg = the slope of the arm's foot
 * line from the vanishing point (eye height over the camera's distance from the arm's plane); zs = px per world unit at
 * the junction. The Wall we face is drawn after this and hides the rest. When the Wall's top is above the horizon (the
 * camera is below it), the arm is hidden and only HaHaland, left of the town end, shows */
static void t1_lands(float hy, float vx, float ex, float bx, float csy, float kg, float zs) {
    static const uint8_t HOUSE[4] = { PAINT_PEACH, PAINT_LEMON, PAINT_BUBBLEGUM, PAINT_WHITE }, ROOF[3] = { PAINT_ROSE, PAINT_TEAL, PAINT_GRAPE };
    static const uint8_t FIELD[4] = { 6, 5, 6, 7 };
    int seen = csy > hy + 0.5f;                                                   /* we are above the Wall's top */
    uint8_t st2 = PAL_RAMP(RAMP_STONE, 2), st3 = PAL_RAMP(RAMP_STONE, 3), st4 = PAL_RAMP(RAMP_STONE, 4), st5 = PAL_RAMP(RAMP_STONE, 5);
    uint8_t far = PAL_RAMP(RAMP_VAPE, 2), mid = PAL_RAMP(RAMP_VAPE, 1), dk = PAL_PAINT(PAINT_JET, 2), dd = PAL_PAINT(PAINT_JET, 1);
    float dist = csy - hy, span = fmaxf(bx - vx, 1);
    for (int x = 0; x < TW; x++) {
        float hill = 3.0f + 2.0f * sinf(x * 0.047f + 0.6f) + 1.2f * sinf(x * 0.13f + 2.0f);
        uint32_t sh = tk_hash((uint32_t)(x / 5) * 2246822519u + 5u);
        float spire = (sh % 4 == 0) ? 3 + (sh >> 8) % 7 - (x % 5 == 0 || x % 5 == 4 ? 2 : 0) : 1.5f + (sh >> 12) % 2;   /* a crooked far skyline */
        int haha_sky = !seen ? x < ex : x < vx;
        int y0 = (int)(hy - (haha_sky ? hill : spire));
        uint32_t hh = tk_hash((uint32_t)(x / 7) * 2654435761u + 17u);
        int hx = x % 7, house = (hh % 3) != 0 && hx >= 1 && hx <= 4;
        float u = (x - vx) / span, sc = zs * u + 1e-3f;                            /* along the arm: 1 at the junction, 0 at the horizon */
        for (int y = y0 < 0 ? 0 : y0; y < TH; y++) {
            float d = y - hy;
            int zone;                                                             /* 0 HaHaland, 1 the arm's face, 2 the other side */
            if (!seen) zone = x < ex ? 0 : 2;
            else if (d < 0) zone = haha_sky ? 0 : 2;
            else if (x <= vx || d > (x - vx) * kg) zone = 0;                       /* left of the arm's foot */
            else if (y < csy && d >= dist * u) zone = 1;                           /* under the arm's top line */
            else zone = y < csy ? 2 : 0;
            uint8_t c;
            if (zone == 0) {                                                      /* HaHaland */
                if (d < 2) c = PAL_PAINT(PAINT_LAVENDER, 2);                                          /* far hills, blue with distance */
                else if (d < 3) c = T1_B4[y & 3][x & 3] < 8 ? PAL_PAINT(PAINT_LAVENDER, 2) : PAL_RAMP(RAMP_MINT, 5);
                else if (d < 10) {                                                                      /* the far town in its gardens */
                    c = PAL_RAMP(RAMP_MINT, 5);
                    if (house && d >= 5 && d < 8) c = PAL_PAINT(HOUSE[(hh >> 4) % 4], 2);
                    if (house && d >= 4 && d < 5 && hx >= 2 && hx <= 3) c = PAL_PAINT(ROOF[(hh >> 8) % 3], 1);
                } else {                                                                                /* fields, wider as they near */
                    float bf = logf(d / 10.0f) / 0.24f + 0.3f * sinf(x * 0.045f + 1);
                    int band = (int)bf;
                    c = band & 1 ? PAL_RAMP(RAMP_GRASS, FIELD[(band >> 1) & 3]) : PAL_RAMP(RAMP_MINT, 6);
                    if (bf - band < 0.06f + 0.6f / d) c = PAL_RAMP(RAMP_GRASS, 4);                         /* a hedge */
                }
            } else if (zone == 1) {                                               /* the arm's town face, in the shade, to the horizon */
                float hgt = (d - dist * u) / sc - 4;                                /* world units under its top */
                c = st4;
                if (hgt > 0 && sc > 0.32f && fmodf(hgt, 9.5f) < 0.9f / sc) c = st3;   /* its courses converge on the vanishing point (until they crowd) */
                if (d < dist * u + 1 + u * 1.5f) c = st5;                           /* the sunlit edge of its top */
                else if (d > (x - vx) * kg - 1.5f) c = st2;                         /* its foot */
            } else {                                                              /* the other side */
                if (d < 0) c = mid;                                                                     /* the crooked skyline */
                else if (d < 2) c = T1_B4[y & 3][x & 3] < 10 ? far : mid;
                else if (d < 8) {
                    c = mid;
                    uint32_t rh = tk_hash((uint32_t)(x / 4) * 40503u + (uint32_t)(y / 2) * 7u);
                    if (rh % 7 == 0) c = dk;                                                            /* ruins and slag */
                } else {                                                                                /* dead fields, wider as they near */
                    float bf = logf(d / 8.0f) / 0.3f + 0.4f * sinf(x * 0.06f + 2);
                    int band = (int)bf;
                    c = band & 1 ? dk : mid;
                    if (bf - band < 0.05f + 0.5f / d) c = dd;
                }
            }
            tk_fb[y][x] = c;
        }
    }
    if (!seen) return;
    for (int k = 0; k < 40; k++) {                                                /* the spikes along the arm's top, closer and closer */
        float uk = 1.0f / (1.0f + k * 0.16f), px = vx + span * uk, py = hy + dist * uk, h = 9 * zs * uk, w = 6 * zs * uk * uk;
        if (h < 0.7f) break;
        if (px - w > TW) continue;
        tk_tri((int)lroundf(px - w), (int)lroundf(py), (int)lroundf(px + w), (int)lroundf(py), (int)lroundf(px + 0.2f * w), (int)lroundf(py - h), st2);
    }
}
/* the other side's air, seen over the arm: smog from the Wall's top up to the horizon and a little above it, darker
 * near us. Only over the other side (right of the vanishing point, above the arm's top line) */
static void t1_murk(float t, float hy, float vx, float bx, float csy) {
    float dist = csy - hy, span = fmaxf(bx - vx, 1);
    for (int py = (int)(hy - 14); py < (int)csy; py++) {
        if (py < 0 || py >= TH) continue;
        float u = py < hy ? (hy - py) / 14.0f : 0;                                /* above the horizon it thins out */
        int x0 = (int)vx + 1;
        if (py >= hy && dist > 0) x0 = (int)ceilf(vx + span * (py - hy) / dist);   /* stay above the arm's top */
        for (int px = x0 < 0 ? 0 : x0; px < TW; px++) {
            float wv = 0.18f * sinf(px * 0.06f + t * 0.03f) + 0.12f * sinf(px * 0.17f - t * 0.05f);
            int lv = (int)((py < hy ? (1 - u) * 7 : 3 + 3 * (py - hy) / fmaxf(dist, 1)) * (1 - wv));
            if (lv > 0 && T1_B4[py & 3][px & 3] < lv) tk_fb[py][px] = py < hy ? PAL_PAINT(PAINT_GRAPE, 0) : PAL_PAINT(PAINT_JET, 2);
        }
    }
}

/* ---------------------------------------------------------------- S1 0-79: the Wall at dawn
 * "Hee. Hee. Hee. Hee." A crane up the Wall at its town end, in three surges, one on each timpani hit; on every hit the
 * Wall shudders (dust from the joints, the ladder rattles). At the top: spikes, birds, the sun, and the Mayor, who sings
 * along with his eyes shut, raises his roller and cuts into S2's first stroke. World: set_wall's Wall (end x 112, top
 * y -128), the plaza at y 0..6; the ladder at x 131, its top rung under his feet at y -138; he is s 0.6. */
#define T1_LX 131.0f
#define T1_LTOP (-138.0f)
#define T1_BX 170.0f                                                      /* where the Wall's long arm leaves it (S1 world) */
#define T1_SUNSX 143.0f                                                   /* the sun in S1, screen space; S2 opens on (141, 65) */
#define T1_SUNSY 66.0f
#define T1_SUNR 52.0f
static void t1_s1_cam(float t, float *cy, float *z) {
    /* each surge leaves ON its hit at full speed and has nearly stopped before the next. The first two climb the face
     * (the top stays out of frame); the third is the big one: it rises past the top and pulls back to show it, and the
     * sun, and who is up there */
    float s1 = k_out(t, 0, 18), s2 = k_out(t, 20, 38), s3 = k_out(t, 40, 58);
    *cy = -16 - 34 * s1 - 30 * s2 - 70 * s3 - 2 * k_drift(t, 60, 30);
    *z = 1.8f - 0.5f * s3;
    for (int h = 0; h <= 60; h += 20) {                                       /* the impact: 1.5 down for two frames, back over five */
        float d = t - h;
        if (d >= 0 && d < 2) *cy += 1.5f;
        else if (d >= 2 && d < 7) *cy += 1.5f * (1 - k_out(d, 2, 7));
    }
}
/* the Wall (set_wall's), with the spikes the Mayor has painted (the first `pink`) and, when the camera stands left of its
 * end, its end face in perspective: kd = how far the end face's back edge is drawn toward the eye (0.9 = a thick wall) */
static void t1_wall(int pink, float kd) {
    const float x0 = 112, y0 = -128;
    uint8_t s1 = PAL_RAMP(RAMP_STONE, 1), s2 = PAL_RAMP(RAMP_STONE, 2), s3 = PAL_RAMP(RAMP_STONE, 3), s4 = PAL_RAMP(RAMP_STONE, 4);
    if (kd > 0 && wd_cx < x0) {
        float fx = wd_cx + (x0 - wd_cx) * kd, ft = wd_cy + (y0 - wd_cy) * kd, fb = wd_cy + (6 - wd_cy) * kd;
        wd_quad(x0, y0, x0, 6, fx, fb, fx, ft, s2, s1);
        for (int r = 0; r <= 14; r++) {                                   /* its courses run back toward the eye */
            float by = y0 + 4 + r * 9.5f, fy = wd_cy + (by - wd_cy) * kd;
            if (by < 6) wd_line(x0, by, fx, fy, 0.45f, s1);
            float mx = x0 + (fx - x0) * ((r & 1) ? 0.33f : 0.66f), my0 = by + (fy - by) * ((r & 1) ? 0.33f : 0.66f);
            if (by + 9.5f < 6) wd_line(mx, my0, mx, my0 + 9.5f * ((r & 1) ? 0.97f : 0.94f), 0.45f, s1);
        }
        for (int c = 0; c < 2; c++) {                                     /* and so do its spikes */
            float u0 = c * 0.5f, u1 = u0 + 0.5f, ax = x0 + (fx - x0) * u0, ay = y0 + (ft - y0) * u0, bx = x0 + (fx - x0) * u1, by = y0 + (ft - y0) * u1;
            wd_tri(ax, ay, bx, by, (ax + bx) * 0.5f, (ay + by) * 0.5f - 9 * (1 - 0.1f * (u0 + u1)), c == 0 ? (pink > 0 ? PAL_PAINT(PAINT_BUBBLEGUM, 0) : s1) : s1);
        }
    }
    wd_rect(x0, y0, 420, 134, s3, s1);
    for (int r = 0; r < 14; r++)
        for (int c = 0; c < 30; c++) {
            float bx = x0 + c * 16 + (r & 1) * 8, by = y0 + 4 + r * 9.5f;
            wd_rect(bx, by, 15, 8.5f, (c * 7 + r * 3) % 5 == 0 ? s2 : s4, s1);
        }
    for (int c = 0; c < 36; c++) {
        float bx = x0 + c * 12;
        wd_tri(bx, y0, bx + 12, y0, bx + 6, y0 - 9, c < pink ? PAL_PAINT(PAINT_BUBBLEGUM, 1) : s2);
        if (c < pink) wd_line(bx + 3 + (c & 1) * 5, y0, bx + 3 + (c & 1) * 5, y0 + 2.5f + (c % 3), 0.8f, PAL_PAINT(PAINT_BUBBLEGUM, 1));   /* old drips */
    }
    wd_line(150, y0 + 30, 158, y0 + 52, 1.0f, s1);                        /* the crooked crack */
    wd_line(158, y0 + 52, 151, y0 + 70, 1.0f, s1);
    wd_dither(x0 - 4, -8, 444, 14, s2, 8);                                /* the shadow at its foot */
}
/* the long ladder: rails 13 apart at the foot, 11 at the top (it leans away from us); rungs every 6.6.
 * rattle = the rungs' sideways jolt after a hit */
static void t1_s1_ladder(float rattle) {
    uint8_t rail = PAL_RAMP(RAMP_WOOD, 3), rung = PAL_RAMP(RAMP_WOOD, 4);
    float yb = 6, yt = T1_LTOP - 2.5f;
    wd_line(T1_LX - 6.5f, yb, T1_LX - 5.5f, yt, 1.4f, rail);
    wd_line(T1_LX + 6.5f, yb, T1_LX + 5.5f, yt, 1.4f, rail);
    for (int r = 0; r < 22; r++) {
        float y = T1_LTOP + 0.5f + r * 6.6f, u = (y - yt) / (yb - yt), w = 5.5f + u, j = rattle * (r & 1 ? -1.0f : 1.0f) * (0.4f + 0.6f * u);
        if (y > 2) break;
        wd_line(T1_LX - w + j, y, T1_LX + w + j, y, 1.0f, rung);
    }
}
/* the pink paint pail at the ladder's foot; its handle jumps on a hit */
static void t1_pail(float x, float jump) {
    wd_rect(x - 4.5f, -4, 9, 10, PAL_PAINT(PAINT_BUBBLEGUM, 1), INK);
    wd_rect(x - 5, -5, 10, 1.6f, PAL_GRAY_L, INK);
    wd_line(x + 2.4f, -3.4f, x + 2.4f, 1.8f, 1.1f, PAL_PAINT(PAINT_BUBBLEGUM, 0));
    wd_blob_ol(x + 2.4f, 2.0f, 0.8f, 0.9f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 0), PAL_PAINT(PAINT_BUBBLEGUM, 0), 0);
    wd_line(x - 4.5f, -5, x - 1.5f, -9.5f - jump, 0.5f, PAL_GRAY_D);
    wd_line(x - 1.5f, -9.5f - jump, x + 1.5f, -9.5f - jump, 0.5f, PAL_GRAY_D);
    wd_line(x + 1.5f, -9.5f - jump, x + 4.5f, -5, 0.5f, PAL_GRAY_D);
}
/* a bird in silhouette. perched: wings folded on a spike tip at (x, y), crouch 0..1; flying: (x, y) is the body,
 * flap -1..1 the wings. dir = the way it faces */
static void t1_bird(float x, float y, float s, int perched, float dir, float flap, float crouch) {
    uint8_t c = INK;
    if (perched) {
        float by = y - (1.9f - 0.6f * crouch) * s;
        wd_blob_ol(x, by, 2.3f * s, (1.5f - 0.3f * crouch) * s, -0.2f * dir, c, c, 0);
        wd_blob_ol(x + 1.7f * dir * s, by - (1.3f - 0.5f * crouch) * s, 1.0f * s, 0.95f * s, 0, c, c, 0);
        wd_tri(x + 2.5f * dir * s, by - 1.6f * s, x + 2.5f * dir * s, by - 0.9f * s, x + 3.7f * dir * s, by - 1.2f * s, c);
        wd_tri(x - 1.4f * dir * s, by - 0.2f * s, x - 1.4f * dir * s, by + 0.9f * s, x - 4.0f * dir * s, by + 0.6f * s, c);
        return;
    }
    wd_blob_ol(x, y, 2.1f * s, 0.95f * s, 0.15f * dir, c, c, 0);
    wd_blob_ol(x + 2.0f * dir * s, y - 0.5f * s, 0.85f * s, 0.8f * s, 0, c, c, 0);
    float wy = -3.0f * s * flap;
    wd_tri(x - 1.0f * s, y - 0.4f * s, x + 1.0f * s, y - 0.4f * s, x - 0.4f * dir * s, y + wy - 0.6f * s - 0.6f * s, c);
    wd_tri(x - 1.0f * s, y - 0.4f * s, x + 0.6f * s, y - 0.4f * s, x - 3.6f * dir * s, y + wy * 0.8f - 0.3f * s, c);
    wd_tri(x - 0.6f * s, y - 0.4f * s, x + 1.0f * s, y - 0.4f * s, x + 3.0f * dir * s, y + wy * 0.8f - 0.3f * s, c);
}
/* five birds on the spike tips. The 4th hit (60) startles them: bird 0 crouches on 61-62 and goes on 63, the others go
 * on 64, 65, 67 and 68. Wings beat on a 4-frame period for ten frames, then they glide, up and to the left, over the town */
static void t1_birds(float t) {
    static const float TIPX[5] = { 178, 190, 166, 226, 214 }, LEAVE[5] = { 63, 64, 65, 67, 68 };
    for (int i = 0; i < 5; i++) {
        float x0 = TIPX[i], y0 = -137, a = t - LEAVE[i];
        if (a < 0) {
            float dir = (tk_hash((uint32_t)(i * 7 + (int)floorf((t + 13 * i) / (14 + 3 * i)))) & 1) ? 1.0f : -1.0f;
            float cr = i == 0 ? k_pulse(t, 60.5f, 3) : k_pulse(t, LEAVE[i] - 1.5f, 1.6f);
            if (t >= 60.5f) dir = -1;                                     /* the hit: every head turns away from it */
            t1_bird(x0, y0, 1.5f, 1, dir, 0, cr);
            continue;
        }
        float x = x0 - (5.0f * a + 0.45f * a * a), y = y0 - 2.5f - (4.2f * a + 0.32f * a * a);
        float flap = a < 10 ? sinf(a * 2 * PI / 4 + i) : 0.25f + 0.1f * sinf(a * 0.5f);
        t1_bird(x, y, 1.5f, 0, -1, flap, 0);
    }
}
/* dust shaken out of the joints on each hit (4, 8, 10 and 3 clumps: no two hits alike), and on 40 two pebbles that hit
 * a rung, bounce once and fall on */
static void t1_dust(float t) {
    static const int N[4] = { 4, 8, 10, 3 };
    for (int h = 0; h < 4; h++) {
        float hit = h * 20, a = t - hit, hcy, hz;
        if (a < 0 || a > 17) continue;
        t1_s1_cam(hit, &hcy, &hz);
        float top = hcy - 80 / hz, xl = fmaxf(118, 137 - 118 / hz), xr = 137 + 118 / hz;
        for (int i = 0; i < N[h]; i++) {
            uint32_t k = (uint32_t)(h * 40 + i) * 3u;
            float life = 12 + 4 * hashf(k + 1);
            if (a > life) continue;
            float y0 = fmaxf(top, -124) + 2, x = xl + hashf(k + 2) * (xr - xl), y = y0 + hashf(k + 3) * 50 / hz;   /* only out of the Wall's face */
            y = -124 + 9.5f * floorf((y + 124) / 9.5f) - 0.6f;                       /* out of a mortar joint */
            float r = 1.3f + 0.7f * hashf(k + 4), fall = 0.18f * a * a, fade = a > life - 3 ? (life - a) / 3 : 1;
            wd_blob_ol(x + 0.3f * a * (hashf(k + 5) - 0.5f), y + fall, r * fade, r * 0.85f * fade, 0, PAL_RAMP(RAMP_STONE, 6), PAL_RAMP(RAMP_STONE, 4), WB_OUT);
        }
    }
    for (int j = 0; j < 2; j++) {                                                     /* 40: two pebbles hit the ladder */
        float a = t - 40 - j * 2, x0 = T1_LX - 3 + 5 * j, y0 = -118 + 7 * j;
        if (a < 0 || a > 26) continue;
        float ry = T1_LTOP + 0.5f + 6.6f * ceilf((y0 + 9 - T1_LTOP - 0.5f) / 6.6f), ah = 2 * sqrtf(fmaxf(ry - y0, 0) / 0.5f), x = x0, y;
        if (a < ah) y = y0 + 0.25f * a * a;
        else { float b = a - ah; y = ry - 1.6f * b + 0.4f * b * b; x = x0 + (j ? 0.7f : -0.7f) * b; }
        wd_blob_ol(x, y - 0.9f, 1.1f, 0.9f, a * 0.7f, PAL_RAMP(RAMP_STONE, 5), PAL_RAMP(RAMP_STONE, 2), WB_OUT);
    }
}
/* the Mayor at the top, s 0.6, facing right, eyes shut, nose up: he is not looking at anything. He sings the choir's
 * "Hee"s; the 4th hit shakes his ladder (a flinch, and he sings on); 72-79 the wind-up of S2's first stroke */
static void t1_m_top(float t, Mayor *m, void *ctx) {
    (void)ctx;
    float tt = t < 0 ? 0 : t, w = k_ease(tt, 72, 78);
    mayor_default(m, T1_LX, T1_LTOP, 0.6f, t);
    m->flutter = 0; m->fan = 0.3f; m->expr = MX_HAPPY; m->brow_up = 0.3f; m->head_tilt = -0.1f;
    m->tails = 0.2f + 0.12f * sinf(t * 0.5f) + 0.06f * sinf(t * 1.3f + 1);
    m->mouth = t1_lip_beak((int)tt);
    m->head_dy = 0.8f * k_pulse(tt, 40, 7) + 0.8f * k_pulse(tt, 60, 7);              /* a nod on each "Hee" */
    m->squash = (1 - 0.06f * k_pulse(tt, 60, 5)) * (1 + 0.03f * w);
    float brace=k_pulse(tt,60,7),anticipate=k_ease(tt,66,73);
    m->lean=-.045f*brace-.07f*w;m->armL=.30f+.44f*brace-.08f*w;
    m->body_dy=.9f*brace+.35f*anticipate*(1-w);
    m->head_tilt=-.1f+.05f*brace;m->legL=-.5f;m->legR=.5f;
}
static void s_wall(float t, float len) {
    (void)len;
    float cy, z; t1_s1_cam(t, &cy, &z);
    sky_dawn();
    wd_cam(137, cy, z);
    /* a crane: the horizon stays at eye level (screen y 80) and the sun with it; the sun rises on its own, slowly, so
     * the Wall's top drops past it and it comes up out of the other side's smog */
    t1_sun_scr(T1_SUNSX, T1_SUNSY + 0.5f * (79 - t), T1_SUNR);
    for (int i = 0; i < 2; i++) cloud(fmodf(30 + i * 150 + t * (0.45f + 0.2f * i), 320) - 40, 14 + i * 26, 0.9f, PAL_PAINT(PAINT_PEACH, 2));   /* far: they hardly move as we climb; S2 has the same two */
    float wtop = wd_sy(-128), wend = wd_sx(112);
    t1_lands(80, 120, wend, wd_sx(T1_BX), wtop, (6 - cy) / (T1_BX - 137), z);
    if (wtop > 80.5f) t1_murk(t, 80, 120, wd_sx(T1_BX), wtop);
    t1_plume(t, 196, 80 + 0.3f * (wtop - 80), 3.0f, 9); t1_plume(t + 11, 224, 80 + 0.55f * (wtop - 80), 2.2f, 4);   /* the other side's smoke, two columns */
    hills(-420, 9, PAL_RAMP(RAMP_GRASS, 6), 60); hills(-380, 8, PAL_RAMP(RAMP_GRASS, 5), 44);
    ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    t1_wall(2, 0);
    town_row(-300, 9, 1.0f);
    float rattle = 0, jump = 0;
    for (int h = 0; h <= 60; h += 20) {
        float d = t - h;
        if (d >= 1 && d < 5) rattle += 0.6f * ((int)d & 1 ? 1.0f : -1.0f) * powf(0.5f, d - 1);
        if (d >= 1 && d < 2) jump = 1;
    }
    t1_s1_ladder(rattle);
    t1_pail(146, jump);
    Mayor m; mayor_solve(t1_m_top, NULL, t, &m);
    float hx, hy, w = k_ease(t, 72, 78);
    mayor_hand_at(&m, 1, &hx, &hy);
    if (w > 0) {                                                                      /* the roller goes up over his hat */
        float tx = m.x + 12 * m.s, ty = m.y - 64 * m.s;
        mayor_near_hand(&m, lerp(hx, tx, w), lerp(hy, ty, w), NULL, NULL);
    }
    mayor_draw(&m);
    hx = mayor_hand_x[1]; hy = mayor_hand_y[1];
    float sx = m.x + 6.5f * m.s, sy = m.y - 23.5f * m.s, dx = hx - sx, dy = hy - sy, dl = sqrtf(dx * dx + dy * dy) + 1e-3f;
    t1_roller(hx, hy, hx + dx / dl * 13.2f, hy + dy / dl * 13.2f, m.s);
    t1_birds(t);
    t1_dust(t);
    tk_post_darken(t < 60 ? 12 : 13);                                                /* the light comes up on the 4th "Hee" */
    if (t < 3) tk_post_flash(PAL_WHITE, (int)(9 - t * 3));                           /* the egg's crack, from the cold open */
    if (t >= 20 && t < 56) {                                                          /* the credit: in ON the 2nd "Hee", out at 56; two dithered frames each way */
        static uint8_t keep[TH][TW];
        int half = t < 22 || t >= 54;
        if (half) memcpy(keep, tk_fb, sizeof keep);
        tk_text(8, 146, "a Dippinn Productions cartoon", PAL_WHITE, 1);
        if (half) for (int y = 140; y < 158; y++) for (int x = 0; x < TW; x++) if ((x + y) & 1) tk_fb[y][x] = keep[y][x];
    }
}

/* ---------------------------------------------------------------- S2 80-159: the Mayor and the sun (HERO)
 * "hee hee hee hee - HA! HA!" On top of his ladder at the Wall's top, against the rising sun, he paints the spikes pink
 * without looking: one face of a spike a "hee", ON 80, 90, 100 and 110, each further out than the last (the arm stretches,
 * the fourth is an over-reach). He peeks once, on the third. HA! ON 120: the fan opens. HA! ON 140: a V, the hat jumps, the
 * ladder sways under him, "uh-oh", the grin is back, and he presents his town with the far wing, frozen ON 157, while the
 * camera tilts down-left into the drop. World: the Wall of S1 seen 1/0.6 closer, so the cut is a straight cut-in:
 * the Wall's end at x -41, its top at y -46, spikes 20 wide and 15 tall (tips at -31, -11, 9, 29 ...); his feet at (-9, -62) */
#define T1_MX (-9.0f)
#define T1_MY (-62.0f)
#define T1_WE (-41.0f)
#define T1_WT (-46.0f)
static const float T1_CX[4] = { 4.5f, 13.5f, 24.5f, 33.5f };      /* the four contacts: the left and right faces of spikes A (tip 9) and B (tip 29) */
#define T1_CYC (-53.5f)
static float t1_s2_sway(float t) { return k_spring(t, 60, 2.0f, 0.8f, 0.18f); }    /* the ladder's top after the jolt of HA! 2 */
/* the roller's head during the strokes: contact ON the beat (pressed in for one frame), a short roll down the face, then it
 * lifts on the 4 frames before the next beat and comes down ON it */
static void t1_s2_stroke(float t, float *rx, float *ry) {
    int k = (int)floorf(t / 10); k = k < 0 ? 0 : k > 3 ? 3 : k;
    float b = 10.0f * k, d = t - b, side = (k & 1) ? 1.0f : -1.0f;
    float roll = k_out(d, 0, 4), x = T1_CX[k] + side * 1.65f * roll, y = T1_CYC + 2.5f * roll;
    y += 6 * (k_snap(d, -2, 2, 0.1f) - 1);                                        /* the press of the contact frame, settling */
    if (k < 3) {
        float nb = b + 10, u = k_ease(t, nb - 6, nb - 1);
        x = lerp(x, T1_CX[k + 1], u); y = lerp(y, T1_CYC, u);
        y -= 6 * (k_ease(t, nb - 6, nb - 2) - k_snap(t, nb - 2, 2, 0.1f));
    }
    *rx = x; *ry = y;
}
/* how far each face is painted (0..1, the pink runs down from the tip as the roller rolls) */
static float t1_s2_paint(float t, int face) { return t < face * 10 ? 0 : k_out(t, face * 10.0f, face * 10.0f + 3); }
/* the near hand and the pole's angle (screen radians, 0 = right, + = down) after the strokes */
static void t1_s2_pole(float t, float *hx, float *hy, float *ang) {
    float rx, ry; t1_s2_stroke(fminf(t, 34), &rx, &ry);
    float px = -3 - rx, py = -80 - ry, pl = sqrtf(px * px + py * py);              /* the pole points from the head to his chest */
    float x = rx + px / pl * 22, y = ry + py / pl * 22, a = atan2f(ry - y, rx - x);
    if (t > 33) {                                                                  /* 113-116: the roller drops low on his near side, clear of the ladder */
        float u = k_ease(t, 33, 37);
        x = lerp(x, 3, u); y = lerp(y, -71, u); a = lerp(a, 1.25f, u);
    }
    if (t > 37) {                                                                  /* ON 120: up and out, an uppercut clear of his face */
        float u = k_snap(t, 37, 3, 0.1f);
        x = lerp(3, 8.7f, u); y = lerp(-71, -93.9f, u); a = lerp(1.25f, -0.64f, u);
        y -= 1.5f * k_drift(t, 41, 14);
    }
    if (t > 55) {                                                                  /* 136-139: down, to go up */
        float u = k_ease(t, 55, 58);
        y += 4 * u; a += 0.12f * u;
    }
    if (t > 57) {                                                                  /* ON 140: the V, higher */
        float u = k_snap(t, 57, 3, 0.1f);
        x = lerp(8.7f, 4.5f, u); y = lerp(-91.4f + 4, -97.6f, u); a = lerp(-0.52f, -1.05f, u);
    }
    if (t > 65) { float u = k_ease(t, 65, 68) - k_ease(t, 70, 72); y += 2.5f * u; a += 0.18f * u; }   /* uh-oh: it droops */
    if (t > 70) { float u = k_ease(t, 70, 73); x += 2.5f * u; y -= 1.5f * u; a += 0.25f * u; }         /* 151-153: up and out, the torch of the show */
    *hx = x; *hy = y; *ang = a;
}
/* the far wing: hanging, out for balance on the over-reach, then up-left ON 122 and 142, and the present down-left ON 157.
 * Returns 0 while it just hangs (no target) */
static int t1_s2_far(float t, float *fx, float *fy) {
    if (t < 39) return 0;
    float x = -23, y = -100, u;
    if (t < 42) { u = k_snap(t, 39, 3, 0.1f); x = lerp(-17, -23, u); y = lerp(-74, -100, u); }
    x -= 0.0f; y -= 1.0f * k_drift(t, 42, 14);
    if (t > 55) { u = k_ease(t, 55, 58); y += 3 * u; }
    if (t > 59) { u = k_snap(t, 59, 3, 0.1f); x = lerp(-23, -27, u); y = lerp(-98, -108, u); }
    if (t > 65) { u = k_ease(t, 65, 68) - k_ease(t, 70, 72); y += 3 * u; x += 1 * u; }
    if (t > 73) { u = k_snap(t, 74, 3, 0.15f); x = lerp(x, -32, u); y = lerp(y, -75, u); }
    *fx = x; *fy = y;
    return 1;
}
static void t1_m_sun(float t, Mayor *m, void *ctx) {
    (void)ctx;
    int f = (int)floorf(G0 + t);
    mayor_default(m, T1_MX + t1_s2_sway(t), T1_MY, 1.0f, G0 + t);
    m->flutter = 0;
    m->tails = 0.2f + 0.12f * sinf((G0 + t) * 0.5f) + 0.06f * sinf((G0 + t) * 1.3f + 1) + 0.35f * (k_pulse(t, 40, 12) + k_pulse(t, 60, 12));
    m->fan = 0.3f; m->brow_up = 0.4f; m->expr = MX_HAPPY; m->head_tilt = -0.1f;
    m->legL=-.65f;m->legR=.65f;m->front=.14f*k_ease(t,37,42);
    if (t < 0) { m->lean = -0.07f; m->squash = 1.03f; m->mouth = 0; return; }                /* S1's last pose: the wind-up */
    float o = lip_open(LIPO_CHOIR, f);
    if (t < 34) {                                                                            /* the four strokes */
        static const float LEAN[4] = { 0.03f, 0.05f, 0.08f, 0.13f };
        int k = (int)(t / 10); float d = t - 10 * k, hit = d < 2 ? 1 : d < 5 ? 1 - k_ease(d, 2, 5) : 0;
        float ln = LEAN[k];
        if (k < 3) ln = lerp(ln, LEAN[k + 1], k_ease(d, 4, 10));
        float prepare=k_ease(d,6,9),recover=1-k_ease(d,2,7);
        m->lean=ln+.024f*prepare;m->body_dy=.7f*recover+.5f*prepare;m->squash=1-.05f*hit;
        m->armL=.28f+.42f*recover+.28f*prepare;m->head_dy=.4f*recover;
        m->mouth = t1_lip_beak(f);
        if (k == 2 && d >= 1 && d < 5) { m->expr = MX_GUILTY; m->look_x = 0.6f; m->look_y = 0.6f; m->head_tilt = 0.02f; }   /* one peek */
        if (k == 3) {                                                                        /* the over-reach */
            float over = k_ease(t, 26, 30) * (1 - k_ease(t, 31, 34));
            m->expr = MX_GRIN; m->mouth = 0.4f;
            m->armL = 0.45f + 0.9f * over; m->footL = 1.6f * over; m->body_dy -= 0.6f * over;
        } else if (t > 26) {
            float over = k_ease(t, 26, 30);
            m->armL = 0.45f + 0.9f * over; m->footL = 1.6f * over;
        }
        return;
    }
    if (t < 40) {                                                                            /* 114-119: the breath for HA! */
        float u = k_ease(t, 33, 37);
        m->lean = lerp(0.13f, -0.05f, u); m->armL = lerp(1.35f, 0.3f, k_ease(t, 32, 36));
        m->squash = 1 - 0.07f * k_pulse(t, 32, 7);
        m->mouth = t1_lip_beak(f);
        if (t >= 36) { m->expr = MX_NEUTRAL; m->look_x = -0.5f; m->look_y = 0.1f; m->brow_up = 0.8f; m->head_tilt = 0; }   /* eyes to the camera on 116 */
        if (t >= 37) m->mouth = 0;
        m->fan = 0.3f + 0.7f * k_snap(t, 37, 3, 0.15f);
        return;
    }
    /* HA! (120) and HA! (140) */
    float p2 = k_snap(t, 57, 3, 0.1f);
    m->expr = MX_GRIN; m->brow_up = 1; m->head_tilt = 0.04f;
    m->fan = 0.3f + 0.7f * k_snap(t, 37, 3, 0.15f);
    m->squash = 1.02f + 0.06f * expf(-(t - 40) * 0.55f);
    m->lean=-.04f-.025f*k_pulse(t,40,7);
    m->body_dy=.75f*k_pulse(t,43,7);m->head_dy=-.75f*k_pulse(t,40,8);
    m->mouth = 0.2f + 0.7f * o;
    if (t >= 44 && t < 56) mayor_act_bob(m, gbeat(t), 0.35f * k_ease(t, 44, 48));   /* the hold is not a freeze: a small bounce on the beat */
    if (t >= 55) {                                                                           /* 136-139: down, to go up */
        float u = k_ease(t, 55, 58) * (1 - p2);
        m->squash -= 0.1f * u; m->fan -= 0.3f * u; m->body_dy += 1.2f * u;
        if (t >= 58 && t < 60) m->mouth = 0;
    }
    if (t >= 60) {                                                                           /* HA! 2: the V */
        float d = t - 60;
        m->squash = 1.02f + 0.08f * expf(-d * 0.5f);
        m->head_dy = -2 * (1 - k_out(t, 60, 64));
        m->hat_stretch = 1.5f * expf(-d * 0.35f) * cosf(d * 1.1f);
        m->fan_kick = d < 8 ? 0.2f * powf(0.5f, floorf(d / 2)) * (((int)(d / 2)) & 1 ? -1.0f : 1.0f) : 0;
        m->lean = -0.06f; m->look_x = 0;
    }
    if (t >= 66 && t < 71) {                                                                 /* 146-150: uh-oh */
        m->expr = MX_WORRY; m->look_x = 0.3f; m->look_y = 0.9f; m->sweat = 1; m->mouth = 0.15f;
        m->squash *= 0.97f; m->head_dy += 0.8f; m->fan = 0.85f;
    }
    if (t >= 71) {                                                                           /* 151: the showman is back; 151-153 the wind-up */
        float u = k_ease(t, 70, 73), pr = k_snap(t, 74, 3, 0.15f);
        m->lean = lerp(-0.06f, -0.08f, u) + 0.18f * pr; m->front = 0.3f * u + 0.12f * pr;
        m->head_tilt = 0.04f - 0.14f * pr; m->look_x = -1;
        m->mouth = t >= 77 ? 0.95f : 0.2f + 0.7f * o;
    }
    if (t >= 77) mayor_act_freeze(m, 1);                                                     /* 157-159: stopped dead */
}
/* the Wall's top in S2: S1's bricks and spikes 1/0.6 bigger; spikes 0, 1 were painted before; A (2) and B (3) a face a stroke */
static void t1_s2_wall(float t) {
    const float k = 1.0f / 0.6f, top = T1_WT, x0 = T1_WE;
    uint8_t s1 = PAL_RAMP(RAMP_STONE, 1), s2 = PAL_RAMP(RAMP_STONE, 2), pk = PAL_PAINT(PAINT_BUBBLEGUM, 1), pkd = PAL_PAINT(PAINT_BUBBLEGUM, 0);
    wd_rect(x0, top, 800, 400, PAL_RAMP(RAMP_STONE, 3), s1);
    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 24; c++) {
            float bx = x0 + (c * 16 + (r & 1) * 8) * k, by = top + (4 + r * 9.5f) * k;
            wd_rect(bx, by, 15 * k, 8.5f * k, (c * 7 + r * 3) % 5 == 0 ? s2 : PAL_RAMP(RAMP_STONE, 4), s1);
        }
    for (int c = 0; c < 14; c++) {
        float bx = x0 + c * 20, tx = bx + 10, ty = top - 15;
        float pl = c < 2 ? 1 : c == 2 ? t1_s2_paint(t, 0) : c == 3 ? t1_s2_paint(t, 2) : 0;
        float pr = c < 2 ? 1 : c == 2 ? t1_s2_paint(t, 1) : c == 3 ? t1_s2_paint(t, 3) : 0;
        wd_tri(bx, top, tx, top, tx, ty, s2);                                       /* the lit face, toward the town */
        wd_tri(tx, top, bx + 20, top, tx, ty, s1);                                  /* the face toward the other side */
        if (pl > 0) wd_tri(tx, ty, tx - 10 * pl, ty + 15 * pl, tx, ty + 15 * pl, pk);
        if (pr > 0) wd_tri(tx, ty, tx, ty + 15 * pr, tx + 10 * pr, ty + 15 * pr, pkd);
        for (int fc = 0; fc < 2; fc++) {                                            /* a drip under each painted face */
            int face = c == 2 ? fc : c == 3 ? 2 + fc : -1;
            float len = c < 2 ? 4 + 2 * ((c + fc) & 1) : face >= 0 && t >= face * 10 + 1 ? 4 * k_out(t, face * 10.0f + 1, face * 10.0f + 7) : 0;
            if (len <= 0) continue;
            float dx = bx + 5 + fc * 10 + (fc ? -1.5f : 1.5f);
            wd_line(dx, top, dx, top + len, 1.3f, fc ? pkd : pk);
            wd_blob_ol(dx, top + len + 0.4f, 1.0f, 1.2f, 0, fc ? pkd : pk, fc ? pkd : pk, 0);
        }
    }
}
/* the ladder's top, in front of the Wall: its rails ride the sway */
static void t1_s2_ladder(float sw) {
    uint8_t rail = PAL_RAMP(RAMP_WOOD, 3), rung = PAL_RAMP(RAMP_WOOD, 4);
    float yt = T1_MY - 2.5f, yb = 60;
    wd_line(T1_MX - 10.5f, yb, T1_MX - 9.2f + sw, yt, 2.3f, rail);
    wd_line(T1_MX + 10.5f, yb, T1_MX + 9.2f + sw, yt, 2.3f, rail);
    for (int r = 0; r < 8; r++) {
        float y = T1_MY + 1.0f + r * 11, u = (y - yt) / (yb - yt), w = 9.2f + 1.3f * u, s = sw * (1 - u);
        wd_line(T1_MX - w + s, y, T1_MX + w + s, y, 1.7f, rung);
    }
}
#define T1_TILT 5.0f                                                       /* 152-159: the tilt down-left into the drop */
/* three wind lines high in the sky, blowing right; they pass behind the Mayor's hat, not into it */
static void t1_wind(float t) {
    for (int i = 0; i < 3; i++) {
        uint32_t h = tk_hash(11 + i * 17);
        int y = 3 + (int)(h % 9), len = 14 + (int)((h >> 8) % 30);
        float sp = 9 + (h >> 16) % 12, x = fmodf((h >> 4) % 300 + t * sp + 6000 * 300, 300 + len) - len;
        int x0 = (int)x, x1 = x0 + len;
        for (int px = x0 < 0 ? 0 : x0; px < x1 && px < TW; px++)
            if (px < 86 || px > 150) tk_fb[y][px] = PAL_WHITE;
    }
}
static void s_mayor_sun(float t, float len) {
    (void)len;
    float p1 = k_snap(t, 37, 3, 0.1f), p2 = k_snap(t, 57, 3, 0.1f), u = c01((t - 72) / 8.0f);
    u *= u;
    float z = 1.5f + 0.1f * p1 + 0.1f * p2, cx = -4 - 13 * u, cy = -74 - 2.5f * p1 - 7 * p2 + T1_TILT * u;   /* the lift keeps the hat in frame */
    sky_dawn();
    /* the horizon and the sun are at infinity: the punches' lift (a pedestal) leaves them alone; the zoom and the
     * tilt down-left at the end move them */
    wd_cam(cx, -74 + T1_TILT * u, z);
    t1_sun(10, -84 - 0.12f * t, 50);
    float hzn = wd_sy(-74), vx = wd_sx(-4);
    wd_cam(cx, cy, z);
    t1_wind(t);
    for (int i = 0; i < 2; i++) cloud(fmodf(30 + i * 150 + (G0 + t) * (0.45f + 0.2f * i), 320) - 40, 14 + i * 26, 0.9f, PAL_PAINT(PAINT_PEACH, 2));
    float hz = wd_sy(T1_WT);
    float bx2 = T1_WE + (T1_BX - 112) / 0.6f;                                     /* the junction, in S2's world */
    t1_lands(hzn, vx, wd_sx(T1_WE), wd_sx(bx2), hz, (T1_WT + 134 / 0.6f - cy) / (bx2 - cx), z);
    t1_murk(G0 + t, hzn, vx, wd_sx(bx2), hz);
    t1_plume(G0 + t, vx + 66, hzn + 0.3f * (hz - hzn), 3.6f, 9); t1_plume(G0 + t + 11, vx + 100, hzn + 0.55f * (hz - hzn), 2.8f, 4);
    for (int i = 0; i < 2 && t < 14; i++)                                           /* two of S1's birds, gliding off over the town */
        t1_bird(-46 + 9 * i - 3.4f * t, -116 - 5 * i - 0.9f * t, 0.9f, 0, -1, 0.25f + 0.2f * sinf(t * 0.9f + i), 0);
    t1_s2_wall(t);
    float sw = t1_s2_sway(t);
    t1_s2_ladder(sw);
    Mayor m; mayor_solve(t1_m_sun, NULL, t, &m);
    float hx, hy, ang, fx, fy;
    t1_s2_pole(t, &hx, &hy, &ang);
    mayor_near_hand(&m, hx + sw, hy, NULL, NULL);
    if (t1_s2_far(t, &fx, &fy)) {
        float ax, ay, u2 = c01((t - 39) / 3);
        m.aim[0] = 0; mayor_hand_at(&m, 0, &ax, &ay);
        if (t < 42) { fx = lerp(ax, fx, u2); fy = lerp(ay, fy, u2); }
        mayor_far_hand(&m, fx + sw, fy, NULL, NULL);
    }
    mayor_draw(&m);
    hx = mayor_hand_x[1]; hy = mayor_hand_y[1];
    float rx = hx + cosf(ang) * 22, ry = hy + sinf(ang) * 22;
    if (t < 34) t1_s2_stroke(t, &rx, &ry);                                          /* in a stroke the head is ON the spike */
    t1_roller(hx, hy, rx, ry, 1.0f);
    for (int c = 0; c < 5; c++) {                                                   /* pink drops spat off each contact, and off the whip-up */
        float b = c < 4 ? c * 10.0f : 40.0f, sx = c < 4 ? T1_CX[c] : 26, sy = c < 4 ? T1_CYC : -107;
        for (int i = 0; i < 3; i++) {
            float a = t - b - i * 0.7f;
            if (a < 0 || a > 22) continue;
            float vx = 1.4f + 0.55f * i + (c == 4 ? 0.8f : 0), vy = -1.3f + 0.35f * i;
            wd_blob_ol(sx + vx * a, sy + vy * a + 0.09f * a * a, 1.1f, 0.9f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0), WB_OUT);
        }
    }
    tk_post_darken(13);
}

/* ---------------------------------------------------------------- S3 160-239: "LAND!" (HERO)
 * The band slams in and the camera drops into HaHaland, landing ON 180 with the town, which hops and lands with it.
 * The intro's only wide: the town on the left, the Wall's end on the right (thick: its end face recedes), the crowd on
 * the plaza singing its own name on the choir's track. The tritone (190, 230): grit from the spikes, one head turns.
 * 226: a rocket from behind the blue stall; every head follows it up (not Mascotty's) into the logo. */
typedef struct { float x, y, s, seed, land, look; int who; } T1Folk;
enum { T1_CIT, T1_CLAP, T1_WALLSIDE, T1_PIP, T1_FUZZ, T1_NANA };
#define T1_RKX 50.0f
#define T1_RK0 66.0f
static void t1_folk(float t, Pose *p, void *ctx) {
    const T1Folk *c = ctx;
    float tt = t < 0 ? 0 : t, bt = gbeat(tt);
    int f = (int)floorf(G0 + tt), who = c->who;
    uint32_t h = tk_hash((uint32_t)(c->seed * 977.0f) + 5u);
    pose_rest(p, c->x, c->y);
    p->turn = c->x < 30 ? 0.12f : -0.12f;
    float d0 = 1 + (float)(h % 3);                                                   /* the arms go up 1-3 frames after the downbeat */
    float arms = 0.97f * k_back(tt, d0, d0 + 5, 1.15f) * (1 - k_ease(tt, 50 + d0, 57 + d0));   /* straight up: at this size only a clear shape reads */
    if (who == T1_NANA) arms *= 0.8f;
    act_cheer(p, arms);
    /* the hop: dip on 171-173, up, land ON 180 (Pip on 178, Fuzz 181 heavy, Nana 183 heaviest) */
    float land = 20 + c->land;
    if (who == T1_FUZZ) { act_hop(p, t, land - 6, 6, 3.5f); act_land_heavy(p, t, land, 0.4f); }
    else if (who == T1_NANA) { act_hop(p, t, land - 6, 6, 2.5f); act_land_heavy(p, t, land, 0.5f); }
    else act_hop(p, t, land - 6, 6, who == T1_PIP ? 4.5f : 4 + 2 * hashf(h));
    /* a bounce of their own, before the hop and after the landing */
    float env = 1 - k_ease(tt, 8, 11) + k_ease(tt, land + 4, land + 10);
    if (who == T1_PIP) act_bob(p, 2 * bt, 0.5f * env);
    else if (who == T1_NANA) { float ph = bt * 0.5f; p->lean += 0.04f * env * sinf(ph * PI); p->sq *= 1 + 0.02f * env * cosf(ph * 2 * PI); }
    else if (who == T1_FUZZ) { float ph = bt - floorf(bt), dip = expf(-ph * 5); p->sq *= 1 - 0.07f * env * dip; p->head_dy += 1.0f * env * dip; }
    else if (h & 16) { act_bob(p, bt + 0.1f * hashf(h + 3), (0.5f + 0.8f * hashf(h + 4)) * env); }
    else { float ph = bt * 0.5f; act_bob(p, ph, (0.4f + 0.5f * hashf(h + 4)) * env); p->lean += 0.05f * env * sinf(ph * PI * 2); }
    /* 184-209, the held "LAAAND!": arms up and swaying over their heads. The sway ripples from the town toward the
     * Wall (the further right, the later), each at their own speed: Pip on every beat, Nana every four, the rest on
     * two or four, Fuzz the widest */
    float rip = (c->x + 100) / 196.0f;                                               /* 0 at the left of the crowd, 1 by the Wall */
    float sw_on = k_ease(tt, 23 + 5 * rip, 30 + 5 * rip) * (1 - k_ease(tt, 49 + d0, 55 + d0));
    if (sw_on > 0) {
        float per = who == T1_PIP ? 10 : who == T1_NANA ? 40 : (h & 16) ? 20 : 40, amp = who == T1_PIP ? 0.07f : who == T1_NANA ? 0.05f : who == T1_FUZZ ? 0.14f : 0.11f;
        float s = sinf(2 * PI * (tt - 23 - 6 * rip) / per) * sw_on;
        p->lean += amp * s; p->armL += 0.4f * s; p->armR -= 0.4f * s; p->head_tilt += 0.06f * s;
    }
    /* 200, the riff: a ripple of hops, the left of the crowd landing ON the beat and the rest up to 5 frames later
     * toward the Wall. Pip highest; Fuzz lands heavy; Nana only rises on her toes */
    float rt = 35 + 5 * rip;
    if (who == T1_NANA) { p->lift += 1.2f * k_pulse(tt, rt + 1, 9); p->sq *= 1 + 0.04f * k_pulse(tt, rt + 1, 9); }
    else if (who == T1_FUZZ) { act_hop(p, t, rt, 5, 2.2f); act_land_heavy(p, t, rt + 5, 0.22f); }
    else act_hop(p, t, rt, 5, who == T1_PIP ? 5.5f : 3.2f + 1.6f * hashf(h + 9));
    /* claps on the snare: 170, 190, 210, 230 */
    if (who == T1_CLAP) {
        for (int s = 10; s <= 70; s += 20) {
            float cl = k_ease(tt, s - 3, s) * (1 - k_ease(tt, s + 2, s + 5));
            if (cl <= 0) continue;
            p->armL = lerp(p->armL, 1.3f, cl); p->armR = lerp(p->armR, 1.3f, cl);
            p->elbL = lerp(p->elbL, 1.2f, cl); p->elbR = lerp(p->elbR, 1.2f, cl);
        }
    }
    /* the face: "LAND!" on the choir's track to 209, then shut and smiling */
    p->eyes = (who == T1_PIP || (h & 4)) ? EY_DOT : EY_HAPPY;
    if (tt < 50) { t1_lip_choir(p, f); p->head_tilt -= 0.08f * k_ease(tt, 0, 4); }
    else {
        p->mshape = MO_SMILE; p->smile = who == T1_FUZZ ? 1.0f : who == T1_PIP ? 0.6f : 0.8f; p->mouth = 0;
    }
    if (who == T1_PIP) { p->brow = -0.2f; }
    /* the tritone, 190: the one nearest the Wall hears it; turns 192-193, holds, turns back */
    if (who == T1_WALLSIDE) {
        float tu = k_ease(tt, 32, 34) * (1 - k_ease(tt, 38, 40));
        p->turn = lerp(p->turn, 0.85f, tu); p->look_x = lerp(p->look_x, 1, tu);
        if (tu > 0.5f) { p->eyes = EY_DOT; p->mshape = MO_O; p->mouth = 0.2f; }
    }
    /* the rocket: heads go up 2-8 frames after it shows */
    float up = k_ease(tt, T1_RK0 + c->look, T1_RK0 + c->look + 3);
    if (up > 0) {
        p->look_y = lerp(p->look_y, -1, up); p->look_x = lerp(p->look_x, (T1_RKX - c->x) / 120.0f, up);
        p->head_tilt += 0.08f * up * (c->x < T1_RKX ? 1 : -1); p->head_dy -= 1.4f * up; p->sq *= 1 + 0.04f * up;
        if (up > 0.3f) { p->eyes = EY_DOT; p->mshape = MO_O; p->mouth = who == T1_PIP ? 0.15f : 0.25f; p->smile = 0; }
        if (c->seed == 41) { float pt = k_snap(tt, T1_RK0 + c->look + 1, 3, 0.15f); p->armR = lerp(p->armR, 2.7f, pt); p->elbR = lerp(p->elbR, -0.2f, pt); if (pt > 0.5f) p->pawR = PW_POINT; }
    }
    act_idle(p, G0 + t, c->seed, 0.6f);
}
/* the Giggling Fountain, with its water: two arcs off the ball and four drops on a 12-frame loop */
static void t1_fountain(float t) {
    wd_blob_ol(-34, 6, 26, 6, 0, PAL_RAMP(RAMP_STONE, 6), INK, WB_OUT | WB_SHADE);
    wd_blob_ol(-34, 3, 22, 4, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_SKY, 1), WB_OUT);
    wd_rect(-36, -16, 4, 18, PAL_RAMP(RAMP_STONE, 6), INK);
    for (int sd = -1; sd <= 1; sd += 2) {
        float px = -34, py = -20, lx = px, ly = py;
        for (int k = 1; k <= 3; k++) {
            float u = k / 3.0f, x = px + sd * (2 + 15 * u), y = py - 18 * u + 40 * u * u;
            wd_line(lx, ly, x, y, 1.3f, PAL_PAINT(PAINT_SKY, 2));
            lx = x; ly = y;
        }
        for (int j = 0; j < 2; j++) {
            float u = fmodf(t + j * 6 + (sd > 0 ? 3 : 0), 12) / 12.0f;
            wd_blob_ol(px + sd * (2 + 15 * u), py - 18 * u + 40 * u * u - 1.5f, 1.1f, 1.2f, 0, PAL_WHITE, PAL_PAINT(PAINT_SKY, 2), WB_OUT);
        }
    }
    wd_blob_ol(-34, -18, 5, 4, 0, PAL_RAMP(RAMP_STONE, 7), INK, WB_OUT);
}
/* the cast of S3: back row (y 14) then front row (y 22, Mascotty in it); x, y, s, seed, landing (+frames after 180), look-up delay, who */
static const T1Folk T1_BACK[6] = {
    { -96, 14, 0.75f, 11, 0, 6, T1_CIT }, { -70, 14, 0.75f, 23, 1, 5, T1_CLAP }, { 4, 14, 0.75f, 37, -1, 3, T1_CIT },
    { 30, 14, 0.75f, 41, 0, 2, T1_CIT }, { 62, 14, 0.75f, 53, 2, 3, T1_CLAP }, { 94, 14, 0.75f, 67, 1, 5, T1_WALLSIDE } };
static const T1Folk T1_FRONT[5] = {
    { -84, 22, 0.5f, 3, -2, 2, T1_PIP }, { -62, 22, 0.85f, 7, 1, 6, T1_FUZZ }, { -36, 22, 0.85f, 13, 3, 8, T1_NANA },
    { -8, 22, 0.85f, 29, 0, 4, T1_CIT }, { 20, 22, 0.85f, 31, -1, 3, T1_CIT } };
static Skin t1_folk_skin(const T1Folk *c) {
    Skin s;
    switch (c->who) {
    case T1_PIP: s = sk_pip(); s.s = c->s; return s;
    case T1_FUZZ: s = sk_fuzz(); s.s = c->s; return s;
    case T1_NANA: s = sk_nana(); s.s = c->s; return s;
    default: s = sk_citizen((uint32_t)c->seed + 300u); s.s *= c->s; return s;
    }
}
static void t1_landing_dust(float t, const T1Folk *c) {
    float a = t - (20 + c->land);
    if (a < 0 || a >= 6) return;
    for (int i = -1; i <= 1; i++) {
        float r = (1.2f + 0.35f * a) * (c->who == T1_FUZZ || c->who == T1_NANA ? 1.3f : 1.0f);
        wd_blob_ol(c->x + i * (4.5f + 0.9f * a) * c->s, c->y - 0.6f - 0.25f * a - (i == 0 ? 0.6f : 0), r, r * 0.7f, 0, PAL_RAMP(RAMP_PEACH, 5), PAL_RAMP(RAMP_PEACH, 5), 0);
    }
}
/* S3: the Wall's long arm seen from the town, through the gap past the Wall's end: it leaves the Wall at x T1_BX and
 * runs away to the horizon (world (20, -50), behind the far hills), its town face to us, so the Wall reads as a wall
 * that goes on and on, not a tower. Drawn before the Wall's end and the town, which stand in front of it */
static void t1_s3_arm(void) {
    float jx = wd_sx(T1_BX), jt = wd_sy(-128), jb = wd_sy(6), vx = wd_sx(20), vy = wd_sy(-50), xe = wd_sx(112);
    uint8_t s4 = PAL_RAMP(RAMP_STONE, 4), s5 = PAL_RAMP(RAMP_STONE, 5), s6 = PAL_RAMP(RAMP_STONE, 6), haze = PAL_PAINT(PAINT_LAVENDER, 2);
    for (int x = (int)ceilf(vx); x < (int)xe + 2 && x < TW; x++) {
        if (x < 0) continue;
        float u = (x - vx) / (jx - vx), yt = vy + (jt - vy) * u, yb = vy + (jb - vy) * u, sc = wd_z * u;
        for (int y = (int)ceilf(yt); y < (int)yb && y < TH; y++) {
            if (y < 0) continue;
            float hgt = (y - yt) / sc - 4;
            uint8_t c = y < yt + 1 + u ? s6 : s5;                                   /* the sunlit edge of its top */
            if (hgt > 0 && sc > 0.3f && fmodf(hgt, 9.5f) < 0.9f / sc) c = s4;       /* its courses run to the horizon */
            if (u < 0.3f && T1_B4[y & 3][x & 3] < (int)((0.3f - u) * 50)) c = haze; /* far away, it fades into the haze */
            tk_fb[y][x] = c;
        }
    }
    for (int k = 0; k < 40; k++) {                                                 /* its spikes, closer and closer */
        float uk = 1.0f / (1.0f + k * 0.16f), px = vx + (jx - vx) * uk, py = vy + (jt - vy) * uk, h = 9 * wd_z * uk, w = 6 * wd_z * uk;
        if (h < 0.8f) break;
        if (px - w > xe) continue;
        tk_tri((int)lroundf(px - w), (int)lroundf(py), (int)lroundf(px + w), (int)lroundf(py), (int)lroundf(px - 0.2f * w), (int)lroundf(py - h), s4);
    }
}
static void s_land(float t, float len) {
    (void)len;
    float dr = k_out(t, 0, 20), dip = t < 20 ? 0 : t < 21 ? 2 : 2 * (1 - k_out(t, 21, 25));
    float up = t < 67 ? 0 : (t - 67) * (t - 67) / 144.0f;                          /* 227-239: the camera follows the rocket up, faster */
    float cx = lerp(24, 20, dr), cy = lerp(-112, -50, dr) + dip - 9 * up;
    sky_day(); clouds(G0 + t, 0.35f);
    wd_cam(cx, cy, 0.95f);
    hills(-420, 9, PAL_RAMP(RAMP_GRASS, 6), 60); hills(-380, 8, PAL_RAMP(RAMP_GRASS, 5), 44);
    t1_s3_arm();                                                                    /* the Wall's long arm, behind its end, to the horizon */
    ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    t1_wall(4, 0.85f);                                                              /* spikes A and B are pink now; the end face shows its thickness */
    for (int i = 0; i < 2; i++) {                                                   /* the tritone (190, 230): grit off the spikes */
        float a = t - (30 + 40 * i);
        if (a < 0 || a > 10) continue;
        for (int g = 0; g < 4; g++) {
            uint32_t k = (uint32_t)(i * 8 + g);
            wd_blob_ol(116 + 26 * hashf(k + 70), -128 + 2 + 0.45f * a * a * (0.8f + 0.4f * hashf(k + 80)), 0.9f, 0.9f, 0, PAL_RAMP(RAMP_STONE, 5), PAL_RAMP(RAMP_STONE, 3), 0);
        }
    }
    town_row(-300, 9, 1.0f);
    fair_stall(-190, 44, PAL_PAINT(PAINT_ROSE, 2), NULL, 0); fair_stall(-128, 40, PAL_PAINT(PAINT_MINT, 2), NULL, 0);
    float ra = t - T1_RK0;                                                          /* the rocket, from behind the blue stall's roof */
    if (ra >= 0 && ra < 14) {
        float y = -36 - (9 * ra + 0.6f * ra * ra), rb = fmaxf(ra - 3.5f, 0), yb = -36 - (9 * rb + 0.6f * rb * rb);
        wd_line(T1_RKX, yb, T1_RKX, y + 5, 2.2f, PAL_PAINT(PAINT_LEMON, 2));                 /* its streak */
        wd_line(T1_RKX, (yb + y) * 0.5f, T1_RKX, y + 5, 1.0f, PAL_WHITE);
        for (int j = 1; j <= 9; j++) {                                                 /* sparks it leaves, falling away */
            float aj = ra - j * 0.6f;
            if (aj < 0) continue;
            float yj = -36 - (9 * aj + 0.6f * aj * aj) + 0.2f * j * j, xj = T1_RKX + (j & 1 ? 1 : -1) * (0.6f + 0.5f * j) * (0.6f + 0.4f * hashf((uint32_t)j));
            wd_blob_ol(xj, yj, 1.3f - 0.09f * j, 1.3f - 0.09f * j, 0, j & 1 ? PAL_WHITE : PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_LEMON, 2), 0);
        }
        wd_rect(T1_RKX - 1.7f, y - 1, 3.4f, 7, PAL_PAINT(PAINT_LEMON, 2), INK);
        wd_rect(T1_RKX - 1.7f, y + 2, 3.4f, 1.6f, PAL_PAINT(PAINT_MAGENTA, 1), 0);
        wd_tri(T1_RKX - 2.0f, y - 1, T1_RKX + 2.0f, y - 1, T1_RKX, y - 5, PAL_WHITE);
    }
    if (ra >= 0 && ra < 8)                                                          /* the puff it leaves on the roof */
        for (int j = 0; j < 3; j++) wd_blob_ol(T1_RKX - 4 + 4 * j, -44 - 0.6f * ra - (j == 1 ? 2 : 0), 2.2f + 0.5f * ra, 1.8f + 0.4f * ra, 0, PAL_WHITE, PAL_WHITE, 0);
    fair_stall(46, 44, PAL_PAINT(PAINT_SKY, 2), NULL, 0);
    float lb = t >= 20 && t < 24 ? 1.0f - (t - 20) / 4 : 0;                       /* the lanterns bounce when the town lands */
    lanterns(-230, -70, -62 + lb, 7, 5, NULL, G0 + t); lanterns(-60, 100, -62 + lb, 7, 5, NULL, G0 + t);
    t1_fountain(G0 + t);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    for (int i = 0; i < 6; i++) { Skin s = t1_folk_skin(&T1_BACK[i]); rig_play(&s, t1_folk, (void *)&T1_BACK[i], t, NULL); t1_landing_dust(t, &T1_BACK[i]); }
    for (int i = 0; i < 5; i++) { Skin s = t1_folk_skin(&T1_FRONT[i]); rig_play(&s, t1_folk, (void *)&T1_FRONT[i], t, NULL); t1_landing_dust(t, &T1_FRONT[i]); }
    mascotty(52, 22, 0.8f);                                                         /* she never left the ground */
    rig_shadow = 0;
    if (t >= 40) tk_confetti(78, 38, (int)(t - 40), 5);                              /* the riff again: confetti ON 200 */
    if (t < 3) tk_post_flash(PAL_WHITE, 8 - (int)t * 3);
}

/* ---------------------------------------------------------------- S4 240-319: the logo (HERO)
 * Bar 7: the name, one syllable a snare, ON 240, 250, 260, 270; the four peek over the ledge and follow each syllable
 * with their eyes. Bar 8: TIME ON 280 and "!" ON 290; the four come up onto the ledge, each in character (Pip snaps up and
 * salutes; Sunny rises with her ears trailing, the pet on her head; Father Fuzz lands heavily and opens his arms; Nana
 * comes up slowest, paws to her cheeks). "in HELLVILE PARK" types from 291; its three dots land on the toms, and Nana
 * gives the other side one look before her smile comes back on 317. Nobody sings: every mouth is shut. */
#define T1_LEDGE 38.67f                                                              /* the ledge's top edge, world y (screen 138) */
static const float T1_SYL_T[6] = { 0, 10, 20, 30, 40, 50 }, T1_SYL_X[6] = { 42, 72, 96, 132, 186, 216 };
static const int T1_SYL_I0[6] = { 0, 4, 5, 8, 12, 16 }, T1_SYL_N[6] = { 4, 1, 3, 3, 4, 1 };
/* where the eyes of a character at screen x look, `lag` frames behind the syllables */
static void t1_follow(float t, float sx, float lag, float *lx, float *ly) {
    float x = T1_SYL_X[0];
    for (int i = 1; i < 6; i++) { float u = k_ease(t, T1_SYL_T[i] + lag - 1, T1_SYL_T[i] + lag + 1); x = lerp(x, T1_SYL_X[i], u); }
    *lx = c01((x - sx) / 70.0f + 1) * 2 - 1; *ly = -0.85f;
}
typedef struct { float x, s, peek, lag, seed; int who; } T1Card;
enum { T1_SUNNY, T1_PIP4, T1_FUZZ4, T1_NANA4 };
static void t1_card(float t, Pose *p, void *ctx) {
    const T1Card *c = ctx;
    float tt = t < 0 ? 0 : t, bt = gbeat(tt), rise, sink = 3 * k_ease(tt, 35, 38);
    switch (c->who) {
    case T1_PIP4: rise = k_snap(tt, 37, 3, 0.2f); break;
    case T1_SUNNY: rise = k_back(tt, 39, 45, 1.4f); break;
    case T1_FUZZ4: rise = k_out(tt, 40, 44) + 0.25f * k_pulse(tt, 40, 6); break;
    default: rise = k_ease(tt, 43, 55); break;
    }
    float y = lerp(c->peek + sink, T1_LEDGE, rise);
    pose_rest(p, c->x, y);
    if (rise > 0.02f && rise < 0.98f) p->step = 1;                                  /* the rise is on ones */
    float lx, ly; t1_follow(tt, 120 + c->x * 1.5f, c->lag, &lx, &ly);
    static const float REL[4] = { 1, 0, 2, 3 };                                       /* once the tag types, the eyes let go of the letters */
    float rel = k_ease(tt, 54 + REL[c->who], 58 + REL[c->who]);                      /* and come to us: Pip first, then Sunny, Fuzz, Nana */
    p->eyes = EY_DOT; p->look_x = lerp(lx, 0, rel); p->look_y = lerp(ly, 0, rel); p->blink = k_blinks(G0 + tt, c->seed);
    p->mshape = MO_SMILE; p->smile = 0.9f; p->mouth = 0;
    p->ears = 1 - 0.35f * k_ease(tt, 35, 38) * (1 - rise);
    float hold = k_ease(tt, 46, 50);                                                 /* standing: they bob, each in their way */
    switch (c->who) {
    case T1_SUNNY:
        p->turn = 0.15f;
        if (tt >= 10 && tt < 13) p->ears = 1.1f;                                     /* a flick on "a" */
        p->ears += 0.15f * k_pulse(tt, 45, 6);
        if (tt >= 48) { float wv = k_back(tt, 48, 52, 1.2f); p->armR = 0.35f + 1.95f * wv + 0.25f * wv * sinf((G0 + tt) * 2 * PI / 10); p->elbR = -0.35f * wv; }
        act_bob(p, bt, 0.6f * hold);
        if (tt >= 72) p->ears -= 0.2f * k_ease(tt, 72, 74) * (1 - k_ease(tt, 77, 79));   /* 313: she feels it */
        break;
    case T1_PIP4: {
        p->mshape = MO_SMILE; p->smile = 0.55f; p->turn = 0.1f;                      /* a closed, eager smile (a grin reads as a grey bar at this size) */
        float sal = k_snap(tt, 40, 2, 0.15f);                                        /* the salute snaps in on 282 */
        p->armR = lerp(p->armR, 2.4f, sal); p->elbR = lerp(p->elbR, 0.5f, sal);     /* elbow out, the flat paw at the temple: the rig's arm reaches no higher */
        if (sal > 0.5f) { p->pawR = PW_POINT; p->look_x = -0.2f; p->look_y = 0; }
        p->brow = 0.2f * sal;
        act_bob(p, 2 * bt, 0.45f * hold);
        break; }
    case T1_FUZZ4: {
        act_land_heavy(p, tt, 46, 0.6f);
        float op = k_back(tt, 48, 52, 1.3f);                                         /* "Come here." */
        p->armL = lerp(p->armL, 1.75f, op); p->armR = lerp(p->armR, 1.75f, op); p->elbL = lerp(p->elbL, -0.2f, op); p->elbR = lerp(p->elbR, -0.2f, op);
        if (op > 0.5f) p->pawL = p->pawR = PW_SPREAD;
        p->smile = 1; p->lean = 0.03f * hold * sinf(bt * 0.5f * PI);
        if (tt >= 40 && tt < 60) p->eyes = EY_HAPPY;
        break; }
    default: {
        float ch = k_ease(tt, 50, 56);                                               /* paws to her cheeks by 296 */
        p->armL = lerp(p->armL, 1.3f, ch); p->armR = lerp(p->armR, 1.3f, ch); p->elbL = lerp(p->elbL, 1.2f, ch); p->elbR = lerp(p->elbR, 1.2f, ch);
        p->smile = 0.8f; p->lean = 0.03f * hold * sinf(bt * 0.5f * PI * 0.8f); p->sq *= 1 + 0.015f * hold * cosf(bt * PI * 0.8f);
        if (tt >= 40 && tt < 60) p->eyes = EY_HAPPY;
        if (tt >= 70) {                                                              /* 310: the dots. The smile drops, the eyes slide to the other side */
            float back = k_snap(tt, 75, 2, 0.12f);                                    /* 317: it snaps back, as if nothing happened */
            float dr = k_ease(tt, 70, 72) * (1 - fminf(back, 1));
            p->smile = lerp(0.8f, 0, dr) + 0.8f * fmaxf(back - 1, 0);
            if (dr > 0.5f) p->mshape = MO_FLAT;
            float lk = k_ease(tt, 70, 73) * (1 - k_ease(tt, 75, 77));
            p->eyes = EY_DOT; p->look_x = lerp(p->look_x, 1, lk); p->look_y = lerp(p->look_y, 0.1f, lk); p->lid = 0.3f * lk; if (tt < 78) p->blink = 0;
        }
        break; }
    }
    if (tt >= 40 && tt < 60 && c->who != T1_PIP4) p->look_y = lerp(-0.6f, p->look_y, rel);   /* up at TIME and "!", until they let go */
    act_hold(p, tt, 52, c->seed);
}
/* the pet rides on Sunny's head: its feet follow her top, so its shell cap lags her rise, tips and settles */
typedef struct { const T1Card *sunny; float off; } T1PetRide;
static float t1_sunny_top(const T1Card *c, float t) {
    Pose q; t1_card(t, &q, (void *)c);
    return q.y - q.lift + c->s * (-22.5f * q.sq + 3.4f * q.kneel + q.head_dy - 9 * 1.04f);
}
static void t1_pet_fn(float t, Pet *pt, void *ctx) {
    const T1PetRide *r = ctx;
    rig_pet_rest(pt, r->sunny->x + 0.4f, t1_sunny_top(r->sunny, t) + r->off + 1.2f, 0.8f, G0 + t);
    pt->mood = 1; pt->mouth = 0.3f; pt->look_y = -0.5f;
}
/* the logo, one syllable a snare: "BORE" is in place ON the cut (3 px low from the impact, springing back), "a", "got",
 * "chi" fall in 4 frames onto 250, 260, 270, "TIME" slams ON 280 with a 4 px dip, "!" ON 290 with a wobble */
static void t1_logo(float t) {
    int n = (int)strlen(LOGO), x0 = (TW - n * 12) / 2;
    for (int s = 0; s < 6; s++) {
        float a = t - T1_SYL_T[s], dy;
        if (a < -4) continue;
        if (s == 0) dy = 3 * expf(-0.3f * t) * cosf(0.9f * t);
        else if (a < 0) { float u = (a + 4) / 4; dy = -26 * (1 - u * u); }
        else dy = (s == 4 ? 4.0f : 2.0f) * expf(-0.45f * a) * cosf(1.1f * a);
        int wob = s == 5 && a >= 0 && a < 4 ? ((int)a & 1 ? -1 : 1) : 0;
        for (int i = T1_SYL_I0[s]; i < T1_SYL_I0[s] + T1_SYL_N[s]; i++) {
            char ch[2] = { LOGO[i], 0 };
            int x = x0 + i * 12 + wob, yy = (int)lroundf(26 + dy);
            uint8_t fill = i < 11 ? PAL_PAINT(PAINT_BUBBLEGUM, 2) : PAL_PAINT(PAINT_LEMON, 2);
            tk_text_outline(x + 1, yy + 2, ch, PAL_PAINT(PAINT_MAGENTA, 0), PAL_PAINT(PAINT_MAGENTA, 0), 2);
            tk_text_outline(x, yy, ch, fill, PAL_PAINT(PAINT_MAGENTA, 0), 2);
            tk_rect(x + 2, yy + 2, 3, 1, PAL_WHITE);
        }
        if (a >= 0 && a < 3) tk_star(x0 + (T1_SYL_I0[s] + T1_SYL_N[s]) * 12, 24, 4 - (int)a, PAL_WHITE);   /* a twinkle as it lands */
    }
}
/* the puppet-theatre ledge the cast stands on: a magenta board with a scalloped trim hanging from its top edge */
static void t1_ledge(void) {
    tk_rect(0, 138, TW, TH - 138, PAL_PAINT(PAINT_MAGENTA, 0));
    for (int y = 138; y < 146; y++)
        for (int x = 0; x < TW; x++) {
            float dx = (x % 12) + 0.5f - 6, dy = y + 0.5f - 138;
            float r2 = dx * dx + dy * dy * 1.6f;
            if (r2 < 36) tk_fb[y][x] = r2 > 26 ? PAL_PAINT(PAINT_BUBBLEGUM, 1) : PAL_PAINT(PAINT_BUBBLEGUM, 2);
        }
    tk_rect(0, 138, TW, 1, PAL_PAINT(PAINT_BUBBLEGUM, 1));
}
static void s_logo(float t, float len) {
    (void)len;
    int swap = t >= 40 && t < 42;                                                    /* TIME: the burst's colours swap, same brightness */
    burst(120, 76, PAL_RAMP(RAMP_PASTEL_PINK, swap ? 7 : 6), PAL_RAMP(RAMP_PASTEL_PINK, swap ? 6 : 7), t * 0.01f, 12);
    t1_logo(t);
    if (t >= 51) {                                                                   /* "in HELLVILE PARK" a letter a frame, the dots on the toms */
        const char *sub = "in HELLVILE PARK...";
        char b[24]; int nch = (int)(t - 51) + 1, sx = (TW - tk_text_w(sub, 1)) / 2;
        nch = nch > 16 ? 16 : nch;
        memcpy(b, sub, (size_t)nch); b[nch] = 0;
        int shiv = t >= 75 && t < 78 ? ((int)t & 1 ? 1 : -1) : 0;
        tk_text_outline(sx + shiv, 52, b, PAL_PAINT(PAINT_GRAPE, 0), PAL_WHITE, 1);
        static const float DOT[3] = { 70, 73, 75 };
        for (int k = 0; k < 3; k++) if (t >= DOT[k]) tk_text_outline(sx + shiv + tk_text_w("in HELLVILE PARK", 1) + k * tk_text_w(".", 1), 52 - (t < DOT[k] + 1 ? 1 : 0), ".", PAL_PAINT(PAINT_GRAPE, 0), PAL_WHITE, 1);
    }
    wd_cam(0, 0, 1.5f); rig_shadow = 0;
    static const T1Card CARD[4] = { { -52, 0.9f, 55.5f, 3, 5, T1_SUNNY }, { -22, 0.6f, 49, 2, 8, T1_PIP4 }, { 14, 0.9f, 55.5f, 3, 12, T1_FUZZ4 }, { 50, 0.86f, 54.5f, 4, 17, T1_NANA4 } };
    Skin sk[4] = { sk_sunny(), sk_pip(), sk_fuzz(), sk_nana() };
    for (int i = 0; i < 4; i++) sk[i].s = CARD[i].s;
    rig_play_on(&sk[0], t1_card, (void *)&CARD[0], t, NULL, 1);
    T1PetRide ride = { &CARD[0], rig_top_y - t1_sunny_top(&CARD[0], t) };
    rig_pet_play(t1_pet_fn, &ride, t, NULL);
    for (int i = 1; i < 4; i++) rig_play(&sk[i], t1_card, (void *)&CARD[i], t, NULL);
    t1_ledge();
    for (int i = 0; i < 4; i++) {                                                   /* contact shadows, once they stand */
        Pose q; t1_card(t, &q, (void *)&CARD[i]);
        if (q.y - q.lift > T1_LEDGE + 1.5f) continue;
        int sx = (int)wd_sx(CARD[i].x), rw = (int)(7 * CARD[i].s * 1.5f * (1 - 0.3f * c01(q.lift / 6)));
        for (int y = 138; y < 141; y++) for (int x = sx - rw; x <= sx + rw; x++) {
            float u = (x - sx) / (float)rw, v = (y - 138.5f) / 2.5f;
            if (x >= 0 && x < TW && u * u + v * v < 1 && T1_B4[y & 3][x & 3] < 11) tk_fb[y][x] = PAL_PAINT(PAINT_GRAPE, 0);
        }
    }
    if (t >= 40) tk_confetti(186, 30, (int)(t - 40), 4);
    if (t >= 50) tk_confetti(216, 32, (int)(t - 50), 9);
}
