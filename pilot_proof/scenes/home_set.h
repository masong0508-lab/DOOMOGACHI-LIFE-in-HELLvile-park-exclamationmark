/* home_set.h - the Pink Door Cottage from the inside (SC57, SC58): one empty room, a crate and a window. That is all.
 * The units are the people's units and the floor is y = 0. There are two walls, and the camera has its back to one of them:
 *   HM_DOOR    the wall with the pink door in the middle of it, and one nail on the right
 *   HM_WINDOW  the wall across the room: the window, and the crate on the left
 * Z = how far something stands in front of its wall; hm_at() says where that is in the wall's own units (what the wd_ functions draw in)
 * and how big things are there. The room is drawn in its day colours; hm_sunlight() decides what the sun reaches: it comes in low
 * through the door and goes right across the room. So whoever stands in the doorway is in the room before they are. */
#ifndef HOME_SET_H
#define HOME_SET_H
#include "hill_set.h"

/* ------------------------------------------------ depth */
enum { HM_DOOR, HM_WINDOW };
#define HM_ROOM 85.0f                                                  /* from one wall to the other */
#define HM_W 27.0f                                                     /* the door */
#define HM_H 50.0f
#define HM_XH (-HM_W / 2)                                              /* its hinges */
#define HM_DOORX (-4.0f)                                               /* on the window's side of the room: where the door is, behind us */
#define HM_WX 6.0f                                                     /* the middle of the window */
#define HM_SILL (-17.5f)                                               /* where things stand on the sill */
#define HM_NAILX 24.0f
#define HM_NAILY (-27.0f)
static float hm_cx = 0, hm_ey = -20, hm_D = 95;                        /* the eye: its height, and how far from the wall */
static inline float hm_at(float X, float Y, float Z, float *x, float *y) { const float f = hm_D / (hm_D - Z); *x = hm_cx + (X - hm_cx) * f; *y = hm_ey + (Y - hm_ey) * f; return f; }
static inline void hm_quad(float X0, float Y0, float Z0, float X1, float Y1, float Z1, float X2, float Y2, float Z2, float X3, float Y3, float Z3, uint8_t c, uint8_t ol) {
    float x[4], y[4]; hm_at(X0, Y0, Z0, &x[0], &y[0]); hm_at(X1, Y1, Z1, &x[1], &y[1]); hm_at(X2, Y2, Z2, &x[2], &y[2]); hm_at(X3, Y3, Z3, &x[3], &y[3]); wd_quad(x[0], y[0], x[1], y[1], x[2], y[2], x[3], y[3], c, ol);
}
static inline float hm_wx(int i) { return wd_cx + (i + 0.5f - TW / 2) / wd_z; }
static inline float hm_wy(int j) { return wd_cy + (j + 0.5f - TH / 2) / wd_z; }

/* ------------------------------------------------ the light: tables from dim to day, one for the sun, one for the sun through a pink door */
#define HM_N 9
enum { HM_THINGS, HM_PEOPLE };
#define HM_WALL PAL_SKIN(SKIN_PORCELAIN, 1)
#define HM_SIDE PAL_RAMP(RAMP_PEACH, 6)
static uint8_t hm_lut[2][HM_N][256], hm_sun[256], hm_rose[256];
/* the walls, the white wood and the boards have a row of their own each: the nearest colour alone would turn a brown floor green */
static const uint8_t HM_ROW[5][HM_N + 1] = {
    { HM_WALL, 141, 141, 142, 142, 143, 143, 143, HM_WALL, HM_WALL }, { HM_SIDE, 140, 140, 141, 141, 142, 142, 143, HM_SIDE, HM_SIDE },
    { PAL_WHITE, 142, 142, 143, 143, 114, 114, PAL_WHITE, PAL_WHITE, PAL_WHITE }, { PAL_RAMP(RAMP_BONE, 5), 140, 140, 141, 141, 142, 142, 142, 237, 237 }, { PAL_RAMP(RAMP_BONE, 7), 142, 142, 143, 143, 114, 114, 239, 239, 239 } };
static int hm_brown(int i) { return (i >= PAL_RAMP(RAMP_WOOD, 0) && i <= PAL_RAMP(RAMP_WOOD, 7)) || (i >= PAL_PAINT(PAINT_CHOCOLATE, 0) && i <= PAL_PAINT(PAINT_CARAMEL, 2)); }
static uint8_t hm_wood(float Y) { int best = 1; float bd = 1e9f; for (int i = 1; i < 256; i++) if (hm_brown(i)) { float d = fabsf(0.30f * TK_PAL[i][0] + 0.59f * TK_PAL[i][1] + 0.11f * TK_PAL[i][2] - Y); if (d < bd) { bd = d; best = i; } } return (uint8_t)best; }
static void hm_init(void) {
    static int done; if (done) return; done = 1; hl_init();
    static const float A[2][3] = { { 0.60f, 0.57f, 0.80f }, { 0.80f, 0.74f, 0.93f } };
    for (int i = 0; i < 256; i++) {
        const float r = TK_PAL[i][0], g = TK_PAL[i][1], b = TK_PAL[i][2], Y = 0.30f * r + 0.59f * g + 0.11f * b; float s[3] = { r * 1.05f + 12, g * 1.03f + 8, b * 0.95f };
        for (int l = 0; l < HM_N; l++) for (int q = 0; q < 2; q++) { const float u = l / (HM_N - 1.0f); hm_lut[q][l][i] = l == HM_N - 1 ? (uint8_t)i : !q && hm_brown(i) ? hm_wood(Y * (0.56f + 0.44f * u)) : hl_near(r * (A[q][0] + (1 - A[q][0]) * u), g * (A[q][1] + (1 - A[q][1]) * u), b * (A[q][2] + (1 - A[q][2]) * u), q ? 1.25f : 1.05f); }
        for (int q = 0; q < 3; q++) if (s[q] > 255) s[q] = 255;
        hm_sun[i] = hl_near(s[0], s[1], s[2], 1.0f); hm_rose[i] = hl_near(r * 1.0f, g * 0.76f, b * 0.92f, 1.0f);
    }
    for (int k = 0; k < 5; k++) for (int l = 0; l < HM_N; l++) hm_lut[HM_THINGS][l][HM_ROW[k][0]] = HM_ROW[k][l + 1];
    hm_sun[HM_WALL] = hm_sun[HM_SIDE] = PAL_RAMP(RAMP_PEACH, 7); hm_sun[PAL_WHITE] = PAL_WHITE; hm_sun[PAL_RAMP(RAMP_WOOD, 6)] = PAL_RAMP(RAMP_WOOD, 7); hm_sun[PAL_PAINT(PAINT_CARAMEL, 2)] = PAL_RAMP(RAMP_PEACH, 6);
    hm_rose[HM_WALL] = hm_rose[HM_SIDE] = PAL_RAMP(RAMP_PASTEL_PINK, 6); hm_rose[PAL_WHITE] = PAL_RAMP(RAMP_PASTEL_PINK, 7); hm_rose[PAL_RAMP(RAMP_WOOD, 6)] = PAL_RAMP(RAMP_FLESH, 6); hm_rose[PAL_PAINT(PAINT_CARAMEL, 2)] = PAL_PAINT(PAINT_PEACH, 1); hm_rose[PAL_RAMP(RAMP_WOOD, 5)] = PAL_RAMP(RAMP_FLESH, 5);
}
static inline const uint8_t *hm_tab(int set, float v) { int l = (int)(v * (HM_N - 1) + 0.5f); hm_init(); return hm_lut[set][l < 0 ? 0 : l > HM_N - 1 ? HM_N - 1 : l]; }
/* people: draw them between these two. v = how light it is where they are */
static inline void hm_people(void) { hl_begin(); }
static inline void hm_people_lit(float v) { const uint8_t *T = hm_tab(HM_PEOPLE, v); memcpy(hl_lay, tk_fb, sizeof hl_lay); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { uint8_t c = tk_fb[j][i]; tk_fb[j][i] = c == hl_key ? hl_bg[j][i] : T[c]; } }

