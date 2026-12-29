/* combat_hud.c - the shooter's HUD and first-person weapon (owner: action).
 *
 * Three layouts (OPT_HUD_LAYOUT): CUTE (floating pastel badges: your own
 * citizen's face, heart + health, shield + armour, candy ammo pill),
 * CLASSIC (a Doom-style status bar along the bottom, textured, with the
 * face in the middle) and MINIMAL. Both badge layouts morph from the cute
 * pastel look into a hellish blood-and-bone look as you walk onto hell
 * floors (combat_s.hell). Plus: crosshair per option + colour, hit
 * markers, floating damage numbers, directional damage chevrons, lock-on
 * reticle, boss bar, keys, objective, combo counter, pet buff, scope
 * overlay, low-health heartbeat, and the welded weapon in your paws with
 * bob, sway, kick, reload dip, muzzle flash.
 */
#include "combat_int.h"
#include "ui_internal.h"
#include "doomo/txt.h"      /* S3: the stashed story captions */

static DoomoView3D hud_view;      /* camera of the last built view */
#if defined(GBA_COMBAT_WEAPON_POSES)
static int prepared_weapon = -1;
#endif
static int hud_t;
static int obj_t;
static DoomoImage face_img, bar_img;

void combat_hud_reset(void)
{
#if defined(GBA_COMBAT_WEAPON_POSES)
    prepared_weapon = -1;
#endif
    hud_t = 0;
    obj_t = 150;
}

int combat_hud_style(void) { return combat_s.hell; }

/* ---- projection (same maths as the reference raycaster) ------------------ */
static int focal_px(const DoomoView3D *v)
{
    int fov = opt_get(OPT_FOV);
    int plane = fov == 0 ? 36000 : fov == 2 ? 52000 : 43250;
    return (int)(((int64_t)v->vw / 2 * 65536) / plane);
}

void combat_hud_project(fix16 x, fix16 y, fix16 z, int *sx, int *sy, int *visible)
{
    const DoomoView3D *v = &hud_view;
    int64_t rx = (int64_t)x - v->x, ry = (int64_t)y - v->y;
    int64_t dirx = fx_cos(v->angle), diry = fx_sin(v->angle);
    int64_t depth = (rx * dirx + ry * diry) >> 16;
    int64_t lat = (rx * -diry + ry * dirx) >> 16;
    int focal = focal_px(v);
    int horizon = v->vy + v->vh / 2 + (int)((int64_t)v->pitch * focal * 84 / (256 * 100));
    int64_t eye = (int64_t)v->z + ((int64_t)v->bob * 65536);   /* (integration) bob may be < 0 */
    *visible = 0;
    if (depth < ((int64_t)8 << 16)) return;
    *sx = v->vx + v->vw / 2 + (int)(lat * focal / depth);
    *sy = horizon - (int)(((int64_t)z - eye) * focal / depth);
    *visible = *sx >= -16 && *sx < v->vx + v->vw + 16 && *sy >= -16 && *sy < v->vy + v->vh + 16;
}

/* ---- palette helpers ----------------------------------------------------- */
typedef struct HudPal {
    uint8_t fill, fill_hi, fill_lo, outline, text, text_out, accent, accent2, dim;
} HudPal;

static uint32_t panel_key;      /* ui_panel_key() of this picture */

static void hud_pal(HudPal *p)
{
    if (combat_s.hell >= 128 || combat_s.map_id == MAPID_BONE_CATHEDRAL ||
        combat_s.map_id == MAPID_BONE_CAPITAL) {
        p->fill = PAL_RAMP(RAMP_BLOOD, 1);
        p->fill_hi = PAL_RAMP(RAMP_BLOOD, 3);
        p->fill_lo = PAL_RAMP(RAMP_BLOOD, 0);
        p->outline = PAL_RAMP(RAMP_BONE, 3);
        p->text = PAL_RAMP(RAMP_BONE, 7);
        p->text_out = PAL_RAMP(RAMP_BLOOD, 0);
        p->accent = PAL_RAMP(RAMP_LAVA, 6);
        p->accent2 = PAL_RAMP(RAMP_LAVA, 4);
        p->dim = PAL_RAMP(RAMP_BONE, 4);
    } else {
        p->fill = PAL_UI_PINK;
        p->fill_hi = PAL_RAMP(RAMP_PASTEL_PINK, 7);
        p->fill_lo = PAL_RAMP(RAMP_PASTEL_PINK, 4);
        p->outline = PAL_UI_PINK_D;
        p->text = PAL_WHITE;
        /* Dark raspberry keeps the score and objective legible even
         * when a bright sky or a striped ceiling passes behind them. */
        p->text_out = PAL_RAMP(RAMP_PASTEL_PINK, 0);
        p->accent = PAL_PAINT(PAINT_CHERRY, 1);
        p->accent2 = PAL_UI_MINT;
        p->dim = PAL_RAMP(RAMP_PASTEL_PINK, 2);
    }
}

/* Where the first layout's panels sit. The GBA stands all three on the screen's bottom edge: its view leaves out
 * what they hide (combat_hud_cover), and a strip of floor below them cost nearly as much as it saved. There
 *   - their bottom corners are square: all that a panel's column hides then reaches down to the screen's edge;
 *   - they start and end on the view's four-pixel columns, so whole columns are hidden;
 *   - they do not touch each other or the clock (levels_play.c): a panel drawn over is drawn again. */
#if defined(DOOMO_PLATFORM_GBA)
enum { HUD_BASE = 28, FACE_RISE = 12, AMMO_RISE = 2, HUD_SIDE = 4, PILL_X = 52, AMMO_W = 72, AMMO_STEP = 4, STANDS = 1 };
#else
enum { HUD_BASE = 30, FACE_RISE = 14, AMMO_RISE = 3, HUD_SIDE = 3, PILL_X = 50, AMMO_W = 70, AMMO_STEP = 1, STANDS = 0 };
#endif

/* ui_round_rect(x, y, w, h, r, c) of a panel at the bottom of the screen: square below when it stands on the edge */
static void foot_rect(int x, int y, int w, int h, int r, uint8_t c)
{
    if (STANDS) ui_round_rect_rows(x, y, w, h + r, r, c, 0, h);
    else ui_round_rect(x, y, w, h, r, c);
}

/* the rows of such a panel, for plat_panel_body: the square corners' lie below the screen */
static int foot_h(int h, int r) { return STANDS ? h + r : h; }

static void panel(int x, int y, int w, int h, int foot, const HudPal *p)
{
    void (*rect)(int, int, int, int, int, uint8_t) = foot ? foot_rect : ui_round_rect;
    rect(x, y, w, h, 4, p->outline);
    rect(x + 1, y + 1, w - 2, h - 2, 3, p->fill);
    plat_rect(x + 3, y + 2, w - 6, 1, p->fill_hi);
    plat_rect(x + 3, y + h - 3, w - 6, 1, p->fill_lo);
}

#if defined(DOOMO_PLATFORM_GBA)
#include "../gen/bone_digits.inc"
enum { BONE_DIGIT_W = 12, BONE_DIGIT_H = 20 };
/* hud_pal's text and accent on the hell HUD, then on the pink one (test on the ROM: the same pixels as ui_text_big) */
static const uint8_t bone_digits[4][10][BONE_DIGIT_W * BONE_DIGIT_H] = {
    BONE_DIGITS(PAL_WHITE, PAL_RAMP(RAMP_BONE, 7), PAL_RAMP(RAMP_BLOOD, 0)),
    BONE_DIGITS(PAL_RAMP(RAMP_LAVA, 7), PAL_RAMP(RAMP_LAVA, 6), PAL_RAMP(RAMP_BLOOD, 0)),
    BONE_DIGITS(PAL_WHITE, PAL_WHITE, PAL_RAMP(RAMP_PASTEL_PINK, 0)),
    BONE_DIGITS(PAL_PAINT(PAINT_CHERRY, 2), PAL_PAINT(PAINT_CHERRY, 1), PAL_RAMP(RAMP_PASTEL_PINK, 0)),
};
#undef BONE_DIGITS

