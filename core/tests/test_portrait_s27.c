/* test_portrait_s27.c - S2-7 (docs/SPEED_WAVE2.md): the credits parade's body path.
 *
 * - bodyspr_lazy(3) (every platform): a body the cache lacks is drawn by the job slot over ticks, never at once;
 *   meanwhile it is NULL (not drawn), at most one new body is finished a tick, and each one, once there, is the
 *   same picture as a body drawn at once;
 * - the look-hash memo keeps working when a tick asks for more bodies than it has slots (the parade asks for
 *   ~46): every picture is still the right one. */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/portrait.h"
#include "doomo/look_pool.h"
#include "doomo/look_fields.h"

#define N_LAZY 4
#define N_MANY 60

static uint32_t fnv(const uint8_t *p, int n)
{
    uint32_t h = 2166136261u;
    int i;
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}

static int new_resident(uint32_t seed, int hell)
{
    DoomoResident *r;
    int id = town_alloc(hell ? DISTRICT_HELLVILE : DISTRICT_HILLVILE);
    if (id < 0) return id;
    r = town_res(id);
    if (hell) resident_generate_hellborn(r, seed);
    else resident_generate(r, seed);
    r->status = RES_ALIVE;
    portrait_invalidate(id);
    return id;
}

static uint32_t at_once(int id, int dir, int frame)
{
    const DoomoImage *img;
    portrait_cache_reset();
    portrait_cache_clock(0, 0);
    img = bodyspr_image(id, dir, frame);
    return img ? fnv(img->pix, img->w * img->h) : 0;
}

TEST(s27_lazy3_draws_one_body_at_a_time_and_exactly)
{
    int ids[N_LAZY], i, t, done_at[N_LAZY];
    uint32_t want[N_LAZY];
    for (i = 0; i < N_LAZY; i++) {
        ids[i] = new_resident(900u + (uint32_t)i * 77u, i & 1);
        CHECK(ids[i] >= 0);
        want[i] = at_once(ids[i], 2, 0);
        CHECK(want[i] != 0);
        done_at[i] = -1;
    }
    portrait_cache_reset();
    portrait_cache_standin(4);
    for (t = 0; t < 60; t++) {
        int fresh = 0;
        portrait_cache_clock((uint32_t)t, 1);               /* one layer group's worth of slices a tick */
        bodyspr_lazy(3);
        for (i = 0; i < N_LAZY; i++) {
            const DoomoImage *img = bodyspr_image(ids[i], 2, 0);
            if (!img) {
                CHECK_MSG(done_at[i] < 0, "body %d vanished at tick %d", i, t);
                continue;
            }
            CHECK_MSG(fnv(img->pix, img->w * img->h) == want[i], "body %d differs from one drawn at once", i);
            if (done_at[i] < 0) { done_at[i] = t; fresh++; }
        }
        bodyspr_lazy(0);
        CHECK_MSG(fresh <= 1, "%d new bodies in tick %d", fresh, t);
    }
    for (i = 0; i < N_LAZY; i++) {
        CHECK_MSG(done_at[i] >= 1, "body %d was drawn at once (tick %d)", i, done_at[i]);
        /* each job is due like a stand-in's (PC_STANDIN ticks), one after the other */
        CHECK_MSG(done_at[i] <= 6 * (i + 1), "body %d only came at tick %d", i, done_at[i]);
    }
    /* the modes 1 / 2 stay the GBA's: on native they are no-ops (drawn at once) */
    portrait_cache_reset();
    portrait_cache_clock(100, 1);
    bodyspr_lazy(1);
    CHECK(bodyspr_image(ids[0], 1, 1) != NULL);
    bodyspr_lazy(0);
    portrait_cache_reset();
    for (i = 0; i < N_LAZY; i++) town_free(ids[i]);
}

