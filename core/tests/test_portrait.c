/* test_portrait.c - procedural resident renderer (owner: portrait).
 *
 * - every option of every catalog list visibly changes the render (the
 *   hash of bust + figure + chibi differs from every other option's);
 * - sliders, expressions and statuses change the image;
 * - rendering never writes outside the buffer (canary bytes), even for
 *   garbage looks, and is deterministic;
 * - the cached accessors keep uids stable until the pixels change, and
 *   the sliced (GBA-style, one layer group per tick) phase re-renders
 *   only ever show complete, correct frames even when other renders
 *   share the canvas between slices;
 * - a bust stays cheap (pixel-visit budget).
 */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/portrait.h"
#include "doomo/weld.h"
#include "doomo/look_pool.h"
#include "doomo/look_fields.h"

#define CANARY 0xA5
#define PAD    64

static uint32_t fnv(const uint8_t *p, int n, uint32_t h)
{
    int i;
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}

static DoomoLook base_look(void)
{
    DoomoResident r;
    resident_default(&r);
    return (*RES_LOOK_VIEW(&r));
}

#ifdef DOOMO_TEST_PREVIEW
TEST(workshop_preview_resumes_without_mixing_layers)
{
    static uint8_t whole[FIGURE_W * FIGURE_H], slices[sizeof whole], other[sizeof whole];
    DoomoLook l = base_look();
    DoomoDeep d = doomo_deep_zero;
    d.v[DF_OUTER] = 1;
    for (int species = 0; species < SPECIES_COUNT; ++species) {
        l.species = (uint8_t)species;
        for (int view = 0; view < 6; ++view) {
            int kind = view < 2 ? view : PREVIEW_BODY, dir = view & 3, frame = species & 3;
            int n = FIGURE_W * FIGURE_H;
            if (kind == PREVIEW_FIGURE)
                figure_render_deep(&l, &d, RES_ALIVE, EXPR_HAPPY, 93, whole);
            else if (kind == PREVIEW_FACE) {
                n = PORTRAIT_W * PORTRAIT_H;
                portrait_render_deep(&l, &d, RES_ALIVE, EXPR_HAPPY, 93, whole);
            } else {
                n = BODYSPR_W * BODYSPR_H;
                bodyspr_render_deep(&l, &d, RES_ALIVE, dir, frame, whole);
            }
            memset(slices, CANARY, sizeof slices);
            portrait_preview_begin(&l, &d, kind, EXPR_HAPPY, 93, dir, frame, slices);
            for (int i = 0; i < 21; ++i) CHECK(!portrait_preview_step());
            /* Another caller takes the canvas during the contour passes. */
            portrait_render(&l, RES_ALIVE, EXPR_NEUTRAL, 0, other);
            int steps = 0;
            while (steps < 40 && !portrait_preview_step()) ++steps;
            CHECK(steps < 40);
            CHECK(!memcmp(whole, slices, n));
            if (n < (int)sizeof slices) CHECK_EQ(slices[n], CANARY);
        }
    }
}
#endif

/* hash of everything a player can see of a look */
static uint32_t look_render_hash(const DoomoLook *l, int status, int expr)
{
    static uint8_t por[PORTRAIT_W * PORTRAIT_H], fig[FIGURE_W * FIGURE_H];
    static uint8_t spr[BODYSPR_W * BODYSPR_H];
    uint32_t h = 2166136261u;
    portrait_render(l, status, expr, 0, por);
    h = fnv(por, (int)sizeof(por), h);
    figure_render(l, status, expr, 0, fig);
    h = fnv(fig, (int)sizeof(fig), h);
    bodyspr_render(l, status, 0, 0, spr);
    h = fnv(spr, (int)sizeof(spr), h);
    return h;
}

typedef struct OptList { const char *name; size_t off; int count; } OptList;
#define OL(n, f, c) { n, offsetof(DoomoLook, f), c }
static const OptList lists[] = {
    OL("species", species, SPECIES_COUNT), OL("body", body, BODY_COUNT),
    OL("head", head_shape, HEAD_COUNT), OL("eyes", eye_style, EYE_COUNT),
    OL("brows", brow_style, BROW_COUNT), OL("nose", nose_style, NOSE_COUNT),
    OL("mouth", mouth_style, MOUTH_COUNT), OL("ears", ears, EARS_COUNT),
    OL("hair", hair_style, HAIR_COUNT), OL("fhair", facial_hair, FHAIR_COUNT),
    OL("horns", horns, HORNS_COUNT), OL("tail", tail, TAIL_COUNT),
    OL("wings", wings, WINGS_COUNT), OL("halo", halo, HALO_COUNT),
    OL("marking", marking, MARK_COUNT), OL("top", top, TOP_COUNT),
    OL("bottom", bottom, BOTTOM_COUNT), OL("shoes", shoes, SHOES_COUNT),
    OL("hat", hat, HAT_COUNT), OL("accessory", accessory, ACC_COUNT),
    OL("aura", aura, AURA_COUNT), OL("pattern", pattern, PATTERN_COUNT),
};

#define MAXOPT 160      /* CR2: lists grow to their gene width (64) and past it on page 2 */

static int check_list_distinct(const OptList *o, const DoomoLook *base)
{
    uint32_t h[MAXOPT];
    int v, k, bad = 0;
    for (v = 0; v < o->count && v < MAXOPT; v++) {
        DoomoLook l = *base;
        *((uint8_t *)&l + o->off) = (uint8_t)v;
        h[v] = look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL);
        for (k = 0; k < v; k++)
            if (h[k] == h[v]) {
                fprintf(stderr, "    %s: option %d renders the same as option %d\n", o->name, v, k);
                bad++;
            }
    }
    return bad;
}

TEST(portrait_every_catalog_option_is_visible)
{
    int li, bad = 0;
    DoomoLook base = base_look();
    for (li = 0; li < (int)(sizeof(lists) / sizeof(lists[0])); li++)
        bad += check_list_distinct(&lists[li], &base);
    CHECK_EQ(bad, 0);
}