#endif

static void num_big(int x, int y, int value, uint8_t col, uint8_t out)
{
    char buf[8];
    doomo_snprintf(buf, sizeof(buf), "%d", value);
#if defined(DOOMO_PLATFORM_GBA)
    /* A changed health or ammo badge reuses the baked glyphs on the frame of the hit or the shot: drawn from the font,
     * the number alone took ~10 ms. */
    int set = out == PAL_RAMP(RAMP_BLOOD, 0) ? (col == PAL_RAMP(RAMP_BONE, 7) ? 0 : col == PAL_RAMP(RAMP_LAVA, 6) ? 1 : -1) :
              out == PAL_RAMP(RAMP_PASTEL_PINK, 0) ? (col == PAL_WHITE ? 2 : col == PAL_PAINT(PAINT_CHERRY, 1) ? 3 : -1) : -1;
    if (set >= 0 && value >= 0 && value <= 999 && lang_tr(buf) == buf) {
        DoomoImage glyph = { BONE_DIGIT_W, BONE_DIGIT_H, 0, 0 };
        const char *digit;
        for (digit = buf; *digit; digit++, x += BONE_DIGIT_W) {
            glyph.pix = bone_digits[set][*digit - '0'];
            /* The third digit reaches the pill's upper-right corner.
             * Images add no body to a retained panel. Name only the
             * opaque glyph pixels outside the rounded fill. */
            if (digit == buf + 2) {
                int row, col;
                for (row = 0; row < 3; ++row) {
                    int inset = ui_round_rect_inset(52, 30, 4, row + 1);
                    for (col = BONE_DIGIT_W - inset; col < BONE_DIGIT_W; ++col) {
                        if (glyph.pix[row * BONE_DIGIT_W + col]) plat_panel_body(x - 1 + col, y - 1 + row, 1, 1, 0);
                    }
                }
            }
            plat_image(x - 1, y - 1, &glyph, 1, 0, 0);
        }
        return;
    }
#endif
    plat_panel_body(0, 0, 0, 0, 0);         /* (its outline may leave the pill) */
    ui_text_big(x, y, buf, 2, col, out);
}

/* ---- icons drawn with primitives ----------------------------------------- */
static void icon_shield(int cx, int cy, uint8_t fill, uint8_t out)
{
    ui_round_rect(cx - 5, cy - 5, 11, 8, 2, out);
    ui_fill_ellipse(cx, cy + 2, 5, 5, out);
    ui_round_rect(cx - 4, cy - 4, 9, 6, 2, fill);
    ui_fill_ellipse(cx, cy + 2, 4, 4, fill);
    plat_rect(cx - 3, cy - 3, 2, 3, ui_lighter(fill));
}

static void icon_skull(int cx, int cy, uint8_t fill, uint8_t out)
{
    ui_fill_circle(cx, cy - 1, 5, out);
    ui_round_rect(cx - 3, cy + 1, 7, 5, 1, out);
    ui_fill_circle(cx, cy - 1, 4, fill);
    ui_round_rect(cx - 2, cy + 1, 5, 4, 1, fill);
    plat_rect(cx - 3, cy - 1, 2, 2, out);
    plat_rect(cx + 2, cy - 1, 2, 2, out);
    plat_rect(cx - 1, cy + 3, 1, 2, out);
    plat_rect(cx + 1, cy + 3, 1, 2, out);
}

static void icon_key(int x, int y, uint8_t col)
{
    ui_heart(x + 4, y + 4, 3, col);
    plat_rect(x + 3, y + 7, 2, 7, PAL_UI_GOLD);
    plat_rect(x + 5, y + 10, 2, 1, PAL_UI_GOLD);
    plat_rect(x + 5, y + 12, 2, 1, PAL_UI_GOLD);
}

static void icon_paw(int cx, int cy, uint8_t fill, uint8_t out)
{
    ui_fill_ellipse(cx, cy + 2, 4, 3, out);
    ui_fill_ellipse(cx, cy + 2, 3, 2, fill);
    ui_fill_circle(cx - 4, cy - 2, 2, out); ui_fill_circle(cx - 4, cy - 2, 1, fill);
    ui_fill_circle(cx - 1, cy - 4, 2, out); ui_fill_circle(cx - 1, cy - 4, 1, fill);
    ui_fill_circle(cx + 2, cy - 4, 2, out); ui_fill_circle(cx + 2, cy - 4, 1, fill);
    ui_fill_circle(cx + 5, cy - 2, 2, out); ui_fill_circle(cx + 5, cy - 2, 1, fill);
}

/* ---- your citizen's face ----------------------------------------------- */
static int face_expr(void)
{
    if (doomo_player.hp <= 0) return EXPR_DEAD;
    if (combat_px.face_t > 0) return combat_px.face_expr;
    if (doomo_player.hp < 30) return EXPR_SAD;
    if (combat_px.combo >= 3 && combat_px.combo_t > 0) return EXPR_HAPPY;
    return EXPR_NEUTRAL;
}

/* (SP8) A new expression (hurt, a combo, low health) is drawn in slices over a few frames while the
 * face shown last stays up (portrait_hold, the title's mechanism), instead of a 45-150 ms render in
 * one frame (DECISIONS 2026-11-08: a stand-in for 2-4 ticks). The hold lasts 8 drawn frames after a
 * change; meanwhile the face keeps one still pose. */
static const DoomoImage *face_crop(int top, int rows)
{
    const DoomoImage *p;
    int ex = face_expr();
#if defined(DOOMO_PLATFORM_GBA)
    /* Even a cache miss with no stand-in must use the sliced path.
     * A whole HUD portrait can otherwise stall a busy 3D frame. */
    portrait_hold(PORTRAIT_HOLD_FIGHT);
#else
    static int8_t shown = -1;
    static uint8_t hold;
    if (ex != shown) {
        if (shown >= 0) hold = 8;
        shown = (int8_t)ex;
    }
    if (hold) { hold--; portrait_hold(1); }
#endif
    p = portrait_image(doomo_player.resident_id, ex);
    portrait_hold(0);
    if (!p || !p->pix || p->h < top + rows) return p;
    face_img.w = p->w;
    face_img.h = (uint16_t)rows;
    face_img.pix = p->pix + top * p->w;
    face_img.uid = doomo_hash32(p->uid ^ 0x0FACE000u ^ (uint32_t)(top << 8) ^ (uint32_t)rows);
    return &face_img;
}

#if defined(DOOMO_PLATFORM_GBA)
void combat_hero_ahead(void) { portrait_fight_ahead(doomo_player.resident_id, combat_weapon()->frame); }
#endif

/* (SP8) The badges are retained panels (platform.h, G7): a platform that still has one from the last
 * frame puts it back instead of drawing its round rects, glyphs and face (the GBA: ~2 ms of a combat
 * frame, docs/GBA.md "Combat detail"). Each key holds
 * everything its pixels depend on; core/tests/test_panel.c plays combat with the panel cache on and
 * off and checks every frame is identical. */
/* The corner the pink badge's sparkle twinkles in, as the badge draws it (0: not the badge's), with the sparkle at each
 * of its four sizes. It is the panel's hole and is drawn on every frame, so a twinkle no longer costs a new badge (~4 ms
 * on the GBA). */
enum { SPARK_X = 44, SPARK_Y = 2, SPARK_W = 7, SPARK_SIZES = 4 };

