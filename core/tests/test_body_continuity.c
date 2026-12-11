/* Visible bodies must survive deferred drawing and changing pose requests.
 * The standalone host fixture also compiles this against the real GBA
 * portrait.c branch with voluntary slices refused and no idle pumping. */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/portrait.h"

/* Keep the regression runnable against the pre-fix core. The production
 * implementation supplies strong definitions when batch borrowing exists. */
void bodyspr_batch_begin(void) __attribute__((weak, noinline));
void bodyspr_batch_end(void) __attribute__((weak, noinline));
void bodyspr_batch_begin(void) {}
void bodyspr_batch_end(void) {}
/* Baseline reproduction uses the old overworld's player request. The
 * production priority helper overrides this weak compatibility hook. */
const DoomoImage *bodyspr_image_player(int id, int dir, int phase) __attribute__((weak, noinline));
const DoomoImage *bodyspr_image_player(int id, int dir, int phase)
{
    const DoomoImage *img;
    bodyspr_lazy(2);
    img = bodyspr_image(id, dir, phase);
    bodyspr_lazy(0);
    return img;
}

#define BODY_BYTES (BODYSPR_W * BODYSPR_H)
#define BATCH_BODIES 42

static int continuity_resident(uint32_t seed)
{
    int id = town_alloc(DISTRICT_HILLVILE);
    DoomoResident *r;
    if (id < 0) return id;
    r = town_res(id);
    resident_generate(r, seed);
    r->status = RES_ALIVE;
    portrait_invalidate(id);
    return id;
}

/* An uncached oracle: no expected image comes from bodyspr_image(). */
static void expected_body(int id, int dir, int phase, uint8_t out[BODY_BYTES])
{
    const DoomoResident *r = town_res(id);
    DoomoLook raw, aged;
    DoomoDeep deep;
    res_get_look(r, &raw);
    look_for_stage(&raw, RES_STAGE(r), &aged);
    look_resolve_mask(r, id, LV_CHIBI, &deep);
    bodyspr_render_deep(&aged, &deep, r->status, dir, phase, out);
}

static int body_matches(const DoomoImage *img, const uint8_t pixels[BODY_BYTES])
{
    return img && img->pix && img->w == BODYSPR_W && img->h == BODYSPR_H &&
           !memcmp(img->pix, pixels, BODY_BYTES);
}

static const DoomoImage *lazy_request(int mode, int id, int dir, int phase)
{
    if (mode == 4) return bodyspr_image_ui(id, dir, phase);
    bodyspr_lazy(mode);
    return bodyspr_image(id, dir, phase);
}

static void visible_body_waits_for_other_job(int mode)
{
    int a = continuity_resident(9101u), b = continuity_resident(9102u);
    uint8_t previous[BODY_BYTES], current[BODY_BYTES];
    const DoomoImage *img;
    int visible, complete;
    CHECK(a >= 0 && b >= 0);
    expected_body(a, 0, 0, previous);
    expected_body(a, 2, 3, current);
    portrait_cache_reset();
    portrait_cache_clock(100, 1);
    portrait_cache_standin(4);
    bodyspr_lazy(0);
    CHECK(body_matches(bodyspr_image(a, 0, 0), previous));
    (void)lazy_request(mode, b, 1, 0);
    CHECK(portrait_job_on());
    img = lazy_request(mode, a, 2, 3);
    visible = img != NULL;
    complete = body_matches(img, previous) || body_matches(img, current);
    bodyspr_lazy(0);
    portrait_cache_reset();
    town_free(a);
    town_free(b);
    CHECK_MSG(visible, "lazy%d removed a previously visible body while another resident's job was active", mode);
    CHECK_MSG(complete, "lazy%d returned partial or another resident's body pixels", mode);
}

TEST(body_continuity_horizontal_turn_is_immediate)
{
    uint8_t left[BODY_BYTES], right[BODY_BYTES];
    int id = continuity_resident(9108u), p;
    CHECK(id >= 0);
    for (p = 0; p < 4; ++p) {
        const DoomoImage *a, *b;
        expected_body(id, 1, p, left);
        expected_body(id, 2, p, right);
        portrait_cache_reset();
        portrait_cache_clock(300u + (uint32_t)p, 1);
        bodyspr_lazy(0);
        bodyspr_batch_begin();
        a = bodyspr_image(id, 1, p);
        CHECK(body_matches(a, left));
        bodyspr_lazy(2);
        b = bodyspr_image(id, 2, p);
        CHECK(body_matches(b, right));
        CHECK(body_matches(a, left));  /* retained original is immutable */
        bodyspr_batch_end();
    }
    portrait_cache_reset();
    town_free(id);
}

TEST(body_continuity_prefetch_overtaken_by_visible_request)
{
    uint8_t want[BODY_BYTES];
    int id = continuity_resident(9109u);
    CHECK(id >= 0);
    expected_body(id, 0, 2, want);
    portrait_cache_reset();
    portrait_cache_clock(101, 1);
    bodyspr_lazy(3);
    (void)bodyspr_image(id, 0, 2);
    CHECK(portrait_job_on());
    bodyspr_lazy(0);
    CHECK(body_matches(bodyspr_image(id, 0, 2), want));
    CHECK(!portrait_job_on());
    portrait_cache_reset();
    town_free(id);
}