TEST(portrait_options_visible_on_other_citizens)
{
    /* a bald human in a plain tee, and a hellborn: options still differ
     * from option 0 (pairwise distinctness is checked on the default) */
    static const uint32_t seeds[2] = { 4242u, 777u };
    int li, i, v, bad = 0;
    for (i = 0; i < 2; i++) {
        DoomoResident r;
        if (i) {
            /* a hellborn imp; nothing covering the mouth, legs to dress */
            resident_generate_hellborn(&r, seeds[i]);
            RES_SET_SPECIES(&r, SPECIES_IMP);
            RES_SET_LOOK(&r, GF_ACCESSORY, ACC_NONE);
            RES_SET_LOOK(&r, GF_TOP, TOP_TSHIRT);
            RES_SET_LOOK(&r, GF_EYE_COUNT, 2);
            RES_SET_LOOK(&r, GF_FACIAL_HAIR, FHAIR_NONE);
            RES_SET_LOOK(&r, GF_HAIR_STYLE, HAIR_SHORT);
            RES_SET_LOOK(&r, GF_EARS, EARS_POINTY);
        } else {
            resident_default(&r);
            RES_SET_SPECIES(&r, SPECIES_HUMAN);
            RES_SET_LOOK(&r, GF_SKIN, SKIN_TAN);
            RES_SET_LOOK(&r, GF_HAIR_STYLE, HAIR_BALD);
            RES_SET_LOOK(&r, GF_EARS, EARS_NORMAL);
            RES_SET_LOOK(&r, GF_TAIL, TAIL_NONE);
            RES_SET_LOOK(&r, GF_MARKING, MARK_NONE);
            RES_SET_LOOK(&r, GF_TOP, TOP_TSHIRT);
            (void)seeds;
        }
        for (li = 0; li < (int)(sizeof(lists) / sizeof(lists[0])); li++) {
            const OptList *o = &lists[li];
            DoomoLook l0 = (*RES_LOOK_VIEW(&r));
            uint32_t h0;
            *((uint8_t *)&l0 + o->off) = 0;
            h0 = look_render_hash(&l0, RES_ALIVE, EXPR_NEUTRAL);
            for (v = 1; v < o->count; v++) {
                DoomoLook l = (*RES_LOOK_VIEW(&r));
                *((uint8_t *)&l + o->off) = (uint8_t)v;
                if (look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL) == h0) {
                    fprintf(stderr, "    citizen %d %s: option %d invisible\n", i, o->name, v);
                    bad++;
                }
            }
        }
    }
    CHECK_EQ(bad, 0);
}

TEST(portrait_cheek_flags_are_visible)
{
    DoomoLook base = base_look();
    uint32_t h[9];
    int b, k, bad = 0;
    for (b = 0; b <= 8; b++) {
        DoomoLook l = base;
        l.cheeks = (uint8_t)(b ? 1 << (b - 1) : 0);
        h[b] = look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL);
        for (k = 0; k < b; k++) if (h[k] == h[b]) { fprintf(stderr, "    cheek %d == %d\n", b, k); bad++; }
    }
    CHECK_EQ(bad, 0);
}

typedef struct Slider { const char *name; size_t off; int lo, hi; } Slider;
#define SL(n, f, lo, hi) { n, offsetof(DoomoLook, f), lo, hi }

TEST(portrait_every_slider_step_is_visible)
{
    static const Slider sl[] = {
        SL("height", height, 0, 15), SL("build", build, 0, 15),
        SL("head_size", head_size, 0, 15), SL("eye_size", eye_size, 0, 15),
        SL("eye_spacing", eye_spacing, 0, 15), SL("eye_height", eye_height, 0, 15),
        SL("eye_tilt", eye_tilt, 0, 15), SL("eye_count", eye_count, 1, 3),
        SL("brow_height", brow_height, 0, 15), SL("nose_size", nose_size, 0, 15),
        SL("mouth_size", mouth_size, 0, 15), SL("fangs", fangs, 0, 3),
        SL("horn_size", horn_size, 0, 15),
    };
    int i, v, bad = 0;
    for (i = 0; i < (int)(sizeof(sl) / sizeof(sl[0])); i++) {
        uint32_t prev = 0;
        for (v = sl[i].lo; v <= sl[i].hi; v++) {
            DoomoLook l = base_look();
            uint32_t h;
            if (sl[i].off == offsetof(DoomoLook, horn_size)) l.horns = HORNS_DEVIL_TALL;
            if (sl[i].off == offsetof(DoomoLook, brow_height)) l.brow_style = BROW_THICK;
            if (sl[i].off == offsetof(DoomoLook, fangs)) l.mouth_style = MOUTH_SMILE;
            *((uint8_t *)&l + sl[i].off) = (uint8_t)v;
            h = look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL);
            if (v > sl[i].lo && h == prev) {
                fprintf(stderr, "    slider %s: %d looks like %d\n", sl[i].name, v, v - 1);
                bad++;
            }
            prev = h;
        }
    }
    CHECK_EQ(bad, 0);
}

TEST(portrait_colours_and_highlight_are_visible)
{
    DoomoLook base = base_look();
    uint32_t h0 = look_render_hash(&base, RES_ALIVE, EXPR_NEUTRAL);
    DoomoLook l;
    int p, bad = 0;
    for (p = 0; p < PAL_PAINT_COUNT; p++) {
        l = base; l.hair_highlight = (uint8_t)p;
        if (p != l.hair_color && look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL) == h0) bad++;
        l = base; l.eye_color = (uint8_t)p;
        if (p != base.eye_color && look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL) == h0) bad++;
        l = base; l.top_color = (uint8_t)p;
        if (p != base.top_color && look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL) == h0) bad++;
    }
    for (p = 0; p < 8 + PAL_PAINT_COUNT; p++) {
        l = base; l.skin = (uint8_t)p;
        if (p != base.skin && look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL) == h0) bad++;
    }
    CHECK_EQ(bad, 0);
}

TEST(portrait_expressions_and_statuses_differ)
{
    static const int st[5] = { RES_ALIVE, RES_POSSESSED, RES_SOUL_LOST, RES_DEAD, RES_GHOST };
    DoomoLook l = base_look();
    uint32_t h[EXPR_COUNT];
    int e, k, bad = 0;
    for (e = 0; e < EXPR_COUNT; e++) {
        static uint8_t por[PORTRAIT_W * PORTRAIT_H];
        portrait_render(&l, RES_ALIVE, e, 0, por);
        h[e] = fnv(por, (int)sizeof(por), 2166136261u);
        for (k = 0; k < e; k++) if (h[k] == h[e]) { fprintf(stderr, "    expr %d == %d\n", e, k); bad++; }
    }
    for (e = 0; e < 5; e++) {
        h[e] = look_render_hash(&l, st[e], EXPR_NEUTRAL);
        for (k = 0; k < e; k++) if (h[k] == h[e]) { fprintf(stderr, "    status %d == %d\n", e, k); bad++; }
    }
    CHECK_EQ(bad, 0);
}