static void badge_corner(int x, int y, const HudPal *p, const DoomoImage *f, int size)
{
    static uint8_t pix[SPARK_SIZES][SPARK_W * SPARK_W];
    static uint32_t made;
    DoomoImage img = { SPARK_W, SPARK_W, pix[size], 0 };
    uint32_t key = doomo_hash32((f ? f->uid : 0) ^ 0x5BA27C00u);
    if (!key) key = 1;
    if (made != key) {
        int r, c;
        for (r = 0; r < SPARK_W; r++) {
            int row = r + SPARK_Y, in0 = ui_round_rect_inset(52, 40, 8, row), in1 = ui_round_rect_inset(50, 38, 7, row - 1);
            int in2 = row >= 3 ? ui_round_rect_inset(46, 34, 6, row - 3) : 46;
            for (c = 0; c < SPARK_W; c++) {
                int col = c + SPARK_X, v = 0, s;
                int dx = c - SPARK_W / 2, dy = r - SPARK_W / 2, xx = dx * dx, yy = dy * dy;
                if (col < 52 - in0) v = p->outline;
                if (col - 1 < 50 - in1) v = PAL_UI_CREAM;
                if (col - 3 < 46 - in2) v = PAL_RAMP(RAMP_SKY, 6);
                if (f && row >= 3 && row - 3 < f->h && col - 2 < f->w && f->pix[(row - 3) * f->w + col - 2])
                    v = f->pix[(row - 3) * f->w + col - 2];
                pix[0][r * SPARK_W + c] = (uint8_t)v;
                for (s = 1; s < SPARK_SIZES; s++) {                         /* ui_sparkle() */
                    int on = (!(dx && dy) && xx + yy <= s * s) || (s >= 2 && xx < 2 && yy < 2) || (s >= 3 && xx == 4 && yy == 4);
                    pix[s][r * SPARK_W + c] = (uint8_t)(!on ? v : s >= 2 && !(dx || dy) ? PAL_WHITE : PAL_UI_GOLD);
                }
            }
        }
        made = key;
    }
    img.uid = key + (uint32_t)size;
    plat_image(x + SPARK_X, y + SPARK_Y, &img, 1, 0, 0);
}

static void face_badge(int x, int y, const HudPal *p)
{
    /* 34 rows (SP8; was 36): the portrait ends on the badge's inner window instead of running 2 rows
     * past it over the rounded outline's bottom corners, so it lies on the panel's body */
    const DoomoImage *f = face_crop(6, 34);
    int bounce = doomo_player.hurt_flash > 10 ? ui_wave(hud_t, 4, 2) : 0;
    int hell = combat_s.hell >= 128;
    /* not while the face bounces from a hit: shifted 2 px it pokes past the outline's corners */
    int keep = UI_PANELS && doomo_player.hurt_flash <= 10;
    if (keep) {
        uint32_t key = ui_key_int(panel_key, hell);
        key = ui_key_int(key, f ? (int32_t)f->uid : 0);         /* the face, its expression and blink */
        if (!plat_panel_begin(PANEL_COMBAT_FACE, x, y, 52, 40, key)) {
            plat_panel_end();
            if (!hell) badge_corner(x, y, p, f, ui_sparkle_size(hud_t / 3));
            return;
        }
        plat_panel_body(x, y, 52, foot_h(40, 8), 8);
    }
    foot_rect(x, y, 52, 40, 8, p->outline);
    foot_rect(x + 1, y + 1, 50, 38, 7, hell ? PAL_RAMP(RAMP_BLOOD, 2) : PAL_UI_CREAM);
    ui_round_rect(x + 3, y + 3, 46, 34, 6, hell ? PAL_RAMP(RAMP_STONE, 1) : PAL_RAMP(RAMP_SKY, 6));
    if (f) plat_image(x + 2 + bounce, y + 3, f, 1, 0, 0);
    /* glossy corner + sparkle */
    plat_rect(x + 6, y + 2, 10, 1, PAL_WHITE);
    if (hell) {
        if (keep) plat_panel_body(0, 0, 0, 0, 0);               /* (it hangs over the rounded corner) */
        icon_skull(x + 46, y + 6, PAL_RAMP(RAMP_BONE, 6), PAL_RAMP(RAMP_BLOOD, 0));
    }
    if (keep) {
        if (!hell) plat_panel_hole(x + SPARK_X, y + SPARK_Y, SPARK_W, SPARK_W);
        plat_panel_end();
    }
    if (!hell) ui_sparkle(x + 47, y + 5, hud_t / 3, PAL_UI_GOLD);
}

/* ---- crosshair --------------------------------------------------------------- */
static uint8_t crosshair_color(void)
{
    static const uint8_t cols[6] = { PAL_WHITE, PAL_PAINT(PAINT_BUBBLEGUM, 2), PAL_UI_MINT,
                                     PAL_UI_GOLD, PAL_UI_RED, PAL_PAINT(PAINT_CYAN, 2) };
    int c = opt_get(OPT_CROSSHAIR_COLOR);
    return cols[c >= 0 && c < 6 ? c : 0];
}

static void crosshair(int cx, int cy)
{
    int kind = opt_get(OPT_CROSSHAIR);
    uint8_t col = crosshair_color(), dark = PAL_BLACK;
    int gap = 2 + combat_ws.spread / 12 + doomo_player.recoil / 6 + (doomo_player.sprint ? 2 : 0);
    if (doomo_player.crouch) gap = gap * 2 / 3;
    gap = DOOMO_MIN(gap, 12);
    switch (kind) {
    case 0:   /* dot */
        plat_rect(cx - 1, cy - 1, 3, 3, dark);
        plat_rect(cx, cy, 1, 1, col);
        break;
    case 1:   /* cross */
        plat_rect(cx - gap - 4, cy - 1, 4, 3, dark); plat_rect(cx + gap + 1, cy - 1, 4, 3, dark);
        plat_rect(cx - 1, cy - gap - 4, 3, 4, dark); plat_rect(cx - 1, cy + gap + 1, 3, 4, dark);
        plat_rect(cx - gap - 3, cy, 3, 1, col); plat_rect(cx + gap + 1, cy, 3, 1, col);
        plat_rect(cx, cy - gap - 3, 1, 3, col); plat_rect(cx, cy + gap + 1, 1, 3, col);
        break;
    case 2: { /* circle */
        int r = gap + 3, a;
        for (a = 0; a < 4096; a += 256) {
            int px = cx + FIX2INT(fx_cos(a) * r), py = cy + FIX2INT(fx_sin(a) * r);
            plat_rect(px, py, 1, 1, col);
        }
        plat_rect(cx, cy, 1, 1, col);
        break;
    }
    case 3:   /* heart */
        ui_heart(cx, cy, 3 + gap / 4, col);
        break;
    case 4:   /* star */
        ui_star(cx, cy, 4 + gap / 4, col);
        break;
    case 5:   /* skull */
        icon_skull(cx, cy, col, dark);
        break;
    case 6:   /* paw */
        icon_paw(cx, cy, col, dark);
        break;
    default:
        break;
    }
    /* charge / spin-up meter */
    if (combat_ws.charge && combat_px.charge_t > 0) {
        int w = 20 * combat_px.charge_t / combat_ws.charge;
        plat_rect(cx - 11, cy + 9, 22, 4, dark);
        plat_rect(cx - 10, cy + 10, w, 2, combat_px.charge_t >= combat_ws.charge ? PAL_UI_GOLD : col);
    }
    if (combat_ws.spin_up && combat_px.spin > 0 && combat_px.spin < 256) {
        plat_rect(cx - 11, cy + 9, 22, 4, dark);
        plat_rect(cx - 10, cy + 10, 20 * combat_px.spin / 256, 2, PAL_RAMP(RAMP_LAVA, 6));
    }
    /* hit marker */
    if (combat_px.hit_marker && opt_get(OPT_HIT_MARKERS)) {
        uint8_t hc = combat_px.hit_kill ? PAL_UI_RED : combat_px.hit_head ? PAL_UI_GOLD : PAL_WHITE;
        int d = 4 + (6 - DOOMO_MIN(combat_px.hit_marker, 6)) / 2 + (combat_px.hit_kill ? 2 : 0);
        int k;
        for (k = 0; k < 3; k++) {
            plat_rect(cx - d - k, cy - d - k, 1, 1, hc);
            plat_rect(cx + d + k, cy - d - k, 1, 1, hc);
            plat_rect(cx - d - k, cy + d + k, 1, 1, hc);
            plat_rect(cx + d + k, cy + d + k, 1, 1, hc);
        }
    }
}

/* Temporary, below the widest crosshair and its hit marker. The two
 * tracks stay visible together if the player rolls during a reload. */