/* ... and an edge of light on them, on the side of (lx, ly) on the screen: one clean line just inside the ink, only where the outline faces it */
static inline void hm_rim(float lx, float ly, uint8_t c) {
    for (int j = 2; j < TH - 2; j++) for (int i = 2; i < TW - 2; i++) {
        if (hl_lay[j][i] == hl_key) continue;
        int ink = 0; float nx = 0, ny = 0;
        for (int q = -2; q <= 2; q++) for (int r = -2; r <= 2; r++) if (hl_lay[j + q][i + r] == hl_key) { nx += r; ny += q; if (q * q + r * r == 1) ink = 1; }
        const float n = sqrtf(nx * nx + ny * ny), dx = lx - i, dy = ly - j; if (!ink && n > 0.5f && nx * dx + ny * dy > 0.62f * n * sqrtf(dx * dx + dy * dy)) tk_fb[j][i] = c;
    }
}
/* every colour, darker, without losing what it is. 0 = as it is .. 16 = black */
static inline const uint8_t *hm_dim(int l) {
    static uint8_t T[17][256]; static int done; if (!done) { done = 1; for (int k = 0; k <= 16; k++) for (int i = 0; i < 256; i++) { const float q = 1 - k / 16.0f; T[k][i] = k == 0 ? (uint8_t)i : k == 16 ? 1 : hl_near(TK_PAL[i][0] * q * (1 - 0.03f * k * q), TK_PAL[i][1] * q * (1 - 0.03f * k * q), TK_PAL[i][2] * q, 1.35f); } }
    return T[l < 0 ? 0 : l > 16 ? 16 : l];
}
static inline void hm_fade(float u) { const uint8_t *T = hm_dim((int)(16 * u + 0.5f)); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) tk_fb[j][i] = T[tk_fb[j][i]]; }
/* a shadow: what was drawn since hm_people(), and it only makes darker what is there. On the floor: a round one */
static inline void hm_shadow(int l) { const uint8_t *T = hm_dim(l); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const int on = tk_fb[j][i] != hl_key; tk_fb[j][i] = on ? T[hl_bg[j][i]] : hl_bg[j][i]; } }
static inline void hm_ground(float x, float y, float rx, float ry, int l) { hm_people(); wd_blob(x, y, rx, ry, 0, INK, 0); hm_shadow(l); }

/* ------------------------------------------------ the door. It is made of jelly.
 * a = how far it is open (radians; past 1.4 we see its outside, and the key). sw, ph: a wave that runs up it, so its top comes after its foot.
 * sx, px: the same to the side. bk: how far a knock pushes it in, at (bx, by) on the door */
