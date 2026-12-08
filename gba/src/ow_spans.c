/* Exact daylight copies of static art. The generated row bounds trim only
 * transparent pixels; their high bit permits an opaque bulk row copy.
 * The caller loads OVL_OW and supplies full-screen, unscaled, unflipped
 * identity-colour art. Other overworld cases retain ow_sprite. */
#include "ow_int.h"
#include "iwram_ovl.h"
#include "video_int.h"
#include "sprite_shades.h"
#include "doomo/sprites.h"
#include "doomo/palette.h"

DOOMO_STATIC_ASSERT(offsetof(OwSpanJob, q) == 24 && offsetof(OwSpanJob, bounds) == 88,
                    ow_span_job_layout);

/* Padded ROM variants have the same image dimensions and row bounds as
 * the original art, but an explicit source stride. The public helpers
 * keep the original image contract for fallback and clipping. */
static IWRAM_OW_CODE void raw_spans(const DoomoImage *img, int x, int y,
                                   const uint8_t *bounds, const uint8_t *src, int stride)
{
    int sy, sy1;
    OwSpanJob j;
    sy = DOOMO_MAX(0, -y);
    sy1 = DOOMO_MIN((int)img->h, SCREEN_H - y);
    if (sy >= sy1 || x >= SCREEN_W || x + img->w <= 0) return;
    j.dst = gba_back + (y + sy) * (SCREEN_W / 2);
    j.src = src + sy * stride;
    j.x = x;
    j.rows = sy1 - sy;
    j.stride = stride;
    /* The raw batch uses phase as a row-loop selector. A wholly visible
     * image needs no horizontal clamp on each row. Its generated bounds
     * are halfword aligned; retain byte loads for arbitrary caller data. */
    j.phase = (uint32_t)(x >= 0 && x + img->w <= SCREEN_W &&
                         !((uintptr_t)bounds & 1u));
    j.bounds = bounds + sy * 2;
    ow_raw_span_rows(&j);
}

IWRAM_OW_CODE
void ow_sprite_spans(const DoomoImage *img, int x, int y, const uint8_t *bounds)
{
    const uint8_t *pixels = NULL;
    if (!img || !img->pix || !img->w || !img->h) return;
    if (!bounds || img->w > DOOMO_ART_ROW_END_MASK) { vid_blit(x, y, img, 1, 0, 0); return; }
    /* This entry always means identity colour. Do not let a dormant or
     * unrelated post-effect turn its optional ROM lookup into a tint. */
    if (!owf.night && !owf.tint_level)
        pixels = gba_sprite_shades_pixels(img, doomo_art_colormap[15], x, y);
    raw_spans(img, x, y, bounds, pixels ? pixels : img->pix,
              pixels ? ((img->w + ((unsigned)x & 3u) + 3u) & ~3u) : img->w);
}

/* Compose the screen's four colour classes once. The ARM batch walks
 * all row bounds without rebuilding a one-row job for every scanline. */
IWRAM_OW_CODE
void ow_sprite_spans_lit(const DoomoImage *img, int x, int y, const uint8_t *bounds,
                         const uint8_t *cm)
{
    int sy, sy1, k;
    const uint8_t *lc[4];
    OwSpanJob j;
    if (!img || !img->pix || !img->w || !img->h) return;
    if (!bounds || img->w > DOOMO_ART_ROW_END_MASK) { ow_sprite(img, x, y, 1, 0, cm); return; }
    sy = DOOMO_MAX(0, -y);
    sy1 = DOOMO_MIN((int)img->h, SCREEN_H - y);
    if (sy >= sy1 || x >= SCREEN_W || x + img->w <= 0) return;
    {
        const uint8_t *pixels = gba_sprite_shades_pixels(img, cm, x, y);
        if (pixels) {
            raw_spans(img, x, y, bounds, pixels,
                      (img->w + ((unsigned)x & 3u) + 3u) & ~3u);
            return;
        }
    }
    if (owf.luts) owf_sprite_luts(cm, lc);
    else lc[0] = lc[1] = lc[2] = lc[3] = cm;
    j.dst = gba_back + (y + sy) * (SCREEN_W / 2);
    j.src = img->pix + sy * img->w;
    j.x = x;
    j.rows = sy1 - sy;
    j.stride = img->w;
    j.phase = (uint32_t)(y + sy) & 3u;
    j.bounds = bounds + sy * 2;
    for (k = 0; k < 16; k++) (&j.q[0][0])[k] = lc[owf.cls[k]];
    ow_span_rows(&j);
}