TEST(body_continuity_lazy3_preserves_visible_resident)
{
    visible_body_waits_for_other_job(3);
}

TEST(body_continuity_ui_lazy4_preserves_visible_resident)
{
    visible_body_waits_for_other_job(4);
}

static void retained_batch_keeps_images(int figure)
{
    static uint8_t expected[BATCH_BODIES][BODY_BYTES];
    const DoomoImage *borrowed[BATCH_BODIES];
    uint32_t uids[BATCH_BODIES];
    int ids[BATCH_BODIES], owner_id, i, bad = -1, wrong_uid = 0, wrong_pixels = 0;
    owner_id = continuity_resident(8000u);
    CHECK(owner_id >= 0);
    for (i = 0; i < BATCH_BODIES; ++i) {
        ids[i] = continuity_resident(8100u + (uint32_t)i * 97u);
        CHECK(ids[i] >= 0);
        expected_body(ids[i], i & 3, (i >> 2) & 3, expected[i]);
    }
    portrait_cache_reset();
    portrait_cache_clock(200, 1);
    portrait_cache_standin(4);
    portrait_hold(3);
    if (figure) (void)figure_image_res(town_res(owner_id), RES_ALIVE, EXPR_HAPPY);
    else (void)portrait_image(owner_id, EXPR_HAPPY);
    portrait_hold(0);
    CHECK(portrait_job_on());
    bodyspr_lazy(0);
    bodyspr_batch_begin();
    for (i = 0; i < BATCH_BODIES; ++i) {
        borrowed[i] = bodyspr_image(ids[i], i & 3, (i >> 2) & 3);
        uids[i] = borrowed[i] ? borrowed[i]->uid : 0;
    }
    /* The platform only consumes these pointers now, after all residents
     * have requested a body. Checking immediately would miss the defect. */
    for (i = 0; i < BATCH_BODIES; ++i) {
        int uid_changed = !borrowed[i] || borrowed[i]->uid != uids[i];
        int pixels_changed = !body_matches(borrowed[i], expected[i]);
        wrong_uid += uid_changed;
        wrong_pixels += pixels_changed;
        if (bad < 0 && (uid_changed || pixels_changed)) bad = i;
    }
    bodyspr_batch_end();
    portrait_cache_reset();
    for (i = 0; i < BATCH_BODIES; ++i) town_free(ids[i]);
    town_free(owner_id);
    CHECK_MSG(bad < 0,
              "%s job + %d retained bodies: first overwritten body %d, changed UIDs=%d, wrong residents/poses=%d",
              figure ? "10-block figure" : "7-block portrait", BATCH_BODIES, bad, wrong_uid, wrong_pixels);
}

TEST(body_continuity_deferred_batch_survives_busy_figure)
{
    retained_batch_keeps_images(1);
}

TEST(body_continuity_deferred_batch_survives_busy_portrait)
{
    retained_batch_keeps_images(0);
}

TEST(body_continuity_full_batch_releases_pins_after_draw)
{
    enum { FULL_BATCH = 48, EXTRA_RESIDENTS = 4 };
    static uint8_t expected[FULL_BATCH][BODY_BYTES];
    const DoomoImage *borrowed[FULL_BATCH];
    uint32_t uids[FULL_BATCH];
    int ids[FULL_BATCH + EXTRA_RESIDENTS], owner_id, i, bad = -1, missing_after_end = 0;
    owner_id = continuity_resident(8200u);
    CHECK(owner_id >= 0);
    for (i = 0; i < FULL_BATCH + EXTRA_RESIDENTS; ++i) {
        ids[i] = continuity_resident(8300u + (uint32_t)i * 101u);
        CHECK(ids[i] >= 0);
        if (i < FULL_BATCH) expected_body(ids[i], i & 3, (i >> 2) & 3, expected[i]);
    }
    portrait_cache_reset();
    portrait_cache_clock(250, 1);
    portrait_cache_standin(4);
    portrait_hold(3);
    (void)figure_image_res(town_res(owner_id), RES_ALIVE, EXPR_HAPPY);
    portrait_hold(0);
    CHECK(portrait_job_on());
    bodyspr_lazy(0);
    bodyspr_batch_begin();
    for (i = 0; i < FULL_BATCH; ++i) {
        borrowed[i] = bodyspr_image(ids[i], i & 3, (i >> 2) & 3);
        uids[i] = borrowed[i] ? borrowed[i]->uid : 0;
    }
    for (i = 0; i < FULL_BATCH; ++i)
        if (bad < 0 && (!body_matches(borrowed[i], expected[i]) || borrowed[i]->uid != uids[i])) bad = i;
    bodyspr_batch_end();
    /* A figure still fits alongside the GBA's full48-image batch. Disable
     * its optional body stand-ins here so this release test checks actual
     * new allocations, independently of the pose-fallback policy. */
    portrait_cache_standin(0);
    /* Do not begin another batch or advance the clock: either would mask
     * an end hook that forgot to release the frame's borrowed images.
     * Sixty-four further poses also exhaust the larger native cache
     * if the completed batch accidentally remains pinned. */
    for (i = 0; i < EXTRA_RESIDENTS * 16; ++i) {
        uint8_t want[BODY_BYTES];
        const DoomoImage *img;
        int id = ids[FULL_BATCH + i / 16];
        expected_body(id, i & 3, (i >> 2) & 3, want);
        img = bodyspr_image(id, i & 3, (i >> 2) & 3);
        if (!body_matches(img, want)) missing_after_end++;
    }
    portrait_cache_reset();
    for (i = 0; i < FULL_BATCH + EXTRA_RESIDENTS; ++i) town_free(ids[i]);
    town_free(owner_id);
    CHECK_MSG(bad < 0 && missing_after_end == 0,
              "48-image batch: first corrupted borrow=%d, unavailable/incorrect images after end=%d",
              bad, missing_after_end);
}