typedef struct { float a, sw, ph, sx, px, bx, by, bk; } HmDoor;
static float hm_leaf_a(const HmDoor *d, float v) { return d->a + d->sw * sinf(d->ph - 2.4f * v / HM_H); }
static float hm_leaf_x(const HmDoor *d, float v) { return d->sx * sinf(d->px - 3.1f * v / HM_H); }
/* where a point of it is: u from the hinges, v from the top, n = how far out of its outside. Returns how big things are there */
static inline float hm_leaf_pt(const HmDoor *d, float u, float v, float n, float *x, float *y) { const float a = hm_leaf_a(d, v), s = sinf(a), c = cosf(a), f = hm_at(HM_XH + u * c + n * s, v - HM_H, u * s - n * c, x, y); *x += hm_leaf_x(d, v); return f; }
#define HM_KNOBU 24.6f
#define HM_KNOBV 25.0f
#define HM_LOCKV 30.5f
/* the paint on it. 0 = the heart: there is no door there. p, q = the size of a pixel across and down */
static uint8_t hm_leaf_c(float u, float v, float p, float q, int outside) {
    const uint8_t B = PAL_PAINT(PAINT_BUBBLEGUM, 1), L = PAL_PAINT(PAINT_BUBBLEGUM, 2), D = PAL_PAINT(PAINT_BUBBLEGUM, 0), K = PAL_PAINT(PAINT_ROSE, 0), G = PAL_PAINT(PAINT_HONEY, 2), G1 = PAL_PAINT(PAINT_HONEY, 1), G0 = PAL_PAINT(PAINT_HONEY, 0);
    const float w = p > 0.5f ? p : 0.5f, h = q > 0.5f ? q : 0.5f;
    if (u > HM_W - p || (outside && (u < p || v < q || v > HM_H - q))) return INK;
    if (u < p || v < q || v > HM_H - q) return K;
    { float x = (u - 13.5f) / 5.0f, y = (13.6f - v) / 5.0f; for (int k = 0; k < 3; k++) { const float e = k == 0 ? 1 : k == 1 ? 1 + 0.9f * w / 5.0f * 1.6f : 1 + 0.9f * w / 5.0f * 1.6f + 1.3f / 5; const float X = x / e, Y = y / e + 0.10f, Q = X * X + Y * Y - 1; if (Q * Q * Q - X * X * Y * Y * Y < 0) return k == 0 ? 0 : k == 1 ? K : L; } }
    { float x = u - HM_KNOBU, y = v - HM_KNOBV, r = sqrtf(x * x + y * y); if (r < 1.9f) return r > 1.9f - 1.2f * q ? INK : x + y < -0.7f ? (x + y < -1.5f && r < 1.3f ? PAL_WHITE : G) : x + y > 1.3f ? G0 : G1; }
    { float x = fabsf(u - HM_KNOBU), y = v - HM_LOCKV, ay = fabsf(y); if (x < 1.45f && ay < 2.3f && x + ay < 3.1f) { if (x > 1.45f - p || ay > 2.3f - q || x + ay > 3.1f - q) return INK; float ky = y + 0.55f; if (x * x + ky * ky < 0.42f || (x < 0.28f + 0.16f * y && y > -0.5f && y < 1.3f)) return INK; return u - HM_KNOBU < -0.7f ? G : G1; } }
    static const float P[2][4] = { { 4.3f, 4.0f, 20.6f, 24.2f }, { 4.3f, 30.0f, 20.6f, 46.0f } };                                     /* two panels */
    for (int k = 0; k < 2; k++) { const float *r = P[k]; if (u > r[0] && u < r[2] && v > r[1] && v < r[3]) { if (u - r[0] < w || v - r[1] < h) return D; if (r[2] - u < w || r[3] - v < h) return L; } }
    static const float O[7][3] = { { 2.4f, 9.5f, 0.8f }, { 8.0f, 41.5f, 1.1f }, { 16.5f, 35.0f, 0.8f }, { 23.9f, 42.5f, 1.0f }, { 24.6f, 8.5f, 0.7f }, { 11.0f, 34.0f, 0.5f }, { 2.5f, 36.0f, 0.6f } };      /* bubbles, like in any jelly */
    for (int k = 0; k < 7; k++) { float x = u - O[k][0], y = v - O[k][1], r = sqrtf(x * x + y * y); if (r < O[k][2] && r > O[k][2] - (q > 0.3f ? q : 0.3f)) return L; if (r <= O[k][2] - 0.3f && x + y < -0.25f) return PAL_WHITE; }
    if (u < 1.7f || v < 1.5f) return L;                                /* its edges catch the light, and it is thicker at the foot */
    if (u > HM_W - 1.5f || v > HM_H - 2.0f) return D;
    { float g = u + 0.5f * v; if (v > 5 && v < 23 && u > 5.2f && u < 19.8f && ((g > 12.2f && g < 13.9f) || (g > 15.0f && g < 15.7f))) return L; if (v > 31 && v < 45 && u > 5.2f && u < 19.8f && ((g > 26.4f && g < 28.1f) || (g > 29.2f && g < 29.9f))) return L; }
    return outside ? B : B;
}
/* a knock pushes the jelly in: what was drawn at (u, v) is seen a little further out. Nothing moves at its edges */
static inline void hm_push(const HmDoor *d, float *u, float *v) { if (d->bk == 0) return; const float x = *u - d->bx, y = *v - d->by, e = 4 * *u * (HM_W - *u) / (HM_W * HM_W), k = 0.50f * d->bk * expf(-(x * x + y * y) / 190.0f) * sqrtf(e > 0 ? e : 0); *u -= x * k; *v -= y * k; }
static uint8_t hm_leafm[TH][TW];                                       /* where it is: 1 = the door, 2 = the side of it */
static void hm_leaf(const HmDoor *d, const uint8_t *T) {
    const float z = 1 / wd_z;
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const float wx = hm_wx(i), wy = hm_wy(j); float v = wy + HM_H, u = 0, f = 1, s = 0, c = 1, xx = wx, den = 1; hm_leafm[j][i] = 0;
        for (int it = 0; it < 4; it++) {
            const float a = hm_leaf_a(d, v); s = sinf(a); c = cosf(a); xx = wx - hm_leaf_x(d, v); den = hm_D * c + (xx - hm_cx) * s; if (fabsf(den) < 0.5f) den = den < 0 ? -0.5f : 0.5f;
            u = hm_D * (xx - HM_XH) / den; if (u < -20 || u > 80) break; f = hm_D / (hm_D - u * s); if (f <= 0 || f > 6) break; v = HM_H + hm_ey + (wy - hm_ey) / f;
        }
        if (!(u >= 0) || u > 80 || f <= 0 || f > 6 || v < 0 || v > HM_H) continue;
        const int out = HM_XH * 0 + d->a > atan2f(hm_D, hm_cx - HM_XH);
        if (u > HM_W) {                                                /* the side of it, where it is thick */
            const float a = hm_leaf_a(d, v), th = 2.3f * fabsf(sinf(a)), fe = hm_D / (hm_D - HM_W * sinf(a)), xe = hm_cx + (HM_XH + HM_W * cosf(a) - hm_cx) * fe, t = (out ? xe - xx : xx - xe) / fe, ve = HM_H + hm_ey + (wy - hm_ey) / fe; if (t < 0 || t > th || ve < 0 || ve > HM_H) continue;
            const float e = z / fe; tk_fb[j][i] = T[t > th - e || ve < e || ve > HM_H - e ? INK : t < 0.6f || ve < 1.5f ? PAL_WHITE : PAL_PAINT(PAINT_BUBBLEGUM, 2)]; hm_leafm[j][i] = 2; continue;
        }
        const float u1 = hm_D * (xx + z - HM_XH) / (den + z * s); float p = fabsf(u1 - u), q = z / f; if (p < 0.02f) p = 0.02f;
        float U = u, V = v; hm_push(d, &U, &V);
        const uint8_t t = hm_leaf_c(U, V, p, q, out); if (!t) continue; tk_fb[j][i] = T[t]; hm_leafm[j][i] = 1;
    }
}
/* somebody who stands outside, seen through it: everything between hm_people() and this only makes the jelly darker */
static uint8_t hm_deeper(uint8_t c) {
    if (c == PAL_PAINT(PAINT_BUBBLEGUM, 2) || c == PAL_WHITE) return PAL_PAINT(PAINT_BUBBLEGUM, 1);
    if (c == PAL_PAINT(PAINT_BUBBLEGUM, 1)) return PAL_PAINT(PAINT_BUBBLEGUM, 0);
    if (c == PAL_PAINT(PAINT_BUBBLEGUM, 0)) return PAL_PAINT(PAINT_ROSE, 0);
    return c;
}
static void hm_behind(void) { for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const int on = tk_fb[j][i] != hl_key; uint8_t c = hl_bg[j][i]; if (on && hm_leafm[j][i] == 1) c = hm_deeper(c); tk_fb[j][i] = c; } }

