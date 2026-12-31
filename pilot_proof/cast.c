#include "cast.h"
#include "wd.h"
#include "tk.h"
#include <math.h>

#define INK PAL_PAINT(PAINT_JET, 1)

/* Keep older pilot puppets' published hand anchors, while drawing one
 * continuous tapered sleeve. A fixed bend direction avoids elbow flips. */
static void cast_arm(float sx,float sy,float hx,float hy,float s,int side,float width,uint8_t col) {
    float dx=hx-sx,dy=hy-sy,d=hypotf(dx,dy);
    float b=fminf(1.45f*s,d*0.25f),ex=(sx+hx)*0.5f,ey=(sy+hy)*0.5f;
    if(d>0.0001f){ex-=dy/d*b*side;ey+=dx/d*b*side;}
    float w=width*s, edge=fmaxf(0.34f*s,0.55f/wd_z);
    wd_line(sx,sy,ex,ey,w,INK);wd_line(ex,ey,hx,hy,w*0.86f,INK);
    wd_line(sx,sy,ex,ey,fmaxf(s,w-2*edge),col);
    wd_line(ex,ey,hx,hy,fmaxf(s,w*0.86f-2*edge),col);
    if(wd_z*s>=2.4f)wd_line(ex+dx*0.10f,ey+dy*0.10f+0.65f*s,hx-dx*0.15f,hy-dy*0.15f+0.65f*s,0.55f*s,wd_dk(col));
}
static void cast_palm(float x,float y,float dx,float dy,float s,int side,uint8_t col) {
    float a=atan2f(dy,dx),nx=-sinf(a)*side,ny=cosf(a)*side;
    if(wd_z*s>=2.0f)wd_blob_ol(x+nx*1.55f*s,y+ny*1.55f*s,1.25f*s,0.95f*s,a,col,INK,WB_OUT);
    wd_blob_ol(x,y,2.5f*s,2.2f*s,a,col,INK,WB_OUT|WB_SHADE);
    if(wd_z*s>=3.3f)wd_line(x+cosf(a)*1.85f*s,y+sinf(a)*1.85f*s,x+cosf(a)*1.05f*s,y+sinf(a)*1.05f*s,0.3f*s,wd_dk(col));
}