static void action_meters(int cx, int cy)
{
    if (combat_px.reload_t && combat_ws.reload) {
        const int window = combat_reload_window();
        int x = cx - 15, y = cy + 20;
        int gate = 30 - 30 * window / combat_ws.reload;
        int pos = 30 - 30 * combat_px.reload_t / combat_ws.reload;
        /* On large drums several ticks share a pixel. Keep the cursor
         * outside the mint segment until the actual trigger window. */
        if (combat_px.reload_t > window && pos >= gate) pos = gate - 1;
        plat_rect(x - 1, y - 1, 32, 5, PAL_BLACK);
        plat_rect(x, y, gate, 3, PAL_RAMP(RAMP_STONE, 3));
        plat_rect(x + gate, y, 30 - gate, 3, PAL_UI_MINT);
        if (pos > 0) plat_rect(x, y + 1, pos, 1, PAL_WHITE);
        plat_rect(x + pos - 1, y - 1, 2, 5, PAL_WHITE);
    }
    if (combat_px.roll_cool) {
        int x = cx - ROLL_RECOVERY / 2, y = cy + 27;
        int ready = ROLL_RECOVERY - combat_px.roll_cool;
        int ink = combat_px.roll_buf ? PAL_UI_GOLD : PAL_UI_MINT;
        plat_rect(x - 1, y - 1, ROLL_RECOVERY + 2, 4, PAL_BLACK);
        plat_rect(x, y, ROLL_RECOVERY, 2, PAL_RAMP(RAMP_STONE, 3));
        if (ready > 0) plat_rect(x, y, ready, 2, ink);
    }
}

/* ---- lock-on reticle ------------------------------------------------------- */
static void lock_reticle(void)
{
    const DoomoActor *t;
    int sx, sy, vis, r, k;
    if (doomo_player.lock_target < 0) return;
    t = &doomo_actors[doomo_player.lock_target];
    combat_hud_project(t->x, t->y, t->z + INT2FIX(t->height / 2), &sx, &sy, &vis);
    if (!vis) return;
    r = 10 + DOOMO_MAX(0, 8 - combat_px.lock_ui) + ui_wave(hud_t, 20, 1);
    for (k = 0; k < 4; k++) {
        int a = k * 1024 + hud_t * 24 + 512;
        int px = sx + FIX2INT(fx_cos(a) * r), py = sy + FIX2INT(fx_sin(a) * r);
        if (combat_s.hell >= 128) icon_skull(px, py, PAL_RAMP(RAMP_LAVA, 6), PAL_BLACK);
        else ui_heart(px, py, 3, PAL_PAINT(PAINT_BUBBLEGUM, 2));
    }
}

/* ---- damage numbers --------------------------------------------------------- */
static void damage_numbers(void)
{
    int i;
    for (i = 0; i < DMGNUM_MAX; i++) {
        const DmgNum *d = &combat_dmgnums[i];
        int sx, sy, vis;
        char buf[8];
        if (!d->t) continue;
        combat_hud_project(d->x, d->y, d->z, &sx, &sy, &vis);
        if (!vis) continue;
        doomo_snprintf(buf, sizeof(buf), "%d", d->value);
        sx += (i & 1) ? d->t / 3 : -d->t / 3;
        if (d->crit) ui_text_outline(sx - ui_text_width(buf) / 2, sy - 4, buf, PAL_UI_GOLD, PAL_UI_RED_D);
        else ui_text_outline(sx - ui_text_width(buf) / 2, sy - 4, buf,
                             combat_s.hell >= 128 ? PAL_RAMP(RAMP_BONE, 7) : PAL_WHITE,
                             combat_s.hell >= 128 ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_UI_PINK_D);
    }
}

/* ---- directional damage -------------------------------------------------------- */
static void damage_direction(void)
{
    int rel, sw = plat_screen_w(), sh = plat_screen_h(), cx, cy, k;
    if (!combat_px.dmg_dir_t) return;
    rel = ((combat_px.dmg_dir - doomo_player.angle + 2048) & DOOMO_ANG_MASK) - 2048;
    cx = sw / 2 + FIX2INT(fx_sin(rel) * (sw / 2 - 16));
    cy = sh / 2 - FIX2INT(fx_cos(rel) * (sh / 2 - 16));
    if ((combat_px.dmg_dir_t & 2) || combat_px.dmg_dir_t > 20) {
        for (k = 0; k < 3; k++) {
            int ix = cx - FIX2INT(fx_sin(rel) * (k * 4)), iy = cy + FIX2INT(fx_cos(rel) * (k * 4));
            ui_fill_circle(ix, iy, 3 - k / 2, k == 0 ? PAL_UI_RED : PAL_UI_RED_D);
        }
    }
}

/* ---- the welded weapon in your paws -------------------------------------------- */
static void paint_paw(int cx, int cy, int r, const DoomoLook *l)
{
    uint8_t base = look_skin(l, 1), dark = look_skin(l, 0), light = look_skin(l, 2);
    uint8_t out = ui_darker(dark);
    ui_fill_ellipse(cx, cy, r + 1, r, out);
    ui_fill_ellipse(cx, cy, r, r - 1, base);
    ui_fill_ellipse(cx - 1, cy - 1, r - 2, r - 3, light);
    /* little finger bumps + a fluffy tuft */
    ui_fill_circle(cx - r / 2 - 1, cy - r + 1, 2, out);
    ui_fill_circle(cx - r / 2 - 1, cy - r + 1, 1, base);
    ui_fill_circle(cx + 1, cy - r, 2, out);
    ui_fill_circle(cx + 1, cy - r, 1, base);
    ui_fill_circle(cx + r / 2 + 2, cy - r + 1, 2, out);
    ui_fill_circle(cx + r / 2 + 2, cy - r + 1, 1, base);
    ur_rect(cx - 2, cy + r - 2, 1, 2, dark);
    ur_rect(cx + 2, cy + r - 2, 1, 2, dark);
}

#if defined(DOOMO_PLATFORM_GBA)
extern void gba_blit_under(int x, int y, const DoomoImage *img);       /* video.c: less what the panels will hide */
#endif

static void draw_paw(int cx, int cy, int r, const DoomoResident *me)
{
#if defined(DOOMO_PLATFORM_GBA)
    /* The two first-person paws keep their shape as the gun bobs or fires.
     * Repaint each with the original primitives when the resident's skin changes. */
    enum { PAW_W = 20, PAW_H = 19 };
    static struct {
        uint8_t pixels[PAW_W * PAW_H];
        uint8_t skin, ready;
    } paw[2];
    int slot = r - 7;
    uint8_t skin = RES_LOOK(me, GF_SKIN);
    DoomoImage img = { PAW_W, PAW_H, paw[slot].pixels, 0 };
    if (!paw[slot].ready || paw[slot].skin != skin) {
        DoomoLook look = { .skin = skin };
        memset(paw[slot].pixels, 0, sizeof(paw[slot].pixels));
        ui_raster_target(paw[slot].pixels, 0, 0, PAW_W, PAW_H);
        paint_paw(9, 10, r, &look);
        ui_raster_target_off();
        paw[slot].skin = skin;
        paw[slot].ready = 1;
    }
    gba_blit_under(cx - 9, cy - 10, &img);
#else
    paint_paw(cx, cy, r, RES_LOOK_VIEW(me));
#endif
}