static void body_turn_retires_unrequested_portrait_job(int controlled)
{
    int player = continuity_resident(8801u), preview = continuity_resident(8802u);
    uint8_t old_face[BODY_BYTES], current[BODY_BYTES];
    /* The controlled character preempts immediately. Ordinary residents
     * preserve the preview's existing twelve-tick expression grace, then
     * allow at most four ticks for their own direction job to finish. */
    int deadline = controlled ? 4 : 16;
    int t, hidden = 0, partial = 0, late = 0;
    CHECK(player >= 0 && preview >= 0);
    expected_body(player, 0, 0, old_face);
    expected_body(player, 1, 0, current);
    CHECK(memcmp(old_face, current, BODY_BYTES) != 0);
    portrait_cache_reset();
    portrait_cache_clock(1000, 1);
    /* This is the PS1/PS2 stand-in policy even on a native host. A screen
     * can disappear while its urgent figure job is still incomplete. */
    portrait_cache_standin(4);
    bodyspr_lazy(0);
    CHECK(body_matches(bodyspr_image(player, 0, 0), old_face));
    portrait_hold(3);
    (void)figure_image_res(town_res(preview), RES_ALIVE, EXPR_HAPPY);
    portrait_hold(0);
    CHECK(portrait_job_on());
    for (t = 0; t < 20; ++t) {
        const DoomoImage *img;
        portrait_cache_clock((uint32_t)(1001 + t), 1);
        if (controlled) img = bodyspr_image_player(player, 1, 0);
        else {
            bodyspr_lazy(2);
            img = bodyspr_image(player, 1, 0);
        }
        if (!img) hidden++;
        else if (!body_matches(img, old_face) && !body_matches(img, current)) partial++;
        if (t >= deadline && !body_matches(img, current)) late++;
    }
    bodyspr_lazy(0);
    portrait_cache_reset();
    town_free(player);
    town_free(preview);
    CHECK_MSG(hidden == 0 && partial == 0 && late == 0,
              "%s turn after leaving a portrait screen: hidden=%d, partial=%d, late-facing frames=%d (deadline=%d ticks)",
              controlled ? "player" : "background resident", hidden, partial, late, deadline);
}

TEST(body_continuity_player_turn_retires_unrequested_portrait_job)
{
    body_turn_retires_unrequested_portrait_job(1);
}

TEST(body_continuity_resident_turn_retires_unrequested_portrait_job)
{
    body_turn_retires_unrequested_portrait_job(0);
}

#ifdef BODY_CONTINUITY_GBA
/* These checks run only in core/tools/tests/body_continuity.py. Its timing
 * hook refuses voluntary work, while allowing the core's forced deadline
 * pieces. The normal native test binary keeps its ordinary timing hooks. */
extern void body_continuity_timing_reset(void);
extern unsigned body_continuity_timing_count(void);

/* Rapid roster movement may abandon an obsolete high-detail bust, but
 * must not spend forced foreground slices on a selection the player is
 * passing. Cached images must remain immediately visible. */
TEST(body_continuity_gba_roster_scroll_only_composes_in_idle)
{
    int a = continuity_resident(11601u), b = continuity_resident(11602u), i;
    const DoomoImage *cached;
    uint32_t uid;
    CHECK(a >= 0 && b >= 0);
    portrait_cache_reset();
    portrait_cache_clock(100, 1);
    cached = portrait_image(a, EXPR_NEUTRAL);
    CHECK(cached != NULL);
    uid = cached->uid;
    /* Begin an ordinary focused job for an uncached resident. */
    (void)portrait_image_focused(b, EXPR_NEUTRAL);
    body_continuity_timing_reset();
    for (i = 0; i < 36; ++i) {
        portrait_cache_clock(101u + (uint32_t)i, 0);
        if ((i / 3) & 1) {
            cached = portrait_image_scrolling(a, EXPR_NEUTRAL);
            CHECK(cached != NULL);
            CHECK_EQ_U(cached->uid, uid);
        } else {
            CHECK(portrait_image_scrolling(b, EXPR_NEUTRAL) == NULL);
        }
    }
    CHECK_EQ_U(body_continuity_timing_count(), 0);
    portrait_cache_reset();
    town_free(a);
    town_free(b);
}

/* Returning to a cached selection must not pay for the abandoned
 * focused bust, even if the new selection never enters standin(). */
