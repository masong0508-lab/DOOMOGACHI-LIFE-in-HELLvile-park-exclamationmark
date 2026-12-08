/* test_toast_geometry.c - toast geometry is a single measurement and the
 * overlap query covers every pixel, without disabling clear HUD rows. */
#include "test.h"

static uint8_t backdrop[NAT_MAX_W * NAT_MAX_H];

static void size_at(int w, int h)
{
    NatOptions o;
    memset(&o, 0, sizeof(o));
    o.w = w; o.h = h; o.seed = 4242; o.quiet = 1; o.save_dir = test_tmp_dir;
    nat_init(&o);
    nat_panel_cache = 0;
    nat_panel_reset();
}

static uint32_t hash_bytes(uint32_t h, const void *data, int n)
{
    const uint8_t *p = (const uint8_t *)data;
    while (n-- > 0) h = (h ^ *p++) * 16777619u;
    return h;
}

/* Original entrance/hold/exit equations, independent of ui.c's helper. */
static int reference_x(int t, int w, int show)
{
    int home = nat_w - w - 4;
    if (t < 9) return home + (9 - t) * (9 - t) * (nat_w - home) / 81 - (t >= 6 ? 2 : 0);
    if (t < 9 + show) return home;
    return home + (t - 9 - show) * (t - 9 - show) * (nat_w - home) / 64;
}

static int outside_unchanged(int x, int y, int w, int h)
{
    int row;
    int x0 = DOOMO_CLAMP(x, 0, nat_w), x1 = DOOMO_CLAMP(x + w, 0, nat_w);
    int y0 = DOOMO_CLAMP(y, 0, nat_h), y1 = DOOMO_CLAMP(y + h, 0, nat_h);
    if (memcmp(nat_fb, backdrop, (size_t)(y0 * nat_w))) return 0;
    if (memcmp(nat_fb + y1 * nat_w, backdrop + y1 * nat_w, (size_t)((nat_h - y1) * nat_w))) return 0;
    for (row = y0; row < y1; row++) {
        if (memcmp(nat_fb + row * nat_w, backdrop + row * nat_w, (size_t)x0)) return 0;
        if (memcmp(nat_fb + row * nat_w + x1, backdrop + row * nat_w + x1, (size_t)(nat_w - x1))) return 0;
    }
    return 1;
}