/* ------------------------------------------------ who stands in the doorway, as the sun sees them */
static uint8_t hm_sil[TH][TW];
static void hm_silhouette(void (*draw)(float), float t) {              /* they stand at (0, 0) */
    const float ox = wd_cx, oy = wd_cy, oz = wd_z; static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep); memset(tk_fb, hl_key, sizeof keep); wd_cam(0, -26, 2.9f); rig_shadow = 0; draw(t);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) hm_sil[j][i] = tk_fb[j][i] != hl_key;
    memcpy(tk_fb, keep, sizeof keep); wd_cam(ox, oy, oz);
}
static int hm_in_sil(float x, float h) { int i = (int)floorf(x * 2.9f + 120), j = (int)floorf((26 - h) * 2.9f + 80); return i >= 0 && j >= 0 && i < TW && j < TH && hm_sil[j][i]; }
/* the sun through the door, and the light of the rest of the room (v). who = how far inside the doorway somebody stands, < 0 = nobody; wx = where.
 * d = 0: the door is shut out of the way (we only see its light on the far wall) */
typedef struct { int view; float v, el, skew; const HmDoor *d; float who, wx, h; int off; } HmSun;
static void hm_sunlight(const HmSun *o) {
    const uint8_t *T = hm_tab(HM_THINGS, o->v);
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) {
        const float wx = hm_wx(i), wy = hm_wy(j); float X = wx, Z = 0, up = 0; uint8_t c = tk_fb[j][i]; int on = 0;
        if (wy > 0) { const float f = (wy - hm_ey) / (0 - hm_ey); Z = hm_D * (1 - 1 / f); X = hm_cx + (wx - hm_cx) / f; } else up = -wy;
        if (!o->off && (o->view == HM_WINDOW || wy > 0)) {
            const float d = o->view == HM_DOOR ? Z : HM_ROOM - Z, k = o->view == HM_DOOR ? o->skew : -o->skew, h = up + o->el * d, x0 = X - k * d - (o->view == HM_WINDOW ? HM_DOORX : 0);
            if (x0 > -HM_W / 2 && x0 < HM_W / 2 && h < HM_H && d > 0) {
                on = 1;
                if (o->d && o->d->a < 1.5f) { const float a = o->d->a, den = cosf(a) - k * sinf(a), u = (x0 - HM_XH) / (den < 0.02f ? 0.02f : den); if (u < HM_W && u * sinf(a) < d) { float U = u < 0 ? 0.1f : u, V = HM_H - h; hm_push(o->d, &U, &V); const uint8_t q = hm_leaf_c(U, V, 0.01f, 0.01f, 0); on = q ? 2 : 1; } }
                if (on && o->who >= 0 && d > o->who) { const float xs = (o->view == HM_WINDOW ? -1 : 1) * (x0 + k * o->who) - o->wx; if (hm_in_sil(xs, h - o->el * o->who)) on = 0; }
            }
        }
        tk_fb[j][i] = on == 1 ? hm_sun[c] : on == 2 ? hm_rose[c] : T[c];
    }
}

