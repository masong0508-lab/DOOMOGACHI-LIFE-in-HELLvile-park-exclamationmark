/* test_concert_gfx.c - the concert stage draws the same pixels after its speed passes (SP6, G-K1 / P-K1;
 * owner: concert).
 *
 * The stage (concert_gfx.c) is drawn over a matrix of views: every genre (so every LED wall show), every stage
 * theme, the three acts and the four choir layouts, lights from dark to full, the curtain, beat / kick / snare /
 * onset flashes, pyro, confetti, cheers, encores, every song section, anonymous and real crowds, at 240x160 and
 * 320x240, each at three scene clocks. Every frame's FNV-1a is checked against core/tests/golden/
 * concert_frames.txt, which was recorded on the tree BEFORE the speed passes (7729ada) with
 * `tests --update-golden concert_stage_frames_match_the_golden`: a pass means every frame is still pixel for
 * pixel what it was. A changed line names the frame (resolution, genre, variant, tick). */
#include <stdio.h>
#include <stdlib.h>
#include "test.h"
#include "../src/concert_int.h"
#include "doomo/backdrop.h"

static uint32_t fb_hash(int w, int h)
{
    uint32_t hsh = 2166136261u;
    int i, n = w * h;
    for (i = 0; i < n; i++) hsh = (hsh ^ nat_fb[i]) * 16777619u;
    return hsh;
}

static uint32_t mix(uint32_t a, uint32_t b) { return doomo_hash32(a * 2654435761u ^ (b + 0x5157u)); }

/* view k of genre g: a spread of everything the stage looks at */
static void make_view(StageView *v, ConcertCast *cast, int g, int k, int res)
{
    static const int lights[6] = { 16, 0, 5, 12, 16, 9 };
    static const int curtains[6] = { 0, 256, 0, 90, 0, 0 };
    uint32_t r = mix((uint32_t)(g * 31 + k), (uint32_t)res);
    int i, mode = (g + k) % 3;
    memset(v, 0, sizeof(*v));
    concert_cast_make(cast, (g * 37 + k * 11 + 3) % 120, mode, 2 + (int)(r % 24u), (int)((r >> 5) % 4u));
    v->cast = cast;
    v->genre = g;
    v->stage = (g + k) % STAGE_COUNT;
    v->lights = lights[k % 6];
    v->curtain = curtains[k % 6];
    v->beat = (int)((r >> 8) % 8u);
    v->kick = (int)((r >> 11) % 7u);
    v->snare = (int)((r >> 14) % 7u);
    v->onset = (int)((r >> 17) % 7u);
    v->hype = (int)((r >> 20) % 101u);
    v->pyro = (k == 2 || k == 5) ? 3 + (int)((r >> 3) % 25u) : 0;
    v->confetti = (k & 1) ? 3 : 0;
    v->cheer = (k % 3 == 1) ? 6 : 0;
    v->encore = k == 4;
    v->sec = (int)((r >> 24) % (SEC_END + 1));
    v->singing = mix(r, 7u) & ((1u << cast->n) - 1u);
    for (i = 0; i < CROWD_MAX; i++) {
        uint32_t q = mix(r, (uint32_t)i);
        v->crowd[i] = (int16_t)((q & 7u) == 0 ? -1 : (int)(q % 200u));
    }
    v->ncrowd = res ? 18 : 15;
}

static void draw_frame(StageView *v, const StageLayout *L, uint32_t t, int g, int k)
{
    static const char *const lines[4] = { "Ate my heart", "~ \x8C ~", "Sing it Grimbert, sing it lo", "Hey" };
    v->t = t;
    portrait_cache_clock(t, 0);
    concert_draw_stage(v, L);
    concert_draw_performers(v, L);
    concert_draw_fx(v, L);
    concert_draw_crowd(v, L);
    concert_draw_curtain(v, L);
    concert_draw_lyric(L, lines[(g + k) & 3], (int)(t % 12u), (int)(t % 9u) - 1, concert_genres[g].edgy, t);
}

TEST(concert_stage_frames_match_the_golden)
{
    static ConcertCast cast;
    char path[512], line[160];
    FILE *f;
    int res, g, k, n = 0, bad = 0;
    uint32_t t;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    snprintf(path, sizeof(path), "%s/concert_frames.txt", test_golden_dir);
    f = fopen(path, test_update_golden ? "w" : "r");
    CHECK_MSG(f != NULL, "cannot open %s", path);
    if (test_update_golden)
        fprintf(f, "# concert stage frames (test_concert_gfx.c): res genre view tick fnv1a\n");
    for (res = 0; res < 2 && !bad; res++) {
        int w = res ? 320 : 240, h = res ? 240 : 160;
        nat_w = w; nat_h = h;
        portrait_cache_reset();
        for (g = 0; g < MUSIC_COUNT && !bad; g++)
            for (k = 0; k < 6 && !bad; k++) {
                StageView v;
                StageLayout L;
                make_view(&v, &cast, g, k, res);
                concert_layout(&L);
                for (t = 0; t < 3 && !bad; t++) {
                    uint32_t tick = 100u + (uint32_t)(g * 97 + k * 41) + t * 7u, hv;
                    memset(nat_fb, 0, (size_t)(w * h));
                    draw_frame(&v, &L, tick, g, k);
                    hv = fb_hash(w, h);
                    if (test_update_golden) {
                        fprintf(f, "%d %d %d %u %08x\n", res, g, k, (unsigned)tick, (unsigned)hv);
                    } else {
                        int rr, gg, kk;
                        unsigned tt, want;
                        do {
                            if (!fgets(line, sizeof(line), f)) { line[0] = 0; break; }
                        } while (line[0] == '#');
                        if (sscanf(line, "%d %d %d %u %x", &rr, &gg, &kk, &tt, &want) != 5 || rr != res ||
                            gg != g || kk != k || tt != tick) {
                            test_fail(__FILE__, __LINE__, "golden file out of step with the test");
                            bad = 1;
                        } else if (want != hv && !DOOMO_RES_SLOTS) {   /* LIVE=500: another cast */
                            char m[200];
                            snprintf(m, sizeof(m), "frame res %d genre %d view %d tick %u: %08x, golden %08x",
                                     res, g, k, (unsigned)tick, (unsigned)hv, want);
                            test_fail(__FILE__, __LINE__, m);
                            bad = 1;
                        }
                    }
                    n++;
                }
            }
    }
    fclose(f);
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    portrait_cache_clock(0, 0);
    CHECK(n == 2 * MUSIC_COUNT * 6 * 3 || bad);
}

