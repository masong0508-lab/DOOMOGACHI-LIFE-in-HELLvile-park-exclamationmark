/* fog_set.h - THE FOG of Midsummer night, and what the dark leaves when the lanterns go (SC27).
 * A bank of fog is a few rows of round puffs. The puffs of one row are added up, so they melt into each other; the sum is cut at one level,
 * which gives the row a clear edge, and its own slope says where the light falls. So it looks like one thing that rolls, not like circles.
 * It has no will of its own here: a scene says where its front is, and the whole bank goes with it, forward, back or nowhere.
 * Nothing here has a memory: a frame can be drawn alone. t is in seconds. */
#ifndef PILOT_FOG_SET_H
#define PILOT_FOG_SET_H
#include "dark_set.h"
#include "hill_set.h"

/* ------------------------------------------------ one layer: puffs into a field, the field into colours */
#define FG_A 4.6f                        /* how round a puff stays where it meets another one */
static float fg_f[TH][TW];
static const uint8_t FG_RAMP[7] = { PAL_RAMP(RAMP_VAPE, 1), PAL_RAMP(RAMP_VAPE, 2), PAL_RAMP(RAMP_VAPE, 3), PAL_RAMP(RAMP_VAPE, 4), PAL_RAMP(RAMP_VAPE, 5), PAL_RAMP(RAMP_VAPE, 6), PAL_RAMP(RAMP_VAPE, 7) };
static inline void fg_clear(void) { memset(fg_f, 0, sizeof fg_f); }
/* something breathes in: every puff goes to (fg_px, fg_py), the near ones first. 0 = nothing does, 1 = it is all gone */
static float fg_pull = 0, fg_px = 0, fg_py = 0;
/* (x, y) = its middle, r = its size, in world units; flat = how much wider it is than high; k = how thick, 1 = a good puff */
static inline void fg_one(float x, float y, float r, float flat, float k) {
    const float cx = wd_sx(x), cy = wd_sy(y), R = r * wd_z, ex = 1.30f * R * flat, ey = 1.30f * R; if (R < 0.4f || k <= 0) return;
    const int a = (int)floorf(cx - ex), b = (int)ceilf(cx + ex), c = (int)floorf(cy - ey), d = (int)ceilf(cy + ey); const float qx = FG_A / (R * R * flat * flat), qy = FG_A / (R * R), z = expf(-FG_A * 1.30f * 1.30f);
    for (int j = c < 0 ? 0 : c; j <= d && j < TH; j++) for (int i = a < 0 ? 0 : a; i <= b && i < TW; i++) { const float u = i + 0.5f - cx, v = j + 0.5f - cy, w = expf(-u * u * qx - v * v * qy) - z; if (w > 0) fg_f[j][i] += k * w; }
}
static inline void fg_puff(float x, float y, float r, float flat, float k) {
    if (fg_pull <= 0) { fg_one(x, y, r, flat, k); return; }
    const float dx = fg_px - x, dy = fg_py - y, near = sqrtf(dx * dx + dy * dy) / 70;
    for (int q = 0; q < 6; q++) { const float u = wd_clamp01(fg_pull * 1.9f - near - 0.055f * q); if (u > 0.97f) continue; fg_one(x + dx * u, y + dy * u, r * (1 - 0.90f * sqrtf(u)) * (1 - 0.07f * q * (u > 0)), flat, k); if (u <= 0) break; }      /* it is drawn out like a thread */
}
/* how bright a pixel of the fog is before its own shape says something: 0 = the darkest lilac, 6 = nearly white */
typedef float (*FgTone)(int i, int j);
/* rp = the size of its puffs on the screen, flat as above; (lx, ly) = where the light comes from; rel = how deep its folds are; soft = how far its edge frays, 0..1 */
static inline void fg_cut(FgTone tone, float rp, float flat, float lx, float ly, float rel, float soft) {
    const float CUT = 0.0101f, S = rp / (2 * FG_A), ll = sqrtf(lx * lx + ly * ly + 0.55f * 0.55f); lx /= ll; ly /= ll; const float lz = 0.55f / ll;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const float f = fg_f[j][i]; if (f <= 0.0008f) continue; const int dt = hl_dith(i, j); int edge = 0;
        if (f < CUT) { const float u = (f / CUT - (1 - 0.9f * soft)) / (0.9f * soft + 0.001f); if (soft <= 0 || u * 12 <= dt + 0.5f) continue; edge = 1; }
        const float l = i ? fg_f[j][i - 1] : f, r = i < TW - 1 ? fg_f[j][i + 1] : f, o = j ? fg_f[j - 1][i] : f, n = j < TH - 1 ? fg_f[j + 1][i] : f;
        float nx = -(r - l) * 0.5f / f * S * flat, ny = -(n - o) * 0.5f / f * S, m = nx * nx + ny * ny; if (m > 0.96f) { m = sqrtf(0.96f / m); nx *= m; ny *= m; m = 0.96f; } const float nz = sqrtf(1 - m);
        float v = tone(i, j) + rel * (nx * lx + ny * ly + nz * lz - 0.45f) - (edge ? 0.6f : 0); if (v < 0) v = 0; if (v > 6) v = 6;
        int b = (int)v; const float fr = v - b; if (b < 6 && (fr > 0.68f || (fr > 0.32f && (fr - 0.32f) * 44 > dt + 0.5f))) b++;      /* clean steps, with a narrow dither between them */
        tk_fb[j][i] = FG_RAMP[b];
    }
}