TEST(toast_geometry_preserves_animation_and_all_drawn_pixels)
{
    static const int sizes[][2] = { { 64, 64 }, { 240, 160 }, { 320, 240 }, { 640, 480 } };
    static const char buttons[] = { 'P', 'r', 'e', 's', 's', ' ', ICON_BTN_A, ' ', 'o', 'r', ' ', ICON_BTN_B, 0 };
    static const char *const messages[] = {
        "Saved", buttons,
        "A much longer feedback line that scrolls inside its pill"
    };
    uint32_t pixels = 2166136261u;
    int sz, skin, msg, frames = 0, cases = 0;
    for (sz = 0; sz < DOOMO_COUNTOF(sizes); sz++) {
        size_at(sizes[sz][0], sizes[sz][1]);
        for (skin = 0; skin < WSKIN_COUNT; skin++) {
            int lane = skin % 4 == 0 ? 0 : skin % 4 == 1 ? 4 : skin % 4 == 2 ? 29 : nat_h - UI_TOAST_H;
            opt_set(OPT_WINDOW_SKIN, skin);
            opt_set(OPT_FONT_STYLE, skin % 3);
            opt_set(OPT_UI_BOUNCE, (skin / 3) % 3);
            opt_set(OPT_LANGUAGE, skin % LANG_COUNT);
            for (msg = 0; msg < DOOMO_COUNTOF(messages); msg++) {
                int tw, width, overflow, show, duration, t, i, queued = skin & 1;
                ui_toast_clear();
                ui_toast(messages[msg]);
                if (queued) ui_toast("Second");
                tw = ui_text_width(ui_toast_text(0));
                width = DOOMO_MIN(tw + 22, nat_w - 8);
                overflow = DOOMO_MAX(tw - (width - 22), 0);
                show = overflow ? 75 + 14 + overflow : queued ? 48 : 75;
                duration = 9 + show + 8;
                for (i = 0; i < nat_w * nat_h; i++) backdrop[i] = (uint8_t)(16 + (i * 7 + i / nat_w * 13) % 200);
                for (t = 0; t < duration; t++) {
                    int x, y, w, h, steady = t >= 9 && t < 9 + show && (!overflow || t - 9 - 14 >= overflow);
                    int expected_x = reference_x(t, width, show), y0, y1;
                    CHECK_EQ(ui_toast_steady() != 0, steady);
                    ui_toast_lane(lane);
                    plat_begin_frame();
                    memcpy(nat_fb, backdrop, (size_t)(nat_w * nat_h));
                    ui_toast_draw();
                    plat_end_frame();
                    CHECK(ui_toast_last_rect(&x, &y, &w, &h));
                    CHECK_EQ(x, expected_x);
                    CHECK_EQ(y, lane);
                    CHECK_EQ(w, width + 2);
                    CHECK_EQ(h, UI_TOAST_H);
                    CHECK_MSG(outside_unchanged(x, y - 1, w, 18),
                              "%dx%d skin %d font %d message %d frame %d escaped %d,%d %dx18",
                              nat_w, nat_h, skin, skin % 3, msg, t, x, y - 1, w);
                    /* Outside pixels were checked above. Hash the complete touched
                     * band and geometry for the old/new optimization comparison. */
                    y0 = DOOMO_MAX(y - 1, 0); y1 = DOOMO_MIN(y + 17, nat_h);
                    pixels = hash_bytes(pixels, nat_fb + y0 * nat_w, (y1 - y0) * nat_w);
                    pixels = hash_bytes(pixels, &x, sizeof(x));
                    pixels = hash_bytes(pixels, &steady, sizeof(steady));
                    frames++;
                }
                CHECK_EQ(ui_toast_pending(), queued);
                cases++;
            }
        }
    }
    printf("    toast geometry: %d cases / %d full animation frames, pixel+geometry hash %08x\n", cases, frames, pixels);
    opt_set(OPT_LANGUAGE, LANG_EN);
    ui_toast_clear();
    size_at(240, 160);
}

TEST(toast_overlap_guard_keeps_clear_hud_rows)
{
    int t, checked = 0;
    size_at(240, 160);
    ui_toast_clear();
    ui_toast("A much longer feedback line that scrolls inside its pill");
    for (t = 0; t < 100; t++) {
        int x, y, w, h;
        ui_toast_lane(29); /* story: the 26 px HUD ends before this lane */
        CHECK_MSG(!ui_toast_over(3, 3, 168, 23), "frame %d: a clear objective row was disabled", t);
        CHECK_MSG(!ui_toast_over(177, 3, 60, 23), "frame %d: a clear clock row was disabled", t);
        CHECK(!ui_toast_over(0, 0, nat_w, 28));       /* ends just before the sparkle's top row */
        CHECK(!ui_toast_over(0, 46, nat_w, 30));      /* starts after the final shadow row */
        if (t >= 9) CHECK(ui_toast_over(0, 28, nat_w, 18));
        plat_begin_frame(); ui_toast_draw(); plat_end_frame();
        CHECK(ui_toast_last_rect(&x, &y, &w, &h));
        CHECK_EQ(y, 29);
        if (x < nat_w) checked++;
    }
    CHECK(checked > 90);
    ui_toast_clear();
}

TEST(toast_overlap_guard_covers_multiline_input)
{
    int t, row, x;
    uint8_t touched[160];
    size_at(240, 160);
    opt_set(OPT_FONT_STYLE, 2);
    ui_toast_clear();
    ui_toast("First\nSecond\nThird\nFourth");
    memset(backdrop, PAL_WHITE, 240 * 160);
    for (t = 0; t < 92; t++) {
        ui_toast_lane(29);
        for (row = 0; row < nat_h; row++) touched[row] = (uint8_t)ui_toast_over(0, row, nat_w, 1);
        plat_begin_frame();
        memcpy(nat_fb, backdrop, 240 * 160);
        ui_toast_draw();
        plat_end_frame();
        for (row = 0; row < nat_h; row++)
            for (x = 0; x < nat_w; x++)
                CHECK_MSG(nat_fb[row * nat_w + x] == backdrop[row * nat_w + x] || touched[row],
                          "frame %d: multiline toast changed an unguarded pixel %d,%d", t, x, row);
    }
    ui_toast_clear();
}
