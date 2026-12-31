/* sc25.c - SC25 (1-12) THE BANDSTAND - NIGHT (20:00), 23 s.
 * Sunny hands up pages two and three. The Mayor squares them, ticks 20:00, taps the microphone and reads the whole
 * speech: three pages, one sentence. It kills every time. So Sunny is welcome, it's official, and here comes the
 * wing, palm up: where's your one? On a lantern, over the teacups. Straight after the... nothing. And for one second
 * there is a fourth sheet under his clip. It is grey, and it isn't his.
 * The set is stand_set.h and giggle_night.h. SC26 stands on the same boards an hour later. */
#include "fair_acting.h"
#include "giggle_night.h"
#define SHOTS(X) X(a_wide, 1.0) X(b_hand, 0.9333) X(c_tick, 0.7667) X(d_mic, 1.1) X(e_speech, 5.2667) X(f_kills, 1.2333) X(g_laugh, 0.6) X(h_rim, 0.6) \
    X(i_unveil, 3.2667) X(j_pip, 1.6333) X(k_look, 1.1667) X(l_none, 1.6333) X(m_grey, 1.8) X(n_band, 0.7) X(o_up, 1.3)
#include "scene_tl.h"

/* the marks, in seconds of the scene */
static const float T_HAND = 1.20f, T_TOK1 = 1.55f, T_TOK2 = 1.75f, T_TICK = 2.10f, T_THUMP1 = 2.97f, T_THUMP2 = 3.32f;
static const float M1 = 3.85f, M2 = 6.55f, M3 = 8.10f, M3B = 9.10f, T_LAUGH = 10.30f, T_RIM = 10.95f;
static const float DOT[3] = { 5.45f, 5.7167f, 5.9833f };                                    /* eight frames apart */
static const float M4 = 11.62f, T_LIT = 11.95f, T_CHEER = 12.30f, T_PALM = 13.45f, M4B = 13.62f;
static const float T_POP = 14.80f, P1 = 14.97f, P2 = 15.75f, T_LOOK = 16.42f, M5 = 16.90f, T_FZ = 18.0f, T_THAW = 18.4333f;
static const float T_CLIP = 19.50f, T_OVER = 20.65f, T_SET = 21.0f;
#define BEAT 0.428f
#define PX (-17.0f)                      /* Pip, at the edge of the stage */
#define PY 12.0f
#define RX_S (-7.0f)                     /* the other way round: Sunny, Pip */
#define RX_P 12.5f
#define RY 21.0f

static float G0;                         /* when this shot began: a pose holds still before its own cut, so nothing swings across one */
#define CUT G0 = ta - f / 30.0f;
static float tm(float f) { return fmaxf(f / 30, G0); }
static float bump(float t, float a, float len) { return k_pulse(t, a, len); }

/* ================================================================ who talks when */
static float mayor_talk(float t) {
    float m = lip("a1_12_mayor_01", (int)((t - M1) * 30), 46) + lip("a1_12_mayor_02", (int)((t - M2) * 30), 30);
    static const float L[][2] = { { 8.10f, 0.80f }, { 9.10f, 1.05f }, { 11.62f, 1.15f }, { 13.62f, 0.80f }, { 16.90f, 1.06f }, { 18.45f, 0.55f } };
    for (int k = 0; k < 6; k++) if (t >= L[k][0] && t < L[k][0] + L[k][1]) m += lip("sc25_scratch", (int)((t - L[k][0]) * 30), (int)(L[k][1] * 30));
    return fminf(1, m);
}
static float pip_talk(float t) { return (t >= P1 && t < P1 + 0.66f) || (t >= P2 && t < P2 + 0.9f) ? lip("sc25_scratch", (int)((t - (t < P2 ? P1 : P2)) * 30), 40) : 0; }
static void words(float t) {
    if (t >= M1 && t < M2 - 0.1f) {                                      /* the dots type on, one a page. The line doesn't move */
        char s[40] = "Welcome to HaHaland, where"; int w = tk_text_w("Welcome to HaHaland, where...", 1), n = (int)strlen(s); for (int k = 0; k < 3; k++) if (t >= DOT[k]) s[n++] = '.'; s[n] = 0;
        tk_rect(0, TH - 13, TW, 13, PAL_PAINT(PAINT_NAVY, 0)); tk_text((TW - w) / 2, TH - 11, s, PAL_UI_CREAM, 1);
    }
    static const struct { const char *s; float at, len; } W[] = { { "hee. hee.", 6.55f, 1.56f }, { "Short and sweet!", 8.10f, 1.01f }, { "It kills every time.", 9.10f, 1.25f }, { "ba-dum-CLACK!", 10.93f, 0.56f },
        { "Five hundred and one!", 11.62f, 1.35f }, { "...Where's your one?", 13.62f, 1.13f }, { "Lost property.", 14.97f, 0.79f }, { "It's on a lantern.", 15.75f, 1.16f }, { "Straight after the...", 16.90f, 1.52f }, { "...nothing.", 18.45f, 0.75f } };
    for (int k = 0; k < (int)(sizeof W / sizeof W[0]); k++) fa_caption(W[k].s, t, W[k].at, W[k].len);
}

/* ================================================================ the pages */
#define PGW 4.0f
#define PGH 10.6f
/* one leaf that hangs from its top edge at (x, y): h = 1 straight down, seen from the back, and the ink shows through; h < 0 = it
 * stands over the edge and we see the print, upside down */
static void leaf(float x, float y, float s, float a, float h) {
    const float c = cosf(a) * s, d = sinf(a) * s;
#define LF(u, v) x + (u) * c - (v) * d, y + (u) * d + (v) * c
    const float H = PGH * h, g = h < 0 ? 0.35f * -h : 0;
    wd_quad(LF(-PGW, 0), LF(PGW, 0), LF(PGW + g, H), LF(-PGW - g, H), PAL_UI_CREAM, PAL_PAINT(PAINT_SKY, 0));
    if (h < -0.25f) { wd_quad(LF(-2.9f, 1.3f * h), LF(0.9f, 1.3f * h), LF(0.9f, 2.4f * h), LF(-2.9f, 2.4f * h), PAL_PAINT(PAINT_NAVY, 1), 0); for (int k = 0; k < 4; k++) wd_line(LF(-2.9f, (4.0f + k * 1.6f) * h), LF(1.4f + (k * 7) % 3 * 0.7f, (4.0f + k * 1.6f) * h), 0.01f, PAL_PAINT(PAINT_SKY, 1)); }
    else if (h > 0.55f) for (int k = 0; k < 3; k++) wd_line(LF(-2.6f, (3.4f + k * 2.1f) * h), LF(2.2f - (k * 5) % 3 * 0.9f, (3.4f + k * 2.1f) * h), 0.01f, PAL_PAINT(PAINT_BONE, 1));
#undef LF
}
/* all three, by the top edge. mess = not squared yet; t runs the turning: each page comes over the top and down in front */
static void sheaf(float x, float y, float s, float a, float mess, float t) {
    static const float DX[3] = { 1.2f, -0.9f, 0.3f }, DY[3] = { -0.9f, 0.6f, 0 }, DA[3] = { 0.13f, -0.10f, 0.03f };
    for (int k = 0; k < 3; k++) leaf(x + (DX[k] * mess + 0.45f * (1 - k * 0.5f)) * s, y + (DY[k] * mess - 0.35f * (1 - k * 0.5f)) * s, s, a + DA[k] * mess, 1);
    for (int k = 0; k < 3; k++) { float u = (t - DOT[k] + 0.03f) / 0.235f; if (u <= 0.25f || u >= 1) continue; leaf(x, y, s, a, cosf(2 * SP_PI * u)); }
}
static uint8_t quill(int k) { return k == 1 ? PAL_PAINT(PAINT_CARAMEL, 1) : PAL_PAINT(PAINT_RUST, 2); }
/* the end of his wing, open: three feathers from a round palm. a = where they point; up = we see the palm */
static void open_wing(float x, float y, float s, float a, float spread, int up) {
    for (int k = 0; k < 3; k++) { float b = a + (k - 1) * spread; wd_blob_ol(x + cosf(b) * 3.4f * s, y + sinf(b) * 3.4f * s, 2.9f * s, 0.95f * s, b, quill(k), FS_INK, WB_OUT | WB_SHADE); }
    wd_blob_ol(x, y, 2.2f * s, (up ? 1.6f : 2.0f) * s, a, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); if (up) wd_blob(x + 0.5f * s, y - 0.45f * s, 1.4f * s, 0.65f * s, a, PAL_PAINT(PAINT_CARAMEL, 2), 0);
}
static void feather_grip(float x, float y, float a) { wd_blob_ol(x, y, 2.4f, 1.6f, a, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); }

