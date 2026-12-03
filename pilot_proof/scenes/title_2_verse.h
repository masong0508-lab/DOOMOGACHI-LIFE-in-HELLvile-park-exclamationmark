/* title_2_verse.h - main title "Huggle Up!": the verse (bars 9-24). Included by title.c after title_kit.h and the sections before it.
 * Every shot is "static void s_NAME(float t, float len)": t = frames since the shot's first frame, len = its length.
 * Acting pass 2026-12-02 (notes: show/build/title_pass/sec_2/changes.md): whoever sings on screen sings from title_lip.h and
 * everyone else keeps the mouth shut; props change hands by contact; cameras are locked unless they follow; every crowd
 * member has its own clock. Helpers of this section are t2_*; egg_table and key_w are used by other sections, unchanged. */
#include "title_lip.h"

/* ============================================================== section helpers */
static int t2_gf(float gt) { return (int)floorf(gt + 0.01f); }
/* a rig singer at song frame gt: the group's mouth shape and openness (gain = how loud); a breath in on the 3 frames
 * before a line (chest up, shoulders up, mouth shut). Call it after the face is set: a shut face stays when it rests */
static void t2_sing(Pose *p, float gt, const unsigned char *V, const unsigned char *O, float gain) {
    int f = t2_gf(gt);
    if (lip_singing(V, f, 0)) { act_lip(p, lip_shape(V, f), gain * lip_open(O, f)); return; }
    if (lip_singing(V, f + 2, 1)) { p->sq *= 1.03f; p->shrugL += 0.6f; p->shrugR += 0.6f; }
}
/* the Mayor's beak on the LEAD line: shut on the M/B/P closures and in the rests */
static float t2_beak(float gt, float gain) {
    int f = t2_gf(gt), v = lip_shape(LIPV_LEAD, f);
    return (v == LV_MBP || v == LV_REST) ? 0 : gain * lip_open(LIPO_LEAD, f);
}
/* a contact shadow on the ground, for what the rig draws without one (the Mayor, props) */
static void t2_shadow(float x, float y, float rx, float ry) { uint8_t sh = PAL_RAMP(RAMP_PEACH, 4); wd_blob_ol(x, y + 0.3f, rx, ry, 0, sh, sh, 0); }
/* a sound word at twice the size (pops with an overshoot, rises a little, gone after 16 frames) */
static void t2_word2(const char *w, float sx, float sy, float age, uint8_t c, uint8_t oc) {
    if (age < 0 || age > 16) return;
    float s = k_back(age, 0, 4, 2.4f);
    tk_text_outline((int)(sx - tk_text_w(w, 2) * 0.5f), (int)(sy - 6 * s - age * 0.25f), w, c, oc, 2);
}
/* a saved copy of the frame: where a rig paw will be without leaving a drawing, and holes cut back into a drawing */
static uint8_t t2_fb[TH][TW];
static void t2_save(void) { memcpy(t2_fb, tk_fb, sizeof t2_fb); }
static void t2_hand_at(const Skin *k, PoseFn fn, void *ctx, float t, int hand, float *x, float *y) {
    t2_save(); rig_play(k, fn, ctx, t, NULL);
    *x = rig_hand_x[hand]; *y = rig_hand_y[hand];
    memcpy(tk_fb, t2_fb, sizeof t2_fb);
}
/* put back what was under a world circle (a bite out of a cloud or a muffin): the frame saved by t2_save */
static void t2_unpaint(float wx, float wy, float r) {
    float cx = wd_sx(wx), cy = wd_sy(wy), R = r * wd_z;
    for (int y = (int)(cy - R) - 1; y <= (int)(cy + R) + 1; y++) for (int x = (int)(cx - R) - 1; x <= (int)(cx + R) + 1; x++) {
        if ((unsigned)x >= TW || (unsigned)y >= TH) continue;
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
        if (dx * dx + dy * dy <= R * R) tk_fb[y][x] = t2_fb[y][x];
    }
}
/* only what lies inside a world rectangle stays of what was drawn since t2_save (a figure seen through a doorway);
 * with head > 0 a head (and its long ears) leaning out of it toward us stays too: hx, hy = the head's centre */
static void t2_clip_to(float x0, float y0, float x1, float y1, float head, float hx, float hy) {
    int a = (int)ceilf(wd_sx(x0) - 0.5f), b = (int)floorf(wd_sx(x1) - 0.5f), c = (int)ceilf(wd_sy(y0) - 0.5f), d = (int)floorf(wd_sy(y1) - 0.5f);
    float cx = wd_sx(hx), cy = wd_sy(hy), rx = 10.5f * wd_z, ry = 9.8f * wd_z, ex0 = wd_sx(hx - 9), ex1 = wd_sx(hx + 9), ey0 = wd_sy(hy - 22);
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
        if (x >= a && x <= b && y >= c && y <= d) continue;
        if (head > 0) {
            float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
            if (dx * dx + dy * dy <= 1 || (x >= ex0 && x <= ex1 && y >= ey0 && y <= cy)) continue;
        }
        tk_fb[y][x] = t2_fb[y][x];
    }
}

/* a layer: what was drawn since t2_save, above screen row ymax, kept to be stamped back on top later (a head in front of
 * a prop that is drawn after the body, because the rest of the body is behind something else) */
static uint8_t t2_lay[TH][TW], t2_lm[TH][TW];
static void t2_layer_grab(float ymax) {
    for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) { t2_lm[y][x] = y < ymax && tk_fb[y][x] != t2_fb[y][x]; t2_lay[y][x] = tk_fb[y][x]; }
}
static void t2_layer_put(void) { for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) if (t2_lm[y][x]) tk_fb[y][x] = t2_lay[y][x]; }

/* ============================================================== the crowd: every citizen its own clock (G5) */
typedef struct { float x, y, turn, look_x, look_y, amp, seed; int style; float land; const unsigned char *V, *O; float gain; } T2Bob;
enum { T2_KNEE, T2_HOP24, T2_SWAY, T2_CLAP };
static void t2_bobber(float t, Pose *p, void *ctx) {
    const T2Bob *b = ctx; uint32_t h = tk_hash((uint32_t)(b->seed * 13.0f + 5.0f));
    float gt = G0 + t, f = gt - (float)(h % 4u), amp = b->amp;       /* 0..3 frames late: the crowd ripples, it never switches */
    pose_rest(p, b->x, b->y); p->turn = b->turn;
    float w = b->land > 0 ? c01((fabsf(gt - b->land) - 9) / 5.0f) : 1;  /* the styles give way to the one unison hop */
    if (w > 0.01f) switch (b->style) {
    case T2_KNEE: act_bob(p, f / 10.0f, amp * w); break;                                      /* a knee bob, down ON the beat */
    case T2_HOP24:                                                                            /* a hop that lands ON beats 2 and 4 */
        if (w > 0.99f) { float B = 20 * floorf((f - 10) / 20) + 10; act_hop(p, f, B - 6, 6, 1.6f + 1.6f * amp); act_hop(p, f, B + 14, 6, 1.6f + 1.6f * amp); }
        else act_bob(p, f / 10.0f, 0.5f * amp * w);
        break;
    case T2_SWAY: { float n = floorf(f / 20), u = f - 20 * n, dir = ((int)n & 1) ? 1.0f : -1.0f;   /* a sway on the half bar */
        p->lean += 0.07f * amp * w * dir * (2 * k_ease(u, 0, 14) - 1); p->sq *= 1 - 0.025f * w * k_pulse(u, 0, 14);
        p->head_tilt -= 0.05f * amp * w * dir * (2 * k_ease(u, 2, 16) - 1); } break;
    default: { float B = 20 * floorf((f + 2 - 10) / 20) + 10, c = k_snap(f, B - 2, 2, 0.15f) * (1 - k_ease(f, B + 2, B + 9)) * w;   /* a clap ON 2 and 4 */
        p->armL = 0.75f + 0.6f * c; p->armR = 0.75f + 0.6f * c; p->elbL = 0.4f + 0.7f * c; p->elbR = 0.4f + 0.7f * c; act_bob(p, f / 10.0f, 0.4f * amp * w); } break;
    }
    if (b->land > 0) act_hop(p, gt, b->land - 6, 6, 3.0f + 1.6f * hashf(h + 5));
    p->eyes = hashf(h + 11) < 0.22f ? EY_HAPPY : EY_DOT; p->look_x = b->look_x + 0.2f * (hashf(h + 12) - 0.5f); p->look_y = b->look_y;
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.2f + 0.45f * hashf(h + 13);
    if (b->V) t2_sing(p, gt, b->V, b->O, b->gain);
    float lx = p->look_x, ly = p->look_y;
    act_idle(p, gt, b->seed, 0.6f);
    p->look_x = lx + 0.3f * (p->look_x - lx); p->look_y = ly + 0.3f * (p->look_y - ly);      /* the eyes stay on the subject */
}
/* a band of citizens; styles = a mask of T2_* (1 << style); the back row first */
static void t2_crowd(float x0, float x1, float y, int n, float t, uint32_t seed, float sc, float turn, float lx, float ly, unsigned styles, float land,
                     const unsigned char *V, const unsigned char *O, float gain) {
    int st[4], k = 0;
    for (int q = 0; q < 4; q++) if (styles & (1u << q)) st[k++] = q;
    for (int pass = 0; pass < 2; pass++) for (int i = pass; i < n; i += 2) {
        float u = (i + 0.5f) / n + (hashf(seed + i) - 0.5f) * 0.5f / n;
        Skin s = sk_citizen(seed + i); s.s *= sc;
        T2Bob b = { lerp(x0, x1, u), y + (i & 1) * 3 * sc, turn, lx, ly, 0.6f + 0.7f * hashf(seed * 3 + i), (float)(seed + i),
                    k ? st[tk_hash(seed * 5 + i) % (unsigned)k] : T2_KNEE, land, V, O, gain };
        rig_play(&s, t2_bobber, &b, t, NULL);
    }
}

/* ============================================================== VERSE (bars 9-24): the bounce */
/* V1 320-379: "Good morning, HaHaland!" - the Mayor conducts the town with his roller; each citizen bounces its own way;
 * "LAND!" (360) is the one moment they all land together */
static float t2_ictus(float gt) { float bf = gt - 10 * floorf(gt / 10); return bf < 6 ? k_out(bf, 0, 5) : 1 - powf((bf - 6) / 4, 1.8f); }
static void t2_m_plaza(float t, Mayor *m, void *ctx) {
    float gt = 320 + t, ic = t2_ictus(gt), ic2 = t2_ictus(gt - 2), even = (float)((int)floorf(gt / 10) & 1);
    mayor_default(m, 160, 32, 1.0f, gt);
    m->flutter = 0; m->expr = MX_HAPPY; m->fan = 0.45f + 0.08f * ic;
    m->armR = 1.4f + 0.75f * ic; m->reach = 3 * even * (1 - ic);      /* the baton: lowest ON the beat, a quick rebound, a float, a fast drop; a jab on 2 and 4 */
    m->armL = 0.58f + 0.63f * ic2;                                      /* the far wing: the same stroke, 2 frames later and smaller */
    mayor_act_bob(m, (gt - 1) / 10, 0.6f * (1 - k_ease(t, 27, 31) * (1 - k_ease(t, 47, 53))));   /* the beat dip gives way to "LAND!" */
    m->head_tilt=.06f*(ic2-.5f);m->lean=.035f*(1-ic)-.024f*ic2;
    m->legL=-1.2f;m->legR=1.2f;m->body_dy+=.45f*ic2;
    /* "LAND!" ON 360: a dip, then both wings up, the fan open, a stretch; the hat and wattle follow by themselves */
    float dip = k_pulse(t, 33, 6), up = k_back(t, 36, 40, 1.4f) * (1 - k_ease(t, 47, 55));
    m->squash *= 1 - 0.08f * dip + 0.05f * up; m->armL += (2.6f - m->armL) * up; m->fan += 0.35f * up; m->brow_up = 0.6f * up;
    if (t >= 30 && t < 56) m->expr = MX_GRIN;
    m->mouth = t2_beak(gt, 0.85f);
    /* the line ends: the baton up and held, the far wing down, the eyes go right: the fountain is due to answer */
    float end = k_ease(t, 53, 58);
    m->armR += (aim_arm(m, 260, -30) - m->armR) * end; m->reach *= 1 - end; m->armL += (0.8f - m->armL) * end * (1 - up);
    if (t >= 56) { m->expr = MX_NEUTRAL; m->look_x = 0.9f; m->look_y = -0.2f; m->brow_up = 0.7f * k_ease(t, 56, 58); }
}
static void t2_note(float x, float y, float age, uint8_t c) {         /* a small eighth note */
    float s = age < 3 ? k_back(age, 0, 3, 1.5f) : age > 20 ? 1 - (age - 20) / 4 : 1;
    if (s <= 0.05f) return;
    wd_blob_ol(x, y, 1.5f * s, 1.1f * s, -0.35f, c, PAL_PAINT(PAINT_JET, 1), WB_OUT);
    wd_line(x + 1.3f * s, y - 0.3f * s, x + 1.3f * s, y - 5.5f * s, 0.45f * s, PAL_PAINT(PAINT_JET, 1));
    wd_line(x + 1.3f * s, y - 5.5f * s, x + 3.2f * s, y - 3.6f * s, 0.45f * s, PAL_PAINT(PAINT_JET, 1));
}
static void s_plaza(float t, float len) {
    wd_cam(174, -12, 1.6f + 0.06f * (k_snap(t, 38, 2, 0.3f) - k_ease(t, 42, 50)));     /* locked; one bump ON "LAND!" */
    set_plaza(G0 + t); rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    unsigned all = (1u << T2_KNEE) | (1u << T2_HOP24) | (1u << T2_SWAY) | (1u << T2_CLAP);
    t2_crowd(112, 140, 22, 4, t, 300, 1.0f, 0.4f, 0.8f, -0.35f, all, G0 + 40, LIPV_GANG, LIPO_GANG, 0.8f);
    t2_crowd(203, 236, 22, 4, t, 400, 1.0f, -0.4f, -0.8f, -0.35f, all, G0 + 40, LIPV_GANG, LIPO_GANG, 0.8f);
    float bf = fmodf(G0 + t, 10), th = (bf < 2 || (t >= 33 && t < 44)) ? t : k_hold(t, 2);   /* on twos beside the cast, on ones on his hits */
    Mayor m; mayor_solve(t2_m_plaza, NULL, th, &m);
    t2_shadow(m.x, m.y, 9 * m.s, 1.8f * m.s);
    mayor_draw(&m);
    float a = PI * 0.5f - m.armR;
    roller(mayor_hand_x[1], mayor_hand_y[1], mayor_hand_x[1] + cosf(a) * 10, mayor_hand_y[1] + sinf(a) * 10);
    for (int j = 0; j < 3; j++) {                                      /* a note out of the hat on every beat */
        float B = 10 * floorf((G0 + t) / 10) - 10 * j, age = G0 + t - B;
        if (age < 0 || age >= 24) continue;
        float nx = 157 + 5 * (hashf((uint32_t)B) - 0.5f) - 0.12f * age + 1.2f * sinf(age * 0.35f + B), ny = -26 - age * 0.5f / wd_z;
        t2_note(nx, ny, age, (int)(B / 10) & 1 ? PAL_PAINT(PAINT_MAGENTA, 1) : PAL_PAINT(PAINT_TEAL, 1));
    }
}
/* V2 380-399: "(hee hee!)" - the Giggling Fountain, in front of the bandstand, answers 8 frames late, as it always does.
 * It misses its cue: it holds its breath (the water stops) 385-387, then giggles and squirts at 388 */