TEST(portrait_animates)
{
    /* blinking, breathing and tails change the picture over time */
    DoomoLook l = base_look();
    static uint8_t a[PORTRAIT_W * PORTRAIT_H], b[PORTRAIT_W * PORTRAIT_H];
    int t, changes = 0;
    portrait_render(&l, RES_ALIVE, EXPR_NEUTRAL, 0, a);
    for (t = 1; t < 200; t++) {
        portrait_render(&l, RES_ALIVE, EXPR_NEUTRAL, t, b);
        if (memcmp(a, b, sizeof(a)) != 0) { changes++; memcpy(a, b, sizeof(a)); }
    }
    CHECK(changes >= 4);
}

/* render into a padded buffer and verify the canaries */
static int canary_ok(const uint8_t *buf, int n)
{
    int i;
    for (i = 0; i < PAD; i++)
        if (buf[i] != CANARY || buf[PAD + n + i] != CANARY) return 0;
    return 1;
}

TEST(portrait_never_writes_out_of_bounds)
{
    static uint8_t buf[PAD + FIGURE_W * FIGURE_H + PAD];
    DoomoRng rng;
    int i, k, bad = 0;
    rng_seed(&rng, 31337);
    for (i = 0; i < 160; i++) {
        DoomoResident r;
        int status = (int)rng_range(&rng, 6), expr = (int)rng_range(&rng, EXPR_COUNT);
        if (i < 60) resident_generate(&r, (uint32_t)i * 977u);
        else if (i < 120) resident_generate_hellborn(&r, (uint32_t)i * 977u);
        else {
            /* garbage bytes: the renderer must clamp, never crash */
            DoomoLook junk;
            uint8_t *p = (uint8_t *)&junk;
            for (k = 0; k < (int)sizeof junk; k++) p[k] = (uint8_t)rng_next(&rng);
            res_set_look(&r, &junk);
        }
        memset(buf, CANARY, sizeof(buf));
        portrait_render(RES_LOOK_VIEW(&r), status, expr, i * 7, buf + PAD);
        if (!canary_ok(buf, PORTRAIT_W * PORTRAIT_H)) bad++;
        memset(buf, CANARY, sizeof(buf));
        figure_render(RES_LOOK_VIEW(&r), status, expr, i * 7, buf + PAD);
        if (!canary_ok(buf, FIGURE_W * FIGURE_H)) bad++;
        for (k = 0; k < 16; k++) {
            memset(buf, CANARY, sizeof(buf));
            bodyspr_render(RES_LOOK_VIEW(&r), status, k >> 2, k & 3, buf + PAD);
            if (!canary_ok(buf, BODYSPR_W * BODYSPR_H)) bad++;
        }
        for (k = 0; k < 35; k++) {
            memset(buf, CANARY, sizeof(buf));
            fighter_render(RES_LOOK_VIEW(&r), status, k % 5, k / 5, (i + k) % WFRAME_COUNT, buf + PAD);
            if (!canary_ok(buf, FIGHTER_W * FIGHTER_H)) bad++;
        }
    }
    CHECK_EQ(bad, 0);
}

TEST(portrait_is_deterministic_and_nonempty)
{
    static uint8_t a[FIGURE_W * FIGURE_H], b[FIGURE_W * FIGURE_H];
    int i, k, n;
    for (i = 0; i < 20; i++) {
        DoomoResident r;
        resident_generate(&r, 100u + (uint32_t)i);
        portrait_render(RES_LOOK_VIEW(&r), RES_ALIVE, EXPR_NEUTRAL, 5, a);
        portrait_render(RES_LOOK_VIEW(&r), RES_ALIVE, EXPR_NEUTRAL, 5, b);
        CHECK(memcmp(a, b, PORTRAIT_W * PORTRAIT_H) == 0);
        for (k = 0, n = 0; k < PORTRAIT_W * PORTRAIT_H; k++) n += a[k] != 0;
        CHECK_MSG(n > PORTRAIT_W * PORTRAIT_H / 3, "portrait %d is mostly empty (%d px)", i, n);
        bodyspr_render(RES_LOOK_VIEW(&r), RES_ALIVE, 0, 0, a);
        for (k = 0, n = 0; k < BODYSPR_W * BODYSPR_H; k++) n += a[k] != 0;
        CHECK_MSG(n > 80, "chibi %d is mostly empty (%d px)", i, n);
    }
}

TEST(portrait_walk_cycle_and_fighter_views_differ)
{
    static uint8_t a[FIGHTER_W * FIGHTER_H];
    uint32_t h[35];
    DoomoLook l = base_look();
    int d, f, k, bad = 0;
    for (d = 0; d < 4; d++)
        for (f = 0; f < 4; f++) {
            bodyspr_render(&l, RES_ALIVE, d, f, a);
            h[d * 4 + f] = fnv(a, BODYSPR_W * BODYSPR_H, 2166136261u);
        }
    /* the four directions differ, and each walk cycle has motion: frames
     * 1 and 3 are opposite steps, 0 and 2 the in-between stance */
    for (d = 0; d < 4; d++) {
        for (k = 0; k < d; k++) if (h[d * 4] == h[k * 4]) { fprintf(stderr, "    dir %d == dir %d\n", d, k); bad++; }
        if (h[d * 4] == h[d * 4 + 1] || h[d * 4] == h[d * 4 + 3] || h[d * 4 + 1] == h[d * 4 + 3]) {
            fprintf(stderr, "    dir %d walk frames repeat\n", d);
            bad++;
        }
    }
    for (d = 0; d < 5; d++)
        for (f = 0; f < 7; f++) {
            fighter_render(&l, RES_ALIVE, d, f, WFRAME_ASSAULT_RIFLE, a);
            h[d * 7 + f] = fnv(a, FIGHTER_W * FIGHTER_H, 2166136261u);
            for (k = 0; k < d * 7 + f; k++)
                if (h[k] == h[d * 7 + f]) { fprintf(stderr, "    fighter %d/%d == %d/%d\n", d, f, k / 7, k % 7); bad++; }
        }
    CHECK_EQ(bad, 0);
}