/* ================================================================ THE MAYOR */
static void giggs(float f, Mayor *m, void *ctx) {
    (void)ctx; float t = tm(f), say = mayor_talk(t); mayor_default(m, GN_MX, GN_MY, 1, f); m->blink = 0; m->flutter = 0.12f; m->fan = 0.45f; m->expr = MX_HAPPY; m->armL = m->armR = 0.55f; m->mouth = say;
    if (G0 < 1.9f) {                                                     /* down for the pages; up; and tok, tok on his own belly, like a man who reads the news */
        float down = fa_beat(t, 0.30f, 0.85f, T_HAND, T_HAND + 0.18f), up = seg(t, T_HAND + 0.02f, T_HAND + 0.22f), tok = bump(t, T_TOK1 - 0.02f, 0.12f) + bump(t, T_TOK2 - 0.02f, 0.12f), stern = seg(t, 1.36f, 1.48f);
        m->front = lerp(0.10f, 0.92f, up); m->lean = 0.27f * down; m->head_dx = 1.8f * down; m->head_dy = 0.9f * down + 0.6f * tok - 0.4f * stern; m->look_x = lerp(0.8f, 0, up); m->look_y = lerp(0.7f, 0.1f, up); m->squash = 1 + 0.03f * stern - 0.055f * tok - 0.03f * down; m->expr = stern > 0.5f ? MX_NEUTRAL : MX_GRIN;
        m->blink = 0.35f * stern; m->brow_up = 0.6f * (1 - stern); m->fan = 0.45f + 0.2f * up; m->mouth = 0; return;
    }
    if (G0 < 3.7f) {                                                     /* is it on? */
        float t1 = bump(t, T_THUMP1, 0.22f), t2 = bump(t, T_THUMP2, 0.22f), ear = seg(t, T_THUMP1 + 0.05f, T_THUMP1 + 0.17f) * (1 - seg(t, 3.55f, 3.65f)), ok = seg(t, 3.55f, 3.66f);
        m->front = 0.90f; m->look_x = -0.75f * (1 - ok); m->look_y = 0.35f * (1 - ok); m->head_dx = -1.0f * ear; m->head_tilt = -0.10f * ear - 0.03f * (t1 + t2); m->head_dy = 0.5f * (t1 + t2); m->expr = ok > 0.5f ? MX_GRIN : MX_SQUINT; m->brow_up = 0.4f * ear + 0.5f * ok; m->squash = 1 + 0.03f * ok; return;
    }
    if (G0 < 9.0f) {                                                     /* the speech, all of it */
        float grand = fa_beat(t, M1 - 0.02f, M1 + 0.30f, 5.15f, 5.36f), ha = bump(t, 4.45f, 0.22f) + bump(t, 4.70f, 0.22f), w = seg(t, 5.10f, 5.3f), flick = bump(t, DOT[0] - 0.05f, 0.2f) + bump(t, DOT[1] - 0.05f, 0.2f) + bump(t, DOT[2] - 0.05f, 0.2f), read = fa_beat(t, 6.22f, 6.46f, M3 - 0.02f, M3 + 0.07f), beam = seg(t, M3 - 0.02f, M3 + 0.10f), dead = fa_beat(t, 7.58f, 7.62f, M3 - 0.05f, M3 - 0.02f);
        m->front = lerp(0.94f, 0.62f, beam); m->fan = 0.45f + 0.45f * grand + 0.3f * beam; m->flutter = 0.12f + 0.25f * grand; m->squash = 1 + 0.045f * grand + 0.02f * ha - 0.02f * read + 0.06f * bump(t, M3, 0.3f) - 0.05f * bump(t, M3 - 0.10f, 0.13f) - 0.05f * bump(t, M1 - 0.10f, 0.16f);
        m->head_tilt = 0.09f * sinf((t - M1) * 3.6f) * grand + 0.10f * read + 0.06f * beam; m->head_dy = -0.9f * grand + 0.9f * read + 0.35f * flick * w + 0.5f * beam; m->head_dx = 0.9f * read + 1.2f * beam; m->lean = 0.03f * read + 0.09f * beam;
        m->look_x = lerp(0.62f * w, 0.75f, beam); m->look_y = lerp(0.60f * w, 0.65f, beam); m->brow_up = 0.8f * grand + 0.7f * beam; m->blink = 0.42f * read; m->expr = beam > 0.4f ? MX_GRIN : grand > 0.4f ? MX_HAPPY : MX_NEUTRAL; m->still = dead; m->mouth = say * lerp(1, 0.45f, read); return;
    }
    if (G0 < 11.0f) {                                                    /* it kills every time */
        float heart = fa_beat(t, 9.05f, 9.12f, 9.95f, 10.15f), ha = seg(t, T_LAUGH, T_LAUGH + 0.15f); m->front = 0.12f; m->lean = 0.17f - 0.12f * ha; m->head_dx = 1.4f * (1 - ha); m->head_dy = 0.6f * (1 - ha) - 0.5f * ha; m->head_tilt = 0.07f * sinf(t * 6.5f) * heart - 0.05f * ha; m->look_x = 0.8f; m->look_y = 0.6f * (1 - ha); m->brow_up = 0.6f;
        m->expr = ha > 0.4f ? MX_GRIN : MX_HAPPY; m->fan = 0.55f + 0.35f * ha; m->squash = 1 + 0.045f * ha * sinf(t * 25); m->mouth = fmaxf(say, 0.75f * ha); return;
    }
    if (G0 < 16.0f) {                                                    /* like a man unveiling a statue; and then a paw, quite ordinary */
        float wind = fa_beat(t, 11.5f, 11.72f, 11.76f, T_LIT), show = fa_beat(t, 11.78f, T_LIT, T_PALM - 0.16f, T_PALM - 0.02f), ask = seg(t, T_PALM - 0.05f, T_PALM + 0.12f);
        m->front = lerp(lerp(0.55f, 0.14f, seg(t, 11.72f, T_LIT)), 0.10f, ask); m->fan = 0.45f + 0.55f * fmaxf(wind, show); m->flutter = 0.12f + 0.55f * show; m->squash = 1 + 0.07f * wind + 0.03f * show - 0.09f * bump(t, T_LIT - 0.02f, 0.16f); m->lean = -0.07f * wind + 0.12f * show + 0.13f * ask;
        m->head_dy = -1.3f * wind - 0.6f * show + 0.5f * ask; m->head_tilt = -0.10f * wind + 0.06f * show + 0.04f * ask; m->head_dx = 1.0f * ask; m->brow_up = 0.9f * fmaxf(wind, show) + 0.35f * ask; m->expr = ask > 0.5f ? MX_NEUTRAL : MX_GRIN; m->look_x = 0.75f; m->look_y = lerp(0.2f, 0.7f, seg(t, 11.8f, 12.0f)); m->mouth = fmaxf(say, 0.55f * show * (t > M4 + 1.1f)); return;
    }
    if (G0 > 20.9f) { mayor_act_bob(m, (t - T_SET) / BEAT, 1); m->front = 0.75f; m->expr = MX_HAPPY; m->fan = 0.75f; m->mouth = 0.35f; return; }
    {   /* he has one wing in the air when he remembers */
        float s = t < T_FZ ? t : t < T_THAW ? T_FZ : t, no = seg(t, T_THAW, T_THAW + 0.13f), up = seg(s, 17.0f, 17.35f) * (1 - no), slide = seg(t, 18.86f, 18.98f);
        m->t = t < T_FZ ? f : t < T_THAW ? T_FZ * 30 : f - (T_THAW - T_FZ) * 30; m->front = lerp(0.80f, 0.96f, no); m->squash = 1 + 0.04f * up + 0.05f * bump(t, T_THAW, 0.24f); m->head_dy = -1.0f * up; m->head_tilt = -0.05f * up + 0.05f * no; m->look_x = lerp(0.50f, -0.15f, no) - 0.55f * slide; m->look_y = lerp(-0.75f, 0.05f, no);
        m->brow_up = 0.8f * up + 0.7f * no; m->fan = 0.75f; m->flutter = t >= T_FZ && t < T_THAW ? 0 : 0.14f; m->still = t >= T_FZ && t < T_THAW; m->expr = t < T_FZ ? MX_GRIN : slide > 0.5f || t < T_THAW ? MX_FIXED : MX_GRIN; if (m->still > 0.5f) m->mouth = 0.62f;
    }
}
/* where the pages are, for each shot he holds them in. (x, y) = the middle of the top edge */
static void pages_at(const Mayor *m, float t, float *x, float *y, float *a) {
    if (G0 < 9.0f) { float read = fa_beat(t, 6.22f, 6.46f, M3 - 0.02f, M3 + 0.10f), beam = seg(t, M3 - 0.02f, M3 + 0.14f), grand = fa_beat(t, M1, M1 + 0.3f, 5.1f, 5.3f); *x = m->x + 13.2f - 1.8f * read + 1.0f * beam; *y = m->y - 26.2f - 3.6f * read + 0.8f * grand + 5.0f * beam; *a = 0.10f - 0.08f * read + 0.18f * beam; return; }
    *x = m->x + 13.2f; *y = m->y - 24.0f; *a = 0.16f;
}
static void his_board(const Mayor *m) { sp_clipboard(m->x - 9.2f, m->y - 14.5f, 0.92f, -0.20f, 0, 0, G0 < 1.9f ? 2 : 3); }      /* under the far wing, behind him */
/* he, with everything his wings do. Each time a wing goes to a place */
static void mayor_now(float t) {
    Mayor m; mayor_solve(giggs, NULL, t * 30, &m); float nx, ny, fx, fy, w = 0, tx = 0, ty = 0; mayor_hand_at(&m, 1, &nx, &ny); mayor_hand_at(&m, 0, &fx, &fy);
    if (G0 < 1.9f) {                                                     /* the pages come up from Sunny */
        float go = seg(t, 0.32f, T_HAND - 0.05f), up = k_back(t, T_HAND + 0.02f, T_HAND + 0.24f, 0.9f), tok = bump(t, T_TOK1 - 0.02f, 0.12f) + bump(t, T_TOK2 - 0.02f, 0.12f), lift = bump(t, T_TOK1 - 0.12f, 0.12f) + bump(t, T_TOK2 - 0.09f, 0.09f), mess = 1 - 0.6f * seg(t, T_TOK1, T_TOK1 + 0.04f) - 0.4f * seg(t, T_TOK2, T_TOK2 + 0.04f);
        float px = lerp(GN_SX - 11.6f, m.x, up), py = lerp(GN_SY - 28.2f, m.y - 26.6f, up) + 1.5f * tok - 1.3f * lift - 3 * sinf(SP_PI * wd_clamp01(up)); int mine = t >= T_HAND;
        tx = mine ? px + 4.2f : lerp(nx, GN_SX - 14.6f, go); ty = mine ? py + lerp(1.5f, 6.0f, up) : lerp(ny, GN_SY - 26.4f, go); mayor_near_hand(&m, tx, ty, NULL, NULL); if (mine && up > 0.2f) mayor_far_hand(&m, lerp(fx, px - 4.2f, wd_clamp01(up)), lerp(fy, py + 6.0f, wd_clamp01(up)), NULL, NULL);
        his_board(&m); mayor_draw(&m); if (mine) { sheaf(px, py, 0.94f, lerp(-0.16f, 0, wd_clamp01(up)), mess, 0); feather_grip(mayor_hand_x[1], mayor_hand_y[1], 0.2f); if (up > 0.6f) feather_grip(mayor_hand_x[0], mayor_hand_y[0], -0.2f); } return;
    }
    if (G0 < 3.7f) {                                                     /* the far wing knocks. The near one has the pages */
        float in = seg(t, 2.70f, 2.92f), hit = fmaxf(bump(t, T_THUMP1 - 0.05f, 0.12f), bump(t, T_THUMP2 - 0.05f, 0.12f)), out = seg(t, 3.52f, 3.68f); mayor_far_hand(&m, lerp(lerp(fx, GN_HX - 5.0f + 3.4f * hit, in), fx, out), lerp(lerp(fy, GN_HY - 6.6f + 3.6f * hit, in), fy, out), NULL, NULL);
        mayor_near_hand(&m, m.x + 13.6f, m.y - 17.5f, NULL, NULL); his_board(&m); mayor_draw(&m); sheaf(m.x + 11.2f, m.y - 25.4f, 0.94f, 0.12f, 0, 0); feather_grip(mayor_hand_x[1], mayor_hand_y[1], 0.1f); return;
    }
    if (G0 > 20.9f) { float b = (t - T_SET) / BEAT, k = fabsf(sinf(SP_PI * b)); mayor_near_hand(&m, m.x + 15, m.y - 36 - 6 * k, NULL, NULL); his_board(&m); mayor_draw(&m); open_wing(mayor_hand_x[1], mayor_hand_y[1], 1, -0.9f, 0.34f, 0); return; }
    if (G0 < 9.0f || G0 > 17.0f) {                                       /* the far wing across his belly, with the pages; the near one talks */
        float x, y, a; pages_at(&m, t, &x, &y, &a); mayor_far_hand(&m, x - 3.9f, y + 7.4f, NULL, NULL);
        if (G0 < 9.0f) {
            float wel = fa_beat(t, M1 - 0.02f, M1 + 0.26f, 4.40f, 4.62f), ha = fa_beat(t, 4.40f, 4.78f, 5.12f, 5.36f), at = seg(t, 5.12f, 5.36f) * (1 - seg(t, 6.24f, 6.44f)), hold = seg(t, 6.24f, 6.44f) * (1 - seg(t, M3 - 0.04f, M3 + 0.05f)), you = seg(t, M3 - 0.04f, M3 + 0.12f), fl = 0; for (int k = 0; k < 3; k++) fl += bump(t, DOT[k] - 0.06f, 0.21f);
            w = fmaxf(fmaxf(wel, ha), fmaxf(fmaxf(at, hold), you)); float s = wel + ha + at + hold + you + 0.0001f; tx = (wel * (m.x + 16) + ha * (m.x + 25) + at * (x + 4.4f - 1.4f * fl) + hold * (x + 4.0f) + you * (m.x + 24.5f)) / s; ty = (wel * (m.y - 48.5f) + ha * (m.y - 38) + at * (y - 0.6f - 3.4f * fl) + hold * (y + 5.5f) + you * (m.y - 27)) / s;
        } else { float s = t < T_THAW ? fminf(t, T_FZ) : t, up = seg(s, 17.0f, 17.35f), no = seg(t, T_THAW, T_THAW + 0.15f); w = up; tx = lerp(m.x + 17.5f, m.x + 25.0f, no); ty = lerp(m.y - 48.5f, m.y - 33.0f, no) - 1.0f * bump(t, T_THAW + 0.15f, 0.2f); }
        if (w > 0) mayor_near_hand(&m, lerp(nx, tx, wd_clamp01(w)), lerp(ny, ty, wd_clamp01(w)), NULL, NULL);
        his_board(&m); mayor_draw(&m); sheaf(x, y, 0.94f, a, 0, G0 < 9.0f ? t : 0); feather_grip(mayor_hand_x[0] + 0.6f, mayor_hand_y[0], 0.1f);
        float hx = mayor_hand_x[1], hy = mayor_hand_y[1]; if (G0 < 9.0f) { if (t > 5.3f && t < M3) feather_grip(hx, hy, t < 6.3f ? -0.5f : -0.1f); else open_wing(hx, hy, 0.95f, t < 5 ? lerp(-1.25f, -0.35f, seg(t, 4.4f, 4.78f)) : 0.25f, 0.34f, t > 5); }
        else if (t < T_THAW) { wd_line(hx, hy, hx + 1.2f, hy - 6.0f, 2.3f, FS_INK); wd_line(hx, hy, hx + 1.2f, hy - 6.0f, 1.5f, quill(0)); wd_blob_ol(hx, hy, 2.2f, 2.0f, 0, PAL_PAINT(PAINT_CARAMEL, 1), FS_INK, WB_OUT | WB_SHADE); }      /* one feather, at the sky */
        else open_wing(hx, hy, 0.95f, -0.55f, 0.40f, 1);
        return;
    }
    if (G0 < 11.0f) { float heart = fa_beat(t, 9.0f, 9.1f, 9.95f, 10.15f); mayor_near_hand(&m, lerp(nx, m.x + 5.5f, heart), lerp(ny, m.y - 22.5f, heart), NULL, NULL); his_board(&m); sheaf(m.x - 9.5f, m.y - 24, 0.94f, 0.30f, 0, 0); mayor_draw(&m); return; }
    /* the sweep: up, round, and down to Sunny. Then it turns over */
    float wind = fa_beat(t, 11.5f, 11.72f, 11.78f, T_LIT - 0.02f), show = fa_beat(t, 11.80f, T_LIT, T_PALM - 0.18f, T_PALM - 0.06f), ask = k_back(t, T_PALM - 0.04f, T_PALM + 0.13f, 1.3f), arc = seg(t, 11.72f, T_LIT);
    if (ask > 0) { tx = lerp(m.x + 12, GN_SX - 14.8f, ask); ty = lerp(m.y - 22, GN_SY - 16.4f, ask); w = wd_clamp01(ask * 3); } else { float b = lerp(-1.12f, 0.42f, arc), R = lerp(20, 24, arc); tx = m.x + 7 + R * cosf(b); ty = m.y - 30 + R * sinf(b) + 0.9f * sinf(t * 9) * show; w = fmaxf(wind, show); }
    mayor_near_hand(&m, lerp(nx, tx, w), lerp(ny, ty, w), NULL, NULL); his_board(&m); sheaf(m.x - 9.5f, m.y - 24, 0.94f, 0.30f, 0, 0); mayor_draw(&m);
    if (ask > 0.3f) return;                                              /* that paw is over_the_edge()'s */
    if (w > 0.3f) open_wing(mayor_hand_x[1], mayor_hand_y[1], 1.05f, lerp(-1.2f, 0.5f, arc), 0.36f, 0);
}

