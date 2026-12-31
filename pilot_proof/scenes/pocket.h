/* pocket.h - the Mayor's waistcoat pocket, seen close (screen pixels). SC26: the end of a sparkler looks out of it and
 * is pushed down. SC53: a grey page, folded twice, goes in beside it. SC54: the sparkler comes out. dy = how far the
 * whole waistcoat is pressed down just now, pat 0..1 = a pat on the shut flap. Order: pk_cloth, then pk_back + what is
 * in the pocket (cut it off below PK_CUT) + pk_front, or pk_shut; then pk_coat; the wing comes last. */
#ifndef POCKET_H
#define POCKET_H
#include "story_props.h"
#define PK_X 78.0f
#define PK_Y 92.0f
#define PK_CUT(dy) ((int)(PK_Y + (dy)) + 3)
static inline void pk_cloth(float dy) {
    const uint8_t ink = SP_INK, gold = PAL_PAINT(PAINT_HONEY, 1), gd = PAL_PAINT(PAINT_CARAMEL, 0); wd_cam(TW / 2.0f, TH / 2.0f, 1);
    tk_rect(0, 0, TW, TH, PAL_WHITE); wd_quad(168, -4, 250, -4, 250, 170, 176, 170, PAL_GRAY_L, 0); wd_line(119, -4, 121, 170, 1, PAL_GRAY_L); wd_line(153, -4, 155, 170, 1, PAL_GRAY_L);
    for (int k = 0; k < 3; k++) { float y = 34 + k * 54 + 0.4f * dy; wd_blob_ol(137, y, 9, 9, 0, gold, ink, WB_OUT | WB_SHADE); wd_blob_ol(137, y, 5.6f, 5.6f, 0, gold, gd, 0); wd_blob(134.5f, y - 3, 2, 1.6f, 0, PAL_WHITE, 0); wd_line(135, y + 1, 139.5f, y + 1.6f, 1, gd); }
}
static inline void pk_seams(float dy) {
    const float px = PK_X, py = PK_Y + dy; wd_line(px - 25, py + 6, px - 22, py + 52, 1, PAL_GRAY); wd_line(px - 22, py + 52, px + 18, py + 52, 1, PAL_GRAY); wd_line(px + 18, py + 52, px + 24, py + 2, 1, PAL_GRAY);
}
static inline void pk_back(float dy) { const float px = PK_X, py = PK_Y + dy; pk_seams(dy); wd_quad(px - 25, py + 1, px + 23, py - 3, px + 19, py - 14, px - 19, py - 11, PAL_GRAY_L, SP_INK); }
static inline void pk_front(float dy) {
    const float px = PK_X, py = PK_Y + dy; wd_quad(px - 24, py + 6, px + 23, py + 3, px + 18, py + 51, px - 21, py + 51, PAL_WHITE, 0); wd_line(px - 25, py + 6, px - 22, py + 52, 1, PAL_GRAY); wd_line(px + 18, py + 52, px + 24, py + 2, 1, PAL_GRAY);
    wd_quad(px - 26, py, px + 24, py - 4, px + 24, py + 10, px - 25, py + 14, PAL_WHITE, SP_INK); wd_line(px - 23, py + 10.5f, px + 21.5f, py + 7, 1, PAL_GRAY_L);
}
static inline void pk_shut(float dy, float pat) {
    const float px = PK_X, py = PK_Y + dy; pk_seams(dy); wd_quad(px - 27, py - 1, px + 25, py - 5, px + 21, py + 15, px - 21, py + 19, PAL_WHITE, SP_INK); wd_line(px - 20.5f, py + 15.5f, px + 18.5f, py + 12, 1, PAL_GRAY_L); wd_blob_ol(px, py + 10, 3.6f, 3.6f, 0, PAL_PAINT(PAINT_HONEY, 1), SP_INK, WB_OUT); wd_blob(px - 1, py + 9, 1, 1, 0, PAL_WHITE, 0);
    for (int q = -1; q <= 1; q += 2) wd_line(px + q * 13, py + 24, px + q * (15 + 4 * pat), py + 34, 1, PAL_GRAY);
}
static inline void pk_coat(void) {                                       /* the coat, open over it, and the bow */
    const uint8_t ink = SP_INK, teal = PAL_PAINT(PAINT_TEAL, 1), td = PAL_PAINT(PAINT_TEAL, 0), tl = PAL_PAINT(PAINT_TEAL, 2);
    for (int q = 0; q < 2; q++) {
        float x0 = q ? 192 : 44, x1 = q ? 214 : 22, o = q ? 260 : -20, w = q ? 17 : -17; wd_quad(x0, -4, o, -4, o, 170, x1, 170, teal, ink); wd_quad(x0, -4, x0 + w, -4, x1 + w, 170, x1, 170, tl, ink); wd_line(x0 + w * 1.7f, -4, x1 + w * 1.7f, 170, 1, td); wd_line(q ? 250 : 0, 40, q ? 226 : 6, 90, 6, td);
    }
    for (int q = -1; q <= 1; q += 2) wd_tri(137, -3, 137 + q * 52, -22, 137 + q * 50, 14, PAL_PAINT(PAINT_MAGENTA, 0));
    for (int q = -1; q <= 1; q += 2) wd_tri(137, -4, 137 + q * 44, -20, 137 + q * 43, 8, PAL_PAINT(PAINT_MAGENTA, 1));
    wd_blob_ol(137, -4, 13, 13, 0, PAL_PAINT(PAINT_MAGENTA, 2), ink, WB_OUT);
}
#endif