TEST(body_continuity_gba_cached_focus_retires_previous_job)
{
    int a = continuity_resident(11631u), b = continuity_resident(11632u), i;
    const DoomoImage *img;
    CHECK(a >= 0 && b >= 0);
    portrait_cache_reset();
    portrait_cache_clock(400, 1);
    CHECK(portrait_image(a, EXPR_NEUTRAL) != NULL);
    (void)portrait_image_focused(b, EXPR_NEUTRAL);
    CHECK(portrait_job_on());
    body_continuity_timing_reset();
    for (i = 0; i <= 14; ++i) {
        portrait_cache_clock(401u + (uint32_t)i, 0);
        img = portrait_image_focused(a, EXPR_NEUTRAL);
        CHECK(img != NULL && img->w == PORTRAIT_W && img->h == PORTRAIT_H);
    }
    /* Ordinary optional animation work is refused by this fixture.
     * Any completed foreground slices would be the old urgent job. */
    CHECK_EQ_U(body_continuity_timing_count(), 0);
    portrait_cache_reset();
    town_free(a);
    town_free(b);
}

/* Ten 7-block busts occupy 70 of the GBA's 72 cache blocks.
 * Merely moving the cursor to an uncached resident must not evict a
 * completed face before the idle scheduler has even been called. */
TEST(body_continuity_gba_scroll_claim_waits_for_idle)
{
    enum { N = 10 };
    int ids[N + 1], i;
    uint32_t uid[N];
    const DoomoImage *img;
    for (i = 0; i <= N; ++i) {
        ids[i] = continuity_resident(11700u + (uint32_t)i);
        CHECK(ids[i] >= 0);
    }
    portrait_cache_reset();
    portrait_cache_clock(100, 99);
    for (i = 0; i < N; ++i) {
        img = portrait_image(ids[i], EXPR_NEUTRAL);
        CHECK(img != NULL);
        uid[i] = img->uid;
    }
    CHECK(!portrait_job_on());
    portrait_cache_clock(110, 0);
    CHECK(portrait_image_scrolling(ids[N], EXPR_NEUTRAL) == NULL);
    CHECK(!portrait_job_on());
    /* Asking the estimated cost is not permission to claim a block. */
    CHECK(portrait_idle_next() >= 0);
    CHECK(!portrait_job_on());
    for (i = 0; i < N; ++i) {
        img = portrait_image_scrolling(ids[i], EXPR_NEUTRAL);
        CHECK(img != NULL);
        CHECK_EQ_U(img->uid, uid[i]);
    }
    CHECK(portrait_idle_next() < 0);
    portrait_cache_reset();
    for (i = 0; i <= N; ++i) town_free(ids[i]);
}

TEST(body_continuity_gba_scroll_idle_prepares_latest_request_only)
{
    int a = continuity_resident(11721u), b = continuity_resident(11722u), i;
    CHECK(a >= 0 && b >= 0);
    portrait_cache_reset();
    portrait_cache_clock(120, 0);
    CHECK(portrait_image_scrolling(a, EXPR_NEUTRAL) == NULL);
    CHECK(!portrait_job_on());
    portrait_cache_clock(121, 0);
    CHECK(portrait_image_scrolling(b, EXPR_NEUTRAL) == NULL);
    CHECK(!portrait_job_on());
    for (i = 0; i < 128 && portrait_idle_next() >= 0; ++i)
        portrait_idle_run();
    CHECK(i > 0 && i < 128);
    CHECK(portrait_image_scrolling(b, EXPR_NEUTRAL) != NULL);
    CHECK(portrait_image_scrolling(a, EXPR_NEUTRAL) == NULL);
    /* This request never reaches idle in its own draw. It expires. */
    portrait_cache_clock(122, 0);
    CHECK(portrait_idle_next() < 0);
    CHECK(!portrait_job_on());
    portrait_cache_reset();
    town_free(a);
    town_free(b);
}

TEST(body_continuity_gba_roster_scroll_promotes_final_selection)
{
    int a = continuity_resident(11611u), b = continuity_resident(11612u), i, ready = 0;
    const DoomoImage *img;
    CHECK(a >= 0 && b >= 0);
    portrait_cache_reset();
    portrait_cache_clock(200, 0);
    CHECK(portrait_image_scrolling(a, EXPR_NEUTRAL) == NULL);
    CHECK(portrait_idle_next() >= 0);
    portrait_idle_run();
    portrait_cache_clock(201, 0);
    CHECK(portrait_image_scrolling(b, EXPR_NEUTRAL) == NULL);
    CHECK(portrait_idle_next() >= 0);
    portrait_idle_run();
    /* On release, the same job becomes the normal bounded focus job. */
    for (i = 0; i <= 12; ++i) {
        portrait_cache_clock(202u + (uint32_t)i, 0);
        img = portrait_image_focused(b, EXPR_NEUTRAL);
        if (img) { ready = 1; break; }
    }
    CHECK_MSG(ready, "final roster selection missed its normal focus deadline");
    portrait_cache_reset();
    town_free(a);
    town_free(b);
}

TEST(body_continuity_gba_roster_scroll_expires_without_draw)
{
    int id = continuity_resident(11621u);
    CHECK(id >= 0);
    portrait_cache_reset();
    portrait_cache_clock(300, 0);
    CHECK(portrait_image_scrolling(id, EXPR_NEUTRAL) == NULL);
    CHECK(portrait_idle_next() >= 0);
    portrait_idle_run();
    portrait_cache_clock(301, 0);
    CHECK(portrait_idle_next() < 0);
    CHECK(!portrait_job_on());
    portrait_cache_reset();
    town_free(id);
}