/* ================================================================ BONEJANGLES */
static void bones_pose(float f, Bones *b, void *ctx) {
    (void)ctx; float t = f / 30; bones_default(b, -84, ST_FLOOR, 0.95f, f);
    if (t >= T_SET) { float s = (t - T_SET) / BEAT; bones_act_ribs(b, s, BEAT * 30, "1.35.2x."); bones_act_bob(b, s, 1); b->jaw = 0.15f + 0.2f * k_beat(s); return; }
    /* mallets up, waiting; and then ba, dum, CLACK */
    b->open = 0.9f; b->look = 0.5f; b->ribL = 1; b->ribR = 1; b->hitL = b->hitR = -0.25f; static const float H[3] = { 0, 0.13f, 0.30f };
    for (int k = 0; k < 3; k++) { float d = f - (T_RIM + H[k]) * 30; if (d < -3) continue; if (k == 2) { float w = seg(t, T_RIM + 0.18f, T_RIM + 0.26f); b->skull_tilt = -0.12f * w * (d < 0); b->lean = -0.05f * w * (d < 0); } if (d < 0) continue;
        float hit = expf(-d * 0.6f) * 1.2f - 0.2f; if (k == 0) b->hitL = hit; else if (k == 1) b->hitR = hit; else { b->hitL = b->hitR = hit; b->jaw = fmaxf(0, 0.95f - d * 0.10f); b->clack = d < 6 ? 1 - d / 6 : 0; b->skull_dy = 1.2f * expf(-d * 0.4f); }
        for (int r = 0; r < 6; r++) { float e = d - r * 0.6f; if (e >= 0 && (k == 2 || r == 1 + k * 2)) b->ring[r] = fmaxf(b->ring[r], expf(-e * 0.2f)); } }
}