TEST(portrait_fighter_weapons_differ)
{
    static uint8_t a[FIGHTER_W * FIGHTER_H];
    uint32_t h[WFRAME_COUNT];
    DoomoLook l = base_look();
    int w, k, bad = 0;
    for (w = 0; w < WFRAME_COUNT; w++) {
        fighter_render(&l, RES_ALIVE, 2, 0, w, a);
        h[w] = fnv(a, FIGHTER_W * FIGHTER_H, 2166136261u);
        for (k = 0; k < w; k++) if (h[k] == h[w]) { fprintf(stderr, "    weapon %d == %d\n", w, k); bad++; }
    }
    CHECK_EQ(bad, 0);
}

TEST(portrait_cache_keeps_uids_until_pixels_change)
{
    const DoomoImage *a, *b, *c;
    uint32_t uid;
    DoomoResident *r;
    int id;
    portrait_cache_reset();
    id = town_alloc(DISTRICT_HILLVILE);
    CHECK(id >= 0);
    r = town_res(id);
    resident_generate(r, 99);
    r->status = RES_ALIVE;
    a = portrait_image(id, EXPR_NEUTRAL);
    CHECK(a && a->w == PORTRAIT_W && a->h == PORTRAIT_H && a->pix);
    uid = a->uid;
    b = portrait_image(id, EXPR_NEUTRAL);
    CHECK(b == a && b->uid == uid);
    /* another expression is another image */
    c = portrait_image(id, EXPR_HAPPY);
    CHECK(c->uid != uid);
    /* the first one is still cached */
    b = portrait_image(id, EXPR_NEUTRAL);
    CHECK(b->uid == uid);
    /* editing the look changes the pixels, so the uid changes */
    RES_SET_LOOK(r, GF_HAIR_COLOR, (uint8_t)((RES_LOOK(r, GF_HAIR_COLOR) + 5) % PAL_PAINT_COUNT));
    b = portrait_image(id, EXPR_NEUTRAL);
    CHECK(b->uid != uid);
    uid = b->uid;
    portrait_invalidate(id);
    b = portrait_image(id, EXPR_NEUTRAL);
    CHECK(b->uid != uid);
    /* the other accessors */
    a = bodyspr_image(id, 1, 2);
    CHECK(a && a->w == BODYSPR_W && a->h == BODYSPR_H);
    uid = a->uid;
    CHECK(bodyspr_image(id, 1, 2)->uid == uid);
    CHECK(bodyspr_image(id, 1, 3)->uid != uid);
    a = fighter_image(id, 0, 4, WFRAME_SNIPER);
    CHECK(a && a->w == FIGHTER_W && a->h == FIGHTER_H);
    CHECK(fighter_image(id, 0, 4, WFRAME_SNIPER)->uid == a->uid);
    a = figure_image(RES_LOOK_VIEW(r), RES_ALIVE, EXPR_NEUTRAL);
    CHECK(a && a->w == FIGURE_W && a->h == FIGURE_H);
    /* empty slots and silly ids give a placeholder, never NULL */
    CHECK(portrait_image(-7, EXPR_NEUTRAL) != NULL);
    CHECK(portrait_image(5000, 99) != NULL);
    CHECK(bodyspr_image(DOOMO_PLAYER_ID, 9, 9) != NULL);
    CHECK(fighter_image(DOOMO_PLAYER_ID, 9, 9, 999) != NULL);
}

TEST(portrait_cache_holds_several_portraits)
{
    const DoomoImage *img[6];
    uint32_t uid[6];
    int ids[6], i;
    portrait_cache_reset();
    for (i = 0; i < 6; i++) {
        DoomoResident *r;
        ids[i] = town_alloc(i & 1 ? DISTRICT_HELLVILE : DISTRICT_HILLVILE);
        CHECK(ids[i] >= 0);
        r = town_res(ids[i]);
        resident_generate(r, 500u + (uint32_t)i);
        r->status = RES_ALIVE;
    }
    for (i = 0; i < 6; i++) { img[i] = portrait_image(ids[i], EXPR_NEUTRAL); uid[i] = img[i]->uid; }
    for (i = 0; i < 6; i++) CHECK(portrait_image(ids[i], EXPR_NEUTRAL)->uid == uid[i]);
    for (i = 1; i < 6; i++) CHECK(uid[i] != uid[i - 1]);
}

/* Selected face completion must not depend on the GBA having idle
 * cycles. One already-started prefetch slice must be promoted in place
 * and finish without any more portrait_idle_run calls. */
TEST(portrait_focused_preview_finishes_without_idle_pumping)
{
    DoomoResident *r;
    int id = town_alloc(DISTRICT_HILLVILE), t, ready = -1;
    const DoomoImage *img;
    CHECK(id >= 0);
    r = town_res(id);
    resident_generate(r, 34913u);
    r->status = RES_ALIVE;
    portrait_cache_reset();
    portrait_cache_clock(0, 1);
    CHECK(!portrait_prefetch(id, EXPR_HAPPY));
    CHECK(portrait_idle_next() >= 0);
    portrait_idle_run();
    img = portrait_image_focused(id, EXPR_HAPPY);
    CHECK(img == NULL);
    for (t = 1; t <= 12; t++) {
        portrait_cache_clock((uint32_t)t, 1);
        img = portrait_image_focused(id, EXPR_HAPPY);
        if (img) { ready = t; break; }
    }
    CHECK_MSG(ready >= 0 && ready <= 12, "focused face not ready after 12 ticks: %d", ready);
    CHECK(img && img->w == PORTRAIT_W && img->h == PORTRAIT_H);
    portrait_cache_reset();
    town_free(id);
}

TEST(portrait_focused_latest_scroll_selection_wins)
{
    DoomoResident *a, *b;
    int a_id = town_alloc(DISTRICT_HILLVILE);
    int b_id = town_alloc(DISTRICT_HILLVILE), t, ready = 0;
    CHECK(a_id >= 0 && b_id >= 0);
    a = town_res(a_id);
    b = town_res(b_id);
    resident_generate(a, 27348u);
    resident_generate(b, 27349u);
    a->status = b->status = RES_ALIVE;
    portrait_cache_reset();
    portrait_cache_clock(0, 1);
    CHECK(portrait_image_focused(a_id, EXPR_NEUTRAL) == NULL);
    CHECK(portrait_image_focused(b_id, EXPR_NEUTRAL) == NULL);
    for (t = 1; t <= 12; t++) {
        portrait_cache_clock((uint32_t)t, 1);
        if (portrait_image_focused(b_id, EXPR_NEUTRAL)) { ready = 1; break; }
    }
    CHECK(ready);
    portrait_cache_reset();
    town_free(b_id);
    town_free(a_id);
}