/* Use the real direct painter as the oracle, not another cached request. */
static void expected_fighter(int id, int anim, uint8_t out[FIGHTER_W * FIGHTER_H])
{
    const DoomoResident *r = town_res(id);
    DoomoLook raw, aged;
    DoomoDeep deep;
    res_get_look(r, &raw);
    look_for_stage(&raw, RES_STAGE(r), &aged);
    look_resolve_mask(r, id, LV_ALL, &deep);
    fighter_render_d(&aged, &deep, r->status, 1, anim, 0, out);
}

static int fighter_matches(const DoomoImage *img, const uint8_t *pixels)
{
    return img && img->pix && img->w == FIGHTER_W && img->h == FIGHTER_H &&
           !memcmp(img->pix, pixels, FIGHTER_W * FIGHTER_H);
}

TEST(body_continuity_gba_fighter_critical_poses_are_immediate)
{
    static uint8_t expected[7][FIGHTER_W * FIGHTER_H];
    static const int sequence[] = {0, 1, 4, 5, 6, 4, 0, 2, 6, 3, 5, 4, 0};
    int id = continuity_resident(9411u), i;
    CHECK(id >= 0);
    for (i = 0; i < 7; ++i) expected_fighter(id, i, expected[i]);
    portrait_cache_reset();
    body_continuity_timing_reset();
    for (i = 0; i < DOOMO_COUNTOF(sequence); ++i) {
        int a = sequence[i], p, valid = 0;
        const DoomoImage *img;
        portrait_cache_clock(500u + (uint32_t)i, 0);
        img = fighter_image(id, 1, a, 0);
        if (a >= 4) {
            CHECK_MSG(fighter_matches(img, expected[a]), "critical pose %d did not land at tick %d", a, i);
        } else {
            for (p = 0; p < 4; ++p) valid |= fighter_matches(img, expected[p]);
            CHECK_MSG(valid, "stride %d displayed a critical or incomplete pose at tick %d", a, i);
        }
    }
    portrait_cache_reset();
    /* A cold recovery must not use an old fire/hurt pose for a walk. */
    portrait_cache_clock(600, 0);
    CHECK(fighter_matches(fighter_image(id, 1, 4, 0), expected[4]));
    portrait_cache_clock(601, 0);
    CHECK(fighter_matches(fighter_image(id, 1, 2, 0), expected[2]));
    portrait_cache_reset();
    town_free(id);
}

TEST(body_continuity_gba_crowd_reverses_at_stride_boundary)
{
    enum { N = 8 };
    static uint8_t expected[N][2][BODY_BYTES];
    int ids[N], i;
    const DoomoImage *old[N], *turned[N];
    uint32_t uid[N];
    for (i = 0; i < N; ++i) {
        ids[i] = continuity_resident(9400u + (uint32_t)i * 101u);
        CHECK(ids[i] >= 0);
        expected_body(ids[i], 2, 0, expected[i][0]);
        expected_body(ids[i], 2, 1, expected[i][1]);
    }
    portrait_cache_reset();
    portrait_cache_clock(300, 0);
    bodyspr_lazy(0);
    bodyspr_batch_begin();
    for (i = 0; i < N; ++i) {
        old[i] = bodyspr_image(ids[i], 1, 0);
        CHECK(old[i] != NULL);
        uid[i] = old[i]->uid;
    }
    bodyspr_batch_end();
    body_continuity_timing_reset();
    portrait_cache_clock(301, 0);
    bodyspr_batch_begin();
    bodyspr_lazy(2);
    for (i = 0; i < N; ++i) turned[i] = bodyspr_image(ids[i], 2, 1);
    for (i = 0; i < N; ++i) {
        CHECK_MSG(body_matches(turned[i], expected[i][0]) ||
                  body_matches(turned[i], expected[i][1]),
                  "resident %d still faced left or had an incomplete image", i);
        CHECK_EQ_U(old[i]->uid, uid[i]);
    }
    bodyspr_batch_end();
    bodyspr_lazy(0);
    portrait_cache_reset();
    for (i = 0; i < N; ++i) town_free(ids[i]);
}

TEST(body_continuity_gba_prefers_cached_current_direction)
{
    int id = continuity_resident(9401u), correct;
    uint8_t same_dir[BODY_BYTES], requested[BODY_BYTES], wrong_dir[BODY_BYTES];
    const DoomoImage *img;
    CHECK(id >= 0);
    expected_body(id, 1, 0, same_dir);
    expected_body(id, 1, 1, requested);
    expected_body(id, 0, 0, wrong_dir);
    CHECK(memcmp(same_dir, wrong_dir, BODY_BYTES) != 0);
    portrait_cache_reset();
    portrait_cache_clock(300, 0);
    bodyspr_lazy(0);
    CHECK(bodyspr_image(id, 1, 0) != NULL);
    portrait_cache_clock(301, 0);
    CHECK(bodyspr_image(id, 0, 0) != NULL); /* More recent, wrong direction. */
    /* Touch an actual hit as well as allocating it, so the cache's lookup
     * memo really points at the most recently displayed wrong direction. */
    CHECK(bodyspr_image(id, 0, 0) != NULL);
    body_continuity_timing_reset();
    portrait_cache_clock(302, 0);
    bodyspr_lazy(2);
    img = bodyspr_image(id, 1, 1);
    correct = body_matches(img, same_dir) || body_matches(img, requested);
    bodyspr_lazy(0);
    portrait_cache_reset();
    town_free(id);
    CHECK_MSG(correct, "a cached pose in the requested direction lost to a more recent pose facing elsewhere");
}