/* ================================================================ SUNNY, below the stage: not a word */
static void low_pose(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f); pose_rest(p, GN_SX, GN_SY); p->plant = 1; act_idle(p, f, 81, 0.12f); p->turn = -0.29f; act_focus(p, -0.52f, -0.72f, -0.72f, 1); p->eyes = EY_DOT; p->mshape = MO_SMILE; p->smile = 0.2f; p->browL = p->browR = 0.15f; p->armR = 0.35f; p->armL = 0.35f; p->ears = 1;
    if (G0 < 1.9f) {                                                     /* two pages, up, as high as the arm goes */
        float gone = seg(t, T_HAND + 0.02f, T_HAND + 0.30f); p->sq = 1 + 0.05f * (1 - gone); p->lift = 0.8f * (1 - gone); p->armL = 0.9f; p->pawL = gone > 0.3f ? PW_MITT : PW_HOLD; rig_contact(p, 0, GN_SX - lerp(11.0f, 7.0f, gone), GN_SY - lerp(18.6f, 8.0f, gone), 1 - 0.7f * gone, 1); p->ears = 1.06f - 0.06f * gone; p->smile = 0.2f + 0.4f * gone; p->blink = bump(t, T_TOK1 - 0.02f, 0.13f); return;
    }
    if (G0 < 11.0f) {                                                    /* that was all of it? */
        float hm = fa_beat(t, 9.35f, 9.55f, 10.30f, 10.42f), round = fa_beat(t, T_LAUGH + 0.06f, T_LAUGH + 0.2f, 11.4f, 11.5f); p->head_tilt = 0.10f * hm; p->ears = 1 + 0.06f * hm; p->browL += 0.35f * hm; p->mshape = MO_FLAT; act_focus(p, lerp(-0.52f, 0.35f, round), lerp(-0.72f, 0.7f, round), lerp(-0.72f, 0.05f, round), 1); p->ears = 1 + 0.12f * bump(t, T_LAUGH + 0.04f, 0.3f); p->blink = bump(t, 9.3f, 0.13f) + bump(t, T_LAUGH + 0.05f, 0.12f); if (round > 0.6f) { p->mshape = MO_SMILE; p->smile = 0.35f; } return;
    }
    {   float lit = seg(t, T_LIT, T_LIT + 0.10f), joy = seg(t, T_CHEER + 0.10f, T_CHEER + 0.32f) * (1 - seg(t, 13.72f, 13.88f)), palm = seg(t, T_PALM + 0.06f, T_PALM + 0.20f), own = fa_beat(t, 14.08f, 14.24f, 14.62f, 14.74f), pip = G0 > 14.7f ? seg(t, T_POP + 0.03f, T_POP + 0.16f) : 0, off = seg(t, 16.16f, 16.32f);
        act_focus(p, lerp(lerp(-0.52f, -0.20f, own), -0.60f, pip), lerp(lerp(-0.72f, -0.25f, own), -0.85f, pip), lerp(lerp(lerp(-0.72f, -0.05f, palm * (1 - own)), 0.95f, own), lerp(0.40f, -0.85f, off), pip), 1);
        p->eyes = joy > 0.6f && t > 12.62f && palm < 0.5f ? EY_HAPPY : lit > 0.5f && t < 12.35f ? EY_WIDE : EY_DOT; p->ears = 1 + 0.20f * bump(t, T_LIT, 0.35f) + 0.08f * joy - 0.22f * seg(t, 14.2f, 14.5f) * (1 - pip) + 0.12f * bump(t, T_POP + 0.04f, 0.3f); p->browL = p->browR = 0.15f + 0.45f * lit * (1 - palm) + 0.2f * own; p->sq *= 1 + 0.05f * bump(t, T_LIT, 0.22f) + 0.03f * joy * fabsf(sinf(t * 9)); p->blush = 0.8f * joy;
        p->mshape = joy > 0.3f ? MO_SMILE : MO_FLAT; p->smile = 0.75f * joy; p->head_dy = 0.7f * own; p->blink = bump(t, T_LIT + 0.16f, 0.12f) + bump(t, 13.78f, 0.13f) + bump(t, 14.62f, 0.13f) + bump(t, T_POP + 0.01f, 0.12f); p->armR = 0.35f + 0.55f * joy;
        { float pat = bump(t, 14.24f, 0.13f) + bump(t, 14.42f, 0.13f), c = G0 > 14.7f ? 1 - seg(t, T_POP + 0.1f, T_POP + 0.35f) : own; if (c > 0) rig_contact(p, 1, GN_SX + 1.6f, GN_SY - 8.6f - 0.9f * pat, c, -1); } }
}
static void things(void) { sp_case_on(GN_SX + 25.5f, GN_SY - 1.0f, 0.95f, 0); sp_basket(GN_SX + 14.5f, GN_SY + 1.0f, 0.80f, 0, 0, 0.3f, 1); }
static void sunny_low(float t) {
    Skin u = sk_sunny(); u.s = 0.88f; rig_shadow = PAL_RAMP(RAMP_PEACH, 1); things(); rig_play(&u, low_pose, NULL, t * 30, NULL);
    if (t < T_HAND) { float x = rig_hand_x[0], y = rig_hand_y[0], a = -0.16f + 0.02f * sinf(t * 5); sp_page(x + 0.8f, y - 0.3f, 0.90f, a + 0.10f, 0, 0, 0, 1, 1); sp_page(x, y, 0.90f, a, 0, 0, 0, 1, 1); rig_grip(0, a, 0.8f); }
}