float sunny_hand_x, sunny_hand_y;
void sunny_default(Sunny *u, float x, float y, float s, float t) {
    *u = (Sunny){ .x = x, .y = y, .s = s, .t = t, .flip = 1, .ears = 1, .squash = 1, .suitcase = 1 };
}
void sunny_draw(const Sunny *u) {
    float s = u->s, x = u->x, y = u->y, sq = u->squash * (1 + 0.02f * sinf(u->t * 0.15f));
    uint8_t fur = PAL_PAINT(PAINT_BONE, 2), furd = PAL_PAINT(PAINT_BONE, 1), cl = PAL_PAINT(PAINT_SKY, 1);
    if (u->suitcase) {   /* suitcase at the side, stickers and all */
        float sx = x - 9 * s * u->flip;
        wd_rect(sx - 5 * s, y - 9 * s, 10 * s, 9 * s, PAL_PAINT(PAINT_CARAMEL, 1), INK);
        wd_rect(sx - 5 * s, y - 6 * s, 10 * s, 1.2f * s, PAL_PAINT(PAINT_CARAMEL, 0), 0);
        wd_blob(sx + 2 * s, y - 3 * s, 1.6f * s, 1.6f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
        wd_tube(sx - 2 * s, y - 9 * s, sx + 2 * s, y - 9 * s, 0.6f * s, 0.6f * s, INK, PAL_PAINT(PAINT_CHOCOLATE, 1), PAL_PAINT(PAINT_CHOCOLATE, 2), PAL_PAINT(PAINT_CHOCOLATE, 2));
    }
    /* feet, body (a little blue jacket) */
    for (int k = -1; k <= 1; k += 2) wd_blob_ol(x + k * 3 * s, y - 1 * s, 3 * s, 1.6f * s, 0, fur, INK, 0);
    wd_blob_ol(x, y - 9 * s * sq, 7 * s, 8 * s * sq, 0, cl, INK, WB_SHADE);
    wd_blob(x, y - 8 * s * sq, 3 * s, 5 * s * sq, 0, fur, 0);
    /* head */
    float hy = y - 23 * s * sq;
    /* ears: up and alert, or drooping */
    for (int k = -1; k <= 1; k += 2) {
        float a = -1.5708f + k * (0.18f + (1 - u->ears) * 1.1f) + 0.05f * sinf(u->t * 0.11f + k);
        float bx = x + k * 3.5f * s, by = hy - 6 * s;
        float ex = bx + cosf(a) * 13 * s, ey = by + sinf(a) * 13 * s;
        wd_plush(bx, by, ex, ey, 2.8f * s, INK, fur);
        wd_line(bx + (ex - bx) * 0.2f, by + (ey - by) * 0.2f, bx + (ex - bx) * 0.8f, by + (ey - by) * 0.8f, 1.4f * s, PAL_PAINT(PAINT_ROSE, 2));
    }
    wd_blob_ol(x, hy, 10.5f * s, 9.5f * s, 0, fur, INK, WB_SHADE);
    /* eyes: big, they notice everything */
    for (int k = -1; k <= 1; k += 2) {
        float ex = x + k * 3.6f * s + u->flip * 0.8f * s, ey = hy - 0.5f * s;
        if (u->blink > 0.5f) { wd_line(ex - 1.8f * s, ey, ex + 1.8f * s, ey, 0.7f * s, INK); continue; }
        wd_blob(ex, ey, 2.2f * s, 2.8f * s, 0, INK, 0);
        wd_blob(ex + u->look_x * 0.8f * s - 0.6f * s, ey - 1 * s + u->look_y * 0.6f * s, 0.8f * s, 0.9f * s, 0, PAL_WHITE, 0);
    }
    wd_blob(x + u->flip * 0.8f * s, hy + 3 * s, 1.0f * s, 0.7f * s, 0, PAL_PAINT(PAINT_ROSE, 1), 0);
    for (int k = -1; k <= 1; k += 2) wd_blob(x + k * 6 * s, hy + 2.5f * s, 1.6f * s, 0.9f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
    /* arms; the near one raises the soggy page */
    float shx = x + 6 * s, shy = y - 13 * s * sq;
    float a = u->page > 0 ? -1.5708f * u->page - 0.3f : 1.3f;
    float hx = shx + cosf(a) * 6.5f * s, hyy = shy + sinf(a) * 6.5f * s;
    wd_plush(x - 6 * s, shy, x - 7 * s, shy + 5 * s, 2.4f * s, INK, cl);
    wd_blob_ol(x - 7 * s, shy + 5.5f * s, 2.2f * s, 2.2f * s, 0, fur, INK, WB_SHADE);
    wd_plush(shx, shy, hx, hyy, 2.4f * s, INK, cl);
    wd_blob_ol(hx, hyy, 2 * s, 2 * s, 0, fur, INK, 0);
    sunny_hand_x = hx; sunny_hand_y = hyy;
    if (u->page > 0 && !u->no_page) {   /* page one: wet, sagging, dripping */
        float px = hx + 1 * s, py = hyy - 7 * s;
        wd_quad(px - 6 * s, py - 6 * s, px + 6 * s, py - 6.5f * s, px + 5 * s, py + 7 * s, px - 6.5f * s, py + 6 * s, PAL_WHITE, PAL_PAINT(PAINT_SKY, 0));
        for (int k = 0; k < 4; k++) wd_line(px - 4 * s, py - 3 * s + k * 2.6f * s, px + 3.5f * s, py - 3 * s + k * 2.6f * s, 0.5f * s, PAL_PAINT(PAINT_SKY, 1));
        float dr = fmodf(u->t * 0.6f, 14);
        wd_blob(px + 3 * s, py + 7 * s + dr * s, 0.7f * s, 1.0f * s, 0, PAL_PAINT(PAINT_SKY, 1), 0);
    }
}

/* ---------------------------------------------------------------- Bonejangles
 * 2026-12: a lean from the pelvis, legs with knees, a loose skull, ribs and mallets that can rattle, close-up
 * detail by zoom, and the acting layer (bones_play, bones_play_held, bones_act_*). A Bones whose new fields
 * are all zero and who is drawn small is the old drawing (bones_lod = 0 switches the close-up detail off). */
float bones_hand_x[2], bones_hand_y[2], bones_mallet_x[2], bones_mallet_y[2], bones_skull_x, bones_skull_y, bones_jaw_x, bones_jaw_y;
float bones_clack_age = -1;
#ifndef CAST_LOD_DEFAULT
#define CAST_LOD_DEFAULT -1
#endif
int bones_lod = CAST_LOD_DEFAULT;
#define BPI 3.14159265f
static float bclamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float bmix(float a, float b, float u) { return a + (b - a) * u; }

void bones_default(Bones *b, float x, float y, float s, float t) {
    *b = (Bones){ .x = x, .y = y, .s = s, .t = t, .flip = 1, .squash = 1 };
}

/* the body above the pelvis leans as one piece; the skull sits loose on top of the spine */
static float g_bx, g_by, g_cl, g_sl, g_py, g_hd, g_kx, g_ky, g_kc, g_ks, g_kpy;
static int g_rot, g_krot;
static float BX(float lx, float ly) { return g_rot ? g_bx + lx * g_cl - (ly - g_py) * g_sl : g_bx + lx; }
static float BY(float lx, float ly) { return (g_rot ? g_by + g_py + lx * g_sl + (ly - g_py) * g_cl : g_by + ly) + g_hd; }
static void SK(float lx, float ly, float *X, float *Y) {
    if (g_krot) { float dx = lx, dy = ly - g_kpy; lx = dx * g_kc - dy * g_ks + g_kx; ly = g_kpy + dx * g_ks + dy * g_kc + g_ky; }
    *X = BX(lx, ly); *Y = BY(lx, ly);
}
static void sk_blob(float lx, float ly, float rx, float ry, float rot, uint8_t c, uint8_t ol, int fl) {
    float X, Y; SK(lx, ly, &X, &Y); wd_blob_ol(X, Y, rx, ry, rot, c, ol, fl);
}
static void sk_line(float ax, float ay, float bx, float by, float w, uint8_t c) {
    float X0, Y0, X1, Y1; SK(ax, ay, &X0, &Y0); SK(bx, by, &X1, &Y1); wd_line(X0, Y0, X1, Y1, w, c);
}
static void sk_rect(float lx, float ly, float w, float h, uint8_t c, uint8_t ol) {
    float X[4], Y[4];
    if (!g_rot && !g_krot) { wd_rect(BX(lx, ly), BY(lx, ly), w, h, c, ol); return; }
    SK(lx, ly, &X[0], &Y[0]); SK(lx + w, ly, &X[1], &Y[1]); SK(lx + w, ly + h, &X[2], &Y[2]); SK(lx, ly + h, &X[3], &Y[3]);
    wd_quad(X[0], Y[0], X[1], Y[1], X[2], Y[2], X[3], Y[3], c, ol);
}

/* the hand without a mallet: one finger out, three curled, a thumb. Units: the finger is 6 long at s = 1 */
void bones_hand(float x, float y, float s, float a, float side, float *wx, float *wy) {
    const uint8_t bone = PAL_PAINT(PAINT_BONE, 2), boned = PAL_PAINT(PAINT_BONE, 0); const float c = cosf(a) * s, d = sinf(a) * s;
#define BH(u, v) x + (u) * c - (v) * side * d, y + (u) * d + (v) * side * c
    int big = s * wd_z > 3.2f;
    for (int k = 3; k >= 1; k--) { float v = 0.25f + k * 1.0f; wd_tube(BH(-6.4f, v), BH(-9.9f, 0.9f + k * 0.55f), 0.55f * s, 0.6f * s, INK, boned, bone, PAL_WHITE); }        /* the palm */
    wd_tube(BH(-6.3f, 0.3f), BH(-9.9f, 0.9f), 0.6f * s, 0.65f * s, INK, boned, bone, PAL_WHITE);
    for (int k = 3; k >= 1; k--) {                                       /* three fingers, curled in */
        float v = 0.25f + k * 1.0f; wd_tube(BH(-6.2f, v), BH(-4.3f + k * -0.25f, v + 0.35f), 0.55f * s, 0.5f * s, INK, boned, bone, PAL_WHITE); wd_tube(BH(-4.3f + k * -0.25f, v + 0.35f), BH(-5.7f + k * -0.2f, v + 1.0f), 0.5f * s, 0.42f * s, INK, boned, bone, bone);
        if (big) wd_blob_ol(BH(-6.3f, v), 0.62f * s, 0.62f * s, 0, bone, INK, WB_OUT);
    }
    wd_tube(BH(-9.0f, -0.2f), BH(-6.9f, -1.6f), 0.55f * s, 0.5f * s, INK, boned, bone, PAL_WHITE); wd_tube(BH(-6.9f, -1.6f), BH(-4.9f, -1.2f), 0.5f * s, 0.4f * s, INK, boned, bone, PAL_WHITE);      /* the thumb */
    wd_tube(BH(-6.3f, 0.2f), BH(-4.0f, 0.35f), 0.6f * s, 0.55f * s, INK, boned, bone, PAL_WHITE); wd_tube(BH(-4.0f, 0.35f), BH(-2.0f, 0.2f), 0.55f * s, 0.5f * s, INK, boned, bone, PAL_WHITE); wd_tube(BH(-2.0f, 0.2f), BH(-0.35f, 0), 0.5f * s, 0.34f * s, INK, boned, bone, PAL_WHITE);
    if (big) { wd_blob_ol(BH(-6.4f, 0.25f), 0.8f * s, 0.75f * s, 0, bone, INK, WB_OUT); wd_blob_ol(BH(-4.0f, 0.35f), 0.68f * s, 0.65f * s, 0, bone, INK, WB_OUT); wd_blob_ol(BH(-2.0f, 0.2f), 0.6f * s, 0.55f * s, 0, bone, INK, WB_OUT); }
    float X[1] = { x + -10.4f * c - 1.6f * side * d }, Y[1] = { y + -10.4f * d + 1.6f * side * c };
    wd_blob_ol(X[0], Y[0], 1.25f * s, 1.15f * s, a, bone, INK, WB_OUT); if (wx) *wx = X[0]; if (wy) *wy = Y[0];
#undef BH
}

void bones_draw(const Bones *b) {
    float s = b->s, x = b->x, y = b->y, sq = b->squash;
    float dir = b->flip >= 0 ? 1.0f : -1.0f;
    uint8_t bone = PAL_PAINT(PAINT_BONE, 2), boned = PAL_PAINT(PAINT_BONE, 0);
    float dt = bones_lod == 0 ? 0 : bones_lod > 0 ? 1 : bclamp((s * wd_z - 2.6f) / 0.9f, 0, 1);   /* close-up detail 0..1 */
    g_bx = x; g_by = y; g_hd = b->hip_dy * s; g_py = -15 * s * sq;
    g_rot = b->lean != 0; g_cl = cosf(b->lean); g_sl = sinf(b->lean);
    float ba = b->lean, ka = b->lean + b->skull_tilt;
    if (b->possess > 0) {   /* purple possession aura, flickering */
        for (int k = 0; k < 9; k++) {
            float a = k * 0.7f + b->t * 0.05f, r = (9 + 3 * sinf(b->t * 0.3f + k)) * s;
            if (b->aura_body) { wd_blob(BX(cosf(a) * r * 0.7f, -26 * s + sinf(a) * r * 1.4f), BY(cosf(a) * r * 0.7f, -26 * s + sinf(a) * r * 1.4f), 4 * s * b->possess, 4 * s * b->possess, 0, PAL_PAINT(PAINT_GRAPE, 1), 0); continue; }
            wd_blob(x + cosf(a) * r * 0.7f, y - 24 * s + sinf(a) * r * 1.4f, 4 * s * b->possess, 4 * s * b->possess, 0, PAL_PAINT(PAINT_GRAPE, 1), 0);
        }
    }
    /* legs */
    int walking = b->legL != 0 || b->legR != 0 || b->footL != 0 || b->footR != 0 || b->hip_dy != 0;
    for (int k = -1; k <= 1; k += 2) {
        if (!walking) {     /* standing: the old leg */
            wd_tube(x + k * 3 * s, y - 14 * s * sq, x + k * 3.5f * s, y - 1 * s, 1.1f * s, 1.0f * s, INK, boned, bone, PAL_WHITE);
            wd_blob_ol(x + k * 3.5f * s + 1.5f * s * dir, y - 0.5f * s, 2.6f * s, 1.2f * s, 0, PAL_PAINT(PAINT_JET, 2), INK, 0);
            if (dt > 0) {   /* close-up: a knee cap, a white spat on the shoe */
                wd_blob_ol(x + k * 3.25f * s, y - 7.5f * s * sq, 1.25f * s * dt, 1.25f * s * dt, 0, bone, INK, WB_OUT);
                if (dt > 0.4f) wd_line(x + k * 3.5f * s + 0.4f * s * dir, y - 1.4f * s, x + k * 3.5f * s + 2.6f * s * dir, y - 1.1f * s, 0.3f * s * dt, PAL_WHITE);
            }
            continue;
        }
        /* walking: the foot is where the gait put it; the knee bends toward the way he goes */
        float lg = k < 0 ? b->legL : b->legR, ft = k < 0 ? b->footL : b->footR;
        float hx = x + k * 3 * s, hy = y - 14 * s * sq + g_hd;
        float ax = x + k * 3.5f * s + lg * dir * s, ay = y - 1 * s - ft * s;
        float dx = ax - hx, dy = ay - hy, d = sqrtf(dx * dx + dy * dy), Lh = 6.52f * s;
        float kx = (hx + ax) * 0.5f, ky = (hy + ay) * 0.5f;
        if (d < 2 * Lh && d > 0.01f) { float bend = sqrtf(Lh * Lh - d * d * 0.25f); kx += dy / d * bend * dir; ky -= dx / d * bend * dir; }
        if (b->sit > 0) { kx = bmix(kx, x + k * 5.2f * s, b->sit); ky = bmix(ky, hy + 0.4f * s, b->sit); }      /* sitting: the thighs come toward us */
        wd_tube(hx, hy, kx, ky, 1.1f * s, 1.05f * s, INK, boned, bone, PAL_WHITE);
        wd_tube(kx, ky, ax, ay, 1.05f * s, 1.0f * s, INK, boned, bone, PAL_WHITE);
        wd_blob_ol(kx, ky, 1.25f * s, 1.25f * s, 0, bone, INK, WB_OUT);
        wd_blob_ol(ax + 1.5f * s * dir, ay + 0.5f * s, 2.6f * s, 1.2f * s, bclamp(ft * 0.16f, 0, 0.7f) * dir, PAL_PAINT(PAINT_JET, 2), INK, 0);
        if (dt > 0.4f) wd_line(ax + 0.4f * s * dir, ay - 0.4f * s, ax + 2.6f * s * dir, ay - 0.1f * s, 0.3f * s * dt, PAL_WHITE);
    }
    wd_blob_ol(BX(0, -15 * s * sq), BY(0, -15 * s * sq), 5 * s, 2.5f * s, ba, bone, INK, 0);           /* pelvis */
    if (dt > 0) for (int k = -1; k <= 1; k += 2) wd_blob_ol(BX(k * 2.1f * s, -15 * s * sq), BY(k * 2.1f * s, -15 * s * sq), 1.1f * s * dt, 0.8f * s * dt, ba, boned, boned, 0);
    wd_tube(BX(0, -15 * s * sq), BY(0, -15 * s * sq), BX(0, -34 * s * sq), BY(0, -34 * s * sq), 1.0f * s, 1.0f * s, INK, boned, bone, bone);   /* spine */
    if (dt > 0.3f) for (int k = 0; k < 6; k++) {   /* close-up: the vertebrae, between the ribs */
        float vy = -(17.0f + k * 2.6f) * s * sq;
        wd_line(BX(-1.0f * s, vy), BY(-1.0f * s, vy), BX(1.0f * s, vy), BY(1.0f * s, vy), 0.3f * s * dt, boned);
    }
    /* the ribs: his xylophone, bars in rainbow order */
    static const uint8_t rc[6] = { PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_TANGERINE, 2), PAL_PAINT(PAINT_LEMON, 2), PAL_PAINT(PAINT_MINT, 2), PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_LAVENDER, 2) };
    int tgl = b->ribL ? b->ribL - 1 : 2, tgr = b->ribR ? b->ribR - 1 : 4;
    float rib_y[6], rib_w[6];
    for (int k = 0; k < 6; k++) {
        float ring = bclamp(b->ring[k], 0, 1);
        float ry = -(31 - (2.5f + (k - 2.5f) * (1 + b->rib_gap)) * 2.6f) * s * sq, w = (6.5f - fabsf(k - 2.5f) * 0.6f) * s;
        float rdx = b->rib_dx * s * ((k & 1) ? 1.0f : -0.7f) + ring * 0.35f * s * sinf(b->t * 2.6f + k * 2.0f);
        float rdy = ring * 0.3f * s * sinf(b->t * 3.1f + k);
        int hit = (k == tgl && b->hitL > 0.8f) || (k == tgr && b->hitR > 0.8f);
        float rr = (hit ? 1.25f : 1.0f) * s * (1 + 0.3f * ring);
        rib_y[k] = ry; rib_w[k] = w;
        wd_tube(BX(-w + rdx, ry + rdy), BY(-w + rdx, ry + rdy), BX(w + rdx, ry + rdy), BY(w + rdx, ry + rdy), rr, rr, INK, bone, ring > 0.55f ? PAL_WHITE : rc[k], PAL_WHITE);
        if (dt > 0) for (int q = -1; q <= 1; q += 2)    /* close-up: a pin at each end of the bar */
            wd_blob_ol(BX(q * (w - 0.9f * s) + rdx, ry + rdy), BY(q * (w - 0.9f * s) + rdx, ry + rdy), 0.4f * s * dt, 0.4f * s * dt, 0, PAL_GRAY, PAL_GRAY, 0);
        if (ring > 0.3f) for (int q = -1; q <= 1; q += 2) {   /* it rings: two little marks off each end */
            float mx = q * (w + 1.6f * s) + rdx;
            wd_line(BX(mx, ry - 1.0f * s), BY(mx, ry - 1.0f * s), BX(mx + q * 1.2f * s * ring, ry - 1.5f * s), BY(mx + q * 1.2f * s * ring, ry - 1.5f * s), 0.35f * s, rc[k]);
            wd_line(BX(mx, ry + 0.8f * s), BY(mx, ry + 0.8f * s), BX(mx + q * 1.2f * s * ring, ry + 1.2f * s), BY(mx + q * 1.2f * s * ring, ry + 1.2f * s), 0.35f * s, rc[k]);
        }
    }
    /* sunglasses-cool skull, bow tie, band cap */
    float hy = -41 * s * sq;
    g_krot = b->skull_dx != 0 || b->skull_dy != 0 || b->skull_tilt != 0;
    g_kx = b->skull_dx * s; g_ky = b->skull_dy * s; g_kc = cosf(b->skull_tilt); g_ks = sinf(b->skull_tilt); g_kpy = hy + 5.5f * s;
    wd_blob_ol(BX(0, -35 * s * sq), BY(0, -35 * s * sq), 2.4f * s, 1.3f * s, ba, PAL_PAINT(PAINT_CHERRY, 1), INK, 0);
    if (dt > 0) {   /* close-up: the knot and the folds of the bow tie */
        if (dt > 0.5f) for (int k = -1; k <= 1; k += 2) wd_line(BX(k * 0.7f * s, -35 * s * sq), BY(k * 0.7f * s, -35 * s * sq), BX(k * 1.9f * s, -35.5f * s * sq), BY(k * 1.9f * s, -35.5f * s * sq), 0.25f * s * dt, PAL_PAINT(PAINT_CHERRY, 0));
        wd_blob_ol(BX(0, -35 * s * sq), BY(0, -35 * s * sq), 0.7f * s * dt, 0.8f * s * dt, ba, PAL_PAINT(PAINT_CHERRY, 2), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT);
    }
    sk_blob(b->jaw_dx * s, hy + 4 * s + b->jaw * 2 * s, 4.2f * s, 2.2f * s, ka, bone, INK, 0);   /* jaw */
    SK(b->jaw_dx * s, hy + 4 * s + b->jaw * 2 * s, &bones_jaw_x, &bones_jaw_y);
    if (dt > 0 && b->jaw > 0.25f) sk_blob(b->jaw_dx * s * 0.5f, hy + 4.4f * s + b->jaw * 1.0f * s, 2.6f * s, b->jaw * 0.9f * s * dt, ka, PAL_PAINT(PAINT_JET, 2), PAL_PAINT(PAINT_JET, 2), 0);   /* close-up: the dark of the open mouth */
    sk_blob(0, hy, 6 * s, 5.5f * s, ka, bone, INK, WB_SHADE);
    SK(0, hy, &bones_skull_x, &bones_skull_y);
    for (int k = -1; k <= 1; k += 2) sk_blob(k * 2.4f * s + b->look * 1.3f * s, hy + 0.5f * s, 1.7f * s, 1.9f * s, ka, INK, wd_ol(INK), 0);
    if (dt > 0) for (int k = -1; k <= 1; k += 2)        /* close-up: the sockets have depth */
        sk_blob(k * 2.4f * s + b->look * 1.3f * s + 0.25f * s, hy + 0.9f * s, 1.1f * s * dt, 1.2f * s * dt, ka, b->possess > 0.2f ? PAL_PAINT(PAINT_GRAPE, 0) : PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 0), 0);
    if (b->eyes_out < 1) for (int k = -1; k <= 1; k += 2) {
        uint8_t ec = b->eye_c ? b->eye_c : b->possess > 0.2f ? PAL_PAINT(PAINT_GRAPE, 2) : PAL_WHITE; float er = (b->eye_r > 0 ? b->eye_r : 0.5f + b->possess * 0.5f) * s * (1 - b->eyes_out);
        sk_blob(k * 2.4f * s + 0.4f * s + b->look * 1.3f * s, hy, er, er, 0, ec, wd_ol(ec), 0);
    }
    if (dt > 0) {
        for (int k = -1; k <= 1; k += 2) {              /* close-up: a second glint, cheekbones */
            if (b->eyes_out <= 0 && b->eye_r <= 0) sk_blob(k * 2.4f * s - 0.35f * s + b->look * 1.3f * s, hy + 0.9f * s, 0.24f * s * dt, 0.24f * s * dt, 0, PAL_WHITE, PAL_WHITE, 0);
            if (dt > 0.5f) sk_line(k * 4.6f * s, hy + 2.0f * s, k * 3.2f * s, hy + 3.3f * s, 0.3f * s * dt, boned);
        }
        float X[3], Y[3];                               /* close-up: the nose */
        SK(-0.6f * s * dt, hy + 2.9f * s, &X[0], &Y[0]); SK(0.6f * s * dt, hy + 2.9f * s, &X[1], &Y[1]); SK(0, hy + (2.9f - 1.2f * dt) * s, &X[2], &Y[2]);
        wd_tri(X[0], Y[0], X[1], Y[1], X[2], Y[2], INK);
    }
    for (int k = -2; k <= 2; k++) sk_line(k * 1.3f * s, hy + 3.2f * s, k * 1.3f * s, hy + 4.4f * s, 0.35f * s, INK);
    if (dt > 0.6f) sk_line(-3.0f * s, hy + 3.2f * s, 3.0f * s, hy + 3.2f * s, 0.3f * s * dt, boned);   /* close-up: the gum line */
    sk_rect(-5 * s, hy - 7.5f * s, 10 * s, 3 * s, PAL_PAINT(PAINT_CHERRY, 1), INK);
    sk_rect(-6.5f * s, hy - 4.8f * s, 13 * s, 1.2f * s, PAL_PAINT(PAINT_JET, 2), 0);
    if (dt > 0) {   /* close-up: a gold badge and piping on the cap, a shine on the peak */
        if (dt > 0.35f) sk_line(-4.6f * s, hy - 5.1f * s, 4.6f * s, hy - 5.1f * s, 0.3f * s * dt, PAL_UI_GOLD);
        sk_blob(0, hy - 6.3f * s, 1.0f * s * dt, 0.9f * s * dt, 0, PAL_UI_GOLD, PAL_PAINT(PAINT_CARAMEL, 0), WB_OUT);
        if (dt > 0.7f) sk_line(-5.6f * s, hy - 4.4f * s, -1.5f * s, hy - 4.4f * s, 0.25f * s * dt, PAL_GRAY);
    }
    if (b->clack > 0.05f) for (int k = -1; k <= 1; k += 2) for (int q = -1; q <= 1; q++) {   /* the clack: marks fly off the jaw */
        float a = q * 0.5f, r0 = 5.6f * s, r1 = (6.4f + 2.2f * b->clack) * s, jy = hy + 4.5f * s;
        sk_line(k * cosf(a) * r0, jy + sinf(a) * r0, k * cosf(a) * r1, jy + sinf(a) * r1, 0.4f * s, INK);
    }
    /* arms with mallets */
    for (int k = -1; k <= 1; k += 2) {
        int i = k > 0;
        float hit = k < 0 ? b->hitL : b->hitR;
        int rib = k < 0 ? b->ribL : b->ribR;
        float shx = k * 6 * s, shy = -32 * s * sq;
        float ex = shx + k * 4 * s, ey = shy + 7 * s;
        float hx = k * (3 - hit * 1) * s, hy2 = shy + (2 + hit * 3) * s - (1 - hit) * 6 * s;
        float mx = hx - k * 2 * s, my = hy2 - 6 * s * (1 - hit) + 2 * s * hit;
        float op = bclamp(b->open, 0, 1);
        if (rib >= 1 && rib <= 6) op = 1;
        if (op > 0) {                   /* arms open: the hand beside the ribs, the mallet standing up from it, clear of the skull */
            float ox = k * (9.0f - 1.5f * hit) * s, oy = shy + (-1.5f + 7.0f * hit) * s;
            float omx = ox + k * (2.0f - 3.0f * hit) * s, omy = oy - (6.5f - 3.0f * hit) * s;
            hx = bmix(hx, ox, op); hy2 = bmix(hy2, oy, op); mx = bmix(mx, omx, op); my = bmix(my, omy, op);
        }
        if (rib >= 1 && rib <= 6) {     /* a mallet with a rib to strike: it comes down on that bar */
            float m1x = k * rib_w[rib - 1] * 0.5f, m1y = rib_y[rib - 1] - 1.9f * s, h1x = m1x + k * 2.8f * s, h1y = m1y - 2.6f * s;
            float h0x = k * 9.0f * s, h0y = shy - 1.5f * s, m0x = h0x + k * 2.0f * s, m0y = h0y - 6.5f * s;
            float e = hit > 1.15f ? 1.15f : hit;
            hx = bmix(h0x, h1x, e); hy2 = bmix(h0y, h1y, e); mx = bmix(m0x, m1x, e) + k * 1.2f * s * sinf(BPI * bclamp(e, 0, 1)); my = bmix(m0y, m1y, e);
        }
        mx += b->mal_dx * s; my += b->mal_dy * s;
        float SX = BX(shx, shy), SY = BY(shx, shy), EX = BX(ex, ey), EY = BY(ex, ey), HX = BX(hx, hy2), HY = BY(hx, hy2), MX = BX(mx, my), MY = BY(mx, my);
        if (b->slack > 0) {             /* nobody holds them up: both bones hang from the shoulder, and on the floor they lie */
            float u = bclamp(b->slack, 0, 1), L = 8.1f * s, fl = y - 0.9f * s, a1 = b->slack_a, a2 = b->slack_a * 1.7f + k * 0.10f, e1x = SX + sinf(a1) * L, e1y = SY + cosf(a1) * L;
            if (e1y > fl) { float v = fl - SY; if (v < 0) v = 0; if (v > L) v = L; e1x = SX + k * sqrtf(L * L - v * v); e1y = SY + v; }
            float h1x = e1x + sinf(a2) * L, h1y = e1y + cosf(a2) * L; if (h1y > fl) { float v = fl - e1y; if (v < 0) v = 0; if (v > L) v = L; h1x = e1x + k * sqrtf(L * L - v * v); h1y = e1y + v; }
            HX = bmix(HX, h1x, u); HY = bmix(HY, h1y, u); EX = bmix(EX, e1x, u); EY = bmix(EY, e1y, u);
            { float dx = EX - SX, dy = EY - SY, d = sqrtf(dx * dx + dy * dy); if (d > 0.01f) { float qx = SX + dx / d * L, qy = SY + dy / d * L; EX = bmix(EX, qx, u); EY = bmix(EY, qy, u); } }
            wd_tube(SX, SY, EX, EY, 0.9f * s, 0.8f * s, INK, boned, bone, PAL_WHITE); wd_tube(EX, EY, HX, HY, 0.8f * s, 0.7f * s, INK, boned, bone, PAL_WHITE);
            wd_blob_ol(SX, SY, 1.2f * s, 1.2f * s, 0, bone, INK, WB_OUT); wd_blob_ol(EX, EY, 1.05f * s, 1.05f * s, 0, bone, INK, WB_OUT);
            float fa = atan2f(HY - EY, HX - EX); for (int q = -1; q <= 1; q++) wd_tube(HX, HY, HX + cosf(fa + q * 0.42f) * 2.9f * s, fminf(HY + sinf(fa + q * 0.42f) * 2.9f * s, y - 0.4f * s), 0.5f * s, 0.36f * s, INK, boned, bone, bone);
            wd_blob_ol(HX, HY, 1.25f * s, 1.15f * s, 0, bone, INK, WB_OUT);
            bones_hand_x[i] = HX; bones_hand_y[i] = HY; bones_mallet_x[i] = HX; bones_mallet_y[i] = HY; continue;
        }
        if (b->hold[i] > 0) {           /* this hand is told where to be; the arm is no longer than it is */
            float u = bclamp(b->hold[i], 0, 1), L = 8.1f * s, ca = cosf(b->hold_a[i]), sa = sinf(b->hold_a[i]); HX = bmix(HX, b->hold_x[i], u); HY = bmix(HY, b->hold_y[i], u);
            float ddx = HX - SX, ddy = HY - SY, dd = sqrtf(ddx * ddx + ddy * ddy); if (dd < 0.01f) dd = 0.01f; if (dd > 1.99f * L) { float q = 1.99f * L / dd; ddx *= q; ddy *= q; dd = 1.99f * L; HX = SX + ddx; HY = SY + ddy; }
            float bd = sqrtf(L * L - dd * dd * 0.25f) / dd * (-ddy * k + 0.35f * ddx > 0 ? 1 : -1) * (b->hold_b[i] < 0 ? -1 : 1);      /* the elbow keeps out and down */
            EX = bmix(EX, (SX + HX) * 0.5f - ddy * bd, u); EY = bmix(EY, (SY + HY) * 0.5f + ddx * bd, u); MX = bmix(MX, HX + ca * 6.6f * s, u); MY = bmix(MY, HY + sa * 6.6f * s, u);
            wd_tube(SX, SY, EX, EY, 0.9f * s, 0.8f * s, INK, boned, bone, PAL_WHITE); wd_tube(EX, EY, HX, HY, 0.8f * s, 0.7f * s, INK, boned, bone, PAL_WHITE);
            if (dt > 0) { wd_blob_ol(SX, SY, 1.2f * s * dt, 1.2f * s * dt, 0, bone, INK, WB_OUT); wd_blob_ol(EX, EY, 1.05f * s * dt, 1.05f * s * dt, 0, bone, INK, WB_OUT); }
            if (b->hold_n[i]) {
                wd_tube(HX, HY, MX, MY, 0.45f * s, 0.45f * s, INK, PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 2)); wd_blob_ol(MX, MY, 1.7f * s, 1.7f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, WB_SHADE);
                if (dt > 0) wd_blob_ol(MX - 0.5f * s, MY - 0.6f * s, 0.4f * s * dt, 0.4f * s * dt, 0, PAL_WHITE, PAL_WHITE, 0);
                wd_blob_ol(HX, HY, 1.4f * s, 1.4f * s, 0, bone, INK, 0);
            } else {
                for (int q = -1; q <= 1; q++) wd_tube(HX, HY, HX + cosf(b->hold_a[i] + q * 0.40f) * 3.0f * s, HY + sinf(b->hold_a[i] + q * 0.40f) * 3.0f * s, 0.5f * s, 0.38f * s, INK, boned, bone, bone);
                wd_blob_ol(HX, HY, 1.25f * s, 1.2f * s, 0, bone, INK, WB_OUT); MX = HX + ca * 3.0f * s; MY = HY + sa * 3.0f * s;
            }
            bones_hand_x[i] = HX; bones_hand_y[i] = HY; bones_mallet_x[i] = MX; bones_mallet_y[i] = MY; continue;
        }
        if (b->reach[i] > 0) {          /* this hand points: the wrist comes from the fingertip, the elbow from both bones */
            float u = bclamp(b->reach[i], 0, 1), side = k * dir < 0 ? 1.0f : -1.0f, ca = cosf(b->reach_a[i]) * s, sa = sinf(b->reach_a[i]) * s, tx = b->reach_x[i], ty = b->reach_y[i], gx = tx - 10.4f * 0.62f * ca - 1.6f * 0.62f * side * sa, gy = ty - 10.4f * 0.62f * sa + 1.6f * 0.62f * side * ca;
            HX = bmix(HX, gx, u); HY = bmix(HY, gy, u);
            float ddx = HX - SX, ddy = HY - SY, dd = sqrtf(ddx * ddx + ddy * ddy), L = 8.1f * s; if (dd < 0.01f) dd = 0.01f; if (dd > 2 * L) L = dd * 0.5f;
            float bd = sqrtf(L * L - dd * dd * 0.25f) / dd * (b->reach_b[i] < 0 ? -1 : 1); EX = (SX + HX) * 0.5f - ddy * bd; EY = (SY + HY) * 0.5f + ddx * bd;
            wd_tube(SX, SY, EX, EY, 0.9f * s, 0.8f * s, INK, boned, bone, PAL_WHITE); wd_tube(EX, EY, HX, HY, 0.8f * s, 0.7f * s, INK, boned, bone, PAL_WHITE);
            wd_blob_ol(SX, SY, 1.2f * s, 1.2f * s, 0, bone, INK, WB_OUT); wd_blob_ol(EX, EY, 1.05f * s, 1.05f * s, 0, bone, INK, WB_OUT);
            bones_hand(bmix(HX + 10.4f * 0.62f * ca, tx, u), bmix(HY + 10.4f * 0.62f * sa, ty, u), 0.62f * s, b->reach_a[i], side, NULL, NULL);
            bones_hand_x[i] = HX; bones_hand_y[i] = HY; bones_mallet_x[i] = tx; bones_mallet_y[i] = ty; continue;
        }
        if (b->reach[1 - i] > 0.5f) {   /* the other hand's mallet: he holds both here, like a pair of chopsticks */
            float qx = MX - HX, qy = MY - HY, r = k * 0.42f, qx2 = qx * cosf(r) - qy * sinf(r), qy2 = qx * sinf(r) + qy * cosf(r);
            wd_tube(HX, HY, HX + qx2, HY + qy2, 0.45f * s, 0.45f * s, INK, PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 2)); wd_blob_ol(HX + qx2, HY + qy2, 1.7f * s, 1.7f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, WB_SHADE);
        }
        wd_tube(SX, SY, EX, EY, 0.9f * s, 0.8f * s, INK, boned, bone, PAL_WHITE);
        wd_tube(EX, EY, HX, HY, 0.8f * s, 0.7f * s, INK, boned, bone, PAL_WHITE);
        if (dt > 0) {   /* close-up: ball joints at the shoulder and the elbow */
            wd_blob_ol(SX, SY, 1.2f * s * dt, 1.2f * s * dt, 0, bone, INK, WB_OUT);
            wd_blob_ol(EX, EY, 1.05f * s * dt, 1.05f * s * dt, 0, bone, INK, WB_OUT);
        }
        wd_tube(HX, HY, MX, MY, 0.45f * s, 0.45f * s, INK, PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 2));
        wd_blob_ol(MX, MY, 1.7f * s, 1.7f * s, 0, PAL_PAINT(PAINT_CHERRY, 1), INK, WB_SHADE);
        if (dt > 0) wd_blob_ol(MX - 0.5f * s, MY - 0.6f * s, 0.4f * s * dt, 0.4f * s * dt, 0, PAL_WHITE, PAL_WHITE, 0);
        wd_blob_ol(HX, HY, 1.4f * s, 1.4f * s, 0, bone, INK, 0);
        if (rib >= 1 && rib <= 6 && hit > 0.92f) for (int q = -1; q <= 1; q++)     /* the blow lands: three ticks */
            wd_line(MX + q * 1.6f * s, MY - 2.2f * s, MX + q * 2.6f * s, MY - 3.6f * s, 0.35f * s, PAL_WHITE);
        bones_hand_x[i] = HX; bones_hand_y[i] = HY; bones_mallet_x[i] = MX; bones_mallet_y[i] = MY;
    }
}

