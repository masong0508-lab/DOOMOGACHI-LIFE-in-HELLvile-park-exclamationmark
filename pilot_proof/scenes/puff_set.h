/* puff_set.h - THE PUFF DEMONS: as big as a fist, all fur, two stubby horns, red eyes, and far too many teeth. They come out of Bonejangles' ribs in
 * SC32, and they are in every street until the hug. The body takes the light of the place (draw it between hl_begin() and the light). The eyes are
 * coals, like his: draw them after it. A pure function of its fields. */
#ifndef PILOT_PUFF_SET_H
#define PILOT_PUFF_SET_H
typedef struct {
    float x, y, s;       /* its feet; its size: at 1 it is 10 units wide */
    float sq;            /* 1 = round, less = flat and wide, more = drawn out */
    float a;             /* it leans or tumbles, radians about its middle */
    float lx, ly;        /* where it looks, -1..1 */
    float open;          /* the mouth, 0..1 */
    float lid;           /* the eyes: 0 open, 1 shut */
    float t;             /* seconds: the fur moves */
    int   seed;
    float dread;         /* 0 = it is horrid, 1 = it has seen something worse: small eyes, a small wobbly mouth, flat ears of fur */
} Puff;
static inline Puff pf_new(float x, float y, float s, float t, int seed) { return (Puff){ .x = x, .y = y, .s = s, .sq = 1, .t = t, .seed = seed, .open = 0.55f }; }
typedef struct { float x, y, c, n, rx, ry; } PfAt;
static inline PfAt pf_at(const Puff *p) { const float q = p->sq > 0.2f ? p->sq : 0.2f; return (PfAt){ p->x, p->y - 4.4f * p->s * q, cosf(p->a), sinf(p->a), 4.7f * p->s / sqrtf(q), 4.4f * p->s * q }; }
#define PF(u, v) m.x + (u) * m.c - (v) * m.n, m.y + (u) * m.n + (v) * m.c
static inline void pf_body(const Puff *p) {
    const PfAt m = pf_at(p); const uint8_t f = PAL_PAINT(PAINT_GRAPE, 2), d = PAL_PAINT(PAINT_GRAPE, 1), dd = PAL_PAINT(PAINT_GRAPE, 0), l = PAL_PAINT(PAINT_LAVENDER, 1), ink = PAL_PAINT(PAINT_JET, 1), h1 = PAL_PAINT(PAINT_BONE, 2), h0 = PAL_PAINT(PAINT_BONE, 1); const float s = p->s, z = wd_z * s, rx = m.rx, ry = m.ry; if (s < 0.05f) return;
    if (fabsf(p->a) < 1.2f) for (int q = -1; q <= 1; q += 2) wd_blob_ol(PF(q * 0.42f * rx, 0.93f * ry), 1.25f * s, 0.75f * s, p->a, d, ink, z > 2 ? WB_OUT : 0);      /* two small feet */
    for (int q = -1; q <= 1; q += 2) {                                   /* horns. Somebody filed them down */
        const float bx = q * 0.50f * rx, by = -0.74f * ry; wd_quad(PF(bx - 1.35f * s, by + 0.9f * s), PF(bx + 1.35f * s, by + 0.9f * s), PF(bx + q * 1.5f * s + 0.55f * s, by - 2.9f * s), PF(bx + q * 1.5f * s - 0.55f * s, by - 2.9f * s), h1, ink); wd_quad(PF(bx + 0.25f * s, by + 0.8f * s), PF(bx + 1.1f * s, by + 0.8f * s), PF(bx + q * 1.5f * s + 0.40f * s, by - 2.6f * s), PF(bx + q * 1.5f * s, by - 2.6f * s), h0, 0);
    }
    const int N = z > 3 ? 17 : z > 1.5f ? 12 : 8;                        /* fur: tufts all the way round, and they never quite stand still */
    for (int lay = 0; lay < 2; lay++) for (int k = 0; k < N; k++) {
        const uint32_t h = tk_hash((uint32_t)(p->seed * 131 + k * 17)); const float a = 6.2832f * (k + 0.5f) / N + 0.10f * sinf(p->t * 7 + h % 7), w = 3.4f / N, len = 1.14f + 0.13f * ((h >> 4) % 3) - 0.10f * p->dread + 0.05f * sinf(p->t * 9 + k * 2.1f), c0 = cosf(a - w), s0 = sinf(a - w), c1 = cosf(a + w), s1 = sinf(a + w), tx = cosf(a + 0.16f) * len, ty = sinf(a + 0.16f) * len, g = lay ? 0 : 0.34f * s;
        if (!lay) { if (z > 1.2f) wd_tri(PF(c0 * (rx + g), s0 * (ry + g)), PF(c1 * (rx + g), s1 * (ry + g)), PF(tx * rx + cosf(a) * 1.6f * g, ty * ry + sinf(a) * 1.6f * g), ink); }
        else wd_tri(PF(c0 * rx * 0.97f, s0 * ry * 0.97f), PF(c1 * rx * 0.97f, s1 * ry * 0.97f), PF(tx * rx, ty * ry), s1 > 0.25f ? d : f);
    }
    wd_blob(m.x, m.y, rx, ry, p->a, d, 0); wd_blob(PF(-0.10f * rx, -0.12f * ry), rx * 0.86f, ry * 0.84f, p->a, f, 0); if (z > 2) { wd_blob(PF(-0.34f * rx, -0.50f * ry), rx * 0.30f, ry * 0.20f, p->a - 0.4f, l, 0); for (int k = 0; k < 4; k++) { const float u = -0.55f + 0.36f * k; wd_line(PF(u * rx, 0.72f * ry), PF((u + 0.10f) * rx, 0.90f * ry), 0.22f * s, dd); } }
    /* the mouth: too wide, and too full */
    const float mx = 0.16f * p->lx * rx, o = p->open * (1 - 0.72f * p->dread), my = 0.36f * ry, w = (0.74f - 0.34f * p->dread) * rx, hh = (0.10f + 0.36f * o) * ry; if (z < 0.7f) return;
    wd_blob_ol(PF(mx, my), w, hh + 0.10f * ry, p->a, PAL_PAINT(PAINT_JET, 0), ink, 0); if (o > 0.3f && z > 2) wd_blob(PF(mx + 0.05f * rx, my + 0.55f * hh), w * 0.52f, hh * 0.42f, p->a, PAL_PAINT(PAINT_CHERRY, 0), 0);
    const int T = z > 3 ? 8 : 5; for (int k = 0; k < T; k++) { const float u = (k + 0.5f) / T * 2 - 1, e = sqrtf(1 - 0.92f * u * u), tw = 0.86f * w / T, lg = (0.16f + 0.16f * o + 0.05f * ((k * 7 + p->seed) % 3)) * ry * e; wd_tri(PF(mx + u * w - tw, my - hh * e), PF(mx + u * w + tw, my - hh * e), PF(mx + u * w + 0.15f * tw, my - hh * e + lg * 1.35f), PAL_WHITE); if (z > 2) { const float v = u + 0.9f / T; if (v < 0.9f) { const float e2 = sqrtf(1 - 0.92f * v * v); wd_tri(PF(mx + v * w - tw * 0.8f, my + hh * e2), PF(mx + v * w + tw * 0.8f, my + hh * e2), PF(mx + v * w, my + hh * e2 - lg * 1.05f), h1); } } }
}
/* the eyes: after the light. glow = how much red lies on the fur round them */
static inline void pf_eyes(const Puff *p, float glow) {
    const PfAt m = pf_at(p); const float s = p->s, z = wd_z * s, k = 1 - 0.35f * p->dread; if (s < 0.05f) return;
    for (int q = -1; q <= 1; q += 2) {
        const float ex = (q * 0.38f + 0.15f * p->lx) * m.rx, ey = (-0.24f + 0.08f * p->ly) * m.ry, r = 1.18f * s * k; if (z < 0.9f) { wd_blob(PF(ex, ey), 0.8f * s, 0.8f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), 0); continue; }
        if (glow > 0 && z > 2) nf_halo(PF(ex, ey), r, 2.0f * r, PAL_PAINT(PAINT_BLOOD, 1), glow); if (p->lid > 0.9f) { wd_line(PF(ex - r, ey), PF(ex + r, ey), 0.4f * s, PAL_PAINT(PAINT_JET, 0)); continue; }
        wd_blob(PF(ex, ey), r * 1.18f, r * 1.25f, p->a, PAL_PAINT(PAINT_JET, 0), 0); wd_blob(PF(ex, ey), r, r * 1.05f * (1 - p->lid), p->a, PAL_PAINT(PAINT_BLOOD, 1), 0); wd_blob(PF(ex + 0.20f * p->lx * r, ey + 0.2f * p->ly * r), r * 0.80f, r * 0.84f * (1 - p->lid), 0, PAL_PAINT(PAINT_CHERRY, 1), 0); if (z > 1.6f) { wd_blob(PF(ex + 0.38f * p->lx * r, ey + 0.34f * p->ly * r), r * 0.34f, r * 0.60f * (1 - p->lid), p->a, PAL_PAINT(PAINT_JET, 0), 0); wd_blob(PF(ex + 0.38f * p->lx * r - 0.30f * r, ey + 0.34f * p->ly * r - 0.36f * r), r * 0.22f, r * 0.22f, 0, PAL_PAINT(PAINT_PEACH, 2), 0); }
        if (z > 1.6f && p->dread < 0.5f) wd_line(PF(ex - q * 1.25f * r, ey - 0.62f * r), PF(ex + q * 1.35f * r, ey - 1.50f * r), 0.62f * s, PAL_PAINT(PAINT_GRAPE, 0));      /* cross */
        if (z > 1.6f && p->dread > 0.5f) wd_line(PF(ex - q * 1.1f * r, ey - 1.65f * r), PF(ex + q * 1.2f * r, ey - 1.05f * r), 0.50f * s, PAL_PAINT(PAINT_GRAPE, 0));     /* not cross any more */
    }
}
/* it bounces. ph = how far it is in a bounce, 0..1; h = how high. Sets y, and the squash of a landing */
static inline void pf_bounce(Puff *p, float ph, float h) { ph -= floorf(ph); const float u = ph < 0.16f ? 0 : (ph - 0.16f) / 0.84f, up = 4 * u * (1 - u); p->y -= h * up; p->sq = ph < 0.16f ? 1 - 0.38f * sinf(ph / 0.16f * 3.1416f) : 1 + 0.16f * (1 - up); }
#undef PF
#endif