/* ================================================================ PIP. The patrol, reporting */
static void pip_low(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), up = k_back(t, T_POP, T_POP + 0.17f, 1.8f), sal = k_back(t, T_POP + 0.10f, T_POP + 0.22f, 1.3f), say = pip_talk(t), fs = seg(t, T_POP + 0.26f, T_POP + 0.38f);
    pose_rest(p, PX, PY + 26 * (1 - up)); p->turn = -0.06f; act_focus(p, -0.40f, -0.60f, -0.62f, 1); p->sq = 1 + 0.10f * bump(t, T_POP, 0.16f) - 0.09f * bump(t, T_POP + 0.17f, 0.16f); p->lean = 0.05f * sal; p->head_dy = -0.7f * sal + 0.5f * say; p->browL = p->browR = 0.38f * sal; p->eyes = EY_DOT; p->mshape = say > 0.02f ? MO_OPEN : MO_SMILE; p->mouth = say; p->smile = 0.55f; p->ears = 1 + 0.16f * bump(t, T_POP + 0.12f, 0.4f); p->blush = 0.3f;
    p->pawR = PW_PALM; rig_contact(p, 1, p->x + 5.0f, p->y - lerp(5.0f, 14.2f, sal), 1, -1); p->armL = 1.2f; p->elbL = -0.3f; p->pawL = PW_HOLD; rig_contact(p, 0, p->x - 6.8f, p->y - lerp(8.4f, 8.8f, fs), 1, 1); act_idle(p, f, 21, 0.14f); p->blink = bump(t, 15.70f, 0.13f);
}
static void flops_by_the_arm(float t, float a0, float sal) {             /* he hangs from Pip's paw; it flicks, and that's a salute */
    float s = 0.66f, sw = k_spring(t * 30, a0 * 30, 0.8f, 0.6f, 0.13f) + 0.06f * sinf(t * 3), gx, gy, a = lerp(0.14f, -0.04f, sal) + 0.08f * sw;
    sp_flops_grip(s, a, sal, &gx, &gy); sp_flops(rig_hand_x[0] - gx, rig_hand_y[0] - gy, s, a, 1, sw, sal, 0); rig_grip(0, 0.5f, 0.7f);
}
static Skin pip_skin(void) { Skin k = sk_pip(); k.s = 0.55f; k.extras &= ~RX_FLOPS; return k; }