/* ------------------------------------------------ the room itself, in day colours */
static void hm_floor(void) {
    for (int j = 0; j < TH; j++) { const float wy = hm_wy(j); if (wy <= 0) continue;
        const float f = (wy - hm_ey) / (0 - hm_ey), Z = hm_D * (1 - 1 / f);
        for (int i = 0; i < TW; i++) {
            const float X = hm_cx + (hm_wx(i) - hm_cx) / f + 200, b = X / 6.5f; const int k = (int)b; const float e = b - k, w = fmaxf(0.95f, fabsf(hm_wx(i) - hm_cx) / (f * -hm_ey) * 1.02f) / (6.5f * wd_z * f); const uint32_t h = tk_hash((uint32_t)(k * 71 + 5)); const float L = 34, z0 = Z + (h % 34), jn = z0 / L - floorf(z0 / L); const int pl = (int)floorf(z0 / L); const uint32_t g = tk_hash((uint32_t)(k * 131 + pl * 17 + 9));
            uint8_t c = g % 3 ? PAL_RAMP(RAMP_WOOD, 6) : PAL_PAINT(PAINT_CARAMEL, 2); if (e < w || jn * L < 0.9f * hm_D / (wd_z * f * f * -hm_ey)) c = PAL_RAMP(RAMP_WOOD, 5); tk_fb[j][i] = c;
        } }
}
static void hm_skirting(float x0, float x1) { wd_rect(x0, -3.4f, x1 - x0, 3.4f, PAL_WHITE, 0); wd_rect(x0, -3.5f, x1 - x0, 0.01f, PAL_RAMP(RAMP_BONE, 4), 0); wd_rect(x0, -2.4f, x1 - x0, 0.01f, PAL_RAMP(RAMP_BONE, 5), 0); wd_rect(x0, -0.4f, x1 - x0, 0.4f, PAL_RAMP(RAMP_BONE, 3), 0); }
/* the two side walls, where the camera is far enough back to see them */
static void hm_corners(float xl, float xr) {
    for (int q = 0; q < 2; q++) { const float x = q ? xr : xl; hm_quad(x, -70, 0, x, -70, 60, x, 0, 60, x, 0, 0, HM_SIDE, 0); hm_quad(x, -3.4f, 0, x, -3.4f, 60, x, 0, 60, x, 0, 0, PAL_RAMP(RAMP_BONE, 7), PAL_RAMP(RAMP_BONE, 4)); wd_line(x, -70, x + 0.01f, 0, 0.01f, PAL_RAMP(RAMP_BONE, 3)); }
}
static void hm_nail(void) { wd_line(HM_NAILX + 0.9f, HM_NAILY + 0.7f, HM_NAILX + 1.5f, HM_NAILY + 1.15f, 0.5f, PAL_RAMP(RAMP_BONE, 4)); wd_line(HM_NAILX, HM_NAILY, HM_NAILX + 0.5f, HM_NAILY + 0.35f, 0.6f, PAL_PAINT(PAINT_SILVER, 0)); wd_blob_ol(HM_NAILX, HM_NAILY, 0.62f, 0.62f, 0, PAL_PAINT(PAINT_SILVER, 1), INK, WB_OUT); wd_blob(HM_NAILX - 0.2f, HM_NAILY - 0.22f, 0.2f, 0.2f, 0, PAL_WHITE, 0); }
/* what can be seen through the open door: the sun is only just up, and it stands right behind whoever stands there */
static void hm_dawn(float t, float day) {
    static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep);
    const int x0 = (int)floorf(wd_sx(-HM_W / 2 - 3)), x1 = (int)ceilf(wd_sx(HM_W / 2 + 3)), y0 = (int)floorf(wd_sy(-HM_H - 3)), y1 = (int)wd_sy(-11); const uint8_t A[4] = { PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6), PAL_PAINT(PAINT_LEMON, 2) }, N[4] = { PAL_RAMP(RAMP_SKY, 6), PAL_RAMP(RAMP_SKY, 7), PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_RAMP(RAMP_PEACH, 7) };
    tk_vgrad(x0, y0, x1 - x0, y1 - y0, day > 0.5f ? N : A, 4);
    if (day < 0.5f) { nf_halo(1, -19, 5, 13, PAL_RAMP(RAMP_PEACH, 7), 1); wd_blob(1, -19, 6.0f, 6.0f, 0, PAL_WHITE, 0); }
    for (int k = 0; k < 4; k++) { const float x = -15 + k * 10.5f, c = (k * 5) % 3; wd_blob(x, -9, 9, 5.0f + c, 0, day > 0.5f ? PAL_RAMP(RAMP_GRASS, 7) : PAL_RAMP(RAMP_PASTEL_PINK, 5), 0); }
    for (int k = 0; k < 2; k++) { const float x = -11.5f + k * 20; wd_rect(x, -15.5f, 6, 5, day > 0.5f ? PAL_UI_CREAM : PAL_RAMP(RAMP_PASTEL_PINK, 6), 0); wd_tri(x - 1.2f, -15.3f, x + 7.2f, -15.3f, x + 3, -19.5f, day > 0.5f ? PAL_PAINT(PAINT_ROSE, 1) : PAL_RAMP(RAMP_PASTEL_PINK, 4)); }
    wd_rect(-20, -11, 40, 13, day > 0.5f ? PAL_RAMP(RAMP_GRASS, 6) : PAL_RAMP(RAMP_GRASS, 5), 0); wd_quad(-2.5f, -11, 2.5f, -11, 12, 1, -12, 1, day > 0.5f ? PAL_RAMP(RAMP_PEACH, 7) : PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int k = 0; k < 9; k++) { const float x = -15.5f + k * 3.6f; if (fabsf(x + 1) < 4) continue; wd_rect(x, -13.6f, 1.5f, 6.4f, PAL_WHITE, 0); wd_tri(x, -13.5f, x + 1.5f, -13.5f, x + 0.75f, -14.9f, PAL_WHITE); } for (int q = -1; q <= 1; q += 2) for (int k = 0; k < 2; k++) wd_rect(q > 0 ? 3.2f : -16, -12.2f + k * 2.7f, 12, 0.7f, PAL_WHITE, 0);
    for (int k = 0; k < 7; k++) { const uint32_t h = tk_hash((uint32_t)(k * 77 + 3)); const float x = (k & 1 ? 9.0f : -13.0f) + (h % 50) * 0.1f, y = -5.5f + (h >> 7) % 50 * 0.1f; static const uint8_t F[3] = { PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_LEMON, 1), PAL_WHITE }; wd_line(x, y, x + 0.01f, y + 1.8f, 0.01f, PAL_RAMP(RAMP_GRASS, 3)); wd_blob(x + 0.15f * sinf(t * 1.3f + k), y, 0.8f, 0.7f, 0, F[k % 3], 0); }
    for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const float x = hm_wx(i), y = hm_wy(j); if (!(x >= -HM_W / 2 && x < HM_W / 2 && y >= -HM_H && y < 0)) tk_fb[j][i] = keep[j][i]; }
}
static void hm_frame(const uint8_t *T) {                               /* round the door: white wood */
    const uint8_t w = T[PAL_WHITE], d = T[PAL_RAMP(RAMP_BONE, 5)], k = T[PAL_RAMP(RAMP_BONE, 3)]; const float a = HM_W / 2;
    for (int q = 0; q < 2; q++) { const float x = q ? a : -a - 3.4f; wd_rect(x, -HM_H - 3.4f, 3.4f, HM_H + 3.4f, w, INK); wd_rect(x + 1.2f, -HM_H - 1.4f, 0.01f, HM_H + 1.2f, d, 0); wd_rect(x + 2.2f, -HM_H - 1.4f, 0.01f, HM_H + 1.2f, d, 0); }
    wd_rect(-a - 4.2f, -HM_H - 4.0f, HM_W + 8.4f, 4.0f, w, INK); wd_rect(-a - 3.6f, -HM_H - 1.4f, HM_W + 7.2f, 0.01f, k, 0);
}
/* ------------------------------------------------ through the window: the other way, where the sun is shining to. The first sun is on the Wall */
static void hm_far(float t, float x0, float y0, float x1, float y1, float day) {
    const uint8_t A[4] = { PAL_RAMP(RAMP_SKY, 7), PAL_PAINT(PAINT_LAVENDER, 2), PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_RAMP(RAMP_PEACH, 6) }, N[4] = { PAL_RAMP(RAMP_SKY, 6), PAL_RAMP(RAMP_SKY, 7), PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_RAMP(RAMP_PEACH, 7) }; const float hz = y1 - 8.2f; const int nn = day > 0.5f;
    const int X0 = (int)wd_sx(x0), X1 = (int)wd_sx(x1), Y0 = (int)wd_sy(y0), Y1 = (int)wd_sy(hz); tk_vgrad(X0, Y0, X1 - X0, Y1 - Y0 + 2, nn ? N : A, 4);
    for (int k = 0; k < 3; k++) { const float x = x0 + 5 + k * 15.5f + 0.25f * t, y = y0 + 4.5f + (k * 5) % 7; for (int q = 0; q < 4; q++) wd_blob(x + q * 2.1f, y - (q == 1 || q == 2 ? 0.6f : 0), 1.9f, 0.9f, 0, nn ? PAL_WHITE : PAL_RAMP(RAMP_PASTEL_PINK, 7), 0); }
    /* the Wall: right across, a long way off. The sun gets there first */
    { const float y = hz - 3.0f; const uint8_t c = PAL_RAMP(RAMP_PEACH, 6), l = PAL_RAMP(RAMP_PEACH, 7), d = PAL_RAMP(RAMP_PEACH, 5), o = PAL_RAMP(RAMP_PEACH, 4);
      for (float x = x0 - 0.2f; x < x1; x += 1.25f) { wd_rect(x - 0.14f, y - 1.0f, 1.0f, 1.2f, o, 0); wd_rect(x, y - 0.86f, 0.72f, 1.1f, c, 0); } wd_rect(x0, y - 0.14f, x1 - x0, 0.14f, o, 0); wd_rect(x0, y, x1 - x0, 4.5f, c, 0); wd_rect(x0, y, x1 - x0, 0.5f, l, 0);
      for (int r = 0; r < 3; r++) for (int k = 0; k < 30; k++) { const uint32_t h = tk_hash((uint32_t)(r * 41 + k * 7 + 300)); const float x = x0 + k * 1.7f + (r & 1) * 0.8f; if (h % 5 < 2 && x < x1 - 1) wd_rect(x, y + 1.1f + r * 0.8f, 0.9f, 0.01f, d, 0); } }
    /* in front of it the mist, and our own roofs coming out of it */
    { const uint8_t m0 = nn ? PAL_RAMP(RAMP_GRASS, 7) : PAL_PAINT(PAINT_LAVENDER, 2), m1 = nn ? PAL_RAMP(RAMP_MINT, 7) : PAL_RAMP(RAMP_PASTEL_PINK, 6), m2 = nn ? PAL_RAMP(RAMP_MINT, 6) : PAL_RAMP(RAMP_PASTEL_PINK, 7);
      for (int k = 0; k < 9; k++) wd_blob(x0 + k * 5.6f, hz + 2.0f, 4.6f, 1.9f + (k * 5) % 3 * 0.5f, 0, m0, 0);
      static const float RX[6] = { 0.05f, 0.262f, 0.35f, 0.60f, 0.79f, 0.93f }; for (int k = 0; k < 6; k++) { const float x = x0 + RX[k] * (x1 - x0), y = hz + 2.5f + (k * 5) % 3 * 0.3f, w = 2.0f; static const uint8_t R[3] = { PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_TANGERINE, 1), PAL_PAINT(PAINT_LAVENDER, 0) }; wd_rect(x, y - 1.5f, w, 2.2f, PAL_UI_CREAM, 0); wd_tri(x - 0.5f, y - 1.4f, x + w + 0.5f, y - 1.4f, x + w * 0.5f, y - 2.9f, R[k % 3]); wd_rect(x + 0.75f, y - 0.9f, 0.5f, 0.5f, PAL_PAINT(PAINT_HONEY, 2), 0); }
      wd_rect(x0, hz + 3.1f, x1 - x0, 9, m1, 0); for (int k = 0; k < 8; k++) wd_blob(x0 + 1 + k * 6.2f, hz + 3.3f, 4.4f, 1.1f + (k * 3) % 4 * 0.25f, 0, m1, 0);
      for (int k = 0; k < 7; k++) wd_blob(x0 - 1 + k * 7.5f + 0.18f * t, hz + 6.6f, 5.6f, 1.3f + (k * 3) % 4 * 0.3f, 0, m2, 0);
      wd_rect(x0, hz + 6.8f, x1 - x0, 6, m2, 0); }
}
#define HM_WHW 21.0f                                                   /* half the window's width */
#define HM_WTOP (-46.0f)
/* the window. mode 1 = everything but what is behind it, for the light; 2 = what is behind it, and the bars once more */
static void hm_window(float t, float day, const uint8_t *T) {
    const float a = HM_WX - HM_WHW, b = HM_WX + HM_WHW, y1 = HM_SILL - 1.2f; const uint8_t w = T[PAL_WHITE], d = T[PAL_RAMP(RAMP_BONE, 5)];
    { static uint8_t keep[TH][TW]; memcpy(keep, tk_fb, sizeof keep); hm_far(t, a, HM_WTOP, b, y1, day); for (int j = 0; j < TH; j++) for (int i = 0; i < TW; i++) { const float x = hm_wx(i), y = hm_wy(j); if (!(x >= a && x < b && y >= HM_WTOP && y < y1)) tk_fb[j][i] = keep[j][i]; } }
    wd_rect(a - 3, HM_WTOP - 3, 3, y1 - HM_WTOP + 3, w, INK); wd_rect(b, HM_WTOP - 3, 3, y1 - HM_WTOP + 3, w, INK); wd_rect(a - 3.6f, HM_WTOP - 3.6f, b - a + 7.2f, 3.6f, w, INK); wd_rect(a - 3, HM_WTOP - 1.2f, b - a + 6, 0.01f, d, 0);
    { const uint8_t o = wd_z > 2.6f ? INK : 0, e = T[PAL_RAMP(RAMP_BONE, 3)]; wd_rect(a, -37.5f, b - a, 1.4f, w, o); wd_rect(HM_WX - 0.8f, HM_WTOP, 1.6f, y1 - HM_WTOP, w, o); if (o) wd_rect(HM_WX - 0.4f, -37.5f + 1.5f / wd_z, 0.8f, 1.4f - 2.5f / wd_z, w, 0); else { wd_rect(HM_WX + 0.8f, HM_WTOP, 0.01f, y1 - HM_WTOP, e, 0); wd_rect(a, -36.1f, b - a, 0.01f, e, 0); } }
}
static void hm_sill(const uint8_t *T) {                                /* a deep one: its top, then its front */
    const float a = HM_WX - HM_WHW - 5, b = HM_WX + HM_WHW + 5, y = HM_SILL - 1.4f; wd_quad(a + 1.2f, y, b - 1.2f, y, b, HM_SILL + 1.0f, a, HM_SILL + 1.0f, T[PAL_RAMP(RAMP_BONE, 7)], INK); wd_rect(a, HM_SILL + 1.0f, b - a, 1.9f, T[PAL_WHITE], INK); wd_rect(a + 0.5f, HM_SILL + 2.3f, b - a - 1, 0.01f, T[PAL_RAMP(RAMP_BONE, 5)], 0);
}
static void hm_crate(float X, float Z) {                               /* it came with the house */
    float x, y; const float s = hm_at(X, 0, Z, &x, &y); const uint8_t c = PAL_RAMP(RAMP_WOOD, 5), l = PAL_RAMP(RAMP_WOOD, 6), d = PAL_RAMP(RAMP_WOOD, 3);
    wd_quad(x - 9 * s, y - 15 * s, x + 9 * s, y - 15 * s, x + 7.6f * s, y - 17.6f * s, x - 7.6f * s, y - 17.6f * s, l, INK); wd_rect(x - 9 * s, y - 15 * s, 18 * s, 15 * s, d, INK);
    for (int k = 0; k < 3; k++) { wd_rect(x - 8.4f * s, y - (14.4f - k * 4.8f) * s, 16.8f * s, 4.1f * s, c, 0); wd_rect(x - 8.4f * s, y - (14.4f - k * 4.8f) * s, 16.8f * s, 0.01f, l, 0); }
    for (int q = -1; q <= 1; q += 2) { wd_rect(x + (q * 7.6f - 1.3f) * s, y - 15 * s, 2.6f * s, 15 * s, l, INK); for (int k = 0; k < 3; k++) wd_blob(x + q * 7.6f * s, y - (12.4f - k * 4.9f) * s, 0.4f * s, 0.4f * s, 0, INK, 0); }
    { const float ax = x - 1.9f * s, ay = y - 7.0f * s; wd_line(ax, ay - 4 * s, ax + 0.01f, ay + 1.0f * s, 0.9f * s, d); wd_tri(ax - 1.9f * s, ay + 0.6f * s, ax + 1.9f * s, ay + 0.6f * s, ax, ay + 3.4f * s, d); sp_tiny((int)wd_sx(x + 0.8f * s), (int)wd_sy(ay - 1.6f * s), "UP", d); }      /* this way up */
}