TEST(portrait_render_cost_is_bounded)
{
    static uint8_t buf[FIGURE_W * FIGURE_H];
    uint32_t worst = 0;
    int i;
    for (i = 0; i < 64; i++) {
        DoomoResident r;
        if (i & 1) resident_generate_hellborn(&r, 9000u + (uint32_t)i);
        else resident_generate(&r, 9000u + (uint32_t)i);
        portrait_render(RES_LOOK_VIEW(&r), RES_ALIVE, EXPR_NEUTRAL, i, buf);
        if (portrait_last_ops() > worst) worst = portrait_last_ops();
        figure_render(RES_LOOK_VIEW(&r), RES_ALIVE, EXPR_NEUTRAL, i, buf);
        if (portrait_last_ops() > worst) worst = portrait_last_ops();
    }
    /* pixel visits per render (each a handful of integer ops) */
    CHECK_MSG(worst < 12000, "worst render visited %u pixels", (unsigned)worst);
}

/* Run a resident's animated portrait / figure over `n` ticks on the fake
 * clock with `steps` layer groups per tick; hash[t] / uid[t] = what was
 * shown. With `noise`, unrelated direct renders reuse the canvas between
 * the slices (the job must restart, never show a broken frame). */
static void run_anim(int id, int figure, int steps, int noise, int n, uint32_t *hash,
                     uint32_t *uid)
{
    static uint8_t junk[FIGURE_W * FIGURE_H];
    DoomoResident other;
    int t;
    resident_generate_hellborn(&other, 4242u);
    portrait_cache_reset();
    for (t = 0; t < n; t++) {
        const DoomoImage *img;
        portrait_cache_clock((uint32_t)t, steps);
        if (figure) img = figure_image(RES_LOOK_VIEW(town_res(id)), RES_ALIVE, EXPR_LOVE);
        else img = portrait_image(id, EXPR_LOVE);
        hash[t] = fnv(img->pix, img->w * img->h, 2166136261u);
        uid[t] = img->uid;
        if (noise && t % 3 == 1)
            portrait_render(RES_LOOK_VIEW(&other), RES_ALIVE, EXPR_SAD, t, junk);
        if (noise && t % 7 == 4) (void)bodyspr_image(id, t & 3, (t >> 2) & 3);
    }
    portrait_cache_reset();
}

TEST(portrait_sliced_rerenders_show_only_whole_frames)
{
    enum { N = 400 };
    static uint32_t ha[N], ua[N], hb[N], ub[N];
    DoomoResident *r;
    int id, fig;
    id = town_alloc(DISTRICT_HELLVILE);
    CHECK(id >= 0);
    r = town_res(id);
    resident_generate(r, 31337u);
    r->status = RES_ALIVE;
    RES_SET_LOOK(r, GF_AURA, AURA_HEARTS);           /* more animation phases */
    if (!RES_LOOK(r, GF_TAIL)) RES_SET_LOOK(r, GF_TAIL, 1);
    portrait_invalidate(id);
    for (fig = 0; fig < 2; fig++) {
        int t, k, same = 0, changes = 0, ok = 1, uid_ok = 1;
        run_anim(id, fig, 99, 0, N, ha, ua);       /* whole renders: the truth */
        run_anim(id, fig, 1, 1, N, hb, ub);        /* GBA-style slices + noise */
        for (t = 0; t < N; t++) {
            int found = 0;
            for (k = 0; k < N && !found; k++) found = hb[t] == ha[k];
            if (!found) ok = 0;
            if (hb[t] == ha[t]) same++;
            if (t && hb[t] != hb[t - 1]) changes++;
            if (t && hb[t] != hb[t - 1] && ub[t] == ub[t - 1]) uid_ok = 0;
        }
        CHECK_MSG(ok, "%s: a sliced frame matches no whole render", fig ? "figure" : "portrait");
        CHECK_MSG(uid_ok, "%s: pixels changed but the uid did not",
                  fig ? "figure" : "portrait");
        CHECK_MSG(changes >= 20, "%s: only %d frame changes in %d ticks",
                  fig ? "figure" : "portrait", changes, N);
        /* the look-ahead keeps it mostly on time despite the noise */
        CHECK_MSG(same * 10 >= N * 6, "%s: on time in only %d of %d ticks",
                  fig ? "figure" : "portrait", same, N);
    }
    town_free(id);
}

/* ---- show canon (C1): Mayor Giggs the turkey, Bonejangles the animatronic */
static int has_paint(const uint8_t *pix, int n, int paint)
{
    int i;
    for (i = 0; i < n; i++)
        if (pix[i] >= PAL_PAINT(paint, 0) && pix[i] <= PAL_PAINT(paint, 2)) return 1;
    return 0;
}