static void s_fountain(float t, float len) {
    wd_cam(FOUNT_X, FOUNT_Y - 22, 2.6f + 0.08f * k_snap(t, 6, 2, 0.4f));       /* locked; a snap-in as the late giggle comes */
    Banner b = { 0 }; b.n_amt = 1; b.n_scale = 1.2f;
    set_sky_dawn(G0 + t, 0.25f);
    { float cy = wd_cy; wd_cy = cy + 12; set_bandstand(G0 + t, &b, 0); wd_cy = cy; }   /* the stage stands farther back: its edge clears the cherubs' heads */
    t2_shadow(FOUNT_X, FOUNT_Y + 4.7f, 34, 4);
    float clk = t < 5 ? G0 + t : t < 8 ? G0 + 4 : G0 + t - 3;                    /* the water holds its breath for 3 frames */
    set_fountain(clk, t >= 8 ? 1 : 0, G0 + 4.9f);
    word("hee", wd_sx(FOUNT_X - 21), wd_sy(FOUNT_Y - 33), t - 8, PAL_PAINT(PAINT_MAGENTA, 0));      /* out of each mouth, with its squirt */
    word("hee!", wd_sx(FOUNT_X + 21), wd_sy(FOUNT_Y - 33), t - 18, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V3 400-449: "The sky is made of candy," - the newcomer on her way: she rides the pink bus in its roof hatch, the town's
 * candy clouds overhead, and bites a piece out of Kevin's cloud on a stick as she passes (CHOMP ON 430, "can-").
 * The camera rides with the bus; Kevin and his stall go by in front. The bus that stops at 650 pays this off */
static float t2_cbus_x(float t) { return -40 + 3 * t; }
static float t2_cbus_y(float t) { return 0.35f * sinf(t * 0.9f) * sinf(t * 0.37f); }
static void t2_c_sunny(float t, Pose *p, void *ctx) {
    pose_rest(p, t2_cbus_x(t) + 6, -28 + t2_cbus_y(t)); p->turn = 0.55f; p->step = 1;
    float spot = k_ease(t, 15, 19), reach = k_back(t, 23, 29, 1.3f) * (1 - k_ease(t, 32, 40)), back = k_pulse(t, 19, 5), chomp = k_snap(t, 28, 2, 0.25f) * (1 - k_ease(t, 32, 40));
    p->ears = 0.7f + 0.08f * sinf(t * 1.7f) + 0.28f * spot * (1 - k_ease(t, 33, 44)) + 0.15f * k_pulse(t, 31, 7);
    p->look_x = lerp(0.3f, 1.0f, k_ease(t, 12, 15)); p->look_y = -0.75f * (1 - k_ease(t, 12, 15));   /* the eyes find the cloud 3 frames before the head */
    p->head_tilt = -0.18f * (1 - spot) + 0.06f * spot;
    p->eyes = EY_SPARKLE; p->pupil = 0.8f;
    p->armL = 1.3f; p->elbL = 0.5f;                                    /* paws on the rim of the hatch */
    p->armR = 1.3f + 0.6f * reach; p->elbR = 0.5f - 0.35f * reach;      /* the reach for the cloud, key ON 430 */
    p->lean = -0.05f * back + 0.15f * reach; p->head_dx = 1.6f * chomp;   /* the head goes into the cloud's edge */
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.4f;
    if (t >= 27 && t < 30) p->eyes = EY_HAPPY;                           /* eyes squeezed for the chomp; the mouth stays shut */
    if (t >= 30) {                                                       /* she chews, mouth shut, blissful; then looks back at him */
        p->mshape = MO_CAT; p->sq *= 1 + 0.03f * k_pulse(t, 30, 16); p->head_dy = 0.4f * fabsf(sinf((t - 30) * 0.8f)) * (t < 46);
        p->eyes = t < 39 ? EY_HAPPY : EY_SPARKLE; p->look_x = -0.8f * k_ease(t, 38, 42); p->look_y = 0.1f;
    }
    p->sq *= 1 - 0.05f * chomp;
    act_idle(p, G0 + t, 21, 0.35f);
}
static void t2_c_kevin(float t, Pose *p, void *ctx) {
    pose_rest(p, 84, 10); p->turn = -0.5f;
    float sw = sinf((G0 + t) / 20 * PI);                                /* blissed out: a slow sway on the half bar */
    p->lean = 0.035f * sw; p->head_tilt = 0.05f * sinf((G0 + t - 4) / 20 * PI);
    float jolt = k_spring(t, 30, 0.3f, 0.9f, 0.2f), wide = k_ease(t, 33, 34) * (1 - k_ease(t, 40, 43));
    p->armL = 2.5f + jolt - 0.45f * k_out(t, 31, 35);                 /* he pulls his cloud down to safety */
    p->elbL = 0.25f; p->pawL = PW_HOLD;
    p->eyes = wide > 0.5f ? EY_WIDE : t >= 40 ? EY_DOT : EY_CLOSED; p->brow = 0.8f * wide;
    p->look_x = t < 30 ? -0.9f : lerp(-0.9f, 0.9f, k_ease(t, 31, 36)); p->look_y = t < 30 ? 0.1f : -0.15f;   /* the third eye watches the bus come and go */
    p->mshape = MO_CAT; p->smile = 0.25f;
    p->ears = 1 - 0.4f * k_pulse(t, 33, 6);
    float wave = k_ease(t, 41, 44) * (1 - k_ease(t, 49, 53));          /* a small, flat wave after the bus */
    p->armR = 0.35f + 1.5f * wave; p->elbR = 0.8f * wave + 0.3f * sinf((t - 41) * 0.9f) * wave;
    act_idle(p, G0 + t, 3, 0.5f);
}
static void t2_sky_clouds(float t, float par) {                       /* candy clouds that drift against the pan */
    for (int i = 0; i < 6; i++) {
        float x = fmodf(i * 61 - wd_cx * wd_z * par + 0.08f * t + 6000, 330) - 45, y = 12 + (i * 23) % 44;
        cloud(x, y + 1.5f, 0.75f + 0.22f * (i % 3), PAL_RAMP(RAMP_PASTEL_PINK, 6));
        cloud(x, y, 0.72f + 0.22f * (i % 3), i % 2 ? PAL_WHITE : PAL_RAMP(RAMP_PASTEL_PINK, 7));
    }
}
static void s_candy(float t, float len) {
    float bx = t2_cbus_x(t), by = t2_cbus_y(t);
    wd_cam(bx + 20, -32, 1.8f);                                         /* the camera rides with the bus */
    sky_day(); t2_sky_clouds(G0 + t, 0.22f);
    hills(-420, 15, PAL_RAMP(RAMP_GRASS, 6), 50);
    ground(PAL_RAMP(RAMP_PEACH, 6), -3);
    wd_rect(-3000, -2.5f, 6000, 6.5f, PAL_RAMP(RAMP_PEACH, 5), 0);        /* the road */
    for (int k = -60; k < 60; k++) wd_rect(k * 16.0f, 0.4f, 7, 0.8f, PAL_RAMP(RAMP_PEACH, 7), 0);
    for (int i = 0; i < 4; i++) {                                       /* exhaust, left behind in the air */
        float age = fmodf(t + i * 3.5f, 14), ex = t2_cbus_x(t - age) - 33 - age * 0.4f;
        wd_blob_ol(ex, -4 - age * 0.35f, 1.6f + age * 0.18f, 1.3f + age * 0.15f, 0, PAL_WHITE, PAL_GRAY_L, age < 9 ? WB_OUT : 0);
    }
    /* the open hatch lid stands up behind her; she is drawn, then the bus hides her below the roof */
    wd_quad(bx - 0.5f, -39.5f + by, bx + 1.6f, -39.5f + by, bx - 2.2f, -51 + by, bx - 4.3f, -50.4f + by, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0));
    Skin s = sk_sunny(); rig_shadow = 0;
    t2_save(); rig_play(&s, t2_c_sunny, NULL, t, NULL);
    t2_layer_grab(wd_sy(-39.4f + by));                                  /* her head and ears, for after the bite */
    bus(bx, by, 1, 0);
    wd_line(bx + 0.5f, -39.4f + by, bx + 11.5f, -39.4f + by, 1.1f, PAL_PAINT(PAINT_BUBBLEGUM, 0));    /* the rim of the hatch, in front of her */
    /* Kevin's stall and Kevin, on the near pavement (y 10): they go by in front of the bus */
    wd_rect(-3000, 4, 6000, 400, PAL_RAMP(RAMP_PEACH, 6), 0); wd_line(-3000, 4, 3000, 4, 0.6f, PAL_RAMP(RAMP_PEACH, 4));
    float cy = wd_cy; wd_cy = cy - 10; fair_stall(109, 40, PAL_PAINT(PAINT_ROSE, 2), NULL, 0); wd_cy = cy;
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    Skin k = sk_kevin(); int lod = rig_lod; rig_lod = 1;               /* close enough that his third eye can be seen to look */
    rig_play(&k, t2_c_kevin, NULL, t, NULL);
    rig_lod = lod;
    float hx = rig_hand_x[0], hy = rig_hand_y[0], jx = 1.5f * k_spring(t, 30, 1, 0.9f, 0.16f), cx = hx - 2 + jx, ccy = -46 + 0.5f * sinf(t * 0.25f) + 0.8f * k_spring(t, 30, 1, 0.7f, 0.2f) + 10 * k_out(t, 31, 35);
    wd_line(hx, hy, cx, ccy + 5, 0.8f, PAL_RAMP(RAMP_WOOD, 5));
    if (t >= 30) t2_save();
    for (int i = 0; i < 6; i++) { float a2 = i * 1.047f; wd_blob_ol(cx + cosf(a2) * 6, ccy + sinf(a2) * 4.5f, 5.5f, 4.6f, 0, PAL_RAMP(RAMP_PASTEL_PINK, 6), PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE); }
    wd_blob_ol(cx, ccy, 8.5f, 6.5f, 0, PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_RAMP(RAMP_PASTEL_PINK, 7), 0);
    if (t >= 30) {                                                       /* the bite: a scalloped bite out of the cloud's bottom, where her mouth went in */
        t2_unpaint(cx - 9.5f, ccy - 1.5f, 3.6f); t2_unpaint(cx - 10.0f, ccy + 2.8f, 3.2f);
        for (int q = 0; q < 3; q++) { float age = t - 30 - q; if (age >= 0 && age < 12) wd_blob_ol(cx - 11 - age * (0.6f + 0.3f * q), ccy - 3 + q * 2 + age * age * 0.06f, 1.0f, 0.9f, 0, PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_PAINT(PAINT_ROSE, 1), WB_OUT); }
        tk_sparkles((int)wd_sx(cx - 6), (int)wd_sy(ccy), (int)(t - 30), 9, 12);
    }
    rig_grip(0, PI * 0.5f, 0.8f);
    if (t >= 31) t2_layer_put();                                         /* once the bite is taken her head passes in front of it */
}
/* V4 450-479: everyone bounces; Mascotty, dead centre, does not move a pixel. A citizen hops into her ON 470 and bounces off */
typedef struct { float x, y, turn, seed; int grp, cheer; } T2Masc;
static void t2_masc_bob(float t, Pose *p, void *ctx) {
    const T2Masc *b = ctx; uint32_t h = tk_hash((uint32_t)(b->seed * 13.0f + 5.0f));
    float gt = G0 + t, f = gt - (float)(h % 3u), hg = 3 + 2 * hashf(h + 3);
    pose_rest(p, b->x, b->y); p->turn = b->turn;
    float air = 0;
    if (b->grp == 0) { act_hop(p, f, 454, 6, hg); act_hop(p, f, 464, 6, hg * 0.85f); air = k_pulse(f, 454, 6) + k_pulse(f, 464, 6); }       /* lands ON 460, 470 */
    else { act_hop(p, f, 449, 6, hg * 0.8f); act_hop(p, f, 459, 6, hg); act_hop(p, f, 469, 6, hg * 0.9f); air = k_pulse(f, 459, 6) + k_pulse(f, 469, 6); }   /* 455, 465, 475 */
    act_bob(p, f / 10.0f, 0.5f);
    if (b->cheer) act_cheer(p, 0.6f * c01(air * 1.4f));
    p->eyes = hashf(h + 11) < 0.4f ? EY_HAPPY : EY_DOT; p->look_x = 0.3f * (hashf(h + 12) - 0.5f); p->look_y = -0.1f;
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.3f + 0.4f * hashf(h + 13);
    t2_sing(p, gt, LIPV_LEAD, LIPO_LEAD, 0.7f);                         /* the held "dy" to 459, then a rest; a breath for "five" */
    act_idle(p, gt, b->seed, 0.5f);
}
#define T2_BUMP_X 26.0f
#define T2_BUMP_IN 5.5f
static void t2_masc_bump(float t, Pose *p, void *ctx) {             /* the back-row citizen right of her: sideways into her, ON 470 */
    const T2Masc *b = ctx; float gt = G0 + t, in = c01((t - 14) / 6.0f);
    pose_rest(p, b->x, b->y); p->turn = -0.55f; p->step = 1;
    act_bob(p, gt / 10.0f, 0.6f * (1 - k_ease(t, 10, 13)));
    act_hop(p, t, 14, 6, 3.5f);
    p->x -= t < 20 ? T2_BUMP_IN * in * in : T2_BUMP_IN * (1 - k_out(t, 20, 27)) - 1.6f * k_spring(t, 20, 1, 0.8f, 0.3f);   /* he speeds up into her, stops dead, is knocked back */
    if (t >= 20 && t < 22) p->sq *= 0.85f;
    p->lean = -0.12f * k_pulse(t, 13, 8) + 0.1f * k_pulse(t, 20, 6);
    p->eyes = t >= 22 && t < 29 ? EY_DIZZY : EY_HAPPY; p->look_x = -0.5f;
    p->mshape = t >= 20 && t < 29 ? MO_O : MO_SMILE; p->mouth = t >= 20 && t < 29 ? 0.35f : 0; p->smile = 0.4f;
    if (t < 10) t2_sing(p, gt, LIPV_LEAD, LIPO_LEAD, 0.7f);
    p->ears = 1 - 0.5f * k_pulse(t, 20, 8);
    act_idle(p, gt, b->seed, 0.4f);
}
static void s_mascotty(float t, float len) {
    wd_cam(0, -22, 2.2f);                                              /* locked: the one thing that must not move does not */
    sky_day(); hills(-200, 8, PAL_RAMP(RAMP_GRASS, 6), 50); ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    lanterns(-80, 80, -66, 8, 5, NULL, G0 + t);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    static const float BX[7] = { -52, -40, -28, -17, 19, 35, 50 };
    for (int pass = 0; pass < 2; pass++) for (int i = pass; i < 7; i += 2) {   /* the back row, farther ones first */
        Skin s = sk_citizen(510 + i); s.s *= 0.9f;
        T2Masc b = { BX[i], (i & 1) * 3.0f, i < 4 ? 0.3f : -0.3f, (float)(510 + i), (i * 5 + 1) % 3 == 0, i == 2 || i == 6 };
        rig_play(&s, t2_masc_bob, &b, t, NULL);
    }
    mascotty(0, 4, 1.0f);
    static const float FX[4] = { -44, -27, T2_BUMP_X, 45 };
    for (int i = 0; i < 4; i++) {                                       /* the front row, clear of her and of the frame edges */
        Skin s = sk_citizen(530 + i * 3);                               /* the one right of her (i 2) is the bumper: at her side, so it is a real contact */
        T2Masc b = { FX[i], 10, i < 2 ? 0.35f : -0.35f, (float)(530 + i * 3), i & 1, i == 1 };
        rig_play(&s, i == 2 ? t2_masc_bump : t2_masc_bob, &b, t, NULL);
    }
    word("boink", wd_sx(16), wd_sy(-34), t - 20, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V5 480-519: "five hundred friendly" - Nana sets down the second pie (two of everything) ON 490 and waves a floury paw at us */
static void pie(float x, float y, float sq) {
    wd_blob_ol(x, y - 2 * sq, 7, 3.2f * sq, 0, PAL_PAINT(PAINT_HONEY, 1), INK, WB_OUT | WB_SHADE); wd_blob_ol(x, y - 3.2f * sq, 5.6f, 2.0f * sq, 0, PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_CHERRY, 0), WB_OUT);
    wd_rect(x - 7, y - 1.5f, 14, 2, PAL_GRAY_L, INK);
}
/* the wave's elbow, keyed: out ON 505, in ON 510, out ON 515 (slow and round: eased, the forearm drags by itself) */
static float t2_n_wave(float t) {
    static const float K[6] = { 0.0f, -0.65f, 0.05f, -0.65f, 0.0f, 0.0f };   /* the in strokes stop beside her head: the paw never crosses her glasses */
    float u = (t - 20) / 5; if (u < 0) return K[0];
    int i = (int)u; if (i >= 5) return K[5];
    return K[i] + (K[i + 1] - K[i]) * k_ease(u - i, 0, 1);
}
static void t2_n_nana(float t, Pose *p, void *ctx) {
    float gt = G0 + t;
    pose_rest(p, 0, 0); p->turn = 0;
    /* the pie: a lift (3 frames), lowered, set down ON 490 with a lean toward it; the paw lets go and goes home */
    float lift = k_pulse(t, -1, 5), du = c01((t - 3) / 7.0f), down = du * du * (1.6f - 0.6f * du), rel = k_ease(t, 12, 22);   /* down: slow off the lift, fastest INTO the counter ON 490 */
    p->lean = -0.2f * down * (1 - k_ease(t, 12, 24)) + 0.03f * k_pulse(t, 20, 10);
    p->armL = lerp(1.15f, 0.45f, down) + 0.18f * lift; p->elbL = lerp(1.55f, 1.3f, down);
    p->armL += (0.3f - p->armL) * rel; p->elbL += (0.6f - p->elbL) * rel;
    p->pawL = t < 11 ? PW_HOLD : t < 14 ? PW_SPREAD : PW_MITT;
    if (t >= 6 && t < 12) p->drag = -1;                                 /* the paw stays on the plate */
    p->sq *= 1 - 0.04f * k_pulse(t, 8, 5);
    /* the wave: the arm rises 492-500, top ON 500; out 505, in 510, out 515; the body sways against the paw */
    float rise = k_ease(t, 12, 20), w = t2_n_wave(t), out = c01((0.75f - w) / 1.2f) * rise;
    p->armR = 0.35f + 2.3f * rise; p->elbR = 0.3f * (1 - rise) + w * rise;
    p->lean += -0.05f * out; p->head_tilt = 0.08f * out - 0.04f * down;
    /* the face: she watches the pie go down, then sings to us with her happy eyes */
    p->eyes = t < 11 ? EY_DOT : EY_HAPPY; p->look_x = -0.8f; p->look_y = 0.8f;
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.5f;
    t2_sing(p, gt, LIPV_LEAD, LIPO_LEAD, 1.0f);
    act_idle(p, gt, 11, 0.5f);
}
static void s_nana(float t, float len) {
    wd_cam(0, -26, 2.7f);                                              /* locked: the stall fills the width */
    fair_backdrop(G0 + t, -100, 100);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    fair_stall(0, 62, PAL_PAINT(PAINT_LAVENDER, 2), "NANA'S BAKES", 1);
    Skin n = sk_nana();
    float px, py; t2_hand_at(&n, t2_n_nana, NULL, t < 10 ? t : 10, 0, &px, &py);   /* where her paw sets the pie down */
    rig_play(&n, t2_n_nana, NULL, t, NULL);
    float hx = rig_hand_x[1], hy = rig_hand_y[1];
    wd_rect(-31, -12, 62, 12, PAL_PAINT(PAINT_LAVENDER, 2), INK);
    pie(14, -12, 1);
    if (t < 10) { pie(px, py - 2, 1); if (py < -12.5f) rig_grip(0, 0, 2); }   /* her paw under the plate; then behind the counter's edge */
    else pie(px, py - 2, t < 12 ? 0.82f : t < 13 ? 1.06f : 1.0f);
    for (int s = 0; s < 3; s++) {                                       /* flour, at the end of each stroke only */
        float age = t - 25 - s * 5;
        if (age < 0 || age >= 11) continue;
        for (uint32_t i = 0; i < 5; i++) {
            float a = hashf(i + s * 7) * 2 * PI, sp = 0.5f + 0.5f * hashf(i + s * 7 + 20);
            wd_blob_ol(hx + cosf(a) * age * sp * 1.4f, hy - 1 + sinf(a) * age * sp - age * 0.25f, 1.4f - age * 0.1f, 1.2f - age * 0.09f, 0, PAL_WHITE, PAL_PAINT(PAINT_BONE, 1), WB_OUT);
        }
    }
    t2_word2("x2", wd_sx(0), wd_sy(-2), t - 10, PAL_PAINT(PAINT_MAGENTA, 1), PAL_WHITE);
}
/* V6 520-559: "-ly neighbors, and the" - FREE HUGS. Father Fuzz's arms are open to the whole town; Pip marches in on patrol,
 * clicks heels ON 530 and salutes ON 533 (no thanks: on duty); Fuzz reads it and gives a thumbs-up ON 540; Pip marches on */
static void t2_h_fuzz(float t, Pose *p, void *ctx) {
    float gt = G0 + t;
    pose_rest(p, 22, -2.5f); p->plant=1;
    /* Fuzz notices the smaller visitor, then turns his head before the
     * shoulders and reads the salute. His welcoming gesture stays open. */
    float eye=k_ease(t,1,7),head=k_ease(t,3,11),body=k_ease(t,5,15);
    p->turn=-0.12f-0.24f*body;
    float low = k_ease(t, 14, 20), thumb = k_snap(t, 17, 3, 0.12f) * (1 - k_ease(t, 33, 39)), nod = k_ease(t, 20, 23) * (1 - k_ease(t, 23, 28));
    p->armL = lerp(1.6f, 0.45f, low); p->elbL = lerp(0.3f, 0.5f, low);
    p->armR = lerp(1.6f, 0.45f, low); p->elbR = 0.3f;
    p->armR += (1.9f - p->armR) * thumb; p->elbR += (1.2f - p->elbR) * thumb;
    if (thumb > 0.4f) p->pawR = PW_THUMB;
    p->head_dy = 1.0f * nod; p->sq *= 1 + 0.02f * k_pulse(t, 0, 12);
    if (t < 13) { p->eyes = EY_HAPPY; }
    else if (t < 28) { p->eyes = EY_DOT; p->look_x = -1; p->look_y = 0.45f; p->blink = t >= 15 && t < 17; if (t >= 20) { p->eyes = EY_HAPPY; } }
    else { p->eyes = EY_DOT; p->look_x = lerp(-0.9f, -0.25f, k_ease(t, 28, 40)); p->look_y = 0.45f;   /* his eyes stay on Pip, who marches past below him */ p->lidlo = 0.3f; }
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.5f;
    t2_sing(p, gt, LIPV_LEAD, LIPO_LEAD, 0.9f);
    act_focus(p,-0.20f-0.44f*head+0.14f*k_ease(t,29,39),-0.2f-0.7f*eye,0.15f+0.43f*eye,1);
    p->browL+=0.15f*nod;p->head_tilt-=0.07f*head;
    act_idle(p, gt, 5, 0.24f);
}
static void t2_h_pip(float t, Pose *p, void *ctx) {
    pose_rest(p, -50, 6);
    float sal = k_snap(t, 10, 3, 0.15f) * (1 - k_snap(t, 26, 2, 0.1f));
    float face=k_ease(t,6,12)*(1-k_ease(t,23,30));
    p->turn=0.88f-0.58f*face; /* no snap between walking and the salute */
    if (t < 27) act_walk_to(p, t, -12, 10, -50, -24, 6); else act_walk_to(p, t, 27, 60, -24, 22, 9);
    act_hop(p, t, 8, 2, 1.2f);                                           /* a heel click, landing ON 530 */
    p->armL = 0.9f; p->elbL = -1.0f;                                    /* Mr. Flops under the left arm */
    p->armR = p->armR + (3.8f - p->armR) * sal; p->elbR = -1.6f * sal;   /* the paw ends at his brow; the chin tucks to meet it */
    p->head_tilt = -0.16f * sal; p->head_dy = 0.8f * sal; p->sq *= 1 + 0.025f * sal;
    act_focus(p,0.86f-0.27f*face,0.73f+0.17f*face,-0.22f-0.43f*face,1);
    p->pawR=sal>0.30f?PW_PALM:PW_MITT;
    /* At this scale the hand cannot reach above the forehead without
     * stretching. A small, readable salute beside the cheek, not ON it. */
    rig_contact(p,1,p->x+6.25f,p->y-12.6f,c01(sal),-1);
    p->eyes = EY_DOT; p->scowl = 0.14f * sal;
    p->mshape = MO_FLAT; p->mouth = 0;
    if (t >= 13 && t < 26) act_hold(p, t, 13, 5);
}
static void s_hugs(float t, float len) {
    wd_cam(-2, -26, 2.3f);                                             /* locked */
    fair_backdrop(G0 + t, -100, 100);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    fair_stall(22, 48, PAL_PAINT(PAINT_SKY, 2), "FREE HUGS", 1);
    Skin f = sk_fuzz(), p = sk_pip(); p.s = 0.62f;
    rig_play(&f, t2_h_fuzz, NULL, t, NULL);
    wd_rect(-2, -12, 48, 12, PAL_PAINT(PAINT_SKY, 2), INK);
    rig_play(&p, t2_h_pip, NULL, t, NULL);
    if (t >= 13 && t < 17) tk_star((int)wd_sx(rig_hand_x[1] + 1.5f), (int)wd_sy(rig_hand_y[1] - 2.5f), t < 15 ? 3 : 2, PAL_WHITE);
}
/* V7 560-609: "and the paint is always handy!" (hero) - the Mayor, humming, sees the old word MINGLE on the banner; the take;
 * the wind-up; the roller lands ON 580 and the fresh GIGGLE paint follows it across the word; smug, he sings "han-dy" */
static void banner_set(float t, const Banner *b) { set_sky_dawn(G0 + t, 0.25f); set_wall(t); set_bandstand(G0 + t, b, 0); set_fountain(G0 + t, 0, 0); set_ladder(); }
#define T2_MX (LADDER_X + 1)
#define T2_MY (-34.5f)
/* where the roller head is, frames since 560 (h). *front = 1 when it is in front of him */
static void t2_roller_at(float h, float *rx, float *ry, int *front) {
    float shx = T2_MX + 6.5f, shy = T2_MY - 23.5f;
    if (h < 17) {                                                        /* on his shoulder, then raised for the wind-up */
        float w1 = k_ease(h, 10, 15), w2 = k_ease(h, 14, 17), take = k_pulse(h, 5, 6);
        *rx = -97.5f + 0.5f * w1 + 0.5f * w2; *ry = -86 - 2 * take - 5 * w1 - 6 * w2 + 1.0f * sinf(h * 0.6f) * (1 - w1);
        *front = 0; return;
    }
    if (h < 20) {                                                        /* the slam: an arc round his shoulder, contact ON 580 */
        float u = c01(k_snap(h, 17, 3, 0.15f)), a0 = atan2f(-97 - shy, -97 - shx), a1 = atan2f(N_CY - shy, LET_X0 + 2 - shx);
        float r0 = hypotf(-97 - shx, -97 - shy), r1 = hypotf(LET_X0 + 2 - shx, N_CY - shy), a = a0 + (a1 - a0) * u, r = r0 + (r1 - r0) * u;
        *rx = shx + cosf(a) * r; *ry = shy + sinf(a) * r; *front = h >= 18.5f; return;
    }
    if (h < 26) { *rx = lerp(LET_X0 + 2, -8, k_out(h, 20, 26)); *ry = N_CY + 0.6f * sinf(h * 2.1f); *front = 1; return; }   /* the sweep */
    float back = k_ease(h, 26, 28);                                      /* the handle snaps short: up like a trophy */
    *rx = lerp(-8, -76, back); *ry = lerp(N_CY, -82, back) + 1.2f * k_spring(h, 28, 1, 0.8f, 0.25f) - 1.0f * k_spring(h, 40, 1, 0.6f, 0.15f);
    *front = 1;
}
static void t2_m_shoulder(const Mayor *m, float *x, float *y) {
    float live = 1 - c01(m->still), br = sinf(m->t * 0.16f) * live, sqy = m->squash * (1 + 0.02f * br), sqx = 1 / sqrtf(sqy), fr = c01(m->front);
    float lx = 6.5f + (6.3f - 6.5f) * fr, ly = -23.5f;
    *x = m->x + (lx * sqx - ly * m->lean) * m->flip * m->s; *y = m->y + (ly + m->body_dy) * sqy * m->s;
}
/* the near hand ON a world point: the arm aims and stretches as far as it must (a cartoon stretch, no limit) */
static void t2_m_reach(Mayor *m, float wx, float wy) {
    float live = 1 - c01(m->still), br = sinf(m->t * 0.16f) * live, sqy = m->squash * (1 + 0.02f * br), sqx = 1 / sqrtf(sqy), fr = c01(m->front);
    float ty = (wy - m->y) / (sqy * m->s) - m->body_dy, tx = ((wx - m->x) / (m->flip * m->s) + ty * m->lean) / sqx;
    float dx = tx - (6.5f + (6.3f - 6.5f) * fr), dy = ty + 23.5f;
    m->armR = 1.5708f - atan2f(dy, dx); m->reach = sqrtf(dx * dx + dy * dy) - 8; m->aim[1] = 0;
}
/* the balloon: tied to the post, grabbed, pulled back, slapped over the word ON 630. Frames since 610 (b) */
#define T2_BAL (-40.0f)
static void t2_balloon_at(float b, float *x, float *y, float *sq, float *face) {
    float fl = sinf(b * 0.11f + 1.0f);
    *x = -63 + 0.5f * sinf(b * 0.07f); *y = -93 + fl; *sq = 1; *face = 0.35f;
    if (b < 14) return;
    *face = lerp(0.35f, -1.0f, k_ease(b, 13, 15));                     /* "oh no, not me" */
    float pull = k_ease(b, 15, 17), slap = k_snap(b, 17, 3, 0.2f), su = c01(slap);
    float px = lerp(*x, -68, pull), py = lerp(*y, -82, pull);   /* pulled up and back in front of him: the arm never crosses his face, the cherry stays in frame */
    *x = lerp(px, T2_BAL, su); *y = lerp(py, N_CY - 2, su) - 6 * sinf(PI * su);
    if (b >= 20) { *x = T2_BAL; *y = N_CY - 2; float pat = k_pulse(b, 22, 3) + k_pulse(b, 25, 3); *sq = (b < 22 ? (b < 21 ? 0.8f : 1.06f) : 1) - 0.08f * pat; *face = -1 + 0.6f * k_ease(b, 27, 30); }
}
static void t2_m_paint(float h, Mayor *m, void *ctx) {
    float gt = 560 + h, hh = h < 0 ? 0 : h;
    mayor_default(m, T2_MX, T2_MY, 1.0f, gt);
    m->flutter = 0; m->fan = 0.3f; m->expr = MX_HAPPY;m->legL=-1.0f;m->legR=1.0f;
    /* 560: humming, the roller on his shoulder like a rifle. 563 eyes slide to the banner. 566 the take */
    m->armR = 0.6f; m->armL = 0.4f + 0.06f * sinf(hh * 0.5f);
    m->head_tilt = 0.06f * sinf(hh * PI / 10) * (1 - k_ease(hh, 3, 5));
    if (hh >= 3) { m->expr = MX_NEUTRAL; m->look_x = k_ease(hh, 3, 5); }
    float take = k_ease(hh, 5, 7), flare = k_pulse(hh, 5, 6);
    if (hh >= 6) { m->expr = MX_SHOCK; m->eye_pop = take * (1 - k_ease(hh, 9, 14)); }
    m->head_dx -= 1.5f * take * (1 - k_ease(hh, 10, 14)); m->armL += 0.8f * flare; m->brow_up = take * (1 - k_ease(hh, 10, 14));
    /* 570: he gathers himself, angry. 570-577: the wind-up (slow, then fast); far wing up for balance, the fan opens */
    float gath = k_pulse(hh, 8, 6), w1 = k_ease(hh, 10, 15), w2 = k_ease(hh, 14, 17);
    if (hh >= 10) { m->expr = MX_ANGRY; m->look_x = 1; m->eye_pop = 0; }
    m->squash *= 1 - 0.07f * gath + 0.07f * w2 * (1 - k_ease(hh, 17, 19));
    m->lean += 0.06f * gath - 0.18f * w2 * (1 - k_ease(hh, 17, 20));
    m->armR = lerp(0.6f, 1.7f, w1); m->armR = lerp(m->armR, 3.4f, w2);
    m->armL += (2.2f - m->armL) * w2 * (1 - k_ease(hh, 19, 24)); m->fan += 0.7f * w2 * (1 - k_ease(hh, 19, 23));
    /* 580: the contact. A squash, the fan snaps shut, he leans with the sweep, then recoils and settles */
    float hit = c01(k_snap(hh, 17, 3, 0.15f));
    m->squash *= 1 - 0.14f * (hh >= 20 && hh < 22) + 0.04f * k_pulse(hh, 22, 4) - 0.04f * (hh >= 20 && hh < 21);
    m->lean += 0.12f * hit * k_ease(hh, 20, 26) * (1 - k_ease(hh, 26, 29)) - 0.04f * k_pulse(hh, 27, 5);
    m->head_dy+=1.2f*k_pulse(hh,20,4);m->body_dy+=1.1f*k_pulse(hh,20,6);
    /* 586: smug. 590 "han-": the head turns toward us, the far wing on his hip; 600: a smug bounce on the held "dy" */
    if (hh >= 26) { m->expr = MX_SMUG; m->look_x = lerp(1, 0.2f, k_ease(hh, 27, 32)); }
    float fr = 0.4f * k_ease(hh, 26, 32);
    m->front = fr; m->armL += (0.55f - m->armL) * k_ease(hh, 24, 30);
    m->squash *= 1 + 0.03f * k_spring(hh, 40, 1, 0.55f, 0.18f) - 0.03f * k_pulse(hh, 38, 3);
    m->hat_tilt = 0.1f * k_ease(hh, 40, 44);
    m->mouth = hh >= 26 ? t2_beak(gt, 0.8f) : 0;
    if (hh >= 26 && hh < 60) { m->head_tilt = 0.06f * k_ease(hh, 29, 34) + 0.03f * sinf((hh - 34) * 0.2f) * k_ease(hh, 34, 40); }
    /* 610-619 off screen (the insert); 619 a breath in; 620 the second take, bigger */
    float t2k = k_snap(hh, 58, 2, 0.25f);
    if (hh >= 58) { m->expr = MX_SHOCK; m->eye_pop = c01(t2k) * (1 - k_ease(hh, 63, 68)); m->look_x = 1; m->look_y = 0; m->front = 0.4f * (1 - k_ease(hh, 58, 61)); m->mouth = 0; m->hat_tilt = 0.1f * (1 - k_ease(hh, 58, 61)); }
    m->head_dx -= 2.0f * c01(t2k) * (1 - k_ease(hh, 61, 66)); m->squash *= 1 + 0.06f * k_pulse(hh, 58, 5) - 0.04f * (hh >= 57 && hh < 59);
    m->armL += (1.4f - m->armL) * k_pulse(hh, 58, 6);
    /* 622-624: an idea (the balloon on the post): eyes up to it */
    if (hh >= 62) { m->expr = MX_SQUINT; m->look_x = 0.6f; m->look_y = -0.6f; m->brow_up = 0.6f; }
    if (hh >= 67) { m->expr = MX_ANGRY; m->look_x = 1; m->look_y = 0; m->brow_up = 0; }
    m->lean += 0.3f * k_ease(hh, 67, 70) * (1 - k_ease(hh, 75, 78)) - 0.06f * k_pulse(hh, 64, 4);
    m->squash *= 1 - 0.06f * k_pulse(hh, 65, 3);
    /* 633-635: worried, the second pat; 634 sweat. 636-637: he turns to the lens, guilty, and his far hand tugs the hat brim
     * straight (both wings are in front once he faces us). 638: the grin, frozen, the hand still on the brim */
    m->hat_tilt += 0.12f * k_ease(hh, 70, 72) * (1 - k_ease(hh, 77, 79));
    if (hh >= 72) { m->expr = MX_WORRY; m->look_x = 0.5f; }
    m->sweat = c01((hh - 74) / 4);
    if (hh >= 76) { m->front = k_ease(hh, 75.5f, 77.5f); m->expr = MX_GUILTY; m->look_x = 0; m->look_y = 0; m->armL = 0.5f; }
    if (hh >= 78) { m->expr = MX_GRIN; m->mouth = 0.55f; m->still = 1; }
    if (hh < 26 || (hh >= 58 && hh < 78)) m->mouth = 0;
}
/* the shot: the fresh paint follows the roller's x; the roller in front of him or behind him */
static void t2_fresh_paint(float rx) {
    float x0 = BAN_X0 + 2.5f, y0 = BAN_Y0 + 2.5f, h = BAN_Y1 - BAN_Y0 - 5, x1 = fminf(rx, BAN_X1 - 2.5f);
    if (x1 <= x0) return;
    wd_rect(x0, y0, x1 - x0, h, PAL_PAINT(PAINT_BUBBLEGUM, 2), 0);
    wd_dither(x0, y0, x1 - x0, 2.5f, PAL_WHITE, 6);
    static const char W[] = "GIGGLE";
    for (int i = 0; i < 6; i++) { float lx = LET_X0 + i * 6 * LET_PX; if (lx + 2.5f * LET_PX < rx) { char c[2] = { W[i], 0 }; wd_text(lx, LET_Y0, c, LET_PX, PAL_WHITE, PAL_PAINT(PAINT_MAGENTA, 0)); } }
}
static void t2_draw_mayor_paint(float h, float b) {
    Mayor m; mayor_solve(t2_m_paint, NULL, h, &m);
    if (m.eye_pop > 0.3f) m.blink = 0;                                  /* never a lid line across popped eyes */
    float rx, ry; int front; t2_roller_at(h, &rx, &ry, &front);
    int held = h < 60, hand_on_roller = h >= 17 && h < 28;
    float shx, shy; t2_m_shoulder(&m, &shx, &shy);
    if (h < 14) {                                                        /* 560-573: the rifle carry: the near hand holds the handle's end at his chest */
        float a0 = m.armR, r0 = m.reach, u = k_ease(h, 9, 14);
        t2_m_reach(&m, shx + 3.5f - 0.6f * sinf(h * 0.6f) * (1 - u), shy + 9.5f);
        m.armR = lerp(m.armR, a0, u); m.reach = lerp(m.reach, r0, u);
    }
    if (hand_on_roller) {                                                /* the hand rides the handle: the arm stretches, the handle telescopes */
        float dx = rx - shx, dy = ry - shy, d = hypotf(dx, dy), L = fminf(fmaxf(d - 11, 6), 14);
        t2_m_reach(&m, shx + dx / d * L, shy + dy / d * L);
    } else if (h >= 28 && h < 60) { m.armR = 2.35f; m.reach = 0; }
    else if (h >= 60 && h < 63) { m.armR = 2.35f + 0.5f * k_ease(h, 60, 62); m.reach = 0; m.grip = 1.5f; }   /* the roller slips: the hand flies open */
    /* the balloon business: the near hand to the knot (624), the pull back, the slap ON 630, the pats */
    float bx_, by_, bsq, bface; t2_balloon_at(b, &bx_, &by_, &bsq, &bface);
    if (b >= 13 && b < 26) {
        float tx = b < 15 ? lerp(shx + 6, -74, k_ease(b, 12, 14)) : bx_ - 9.5f, ty = b < 15 ? lerp(shy + 6, -76, k_ease(b, 12, 14)) : by_ + 2.5f;
        if (b >= 22) ty += 2 * (k_pulse(b, 22, 3) + k_pulse(b, 25, 3));
        t2_m_reach(&m, tx, ty);
    } else if (b >= 26 && b < 30) {                                      /* the hand comes home as he turns to the lens */
        float u = k_ease(b, 26, 28);
        t2_m_reach(&m, lerp(bx_ - 9.5f, shx + 5, u), lerp(by_ + 2.5f, shy + 8, u));
        if (b >= 28) { m.armR = 0.5f; m.reach = 0; }
    }
    if (b >= 27) mayor_far_hand(&m, m.x - 6.5f, m.y - 40.5f + m.head_dy, NULL, NULL);      /* the far hand on the brim */
    /* the roller behind him while it is on his shoulder or raised; in front once it comes down */
    float hx, hy; mayor_hand_at(&m, 1, &hx, &hy);
    if (h >= 10 && h < 17) {                                             /* the wind-up: the roller comes off his shoulder WITH the hand, up over his head */
        float d0 = hypotf(rx - hx, ry - hy), ar = atan2f(ry - hy, rx - hx), ab = atan2f(-1.0f, -0.3f), u = k_ease(h, 10, 14), v = k_ease(h, 15, 17);
        float ang = ar + (ab - ar) * u, L = lerp(d0, 24, u), ax = hx + cosf(ang) * L, ay = hy + sinf(ang) * L;
        rx = lerp(ax, rx, v); ry = lerp(ay, ry, v);
    }
    if (held && !front) roller(hx, hy, rx, ry);
    mayor_draw(&m);
    if (held && !front && h < 17 && hy > shy + 3) {                     /* the handle in front of him from his paw up to his shoulder; past it, behind his head */
        float dx = rx - hx, dy = ry - hy, d = hypotf(dx, dy), a = 2.2f / d, b = (shy - hy) / dy;
        if (b > a) wd_tube(hx + dx * a, hy + dy * a, hx + dx * b, hy + dy * b, 1.25f, 1.05f, PAL_PAINT(PAINT_CHOCOLATE, 1), PAL_PAINT(PAINT_HONEY, 0), PAL_PAINT(PAINT_HONEY, 1), PAL_PAINT(PAINT_HONEY, 2));
    }
    if (held && front) {
        if (h >= 21 && h < 23) for (int g = 1; g <= 2; g++) { float gx, gy; int gf; t2_roller_at(h - g, &gx, &gy, &gf); wd_dither(gx - 6, gy - 2.2f, 12, 4.4f, PAL_PAINT(PAINT_BUBBLEGUM, 1), g == 1 ? 8 : 4); }
        roller(mayor_hand_x[1], mayor_hand_y[1], rx, ry);
    }
    if (!held && h < 70) {                                               /* 620: the roller slips out of his hand and falls, turning */
        float d = h - 60, cx = -73 + 1.8f * d, cyy = -78 + 0.25f * d + 0.9f * d * d, a = -1.2f + 0.75f * d;
        roller(cx - cosf(a) * 9, cyy - sinf(a) * 9, cx + cosf(a) * 5, cyy + sinf(a) * 5);
    }
}
static void s_paint(float t, float len) {
    wd_cam(-50, -62, 2.1f);                                            /* one locked 2-shot: the Mayor left, the whole word right */
    Banner b = { 0 }; b.n_scale = 1.2f;
    float rx, ry; int front; t2_roller_at(t, &rx, &ry, &front);
    if (t < 26) b.n_amt = 1; else b.wet = 1;
    banner_set(t, &b);
    if (t >= 20 && t < 26) t2_fresh_paint(rx);
    float bx_, by_, bsq, bface; t2_balloon_at(-50 + t, &bx_, &by_, &bsq, &bface);
    set_balloon(bx_, by_, bface, bsq, 0.03f * sinf(t * 0.13f), -74, -76, G0 + t);
    for (int q = 0; q < 2; q++) { float age = t - 20 - q; if (age >= 0 && age < 9) wd_blob_ol(LADDER_X - 6 + q * 2 - age * 0.3f, -37 - age * 2.2f + age * age * 0.3f, 0.8f, 1.0f, 0, PAL_PAINT(PAINT_BUBBLEGUM, 1), PAL_PAINT(PAINT_ROSE, 0), WB_OUT); }   /* a drop jumps out of the tray */
    t2_draw_mayor_paint(t, t - 50);
    if (t >= 20 && t < 22) tk_post_shake(0, 2);
    word("SQUEAK", wd_sx(LET_X0 + 8), wd_sy(N_CY - 13), t - 20, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V8 610-639: (hero) an insert: the old word blooms back, red. Then the 2-shot: the second take; he slaps the cupcake balloon
 * (tied to the post since 560) over the word ON 630, pats it twice, tugs his hat straight and turns to us: a frozen grin */
static void s_balloon(float t, float len) {
    if (t < 10) {                                                        /* 610-619: the banner alone */
        wd_cam(-36, -60, 3.3f);
        Banner b = { 0 }; b.n_scale = 1.3f; b.n_amt = k_back(t, 0, 8, 2.2f); b.n_red = 1; b.drip = 7 * k_ease(t, 4, 14);
        banner_set(t, &b);
        float bx_, by_, bsq, bface; t2_balloon_at(t, &bx_, &by_, &bsq, &bface);
        set_balloon(bx_, by_, lerp(0.35f, 0.9f, k_ease(t, 3, 6)), bsq, 0.03f * sinf((t + 50) * 0.13f), -74, -76, G0 + t);
        return;
    }
    wd_cam(-50, -62, 2.1f);                                            /* 620: back on the same 2-shot */
    Banner b = { 0 }; b.n_scale = 1.3f; b.n_amt = k_back(t, 0, 8, 2.2f); b.n_red = 1; b.drip = 7 * k_ease(t, 4, 14);
    banner_set(t, &b);
    float bx_, by_, bsq, bface; t2_balloon_at(t, &bx_, &by_, &bsq, &bface);
    int tied = t < 14, slapped = t >= 20;
    float tx = tied ? -74 : slapped ? T2_BAL + 2.5f : 0, ty = tied ? -76 : slapped ? BAN_Y1 - 1 : 0;
    if (!tied && !slapped) { tx = bx_ - 9.5f; ty = by_ + 2.5f; }
    set_balloon(bx_, by_, bface, bsq, 0.03f * sinf((t + 50) * 0.13f) * tied, tx, ty, G0 + t);
    t2_draw_mayor_paint(t + 50, t);
    word("POP", wd_sx(T2_BAL + 15), wd_sy(N_CY - 16), t - 20, PAL_PAINT(PAINT_MAGENTA, 0));      /* three places: the words never overlap */
    word("pat", wd_sx(T2_BAL - 13), wd_sy(N_CY - 19), t - 22, PAL_PAINT(PAINT_MAGENTA, 0));
    word("pat", wd_sx(T2_BAL + 15), wd_sy(N_CY + 3), t - 25, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V9 640-699: "Somebody new in town?" (hero) - the bus stops ON 650; the door folds open; the newcomer peeks out (ears first),
 * looks right and left, hops down and lands ON 670; the driver flicks out her suitcase, which lands ON 680 behind her; she
 * startles 3 frames late, takes it, tells herself "right." and steps toward town. Her mouth stays shut: she never sings */
static float t2_bus_x(float t) { return lerp(-190, -18, k_out(t, -10, 10)); }
#define T2_DOOR_L (-18 + 19.0f)
#define T2_DOOR_R (-18 + 34.0f)
#define T2_LAND_X 24.0f
static void t2_case(float cx, float by, float rot, float sq) {        /* the suitcase: (cx, by) the middle of its bottom */
    float w = 9.5f, h = 8 * sq, c = cosf(rot), s = sinf(rot), oy = -h * 0.5f;
#define CB(lx, ly) cx + (lx) * c - ((ly) + oy) * s, by + oy + (lx) * s + ((ly) + oy) * c
    wd_quad(CB(-w / 2, -h / 2), CB(w / 2, -h / 2), CB(w / 2, h / 2), CB(-w / 2, h / 2), PAL_PAINT(PAINT_CARAMEL, 1), INK);
    wd_quad(CB(-w / 2, -h * 0.1f), CB(w / 2, -h * 0.1f), CB(w / 2, h * 0.05f), CB(-w / 2, h * 0.05f), PAL_PAINT(PAINT_CARAMEL, 0), 0);
    wd_quad(CB(-1.2f, -h / 2 - 1.8f), CB(1.2f, -h / 2 - 1.8f), CB(1.2f, -h / 2), CB(-1.2f, -h / 2), PAL_PAINT(PAINT_CHOCOLATE, 1), INK);
    wd_blob_ol(CB(2.3f, h * 0.2f), 1.3f, 1.3f, 0, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 1), 0);
#undef CB
}
/* the suitcase: in the driver's paw, flying (one spin, 10 high), landing ON 680 behind her, then in her paw (690) */
static void t2_case_at(float t, float *x, float *y, float *rot, float *sq) {
    *sq = 1; *rot = 0;
    if (t < 35) { *x = T2_DOOR_L + 3; *y = -12; return; }
    if (t < 40) { float u = (t - 35) / 5; *x = lerp(T2_DOOR_L + 3, 10, u); *y = lerp(-13, 0, u * u) - 16 * 4 * u * (1 - u); *rot = -2 * PI * u; return; }
    *x = 10.5f; *y = -2.2f * fabsf(k_spring(t, 40, 1, 0.9f, 0.25f)); *sq = t < 42 ? 0.7f : 1 + 0.1f * k_spring(t, 42, 1, 1.1f, 0.3f);
    *rot = 0.06f * k_spring(t, 40, 1, 1.3f, 0.3f);
}
static void t2_b_sunny(float t, Pose *p, void *ctx) {
    float gt = G0 + t;
    float in = k_ease(t, 19, 22);                                       /* she comes into the doorway from inside, the head low, ears first */
    pose_rest(p, lerp(0.5f, 7, in), -7); p->turn = 0.6f;
    p->lean = 0.14f * (1 - k_ease(t, 22, 25)); p->head_dx = 1.0f * (1 - k_ease(t, 21, 24)); p->kneel = 0.35f * (1 - k_ease(t, 21, 24));
    p->eyes = EY_DOT; p->pupil = 0.3f; p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.15f;
    /* 662 the head leans out: the eyes go right toward town; 664 left; the head follows the eyes 2-3 frames later */
    p->look_x = t < 22 ? 0.5f : t < 24 ? 1.0f : t < 26 ? -0.9f : 0.6f; p->look_y = t < 26 ? -0.1f : -0.3f;
    p->head_tilt = 0.18f * (1 - k_ease(t, 20, 23)) + (t < 24 ? 0.06f * k_ease(t, 22, 24) : 0.06f - 0.14f * k_ease(t, 25, 27)) + 0.08f * k_ease(t, 27, 29);
    p->head_dx += t < 24 ? 0.8f * k_ease(t, 22, 24) : 0.8f - 1.6f * k_ease(t, 25, 27) + 0.8f * k_ease(t, 27, 29);
    p->ears = 0.85f + 0.15f * k_ease(t, 21, 24) + 0.15f * k_pulse(t, 22, 5);
    /* 665-667 the squat on the step; 667-669 the hop down; 670 she lands, heavily for a light thing */
    float sq = k_ease(t, 25, 27);
    if (t < 27) { p->sq *= 1 - 0.16f * sq; p->ears -= 0.3f * sq; p->armL -= 0.25f * sq; p->armR -= 0.25f * sq; }
    else if (t < 30) { float u = (t - 27) / 3; p->x = lerp(7, T2_LAND_X, u); p->y = lerp(-7, 0, u * u); p->lift = 4 * 4 * u * (1 - u); p->footL += 1.2f; p->footR += 0.8f; p->sq *= 1.1f; p->ears += 0.25f; p->step = 1; }
    else p->x = T2_LAND_X;
    act_land_heavy(p, t, 30, 0.45f);
    p->sq *= 1 + 0.04f * k_pulse(t, 33, 3);
    if (t >= 30) { p->look_x = 0.7f; p->look_y = -0.6f * k_ease(t, 32, 35); p->pupil = 0.8f * k_ease(t, 32, 36); p->smile = 0.6f * k_ease(t, 33, 37); if (t >= 36) p->eyes = EY_SPARKLE; }
    /* 683: the startle, 3 frames after the suitcase lands: a 2-frame hop, ears straight up, the head whips round */
    if (t >= 43) {
        float st = k_pulse(t, 43, 3);
        p->lift += 1.6f * st; p->ears += 0.3f * k_pulse(t, 43, 6); p->sq *= 1 + 0.08f * st;
        p->eyes = t < 48 ? EY_SHOCK : EY_DOT; p->pupil = t < 48 ? -0.6f : 0.2f; p->look_x = -1; p->look_y = 0.5f; p->head_tilt = -0.12f * k_ease(t, 43, 45); p->head_dx = -1.2f * k_ease(t, 43, 45);
        p->smile = t < 47 ? -0.2f : 0.35f;
    }
    /* 686-690: she reaches back and takes it ON 690 */
    float grab = k_ease(t, 46, 50);
    if (t >= 46) { p->armL = 0.35f + 0.5f * grab * (1 - k_ease(t, 50, 54)); p->elbL = -0.2f * grab; p->pawL = t >= 49 ? PW_HOLD : PW_MITT; p->kneel = 0.2f * k_pulse(t, 46, 8); p->lean = -0.05f * k_pulse(t, 46, 8); }
    if (t >= 49 && t < 52) p->drag = -1;
    /* 690: eyes to town first, then the head; she nods to herself ("right."); 694 a step toward town */
    if (t >= 50) { p->eyes = EY_DOT; p->look_x = 1; p->look_y = -0.2f; p->head_tilt = lerp(-0.12f, 0, k_ease(t, 51, 54)); p->head_dx = lerp(-1.2f, 0, k_ease(t, 51, 54)); p->head_dy = 1.0f * k_ease(t, 52, 55) * (1 - k_ease(t, 55, 59)); p->smile = 0.5f; p->brow = 0.3f * k_ease(t, 52, 55); }
    if (t >= 54) act_walk_to(p, t, 54, 68, T2_LAND_X, T2_LAND_X + 11, 3);
    p->mshape = MO_SMILE; p->mouth = 0;
    act_idle(p, gt, 41, 0.3f);
    if (t < 30) p->x = t < 27 ? lerp(0.5f, 7, in) : p->x;
}
static void t2_door(float bx, float open) {                          /* the doorway (taller than the bus's own door) and its folding panel */
    float l = bx + 19, r = bx + 34;                                   /* wide and tall enough for her: she fits the doorway she stands in */
    wd_rect(l, -38, r - l, 31, PAL_PAINT(PAINT_JET, 1), INK);
    wd_rect(l + 0.6f, -37.4f, r - l - 1.2f, 2.2f, PAL_PAINT(PAINT_JET, 2), 0);
    float pw = 14 - 12.5f * c01(open);
    wd_rect(r - pw, -38, pw, 31, PAL_PAINT(PAINT_ROSE, 0), INK);
    if (pw > 2.5f) { wd_rect(r - pw + 1, -35, pw - 2, 11, PAL_PAINT(PAINT_SKY, 2), PAL_PAINT(PAINT_ROSE, 0)); wd_line(r - pw * 0.5f, -22, r - pw * 0.5f, -8, 0.4f, PAL_PAINT(PAINT_ROSE, 1)); }
    wd_rect(l - 0.5f, -7.5f, r - l + 1, 1.5f, PAL_GRAY_L, INK);          /* the step */
}
static void s_bus(float t, float len) {
    wd_cam(24 + 6 * k_ease(t, 30, 50), -28, 2.25f);                     /* locked to 670, then a small pan toward town */
    sky_day(); clouds(G0 + t, 0.4f);
    hills(-260, 9, PAL_RAMP(RAMP_GRASS, 6), 56); town_row(60, 4, 0.8f); ground(PAL_RAMP(RAMP_PEACH, 6), 0);
    for (int j = 1; j < 7; j++) wd_line(-600, j * 8.0f, 600, j * 8.0f, 0.4f, PAL_RAMP(RAMP_PEACH, 5));
    float sw = 0.6f * k_spring(t, 11, 1, 0.9f, 0.22f);                 /* the stop sign shivers when the bus stops */
    wd_rect(64, -45, 2, 45, PAL_PAINT(PAINT_TEAL, 0), 0); wd_rect(55 + sw, -57, 21, 12, PAL_WHITE, INK); wd_text(57 + sw, -55.5f, "BUS", 0.95f, PAL_PAINT(PAINT_MAGENTA, 0), 0);
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    float bx = t2_bus_x(t), d = t - 10;
    float tilt = t < 10 ? 0.025f * k_ease(t, 2, 10) : 0.06f * expf(-0.35f * d) * cosf(0.8f * d);   /* the nose dips ON 650, rocks back, settles */
    float bsq = 1 - 0.03f * (t >= 10 && t < 12) + 0.012f * k_pulse(t, 13, 4) - 0.02f * k_pulse(t, 48, 6);
    if (t >= 54) { bsq += 0.006f * (((int)t & 2) ? 1 : -1); }            /* it idles: a shiver every two frames */
    if (t < 10) for (int i = 0; i < 5; i++) wd_blob_ol(bx - 36 - i * 7 - t, -3 - i, 4 - i * 0.5f, 3 - i * 0.4f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT);
    if (t >= 4 && t < 14) for (int q = 0; q < 2; q++) { float age = t - 4 - q * 3; if (age >= 0) wd_blob_ol(bx + 19 + q * -38 + age * 0.8f, -1.5f - age * 0.4f, 1.5f + age * 0.2f, 1.1f + age * 0.15f, 0, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_BONE, 1), WB_OUT); }
    for (int i = 0; i < 3; i++) { float age = fmodf(t - 46 + i * 8, 24); if (t >= 46 && age < 14) wd_blob_ol(bx - 33 - age * 0.5f, -4 - age * 0.35f, 1.3f + age * 0.15f, 1.1f + age * 0.12f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT); }
    bus(bx, 0, bsq, tilt);
    float open = k_ease(t, 16, 19) * (1 - k_ease(t, 48, 50));
    t2_door(bx, open);
    for (int q = 0; q < 3; q++) { float age = t - 16 - q, a2 = t - 48 - q; if (age >= 0 && age < 7) wd_blob_ol(T2_DOOR_R + 1 + age * 1.2f, -20 + q * 4 - age * 0.3f, 1.5f + age * 0.3f, 1.2f + age * 0.2f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT);
        if (a2 >= 0 && a2 < 7) wd_blob_ol(T2_DOOR_R + 1 + a2 * 1.0f, -14 + q * 3 - a2 * 0.3f, 1.3f + a2 * 0.3f, 1.1f + a2 * 0.2f, 0, PAL_WHITE, PAL_GRAY_L, WB_OUT); }
    /* the driver's paw flicks the suitcase out of the doorway (674-677) */
    float cx, cyy, crot, csq; t2_case_at(t, &cx, &cyy, &crot, &csq);
    if (t >= 33 && t < 40) {
        float ext = k_ease(t, 32, 35) * (1 - k_ease(t, 36, 39)), ex = T2_DOOR_L + 1 + 6 * ext, ey = -12 - 4 * ext;
        wd_tube(T2_DOOR_L - 1, -15, ex, ey, 2.6f, 2.2f, INK, PAL_PAINT(PAINT_CARAMEL, 0), PAL_PAINT(PAINT_CARAMEL, 1), PAL_PAINT(PAINT_CARAMEL, 2));
        if (t < 35) { cx = ex + 1.5f; cyy = ey + 4; }
        wd_blob_ol(ex, ey, 2.8f, 2.5f, 0, PAL_PAINT(PAINT_CARAMEL, 1), INK, WB_OUT | WB_SHADE);
    }
    Skin s = sk_sunny();
    int held = t >= 49;
    if (t >= 33 && !held) { if (t >= 40) t2_shadow(cx, 0, 5.5f, 1.2f); t2_case(cx, cyy, crot, csq); }
    if (t >= 19) {
        rig_shadow = t < 29.5f ? 0 : PAL_RAMP(RAMP_PEACH, 4);           /* on the step and in the air: her shadow is on the road below her */
        if (t >= 27 && t < 29.5f) { float u = (t - 27) / 3; t2_shadow(lerp(7, T2_LAND_X, u), 0, 4 + 2 * u, 1.0f); }
        if (t < 27) t2_save();
        rig_play(&s, t2_b_sunny, NULL, t, NULL);
        if (t < 27) t2_clip_to(T2_DOOR_L + 0.4f, -37.6f, T2_DOOR_R - 0.4f, -7, 0, 0, 0);   /* in the doorway until the hop */
    }
    if (held) { float hx = rig_hand_x[0], hy = rig_hand_y[0]; t2_case(hx, hy + 11 - 2.0f * (t < 52) * k_pulse(t, 49, 4), 0.05f * k_spring(t, 50, 1, 0.9f, 0.2f), 1); rig_grip(0, 0, 1.2f); }
    if (t >= 30 && t < 40) for (int q = -1; q <= 1; q += 2) { float age = t - 30; wd_blob_ol(T2_LAND_X + q * (4 + age * 0.9f), -1 - age * 0.25f, 1.8f - age * 0.15f, 1.3f - age * 0.1f, 0, PAL_PAINT(PAINT_BONE, 2), PAL_PAINT(PAINT_BONE, 1), WB_OUT); }
    word("SKREE", wd_sx(bx + 22), wd_sy(-15), t - 4, PAL_PAINT(PAINT_TEAL, 0));
    word("BOING", wd_sx(6), wd_sy(-24), t - 40, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V10 700-719: "(hello!)" - the newcomer's point of view: six neighbours wave, each their own way, eyes on her, singing "hel-lo" */
typedef struct { float x, y, key, amp; int style; float seed; } T2Hi;
static void t2_hello(float t, Pose *p, void *ctx) {
    const T2Hi *c = ctx; float gt = G0 + t, k = c->key, d = t - k;
    pose_rest(p, c->x, c->y); p->turn = c->x < 0 ? 0.22f : -0.22f;
    float up = k_back(t, k - 6, k, 1.6f), stop = 1 - k_ease(t, 14, 17), ph = d * 0.75f;
    p->armR = 0.35f + (c->amp - 0.35f) * up;
    switch (c->style) {
    case 0: {                                                           /* a big two-arm wave; the second arm 2 frames late, the same way */
        float up2 = k_back(t, k - 4, k + 2, 1.6f);
        p->armL = 0.35f + (c->amp - 0.45f) * up2;
        p->elbR = -0.75f * sinf(ph) * up * stop; p->elbL = 0.75f * sinf(ph - 1.5f) * up2 * stop; p->sq *= 1 + 0.05f * up; } break;
    case 1: p->drag = 1.6f; p->elbR = 0.9f * sinf(d * 0.5f) * up * stop; p->head_tilt = 0.08f * sinf(d * 0.5f - 1) * up; break;   /* a floppy plush wave */
    case 2: p->pawR = PW_POINT; p->armR = 0.35f + 1.85f * up; p->elbR = 0.9f + 0.35f * sinf(d * 1.15f) * up * stop; break;           /* a two-finger wave, small and quick */
    case 3: act_hop(p, t, k - 6, 6, 3); p->elbR = -0.6f * sinf(d * 0.85f) * up * stop; break;                                    /* a hop with it */
    case 4: p->armR = 0.35f + 1.15f * up; p->elbR = 0.5f - 0.6f * k_pulse(t, k + 2, 10); p->lid = 0.35f; p->head_tilt = 0.06f; break;   /* a tired half wave, one stroke */
    default: p->elbR = -0.7f * sinf(d * 0.65f) * up * stop; p->lean = 0.07f * sinf(d * 0.65f - 0.6f) * up; break;                 /* a wave with a lean */
    }
    p->sq *= 1 - 0.08f * k_pulse(t, k - 9, 4);
    p->eyes = c->style == 4 ? EY_DOT : EY_SPARKLE; p->pupil = 0.5f; p->look_x = 0; p->look_y = 0;
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.5f;
    t2_sing(p, gt, LIPV_GANG, LIPO_GANG, c->style == 4 ? 0.6f : 1.0f);
    if (t >= 15) act_hold(p, t, 15, c->seed);
}
static void s_hello(float t, float len) {
    burst(120, 150, PAL_PAINT(PAINT_LEMON, 2), PAL_UI_CREAM, t * 0.02f, 10);
    wd_cam(0, -22, 2.3f); rig_shadow = 0;
    lanterns(-75, 15, -55, 7, 7, NULL, G0 + t); lanterns(-15, 75, -51, 7, 6, NULL, G0 + t + 30);   /* the town over their heads: the frame's top is a place, not an empty sky */
    Skin sk[6] = { sk_citizen(3), sk_hattie(), sk_steamy(), sk_citizen(8), sk_bloom(), sk_citizen(11) };
    static const float KEY[6] = { 0, 3, 1, 5, 2, 4 }, AMP[6] = { 2.8f, 2.5f, 2.2f, 2.4f, 1.5f, 2.6f };
    for (int i = 0; i < 6; i++) { T2Hi c = { -42 + i * 16.8f, 6 + (i & 1) * 7, KEY[i], AMP[i], i, (float)(i + 1) }; rig_play(&sk[i], t2_hello, &c, t, NULL); }
}
/* V11 720-799: "Here's your muffin, here's your key!" (hero) - Nana hands it over, the paws meet ON 730; Sunny sniffs, bites
 * ON 750 (behind the muffin), CRUNCH: there is a key in it. X-ray. She pulls the key out ON 780: for me? Nana nods ON 790 */
static void key_w(float x, float y, float s) {
    wd_blob_ol(x, y, 2.4f * s, 2.4f * s, 0, PAL_UI_GOLD, INK, WB_OUT); wd_blob_ol(x, y, 1.0f * s, 1.0f * s, 0, INK, INK, 0);
    wd_rect(x + 2 * s, y - 0.6f * s, 6.5f * s, 1.3f * s, PAL_UI_GOLD, INK); wd_rect(x + 6 * s, y + 0.6f * s, 1.1f * s, 1.8f * s, PAL_UI_GOLD, INK); wd_rect(x + 7.6f * s, y + 0.6f * s, 1.0f * s, 1.3f * s, PAL_UI_GOLD, INK);
    for (int q = -1; q <= 1; q += 2) wd_tri(x + q * 0.8f * s, y - 2.2f * s, x + q * 2.2f * s, y - 1.6f * s, x + q * 2.4f * s, y - 4.2f * s, PAL_PAINT(PAINT_CHERRY, 1));
}
static void t2_key_bow(float x, float y, float s) {                   /* only the bow and its little horns: the rest is in her mouth */
    wd_blob_ol(x, y, 2.4f * s, 2.4f * s, 0, PAL_UI_GOLD, INK, WB_OUT); wd_blob_ol(x, y, 1.0f * s, 1.0f * s, 0, INK, INK, 0);
    for (int q = -1; q <= 1; q += 2) wd_tri(x + q * 0.8f * s, y - 2.2f * s, x + q * 2.2f * s, y - 1.6f * s, x + q * 2.4f * s, y - 4.2f * s, PAL_PAINT(PAINT_CHERRY, 1));
}
static void t2_muffin(float x, float y, int bitten) {
    wd_quad(x - 3.3f, y - 0.6f, x + 3.3f, y - 0.6f, x + 2.6f, y + 3.6f, x - 2.6f, y + 3.6f, PAL_PAINT(PAINT_CARAMEL, 2), INK);
    for (int k = -1; k <= 1; k++) wd_line(x + k * 1.6f, y, x + k * 1.3f, y + 3.2f, 0.3f, PAL_PAINT(PAINT_CARAMEL, 1));
    t2_save();
    wd_blob_ol(x, y - 1.4f, 4.3f, 3.2f, 0, PAL_PAINT(PAINT_CHOCOLATE, 2), INK, WB_OUT | WB_SHADE);
    wd_blob_ol(x - 1.2f, y - 2.6f, 0.6f, 0.5f, 0, PAL_PAINT(PAINT_CHOCOLATE, 1), PAL_PAINT(PAINT_CHOCOLATE, 1), 0);
    wd_blob_ol(x + 1.4f, y - 1.6f, 0.6f, 0.5f, 0, PAL_PAINT(PAINT_CHOCOLATE, 1), PAL_PAINT(PAINT_CHOCOLATE, 1), 0);
    if (bitten) {                                                       /* a bite out of the top: two scallops, the crumb inside */
        t2_unpaint(x - 3.4f, y - 4.0f, 2.1f); t2_unpaint(x - 1.0f, y - 4.6f, 1.9f);
        wd_blob_ol(x - 2.1f, y - 2.4f, 1.3f, 0.7f, 0.3f, PAL_PAINT(PAINT_HONEY, 2), PAL_PAINT(PAINT_HONEY, 2), 0);
    }
}
#define T2_SX (-14.0f)
#define T2_NX (16.0f)
static void t2_m_nana(float t, Pose *p, void *ctx) {
    float gt = G0 + t;
    pose_rest(p, T2_NX, 0); p->turn = -0.6f;
    /* the offer: her paw (hand 0) already up with the muffin at the cut; held still while the paws meet; let go ON 735 */
    float give = k_ease(t, -6, 8), home = k_ease(t, 16, 26);
    p->armL = lerp(0.9f, 1.42f, give); p->elbL = lerp(1.2f, 0.45f, give); p->lean = -0.06f * give * (1 - home);
    p->armL += (0.6f - p->armL) * home; p->elbL += (1.5f - p->elbL) * home;   /* back to her apron, slow and round */
    p->pawL = t < 15 ? PW_HOLD : t < 17 ? PW_SPREAD : PW_MITT;
    if (t >= 7 && t < 16) p->drag = -1;
    p->armR = 0.55f; p->elbR = 1.4f;                                    /* the other paw at her apron */
    p->eyes = EY_DOT; p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.55f;
    /* 720-735 her eyes on the muffin and on Sunny's face; a warm squint as Sunny sniffs it (741-745); then on Sunny again */
    p->look_x = -0.9f; p->look_y = t < 12 ? 0.45f : 0.1f; p->blink = t >= 13 && t < 15;
    if (t >= 21 && t < 26) p->eyes = EY_HAPPY;
    /* 756: she knows what she baked into it: a sly look, a little shrug, still singing */
    if (t >= 36 && t < 62) { p->eyes = EY_SMUG; p->lidlo = 0.5f; p->look_x = -1; p->look_y = 0.2f; float sh = k_ease(t, 36, 39) * (1 - k_ease(t, 39, 44)); p->shrugL += sh; p->shrugR += sh; p->head_tilt = -0.06f * k_ease(t, 36, 40); }
    if (t >= 62 && t < 70) { p->eyes = EY_DOT; p->look_x = -1; p->look_y = 0.1f; }
    /* 790: the slow nod, eyes closed; 795 "We": her eyes go to screen right, where her paw comes in next */
    p->head_dy += 1.2f * k_ease(t, 70, 74) * (1 - k_ease(t, 74, 80));
    if (t >= 75) { p->eyes = EY_DOT; p->look_x = 1; p->look_y = -0.1f; }
    t2_sing(p, gt, LIPV_LEAD, LIPO_LEAD, 0.95f);
    act_idle(p, gt, 11, 0.4f);
}
static void t2_m_sunny(float t, Pose *p, void *ctx) {
    float gt = G0 + t;
    pose_rest(p, T2_SX, 0); p->turn = 0.6f;
    p->eyes = EY_DOT; p->look_x = 0.8f; p->look_y = 0.3f; p->pupil = 0.2f; p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.2f;
    /* 724: she sees it: a tiny lean back, ears up, eyes on the muffin. 730: her paw (hand 1) arrives on it */
    float see = k_ease(t, 4, 7), reach = k_ease(t, 5, 10), lift = k_ease(t, 16, 24), lower = k_ease(t, 31, 37);
    p->lean = -0.05f * k_pulse(t, 3, 6) + 0.05f * reach * (1 - lift); p->ears = 1 + 0.15f * see; p->pupil = 0.2f + 0.5f * see;
    p->armR = lerp(0.35f, 1.5f, reach); p->elbR = lerp(0.3f, 0.2f, reach);
    if (t >= 8 && t < 16) p->drag = -1;
    /* 736-744: she brings it to her face, sniffs; ears perk at 740; eyes close in bliss */
    p->armR += (2.05f - p->armR) * lift; p->elbR += (1.6f - p->elbR) * lift;
    if (t >= 16) { p->look_x = 1; p->look_y = 0.5f; }
    if (t >= 20) { p->ears += 0.2f * k_pulse(t, 20, 8); p->head_dy -= 0.5f * k_pulse(t, 18, 6); }
    if (t >= 21 && t < 26) p->eyes = EY_HAPPY;
    /* 746-749: the head goes back (anticipation); 750: CHOMP (the mouth opens and shuts behind the muffin) */
    float ant = k_ease(t, 26, 29) * (t < 30), chomp = k_snap(t, 29, 1, 0.3f) * (1 - k_ease(t, 32, 36));
    p->head_dx += -0.8f * ant + 1.5f * chomp; if (t >= 30 && t < 32) p->sq *= 0.94f;
    if (t >= 27 && t < 30) p->eyes = EY_HAPPY;
    if (t >= 28 && t < 30) { p->mshape = MO_OPEN; p->mouth = 0.8f; }   /* open only while the muffin covers it */
    if (t >= 30) { p->mshape = MO_FLAT; p->eyes = EY_HAPPY; }
    /* 751-752 held; 753 the eyes snap open; cheeks full of key, sweat, the ears droop; the muffin comes down */
    p->armR += (1.15f - p->armR) * lower; p->elbR += (0.35f - p->elbR) * lower;
    if (t >= 33) { p->eyes = EY_SHOCK; p->pupil = -1; p->look_x = 0.2f; p->look_y = 0; p->sq *= 1 + 0.04f * k_ease(t, 35, 37); p->sweat = t >= 36; p->ears = lerp(1.0f, 0.6f, k_ease(t, 35, 43)); p->mshape = MO_FLAT; p->brow = 0.4f; }
    if (t >= 50) { p->mshape = MO_WOBBLE; }
    /* 774-779: the free paw (hand 0) to her mouth, elbow first; 780 the key comes out; ears up at 783 */
    float pinch = k_ease(t, 54, 59), pull = c01(k_snap(t, 58, 2, 0.2f)) + 0.2f * (t >= 60 && t < 61);
    p->armL = 0.35f + 1.95f * pinch - 0.2f * pull; p->elbL = 1.2f * k_ease(t, 55, 59) + 0.25f * pull;
    if (t >= 57) p->pawL = PW_HOLD;
    if (t >= 56 && t < 60) p->drag = -1;
    if (t >= 60) { p->mshape = MO_SMILE; p->smile = 0.3f * k_ease(t, 64, 68); p->sweat = 0; p->eyes = t < 64 ? EY_WIDE : EY_SPARKLE; p->pupil = t < 64 ? 0 : 0.7f; p->ears = 0.6f + 0.55f * k_back(t, 63, 67, 1.6f); p->brow = 0.5f * k_ease(t, 60, 62); p->look_x = -0.7f; p->look_y = -0.6f; }
    if (t >= 66) { p->look_x = lerp(-0.7f, 1, k_ease(t, 66, 68)); p->look_y = lerp(-0.6f, 0, k_ease(t, 66, 68)); p->head_tilt = 0.15f * k_ease(t, 68, 72); }   /* for me? */
    act_idle(p, gt, 21, t >= 33 && t < 60 ? 0.15f : 0.35f);
    if (t > 45 && t < 54) act_hold(p, t, 45, 7);                       /* 770 matches 765: the x-ray froze her in it */
}
static void s_muffin(float t, float len) {
    Skin n = sk_nana(), s = sk_sunny();
    if (t >= 46 && t < 50) {                                              /* the x-ray: 4 frames, her silhouette and the horned key */
        tk_clear(PAL_PAINT(PAINT_NAVY, 0));
        Pose ps; t2_m_sunny(45, &ps, NULL);
        wd_cam(ps.x + 1, ps.y - 18, 4.0f);
        Skin x = s; x.extras |= RX_SILHOUETTE; x.fur = PAL_PAINT(PAINT_COBALT, 1); x.accent = PAL_PAINT(PAINT_SKY, 2);
        rig_draw(&x, &ps, NULL, G0 + t);
        for (int k = 0; k < 6; k++) wd_line(ps.x - 30, ps.y - 40 + k * 7.0f + fmodf(t * 2.5f, 7), ps.x + 30, ps.y - 40 + k * 7.0f + fmodf(t * 2.5f, 7), 0.2f, PAL_PAINT(PAINT_NAVY, 1));
        key_w(ps.x + 2.8f, ps.y - 16.2f, 0.75f);
        tk_text(8, 8, "X-RAY", PAL_PAINT(PAINT_SKY, 2), 1); return;
    }
    wd_cam(0, -24, 2.7f);                                              /* locked 2-shot: Sunny left, Nana right */
    fair_backdrop(G0 + t, -100, 100);
    lanterns(-70, 70, -58, 7, 6, NULL, G0 + t);                          /* the fair's lanterns, above their heads */
    rig_shadow = PAL_RAMP(RAMP_PEACH, 4);
    t2_shadow(T2_SX - 13, 0, 5.5f, 1.2f); t2_case(T2_SX - 13, 0, 0, 1);  /* her suitcase, set down beside her */
    /* the muffin: on Nana's paw, then on both (730-734), then on Sunny's (735). It is at the hands, never in the air */
    float nx, ny, sx, sy;
    t2_hand_at(&n, t2_m_nana, NULL, t, 0, &nx, &ny);
    t2_hand_at(&s, t2_m_sunny, NULL, t, 1, &sx, &sy);
    float w = k_ease(t, 10, 15), mx = lerp(nx - 2.6f, sx + 2.9f, w), my = lerp(ny - 3.2f, sy - 1.8f, w);
    int bitten = t >= 30;
    if (t >= 25 && t < 31) { float bu = k_ease(t, 25, 28.5f); t2_save(); rig_play(&s, t2_m_sunny, NULL, t, NULL); mx = lerp(mx, rig_mouth_x + 1.6f, bu); my = lerp(my, rig_mouth_y + 1.4f, bu); memcpy(tk_fb, t2_fb, sizeof t2_fb); }
    if (t >= 31 && t < 37) { float bu = 1 - k_ease(t, 31, 37); t2_save(); rig_play(&s, t2_m_sunny, NULL, 30, NULL); float ax = rig_mouth_x + 1.6f, ay = rig_mouth_y + 1.4f; memcpy(tk_fb, t2_fb, sizeof t2_fb); mx = lerp(mx, ax, bu); my = lerp(my, ay, bu); }
    float nhx, nhy;
    if (t < 10) { rig_play(&s, t2_m_sunny, NULL, t, NULL); rig_play(&n, t2_m_nana, NULL, t, NULL); nhx = rig_head_x; nhy = rig_head_y; t2_muffin(mx, my, 0); rig_grip(0, 0, 4.5f); }
    else if (t < 15) { rig_play(&n, t2_m_nana, NULL, t, NULL); nhx = rig_head_x; nhy = rig_head_y; t2_muffin(mx, my, 0); rig_grip(0, 0, 4.5f); rig_play(&s, t2_m_sunny, NULL, t, NULL); }
    else { rig_play(&n, t2_m_nana, NULL, t, NULL); nhx = rig_head_x; nhy = rig_head_y; rig_play(&s, t2_m_sunny, NULL, t, NULL); t2_muffin(mx, my, bitten); if (t < 25 || t >= 37) rig_grip(1, 0, 4.5f); }
    float mox = rig_mouth_x, moy = rig_mouth_y;                         /* Sunny was drawn last */
    if (t >= 33 && t < 60) t2_key_bow(mox + 1.4f, moy + 0.4f, 0.45f);
    if (t >= 58) {                                                       /* the key: pinched at her mouth, out ON 780, held up */
        float kx = rig_hand_x[0], ky = rig_hand_y[0], u = c01(k_snap(t, 58, 2, 0.2f));
        key_w(lerp(mox + 1.4f, kx + 0.5f, u), lerp(moy + 0.4f, ky - 2.6f, u), 0.6f);
        rig_grip(0, 0, 1.0f);
        if (t >= 60) tk_sparkles((int)wd_sx(kx + 3), (int)wd_sy(ky - 3), (int)(t - 60), 4, 10);
    }
    for (int q = 0; q < 3; q++) {                                        /* three crumbs fall and bounce */
        float age = t - 30 - q * 1.5f; if (age < 0 || age > 22) continue;
        float x0 = mox + 4 + q * 1.4f, fy = moy + 3 + 1.2f * age + 0.18f * age * age, x = x0 + 0.25f * age * (q + 0.5f);
        if (fy > -0.6f) fy = -0.6f - 2.0f * fabsf(sinf((age - 8) * 0.6f)) * expf(-(age - 8) * 0.25f);
        wd_blob_ol(x, fy, 0.7f, 0.55f, 0, PAL_PAINT(PAINT_CARAMEL, 2), PAL_PAINT(PAINT_CHOCOLATE, 1), WB_OUT);
    }
    if (t >= 36 && t < 38) tk_star((int)wd_sx(nhx - 4.6f), (int)wd_sy(nhy - 2.2f), t < 37 ? 3 : 2, PAL_WHITE);   /* a glint on her glasses */
    if (t < 46) word("CRUNCH", wd_sx(mox - 14), wd_sy(moy - 9), t - 30, PAL_PAINT(PAINT_MAGENTA, 0));
}
/* V12 800-879: "We saved a little egg for you," - Nana's paw tucks the towel round the egg, pats it ON 820, sets a little lamp
 * down ON 830; cut ON 840 ("egg") to the basket: the lamp lights, the tag turns to read on "for", the egg answers on "you" */
/* a soft round glow: an ordered dither that thins out toward the rim (no hard edge, no flicker) */
static void t2_glow(float wx, float wy, float r, uint8_t c, float dens) {
    static const unsigned char B[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    float cx = wd_sx(wx), cy = wd_sy(wy), R = r * wd_z;
    for (int y = (int)(cy - R); y <= (int)(cy + R); y++) for (int x = (int)(cx - R); x <= (int)(cx + R); x++) {
        if ((unsigned)x >= TW || (unsigned)y >= TH) continue;
        float d = hypotf(x + 0.5f - cx, y + 0.5f - cy) / R; if (d >= 1) continue;
        if (B[y & 3][x & 3] < dens * 16 * (1 - d) * (1 - d)) tk_fb[y][x] = c;
    }
}
static void t2_lamp(float lx, float ly, float lit, float t) {
    float sq = lit < 1.2f ? 1 : 1 + 0.25f * expf(-(lit - 1.2f) * 6) * sinf((lit - 1.2f) * 30);
    if (lit >= 1.2f) { t2_glow(lx, ly - 13, 26, PAL_RAMP(RAMP_CANDY, 7), 0.75f * c01((lit - 1.2f) * 4)); wd_blob(lx, ly - 13, 6.5f, 6.5f, 0, PAL_RAMP(RAMP_CANDY, 6), 0); }
    wd_rect(lx - 5 * sq, ly - 3, 10 * sq, 3, PAL_PAINT(PAINT_HONEY, 0), 0);
    wd_line(lx, ly - 3, lx, ly - 9, 1.2f, PAL_PAINT(PAINT_HONEY, 1));
    wd_blob(lx, ly - 13 / sq, 4.2f * sq, 4.0f / sq, 0, lit >= 1.2f ? PAL_RAMP(RAMP_CANDY, 7) : PAL_PAINT(PAINT_BONE, 1), WB_OUT | WB_SHADE);
    wd_quad(lx - 5, ly - 16 / sq, lx + 5, ly - 16 / sq, lx + 3, ly - 20 / sq, lx - 3, ly - 20 / sq, PAL_PAINT(PAINT_MINT, 1), PAL_PAINT(PAINT_MINT, 0));
}
static void t2_basket_front(float towel) {                            /* set_bakery's towel, basket and handle, again, over the egg */
    float bx = 22, by = 14, tw = towel;
    wd_blob(bx - 6 + tw * 2, by + 1 - tw * 2, 4.5f, 3.2f, -0.4f - tw * 0.3f, PAL_WHITE, WB_ALL);
    wd_blob(bx + 6 - tw * 1.5f, by + 1 - tw * 1.5f, 4.2f, 3.0f + tw, 0.5f, PAL_WHITE, WB_ALL);
    for (int k = 0; k < 4; k++) wd_line(bx - 9 + k * 5, by - 1, bx - 8 + k * 5, by + 3, 0.5f, PAL_PAINT(PAINT_ROSE, 2));
    wd_blob(bx, by + 4, 12, 6, 0, PAL_PAINT(PAINT_CARAMEL, 1), WB_ALL);
    for (int k = -4; k <= 4; k++) wd_line(bx + k * 2.4f, by + 0.5f, bx + k * 2.1f, by + 8.5f, 0.45f, PAL_PAINT(PAINT_CARAMEL, 0));
    wd_line(bx - 11, by + 2, bx + 11, by + 2, 0.8f, PAL_PAINT(PAINT_CARAMEL, 2));
    for (int k = 0; k < 12; k++) {
        float a0 = PI + k / 12.0f * PI, a1 = PI + (k + 1) / 12.0f * PI;
        wd_line(bx + cosf(a0) * 11, by + 1 + sinf(a0) * 13, bx + cosf(a1) * 11, by + 1 + sinf(a1) * 13, 1.1f, PAL_PAINT(PAINT_CARAMEL, 0));
    }
}
static void t2_tag(float tag_t) {                                     /* set_bakery's tag, again, over the basket */
    float ax = 22 - 9, ay = 14 - 7, sw = sinf(tag_t * 0.09f);
    float turn = cosf((tag_t < 165 ? 165 - tag_t : 0) * 0.04f) * (tag_t < 165 ? 1.0f : 1.0f - 0.04f * fabsf(sinf(tag_t * 0.07f)));
    float tx = ax - 4 + sw * 1.5f, ty = ay + 6;
    wd_line(ax, ay, tx, ty, 0.3f, PAL_GRAY_D);
    int sx = (int)wd_sx(tx), sy = (int)wd_sy(ty), w = (int)(fabsf(turn) * 28 * wd_z), h = (int)(7 * wd_z);
    if (w > 1 && h > 2) {
        tk_rect(sx - w / 2, sy, w, h, PAL_PAINT(PAINT_BONE, 2)); tk_frame(sx - w / 2, sy, w, h, PAL_PAINT(PAINT_CARAMEL, 0));
        if (turn > 0.85f && w > 70) { tk_text(sx - 39, sy + h / 2 - 9, "for whoever's", PAL_PAINT(PAINT_CHOCOLATE, 1), 1); tk_text(sx - 15, sy + h / 2 + 1, "next.", PAL_PAINT(PAINT_CHOCOLATE, 1), 1); }
        else if (turn > 0.5f) for (int k = 0; k < 2; k++) tk_rect(sx - w / 2 + 3, sy + h / 2 - 6 + k * 9, w - 6, 2, PAL_PAINT(PAINT_CHOCOLATE, 2));
    }
}
static void s_egg_gift(float t, float len) {
    int close = t >= 40;
    if (close) wd_cam(24, 8, 3.4f); else wd_cam(30, -6, 2.2f);          /* two locked set-ups, a cut ON 840 */
    /* the paw: in from the top right; it smooths the towel and pats it ON 820; picks the lamp off the shelf; sets it down ON 830 */
    float towel = 0.6f * k_ease(t, 8, 18) + 0.4f * c01(k_snap(t, 18, 2, 0.1f));
    float lampy = -6 + 27 * k_ease(t, 24, 30), lit = close ? 1.2f + 0.1f * (t - 40) : 0;
    float tag_t = 101 + t;
    set_bakery(G0 + t, 0, towel, 0, tag_t);
    set_egg(22, 13, 5.2f, 0.12f * k_spring(t, 58.3f, 1, 0.9f, 0.12f), 0, G0 + t);   /* the egg answers on "you" (860) */
    t2_basket_front(towel); t2_tag(tag_t);
    t2_lamp(52, lampy, lit, G0 + t);
    if (!close) {
        float px = lerp(76, 34, k_ease(t, 0, 10)) + 2 * sinf((t - 12) * 0.55f) * k_ease(t, 12, 14) * (1 - k_ease(t, 17, 18)), py = lerp(-10, 9, k_ease(t, 0, 10)) + 2 * c01(k_snap(t, 18, 2, 0.1f)) * (1 - k_ease(t, 20, 23));
        float up = k_ease(t, 20, 24);                                   /* to the lamp on the shelf, then down with it */
        px = lerp(px, 50, up); py = lerp(py, lampy - 21, up);
        float go = k_ease(t, 31, 39); px += 32 * go; py -= 40 * go * go;
        set_paw(px, py, G0 + t);
    }
    if (close) t2_word2("?", wd_sx(22), wd_sy(-4), t - 61, PAL_PAINT(PAINT_MAGENTA, 1), PAL_WHITE);
}
/* V13 880-919: "what's inside?" - behind a table, everyone leans in to the little egg, one head a beat: Sunny ON 880, Nana 890,
 * Fuzz 900, Pip (popping up) 910. V14 920-959: "We'll see!" - the same set-up: a held breath, the egg knocks ON 940, and each
 * one jumps in their own time and way; curiosity wins and they lean back in as the cut comes */
static void egg_table(float t, float rot, float crack, float r) {
    wd_rect(-70, 8, 140, 60, PAL_RAMP(RAMP_WOOD, 4), PAL_RAMP(RAMP_WOOD, 2));
    wd_blob_ol(0, 8, 24, 6, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);
    for (int i = -3; i <= 3; i++) wd_line(i * 6, 4, i * 6.5f, 12, 0.5f, PAL_PAINT(PAINT_ROSE, 2));
    set_egg(0, 6, r, rot, crack, G0 + t);
}
static void t2_egg_table(float t, float rot, float r) {               /* the table for this section: a lit edge, the egg's own shadow */
    wd_rect(-90, 8, 180, 60, PAL_RAMP(RAMP_WOOD, 4), PAL_RAMP(RAMP_WOOD, 2));
    wd_rect(-90, 8, 180, 2, PAL_RAMP(RAMP_WOOD, 6), 0);
    wd_blob_ol(0, 8, 24, 6, 0, PAL_WHITE, PAL_PAINT(PAINT_ROSE, 1), WB_OUT | WB_SHADE);
    for (int i = -3; i <= 3; i++) wd_line(i * 6, 4, i * 6.5f, 12, 0.5f, PAL_PAINT(PAINT_ROSE, 2));
    wd_blob_ol(0, 7, 9, 2, 0, PAL_PAINT(PAINT_ROSE, 2), PAL_PAINT(PAINT_ROSE, 2), 0);
    set_egg(0, 6, r, rot, 0, G0 + t);
}
typedef struct { float x, y, key, dir, seed; int who; } T2Lean;     /* who: 0 Sunny, 1 Nana, 2 Fuzz, 3 Pip */
static void t2_leaner(float T, Pose *p, void *ctx) {                 /* T = frames since 880 (both shots) */
    const T2Lean *c = ctx; float gt = 880 + T, dir = c->dir, k = c->key;
    pose_rest(p, c->x, c->y); p->plant=1;
    float notice=k_ease(T,k-8,k-2),face=k_ease(T,k-5,k+2),body=k_ease(T,k-2,k+6);
    p->turn=dir*(0.26f+0.38f*body);
    float in = k_back(T, k - 6, k, 1.4f), ant = k_pulse(T, k - 9, 4);
    if (c->who == 3) {                                                  /* Pip pops up from below the table edge, ON 910 */
        p->y += 22 * (1 - k_ease(T, k - 7, k - 2));                       /* all of him below the edge until he pops up, ears too */ act_hop(p, T, k - 6, 6, 3);
        in = k_back(T, k - 3, k + 2, 1.3f);
    }
    /* the knock (940 = T 60): the held breath before it, then each reaction in its own time */
    float pre = k_ease(T, 53, 56);
    float rx = c->who == 3 ? 63 : c->who == 0 ? 64 : c->who == 1 ? 66 : 68, jump = T >= rx - 1 ? 1 : 0, back = 0;
    if (c->who == 0) back = k_snap(T, rx - 2, 2, 0.3f) * (1 - k_ease(T, 72, 78));
    if (c->who == 1) back = 0.5f * k_ease(T, rx - 2, rx + 3) * (1 - k_ease(T, 73, 79));
    if (c->who == 2) back = k_ease(T, rx - 2, rx + 4) * (1 - k_ease(T, 72, 79));
    if (c->who == 3) back = 0;
    float keep = c->who == 0 ? 1 - 0.25f * back : 1 - back;            /* Sunny keeps most of her lean: her jump is up, not back into Fuzz */
    float lean_in = (c->who==2?0.17f:0.23f) * in * keep;
    p->lean = dir * (lean_in - 0.05f * ant - 0.2f * back * (c->who == 2 ? 1.0f : c->who == 0 ? 0 : 0.6f));   /* Sunny jumps straight up: she never covers Fuzz */
    p->head_dx = dir * (c->who==2?1.6f:2.0f) * in * keep; p->sq *= 1 + 0.05f * in;
    p->look_x = dir * (0.25f+0.65f*notice); p->look_y = 0.12f+0.50f*notice;
    p->armL = p->armR = 0.4f;
    p->mshape = MO_SMILE; p->mouth = 0; p->smile = 0.3f;
    switch (c->who) {
    case 0: p->eyes = EY_SPARKLE; p->pupil = 0.6f;
        if (T >= 11 && T < 17) { p->look_x = 1; p->look_y = 0.1f; }    /* she glances at Nana when Nana arrives */
        if (jump) { p->eyes = T < 74 ? EY_SHOCK : EY_SPARKLE; p->pupil = T < 74 ? -1 : 0.6f; p->ears = 1 + 0.35f * k_back(T, rx - 1, rx + 2, 1.8f) * (1 - k_ease(T, 72, 78)); act_hop(p, T, rx - 1, 3, 1.5f); }   /* the hop is straight up: Fuzz's face stays clear */
        break;
    case 1: p->eyes = EY_HAPPY;
        if (T >= 31 && T < 37) { p->eyes = EY_DOT; p->look_x = -0.8f; p->look_y = 0.8f; p->smile = 0.7f; }   /* she looks down at Pip and smiles */
        if (jump) { float hand = k_ease(T, rx - 2, rx + 3) * (1 - k_ease(T, 74, 80)); p->armR = 0.4f + 0.9f * hand; p->elbR = 1.6f * hand; p->eyes = T < 74 ? EY_DOT : EY_HAPPY; p->look_x = -0.9f; p->look_y = 0.5f; p->brow = 0.6f * hand; }
        t2_sing(p, gt, LIPV_LEAD, LIPO_LEAD, 0.9f);
        break;
    case 2: p->eyes = EY_DOT; p->brow = 0.6f; p->smile = 0.5f;
        if (jump) { p->brow = 0.6f + 0.6f * back; p->eyes = T < 71 ? EY_WIDE : EY_HAPPY; float ch = (T >= 72 && T < 78) ? (((int)(T - 72) / 3) & 1 ? -0.8f : 0.8f) * (1 - k_ease(T, 76, 79)) : 0; p->shrugL += ch; p->shrugR += ch; if (T >= 71) { p->mshape = MO_OPEN; p->mouth = 0.25f; p->smile = 0.7f; } }
        break;
    default: p->eyes = EY_DOT; p->mshape = MO_FLAT; p->ears = 1.15f; p->look_x = dir * 0.8f; p->look_y = 0.3f;
        if (jump) {                                                     /* Pip ducks below the edge with Mr. Flops; peeks up, eyes first, at 954 */
            p->y += 12 * c01(k_snap(T, rx - 2, 2, 0.1f)) * (1 - k_ease(T, 72, 77)); p->eyes = EY_WIDE; p->ears = 0.6f; p->armL = 1.2f; p->elbL = -1.3f; p->armR = 1.1f; p->elbR = 1.2f;
        }
        break;
    }
    /* Each face follows its own arrival and delayed knock reaction. The
     * gaze goes back to the egg before the torso settles. */
    float startle=k_ease(T,rx-2,rx+2)*(1-k_ease(T,72,79));
    float gy=p->look_y, gx=p->look_x;
    act_focus(p,dir*(0.30f+0.46f*face-0.24f*startle),gx,gy,1);
    p->head_tilt+=dir*(0.06f*face-0.09f*startle);
    if (T >= 56 && T < 60) { p->drag = -1; p->look_x = dir * 0.6f; p->look_y = 0.8f; }   /* the held breath: everyone still, eyes on the egg */
    else {
        if (T >= 54 && T < 56) { p->look_x = dir * 0.6f; p->look_y = 0.8f; }
        if (T > k + 3 && T < 54) act_hold(p, T, k + 3, c->seed);
        act_idle(p, gt, c->seed, T >= 60 ? 0.25f : 0.4f * (1 - pre));
    }
}
static void t2_leaners(float T) {
    Skin s = sk_sunny(), n = sk_nana(), f = sk_fuzz(), pp = sk_pip(); pp.s = 0.7f;
    T2Lean a = { -27, 17, 0, 1, 1, 0 }, b = { 43, 20, 10, -1, 2, 1 }, c = { -48, 24, 20, 1, 3, 2 }, d = { 22, 15, 30, -1, 4, 3 };
    rig_shadow = 0;
    rig_play(&f, t2_leaner, &c, T, NULL); rig_play(&s, t2_leaner, &a, T, NULL); rig_play(&n, t2_leaner, &b, T, NULL);
    int lod = rig_lod; rig_lod = 1; rig_play(&pp, t2_leaner, &d, T, NULL); rig_lod = lod;   /* the same detail as the grown-ups beside him */
}
static void s_lean_in(float t, float len) {
    sky3(PAL_RAMP(RAMP_PEACH, 7), PAL_RAMP(RAMP_PEACH, 6), PAL_RAMP(RAMP_PASTEL_PINK, 6));
    wd_cam(0, -5, 2.02f);                                               /* locked: every head in frame */
    t2_leaners(t);
    t2_egg_table(t, 0.02f * sinf(t * 0.5f) * k_ease(t, 24, 36), 8);
}
static void s_egg_knock(float t, float len) {
    sky3(PAL_RAMP(RAMP_PEACH, 7), PAL_RAMP(RAMP_PEACH, 6), PAL_RAMP(RAMP_PASTEL_PINK, 6));
    wd_cam(0, -5, 2.02f);
    t2_leaners(t + 40);
    float shiver = (t >= 16 && t < 20) ? (((int)t & 1) ? 0.03f : -0.03f) : 0;
    float rock = 0.25f * c01(k_snap(t, 18, 2, 0.3f)) * (t < 21) + (t >= 21 ? 0.25f * expf(-(t - 21) * 0.18f) * cosf((t - 21) * 0.75f) : 0);
    t2_egg_table(t + 40, shiver + rock, 8);
    t2_word2("KNOCK", wd_sx(0), wd_sy(-21), t - 20, PAL_PAINT(PAINT_MAGENTA, 1), PAL_WHITE);
    if (t >= 20 && t < 23) tk_post_shake(0, 2);
}