/* Somebody who stands whole behind the curtain is not drawn: the picture under a curtain is the one of the show with
 * no curtain and the curtain put over it, at every width, for every genre, both resolutions. */
TEST(concert_curtain_hides_exactly_what_it_covers)
{
    static ConcertCast cast;
    static uint8_t want[320 * 240];
    int res, g, k, cur, bad = 0;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    for (res = 0; res < 2; res++) {
        int w = res ? 320 : 240, h = res ? 240 : 160;
        nat_w = w; nat_h = h;
        portrait_cache_reset();
        for (g = 0; g < MUSIC_COUNT && !bad; g += 2)
            for (k = 0; k < 6 && !bad; k++)
                for (cur = 8; cur < 256 && !bad; cur += 31) {
                    StageView v;
                    StageLayout L;
                    make_view(&v, &cast, g, k, res);
                    concert_layout(&L);
                    v.t = 100u + (uint32_t)(g * 97 + k * 41 + cur);
                    v.curtain = 0;
                    memset(nat_fb, 0, (size_t)(w * h));
                    concert_draw_performers(&v, &L);
                    concert_draw_crowd(&v, &L);
                    v.curtain = cur;
                    concert_draw_curtain(&v, &L);
                    memcpy(want, nat_fb, (size_t)(w * h));
                    memset(nat_fb, 0, (size_t)(w * h));
                    concert_draw_performers(&v, &L);
                    concert_draw_crowd(&v, &L);
                    concert_draw_curtain(&v, &L);
                    bad = memcmp(want, nat_fb, (size_t)(w * h)) != 0;
                    CHECK_MSG(!bad, "res %d genre %d view %d curtain %d", res, g, k, cur);
                }
    }
    nat_w = 240; nat_h = 160;
}

/* (G2-CO) The stage over a kept picture of its still parts (the GBA's baked backdrop; the native platform keeps
 * one when nat_stage_on is set) is the stage drawn whole, pixel for pixel: every theme (the Dreamland's clouds are
 * live parts), every genre's show, kicks on and off, the props at every phase, both resolutions. A part that moves
 * but is kept, or a still part drawn over something that moves, shows up as a differing frame. */
TEST(concert_kept_stage_equals_the_full_stage)
{
    static ConcertCast cast;
    static uint8_t want[320 * 240];
    int res, g, k, j, n = 0, kept = 0, bad = 0;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    for (res = 0; res < 2 && !bad; res++) {
        int w = res ? 320 : 240, h = res ? 240 : 160;
        nat_w = w; nat_h = h;
        portrait_cache_reset();
        for (g = 0; g < MUSIC_COUNT && !bad; g++)
            for (k = 0; k < 6 && !bad; k++) {
                StageView v;
                StageLayout L;
                make_view(&v, &cast, g, k, res);
                concert_layout(&L);
                for (j = 0; j < 12 && !bad; j++) {
                    uint32_t tick = 100u + (uint32_t)(g * 97 + k * 41 + j * 5), key;
                    v.kick = j % 7;
                    nat_stage_on = 0;
                    memset(nat_fb, 0, (size_t)(w * h));
                    draw_frame(&v, &L, tick, g, k);
                    memcpy(want, nat_fb, (size_t)(w * h));
                    nat_stage_on = 1;
                    nat_stage_buffers = 2;
                    memset(nat_fb, 0x5A, (size_t)(w * h));       /* whatever the page held before */
                    draw_frame(&v, &L, tick, g, k);
                    if (concert_stage_key(&v, &key)) kept++;
                    if (memcmp(want, nat_fb, (size_t)(w * h)) != 0) {
                        char m[200];
                        int q, x0 = w, y0 = h, x1 = -1, y1 = -1;
                        for (q = 0; q < w * h; q++)
                            if (want[q] != nat_fb[q]) {
                                x0 = DOOMO_MIN(x0, q % w); x1 = DOOMO_MAX(x1, q % w);
                                y0 = DOOMO_MIN(y0, q / w); y1 = DOOMO_MAX(y1, q / w);
                            }
                        snprintf(m, sizeof(m), "kept stage differs: res %d genre %d view %d stage %d tick %u kick %d "
                                 "in (%d,%d)-(%d,%d)", res, g, k, v.stage, (unsigned)tick, v.kick, x0, y0, x1, y1);
                        test_fail(__FILE__, __LINE__, m);
                        bad = 1;
                    }
                    n++;
                }
            }
    }
    nat_stage_on = 0;
    nat_stage_reset();
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    portrait_cache_clock(0, 0);
    CHECK(kept == n);
}

/* (G2-CO land) The Dreamland's clouds drift over the kept still picture (which has none): every cloud position
 * (840 ticks: one pixel every 3), both resolutions, the grid's and the bats' shows and a plain one, kicks on and off.
 * A cloud that reaches the wall frame or a speaker box makes the live pass draw those again over it; without that
 * the frame's and the speakers' pixels under a cloud differ. The ticks with such a cloud are counted. */