/* ------------------------------------------------ what Sunny brought: the tea towel, and in it the two halves of a shell (they were picked up in SC34) */
static void hm_bundle(float x, float y, float s, float a) {            /* tied up by its corners. (x, y) = the knot */
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t r = PAL_PAINT(PAINT_ROSE, 1), w = PAL_WHITE;
#define BU(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_blob_ol(BU(0, 3.3f), 3.4f * s, 2.9f * s, a, w, INK, WB_OUT | WB_SHADE); for (int k = -1; k <= 1; k++) wd_line(BU(k * 1.5f, 1.0f), BU(k * 2.0f, 5.2f), 0.55f * s, r); wd_line(BU(-2.6f, 4.3f), BU(2.6f, 4.31f), 0.45f * s, r);
    for (int q = -1; q <= 1; q += 2) { wd_tri(BU(q * 0.2f, 0.9f), BU(q * 2.7f, -1.9f), BU(q * 2.9f, 0.3f), w); wd_line(BU(q * 0.2f, 0.9f), BU(q * 2.7f, -1.9f), 0.01f, INK); wd_line(BU(q * 2.7f, -1.9f), BU(q * 2.9f, 0.3f), 0.01f, INK); wd_line(BU(q * 2.9f, 0.3f), BU(q * 0.2f, 0.9f), 0.01f, INK); } wd_blob_ol(BU(0, 0.6f), 0.95f * s, 0.8f * s, a, w, INK, WB_OUT);
#undef BU
}
/* spread out on the sill. u 0..1 = how far */
static void hm_towel(float cx, float u) {
    const float a = lerp(3.2f, 10.2f, u), b = lerp(0.2f, 4.4f, fmaxf(0, u * 1.5f - 0.5f)), y0 = HM_SILL - 0.9f, y1 = HM_SILL + 1.0f; const uint8_t w = PAL_WHITE, r = PAL_PAINT(PAINT_ROSE, 2), g = PAL_GRAY_L;
    wd_quad(cx - a + 0.7f, y0, cx + a - 0.7f, y0, cx + a, y1, cx - a, y1, w, INK);
    const int n = 24; for (int k = 0; k < n; k++) { const float v0 = -1 + 2.0f * k / n, v1 = -1 + 2.0f * (k + 1) / n, h0 = b * (1 - 0.05f * sinf(v0 * 9)), h1 = b * (1 - 0.05f * sinf(v1 * 9)); wd_quad(cx + v0 * a, y1, cx + v1 * a, y1, cx + v1 * a * 0.99f, y1 + h1, cx + v0 * a * 0.99f, y1 + h0, (k + 1) % 6 == 0 ? g : w, 0); wd_line(cx + v0 * a * 0.99f, y1 + h0, cx + v1 * a * 0.99f, y1 + h1 + 0.01f, 0.01f, INK); if (b > 2) { wd_line(cx + v0 * a * 0.99f, y1 + h0 - 1.0f, cx + v1 * a * 0.99f, y1 + h1 - 1.01f, 0.35f, r); } }
    for (int q = -1; q <= 1; q += 2) { wd_line(cx + q * a, y1, cx + q * a * 0.99f, y1 + b, 0.01f, INK); for (int k = 0; k < 2; k++) { const float x = cx + q * a * (0.90f - 0.10f * k); wd_line(x - q * 0.5f, y0 + 0.15f, x, y1, 0.35f, r); wd_line(x, y1, x - q * 0.06f, y1 + b - 0.2f, 0.35f, r); } }
    wd_line(cx - a, y1, cx + a, y1 + 0.01f, 0.01f, g);
}
/* half an eggshell. (x, y) = where it stands, a = how far it rocks. part 0 = all of it, 1 = only the front, over whoever sits in it */
static int hm_cup(float u, float h) {
    if (h < 0 || fabsf(u) > 4.3f) return 0;
    const float q = 1 - u * u / (4.3f * 4.3f), e = sqrtf(q > 0 ? q : 0), k = (4.2f - h) / 4.25f; if (h < 4.2f && fabsf(u) > 4.3f * sqrtf(fmaxf(0, 1 - k * k))) return 0;
    const float z = u / 2.15f + 20.25f, t = fabsf(z - floorf(z) - 0.5f) * 4 - 1, z2 = u / 1.9f + 20.6f, t2 = fabsf(z2 - floorf(z2) - 0.5f) * 4 - 1; if (h < 4.25f - 0.85f * e + 0.55f * t) return 1; return h < 4.25f + 0.75f * e + 0.5f * t2 ? 2 : 0;
}
static void hm_shell(float x, float y, float s, float a, int part) {
    const float c = cosf(a), d = sinf(a), px = 1 / (wd_z * s); const int x0 = (int)wd_sx(x - 6 * s), x1 = (int)wd_sx(x + 6 * s), y0 = (int)wd_sy(y - 7 * s), y1 = (int)wd_sy(y + 1.5f * s);
    for (int j = y0 < 0 ? 0 : y0; j <= y1 && j < TH; j++) for (int i = x0 < 0 ? 0 : x0; i <= x1 && i < TW; i++) {
        const float X = (hm_wx(i) - x) / s, Y = (hm_wy(j) - y) / s, u = X * c + Y * d, h = X * d - Y * c; const int q = hm_cup(u, h); if (!q || (part && q != 1)) continue;
        const int out = !hm_cup(u - px, h) || !hm_cup(u + px, h) || !hm_cup(u, h - px) || !hm_cup(u, h + px), rim = q == 1 && hm_cup(u, h + px) == 2; uint8_t k;
        if (q == 2) k = u > 2.2f && h > 3.6f ? PAL_PAINT(PAINT_BONE, 1) : h > 4.3f ? PAL_RAMP(RAMP_BONE, 4) : PAL_RAMP(RAMP_BONE, 3);
        else { const float w = u / 4.3f; k = w > 0.52f - 0.10f * h ? PAL_PAINT(PAINT_BONE, 1) : w < -0.5f && h > 1.4f ? PAL_WHITE : PAL_PAINT(PAINT_BONE, 2); static const float S[5][3] = { { -1.5f, 2.0f, 0.85f }, { 1.5f, 1.3f, 0.65f }, { 0.6f, 2.9f, 0.45f }, { -2.9f, 3.1f, 0.4f }, { 2.9f, 2.7f, 0.5f } }; for (int n = 0; n < 5; n++) { const float e = u - S[n][0], f = h - S[n][1]; if (e * e + f * f < S[n][2] * S[n][2]) k = n & 1 ? PAL_PAINT(PAINT_ROSE, 2) : PAL_PAINT(PAINT_MINT, 2); } }
        tk_fb[j][i] = out ? INK : rim ? PAL_PAINT(PAINT_BONE, 0) : k;
    }
}
/* ------------------------------------------------ what Nana brings. Her other dish, the same as the one the pie was in (bake_set.h); a napkin; and a cookie that somebody forgot in the oven */
static void hm_cookie(float x, float y, float rx, float ry, int big) {
    const uint8_t k = PAL_PAINT(PAINT_JET, 1), d = PAL_PAINT(PAINT_CHOCOLATE, 0), e = PAL_RAMP(RAMP_STONE, 2); wd_blob_ol(x, y, rx, ry, 0, k, INK, WB_OUT); for (int n = 0; n < 9; n++) { const float a = n * 0.698f + 0.3f; wd_blob(x + rx * 0.88f * cosf(a), y + ry * 0.88f * sinf(a), rx * 0.20f, ry * 0.20f, 0, k, 0); } wd_blob(x - rx * 0.10f, y - ry * 0.12f, rx * 0.74f, ry * 0.70f, 0, d, 0); wd_blob(x + rx * 0.06f, y + ry * 0.08f, rx * 0.66f, ry * 0.60f, 0, k, 0);
    if (big) { static const float C[6][2] = { { -0.42f, -0.30f }, { 0.20f, -0.46f }, { 0.48f, 0.02f }, { -0.10f, 0.12f }, { -0.50f, 0.28f }, { 0.22f, 0.50f } }; for (int n = 0; n < 6; n++) { const float X = x + C[n][0] * rx, Y = y + C[n][1] * ry; wd_blob(X, Y, rx * 0.15f, ry * 0.14f, 0, e, 0); wd_blob(X - rx * 0.04f, Y - ry * 0.05f, rx * 0.06f, ry * 0.05f, 0, PAL_RAMP(RAMP_STONE, 4), 0); } wd_line(x - rx * 0.30f, y - ry * 0.02f, x + rx * 0.10f, y - ry * 0.22f, rx * 0.05f, e); wd_line(x + rx * 0.02f, y + ry * 0.34f, x + rx * 0.44f, y + ry * 0.26f, rx * 0.05f, e); }
}
static void hm_dish(float x, float y, float s, float a, float in) {     /* from the side and a little from above; (x, y) = the middle of its foot. in = how far we see into it */
    const float c = cosf(a) * s, d = sinf(a) * s; const uint8_t l = PAL_PAINT(PAINT_SKY, 2), m = PAL_PAINT(PAINT_SKY, 1), k = PAL_PAINT(PAINT_SKY, 0);
#define DI(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    wd_blob_ol(DI(0, -3.3f), 7.2f * s, 2.3f * in * s, a, m, INK, WB_OUT); wd_blob(DI(0, -2.9f), 6.3f * s, 1.7f * in * s, a, k, 0); wd_blob(DI(0, -2.6f), 5.4f * s, 1.3f * in * s, a, m, 0); if (in > 0.5f) hm_cookie(DI(0, -3.0f), 2.3f * s, 1.0f * in * s, 0);
    wd_quad(DI(-7.0f, -3.1f), DI(7.0f, -3.1f), DI(5.4f, 0), DI(-5.4f, 0), l, INK); wd_quad(DI(2.6f, -2.9f), DI(6.5f, -2.9f), DI(5.0f, -0.2f), DI(2.4f, -0.2f), m, 0); wd_line(DI(-6.6f, -2.7f), DI(1.8f, -2.7f), 0.55f * s, PAL_WHITE);
#undef DI
}
static void hm_dish_arm(float x, float y, float s, float a) { const float c = cosf(a) * s, d = sinf(a) * s; wd_blob_ol(x, y, 6.9f * s, 3.4f * s, a, PAL_PAINT(PAINT_SKY, 2), INK, WB_OUT); wd_blob_ol(x + 0.9f * d, y - 0.9f * c, 5.2f * s, 2.3f * s, a, PAL_PAINT(PAINT_SKY, 1), PAL_PAINT(PAINT_SKY, 0), WB_OUT); wd_line(x - 4.6f * c - 1.6f * -d, y - 4.6f * d + 1.6f * c, x + 1.5f * c + 2.6f * -d, y + 1.5f * d + 2.6f * c, 0.5f * s, PAL_WHITE); }      /* under an arm: we see what it stands on */
static void hm_napkin(float x, float y, float s, int n) {               /* on a paw that is under it. (x, y) = the middle of the cloth; n = how many muffins are still there. The rose one goes first */
    const uint8_t w = PAL_WHITE, r = PAL_PAINT(PAINT_ROSE, 2); if (n > 1) bk_muffin(x + 2.5f * s, y + 0.1f * s, 1.18f * s, 1, 0, 0); if (n > 0) bk_muffin(x - 2.5f * s, y + 0.1f * s, 1.18f * s, 2, 0, 0);
    wd_quad(x - 5.4f * s, y - 0.4f * s, x + 5.4f * s, y - 0.4f * s, x + 4.6f * s, y + 0.9f * s, x - 4.6f * s, y + 0.9f * s, w, INK); wd_tri(x - 5.2f * s, y + 0.6f * s, x - 2.2f * s, y + 0.8f * s, x - 4.0f * s, y + 3.3f * s, w); wd_tri(x + 5.2f * s, y + 0.6f * s, x + 2.2f * s, y + 0.8f * s, x + 4.0f * s, y + 3.3f * s, w); for (int q = -1; q <= 1; q += 2) { wd_line(x + q * 5.3f * s, y + 0.5f * s, x + q * 4.0f * s, y + 3.3f * s, 0.01f, INK); wd_line(x + q * 4.0f * s, y + 3.3f * s, x + q * 2.2f * s, y + 0.9f * s, 0.01f, INK); wd_line(x + q * 4.8f * s, y + 1.0f * s, x + q * 4.0f * s, y + 2.5f * s, 0.01f, r); } wd_line(x - 4.6f * s, y + 0.3f * s, x + 4.6f * s, y + 0.31f * s, 0.01f, r);
}
#endif