TEST(portrait_canon_turkey_mayor_and_animatronic_bonejangles)
{
    static uint8_t buf[PAD + FIGURE_W * FIGURE_H + PAD], a[FIGURE_W * FIGURE_H];
    const DoomoLook *mayor = RES_LOOK_VIEW(roster_premade(ROSTER_ID_MAYOR));
    const DoomoLook *bones = RES_LOOK_VIEW(roster_premade(5));
    const DoomoLook *looks[2];
    uint32_t h[35];
    int i, k, st, e, bad = 0;
    CHECK_EQ(mayor->species, SPECIES_TURKEY);
    CHECK_EQ(bones->species, SPECIES_ANIMATRONIC);
    CHECK_STR(roster_premade(5)->name, "Bonejangles");
    /* the locked show look: lavender top hat with a magenta band (no card),
     * wild white hair, peach head, red snood and wattle, teal tail coat,
     * magenta bow tie, tail fan */
    CHECK_EQ(mayor->hat, HAT_TOP_HAT);
    CHECK_EQ(mayor->hat_color, PAINT_LAVENDER);
    CHECK_EQ(mayor->pattern_color, PAINT_MAGENTA);
    CHECK_EQ(mayor->hair_style, HAIR_WILD);
    CHECK_EQ(mayor->hair_color, PAINT_WHITE);
    CHECK_EQ(mayor->skin, SKIN_PEACH);
    CHECK_EQ(mayor->marking_color, PAINT_CHERRY);
    CHECK_EQ(mayor->top, TOP_SUIT);
    CHECK_EQ(mayor->top_color, PAINT_TEAL);
    CHECK_EQ(mayor->accessory, ACC_BOWTIE);
    CHECK_EQ(mayor->accessory_color, PAINT_MAGENTA);
    CHECK_EQ(mayor->tail, TAIL_FEATHER_FAN);
    CHECK_EQ(mayor->wings, WINGS_NONE);
    CHECK_EQ(mayor->halo, HALO_NONE);
    /* ...and it is what the renderer shows: the bust has the hat, the coat,
     * the wattle and the beak; the figure the fan */
    portrait_render(mayor, RES_ALIVE, EXPR_NEUTRAL, 0, a);
    CHECK(has_paint(a, PORTRAIT_W * PORTRAIT_H, PAINT_LAVENDER));
    CHECK(has_paint(a, PORTRAIT_W * PORTRAIT_H, PAINT_MAGENTA));
    CHECK(has_paint(a, PORTRAIT_W * PORTRAIT_H, PAINT_TEAL));
    CHECK(has_paint(a, PORTRAIT_W * PORTRAIT_H, PAINT_CHERRY));
    CHECK(has_paint(a, PORTRAIT_W * PORTRAIT_H, PAINT_TANGERINE));
    figure_render(mayor, RES_ALIVE, EXPR_NEUTRAL, 0, a);
    CHECK(has_paint(a, FIGURE_W * FIGURE_H, PAINT_RUST));
    CHECK(has_paint(a, FIGURE_W * FIGURE_H, PAINT_BONE));
    /* Bonejangles: no top, so the xylophone ribcage shows */
    CHECK_EQ(bones->top, TOP_NONE);
    figure_render(bones, RES_ALIVE, EXPR_NEUTRAL, 0, a);
    CHECK(has_paint(a, FIGURE_W * FIGURE_H, PAINT_CHERRY));
    CHECK(has_paint(a, FIGURE_W * FIGURE_H, PAINT_LEMON));
    CHECK(has_paint(a, FIGURE_W * FIGURE_H, PAINT_SKY));
    looks[0] = mayor;
    looks[1] = bones;
    for (i = 0; i < 2; i++) {
        const DoomoLook *l = looks[i];
        /* every view, expression and status stays in its buffer, is
         * deterministic and stays inside the render budget */
        for (st = 0; st < 6; st++)
            for (e = 0; e < EXPR_COUNT; e++) {
                memset(buf, CANARY, sizeof(buf));
                portrait_render(l, st, e, e * 8, buf + PAD);
                if (!canary_ok(buf, PORTRAIT_W * PORTRAIT_H)) bad++;
                if (portrait_last_ops() >= 12000) bad++;
                portrait_render(l, st, e, e * 8, a);
                if (memcmp(a, buf + PAD, PORTRAIT_W * PORTRAIT_H)) bad++;
                memset(buf, CANARY, sizeof(buf));
                figure_render(l, st, e, e * 8, buf + PAD);
                if (!canary_ok(buf, FIGURE_W * FIGURE_H)) bad++;
                if (portrait_last_ops() >= 12000) bad++;
            }
        CHECK_MSG(bad == 0, "look %d: %d bad renders", i, bad);
        /* the walk cycle moves and the four directions differ */
        for (k = 0; k < 16; k++) {
            memset(buf, CANARY, sizeof(buf));
            bodyspr_render(l, RES_ALIVE, k >> 2, k & 3, buf + PAD);
            CHECK(canary_ok(buf, BODYSPR_W * BODYSPR_H));
            h[k] = fnv(buf + PAD, BODYSPR_W * BODYSPR_H, 2166136261u);
        }
        for (k = 0; k < 4; k++) {
            CHECK(h[k * 4] != h[k * 4 + 1] && h[k * 4 + 1] != h[k * 4 + 3]);
            if (k) CHECK(h[k * 4] != h[0]);
        }
        /* all 35 fighter view/anim combinations differ */
        for (k = 0; k < 35; k++) {
            int j;
            memset(buf, CANARY, sizeof(buf));
            fighter_render(l, RES_ALIVE, k % 5, k / 5, WFRAME_ASSAULT_RIFLE, buf + PAD);
            CHECK(canary_ok(buf, FIGHTER_W * FIGHTER_H));
            h[k] = fnv(buf + PAD, FIGHTER_W * FIGHTER_H, 2166136261u);
            for (j = 0; j < k; j++) CHECK_MSG(h[j] != h[k], "look %d fighter %d == %d", i, k, j);
        }
    }
    /* the two new species look like nothing else on the base citizen */
    {
        DoomoLook l = base_look();
        uint32_t ht, hn;
        l.species = SPECIES_TURKEY;
        ht = look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL);
        l.species = SPECIES_ANIMATRONIC;
        hn = look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL);
        CHECK(ht != hn);
        for (k = 0; k < SPECIES_TURKEY; k++) {
            l.species = (uint8_t)k;
            hn = look_render_hash(&l, RES_ALIVE, EXPR_NEUTRAL);
            CHECK_MSG(hn != ht, "species %d renders like a turkey", k);
        }
    }
}

/* The turkey's wattle wobbles on the fx clock, and its layer groups share
 * state (portrait_turkey.c): GBA-style slices with other renders between
 * them must still only ever show whole, correct frames. */
TEST(portrait_turkey_sliced_rerenders_show_only_whole_frames)
{
    enum { N = 240 };
    static uint32_t ha[N], ua[N], hb[N], ub[N];
    DoomoResident *r;
    int id, fig;
    id = town_alloc(DISTRICT_HILLVILE);
    CHECK(id >= 0);
    r = town_res(id);
    *r = *roster_premade(ROSTER_ID_MAYOR);
    r->status = RES_ALIVE;
    portrait_invalidate(id);
    for (fig = 0; fig < 2; fig++) {
        int t, k, ok = 1, uid_ok = 1, changes = 0;
        run_anim(id, fig, 99, 0, N, ha, ua);
        run_anim(id, fig, 1, 1, N, hb, ub);
        for (t = 0; t < N; t++) {
            int found = 0;
            for (k = 0; k < N && !found; k++) found = hb[t] == ha[k];
            if (!found) ok = 0;
            if (t && hb[t] != hb[t - 1]) changes++;
            if (t && hb[t] != hb[t - 1] && ub[t] == ub[t - 1]) uid_ok = 0;
        }
        CHECK_MSG(ok, "turkey %s: a sliced frame matches no whole render", fig ? "figure" : "portrait");
        CHECK_MSG(uid_ok, "turkey %s: pixels changed but the uid did not", fig ? "figure" : "portrait");
        CHECK_MSG(changes >= 10, "turkey %s: only %d frame changes", fig ? "figure" : "portrait", changes);
    }
    town_free(id);
}