TEST(concert_dreamland_clouds_over_the_kept_stage)
{
    static ConcertCast cast;
    static uint8_t want[320 * 240];
    static const int shows[3] = { SHOW_GRID, SHOW_BATS, SHOW_HEARTS };
    int res, si, g, bad = 0, n = 0, near = 0;
    uint32_t t;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    concert_cast_make(&cast, 3, CMODE_SOLO, 1, 0);
    for (res = 0; res < 2 && !bad; res++) {
        int w = res ? 320 : 240, h = res ? 240 : 160;
        nat_w = w; nat_h = h;
        for (si = 0; si < 3 && !bad; si++) {
            StageView v;
            StageLayout L;
            for (g = 0; g < MUSIC_COUNT && concert_genres[g].show != shows[si]; g++) {}
            CHECK(g < MUSIC_COUNT);
            if (g >= MUSIC_COUNT) continue;
            memset(&v, 0, sizeof(v));
            v.cast = &cast;
            v.genre = g;
            v.stage = STAGE_DREAMLAND;
            v.lights = 16;
            v.sec = SEC_CHORUS1;
            concert_layout(&L);
            for (t = 0; t < 840 && !bad; t += 1u + (uint32_t)si) {
                int c;
                v.t = t;
                v.kick = (int)(t % 7u);
                nat_stage_on = 0;
                memset(nat_fb, 0, (size_t)(w * h));
                concert_draw_stage(&v, &L);
                memcpy(want, nat_fb, (size_t)(w * h));
                nat_stage_on = 1;
                nat_stage_buffers = 2;
                memset(nat_fb, 0x5A, (size_t)(w * h));
                concert_draw_stage(&v, &L);
                c = memcmp(want, nat_fb, (size_t)(w * h));
                if (c != 0) {
                    char m[160];
                    snprintf(m, sizeof(m), "Dreamland over its kept picture differs: res %d genre %d tick %u", res, g,
                             (unsigned)t);
                    test_fail(__FILE__, __LINE__, m);
                    bad = 1;
                }
                {
                    /* a cloud on the frame or a speaker this tick? (concert_gfx.c draw_clouds' boxes) */
                    int i, sw = L.big ? 26 : 18;
                    for (i = 0; i < 5; i++) {
                        int cxx = (i * 67 + (int)t / 3) % (L.w + 40) - 20;
                        int cyy = L.wall_y + 4 + (i * 23) % (L.floor_y - L.wall_y - 10);
                        if (cxx > L.wall_x - 8 && cxx < L.wall_x + L.wall_w + 8) continue;
                        if ((cxx + 13 > L.wall_x - 3 && cxx - 14 < L.wall_x + L.wall_w + 3 && cyy - 5 < L.wall_y + L.wall_h + 3) ||
                            (cyy + 7 > L.floor_y - 2 * sw && (cxx + 13 > 0 && cxx - 14 < L.wall_x - 2)) ||
                            (cyy + 7 > L.floor_y - 2 * sw && cxx + 13 > L.wall_x + L.wall_w + 2)) { near++; break; }
                    }
                }
                n++;
            }
        }
    }
    nat_stage_on = 0;
    nat_stage_reset();
    nat_w = 240; nat_h = 160;
    CHECK(n > 1000);
    CHECK(near > 100);
}

/* (G2-CO, CLITE_FLAMES) the GBA's flame wall in fewer, wider flames of taller bars: at most half the rects of
 * the full wall, a different picture, and nothing drawn outside the wall */
TEST(concert_lite_flames_draw_fewer_bars)
{
    static ConcertCast cast;
    static uint8_t full[240 * 160];
    int g, j, fl = -1, ok = 1;
    uint32_t nfull = 0, nlite = 0, nbase = 0;
    StageView v;
    StageLayout L;
    for (g = 0; g < MUSIC_COUNT; g++) if (concert_genres[g].show == SHOW_FLAMES) fl = g;
    CHECK(fl >= 0);
    if (fl < 0) return;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    make_view(&v, &cast, fl, 0, 0);
    v.lights = 16;
    v.stage = STAGE_DREAMLAND;                 /* drawn whole: every rect of the show is counted */
    concert_layout(&L);
    for (j = 0; j < 20; j++) {
        uint32_t c0;
        int q;
        v.t = 300u + (uint32_t)j * 3u;
        v.lite = 0;
        v.lights = 0;                          /* the rest of the stage: a dark wall, no lamps, no beams */
        c0 = nat_calls[NC_RECT];
        concert_draw_stage(&v, &L);
        nbase += nat_calls[NC_RECT] - c0;
        v.lights = 16;
        memset(nat_fb, 0, sizeof(full));
        c0 = nat_calls[NC_RECT];
        concert_draw_stage(&v, &L);
        nfull += nat_calls[NC_RECT] - c0;
        memcpy(full, nat_fb, sizeof(full));
        v.lite = CLITE_FLAMES;
        memset(nat_fb, 0, sizeof(full));
        c0 = nat_calls[NC_RECT];
        concert_draw_stage(&v, &L);
        nlite += nat_calls[NC_RECT] - c0;
        for (q = 0; q < 240 * 160; q++) {
            int x = q % 240, y = q / 240;
            if (full[q] != nat_fb[q] && (x < L.wall_x || x >= L.wall_x + L.wall_w || y < L.wall_y ||
                                         y >= L.wall_y + L.wall_h)) ok = 0;
        }
        if (memcmp(full, nat_fb, sizeof(full)) == 0) ok = 0;
    }
    CHECK(ok);
    nfull -= nbase;                            /* the show's rects (and the lamps', footlights' and beams', */
    nlite -= nbase;                            /* which are the same with and without the trade) */
    CHECK_MSG(nlite * 2 < nfull, "lite %u rects, full %u", (unsigned)nlite, (unsigned)nfull);
}

/* (G2-CO, the choir experiment) singers at a % of their size: each one is its chibi's nearest-neighbour copy at
 * that size (made once per picture), the frame changes, the same frame comes again from the kept copies, and a new
 * size makes them again; 100 % (or no buffer) is the full-size choir */
TEST(concert_choir_singers_drawn_smaller)
{
    static ConcertCast cast;
    static ConcertPictures pictures;
    static uint8_t full[240 * 160], small[240 * 160];
    static const int pcts[4] = { 85, 75, 66, 50 };
    StageView v;
    StageLayout L;
    int i, k, ok = 1;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    memset(&v, 0, sizeof(v));
    concert_cast_make(&cast, 3, CMODE_CHOIR, 12, CHOIR_RISERS);
    v.cast = &cast;
    v.t = 400;
    concert_layout(&L);
    memset(nat_fb, 0, sizeof(full));
    concert_draw_performers(&v, &L);
    memcpy(full, nat_fb, sizeof(full));
    v.choir_pct = 75;                                        /* no buffer: full size */
    memset(nat_fb, 0, sizeof(full));
    concert_draw_performers(&v, &L);
    CHECK(memcmp(full, nat_fb, sizeof(full)) == 0);
    v.pictures = &pictures;
    memset(&pictures, 0, sizeof(pictures));
    for (k = 0; k < 4; k++) {
        int w = (16 * pcts[k] + 50) / 100, h = (24 * pcts[k] + 50) / 100;
        v.choir_pct = pcts[k];
        memset(nat_fb, 0, sizeof(full));
        concert_draw_performers(&v, &L);
        memcpy(small, nat_fb, sizeof(small));
        if (memcmp(full, small, sizeof(full)) == 0) ok = 0;
        for (i = 0; i < cast.n; i++) {
            const DoomoImage *img = bodyspr_image(cast.ids[i], 0, 0);
            int x, y;
            if (!img || pictures.choir[i].w != w || pictures.choir[i].h != h) { ok = 0; continue; }
            for (y = 0; y < h; y++)
                for (x = 0; x < w; x++)
                    if (pictures.choir[i].pix[y * w + x] != img->pix[((2 * y + 1) * 24 / (2 * h)) * 16 + (2 * x + 1) * 16 / (2 * w)])
                        ok = 0;
        }
        memset(nat_fb, 0, sizeof(full));                    /* again, from the kept copies */
        concert_draw_performers(&v, &L);
        if (memcmp(small, nat_fb, sizeof(small)) != 0) ok = 0;
    }
    CHECK(ok);
    portrait_cache_reset();
}