static void muzzle_flash(int mx, int my, const DoomoWeapon *w)
{
    int k, r = 6 + combat_px.flash * 2;
    int pk = combat_ws.pkind;
    uint8_t c1, c2;
    if (opt_get(OPT_REDUCE_FLASH)) r = r * 2 / 3;
    if (pk == PK_PLASMA || pk == PK_BFG || pk == PK_ICE || combat_ws.behaviour == WB_RAIL) {
        c1 = PAL_PAINT(PAINT_CYAN, 1); c2 = PAL_PAINT(PAINT_CYAN, 2);
    } else if (pk == PK_BUBBLE || pk == PK_WATER || pk == PK_HOLY) {
        c1 = PAL_PAINT(PAINT_SKY, 2); c2 = PAL_WHITE;
    } else if (pk == PK_HEART || pk == PK_GLITTER || pk == PK_CANDY || pk == PK_PLUSH ||
               w->style == WSTYLE_CUTE) {
        c1 = PAL_PAINT(PAINT_BUBBLEGUM, 1); c2 = PAL_PAINT(PAINT_LEMON, 2);
    } else {
        c1 = PAL_RAMP(RAMP_LAVA, 5); c2 = PAL_RAMP(RAMP_LAVA, 7);
    }
    if (w->style == WSTYLE_CUTE && combat_ws.behaviour != WB_RAIL) {
        ui_star(mx, my, r, c1);
        ui_star(mx, my, r / 2 + 1, c2);
        for (k = 0; k < 3; k++)
            ui_sparkle(mx + ((k * 37 + hud_t * 5) % 21) - 10, my - 4 - ((k * 23 + hud_t * 3) % 12), (hud_t + k * 5) & 15, c2);
    } else {
        for (k = 0; k < 6; k++) {
            int a = k * 682 + hud_t * 97;
            int px = mx + FIX2INT(fx_cos(a) * (r + 2)), py = my + FIX2INT(fx_sin(a) * (r - 1));
            ui_fill_circle(px, py, 2, c1);
        }
        ui_fill_circle(mx, my, r - 1, c1);
        ui_fill_circle(mx, my, r / 2, c2);
        plat_rect(mx - 1, my - 1, 3, 3, PAL_WHITE);
    }
}

#if defined(DOOMO_PLATFORM_GBA)
extern void gba_blit_weapon(int x, int y, const DoomoImage *img, int prepare_only);

static void draw_weapon_image(int x, int y, const DoomoImage *img, int prepare_only)
{
    /* Skip whole transparent rows of the weapon's 96x64 work image.
     * The two cached bounds cover the idle and firing images. */
    static struct { uint32_t uid; uint8_t top, end; } crop[2];
    static uint8_t next;
    DoomoImage view;
    int slot = crop[0].uid == img->uid ? 0 : crop[1].uid == img->uid ? 1 : -1;
    if (slot < 0) {
        int first = 0, last = img->w * img->h;
        while (first < last && !img->pix[first]) first++;
        while (last > first && !img->pix[last - 1]) last--;
        slot = next;
        next ^= 1;
        crop[slot].uid = img->uid;
        crop[slot].top = (uint8_t)(first / img->w);
        crop[slot].end = (uint8_t)((last + img->w - 1) / img->w);
    }
    view = *img;
    view.pix += crop[slot].top * img->w;
    view.h = (uint16_t)(crop[slot].end - crop[slot].top);
    gba_blit_weapon(x, y + crop[slot].top, &view, prepare_only);
}
#endif

static void weapon_view(void)
{
    const DoomoWeapon *w = combat_weapon();
    const DoomoImage *img;
    const DoomoResident *me = town_res(doomo_player.resident_id);
    int sw = plat_screen_w(), sh = plat_screen_h();
    int x, y, frame = 0, mx, my, gx, gy;
    int bob = combat_px.bob_amp;
    if (doomo_player.hp <= 0 && combat_px.dead_t > 10) return;
    if (combat_px.zoom_t > 160 && combat_ws.zoom >= 2) return;           /* behind the scope */
    /* idle + fire stay in the 2-slot sprite cache while auto-firing (the
     * kick offsets below animate the recovery), so the GBA never
     * recomposes a sprite per shot */
    if (combat_px.flash > 1) frame = 1;
    if (combat_px.reload_t && combat_ws.reload) {
        int prog = combat_ws.reload - combat_px.reload_t;
        if (prog > 4 && combat_px.reload_t > 4) frame = 3;
    }
    if (combat_ws.behaviour == WB_MELEE && combat_px.kick > 32) frame = 1;
    img = weld_view_image(w, frame);
    weld_view_points(w, &mx, &my, &gx, &gy);
    x = sw / 2 - WELD_VIEW_W / 2 + 14;
    y = sh - WELD_VIEW_H + 2;
    x += FIX2INT(fx_sin(combat_px.bob_phase) * bob * 2) + combat_px.sway_x / 16;
    y += FIX2INT((fx_cos(combat_px.bob_phase * 2) < 0 ? -fx_cos(combat_px.bob_phase * 2) : fx_cos(combat_px.bob_phase * 2)) * bob);
    y += combat_px.kick / 16;
    if (combat_ws.behaviour == WB_MELEE && combat_px.kick > 0) x -= combat_px.kick / 8;
    y += combat_px.raise * 72 / 256;
    if (combat_px.reload_t && combat_ws.reload) {
        int prog = combat_ws.reload - combat_px.reload_t;
        int dip = DOOMO_MIN(prog, combat_px.reload_t) * 3;
        y += DOOMO_MIN(dip, 26);
        x -= DOOMO_MIN(dip, 26) / 3;
    }
    if (doomo_player.sprint) { y += 8 + ui_wave(hud_t, 8, 2); x -= 10; }
    if (doomo_player.roll_timer) y += 28;
    if (combat_px.land_t) y += combat_px.land_t / 2;
    if (combat_px.charge_t && combat_ws.charge) {
        y += combat_px.charge_t * 6 / combat_ws.charge;
        if (combat_px.charge_t >= combat_ws.charge) x += (hud_t & 1);
    }
    if (combat_px.zoom_t > 0) {
        /* sights up: slide to the centre */
        int tx = sw / 2 - mx, ty = sh / 2 - my + 18;
        x += (tx - x) * combat_px.zoom_t / 400;
        y += (ty - y) * combat_px.zoom_t / 400;
    }
    /* the off-paw behind, the gun, the trigger paw in front */
    if (me && w->frame != WFRAME_FISTS)
        draw_paw(x + gx - 22, y + gy + 8, 7, me);
    if (img) {
#if defined(DOOMO_PLATFORM_GBA)
#if defined(GBA_COMBAT_WEAPON_POSES)
        if (prepared_weapon != doomo_player.weapon_slot) {
            /* Build the shot pose and its row runs while the weapon is rising.
             * A welded weapon uses exactly the same path as a starter here. */
            const DoomoImage *firing = frame == 1 ? img : weld_view_image(w, 1);
            draw_weapon_image(x, y, firing, 1);
            prepared_weapon = doomo_player.weapon_slot;
        }
#endif
        draw_weapon_image(x, y, img, 0);
#else
        plat_image(x, y, img, 1, 0, 0);
#endif
    }
    if (me && w->frame != WFRAME_FISTS && w->frame != WFRAME_DUAL_PISTOLS)
        draw_paw(x + gx, y + gy + 2, 8, me);
    if (combat_px.flash && combat_ws.behaviour != WB_MELEE)
        muzzle_flash(x + mx, y + my, w);
    if (w->frame == WFRAME_DUAL_PISTOLS && combat_px.flash)
        muzzle_flash(x + mx - 40, y + my + 4, w);
}

static void scope_overlay(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), cx = sw / 2, cy = sh / 2;
    int r = sh * 2 / 5 + (256 - combat_px.zoom_t) / 8, y;
    uint8_t ring = combat_s.hell >= 128 ? PAL_RAMP(RAMP_STEEL, 2) : PAL_UI_PINK_D;
    if (combat_px.zoom_t <= 160 || combat_ws.zoom < 2) return;
    for (y = 0; y < sh; y++) {
        int dy = y - cy, half;
        if (dy * dy >= r * r) { plat_rect(0, y, sw, 1, PAL_BLACK); continue; }
        half = (int)fx_isqrt((uint32_t)(r * r - dy * dy));
        plat_rect(0, y, cx - half, 1, PAL_BLACK);
        plat_rect(cx + half, y, sw - cx - half, 1, PAL_BLACK);
        plat_rect(cx - half, y, 2, 1, ring);
        plat_rect(cx + half - 2, y, 2, 1, ring);
    }
    plat_rect(cx - r + 6, cy, r - 10, 1, PAL_BLACK);
    plat_rect(cx + 5, cy, r - 10, 1, PAL_BLACK);
    plat_rect(cx, cy - r + 6, 1, r - 10, PAL_BLACK);
    plat_rect(cx, cy + 5, 1, r - 10, PAL_BLACK);
    if (combat_weapon()->sight == WSIGHT_HEART_DOT) ui_heart(cx, cy, 3, PAL_PAINT(PAINT_BUBBLEGUM, 1));
    else plat_rect(cx - 1, cy - 1, 3, 3, PAL_UI_RED);
}