TEST(body_continuity_gba_idle_warms_uncached_front_back_turns)
{
    uint8_t back0[BODY_BYTES], back2[BODY_BYTES], side0[BODY_BYTES];
    const DoomoImage *img;
    int id = continuity_resident(9437u), i;
    CHECK(id >= 0);
    expected_body(id, 3, 0, back0);
    expected_body(id, 3, 2, back2);
    expected_body(id, 1, 0, side0);
    portrait_cache_reset();
    portrait_cache_clock(900, 0);
    CHECK(bodyspr_image_player(id, 0, 0) != NULL);
    body_continuity_timing_reset();
    bodyspr_warm_turns(id, 0);
    CHECK(!portrait_job_on()); /* a draw queues, but does not compose */
    for (i = 0; i < 128 && portrait_idle_next() >= 0; ++i) portrait_idle_run();
    CHECK(i > 0 && i < 128);
    CHECK(!portrait_job_on());
    portrait_cache_clock(901, 0);
    img = bodyspr_image_player(id, 3, 2);
    CHECK_MSG(body_matches(img, back0) || body_matches(img, back2),
              "prepared back facing was not visible on its first requested draw");
    portrait_cache_clock(902, 0);
    img = bodyspr_image_player(id, 1, 0);
    CHECK(body_matches(img, side0));
    portrait_cache_reset();
    town_free(id);
}

TEST(body_continuity_gba_idle_warm_yields_to_foreground_miss)
{
    int a = continuity_resident(9438u), b = continuity_resident(9439u);
    uint8_t want[BODY_BYTES], front[BODY_BYTES];
    const DoomoImage *img;
    CHECK(a >= 0 && b >= 0);
    expected_body(a, 0, 0, front);
    expected_body(b, 3, 1, want);
    portrait_cache_reset();
    portrait_cache_clock(910, 0);
    CHECK(body_matches(bodyspr_image_player(a, 0, 0), front));
    bodyspr_warm_turns(a, 0);
    CHECK(portrait_idle_next() >= 0);
    portrait_idle_run();           /* only setup; hidden incomplete image */
    CHECK(portrait_job_on());
    portrait_cache_clock(911, 0);
    /* Same visible hit must leave the optional job untouched. */
    CHECK(body_matches(bodyspr_image_player(a, 0, 0), front));
    CHECK(portrait_job_on());
    bodyspr_lazy(2);
    img = bodyspr_image(b, 3, 1);
    CHECK(body_matches(img, want));
    CHECK(!portrait_job_on());
    bodyspr_lazy(0);
    CHECK(portrait_idle_next() < 0); /* stale queue cannot restart */
    portrait_cache_reset();
    town_free(a);
    town_free(b);
}

TEST(body_continuity_gba_idle_warm_respects_spare_capacity)
{
    enum { IDS = 5, POSES = 69 };
    int ids[IDS], i;
    uint32_t uid[POSES];
    const DoomoImage *img;
    for (i = 0; i < IDS; ++i) {
        ids[i] = continuity_resident(9450u + (uint32_t)i * 53u);
        CHECK(ids[i] >= 0);
    }
    portrait_cache_reset();
    portrait_cache_clock(920, 0);
    bodyspr_lazy(0);
    /* The GBA has 72 blocks. Leave three free, deliberately below the
     * four-block threshold. This includes only five poses for the last
     * resident, so its back direction has not yet been drawn. */
    for (i = 0; i < POSES; ++i) {
        img = bodyspr_image(ids[i / 16], (i / 4) & 3, i & 3);
        CHECK(img != NULL);
        uid[i] = img->uid;
    }
    bodyspr_warm_turns(ids[4], 0);
    CHECK(portrait_idle_next() < 0);
    CHECK(!portrait_job_on());
    for (i = 0; i < POSES; ++i) {
        img = bodyspr_image(ids[i / 16], (i / 4) & 3, i & 3);
        CHECK(img != NULL);
        CHECK_EQ_U(img->uid, uid[i]);
    }
    portrait_cache_reset();
    for (i = 0; i < IDS; ++i) town_free(ids[i]);
}

TEST(body_continuity_gba_idle_warm_can_promote_matching_turn)
{
    int id = continuity_resident(9461u), i, ready = 0;
    uint8_t front[BODY_BYTES], back[BODY_BYTES];
    const DoomoImage *img;
    CHECK(id >= 0);
    expected_body(id, 0, 0, front);
    expected_body(id, 3, 0, back);
    portrait_cache_reset();
    portrait_cache_clock(930, 0);
    CHECK(body_matches(bodyspr_image_player(id, 0, 0), front));
    bodyspr_warm_turns(id, 0);
    CHECK(portrait_idle_next() >= 0);
    portrait_idle_run();
    body_continuity_timing_reset();
    for (i = 0; i <= 4; ++i) {
        portrait_cache_clock(931u + (uint32_t)i, 0);
        img = bodyspr_image_player(id, 3, 0);
        CHECK(body_matches(img, front) || body_matches(img, back));
        if (body_matches(img, back)) { ready = 1; break; }
    }
    CHECK_MSG(ready, "promoted back-facing job missed the four-tick deadline");
    portrait_cache_reset();
    town_free(id);
}