/* (CLITE_SING) the choir from its packed pictures is the choir drawn part by part: 3 to 25 voices, the four layouts,
 * at the full size and smaller, singers bobbing, twice each (made, then kept); and the pictures really are packed */
TEST(concert_choir_packed_equals_the_plain_drawing)
{
    static ConcertCast cast;
    static ConcertPictures pictures;
    static uint8_t ref[240 * 160];
    StageView v;
    StageLayout L;
    int n, lay, k, i, bad = 0, packed = 0, all = 0;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    concert_layout(&L);
    for (n = 3; n <= 25; n += n < 12 ? 3 : 6)
        for (lay = 0; lay < 4; lay++) {
            concert_cast_make(&cast, 3, CMODE_CHOIR, n, lay);
            memset(&pictures, 0, sizeof(pictures));
            for (k = 0; k < 12; k++) {
                int pass;
                memset(&v, 0, sizeof(v));
                v.cast = &cast;
                v.t = 400u + (uint32_t)(k * 5);
                v.lights = 16;
                v.beat = k & 7;
                v.singing = 0x15A5A5Bu << (k & 3);
                v.choir_pct = n > 12 ? 85 : k >= 8 ? 75 : 100;
                v.pictures = &pictures;
                for (pass = 0; pass < 2; pass++) {
                    static ConcertPictures plain;
                    nat_fast2d = pass;
                    v.lite = pass ? CLITE_SING : 0;
                    v.pictures = pass ? &pictures : &plain;
                    memset(nat_fb, 7, sizeof(ref));
                    concert_draw_performers(&v, &L);
                    if (!pass) memcpy(ref, nat_fb, sizeof(ref));
                }
                if (memcmp(ref, nat_fb, sizeof(ref)) != 0) bad++;
                for (i = 0; i < cast.n; i++) { all++; packed += ((const uint8_t *)&pictures)[i * choir_packed_bytes(cast.n) + 4] == CHOIR_PACKED; }
            }
        }
    nat_fast2d = 0;
    CHECK_MSG(bad == 0, "%d frames differ", bad);
    CHECK_MSG(packed * 10 >= all * 8, "%d of %d singers packed", packed, all);
    portrait_cache_reset();
}

/* (CONCERT-30, CLITE_LEAD) the lead's figure and its shadow as one image is the same frame as the two blits: over
 * the solo and the band, every genre's stage, her pictures changing with the tick (talk, breath, wag), a figure
 * made again when its picture changes, and the baked copy really is drawn (the buffer holds her key) */
TEST(concert_lead_baked_with_shadow_equals_the_two_blits)
{
    static ConcertCast cast;
    static ConcertPictures pictures;
    static uint8_t ref[240 * 160];
    StageView v;
    StageLayout L;
    int m, k, ok = 1, baked = 0;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    concert_layout(&L);
    for (m = 0; m < 2; m++) {
        concert_cast_make(&cast, 3, m ? CMODE_BAND : CMODE_SOLO, 1, 0);
        memset(&pictures, 0, sizeof(pictures));
        for (k = 0; k < 40; k++) {
            memset(&v, 0, sizeof(v));
            v.cast = &cast;
            v.t = 400u + (uint32_t)k * 3u;
            v.genre = k % MUSIC_COUNT;
            v.stage = k % 5;
            v.lights = 16;
            v.lite = CLITE_LEAD;
            v.pictures = &pictures;
            memset(nat_fb, 0, sizeof(ref));
            concert_draw_performers(&v, &L);
            memcpy(ref, nat_fb, sizeof(ref));
            if (pictures.band.lead.key) baked++;
            v.pictures = NULL;                         /* no buffer: the two blits (CLITE_LEAD spells the GBA's shadow out) */
            memset(nat_fb, 0, sizeof(ref));
            concert_draw_performers(&v, &L);
            if (memcmp(ref, nat_fb, sizeof(ref)) != 0) ok = 0;
        }
    }
    CHECK(ok);
    CHECK(baked > 0);
    portrait_cache_reset();
}

/* Isolate the instruments from the lead. Cover all kick, snare and strum
 * combinations, key highlights, cache fills and hits, and every genre. */
TEST(concert_band_keeps_the_instruments)
{
    static ConcertPictures pictures;
    static uint8_t ref[240 * 160];
    ConcertCast cast;
    StageView v;
    StageLayout L;
    int genre, pose;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    portrait_cache_reset();
    nat_w = 240; nat_h = 160;
    concert_layout(&L);
    concert_cast_make(&cast, 12, CMODE_BAND, 5, 0);
    CHECK(cast.band[BAND_GUITAR] != CONCERT_NOBODY && cast.band[BAND_BASS] != CONCERT_NOBODY);
    cast.ids[0] = CONCERT_NOBODY;
    CHECK(cast.band[BAND_DRUMS] != CONCERT_NOBODY && cast.band[BAND_KEYS] != CONCERT_NOBODY);
    memset(&v, 0, sizeof(v));
    memset(&pictures, 0, sizeof(pictures));
    v.cast = &cast;
    for (genre = 0; genre < MUSIC_COUNT; genre++) {
        v.genre = genre;
        for (pose = 0; pose < 32; pose++) {
            uint32_t lines, images;
            v.kick = (pose & 1) ? 5 : 0;
            v.onset = (pose & 2) ? 5 : 0;
            v.snare = (pose & 4) ? 5 : 0;
            v.t = (uint32_t)pose * 4;
            v.beat = pose % 3;
            v.pictures = NULL;
            memset(nat_fb, 0x7e, sizeof(ref));
            concert_draw_performers(&v, &L);
            memcpy(ref, nat_fb, sizeof(ref));
            v.pictures = &pictures;
            memset(nat_fb, 0x7e, sizeof(ref));
            lines = nat_calls[NC_LINE];
            images = nat_calls[NC_IMAGE];
            concert_draw_performers(&v, &L);
            CHECK_MSG(memcmp(ref, nat_fb, sizeof(ref)) == 0, "genre %d pose %d", genre, pose);
            CHECK(nat_calls[NC_LINE] - lines == 4); /* live drumsticks and keyboard legs */
            CHECK(nat_calls[NC_IMAGE] - images == 8); /* four players and four instruments */
        }
    }
    portrait_cache_reset();
}