/* ---- the acting layer ---- */
static void bspring(float *x, float *v, float target, float k, float damp) { *v += (target - *x) * k; *v *= damp; *x += *v; }
void bones_solve(BonesFn fn, void *ctx, float t, Bones *out) {
    enum { N = 26 };
    Bones p, q;
    float kx = 0, kxv = 0, ky = 0, kyv = 0, jw = 0, jwv = 0, jx = 0, jxv = 0, rx = 0, rxv = 0, rg = 0, rgv = 0,
          mx = 0, mxv = 0, my = 0, myv = 0, bl = 0, blv = 0;
    float pvx = 0, pvy = 0, ptvx = 0;
    int clack_i = -1;
    fn(t - N, &q, ctx);
    p = q;
    for (int i = N - 1; i >= 0; i--) {
        fn(t - i, &p, ctx);
        float s = p.s > 0.01f ? p.s : 0.01f;
        float vx = bclamp((p.x - q.x) / s, -6, 6), vy = bclamp((p.y - q.y) / s + (p.hip_dy - q.hip_dy), -6, 6);
        float tvx = bclamp(vx + 26 * (sinf(p.lean) - sinf(q.lean)), -6, 6);        /* the top of the spine */
        float ay = bclamp(vy - pvy, -4, 4), tax = bclamp(tvx - ptvx, -4, 4);
        bspring(&kx, &kxv, bclamp(-tvx * 0.15f - tax * 0.5f, -2.2f, 2.2f), 0.30f, 0.80f);   /* the skull lags, then nods back */
        bspring(&ky, &kyv, bclamp(-ay * 0.45f, -1.8f, 1.8f), 0.32f, 0.78f);
        bspring(&jw, &jwv, bclamp(-ay * 0.22f + fabsf(tax) * 0.1f, -0.2f, 1.0f), 0.35f, 0.80f);   /* the jaw drops and chatters */
        bspring(&jx, &jxv, bclamp(-tax * 0.5f, -1.2f, 1.2f), 0.45f, 0.80f);
        bspring(&rx, &rxv, bclamp(-tax * 0.5f - tvx * 0.05f, -1.6f, 1.6f), 0.42f, 0.87f);   /* the ribs: quick and long, the rattle */
        bspring(&rg, &rgv, bclamp(ay * 0.05f, -0.22f, 0.22f), 0.40f, 0.82f);
        bspring(&mx, &mxv, bclamp(-tvx * 0.3f - tax * 0.6f, -3, 3), 0.20f, 0.82f);          /* the mallet heads whip after the hands */
        bspring(&my, &myv, bclamp(-vy * 0.25f - ay * 0.5f, -3, 3), 0.20f, 0.82f);
        bspring(&bl, &blv, ay * 0.02f, 0.30f, 0.72f);
        float sp = sqrtf(vx * vx + vy * vy), psp = sqrtf(pvx * pvx + pvy * pvy);
        if (psp >= 1.1f && sp <= psp * 0.3f) clack_i = i;                                   /* a hard stop */
        pvx = vx; pvy = vy; ptvx = tvx; q = p;
    }
    p.skull_dx += kx; p.skull_dy += ky; p.skull_tilt += kx * 0.07f;
    p.jaw = bclamp(p.jaw + jw, 0, 1.3f); p.jaw_dx += jx;
    p.rib_dx += rx; p.rib_gap += rg;
    p.mal_dx += mx; p.mal_dy += my;
    p.squash += bclamp(bl, -0.15f, 0.15f);
    bones_clack_age = -1;
    if (clack_i >= 0 && clack_i <= 7) {     /* the jaw falls open with the stop, then snaps shut: clack. It bounces once */
        static const float JAW[8] = { 0.9f, 1.0f, -1.0f, 0.4f, -0.3f, 0.15f, 0, 0 }, NOD[8] = { 0.9f, 0.6f, -0.7f, 0.3f, -0.1f, 0, 0, 0 };
        p.jaw = bclamp(p.jaw + JAW[clack_i], 0, 1.3f); p.skull_dy += NOD[clack_i];
        if (clack_i >= 2 && clack_i <= 4) p.clack = 1.0f - (clack_i - 2) * 0.35f;
        bones_clack_age = (float)(clack_i - 2);
    }
    *out = p;
}
void bones_play(BonesFn fn, void *ctx, float t, Bones *out) {
    Bones b;
    bones_solve(fn, ctx, t, &b);
    bones_draw(&b);
    if (out) *out = b;
}
static float bh01(uint32_t i) { return (tk_hash(i) % 10000) / 10000.0f; }
void bones_act_twitch(Bones *b, float t, float amt) {
    uint32_t f = (uint32_t)((int)floorf(t) + 100000);
    /* on ones: every frame a different, small wrongness */
    b->skull_tilt += amt * 0.07f * (bh01(f * 7 + 1) - 0.5f);
    b->skull_dx += amt * 0.5f * (bh01(f * 13 + 5) - 0.5f);
    b->jaw += amt * ((f & 1) ? 0.16f : 0.02f);
    b->rib_dx += amt * 0.7f * (bh01(f * 29 + 11) - 0.5f);
    b->mal_dx += amt * 1.0f * (bh01(f * 31 + 3) - 0.5f); b->mal_dy += amt * 1.0f * (bh01(f * 37 + 9) - 0.5f);
    /* and now and then a snap: for two frames the skull is somewhere it should not be */
    uint32_t win = f / 29, in = f % 29, off = tk_hash(win * 97 + 3) % 26;
    if (in >= off && in < off + 2) {
        float sg = (tk_hash(win * 5 + 1) & 1) ? 1.0f : -1.0f;
        b->skull_tilt += amt * 0.5f * sg; b->skull_dx += amt * 1.5f * sg; b->skull_dy -= amt * 0.8f;
        b->look = bclamp(b->look + sg * 0.9f, -1, 1); b->jaw += amt * 0.5f;
    }
    uint32_t win2 = (f + 11) / 23, in2 = (f + 11) % 23, off2 = tk_hash(win2 * 61 + 7) % 20;
    if (in2 >= off2 && in2 < off2 + 2) { if (tk_hash(win2) & 1) b->hitL -= amt * 0.35f; else b->hitR -= amt * 0.35f; }   /* one arm jerks up */
}
void bones_play_held(BonesFn fn, void *ctx, float t, float hold, Bones *out) {
    Bones b;
    float h = hold >= 1 ? hold : 1, tq = floorf(t / h) * h;
    fn(tq, &b, ctx);
    b.t += t - tq;                          /* the aura keeps its own time */
    bones_act_twitch(&b, t, 1);
    bones_draw(&b);
    if (out) *out = b;
}
void bones_act_ribs(Bones *b, float beat, float fpb, const char *pat) {
    int n = 0, hand[64], rib[64], ord = 0;
    while (pat[n] && n < 64) n++;
    if (!n) return;
    for (int i = 0; i < n; i++) {
        char c = pat[i]; hand[i] = -1; rib[i] = 0;
        if (c >= '1' && c <= '6') { hand[i] = ord++ & 1; rib[i] = c - '0'; }
        else if (c == 'x' || c == 'X') { hand[i] = 2; ord += 2; }
    }
    float sp = beat * 2, fps = fpb * 0.5f;          /* one character = half a beat */
    b->open = 1;
    int i0 = (int)floorf(sp);
    for (int h = 0; h < 2; h++) {
        float since = 1e9f, until = 1e9f; int rl = 0, rn = 0;
        for (int j = 0; j < n; j++) { int i = i0 - j, m = ((i % n) + n) % n; if (hand[m] == h || hand[m] == 2) { since = (sp - i) * fps; rl = hand[m] == 2 ? (h ? 5 : 2) : rib[m]; break; } }
        for (int j = 1; j <= n; j++) { int i = i0 + j, m = ((i % n) + n) % n; if (hand[m] == h || hand[m] == 2) { until = (i - sp) * fps; rn = hand[m] == 2 ? (h ? 5 : 2) : rib[m]; break; } }
        float hit = 0.12f, D = 4.0f, A = 3.0f; int r = 0;
        if (since < 1e8f) {
            hit = fmaxf(hit, expf(-since * 0.5f)); r = rl;                       /* the bounce off the bar */
            float rg = expf(-since * 0.2f); if (rg > b->ring[rl - 1]) b->ring[rl - 1] = rg;
            b->skull_dy += 0.6f * expf(-since * 0.45f); b->squash -= 0.02f * expf(-since * 0.5f);
        }
        if (until < 1e8f) {
            if (until < D) { float v = 1 - until / D; if (v * v > hit) hit = v * v; r = rn; }       /* the blow: four frames, fastest at the end */
            else if (until < D + A) { hit -= 0.3f * sinf(BPI * (until - D) / A); if (hit < 0.3f) r = rn; }   /* the lift before it */
            else if (hit < 0.3f) r = rn;
        }
        if (h == 0) { b->hitL = hit; if (r) b->ribL = r; } else { b->hitR = hit; if (r) b->ribR = r; }
    }
}
float bones_stride(const Bones *b) { return 7.5f * b->s; }
void bones_act_walk(Bones *b, float dist, float total) {
    Gait g;
    gait_solve(dist, total, bones_stride(b), &g);
    float dir = b->flip >= 0 ? 1.0f : -1.0f, s = b->s, env = g.env, d = dist > 0 ? dist : 0;
    if (total > 0 && d > total) d = total;
    b->x += d * dir;
    int lead = dir > 0;                             /* the foot on the side he walks toward steps first */
    float narrow = 3.5f * 0.6f, fl[2] = { g.fx[1] / s, g.fx[0] / s }, li[2] = { g.lift[1], g.lift[0] }, in[2] = { g.in[1], g.in[0] };
    if (lead) { b->legR += fl[0] - narrow * dir * in[0]; b->legL += fl[1] + narrow * dir * in[1]; b->footR += 3.4f * li[0]; b->footL += 3.4f * li[1]; }
    else      { b->legL += fl[0] + narrow * dir * in[0]; b->legR += fl[1] - narrow * dir * in[1]; b->footL += 3.4f * li[0]; b->footR += 3.4f * li[1]; }
    float u = g.u, sw = cosf(BPI * u) * ((g.step & 1) ? 1.0f : -1.0f);
    b->hip_dy += 1.2f * (0.5f - sinf(BPI * u)) * env + 0.5f * env;      /* he rides low, knees loose */
    b->lean += 0.07f * dir * env;
    b->look = bclamp(b->look + 0.7f * dir * env, -1, 1);
    b->hitL = bmix(b->hitL, 0.45f + 0.3f * sw, env); b->hitR = bmix(b->hitR, 0.45f - 0.3f * sw, env);   /* the mallets pump like a drum major's */
    if (b->open < env) b->open = env;
}
void bones_act_bob(Bones *b, float beat, float amt) {
    float ph = beat - floorf(beat);
    b->hip_dy += amt * (1.3f * expf(-ph * 6) - 0.4f * sinf(BPI * ph));
    b->skull_dy += amt * 0.5f * expf(-ph * 5);
}