/* the shade band table is exactly what its documented formula gives */
extern const uint8_t pl_bandlut[3][65 * 65];

/* n == round(sqrt(r / 64)): (2n-1)^2 / 4 <= r / 64 < (2n+1)^2 / 4 */
static int round_sqrt_ok(int n, int64_t r)
{
    return (n == 0 || (int64_t)16 * (2 * n - 1) * (2 * n - 1) <= r) &&
           r < (int64_t)16 * (2 * n + 1) * (2 * n + 1);
}

TEST(portrait_lut_matches_formula)
{
    int z[65], k, mode, iu, iv, bad = 0;
    for (k = 0; k <= 64; k++) {
        /* round(255 * sqrt(1 - k/64)) = round(sqrt(65025 * (64 - k) / 64)) */
        int n = 0;
        while (!round_sqrt_ok(n, (int64_t)65025 * (64 - k)) && n < 300) n++;
        z[k] = n;
    }
    CHECK(z[0] == 255 && z[1] == 253 && z[63] == 32 && z[64] == 0);
    for (mode = 0; mode < 3; mode++)
        for (iv = 0; iv < 65; iv++)
            for (iu = 0; iu < 65; iu++) {
                int u = iu * 8 - 256, v = iv * 8 - 256, d2, h, b, f;
                d2 = (u * u + v * v) >> 8;
                if (d2 > 256) d2 = 256;
                h = (((-115 * u - 141 * v + 179 * z[d2 >> 2]) >> 8) + 256) >> 1;
                if (mode == 2) h += 18;
                b = h >= (mode == 1 ? 232 : 247) ? 4 : h >= 192 ? 3 : h >= 112 ? 2 : 1;
                if (b == 1 && d2 > 196 && u + v > 120) b = 2;
                f = b;
                if (b == 2 && h >= 184) f = 3;
                else if (b == 1 && h >= 104) f = 2;
                if (mode == 1 && h < 205) {
                    if (b == 3) b = 2;
                    if (f == 3) f = 2;
                }
                if (pl_bandlut[mode][iv * 65 + iu] != (uint8_t)(b | (f << 4))) bad++;
            }
    CHECK_MSG(bad == 0, "%d shade band entries differ from the formula", bad);
}

/* ---- the Classic golden (P1.M1): every premade renders exactly as before ---------------------
 * tests/golden/portrait_classic.txt: FNV-1a of bust + figure + body sprite + fighter (view 0/2) for
 * every 5th premade citizen plus a few statuses/expressions of every 50th. Captured from the
 * renderer BEFORE P1 touched it; regenerate only on purpose:
 *   $(BUILD)/tests --update-golden portrait_classic_golden */
static uint32_t classic_hash(int id, int status, int expr, int anim)
{
    static uint8_t por[PORTRAIT_W * PORTRAIT_H], fig[FIGURE_W * FIGURE_H];
    static uint8_t spr[BODYSPR_W * BODYSPR_H], ftr[FIGHTER_W * FIGHTER_H];
    DoomoResident r;
    DoomoLook l;
    uint32_t h = 2166136261u;
    roster_premade_record(id, &r);
    res_get_look(&r, &l);
    portrait_render(&l, status, expr, anim, por);   h = fnv(por, (int)sizeof(por), h);
    figure_render(&l, status, expr, anim, fig);     h = fnv(fig, (int)sizeof(fig), h);
    bodyspr_render(&l, status, 0, anim & 1, spr);   h = fnv(spr, (int)sizeof(spr), h);
    fighter_render(&l, status, 0, anim, -1, ftr);   h = fnv(ftr, (int)sizeof(ftr), h);
    fighter_render(&l, status, 2, anim, -1, ftr);   h = fnv(ftr, (int)sizeof(ftr), h);
    return h;
}

TEST(portrait_classic_golden)
{
    char path[512], line[128];
    FILE *f;
    int id, lines = 0;
    snprintf(path, sizeof(path), "%s/portrait_classic.txt", test_golden_dir);
    if (test_update_golden) {
        f = fopen(path, "w");
        CHECK_MSG(f != NULL, "cannot write %s", path);
        fprintf(f, "# id status expr anim fnv1a (core/tests/test_portrait.c; frozen before P1)\n");
        for (id = 0; id < ROSTER_COUNT; id += 5) {
            int st = RES_ALIVE, ex = EXPR_NEUTRAL, an = id;
            if (id % 50 == 0) { st = (id / 50) % 3 == 0 ? RES_DEAD : RES_ALIVE; ex = (id / 50) % EXPR_COUNT; an = id * 7; }
            fprintf(f, "%d %d %d %d %08x\n", id, st, ex, an, (unsigned)classic_hash(id, st, ex, an));
        }
        fclose(f);
        return;
    }
    f = fopen(path, "r");
    CHECK_MSG(f != NULL, "missing %s (run tests --update-golden portrait_classic_golden)", path);
    if (!f) return;
    while (fgets(line, sizeof(line), f)) {
        int st, ex, an;
        unsigned want;
        if (line[0] == '#' || sscanf(line, "%d %d %d %d %x", &id, &st, &ex, &an, &want) != 5) continue;
        CHECK_MSG(classic_hash(id, st, ex, an) == want, "premade %d (status %d expr %d anim %d) renders differently", id, st, ex, an);
        lines++;
    }
    fclose(f);
    CHECK_EQ(lines, ROSTER_COUNT / 5);
}

/* ---- bodyspr_image: the per-body cache-entry hint and the word-wise gene compare (STUDIO_30FPS_PLAN B) ----
 * Whatever the hint does, the pixels must be exactly those of a cold cache. `body_cold` empties the cache and asks
 * again, so it takes the full path (look hash, cache_find, render); `body_warm` asks twice in a row, so the second
 * call is a hint hit and has to hand back the same image. Every input the look depends on is changed in turn and
 * the warm answer has to follow it. */
static uint32_t body_pix_hash(const DoomoImage *im)
{
    return im ? fnv(im->pix, im->w * im->h, 2166136261u) : 0u;
}

static uint32_t body_cold(int id, int d, int f)
{
    portrait_cache_reset();
    return body_pix_hash(bodyspr_image(id, d, f));
}