TEST(s27_memo_with_more_bodies_than_slots_gives_the_right_pictures)
{
    static uint32_t want[N_MANY];
    int ids[N_MANY], i, t, n = 0;
    for (i = 0; i < N_MANY; i++) {
        ids[i] = new_resident(5000u + (uint32_t)i * 13u, i % 3 == 0);
        if (ids[i] < 0) break;
        n++;
    }
    CHECK(n >= 50);
    for (i = 0; i < n; i++) want[i] = at_once(ids[i], 0, 0);
    portrait_cache_reset();
    for (t = 0; t < 3; t++) {                               /* the same 50+ a tick: the memo is full every tick */
        portrait_cache_clock((uint32_t)(200 + t), 0);
        for (i = 0; i < n; i++) {
            const DoomoImage *img = bodyspr_image(ids[i], 0, 0);
            CHECK(img != NULL);
            if (img) CHECK_MSG(fnv(img->pix, img->w * img->h) == want[i], "tick %d body %d", t, i);
        }
    }
    /* a look edit is still seen (the memo compares the genes of every body it serves) */
    {
        DoomoResident *r = town_res(ids[0]);
        const DoomoImage *img;
        uint32_t before = want[0];
        resident_generate(r, 999999u);
        r->status = RES_ALIVE;
        portrait_cache_clock(300, 0);
        img = bodyspr_image(ids[0], 0, 0);
        CHECK(img != NULL && fnv(img->pix, img->w * img->h) == at_once(ids[0], 0, 0));
        CHECK(at_once(ids[0], 0, 0) != before);
    }
    portrait_cache_reset();
    for (i = 0; i < n; i++) town_free(ids[i]);
}

static void edit_pending_body(int id, int kind)
{
    static const uint8_t run[] = { DF_BLUSH2, 3, DF_GLASSES2, 2 };
    DoomoResident *r = town_res(id);
    switch (kind) {
    case 0: RES_SET_LOOK(r, GF_SKIN, (RES_LOOK(r, GF_SKIN) + 7) % PAL_PAINT_COUNT); break;
    case 1: RES_SET_SPECIES(r, (RES_SPECIES(r) + 1) % SPECIES_COUNT); break;
    case 2: RES_SET_STAGE(r, LIFE_CHILD); break;
    case 3: r->status = RES_GHOST; break;
    case 4: CHECK(look_pool_put(id, RUN_DEEP, run, sizeof run)); break;
    case 5: doomo_town.day++; break;
    }
}

/* Deferring look reconstruction must still decode the current inputs when a
 * pending body needs a replacement job. Compare with the uncached painter,
 * including an age change while the previous facing is only partly drawn. */
TEST(s27_pending_body_edits_match_the_uncached_painter)
{
    uint8_t want[BODYSPR_W * BODYSPR_H];
    int id = new_resident(900u, 1), kind;
    DoomoResident original;
    CHECK(id >= 0);
    original = *town_res(id);
    for (kind = 0; kind < 6; kind++) {
        DoomoResident edited;
        DoomoLook raw, aged;
        DoomoDeep deep;
        const DoomoImage *im;
        uint32_t day = doomo_town.day, before;
        int t, saw_current = 0;
        *town_res(id) = original;
        look_pool_drop(id);
        edit_pending_body(id, kind);
        edited = *town_res(id);
        res_get_look(&edited, &raw);
        look_for_stage(&raw, RES_STAGE(&edited), &aged);
        look_resolve_mask(&edited, id, LV_CHIBI, &deep);
        bodyspr_render_deep(&aged, &deep, edited.status, 1, 2, want);

        *town_res(id) = original;
        look_pool_drop(id);
        doomo_town.day = day;
        portrait_cache_reset();
        portrait_cache_clock(100, 1);
        bodyspr_lazy(0);
        im = bodyspr_image(id, 0, 0);
        CHECK(im != NULL);
        before = fnv(im->pix, im->w * im->h);
        bodyspr_lazy(3);
        im = bodyspr_image(id, 1, 2);
        CHECK(im != NULL && fnv(im->pix, im->w * im->h) == before);
        CHECK(portrait_job_on());
        edit_pending_body(id, kind);
        for (t = 101; t < 125; t++) {
            int repeat;
            portrait_cache_clock((uint32_t)t, 1);
            for (repeat = 0; repeat < 4; repeat++) {
                im = bodyspr_image(id, 1, 2);
                if (!im) continue;
                if (!memcmp(im->pix, want, sizeof want)) saw_current = 1;
                else CHECK_MSG(kind == 5 && !saw_current && fnv(im->pix, sizeof want) == before,
                               "edit %d showed stale or partial body pixels at tick %d", kind, t);
            }
        }
        CHECK_MSG(saw_current && im && !memcmp(im->pix, want, sizeof want),
                  "edit %d never showed the current body", kind);
        CHECK(memcmp(town_res(id), &edited, sizeof edited) == 0);
        CHECK(!portrait_job_on());
        bodyspr_lazy(0);
    }
    look_pool_drop(id);
    portrait_cache_reset();
    town_free(id);
}