static void moving_body_catches_up(int stride_ticks)
{
    static uint8_t poses[4][4][BODY_BYTES];
    int id = continuity_resident(9501u), dir, phase, turn, elapsed;
    int hidden = 0, partial = 0, late = 0, first_late_dir = -1;
    CHECK(id >= 0);
    for (dir = 0; dir < 4; ++dir)
        for (phase = 0; phase < 4; ++phase)
            expected_body(id, dir, phase, poses[dir][phase]);
    portrait_cache_reset();
    portrait_cache_clock(400, 0);
    bodyspr_lazy(0);
    CHECK(bodyspr_image(id, 0, 0) != NULL);
    body_continuity_timing_reset();
    bodyspr_lazy(2);
    for (turn = 0; turn < 4; ++turn) {
        dir = (turn + 1) & 3;
        for (elapsed = 0; elapsed < 12; ++elapsed) {
            const DoomoImage *img;
            int d, p, whole = 0, current = 0;
            phase = (elapsed / stride_ticks) & 3;
            portrait_cache_clock((uint32_t)(401 + turn * 12 + elapsed), 0);
            img = bodyspr_image(id, dir, phase);
            if (!img) { hidden++; continue; }
            for (d = 0; d < 4; ++d)
                for (p = 0; p < 4; ++p)
                    if (body_matches(img, poses[d][p])) {
                        whole = 1;
                        if (d == dir) current = 1;
                    }
            if (!whole) partial++;
            /* Four ticks after a turn, a complete pose in the requested
             * direction must be shown even as its stride keeps changing. */
            if (elapsed >= 4 && !current) {
                late++;
                if (first_late_dir < 0) first_late_dir = dir;
            }
        }
    }
    bodyspr_lazy(0);
    portrait_cache_reset();
    town_free(id);
    CHECK_MSG(hidden == 0 && partial == 0 && late == 0,
              "GBA stride every %d ticks: hidden=%d, partial=%d, wrong facing after four-tick deadline=%d (first direction=%d)",
              stride_ticks, hidden, partial, late, first_late_dir);
}

TEST(body_continuity_gba_running_turns_finish_within_four_ticks)
{
    moving_body_catches_up(3);
}

TEST(body_continuity_gba_walking_turns_finish_within_four_ticks)
{
    moving_body_catches_up(5);
}

static void controlled_player_keeps_facing_with_background_jobs(int stride_ticks)
{
    enum { RESIDENTS = 9 };
    static uint8_t poses[RESIDENTS][4][4][BODY_BYTES];
    const DoomoImage *borrowed[RESIDENTS];
    uint32_t uids[RESIDENTS];
    int ids[RESIDENTS], i, dir, phase, turn, elapsed;
    int hidden = 0, wrong_identity = 0, changed_uid = 0, late = 0;
    for (i = 0; i < RESIDENTS; ++i) {
        ids[i] = continuity_resident(9701u + (uint32_t)i * 103u);
        CHECK(ids[i] >= 0);
        for (dir = 0; dir < 4; ++dir)
            for (phase = 0; phase < 4; ++phase)
                expected_body(ids[i], dir, phase, poses[i][dir][phase]);
    }
    for (turn = 0; turn < 4; ++turn) {
        uint32_t first_tick = (uint32_t)(600 + turn * 20);
        int requested_dir = turn;
        portrait_cache_reset();
        portrait_cache_clock(first_tick, 0);
        bodyspr_lazy(0);
        CHECK(bodyspr_image(ids[0], (requested_dir + 1) & 3, 0) != NULL);
        for (i = 1; i < RESIDENTS; ++i) CHECK(bodyspr_image(ids[i], 0, 0) != NULL);
        body_continuity_timing_reset();
        /* A patient background job cannot make progress under this timing
         * policy until the controlled resident takes priority over it. */
        CHECK(bodyspr_image_ui(ids[1], 2, 1) != NULL);
        CHECK(portrait_job_on());
        for (elapsed = 0; elapsed < 12; ++elapsed) {
            int player_current = 0;
            portrait_cache_clock(first_tick + 1u + (uint32_t)elapsed, 0);
            bodyspr_batch_begin();
            phase = (elapsed / stride_ticks) & 3;
            borrowed[0] = bodyspr_image_player(ids[0], requested_dir, phase);
            uids[0] = borrowed[0] ? borrowed[0]->uid : 0;
            bodyspr_lazy(2);
            for (i = 1; i < RESIDENTS; ++i) {
                dir = ((elapsed / 2) + i) & 3;
                phase = ((elapsed / (i & 1 ? 3 : 5)) + i) & 3;
                borrowed[i] = bodyspr_image(ids[i], dir, phase);
                uids[i] = borrowed[i] ? borrowed[i]->uid : 0;
            }
            bodyspr_lazy(0);
            /* Match each retained image only against that resident's
             * independent raw-render poses after all background requests. */
            for (i = 0; i < RESIDENTS; ++i) {
                int whole = 0;
                if (!borrowed[i]) { hidden++; continue; }
                if (borrowed[i]->uid != uids[i]) changed_uid++;
                for (dir = 0; dir < 4; ++dir)
                    for (phase = 0; phase < 4; ++phase)
                        if (body_matches(borrowed[i], poses[i][dir][phase])) {
                            whole = 1;
                            if (i == 0 && dir == requested_dir) player_current = 1;
                        }
                if (!whole) wrong_identity++;
            }
            if (elapsed >= 4 && !player_current) late++;
            bodyspr_batch_end();
        }
    }
    portrait_cache_reset();
    for (i = 0; i < RESIDENTS; ++i) town_free(ids[i]);
    CHECK_MSG(hidden == 0 && wrong_identity == 0 && changed_uid == 0 && late == 0,
              "controlled player stride%d with eight moving residents: hidden=%d, partial/wrong identity=%d, changed borrowed UIDs=%d, late-facing frames=%d",
              stride_ticks, hidden, wrong_identity, changed_uid, late);
}