/* (G2-CO, CLITE_HALF) the LED wall, the lamps and the beams at 15 Hz: with a kept backdrop and kept rows (the native
 * platform emulates both), the first frame is drawn whole and from then on the rows down to the wall's foot are the
 * whole stage of tick tc (each picture on two frames in a row: tc = t, then t - 1); below them the stage is tick
 * t's, its beams tick tc's (exact for the themes without a prop phase, and for the Dreamland while its clouds stand
 * where they stood at tc; for the others the rows above are checked). Nothing is drawn below the kept rows into the
 * buffer; a lost buffer draws one frame whole and goes on; the notes show is drawn whole on every frame (the grid's
 * and the bats' lines, which leave the wall, are kept: the speakers below are drawn whole over them). */
static void ref_stage(const StageView *v, const StageLayout *L, uint32_t t, int beam_dt, uint8_t *out)
{
    StageView r = *v;
    r.lite &= ~CLITE_HALF;
    r.keep = NULL;
    r.t = t;
    r.beam_dt = beam_dt;
    memset(nat_fb, 0x33, (size_t)(L->w * L->h));
    concert_draw_stage(&r, L);
    memcpy(out, nat_fb, (size_t)(L->w * L->h));
}

TEST(concert_half_rate_wall_and_beams)
{
    static ConcertCast cast;
    static ConcertKeep K;
    static uint8_t ref[240 * 160], out[240 * 160];
    static const int stages[5] = { STAGE_GRAVEYARD, STAGE_DISCO_INFERNO, STAGE_SUGAR_BOWL, STAGE_HELLFIRE,
                                   STAGE_DREAMLAND };
    int g, si, j, bad = 0, kept = 0, R;
    StageView v;
    StageLayout L;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    nat_stage_on = 1;
    nat_stage_buffers = 2;
    nat_keep_on = 1;
    nat_keep_overflow = 0;
    concert_cast_make(&cast, 3, CMODE_SOLO, 1, 0);
    concert_layout(&L);
    R = L.wall_y + L.wall_h + 3;
    for (g = 0; g < MUSIC_COUNT && !bad; g++)
        for (si = 0; si < 5 && !bad; si++) {
            int show = concert_genres[g].show, whole_only = show == SHOW_NOTES;
            uint32_t t0 = 300u + (uint32_t)(g * 31 + si * 7) + (si == 4 ? 900u : 0u);   /* clouds on a speaker */
            memset(&v, 0, sizeof(v));
            memset(&K, 0, sizeof(K));
            v.cast = &cast;
            v.genre = g;
            v.stage = stages[si];
            v.lights = 16;
            v.kick = 3;
            v.sec = SEC_CHORUS1;
            v.lite = CLITE_HALF | CLITE_FLAMES;
            v.keep = &K;
            for (j = 0; j < 14 && !bad; j++) {
                uint32_t t = t0 + (uint32_t)j, tc = t;
                int lost = j == 9;
                if (lost) nat_keep_lose();                       /* tick t0 + 9: drawn whole, then as from t0 */
                if (!whole_only && j > 0 && j != 9) tc = ((j < 9 ? j : j - 9) & 1) ? t : t - 1u;
                v.t = t;
                memset(nat_fb, 0x5A, sizeof(out));
                concert_draw_stage(&v, &L);
                memcpy(out, nat_fb, sizeof(out));
                if (tc != t) kept++;
                ref_stage(&v, &L, tc, 0, ref);
                if (memcmp(out, ref, (size_t)(R * 240)) != 0) bad = 1;
                if (si < 2 || (si == 4 && t / 3u == tc / 3u)) {  /* no prop phase: the rows below are exact too */
                    ref_stage(&v, &L, t, (int)(t - tc), ref);
                    if (memcmp(out + R * 240, ref + R * 240, (size_t)((160 - R) * 240)) != 0) bad = 2;
                }
                if (bad) {
                    char m[160];
                    snprintf(m, sizeof(m), "half rate: genre %d stage %d tick %u (kept tick %u): %s differ", g,
                             v.stage, (unsigned)t, (unsigned)tc, bad == 1 ? "the kept rows" : "the rows below");
                    test_fail(__FILE__, __LINE__, m);
                }
            }
        }
    CHECK(nat_keep_overflow == 0);
    CHECK(kept > 100);
    nat_keep_on = 0;
    nat_stage_on = 0;
    nat_stage_reset();
    portrait_cache_reset();
    portrait_cache_clock(0, 0);
}

/* (G2-CO) the baker's keys are every key a view can ask for */
TEST(concert_stage_keys_cover_every_view)
{
    const DoomoBackdrop *f = NULL;
    uint32_t keys[64], key;
    int i, n, st, ok = 1;
    for (i = 0; i < backdrop_family_count(); i++)
        if (backdrop_family(i) && backdrop_family(i)->id == DOOMO_BACKDROP_CONCERT) f = backdrop_family(i);
    CHECK(f != NULL);
    if (!f) return;
    n = f->keys(keys, 64);
    CHECK(n == 31);
    for (st = 0; st < STAGE_COUNT; st++) {
        uint32_t t;
        for (t = 0; t < 200; t++) {
            StageView v;
            int found = 0;
            memset(&v, 0, sizeof(v));
            v.stage = st;
            v.t = t * 7919u;
            if (!concert_stage_key(&v, &key)) { ok = 0; continue; }
            for (i = 0; i < n; i++) if (keys[i] == key) found = 1;
            if (!found) ok = 0;
        }
    }
    CHECK(ok);
}

/* the LED wall's wave stepper (concert_gfx.c ws_*) gives ui_wave's value at every step: periods from 1 to 400,
 * steps smaller and larger than the period, amplitudes the shows use and beyond, long runs from many starts */
int concert_wave_step_check(int arg, int period, int step, int n, int amp);
TEST(concert_wave_step_equals_ui_wave)
{
    static const int periods[] = { 1, 7, 40, 45, 60, 64, 90, 120, 260, 400 };
    static const int steps[] = { 0, 1, 3, 6, 12, 23, 40, 41, 397, 400, 1000 };
    unsigned pi, si;
    int amp, start;
    for (pi = 0; pi < sizeof(periods) / sizeof(periods[0]); pi++)
        for (si = 0; si < sizeof(steps) / sizeof(steps[0]); si++)
            for (amp = 1; amp <= 12; amp += (amp < 4 ? 1 : 4))
                for (start = 0; start < 5000; start += 977) {
                    int bad = concert_wave_step_check(start, periods[pi], steps[si], 600, amp);
                    CHECK_MSG(bad < 0, "period %d step %d amp %d from %d: step %d differs", periods[pi], steps[si],
                              amp, start, bad);
                }
    CHECK(concert_wave_step_check(1234567, 120, 12, 2000, 3) < 0);
}