/* ---- panels ---------------------------------------------------------------------- */
/* The ammo panel's label line: "Bullets 40" under a magazine count, "Bullets" under a pouch count. It ran
 * into the panel's bottom edge and past its right edge ("Bullets" was clipped at both sizes, C10): the
 * panel is 4 px taller, the label sits under the big count, and the panel grows to the label. */
static const char *ammo_label(char *buf, int cap)
{
    if (combat_ws.ammo_type == 0xFF) return "";
    if (combat_ws.mag_size) {
        doomo_snprintf(buf, cap, "%s %d", lang_tr(doomo_ammo_names[combat_ws.ammo_type]), combat_ammo(combat_ws.ammo_type));
        return buf;
    }
    return lang_tr(doomo_ammo_names[combat_ws.ammo_type]);
}

/* the panel's width: its label's, and at least AMMO_W */
static int ammo_width(const char *label)
{
    return DOOMO_MAX(AMMO_W, (35 + ui_text_width(label) + AMMO_STEP - 1) / AMMO_STEP * AMMO_STEP);
}

#if defined(DOOMO_PLATFORM_GBA)
/* both, kept until the count, the weapon or the language changes (0.2 ms of every picture) */
static const char *ammo_line(char *buf, int cap, int *pw)
{
    static char text[24];
    static uint32_t made;
    static uint8_t width;
    uint32_t key = ui_key_int(ui_key_int(panel_key, combat_ws.ammo_type | (combat_ws.mag_size ? 256 : 0)),
                              combat_ws.ammo_type == 0xFF ? -1 : combat_ammo(combat_ws.ammo_type));
    if (key != made || !width) {
        doomo_snprintf(text, sizeof(text), "%s", ammo_label(buf, cap));
        width = (uint8_t)DOOMO_MIN(ammo_width(text), 255);
        made = key;
    }
    *pw = width;
    return text;
}
#else
static const char *ammo_line(char *buf, int cap, int *pw)
{
    const char *label = ammo_label(buf, cap);
    *pw = ammo_width(label);
    return label;
}
#endif

static void ammo_panel(int right, int y, const HudPal *p)
{
    const DoomoWeapon *w = combat_weapon();
    const DoomoImage *icon = weld_icon_image(w);
    char label_buf[24];
    int slot = doomo_player.weapon_slot;
    int pw;
    const char *label = ammo_line(label_buf, sizeof(label_buf), &pw);
    int x = right - pw;
    /* (SP8, see face_badge) a panel: since C10 the pill is as wide as its label, so the text lies
     * on the panel's body; the key holds everything the label, the width and the big number show */
    if (UI_PANELS) {
        uint32_t key = ui_key_int(panel_key, (combat_s.hell >= 128) | combat_ws.ammo_type << 1);
        key = ui_key_int(key, icon ? (int32_t)icon->uid : 0);
        key = ui_key_int(key, combat_ws.mag_size);
        key = ui_key_int(key, combat_ws.mag_size ? combat_px.mag[slot] : -1);
        key = ui_key_int(key, combat_px.reload_t ? 1 + (combat_px.reload_t <= combat_reload_window()) : 0);
        key = ui_key_int(key, combat_ws.ammo_type == 0xFF ? -1 : combat_ammo(combat_ws.ammo_type));
        key = ui_key_int(key, pw);
        if (!plat_panel_begin(PANEL_COMBAT_AMMO, x, y, pw, 30, key)) { plat_panel_end(); return; }
        plat_panel_body(x, y, pw, foot_h(30, 4), 4);
    }
    panel(x, y, pw, 30, 1, p);
    if (icon) plat_image(x + 4, y + 7, icon, 1, 0, 0);
    if (combat_ws.ammo_type == 0xFF) {
        ui_text_outline(x + 32, y + 11, "MELEE", p->text, p->text_out);
        if (UI_PANELS) plat_panel_end();
        return;
    }
    if (combat_ws.mag_size) {
        int mag = combat_px.mag[slot];
        uint8_t col = mag * 4 < combat_ws.mag_size ? p->accent : p->text;
        if (combat_px.reload_t) {
            int quick = combat_px.reload_t <= combat_reload_window();
            ui_text_outline(x + 30, y + 4, quick ? "FIRE!" : "RELOAD",
                            quick ? PAL_UI_MINT : p->accent2, p->text_out);
        } else {
            num_big(x + 30, y + 3, mag, col, p->text_out);
        }
    } else {
        num_big(x + 30, y + 3, combat_ammo(combat_ws.ammo_type), p->text, p->text_out);
    }
    plat_text(x + 30, y + 20, label, p->dim);
    if (UI_PANELS) plat_panel_end();
}

static void health_panel(int x, int y, const HudPal *p)
{
    int hp = doomo_player.hp, low = hp > 0 && hp <= 30;
    int beat = low ? (combat_px.heartbeat % (hp <= 15 ? 18 : 26)) : 99;
    /* Small two-tick heartbeat, not a large flashing heart and number.
     * The health panel remains legible and can be retained more often. */
    int hs = 5 + (low && beat < 2 ? 1 : 0);
    int capture_w = 56;
    face_badge(x, y - FACE_RISE, p);
#if defined(DOOMO_PLATFORM_GBA)
    /* The painted pill is 52 px. Four extra watched columns put the
     * bottom-centre Breach clock inside its bounds every frame. */
    capture_w = 52;
#endif
    x += PILL_X - 50;                                    /* (what follows counts from 50 left of the pill) */
    if (UI_PANELS) {                                      /* SP8 (see face_badge) */
        uint32_t key = ui_key_int(panel_key, (combat_s.hell >= 128) | (low ? hs << 1 : 0));
        key = ui_key_int(key, DOOMO_MAX(hp, 0));
        key = ui_key_int(key, doomo_player.armor);
        if (!plat_panel_begin(PANEL_COMBAT_HEALTH, x + 50, y - 2, capture_w, 30, key)) { plat_panel_end(); return; }
        plat_panel_body(x + 50, y - 2, 52, foot_h(30, 4), 4);
    }
    panel(x + 50, y - 2, 52, 30, 1, p);
    /* C10: health is a heart in every mode (the hell HUD drew a skull, which read as "demons") */
    ui_heart(x + 59, y + 6, hs, low ? PAL_UI_RED : combat_s.hell >= 128 ? PAL_RAMP(RAMP_LAVA, 6) : PAL_PAINT(PAINT_CHERRY, 1));
    num_big(x + 67, y, DOOMO_MAX(hp, 0), low ? p->accent : p->text, p->text_out);
    icon_shield(x + 59, y + 19, doomo_player.armor ? PAL_UI_MINT : p->dim, p->outline);
    {
        char buf[8];
        doomo_snprintf(buf, sizeof(buf), "%d", doomo_player.armor);
        ui_text_outline(x + 67, y + 16, buf, doomo_player.armor ? p->text : p->dim, p->text_out);
    }
    if (UI_PANELS) plat_panel_end();
}

static void boss_bar(void)
{
    const DoomoActor *b;
    int sw = plat_screen_w(), w = sw - 60, x = 30, y = 14, max;
    const char *name;
    if (combat_s.boss < 0) return;
    b = &doomo_actors[combat_s.boss];
    if (!(b->flags & AF_BOSS) || b->state == AST_IDLE || b->state == AST_DORMANT) return;
    max = combat_s.boss_max > 0 ? combat_s.boss_max : 1;
    /* Gary is a Brute mechanically, but the bandstand story names him. */
    name = b->type == THING_BRUTE && doomo_map.def == doomo_maps[MAPID_BONEYARD_BUFFET]
         ? "Gravy Train Gary" : combat_demon_name(b->type);
    ui_text_outline(sw / 2 - ui_text_width(name) / 2, y - 10, name, PAL_RAMP(RAMP_BONE, 7), PAL_RAMP(RAMP_BLOOD, 0));
    ui_bar(x, y, w, 7, DOOMO_MAX(b->hp, 0), max, b->type == THING_LORD_VAPULA ? PAL_UI_PURPLE : PAL_UI_RED);
    if (b->type == THING_LORD_VAPULA) {
        plat_rect(x + w / 3, y, 1, 7, PAL_RAMP(RAMP_BONE, 7));
        plat_rect(x + w * 2 / 3, y, 1, 7, PAL_RAMP(RAMP_BONE, 7));
    }
}