/* Dec 22: bodyspr_still (the credits) gives the very answers of the full lookup, tick for tick: the same body or
 * NULL, the same pixels, with sliced jobs (mode 3) and more bodies than the memo holds; a look edit with
 * portrait_invalidate inside the spell is still seen. */
#define N_STILL 56
static uint32_t still_run(const int *ids, int n, int still, uint32_t *log, int cap)
{
    int t, i, k = 0;
    uint32_t h = 2166136261u;
    portrait_cache_reset();
    bodyspr_still(still);
    for (t = 0; t < 40; t++) {
        portrait_cache_clock((uint32_t)(400 + t), 1);
        bodyspr_batch_begin();
        bodyspr_lazy(t < 20 ? 3 : 0);
        for (i = 0; i < n; i++) {
            int id = ids[(i + t / 4) % n];          /* the window slides, as ranks march on */
            const DoomoImage *img = (i % 5 == 4 && t > 8) ? NULL : bodyspr_image(id, (i % 7) ? 2 : 0, 0);
            uint32_t v = img ? fnv(img->pix, img->w * img->h) : 0;
            if (k < cap) log[k++] = v;
            h = h * 16777619u ^ v;
        }
        bodyspr_lazy(0);
        bodyspr_batch_end();
    }
    bodyspr_still(0);
    return h;
}

TEST(dec22_still_town_lookups_match_the_full_lookup)
{
    static uint32_t a[N_STILL * 40], b[N_STILL * 40];
    int ids[N_STILL], i, n = 0;
    for (i = 0; i < N_STILL; i++) {
        ids[i] = new_resident(7000u + (uint32_t)i * 29u, i & 1);
        if (ids[i] < 0) break;
        n++;
    }
    CHECK(n >= 48);
    CHECK(still_run(ids, n, 0, a, N_STILL * 40) == still_run(ids, n, 1, b, N_STILL * 40));
    for (i = 0; i < n * 40; i++) CHECK_MSG(a[i] == b[i], "ask %d differs", i);
    /* an edit inside the spell, as the game makes it (portrait_invalidate), shows */
    {
        DoomoResident *r = town_res(ids[0]);
        const DoomoImage *img;
        portrait_cache_reset();
        bodyspr_still(1);
        portrait_cache_clock(500, 0);
        CHECK(bodyspr_image(ids[0], 2, 0) != NULL);
        portrait_cache_clock(501, 0);
        CHECK(bodyspr_image(ids[0], 2, 0) != NULL);
        resident_generate(r, 4242u);
        r->status = RES_ALIVE;
        portrait_invalidate(ids[0]);
        portrait_cache_clock(502, 0);
        img = bodyspr_image(ids[0], 2, 0);
        bodyspr_still(0);
        CHECK(img != NULL);
        if (img) CHECK(fnv(img->pix, img->w * img->h) == at_once(ids[0], 2, 0));
    }
    /* an edit made before the spell (no portrait_invalidate) is seen by the spell's first ask */
    {
        DoomoResident *r = town_res(ids[1]);
        const DoomoImage *img;
        portrait_cache_reset();
        portrait_cache_clock(600, 0);
        CHECK(bodyspr_image(ids[1], 2, 0) != NULL);
        portrait_cache_clock(601, 0);
        CHECK(bodyspr_image(ids[1], 2, 0) != NULL);
        resident_generate(r, 5151u);
        r->status = RES_ALIVE;
        bodyspr_still(1);
        portrait_cache_clock(602, 0);
        img = bodyspr_image(ids[1], 2, 0);
        bodyspr_still(0);
        CHECK(img != NULL);
        if (img) CHECK(fnv(img->pix, img->w * img->h) == at_once(ids[1], 2, 0));
    }
    portrait_cache_reset();
    for (i = 0; i < n; i++) town_free(ids[i]);
}