/* the stage's division-free helpers: x % 3 and x % 6 by folding (every 32-bit value of many bit-pattern classes and a
 * long pseudo-random run), and the quotient stepper against num / den */
uint32_t concert_mod3(uint32_t x);
uint32_t concert_mod6(uint32_t x);
int concert_div_step_check(int num, int den, int step, int n);
TEST(concert_mod3_mod6_and_div_step_equal_division)
{
    uint32_t x, r = 12345u;
    int b, i, den, step;
    for (x = 0; x < 200000u; x++) {
        CHECK_EQ_U(concert_mod3(x), x % 3u);
        CHECK_EQ_U(concert_mod6(x), x % 6u);
    }
    for (b = 0; b < 32; b++)
        for (i = -300; i <= 300; i++) {
            x = (1u << b) + (uint32_t)i;
            CHECK_EQ_U(concert_mod3(x), x % 3u);
            CHECK_EQ_U(concert_mod6(x), x % 6u);
            x = ~x;
            CHECK_EQ_U(concert_mod3(x), x % 3u);
            CHECK_EQ_U(concert_mod6(x), x % 6u);
        }
    for (i = 0; i < 2000000; i++) {
        r = r * 1664525u + 1013904223u;
        CHECK_EQ_U(concert_mod3(r), r % 3u);
        CHECK_EQ_U(concert_mod6(r), r % 6u);
    }
    for (den = 1; den <= 40; den++)
        for (step = 0; step <= 700; step += 7)
            CHECK_MSG(concert_div_step_check(den * 3 + step, den, step, 300) < 0, "den %d step %d", den, step);
    CHECK(concert_div_step_check(240, 18, 480, 9) < 0);
    CHECK(concert_div_step_check(320, 14, 640, 7) < 0);
}

/* concert_confetti (also the dreams' and the results') against its pre-SP6 body, verbatim but for the name: every
 * piece's rect over many boxes, clocks (incl. the far ones that take the old path) and piece counts */
static uint32_t old_hash2(uint32_t a, uint32_t b) { return doomo_hash32(a * 2654435761u ^ (b + 0x9E37u)); }
static void old_confetti(int x0, int y0, int w, int h, uint32_t t, int n, int fall)
{
    static const uint8_t cols[6] = { PAINT_BUBBLEGUM, PAINT_LEMON, PAINT_SKY, PAINT_MINT,
                                     PAINT_LAVENDER, PAINT_TANGERINE };
    int i;
    if (w <= 0 || h <= 0) return;
    for (i = 0; i < n; i++) {
        uint32_t r = old_hash2((uint32_t)i, 77u);
        int x = x0 + (int)(r % (uint32_t)w) + ui_wave((int)(t + (uint32_t)i * 7u), 40, 3);
        int y = y0 + (int)(((r >> 8) % (uint32_t)h + (uint32_t)(fall ? t * (1 + (r >> 20) % 3) : 0)) %
                           (uint32_t)h);
        int ph = (int)((t / 3 + r) & 3);
        uint8_t c = PAL_PAINT(cols[(r >> 4) % 6], 2 - (ph & 1));
        if (ph == 0) plat_rect(x, y, 2, 2, c);
        else if (ph == 1) plat_rect(x, y, 3, 1, c);
        else if (ph == 2) plat_rect(x, y, 1, 2, c);
        else plat_rect(x, y, 2, 1, c);
    }
}

TEST(concert_confetti_equals_the_old_confetti)
{
    static uint8_t a[240 * 160];
    static const uint32_t far[] = { 0x1FFFFFF0u, 0x20000000u, 0x7FFFFF00u, 0x80000005u, 0xFFFFFFF0u };
    int k, fall;
    nat_w = 240; nat_h = 160;
    for (k = 0; k < 400; k++)
        for (fall = 0; fall < 2; fall++) {
            int x0 = (k * 7) % 40 - 8, y0 = (k * 3) % 30 - 5, w = 1 + (k * 37) % 240, h = 1 + (k * 53) % 160;
            int n = (k % 7) * 10;
            uint32_t t = k < 395 ? (uint32_t)(k * 131) : far[k - 395];
            memset(nat_fb, 0, sizeof(a));
            concert_confetti(x0, y0, w, h, t, n, fall);
            memcpy(a, nat_fb, sizeof(a));
            memset(nat_fb, 0, sizeof(a));
            old_confetti(x0, y0, w, h, t, n, fall);
            CHECK_MSG(memcmp(a, nat_fb, sizeof(a)) == 0, "box %d,%d %dx%d t %u n %d fall %d", x0, y0, w, h,
                      (unsigned)t, n, fall);
        }
}

/* Check the names actually painted by the setup controls. Drawing the expected
 * resident and role over the lineup must leave every framebuffer pixel alone. */
static void lineup_frames(uint32_t buttons, int ticks)
{
    while (ticks-- > 0) {
        plat_begin_frame();
        doomo_frame(buttons);
        plat_end_frame();
    }
}

static void lineup_tap(uint32_t button)
{
    lineup_frames(button, 1);
    lineup_frames(0, 2);
}