float nana_hand_x[2], nana_hand_y[2], nana_mouth_x, nana_mouth_y;
void nana_default(Nana *n, float x, float y, float s, float t) {
    *n = (Nana){ .x = x, .y = y, .s = s, .t = t, .flip = 1, .squash = 1, .armL = 0.5f, .armR = 0.5f, .buttons = 4 };
}
void nana_draw(const Nana *n) {
    float s = n->s, x = n->x, y = n->y, sq = n->squash * (1 + 0.015f * sinf(n->t * 0.12f));
    uint8_t wool = PAL_PAINT(PAINT_BONE, 2), wooll = PAL_WHITE, woold = PAL_PAINT(PAINT_BONE, 0);
    uint8_t card = PAL_PAINT(PAINT_LAVENDER, 1);
    uint8_t face = PAL_SKIN(SKIN_PEACH, 2);
    /* legs: little dark hooves under the skirt */
    for (int k = -1; k <= 1; k += 2) wd_blob_ol(x + k * 3.5f * s, y - 1 * s, 2.6f * s, 1.6f * s, 0, PAL_PAINT(PAINT_CHARCOAL, 1), INK, 0);
    /* woolly body: a ring of puffs, then the cardigan and the apron */
    float by = y - 13 * s * sq;
    for (int k = 0; k < 10; k++) {
        float a = k * 0.628f;
        wd_blob_ol(x + cosf(a) * 8 * s, by + sinf(a) * 9 * s * sq, 4 * s, 4 * s, 0, k & 1 ? wool : wooll, woold, 0);
    }
    wd_blob_ol(x, by, 9 * s, 10 * s * sq, 0, card, INK, WB_SHADE);
    wd_quad(x - 6 * s, by - 3 * s, x + 6 * s, by - 3 * s, x + 7 * s, by + 10 * s, x - 7 * s, by + 10 * s, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1));
    wd_blob(x, by + 4 * s, 2.4f * s, 1.6f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);                 /* apron pocket */
    for (int k = 0; k < 4; k++) {                                                             /* cardigan buttons, one may be gone */
        if (k >= n->buttons) { wd_line(x - 7.4f * s, by - 6 * s + k * 3 * s, x - 6.6f * s, by - 5.4f * s + k * 3 * s, 0.3f * s, PAL_GRAY_D); continue; }
        wd_blob_ol(x - 7 * s, by - 6 * s + k * 3 * s, 0.9f * s, 0.9f * s, 0, PAL_PAINT(PAINT_HONEY, 2), INK, 0);
    }
    /* flour dust on the apron */
    for (int k = 0; k < 5; k++) wd_blob(x - 3 * s + k * 1.6f * s, by + (k & 1) * 3 * s, 0.6f * s, 0.6f * s, 0, PAL_WHITE, 0);
    /* head: woolly cap of curls, floppy ears, tiny curled horns, round glasses */
    float hy = y - 30 * s * sq;
    for (int k = -1; k <= 1; k += 2) {
        wd_blob_ol(x + k * 8.5f * s, hy + 1 * s, 3.4f * s, 1.8f * s, k * 0.5f, face, INK, 0);    /* ears */
        wd_blob_ol(x + k * 6 * s, hy - 5 * s, 2.2f * s, 2.2f * s, 0, PAL_PAINT(PAINT_CARAMEL, 2), INK, 0);   /* horn curls */
        wd_blob(x + k * 6 * s, hy - 5 * s, 0.9f * s, 0.9f * s, 0, PAL_PAINT(PAINT_CARAMEL, 1), 0);
    }
    wd_blob_ol(x, hy, 7.5f * s, 7 * s, 0, face, INK, WB_SHADE);
    for (int k = 0; k < 7; k++) wd_blob_ol(x - 6 * s + k * 2 * s, hy - 6 * s - (k % 2) * 1.2f * s, 2.4f * s, 2.2f * s, 0, k & 1 ? wool : wooll, woold, 0);
    for (int k = -1; k <= 1; k += 2)   /* round glasses: lenses first, eyes behind the glass */
        wd_blob_ol(x + k * 3 * s, hy + 0.5f * s, 2.3f * s, 2.1f * s, 0, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_CARAMEL, 0), 0);
    for (int k = -1; k <= 1; k += 2) {
        float ex = x + k * 3 * s + n->look_x * 0.6f * s, ey = hy + 0.5f * s;
        if (n->blink > 0.5f) wd_line(ex - 1.2f * s, ey, ex + 1.2f * s, ey, 0.5f * s, INK);
        else wd_blob(ex, ey, 0.9f * s, 1.2f * s, 0, INK, 0);
    }
    wd_line(x - 0.8f * s, hy + 0.5f * s, x + 0.8f * s, hy + 0.5f * s, 0.3f * s, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_blob(x, hy + 3.5f * s, 1.3f * s, 0.9f * s, 0, PAL_PAINT(PAINT_ROSE, 1), 0);           /* nose */
    nana_mouth_x = x; nana_mouth_y = hy + 5.2f * s;
    wd_blob(x, hy + 5.2f * s, 1.6f * s, (0.3f + n->mouth * 1.4f) * s, 0, PAL_PAINT(PAINT_CHERRY, 0), 0);  /* mouth */
    for (int k = -1; k <= 1; k += 2) wd_blob(x + k * 5 * s, hy + 3.5f * s, 1.5f * s, 0.9f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
    /* arms: cardigan sleeves with woolly cuffs and round paws */
    for (int side = -1; side <= 1; side += 2) {
        float ang = side < 0 ? n->armL : n->armR;
        float shx = x + side * 8 * s * n->flip, shy = by - 6 * s;
        float a = 1.5708f - ang;
        float ux = cosf(a) * side * n->flip, uy = sinf(a);
        float hx=shx+ux*7*s,hy2=shy+uy*7*s;
        cast_arm(shx,shy,hx,hy2,s,side*n->flip,6.4f,card);
        wd_blob_ol(shx,shy,3.0f*s,2.8f*s,0,card,INK,WB_SHADE);
        wd_blob_ol(hx,hy2,2.4f*s,1.8f*s,atan2f(uy,ux)+1.5708f,wooll,woold,0);
        cast_palm(hx+ux*1.6f*s,hy2+uy*1.6f*s,ux,uy,0.76f*s,side,face);
        int i = side > 0 ? 1 : 0;
        nana_hand_x[i] = hx + ux * 1.6f * s; nana_hand_y[i] = hy2 + uy * 1.6f * s;
    }
}

float critter_hand_x[2], critter_hand_y[2], critter_mouth_x, critter_mouth_y, critter_head_y;
void critter_draw(const Critter *c) {
    float s = c->s, x = c->x, sq = c->squash * (1 + 0.015f * sinf(c->t * 0.13f));
    float y = c->y, kneel = c->kneel;
    float leg = 3.5f * (1 - kneel * 0.5f);
    /* legs + feet */
    for (int k = -1; k <= 1; k += 2) {
        float fx = x + k * 3.2f * s, fy = y;
        if (kneel > 0 && k < 0) fy = y - 0.5f * s;
        wd_blob_ol(fx, fy - 2.2f * s, 3.0f * s, 3.0f * s, 0, c->outfit, INK, WB_SHADE);
        wd_blob_ol(fx + c->flip * 0.6f * s, fy - 0.6f * s, 3.0f * s, 1.6f * s, 0, c->furd, INK, 0);
    }
    float by = y - (leg + 7) * s * sq;
    wd_blob_ol(x, by, 7.5f * s, 7 * s * sq, 0, c->outfit, INK, WB_SHADE);
    if (c->extras & CX_COLLAR) { wd_rect(x - 2 * s, by - 8 * s, 4 * s, 2 * s, PAL_WHITE, INK); for (int k = 0; k < 3; k++) wd_blob(x, by - 3 * s + k * 3 * s, 0.6f * s, 0.6f * s, 0, c->outfitl, 0); }
    if (c->extras & CX_STETHO) { wd_line(x - 3 * s, by - 7 * s, x - 1 * s, by + 1 * s, 0.5f * s, PAL_GRAY); wd_line(x + 3 * s, by - 7 * s, x + 1 * s, by + 1 * s, 0.5f * s, PAL_GRAY); wd_blob_ol(x, by + 2 * s, 1.3f * s, 1.3f * s, 0, PAL_GRAY_L, INK, 0); }
    if (c->extras & CX_SASH) wd_line(x - 6 * s, by - 6 * s, x + 6 * s, by + 6 * s, 2 * s, PAL_PAINT(PAINT_LEMON, 1));
    if (c->extras & CX_SATCHEL) { wd_line(x - 6 * s, by - 7 * s, x + 5 * s, by + 4 * s, 0.8f * s, PAL_PAINT(PAINT_CHOCOLATE, 1)); wd_rect(x + 3 * s, by + 3 * s, 5 * s, 4 * s, PAL_PAINT(PAINT_CARAMEL, 1), INK); }
    /* head */
    float hy = by - 12 * s * sq;
    critter_head_y = hy;
    if (c->ears == CR_EARS_ROUND) for (int k = -1; k <= 1; k += 2) {
        wd_blob_ol(x + k * 7.5f * s + c->ear_turn * s, hy - 7.5f * s, 3.4f * s, 3.4f * s, 0, c->fur, INK, 0);
        wd_blob(x + k * 7.5f * s + c->ear_turn * s, hy - 7.5f * s, 1.4f * s, 1.4f * s, 0, c->furd, 0);
    }
    if (c->ears == CR_EARS_LONG) for (int k = -1; k <= 1; k += 2) {
        float a = -1.5708f + k * 0.2f + c->ear_turn * 0.5f + 0.05f * sinf(c->t * 0.1f + k);
        float bx = x + k * 3 * s, b2 = hy - 5 * s;
        wd_plush(bx, b2 - 2 * s, bx + cosf(a) * 12 * s, b2 - 2 * s + sinf(a) * 12 * s, 2.6f * s, INK, c->fur);
    }
    wd_blob_ol(x, hy, 10 * s, 9 * s, 0, c->fur, INK, WB_SHADE);
    if (c->extras & CX_BUN) { wd_blob_ol(x, hy - 7.5f * s, 3.2f * s, 2.6f * s, 0, PAL_PAINT(PAINT_GRAPE, 1), INK, 0); wd_blob_ol(x, hy - 3.5f * s, 7.6f * s, 3 * s, 0, PAL_PAINT(PAINT_GRAPE, 1), INK, 0); }
    wd_blob(x + c->flip * 0.6f * s, hy + 2.5f * s, 3 * s, 2.2f * s, 0, c->furd == c->fur ? PAL_WHITE : PAL_PAINT(PAINT_BONE, 2), 0);   /* muzzle */
    for (int k = -1; k <= 1; k += 2) {
        float ex = x + k * 3.8f * s + c->flip * 0.6f * s + c->look_x * 0.6f * s, ey = hy - 0.5f * s + c->look_y * 0.4f * s;
        if (c->blink > 0.5f) wd_line(ex - 1.2f * s, ey, ex + 1.2f * s, ey, 0.5f * s, INK);
        else { wd_blob(ex, ey, 1.5f * s, 1.8f * s, 0, INK, 0); wd_blob(ex - 0.4f * s, ey - 0.6f * s, 0.55f * s, 0.55f * s, 0, PAL_WHITE, 0); }
    }
    wd_blob(x + c->flip * 0.6f * s, hy + 1.5f * s, 1.1f * s, 0.8f * s, 0, INK, 0);   /* nose */
    critter_mouth_x = x + c->flip * 0.6f * s; critter_mouth_y = hy + 3.6f * s;
    wd_blob(critter_mouth_x, critter_mouth_y, 1.3f * s, (0.25f + c->mouth * 1.2f) * s, 0, PAL_PAINT(PAINT_CHERRY, 0), 0);
    for (int k = -1; k <= 1; k += 2) wd_blob(x + k * 5 * s, hy + 2 * s, 1.3f * s, 0.8f * s, 0, PAL_PAINT(PAINT_ROSE, 2), 0);
    /* arms: shoulder, elbow, paw */
    for (int side = -1; side <= 1; side += 2) {
        float ang = side < 0 ? c->armL : c->armR;
        float shx = x + side * 6.5f * s, shy = by - 5 * s;
        float a = 1.5708f - ang, ux = cosf(a) * side, uy = sinf(a);
        float hx = shx + ux * 6 * s, hy2 = shy + uy * 6 * s;
        /* The toy's holder uses the same left arm through the whole move. */
        if(side<0 && (c->extras&CX_FLOPS)) {
            float cover=fminf(1,fmaxf(0,c->cover_flops));
            cover=cover*cover*(3-2*cover);
            hx=x-6*s;hy2=by+1*s-4*s*cover;
        }
        cast_arm(shx,shy,hx,hy2,s,side,5.2f,c->outfit);
        cast_palm(hx,hy2,hx-shx,hy2-shy,s,side,c->fur);
        critter_hand_x[side > 0] = hx; critter_hand_y[side > 0] = hy2;
    }
    if (c->extras & CX_FLOPS) {   /* Mr. Flops under one arm: toy bunny, one floppy ear */
        float fx = x - 6 * s, fy = by + 1 * s;
        wd_blob_ol(fx, fy, 3 * s, 3.4f * s, 0, PAL_PAINT(PAINT_ROSE, 2), INK, 0);
        wd_blob_ol(fx, fy - 4 * s, 2.6f * s, 2.4f * s, 0, PAL_PAINT(PAINT_ROSE, 2), INK, 0);
        wd_tube(fx - 1, fy - 6 * s, fx - 1.5f, fy - 11 * s, 0.9f * s, 0.7f * s, INK, PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 2), PAL_WHITE);
        wd_tube(fx + 1, fy - 6 * s, fx + 4 * s, fy - 5 * s, 0.9f * s, 0.7f * s, INK, PAL_PAINT(PAINT_ROSE, 1), PAL_PAINT(PAINT_ROSE, 2), PAL_WHITE);
        wd_blob(fx - 0.8f * s, fy - 4 * s, 0.4f * s, 0.4f * s, 0, INK, 0); wd_blob(fx + 0.8f * s, fy - 4 * s, 0.4f * s, 0.4f * s, 0, INK, 0);
        /* The same physical palm wraps around the toy, above its body.
         * Do not draw a second free-floating hand to cover the eyes. */
        float hx=critter_hand_x[0],hy2=critter_hand_y[0];
        cast_palm(hx,hy2,hx-(x-6.5f*s),hy2-(by-5*s),s,-1,c->fur);
    }
}
Critter cast_fuzz(float x, float y, float t) {   /* plushie bear priest of St. Cuddles */
    return (Critter){ .x = x, .y = y, .s = 1.0f, .t = t, .flip = 1, .fur = PAL_PAINT(PAINT_CARAMEL, 1), .furd = PAL_PAINT(PAINT_CARAMEL, 0),
        .outfit = PAL_PAINT(PAINT_CHARCOAL, 1), .outfitd = PAL_PAINT(PAINT_JET, 2), .outfitl = PAL_PAINT(PAINT_CHARCOAL, 2),
        .ears = CR_EARS_ROUND, .extras = CX_COLLAR | CX_SATCHEL, .squash = 1, .armL = 0.4f, .armR = 0.4f };
}
Critter cast_bloom(float x, float y, float t) {  /* ghoul doctor in pastel scrubs */
    return (Critter){ .x = x, .y = y, .s = 0.95f, .t = t, .flip = 1, .fur = PAL_PAINT(PAINT_MINT, 2), .furd = PAL_PAINT(PAINT_MINT, 1),
        .outfit = PAL_PAINT(PAINT_BUBBLEGUM, 2), .outfitd = PAL_PAINT(PAINT_BUBBLEGUM, 1), .outfitl = PAL_WHITE,
        .ears = CR_EARS_NONE, .extras = CX_STETHO | CX_BUN, .squash = 1, .armL = 0.3f, .armR = 0.3f };
}
Critter cast_pip(float x, float y, float t) {    /* the tiniest bunnykin: Junior Festival Patrol */
    return (Critter){ .x = x, .y = y, .s = 0.55f, .t = t, .flip = 1, .fur = PAL_WHITE, .furd = PAL_PAINT(PAINT_BONE, 1),
        .outfit = PAL_PAINT(PAINT_SKY, 1), .outfitd = PAL_PAINT(PAINT_SKY, 0), .outfitl = PAL_PAINT(PAINT_SKY, 2),
        .ears = CR_EARS_LONG, .extras = CX_SASH | CX_FLOPS, .squash = 1, .armL = 0.5f, .armR = 0.5f };
}
void pet_draw(float x, float y, float s, float t, float look_x, int beep) {
    /* the pet: a round little hatchling still wearing the top of its shell */
    float b = beep ? 0.9f : 1.0f;
    wd_blob_ol(x, y - 4 * s * b, 4.5f * s, 4 * s * b, 0, PAL_PAINT(PAINT_MINT, 2), INK, WB_SHADE);
    wd_quad(x - 4 * s, y - 6 * s, x + 4 * s, y - 6 * s, x + 2.5f * s, y - 9.5f * s, x - 2.5f * s, y - 9.5f * s, PAL_PAINT(PAINT_BONE, 2), INK);
    for (int k = -1; k <= 1; k += 2) wd_blob(x + k * 1.6f * s + look_x * 0.6f * s, y - 4 * s, 0.7f * s, 0.9f * s, 0, INK, 0);
    if (beep) wd_blob(x, y - 2 * s, 0.8f * s, 0.6f * s, 0, PAL_PAINT(PAINT_CHERRY, 0), 0);
    (void)t;
}