static uint32_t body_warm(int id, int d, int f)
{
    const DoomoImage *a = bodyspr_image(id, d, f), *b = bodyspr_image(id, d, f);
    return (a && a == b) ? body_pix_hash(b) : 0xDEADBEEFu;
}

TEST(bodyspr_hint_follows_every_input)
{
    enum { NID = 3, NRUN = 4 };
    static const uint8_t runs[NRUN][2] = { { DF_BLUSH2, 3 }, { DF_GLASSES2, 2 }, { DF_EAR_FOLD, 2 },
                                           { DF_HOOD_HEAD, 1 } };
    int ids[NID], i, k, order, run_seen = 0;
    portrait_cache_reset();
    for (i = 0; i < NID; i++) {
        ids[i] = town_alloc(DISTRICT_HELLVILE);
        CHECK(ids[i] >= 0);
        resident_generate_hellborn(town_res(ids[i]), 900u + (unsigned)i * 31u);
        town_res(ids[i])->status = RES_ALIVE;
    }
    for (i = 0; i < NID; i++) {
        int id = ids[i];
        DoomoResident *r = town_res(id);
        uint32_t ref[16], before, w;
        for (k = 0; k < 16; k++) ref[k] = body_cold(id, k >> 2, k & 3);
        /* the hint follows the last facing asked: forward, backward and interleaved orders must all be right */
        for (order = 0; order < 3; order++)
            for (k = 0; k < 16; k++) {
                int kk = order == 0 ? k : order == 1 ? 15 - k : (k * 5 + 3) & 15;
                CHECK(body_warm(id, kk >> 2, kk & 3) == ref[kk]);
            }
        /* a look gene, another gene field, the species byte */
        before = body_warm(id, 0, 0);
        RES_SET_LOOK(r, GF_SKIN, (uint8_t)((RES_LOOK(r, GF_SKIN) + 5) % PAL_PAINT_COUNT));
        RES_SET_LOOK(r, GF_TOP_COLOR, (uint8_t)((RES_LOOK(r, GF_TOP_COLOR) + 7) % PAL_PAINT_COUNT));
        w = body_warm(id, 0, 0);
        CHECK(w == body_cold(id, 0, 0));
        CHECK(w != before);                                   /* the check is sensitive: the pixels did change */
        RES_SET_LOOK(r, GF_BODY, (uint8_t)((RES_LOOK(r, GF_BODY) + 1) % BODY_COUNT));
        CHECK(body_warm(id, 1, 2) == body_cold(id, 1, 2));
        RES_SET_SPECIES(r, (uint8_t)((RES_SPECIES(r) + 1) % SPECIES_COUNT));
        CHECK(body_warm(id, 0, 0) == body_cold(id, 0, 0));
        /* the genes in the last word of the record (bytes 44..47) are compared too (none shows on a chibi, so the
         * answer must simply stay equal to a cold render) */
        {
            static const uint8_t late[] = { GF_FUR_COLOR3, GF_GLASSES, GF_OUTER, GF_LEGWEAR, GF_BLUSH_STYLE, GF_EAR_FOLD };
            for (k = 0; k < (int)sizeof late; k++) {
                (void)body_warm(id, 0, 0);
                RES_SET_LOOK(r, late[k], (uint8_t)(RES_LOOK(r, late[k]) + 1));
                w = body_warm(id, 0, 0);
                CHECK(w == body_cold(id, 0, 0));
            }
        }
        /* the status is part of the key */
        w = body_warm(id, 3, 1);
        r->status = RES_POSSESSED;
        CHECK(body_warm(id, 3, 1) == body_cold(id, 3, 1));
        r->status = RES_ALIVE;
        CHECK(body_warm(id, 3, 1) == w);
        /* a deep run a chibi shows: put, then dropped again */
        before = body_warm(id, 0, 0);
        for (k = 0; k < NRUN; k++) {
            CHECK(look_pool_put(id, RUN_DEEP, runs[k], 2));
            w = body_warm(id, 0, 0);
            CHECK(w == body_cold(id, 0, 0));
            if (w != before) run_seen++;
            look_pool_drop(id);
            CHECK(body_warm(id, 0, 0) == before);
        }
        /* eviction: the entry is dropped */
        before = body_warm(id, 2, 3);
        portrait_invalidate(id);
        CHECK(body_warm(id, 2, 3) == before);
    }
    CHECK(run_seen > 0);                                      /* at least one run was visible on a chibi */
    /* stale hints: a stream of other looks reuses every block, then the first bodies are asked again */
    for (i = 0; i < NID; i++) (void)body_warm(ids[i], 0, 0);
    for (i = 0; i < 80; i++) {
        DoomoResident *r = town_res(ids[i % 2]);
        RES_SET_LOOK(r, GF_SKIN, (uint8_t)(i % PAL_PAINT_COUNT));
        RES_SET_LOOK(r, GF_BODY, (uint8_t)((i / 3) % BODY_COUNT));
        CHECK(bodyspr_image(ids[i % 2], i & 3, (i >> 2) & 3) != NULL);
    }
    for (i = 0; i < NID; i++) CHECK(body_warm(ids[i], 0, 0) == body_cold(ids[i], 0, 0));
    for (i = 0; i < NID; i++) look_pool_drop(ids[i]);
    portrait_cache_reset();
}

/* (G2-CO) look_run_hash skips the resolve for an id with no run: the value is still the hash of what the id
 * resolves to, with and without runs (its own and other ids'), for chibis and full looks */
TEST(look_run_hash_is_the_hash_of_the_resolved_run)
{
    static const uint8_t run_a[2] = { DF_BLUSH2, 3 }, run_b[2] = { DF_LASH, 2 };
    int id, c, ok = 1;
    CHECK(look_pool_put(7, RUN_DEEP, run_a, 2));
    CHECK(look_pool_put(9, RUN_DEEP, run_b, 2));
    for (id = -2; id < 40; id++)
        for (c = 0; c < 2; c++) {
            DoomoDeep d;
            look_resolve_mask(NULL, id, c ? LV_CHIBI : LV_ALL, &d);
            if (look_run_hash(id, c) != deep_hash(&d, c)) ok = 0;
        }
    CHECK(ok);
    CHECK(look_run_hash(7, 1) != 0 && look_run_hash(9, 0) != 0);    /* the runs are seen */
    CHECK(look_run_hash(8, 1) == 0);
    look_pool_drop(7);
    look_pool_drop(9);
    CHECK(look_run_hash(7, 1) == 0);
}