static int boss_visible(void)
{
    const DoomoActor *b;
    if (combat_s.boss < 0) return 0;
    b = &doomo_actors[combat_s.boss];
    return (b->flags & AF_BOSS) && b->state != AST_IDLE && b->state != AST_DORMANT;
}

static void top_left(const HudPal *p)
{
    int x = 4, y = 4;
    if (doomo_player.keys & 1) { icon_key(x, y, PAL_UI_RED); x += 11; }
    if (doomo_player.keys & 2) { icon_key(x, y, PAL_PAINT(PAINT_COBALT, 1)); x += 11; }
    if (combat_st.ticks < 150 && !boss_visible()) {
        const char *o = story_objective();
        const char *title = map_title(combat_s.map_id);
        int ox = x + 2;
        if (!o || !o[0]) o = combat_s.goal == CGOAL_EXIT ? "Find the exit!" :
                             combat_s.goal == CGOAL_KILL_ALL ? "Defeat every demon!" : "Survive!";
        if (combat_st.ticks < 130 || (combat_st.ticks & 2)) {
            ui_text_outline(ox, y, title, p->text, p->text_out);
            ui_text_outline(ox, y + 9, o, combat_s.hell >= 128 ? PAL_RAMP(RAMP_LAVA, 6) : PAL_UI_GOLD, p->text_out);
        }
    }
}

/* --- S3: the HUD caption slot (SPEC sec.12 C10): in the story's climb of
 * Cloud Nine Spire the captions stashed before the push (SPEC C5,
 * story_ch34.c C34A_SPIRE_CAPS) come up one per quarter of the demons
 * cleared, three seconds each: Vapula talks down the stairs. --- */
static void story_caption(const HudPal *p)
{
    static int8_t shown = -1;
    static uint8_t left;
    int q;
    const char *c;
    if (doomo_town.mode != TOWN_STORY || combat_s.map_id != MAPID_CLOUD_NINE_SPIRE ||
        combat_st.kills_total <= 0) { shown = -1; return; }
    q = DOOMO_MIN(3, combat_st.kills * 4 / combat_st.kills_total);
    if (q != shown) { shown = (int8_t)q; left = 90; }
    if (!left) return;
    left--;
    c = txt_stash_get(q);
    if (c && c[0])
        ui_text_outline(plat_screen_w() / 2 - ui_text_width(c) / 2, plat_screen_h() / 3, c,
                        PAL_RAMP(RAMP_VAPE, 6), p->text_out);
}
/* --- end S3 --- */

/* C10: the control card's legend names these (skull = demons beaten / all, star = score); spelled out
 * here they cost the GBA's combat frame ~1-2 ms of outlined text */
static int count_line(char *buf, int cap)
{
    if (combat_s.goal == CGOAL_ENDLESS) doomo_snprintf(buf, cap, STR_ICON_STAR "%d", (int)combat_st.score);
    else doomo_snprintf(buf, cap, STR_ICON_SKULL "%d/%d", combat_st.kills, combat_st.kills_total);
    return ui_text_width(buf);
}

static void top_right(const HudPal *p)
{
    char buf[24];
    int sw = plat_screen_w(), y = 4, w;
#if defined(DOOMO_PLATFORM_GBA)
    /* kept until a number changes (0.13 ms of every picture) */
    static char line[24];
    static uint32_t made;
    static uint8_t width;
    uint32_t key = ui_key_int(ui_key_int(ui_key_int(panel_key, combat_s.goal), combat_st.kills),
                              combat_s.goal == CGOAL_ENDLESS ? (int32_t)combat_st.score : combat_st.kills_total);
    if (key != made || !width) {
        width = (uint8_t)DOOMO_MIN(count_line(line, sizeof(line)), 255);
        made = key;
    }
    ui_text_outline(sw - width - 4, y, line, p->text, p->text_out);
#else
    w = count_line(buf, sizeof(buf));
    ui_text_outline(sw - w - 4, y, buf, p->text, p->text_out);
#endif
    y += 10;
    if (pet_combat_buff() > 0) {
        doomo_snprintf(buf, sizeof(buf), "+%d%%", DOOMO_MIN(pet_combat_buff(), 50));
        w = ui_text_width(buf);
        icon_paw(sw - w - 14, y + 4, PAL_UI_LCD, PAL_RAMP(RAMP_GRASS, 1));
        ui_text_outline(sw - w - 4, y, buf, PAL_UI_LCD, PAL_RAMP(RAMP_GRASS, 0));
        y += 11;
    }
    if (combat_px.combo >= 3 && combat_px.combo_t > 0) {
        int s = ui_pop_scale(90 - combat_px.combo_t);
        doomo_snprintf(buf, sizeof(buf), "x%d COMBO!", combat_px.combo);
        w = ui_text_width(buf);
        ui_text_outline(sw - w - 4 - (s > 256 ? 2 : 0), y + ui_wave(hud_t, 10, 1), buf,
                        combat_s.hell >= 128 ? PAL_RAMP(RAMP_LAVA, 7) : PAL_PAINT(PAINT_BUBBLEGUM, 2), p->text_out);
    }
}

static void toast(const HudPal *p)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), w, x, y;
    if (!combat_px.msg_t || !combat_px.msg) return;
    w = ui_text_width(combat_px.msg) + 12;
    x = sw / 2 - w / 2;
    y = sh / 3 - 6;
    if (combat_px.msg_t > 70) y -= (combat_px.msg_t - 70) * 2;
    panel(x, y, w, 13, 0, p);
    ui_text(x + 6, y + 3, combat_px.msg, p->text);
}

/* ---- classic status bar ------------------------------------------------------------------ */
static void classic_bar(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), y = sh - 28, x;
    int tex = combat_s.hell >= 128 ? TEX_RUST_METAL : TEX_CANDY_STRIPE;
    const DoomoImage *t = texture_image(tex, 0);
    const DoomoImage *f = face_crop(8, 26);
    char buf[16];
    uint8_t tc = PAL_UI_RED, out = PAL_BLACK;
    if (t && t->pix) {
        bar_img.w = t->w;
        bar_img.h = 28;
        bar_img.pix = t->pix;
        bar_img.uid = doomo_hash32(t->uid ^ 0xBA770000u);
        for (x = 0; x < sw; x += 64) plat_image(x, y, &bar_img, 1, 0, 0);
    } else {
        plat_rect(0, y, sw, 28, PAL_GRAY_D);
    }
    plat_shade_rect(0, y, sw, 28, 9);
    plat_rect(0, y, sw, 1, PAL_GRAY_L);
    /* ammo | health | arms | face | armor | keys */
    if (combat_ws.ammo_type != 0xFF) {
        doomo_snprintf(buf, sizeof(buf), "%d", combat_ws.mag_size ? combat_px.mag[doomo_player.weapon_slot]
                                                                 : combat_ammo(combat_ws.ammo_type));
        ui_text_big(6, y + 4, buf, 2, tc, out);
    }
    plat_text(6, y + 19, lang_tr("AMMO"), PAL_GRAY_L);
    doomo_snprintf(buf, sizeof(buf), "%d%%", DOOMO_MAX(doomo_player.hp, 0));
    ui_text_big(sw / 2 - 86 + (sw > 240 ? 0 : 6), y + 4, buf, 2, tc, out);
    {
        const DoomoImage *icon = weld_icon_image(combat_weapon());
        if (icon) plat_image(sw / 2 - 40, y + 6, icon, 1, 0, 0);
    }
    if (f) plat_image(sw / 2 - 12, y + 1, f, 1, 0, 0);
    doomo_snprintf(buf, sizeof(buf), "%d%%", doomo_player.armor);
    ui_text_big(sw / 2 + 42, y + 4, buf, 2, tc, out);
    if (doomo_player.keys & 1) icon_key(sw - 24, y + 6, PAL_UI_RED);
    if (doomo_player.keys & 2) icon_key(sw - 13, y + 6, PAL_PAINT(PAINT_COBALT, 1));
}