/* ================================================================ the other way round: everybody's face */
static void face_pose(float f, Pose *p, void *ctx) {
    int i = *(int *)ctx; float t = tm(f); gn_rest(p, i, f);
    if (G0 < 12) {                                                       /* it kills */
        float at = T_LAUGH + 0.02f + ((i * 5) % 7) * 0.035f, w = seg(t, at, at + 0.14f), ha = sinf((t - at) * 26 + i); p->eyes = w > 0.5f ? EY_HAPPY : EY_DOT; p->mshape = w > 0.3f ? MO_OPEN : MO_SMILE; p->mouth = w * (0.55f + 0.2f * ha); p->smile = 0.35f + 0.6f * w; p->sq = 1 + w * 0.035f * ha - 0.05f * bump(t, at - 0.02f, 0.12f); p->head_dy = -0.9f * w + 0.4f * w * ha; p->lean = (i & 1 ? 0.07f : -0.07f) * w; p->head_tilt = (i & 1 ? 0.10f : -0.10f) * w; p->blush = 0.6f * w; p->turn = 0.1f * sinf(i * 1.9f); if (i % 3 == 0) { p->tears = 0; rig_contact(p, 0, p->x - 1.5f, p->y - 9, w, 1); } return;
    }
    if (G0 < 20) {                                                       /* one after the other, along the string */
        float at = T_LOOK + fabsf(GN_X[i] - RX_P) * 0.0058f, w = seg(t, at, at + 0.20f), left = GN_X[i] > GN_ONE ? -1.0f : 1.0f;
        p->turn = lerp(0, 0.38f * left, w); act_focus(p, lerp(0.15f * sinf(i * 2.1f), 0.50f * left, w), lerp(0.3f * sinf(i * 1.7f), 0.85f * left, w), lerp(0.1f, -0.85f, w), 1); p->head_dy = -0.6f * w; p->head_tilt = -0.05f * left * w; p->browL = p->browR = 0.35f * w; p->mshape = w > 0.5f && i % 3 == 1 ? MO_O : MO_SMILE; p->mouth = w > 0.5f && i % 3 == 1 ? 0.3f : 0; p->blink = bump(t, at + 0.02f, 0.12f); return;
    }
    float b = (t - T_SET) / BEAT + (i & 1), sway = sinf(SP_PI * b), l = fmaxf(0, sway), r = fmaxf(0, -sway); act_bob(p, b, 0.8f); p->lean = 0.10f * sway; p->head_tilt = -0.07f * sway; p->armL = 0.9f + 1.5f * l; p->armR = 0.9f + 1.5f * r; p->mshape = MO_OPEN; p->mouth = 0.35f + 0.2f * (i % 3 == 0); p->smile = 0.8f; p->eyes = i % 3 == 2 ? EY_DOT : EY_HAPPY; p->turn = 0.18f * sway; p->blush = 0.4f;
}
static void sunny_there(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f); pose_rest(p, RX_S, RY - 1); p->plant = 1; p->eyes = EY_DOT; p->pupil = 0.25f; p->mshape = MO_FLAT; p->armL = 0.3f; p->armR = 0.35f;
    if (G0 < 12) {                                                       /* that was all of it? */
        float l = seg(t, T_LAUGH + 0.06f, T_LAUGH + 0.18f), r = seg(t, T_LAUGH + 0.32f, T_LAUGH + 0.44f), go = seg(t, T_LAUGH + 0.42f, T_LAUGH + 0.56f); p->turn = lerp(0, -0.27f, l) + 0.40f * r; act_focus(p, lerp(0, -0.5f, l) + 0.85f * r, lerp(0, -0.8f, l) + 1.5f * r, 0.05f, 1); act_idle(p, f, 81, 0.1f); p->browL = 0.45f; p->browR = 0.12f; p->ears = 1 + 0.12f * bump(t, T_LAUGH + 0.04f, 0.3f); p->head_tilt = 0.06f * l; p->blink = bump(t, T_LAUGH + 0.27f, 0.12f); if (go > 0.4f) p->mshape = MO_SMILE; p->smile = 0.4f * go; return;
    } float w = G0 > 20 ? seg(t, 21.78f, 22.10f) : seg(t, T_LOOK + 0.03f, T_LOOK + 0.25f), wish = G0 > 20 ? seg(t, 22.35f, 22.7f) : 0;
    p->turn = lerp(0.05f, 0.29f, w); act_focus(p, lerp(0, 0.50f, w), lerp(0, 0.88f, w), lerp(0.1f, -0.85f, w), 1); p->head_dy = -0.6f * w; p->head_tilt = -0.05f * w; p->browL = p->browR = 0.18f + 0.2f * w; p->ears = 1 + 0.10f * w - 0.08f * wish; p->smile = 0.35f * wish; if (wish > 0.4f) p->mshape = MO_SMILE; p->armL = 0.3f; p->armR = 0.35f; act_idle(p, f, 81, 0.10f); p->blink = G0 > 20 ? bump(t, 22.30f, 0.14f) : bump(t, T_LOOK, 0.12f);
    if (G0 > 20) rig_contact(p, 0, RX_S - 1.4f, RY - 9.4f, seg(t, 22.0f, 22.3f), 1);                                                                            /* where a "1" would go */
}
static void pip_there(float f, Pose *p, void *ctx) {
    (void)ctx; float t = tm(f), say = pip_talk(t); pose_rest(p, RX_P, RY + 1); p->plant = 1; p->mshape = say > 0.02f ? MO_OPEN : MO_SMILE; p->mouth = say; p->smile = 0.5f; p->blush = 0.3f; p->armL = 1.2f; p->elbL = -0.3f; p->pawL = PW_HOLD;
    if (G0 > 20) { float b = (t - T_SET) / BEAT, sway = sinf(SP_PI * b); act_bob(p, b, 1); p->lean = 0.12f * sway; p->head_tilt = -0.08f * sway; p->eyes = EY_HAPPY; p->mshape = MO_OPEN; p->mouth = 0.5f; p->armR = 1.2f + 1.0f * fmaxf(0, -sway); p->turn = 0.2f * sway; rig_contact(p, 0, p->x - 6.8f, p->y - 9.4f - 1.4f * fmaxf(0, sway), 1, 1); return; }
    p->turn = 0.22f; act_focus(p, 0.42f, 0.85f, -0.85f, 1); p->head_dy = -0.5f; p->browL = p->browR = 0.8f; p->eyes = EY_DOT; rig_contact(p, 1, p->x + 7.4f, p->y - 9.4f, 1, -1); rig_contact(p, 0, p->x - 6.8f, p->y - 8.6f, 1, 1); act_idle(p, f, 21, 0.1f);
}
/* "It's on a lantern": a short arm that wants to be a long one, and one finger */
static void pip_points(float t) {
    float w = k_back(t, T_LOOK, T_LOOK + 0.15f, 1.4f), x0 = rig_hand_x[1], y0 = rig_hand_y[1], x = lerp(x0, RX_P + 11.6f, w), y = lerp(y0, RY - 18.0f, w), a = atan2f(gn_wire(GN_ONE) + 7 - y, GN_ONE - x); if (w <= 0.02f) return;
    const uint8_t cloth = PAL_PAINT(PAINT_SKY, 1), fur = PAL_PAINT(PAINT_BONE, 2);
    wd_line(x0, y0, x, y, 2.9f, FS_INK); wd_blob_ol(x0, y0, 1.2f, 1.2f, 0, cloth, FS_INK, WB_OUT); wd_line(x0, y0, x, y, 1.9f, cloth); wd_blob(x0, y0, 1.1f, 1.1f, 0, cloth, 0);
    float fx = x + cosf(a) * 3.4f, fy = y + sinf(a) * 3.4f; wd_line(x, y, fx, fy, 2.0f, FS_INK); wd_blob_ol(x, y, 1.7f, 1.6f, a, fur, FS_INK, WB_OUT | WB_SHADE); wd_line(x, y, fx, fy, 0.95f, fur);
}
static void laughing(float t) {
    wd_cam(-31, 0.5f, 2.5f); gn_fair(t); rig_lod = 1; gn_faces(face_pose, t, 0, 3); nf_pool(RX_S, RY + 1, 16, 3.6f); sp_basket(RX_S - 13.5f, RY + 1, 0.80f, 0, 0, 0.3f, 1);
    Skin u = sk_sunny(); u.s = 0.88f; rig_shadow = PAL_RAMP(RAMP_PEACH, 2); rig_play(&u, sunny_there, NULL, t * 30, NULL); gn_faces(face_pose, t, 4, 7); rig_lod = -1;
}
static void other_way(float t) {
    wd_cam(0, -16, 1.75f); gn_fair(t); gn_string(t, 0); nf_lost(t, GN_ONE, gn_wire(GN_ONE), 0.56f, 0, 0, 1, 1); rig_lod = 1;
    gn_faces(face_pose, t, 0, 4); nf_pool((RX_S + RX_P) * 0.5f, RY + 1, 24, 4.6f); wd_blob(RX_S, RY - 0.4f, 7, 1.2f, 0, PAL_RAMP(RAMP_PEACH, 2), 0); wd_blob(RX_P, RY + 1.4f, 4.4f, 0.8f, 0, PAL_RAMP(RAMP_PEACH, 2), 0);
    sp_basket(RX_S - 13.5f, RY + 1, 0.80f, 0, 0, 0.3f, 1); Skin u = sk_sunny(); u.s = 0.88f; rig_shadow = 0; rig_play(&u, sunny_there, NULL, t * 30, NULL);
    Skin k = pip_skin(); rig_shadow = 0; rig_play(&k, pip_there, NULL, t * 30, NULL); flops_by_the_arm(t, G0 > 20 ? 0 : T_LOOK, 0); if (G0 < 20) pip_points(t);
    gn_faces(face_pose, t, 4, GN_N); rig_lod = -1;
}