/* ------------------------------------------------ a bank on the ground */
typedef struct {
    float s; int dir;                    /* where its front is; +1 = it came from the left and goes right */
    float y0, y1;                        /* the ground under its far row, and under its near one */
    float h, r, flat;                    /* how high it stands behind the front; the size of a puff, and how much wider than high it is */
    float len;                           /* how far it reaches back. 0 = out of the picture */
    float calm;                          /* 0 = it rolls, 1 = it holds its breath */
    float deep, soft;                    /* how dark its folds are; how much its edge frays */
    float lobes;                         /* how far some rows run ahead of the others, in puffs: then its front is tongues and not a wall */
} Fog;
static inline float fg_h(int i, int k) { return (tk_hash((uint32_t)(i * 7919 + k * 104729 + 17)) % 1000) / 1000.0f; }
/* row 0 is the farthest of n. Each row has its own puffs, and they turn: forward on top, back underneath */
static inline void fg_row(const Fog *b, float t, int row, int n) {
    const float u = n > 1 ? row / (n - 1.0f) : 1, y = b->y0 + (b->y1 - b->y0) * u, r0 = b->r * (0.78f + 0.44f * u), st = r0 * 1.18f * b->flat, lag = (fg_h(row, 3) - 0.3f) * 1.7f * b->r + (1 - u) * 0.8f * b->r + b->lobes * b->r * (0.5f + 0.5f * sinf(row * 2.3f + 0.9f)), L = b->len > 0 ? b->len : 260 / wd_z + fabsf(b->s - wd_cx);
    for (int i = 0; i * st < L; i++) {
        const float d = i * st, e = seg(d, -0.6f * r0, 5.2f * r0 * b->flat), hh = b->h * e * (0.74f + 0.40f * fg_h(i, row * 5 + 1)) * (0.90f + 0.10f * u); const int m = (int)(hh / (r0 * 1.05f)) + 1;
        for (int q = 0; q < m; q++) {
            const float ph = 6.2832f * fg_h(i * 3 + q, row * 5 + 2), w = (1.15f + 0.7f * fg_h(i * 3 + q, row * 5 + 3)) * b->dir, a = ph + w * t, am = 0.30f * r0 * (1 - 0.92f * b->calm) * (0.45f + 0.55f * e), rr = r0 * (0.62f + 0.38f * e) * (0.74f + 0.52f * fg_h(i * 3 + q, row * 5 + 4)) * (1 + 0.05f * (1 - b->calm) * sinf(1.3f * t + ph * 2));
            fg_puff(b->s - b->dir * (d + lag + (q & 1) * 0.35f * st) + am * b->flat * cosf(a), y - (q + 0.42f) * hh / m - 0.30f * r0 * e + 0.62f * am * sinf(a), rr, b->flat, 1);
        }
    }
}
/* the tone of a bank: near rows are lighter, and it gets darker towards the ground. (fg_ty = where the ground is on the screen, fg_th = how many lines that takes) */
static float fg_ty = TH, fg_th = 60, fg_t0 = 3; static FgTone fg_more;
static float fg_bank_tone(int i, int j) { const float d = (fg_ty - j) / fg_th; return fg_t0 + 1.5f * (d < -0.3f ? -0.3f : d > 1 ? 1 : d) + (fg_more ? fg_more(i, j) : 0); }
/* rows a..b-1 of n, `melt` of them at a time: those run into each other. base = the tone of the near row at the ground, per = how much darker each
 * row behind it is; more = more light here and there, or NULL */