TEST(concert_lineup_lists_the_cast_and_voice_assignments)
{
    static uint8_t before[320 * 240];
    static const char *const parts[] = { "Lead vocals", "Guitar", "Bass", "Drums", "Keys" };
    static const char *const voices[] = { "Soprano", "Alto", "Tenor", "Bass" };
    const UiStyle *st = ui_style(WIN_CREAM);
    ConcertCast cast;
    int res, choir, sec, i;
    for (res = 0; res < 2; res++) {
        int x = res ? 14 : 5, y = res ? 29 : 18, w, pitch = res ? 34 : 24;
        nat_w = res ? 320 : 240;
        nat_h = res ? 240 : 160;
        w = nat_w - 2 * x;
        town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
        sim_init();
        for (choir = 0; choir < 2; choir++) {
            int lead = choir ? 77 : 13, count = 0;
            scene_set(&SCENE_CONCERT, (choir ? CONCERT_ARG_CHOIR : CONCERT_ARG_BAND) - lead);
            lineup_frames(0, 20);
            if (choir) {
                for (i = 0; i < 3; i++) lineup_tap(BTN_UP);
                lineup_frames(BTN_RIGHT, 100);
                lineup_frames(0, 2);
            }
            concert_cast_make(&cast, lead, choir ? CMODE_CHOIR : CMODE_BAND, 25, CHOIR_RISERS);
            lineup_tap(BTN_SELECT);
            for (sec = 0; sec < (choir ? SECTION_COUNT : 1); sec++) {
                int n = 0;
                memcpy(before, nat_fb, (size_t)(nat_w * nat_h));
                if (choir) ui_text_center(nat_w / 2, y + 6, voices[sec], st->text);
                for (i = 0; i < (choir ? cast.n : BAND_COUNT + 1); i++) {
                    int id, tx, ty;
                    const char *role;
                    if (choir && cast.section[i] != sec) continue;
                    id = choir ? (int)cast.ids[i] : i == 0 ? lead : (int)cast.band[i - 1];
                    role = choir ? (id == lead ? "Lead" : NULL) : parts[i];
                    tx = x + 7 + (n % 2) * ((w - 12) / 2) + 19;
                    ty = y + (res ? 33 : 23) + (n / 2) * pitch;
                    ui_text(tx, ty + (role ? 2 : 8), concert_name(id), st->text);
                    if (role) ui_text(tx, ty + 13, role, st->text_dim);
                    n++;
                }
                CHECK_MSG(!memcmp(before, nat_fb, (size_t)(nat_w * nat_h)), "res %d choir %d section %d", res, choir, sec);
                count += n;
                if (choir) lineup_tap(BTN_RIGHT);
            }
            CHECK_EQ(count, choir ? 25 : 5);
            lineup_tap(BTN_B);
            if (choir) {
                /* Both singers in a duet are sopranos. Browsing either way
                 * must stay on that page, skipping all three empty sections. */
                size_t page = (size_t)(y + 6) * nat_w;
                size_t bytes = (size_t)(nat_w * nat_h) - page;
                lineup_frames(BTN_LEFT, 150);
                lineup_frames(0, 2);
                lineup_tap(BTN_SELECT);
                memcpy(before, nat_fb + page, bytes);
                ui_text_center(nat_w / 2, y + 6, voices[0], st->text);
                CHECK(!memcmp(before, nat_fb + page, bytes));
                lineup_tap(BTN_RIGHT);
                CHECK(!memcmp(before, nat_fb + page, bytes));
                lineup_tap(BTN_LEFT);
                CHECK(!memcmp(before, nat_fb + page, bytes));
                lineup_tap(BTN_B);
            }
        }
    }
    nat_w = 240; nat_h = 160;
}

TEST(concert_band_name_choice_reaches_the_playbill)
{
    uint8_t lineup[240 * 8], bill[240 * 8];
    int roll, i;
    nat_w = 240; nat_h = 160;
    for (roll = 0; roll < 2; roll++) {
        town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
        sim_init();
        scene_set(&SCENE_CONCERT, CONCERT_ARG_BAND - 42);
        lineup_frames(0, 20);
        /* From Start, move past Song to the band's Name row. */
        for (i = 0; i < 2; i++) lineup_tap(BTN_UP);
        lineup_tap(roll ? BTN_RIGHT : 0);
        lineup_tap(BTN_SELECT);
        if (!roll) memcpy(lineup, nat_fb + 24 * nat_w, sizeof(lineup));
        else CHECK(memcmp(lineup, nat_fb + 24 * nat_w, sizeof(lineup)) != 0);
        lineup_tap(BTN_A);
        if (!roll) memcpy(bill, nat_fb + 71 * nat_w, sizeof(bill));
        else CHECK(memcmp(bill, nat_fb + 71 * nat_w, sizeof(bill)) != 0);
    }
}

/* (the concerts at 30) the Dreamland cloud's masks are ui_fill_ellipse's pixels */
extern const uint16_t concert_cloud_mask[2][2][12];
TEST(concert_cloud_masks_equal_the_ellipses)
{
    int c, k, r, i, bad = 0;
    nat_w = 240; nat_h = 160;
    for (c = 0; c < 2; c++) {
        memset(nat_fb, 0, 240 * 160);
        if (c) ui_fill_ellipse(100 + 14 - 6, 50 + 5 + 2, 8, 4, 9);
        else ui_fill_ellipse(100 + 14, 50 + 5, 12, 5, 9);
        for (k = 0; k < 2; k++)
            for (r = 0; r < 12; r++) {
                uint32_t m = 0;
                for (i = 0; i < 16; i++) if (nat_fb[(50 + r) * 240 + 100 + k * 16 + i]) m |= 1u << i;
                if (m != concert_cloud_mask[c][k][r]) {
                    printf("      cloud [%d][%d][%d] is 0x%04X\n", c, k, r, (unsigned)m);
                    bad++;
                }
            }
    }
    CHECK(bad == 0);
}

/* (the concerts at 30) the faster forms of what the show draws are the same pixels: the disco floor as copied lines,
 * the clouds and the back rows as masks, the confetti from its kept numbers; CLITE_SING's parts on and off, over every
 * genre and stage and many ticks */
TEST(concert_kept_parts_equal_the_plain_drawing)
{
    static ConcertCast cast;
    static ConcertParts parts;
    static uint8_t ref[240 * 160];
    StageView v;
    StageLayout L;
    int k, i, st, bad = 0;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    portrait_cache_reset();
    concert_layout(&L);
    concert_cast_make(&cast, 3, CMODE_SOLO, 1, 0);
    memset(&parts, 0, sizeof(parts));
    for (st = 0; st < STAGE_COUNT; st++)
        for (k = 0; k < 60; k++) {
            int pass;
            memset(&v, 0, sizeof(v));
            v.cast = &cast;
            v.t = 300u + (uint32_t)k * 7u;
            v.genre = k % MUSIC_COUNT;
            v.stage = st;
            v.lights = 16;
            v.hype = 60;
            v.beat = k & 7;
            v.confetti = 3;
            v.ncrowd = 15;
            for (i = 0; i < 15; i++) v.crowd[i] = (int16_t)(20 + i * 5);
            for (pass = 0; pass < 2; pass++) {
                nat_fast2d = pass;
                v.parts = pass ? &parts : NULL;
                memset(nat_fb, 0, sizeof(ref));
                concert_draw_stage(&v, &L);
                concert_draw_fx(&v, &L);
                concert_draw_crowd(&v, &L);
                if (!pass) memcpy(ref, nat_fb, sizeof(ref));
            }
            if (memcmp(ref, nat_fb, sizeof(ref)) != 0) bad++;
        }
    nat_fast2d = 0;
    CHECK_MSG(bad == 0, "%d frames differ", bad);
    CHECK(parts.conf_ok && parts.sil_id[0]);
    portrait_cache_reset();
}