/* ================================================================ the shots */
static float jolt(float t) { return k_spring(t * 30, T_THUMP1 * 30, 1.0f, 0.95f, 0.22f) + k_spring(t * 30, T_THUMP2 * 30, 1.0f, 0.95f, 0.22f); }
static float cheer(float t) { return fa_beat(t, T_CHEER, T_CHEER + 0.45f, T_PALM + 0.05f, T_PALM + 0.16f); }
static void wide(float t, float cx, float cy, float z, float up) { gn_stage(t, cx, cy, z); bones_play(bones_pose, NULL, t * 30, NULL); gn_mic(0); mayor_now(t); st_curb(ST_NIGHT); if (t < T_SET) sunny_low(t); gn_crowd(t, 21, 1.2f, -104, 46, 8, 3, up, 0, 0, t < T_SET ? GN_SX : 999); rig_lod = -1; }
SHOT(a_wide, { CUT wide(ta, -32, -36, 1.75f, 0); gn_light(wd_sx(GN_MX), wd_sy(-30), 44, 74, wd_sx(GN_SX), wd_sy(-2), 30, 40); })
static void on_the_stage(float t) {                                       /* and this is the rest of him */
    if (t < T_PALM - 0.05f) { mayor_now(t); return; }
    int y = (int)wd_sy(ST_CURB) + 1; sp_save(); mayor_now(t); sp_only(0, 0, TW, y > 0 ? y : 0);
}
static void over_the_edge(float t) {                                      /* what he holds out to Sunny hangs in front of the stage */
    int x = (int)wd_sx(GN_MX + 9.0f), y = (int)wd_sy(ST_CURB), y1; if (y < 0) y = 0; sp_save(); mayor_now(t); y1 = (int)wd_sy(mayor_hand_y[1] - 0.4f); sp_only(x, y, TW - x, y1 > y ? y1 - y : 0);
    if (t > T_PALM + 0.02f) open_wing(mayor_hand_x[1] + 0.2f, mayor_hand_y[1] + 0.5f, 1.28f, -0.06f, 0.24f, 1);
}
static void two(float t, float cx, float cy, float z) {
    gn_stage(t, cx, cy, z); gn_mic(0); on_the_stage(t); st_curb(ST_NIGHT); if (t > T_PALM - 0.05f) over_the_edge(t); nf_pool(GN_SX, GN_SY + 1, 16, 3.6f); sunny_low(t);
}
SHOT(b_hand, { CUT two(ta, -8, -29, 2.3f); gn_crowd(ta, 25, 1.15f, -78, 58, 6, 9, 0, 0, 0, GN_SX - 2); rig_lod = -1; })
/* 20:00, in his round, happy hand */
static void tick_shot(float t) {
    static const uint8_t N[3] = { PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0) }; tk_vgrad(0, 0, TW, TH, N, 3); wd_cam(TW / 2.0f, TH / 2.0f, 1);
    for (int k = 0; k < 7; k++) nf_halo(10 + k * 37, 16 + (k * 53) % 40, 7, 13, FS_COL[k % 5], 1);
    for (int k = 0; k < 6; k++) nf_halo(6 + k * 46, 112 + (k * 29) % 36, 5, 10, wd_dk(FS_COL[(k + 2) % 5]), 1);
    sp_card(5, 99, 2, seg(t, T_TICK, T_TICK + 0.25f), 0); sp_wing(18, 116, 0.10f);
}
SHOT(c_tick, { CUT tick_shot(ta); })
static void mic_shot(float t) {
    gn_stage(t, -25.5f, -42, 4.2f);
    for (int q = 0; q < 2; q++) {                                        /* thump, behind him */
        float a = (t - (q ? T_THUMP2 : T_THUMP1)) * 30; if (a < 0 || a > 9) continue;
        for (int r = 0; r < 3; r++) { float R = 4.6f + a * 1.1f + r * 2.4f, lx = 0, ly = 0; if (a < r * 1.5f || a > 6 + r) continue; for (int i = 0; i <= 16; i++) { float b = 1.9f + 2.9f * i / 16, x = GN_HX + R * cosf(b), y = GN_HY + R * sinf(b); if (i) wd_line(lx, ly, x, y, 0.75f - 0.18f * r, r ? PAL_PAINT(PAINT_LEMON, 1) : PAL_WHITE); lx = x; ly = y; } }
    }
    mayor_now(t); gn_mic(jolt(t));
    st_curb(ST_NIGHT); rig_lod = -1;
}
SHOT(d_mic, { CUT mic_shot(ta); })
static void speech_shot(float t) {
    gn_stage(t, -19.0f, -38.5f, 3.1f); mayor_now(t); gn_mic(0); st_curb(ST_NIGHT);
    for (int k = 0; k < 3; k++) { float a = (t - DOT[k]) * 30; if (a < 0 || a > 5) continue; for (int e = 0; e < 3; e++) { float b = -2.35f + e * 0.75f, r0 = 12.6f + a * 0.5f, r1 = r0 + 2.4f * (1 - a / 5.5f); wd_line(-9 + cosf(b) * r0, -36 + sinf(b) * r0, -9 + cosf(b) * r1, -36 + sinf(b) * r1, 0.4f, PAL_WHITE); } }
    rig_lod = -1; words(t);
}
SHOT(e_speech, { CUT speech_shot(ta); })
SHOT(f_kills, { CUT two(ta, -8, -29, 2.3f); gn_crowd(ta, 25, 1.15f, -78, 58, 6, 9, 0, 0, 0, GN_SX - 2); rig_lod = -1; words(ta); })
SHOT(g_laugh, { CUT laughing(ta); })
static void burst(float x, float y, float a) {                                           /* what a hit looks like */
    if (a < 0 || a >= 6) return;
    for (int q = 0; q < 12; q++) { float r = q * 0.5236f + 0.2f, l = (q & 1 ? 26 : 36) + a * 2.2f, i = 14 + a * 3.0f, w = 0.10f * (1 - a / 7); wd_tri(x + cosf(r - w) * i, y + sinf(r - w) * i, x + cosf(r + w) * i, y + sinf(r + w) * i, x + cosf(r) * l, y + sinf(r) * l, q & 1 ? PAL_WHITE : PAL_PAINT(PAINT_LEMON, 1)); }
}
SHOT(h_rim, {
    CUT gn_stage(ta, -78, -35, 2.9f); burst(-84, -37, (ta - T_RIM - 0.30f) * 30); bones_play(bones_pose, NULL, ta * 30, NULL); st_curb(ST_NIGHT); gn_crowd(ta, 15, 1.2f, -118, -34, 5, 3, 0, 1, 0, 999); rig_lod = -1; words(ta);
})
static void unveil_shot(float t) {
    float on = seg(t, T_LIT, T_LIT + 0.07f); two(t, -8, -27.5f, 2.1f); gn_crowd(t, 25, 1.15f, -78, 62, 7, 9, cheer(t), 0, 0, GN_SX - 7);
    gn_light(wd_sx(GN_MX + 2), wd_sy(-34), 48, 78, wd_sx(GN_SX + 1), wd_sy(-3), on > 0 ? 35 - 4 * bump(t, T_LIT, 0.2f) : 0, 44); rig_lod = -1;
    if (t > T_LIT) { int a = (int)((t - T_LIT) * 30); tk_confetti(134, 40, a, 7); tk_confetti(196, 34, a - 3, 21); }
    words(t);
}
SHOT(i_unveil, { CUT unveil_shot(ta); })
static void pip_shot(float t) {
    gn_stage(t, -2.5f, -8.5f, 4.0f); on_the_stage(t); st_curb(ST_NIGHT); over_the_edge(t); nf_pool(GN_SX, GN_SY + 1, 16, 3.6f); sunny_low(t); Skin k = pip_skin(); rig_shadow = 0; rig_play(&k, pip_low, NULL, t * 30, NULL); flops_by_the_arm(t, T_POP + 0.32f, k_back(t, T_POP + 0.26f, T_POP + 0.40f, 1.5f)); rig_lod = -1; words(t);
}
SHOT(j_pip, { CUT pip_shot(ta); })
SHOT(k_look, { CUT other_way(ta); words(ta); })
static void none_shot(float t) { float s = t < T_FZ ? t : t < T_THAW ? T_FZ : t - (T_THAW - T_FZ); gn_stage(s, -17.0f, -40.0f, 3.1f); mayor_now(t); gn_mic(0); st_curb(ST_NIGHT); rig_lod = -1; words(t); }
SHOT(l_none, { CUT none_shot(ta); })
/* under his schedule: the clip, three pages, and one that isn't his. He does not turn it over */
static void grey_shot(float t) {
    static const uint8_t N[3] = { PAL_PAINT(PAINT_NAVY, 0), PAL_PAINT(PAINT_NAVY, 1), PAL_PAINT(PAINT_GRAPE, 0) }; tk_vgrad(0, 0, TW, TH, N, 3); wd_cam(TW / 2.0f, TH / 2.0f, 1);
    for (int k = 0; k < 7; k++) nf_halo(10 + k * 37, 16 + (k * 53) % 40, 7, 13, FS_COL[k % 5], 1);
    for (int k = 0; k < 6; k++) nf_halo(6 + k * 46, 112 + (k * 29) % 36, 5, 10, wd_dk(FS_COL[(k + 2) % 5]), 1);
    float in = seg(t, 19.2f, T_CLIP - 0.03f), snap = t >= T_CLIP, over = seg(t, T_OVER, T_OVER + 0.25f), c = cosf((1 - over) * SP_PI); int hop = (int)lroundf(wd_spring(t * 30, T_CLIP * 30, 2.0f, 0.95f, 0.3f) + wd_spring(t * 30, (T_OVER + 0.25f) * 30, 2.0f, 0.95f, 0.3f)), dy = (int)lroundf(96 * (1 - in));
    sp_board(hop, 0); sp_grey_crooked(62, 26 + hop + dy, 156, 190, -0.055f);
    for (int k = 2; k >= 0; k--) { static const int X[3] = { 25, 30, 34 }, Y[3] = { 22, 25, 28 }; sp_save(); sp_speech_page(X[k], Y[k] + hop + dy, 150, 160, k + 1, 1); sp_only(X[k], Y[k] + hop + dy, 150, 160); }
    if (c > 0.03f) { sp_card(5, 99, 3, 0, 0); sp_turn(29, 16, 178, 144, c, 1); }
    sp_board_clip(hop - (snap ? 0 : 3)); if (c < -0.03f) { int h = (int)(-c * 40); tk_rect(29, 10 + hop - h, 176, h, PAL_UI_CREAM); tk_frame(29, 10 + hop - h, 176, h + 1, PAL_PAINT(PAINT_CHOCOLATE, 1)); sp_board_clip(hop - (snap ? 0 : 3)); }
    { float out = seg(t, T_CLIP + 0.01f, T_CLIP + 0.12f); if (out < 1) sp_wing(lerp(196, 268, out), 132 + dy * 0.5f + 20 * out, SP_PI + 0.35f); } sp_wing(3, 118 + hop, 0.10f);
}
SHOT(m_grey, { CUT grey_shot(ta); })
SHOT(n_band, { CUT wide(ta, -50, -33, 1.85f, 0.75f); })
SHOT(o_up, { CUT other_way(ta); })