static inline void fg_rows(const Fog *b, float t, int a, int e, int n, int melt, float base, float per, FgTone more, float lx, float ly) {
    for (int r = a + melt - 1; r < e; r += melt) {
        const float u = n > 1 ? r / (n - 1.0f) : 1; fg_clear(); for (int q = r - melt + 1; q <= r; q++) fg_row(b, t, q, n); fg_ty = wd_sy(b->y0 + (b->y1 - b->y0) * u); fg_th = fmaxf(6, (b->h + b->r) * wd_z); fg_t0 = base - per * (n - 1 - r); fg_more = more;
        fg_cut(fg_bank_tone, b->r * (0.78f + 0.44f * u) * wd_z * 0.9f, b->flat, lx, ly, b->deep, b->soft);
    }
}

/* the thin sheet that runs ahead of a bank, flat on the ground: the boards show through it. (y0, y1) = its far and its near edge */
static inline void fg_sheet(const Fog *b, float t, float y0, float y1, float reach, float full, FgTone more) {
    const int a = (int)wd_sy(y0), e = (int)wd_sy(y1);
    for (int j = a < 0 ? 0 : a; j < e && j < TH; j++) for (int i = 0; i < TW; i++) {
        const float x = wd_cx + (i + 0.5f - TW * 0.5f) / wd_z, v = (j - a) / (float)(e - a), d = (b->s - x) * b->dir + reach; if (d <= 0) continue;
        const float q = (x - b->s) * 0.085f, w = 0.5f + 0.25f * sinf(q * 2.1f + v * 9 - t * 0.9f) + 0.16f * sinf(q * 4.9f - v * 15 + t * 1.3f) + 0.09f * sinf(q * 9.7f + v * 23 + t * 0.7f); float g = fminf(1, d / (reach * 1.25f)) * 1.35f - 0.78f * (1 - w); if (g <= 0) continue; g *= fminf(1, fminf(v, 1 - v) * 7);
        if (g * full * 16 <= hl_dith(i, j) + 0.5f) continue;
        float k = fg_t0 + 1.6f * w + (more ? more(i, j) : 0); tk_fb[j][i] = FG_RAMP[k < 0 ? 0 : k > 6 ? 6 : (int)k];
    }
}

/* ------------------------------------------------ the dark: how much of a picture's own light is left, pixel by pixel. 1 = it stays as it is */
typedef float (*FgLight)(float x, float y);
static inline int fg_sky(uint8_t c) { return c == PAL_PAINT(PAINT_NAVY, 0) || c == PAL_PAINT(PAINT_NAVY, 1) || c == PAL_PAINT(PAINT_GRAPE, 0) || c == PAL_PAINT(PAINT_JET, 0); }
/* lamp = light as it was; glow = violet light, from the ribs. The stronger one wins. only != 0: the people between hl_begin() and here, otherwise the whole picture */
static inline void fg_light(int set, FgLight lamp, FgLight glow, int only) {
    hl_init(); if (only) memcpy(hl_lay, tk_fb, sizeof hl_lay);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const uint8_t c = tk_fb[j][i]; if (only && c == hl_key) { tk_fb[j][i] = hl_bg[j][i]; continue; } if (!only && fg_sky(c)) continue;
        float a = lamp ? lamp(i + 0.5f, j + 0.5f) : 0, b = glow ? glow(i + 0.5f, j + 0.5f) : 0; if (a < 0) a = 0; if (a > 1) a = 1; if (b < 0) b = 0; if (b > 1) b = 1;
        tk_fb[j][i] = b > a ? hl_c(set, HL_PURPLE, b, i, j, c) : hl_c(set, HL_GOLD, a, i, j, c);
    }
}
#endif