/* (CLITE_SING) every phase of the lead ends up kept (with room for all of them), is the figure of that phase with its
 * shadow, and no picture is made again after that */
TEST(concert_lead_sings_in_kept_pictures)
{
    static ConcertCast cast;
    static ConcertPictures pictures;
    static ConcertSing sing;
    static LeadBake more[SING_MORE];
    static uint8_t got[240 * 160];
    StageView v;
    StageLayout L;
    int id, k, bad = 0, packed = 0;
    uint32_t tick = 1000;
    town_new(TOWN_FREEPLAY, 777, TOWN_POP_PREMADE);
    sim_init();
    nat_w = 240; nat_h = 160;
    concert_layout(&L);
    for (id = 1; id < 40; id += 3) {
        uint8_t keys[1 + SING_MORE];
        portrait_cache_reset();
        concert_cast_make(&cast, id, CMODE_SOLO, 1, 0);
        memset(&pictures, 0, sizeof(pictures));
        memset(&sing, 0, sizeof(sing));
        sing.more = more;
        memset(&v, 0, sizeof(v));
        v.cast = &cast;
        v.stage = STAGE_SUGAR_BOWL;
        v.lite = CLITE_LEAD | CLITE_SING;
        v.pictures = &pictures;
        v.sing = &sing;
        for (k = 0; k < 400 && !concert_sing_prepare(&v); k++) portrait_cache_clock(tick++, 4);
        CHECK_MSG(concert_sing_prepare(&v), "resident %d: not all kept", id);
        memcpy(keys, sing.key, sizeof(keys));
        for (k = 0; k <= SING_MORE; k++) packed += (k ? more[k - 1].w : pictures.band.lead.w) == LEAD_PACKED;
        for (k = 0; k < 110; k++) {
            int ph, exact = 0, b;
            const DoomoImage *img = NULL;
            v.t = 440u + (uint32_t)k;
            memset(nat_fb, 0, sizeof(got));
            nat_fast2d = k & 1;                        /* the platform's rows and the core's own pixels */
            concert_draw_performers(&v, &L);
            nat_fast2d = 0;
            memcpy(got, nat_fb, sizeof(got));
            ph = k % 110 >= 106 ? FIGURE_SING_BLINK :
                 (((v.t >> 2) & 1u) ? FIGURE_SING_TALK : 0) |
                 (((v.t >> (figure_wags(town_res(id)) ? 3 : 5)) & 1u) ? FIGURE_SING_SLOW : 0);
            for (b = 0; b < 400 && !exact; b++) {
                img = figure_image_sing(town_res(id), town_res(id)->status, EXPR_TALK, ph, &exact);
                portrait_cache_clock(tick++, 4);
            }
            CHECK(exact && img);
            /* the same frame by hand: her picture where the kept one stands (the row of its first pixel says where) */
            {
                int x0 = 120 - FIGURE_W / 2, y0, x, y, ok = 0;
                for (y0 = 0; y0 + FIGURE_H < 160 && !ok; y0++) {
                    ok = 1;
                    for (y = 0; y < FIGURE_H && ok; y++)
                        for (x = 0; x < 34 && ok; x++) {     /* (left of the microphone stand) */
                            uint8_t p = img->pix[y * FIGURE_W + x];
                            uint8_t s = x && y ? img->pix[(y - 1) * FIGURE_W + x - 1] : 0;
                            uint8_t want = p ? p : s ? PAL_BLACK : 0;
                            if (got[(y0 + y) * 240 + x0 + x] != want) ok = 0;
                        }
                }
                if (!ok) bad++;
            }
        }
        CHECK(memcmp(keys, sing.key, sizeof(keys)) == 0);
    }
    CHECK_MSG(bad == 0, "%d ticks show another picture", bad);
    CHECK(packed > 0);
    portrait_cache_reset();
}

/* (the concerts at 30) the hills' table is ui_wave */
extern const int8_t concert_hill[100];
TEST(concert_hills_equal_ui_wave)
{
    int i, bad = 0;
    for (i = 0; i < 100; i++)
        if (concert_hill[i] != ui_wave(12 * i, 400, 4)) { printf("      hill[%d] is %d\n", i, ui_wave(12 * i, 400, 4)); bad++; }
    CHECK(bad == 0);
}

/* (the concerts at 30) the pyro's and the speakers' discs are ui_fill_circle's pixels */
extern const uint16_t concert_disc[8][15];
TEST(concert_discs_equal_the_circles)
{
    int r, y, x, bad = 0;
    nat_w = 240; nat_h = 160;
    for (r = 1; r <= 7; r++) {
        memset(nat_fb, 0, 240 * 160);
        ui_fill_circle(107, 60, r, 9);
        for (y = 0; y < 2 * r + 1; y++) {
            uint32_t m = 0;
            for (x = 0; x < 16; x++) if (nat_fb[(60 - r + y) * 240 + 100 + x]) m |= 1u << x;
            if (m != concert_disc[r][y]) { printf("      disc[%d][%d] is 0x%04X\n", r, y, (unsigned)m); bad++; }
        }
    }
    CHECK(bad == 0);
}

/* (the concerts at 30) the curtain's kept valance is its shapes' pixels, at every opening */
TEST(concert_valance_equals_the_shapes)
{
    static uint8_t ref[240 * 160];
    StageView v;
    StageLayout L;
    int cu, bad = 0, x, y;
    nat_w = 240; nat_h = 160;
    concert_layout(&L);
    for (cu = 256; cu > 0; cu -= 37) {
        memset(&v, 0, sizeof(v));
        v.curtain = cu;
        nat_fast2d = 0;
        memset(nat_fb, 200, sizeof(ref));
        concert_draw_curtain(&v, &L);
        memcpy(ref, nat_fb, sizeof(ref));
        nat_fast2d = 1;
        memset(nat_fb, 200, sizeof(ref));
        concert_draw_curtain(&v, &L);
        if (memcmp(ref, nat_fb, sizeof(ref)) != 0) bad++;
    }
    nat_fast2d = 0;
    if (bad) {                                      /* the table, for concert_gfx.c (nothing behind the valance) */
        memset(nat_fb, 0, sizeof(ref));
        v.curtain = 4;
        concert_draw_curtain(&v, &L);
        for (y = 0; y < 13; y++)
            for (x = 60; x < 120; x += 4) {
                const uint8_t *p = nat_fb + y * 240 + x;
                printf("VAL 0x%02X%02X%02X%02X\n", p[3], p[2], p[1], p[0]);
            }
    }
    CHECK(bad == 0);
}