/* Options > Performance > Show FPS: frames actually drawn per second of
 * game ticks (DOOMO_TICK_HZ), top-centre. */
static void fps_counter(int sw)
{
    static uint32_t last_tick;
    static uint16_t frames, shown;
    uint32_t now = combat_stats()->ticks;
    char buf[12];
    if (!plat_draw_skipped()) frames++;
    if (now < last_tick || now - last_tick >= DOOMO_TICK_HZ) {
        shown = now >= last_tick && now - last_tick < DOOMO_TICK_HZ * 2
              ? (uint16_t)(frames * DOOMO_TICK_HZ / (now - last_tick)) : 0;
        frames = 0;
        last_tick = now;
    }
    doomo_snprintf(buf, sizeof(buf), "%u FPS", (unsigned)shown);
    ui_text_outline(sw / 2 - ui_text_width(buf) / 2, 2, buf, PAL_UI_MINT, PAL_BLACK);
}

/* C10: the HUD's icons named, for the control card: the heart, the shield, the skull of the demon counter
 * (top right, beaten / all) or the arena's star (score) */
void combat_hud_legend(int x, int y, int w, uint8_t col)
{
    int cx = x;
    (void)w;
    ui_heart(cx + 3, y + 3, 3, PAL_PAINT(PAINT_CHERRY, 1));
    ui_text(cx + 9, y, "Health", col);
    cx += 9 + ui_text_width("Health") + 10;
    icon_shield(cx + 4, y + 3, PAL_UI_MINT, PAL_BLACK);
    ui_text(cx + 11, y, "Armour", col);
    cx += 11 + ui_text_width("Armour") + 9;
    if (combat_s.goal != CGOAL_ENDLESS) ui_text(cx, y, STR_ICON_SKULL " Demons down", col);
    else ui_text(cx, y, STR_ICON_STAR " Score", col);
}

#if defined(DOOMO_PLATFORM_GBA)
/* The rows of each four-pixel column that the three panels of the first layout hide whatever they show: down to the
 * screen's edge from where the round corner leaves the column whole. The view leaves them out (about an eighth of the
 * screen, and the nearest floor, the most work). Keep in step with face_badge(), health_panel() and ammo_panel();
 * `make -C gba test-hud-cover` checks that nothing left out ever shows. */
enum { COVER_COLS = 60, COVER_NONE = 255 };
uint8_t combat_cover_rows[COVER_COLS][2];        /* (the emulator harness reads it) */
uint8_t combat_cover_band[16][3];                /* {first row, from, to}: the columns left open around the middle of the
                                                 * screen, where the gun and the paws show (video.c); then row 255 */
static uint8_t cover_ammo;                       /* the ammo panel's width they were worked out for, 0: not yet */

static void cover_panel(int x, int y, int w, int h, int r)
{
    int c;
    for (c = (x + 3) / 4; c * 4 + 4 <= x + w && c < COVER_COLS; c++) {
        /* the first row whose rounded end leaves the column whole (its nearer side to an end of the row) */
        int near = DOOMO_MIN(c * 4 - x, x + w - (c * 4 + 4)), in = 0;
        while (in < r && ui_round_rect_inset(w, foot_h(h, r), r, in) > near) in++;
        combat_cover_rows[c][0] = (uint8_t)(y + in);
        combat_cover_rows[c][1] = (uint8_t)(y + h);
    }
}

void combat_hud_cover(DoomoView3D *v)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), pw, y, n;
    char buf[24];
    if (opt_get(OPT_HUD_LAYOUT) != 0 || plat_draw_skipped()) return;
    panel_key = ui_panel_key();
    ammo_line(buf, sizeof(buf), &pw);
    if (cover_ammo != pw) {
        memset(combat_cover_rows, COVER_NONE, sizeof(combat_cover_rows));
        cover_panel(HUD_SIDE, sh - HUD_BASE - FACE_RISE, 52, 40, 8);
        cover_panel(HUD_SIDE + PILL_X, sh - HUD_BASE - 2, 52, 30, 4);
        cover_panel(sw - HUD_SIDE - pw, sh - HUD_BASE - AMMO_RISE, pw, 30, 4);
        cover_ammo = (uint8_t)pw;
        for (y = n = 0; y < sh; y++) {
            int c, from = 0, to = sw;
            for (c = 0; c < COVER_COLS; c++) {
                if (combat_cover_rows[c][0] > y) continue;
                if (c < COVER_COLS / 2) from = c * 4 + 4;
                else if (to == sw) to = c * 4;
            }
            if (n && combat_cover_band[n - 1][1] == from && combat_cover_band[n - 1][2] == to) continue;
            if (n == 15) break;                                                   /* (five or six) */
            combat_cover_band[n][0] = (uint8_t)y;
            combat_cover_band[n][1] = (uint8_t)from;
            combat_cover_band[n++][2] = (uint8_t)to;
        }
        combat_cover_band[n][0] = 255;
    }
    v->cover = (const uint8_t (*)[2])combat_cover_rows;
}
#endif

/* ---- main entry ----------------------------------------------------------------------- */
void combat_draw_hud(void)
{
    HudPal p;
    int sw = plat_screen_w(), sh = plat_screen_h();
    int layout = opt_get(OPT_HUD_LAYOUT);
    hud_t++;
    if (obj_t > 0) obj_t--;
    hud_pal(&p);
    if (plat_draw_skipped()) {
        /* (SP8) a catch-up tick (the GBA's skipped ticks) draws nothing: only what counts ticks
         * runs (the story caption's countdown, the FPS counter); every frame that is drawn is
         * exactly what it was */
        story_caption(&p);
        if (opt_get(OPT_SHOW_FPS)) fps_counter(sw);
        return;
    }
    if (UI_PANELS) panel_key = ui_panel_key();
    if (doomo_player.camera == CAM_FIRST_PERSON) weapon_view();
    scope_overlay();
    damage_numbers();
    lock_reticle();
    if (doomo_player.hp > 0) crosshair(sw / 2, sh / 2);
    if (layout < 3 && doomo_player.hp > 0 && (combat_px.reload_t || combat_px.roll_cool))
        action_meters(sw / 2, sh / 2);
    damage_direction();
    boss_bar();
    if (layout == 1) {
        classic_bar();
        top_left(&p);
    } else if (layout == 2) {
        char buf[24];
        doomo_snprintf(buf, sizeof(buf), STR_ICON_HEART "%d " STR_ICON_CROSS "%d", DOOMO_MAX(doomo_player.hp, 0),
                       doomo_player.armor);
        ui_text_outline(4, sh - 12, buf, p.text, p.text_out);
        if (combat_ws.ammo_type != 0xFF) {
            doomo_snprintf(buf, sizeof(buf), STR_ICON_GUN "%d", combat_ws.mag_size ? combat_px.mag[doomo_player.weapon_slot]
                                                                                 : combat_ammo(combat_ws.ammo_type));
            ui_text_outline(sw - ui_text_width(buf) - 4, sh - 12, buf, p.text, p.text_out);
        }
    } else if (layout == 0) {
        health_panel(HUD_SIDE, sh - HUD_BASE, &p);
        ammo_panel(sw - HUD_SIDE, sh - HUD_BASE - AMMO_RISE, &p);
        top_left(&p);
        top_right(&p);
    }
    story_caption(&p);                           /* S3 */
    toast(&p);
    if (opt_get(OPT_SHOW_FPS)) fps_counter(sw);
}

/* called by combat_build_view() so the HUD projects with the same camera */
void combat_hud_set_view(const DoomoView3D *v) { hud_view = *v; }