/* ================================================================ the sound */
static void band(double t0, double t1, float vol) {                      /* HaHaland Day, as in SC21 */
    static const int mel[16] = { 72, 76, 79, 76, 77, 81, 79, 0, 72, 76, 79, 84, 83, 79, 77, 76 }, bass[4] = { 48, 53, 55, 48 };
    for (int i = 0; ; i++) {
        double t = t0 + i * BEAT / 2; if (t >= t1) break;
        if (mel[i % 16]) tk_note(t, BEAT * 0.38, mel[i % 16], TKV_SQ25, vol * 0.5f);
        if (i % 2 == 0) tk_note(t, BEAT * 0.8, bass[(i / 8) % 4], TKV_TRI, vol * 0.7f);
        if (i % 4 == 0) tk_kick(t, vol * 0.4f);
        if (i % 4 == 2) tk_snare(t, vol * 0.3f);
        tk_hat(t, vol * 0.15f);
    }
}
static void hooray(double t, float len, float vol) { for (int v = 0; v < 12; v++) { double a = t + v * 0.035; int n = 58 + (v * 5) % 19; tk_slide(a, 0.2, n, n + 7, TKV_TRI, vol); tk_slide(a + 0.2, len, n + 7, n + 3, TKV_TRI, vol * 0.7f); } tk_slide(t, len + 0.2, 84, 78, TKV_NOISE, vol * 0.8f); }
static void laugh(double t, float vol) { for (int v = 0; v < 11; v++) { uint32_t h = tk_hash(v * 77u + 3); int n = 57 + (h % 20), k = 4 + (h >> 6) % 3; for (int i = 0; i < k; i++) tk_slide(t + v * 0.035 + i * (0.13 + (h >> 9) % 4 * 0.008), 0.085, n + 4 - i, n + 1 - i, TKV_TRI, vol * (1 - i * 0.11f)); } }
static void thump(double t) { tk_slide(t, 0.16, 44, 33, TKV_TRI, 0.34f); tk_note(t, 0.05, 40, TKV_NOISE, 0.22f); tk_slide(t + 0.02, 0.30, 34, 30, TKV_SINE, 0.16f); }
void tk_music(void) {
    for (int k = 0; k < 9; k++) { uint32_t h = tk_hash(k * 53u + 7); babble_line(0.02 + k * 0.30, 0.35 + (h >> 5) % 4 * 0.1, 56 + (h >> 9) % 17, 0.022f); }                                             /* the town, waiting */
    tk_slide(T_HAND, 0.14, 66, 78, TKV_NOISE, 0.10f); for (int k = 0; k < 2; k++) { double t = k ? T_TOK2 : T_TOK1; tk_note(t, 0.04, 62 + k * 3, TKV_NOISE, 0.20f); tk_note(t, 0.05, 55 + k * 3, TKV_TRI, 0.16f); }      /* tok, tok */
    tk_slide(T_TICK, 0.07, 74, 70, TKV_NOISE, 0.12f); tk_slide(T_TICK + 0.09, 0.14, 70, 84, TKV_NOISE, 0.15f);
    thump(T_THUMP1); thump(T_THUMP2); tk_slide(T_THUMP2 + 0.12, 0.28, 93, 96, TKV_SINE, 0.035f);
    line_at("a1_12_mayor_01", M1); for (int k = 0; k < 3; k++) { tk_slide(DOT[k] - 0.03, 0.12, 70 + k * 2, 84 + k * 2, TKV_NOISE, 0.17f); tk_note(DOT[k] + 0.12, 0.03, 66, TKV_NOISE, 0.08f); }                       /* fwip. fwip. fwip. */
    line_at("a1_12_mayor_02", M2); babble_line(M3, 0.75f, 70, 0.24f); babble_line(M3B, 1.0f, 67, 0.24f);
    laugh(T_LAUGH, 0.045f); laugh(T_LAUGH + 0.42, 0.030f);
    tk_snare(T_RIM, 0.26f); tk_snare(T_RIM + 0.13, 0.26f); tk_kick(T_RIM + 0.30, 0.3f); tk_note(T_RIM + 0.30, 0.14, 91, TKV_SQ50, 0.26f); for (int r = 0; r < 6; r++) tk_note(T_RIM + 0.30 + r * 0.021, 0.10, 96 - r * 3, TKV_SQ12, 0.09f);
    babble_line(M4, 1.05f, 70, 0.26f); tk_slide(11.72, 0.2, 60, 76, TKV_NOISE, 0.10f); tk_note(T_LIT, 0.05, 40, TKV_NOISE, 0.20f); tk_note(T_LIT, 0.12, 88, TKV_SINE, 0.10f); tk_sfx(T_LIT + 0.05, SFX_FANFARE, 0.16f); hooray(T_CHEER, 0.75f, 0.038f); babble_line(M4B, 0.75f, 65, 0.24f);
    for (int k = 0; k < 2; k++) tk_note(14.27 + k * 0.18, 0.05, 50, TKV_NOISE, 0.10f);                                                                                                                 /* no: nothing there */
    tk_slide(T_POP, 0.13, 60, 79, TKV_SQ25, 0.14f); tk_note(T_POP + 0.20, 0.03, 80, TKV_NOISE, 0.12f); tk_slide(T_POP + 0.33, 0.10, 76, 88, TKV_SINE, 0.10f); babble_line(P1, 0.62f, 77, 0.24f); babble_line(P2, 0.85f, 78, 0.24f);
    for (int k = 0; k < 7; k++) tk_note(T_LOOK + 0.05 + k * 0.055, 0.04, 70 + (k * 3) % 8, TKV_NOISE, 0.035f);
    tk_note(16.98, 0.5, 91, TKV_SINE, 0.06f); tk_note(17.05, 0.5, 98, TKV_SINE, 0.04f);         /* heads; and one small, pink sound */
    babble_line(M5, 1.0f, 69, 0.24f); babble_line(18.45, 0.5f, 74, 0.26f);
    tk_slide(19.2, 0.24, 66, 80, TKV_NOISE, 0.13f); tk_note(T_CLIP, 0.03, 84, TKV_SQ12, 0.20f); tk_note(T_CLIP + 0.02, 0.05, 60, TKV_NOISE, 0.20f); tk_slide(T_OVER, 0.18, 82, 62, TKV_NOISE, 0.12f); tk_note(T_OVER + 0.24, 0.05, 60, TKV_NOISE, 0.14f);
    band(T_SET, 23.0, 0.26f); hooray(T_SET + 0.1, 0.5f, 0.022f);
}