TEST(body_continuity_gba_player_running_preempts_background_job)
{
    controlled_player_keeps_facing_with_background_jobs(3);
}

TEST(body_continuity_gba_player_walking_preempts_background_job)
{
    controlled_player_keeps_facing_with_background_jobs(5);
}

static void ordinary_residents_share_direction_progress(int first_stride)
{
    enum { RESIDENTS = 8, FACING_DEADLINE = RESIDENTS * 4, OBSERVE_TICKS = 96 };
    static uint8_t poses[RESIDENTS][4][4][BODY_BYTES];
    const DoomoImage *borrowed[RESIDENTS];
    uint32_t uids[RESIDENTS];
    int ids[RESIDENTS], first_facing[RESIDENTS], i, dir, phase, t;
    int hidden = 0, wrong_identity = 0, changed_uid = 0, late = 0, regressed = 0;
    for (i = 0; i < RESIDENTS; ++i) {
        ids[i] = continuity_resident(11201u + (uint32_t)i * 107u);
        CHECK(ids[i] >= 0);
        first_facing[i] = -1;
        for (dir = 0; dir < 4; ++dir)
            for (phase = 0; phase < 4; ++phase)
                expected_body(ids[i], dir, phase, poses[i][dir][phase]);
    }
    portrait_cache_reset();
    portrait_cache_clock(1200, 0);
    bodyspr_lazy(0);
    for (i = 0; i < RESIDENTS; ++i)
        CHECK(bodyspr_image(ids[i], (i + 1) & 3, 0) != NULL);
    body_continuity_timing_reset();
    for (t = 0; t < OBSERVE_TICKS; ++t) {
        portrait_cache_clock((uint32_t)(1201 + t), 0);
        bodyspr_batch_begin();
        bodyspr_lazy(2);
        /* The real NPC list keeps its order across frames. The first NPC
         * must not claim every new stride job while later residents are
         * still waiting for their first pose in a changed direction. */
        for (i = 0; i < RESIDENTS; ++i) {
            int stride = i & 1 ? 8 - first_stride : first_stride;
            phase = ((t / stride) + i) & 3;
            borrowed[i] = bodyspr_image(ids[i], i & 3, phase);
            uids[i] = borrowed[i] ? borrowed[i]->uid : 0;
        }
        bodyspr_lazy(0);
        for (i = 0; i < RESIDENTS; ++i) {
            int whole = 0, current = 0;
            if (!borrowed[i]) { hidden++; continue; }
            if (borrowed[i]->uid != uids[i]) changed_uid++;
            for (dir = 0; dir < 4; ++dir)
                for (phase = 0; phase < 4; ++phase)
                    if (body_matches(borrowed[i], poses[i][dir][phase])) {
                        whole = 1;
                        if (dir == (i & 3)) current = 1;
                    }
            if (!whole) wrong_identity++;
            if (current && first_facing[i] < 0) first_facing[i] = t;
            if (!current && first_facing[i] >= 0) regressed++;
            if (!current && t >= FACING_DEADLINE) late++;
        }
        bodyspr_batch_end();
    }
    portrait_cache_reset();
    for (i = 0; i < RESIDENTS; ++i) town_free(ids[i]);
    CHECK_MSG(hidden == 0 && wrong_identity == 0 && changed_uid == 0 && late == 0 && regressed == 0,
              "eight ordinary NPCs, first stride%d: hidden=%d, partial/wrong identity=%d, changed UIDs=%d, late after32ticks=%d, facing regressions=%d; first-facing ticks=[%d,%d,%d,%d,%d,%d,%d,%d]",
              first_stride, hidden, wrong_identity, changed_uid, late, regressed,
              first_facing[0], first_facing[1], first_facing[2], first_facing[3],
              first_facing[4], first_facing[5], first_facing[6], first_facing[7]);
}

TEST(body_continuity_gba_npc_turns_progress_with_running_resident_first)
{
    ordinary_residents_share_direction_progress(3);
}

TEST(body_continuity_gba_npc_turns_progress_with_walking_resident_first)
{
    ordinary_residents_share_direction_progress(5);
}
#endif
