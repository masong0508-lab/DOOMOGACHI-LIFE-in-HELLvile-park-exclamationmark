/* Exercise the real image cache on the host. The GPU records the image ID
 * at each upload address so a hit must point to the right tile after eviction. */
#include <assert.h>
#include <stdio.h>
#include "ps1.h"

uint16_t g_pal15[256];
static uint8_t font[FONT_LAST - FONT_FIRST + 1][5];
static uint32_t uploaded[256][1024];
static uint32_t uid, uploads, failed_uploads, boot_hash = 2166136261u;
static int fail_next;

const uint8_t (*core_font(void))[5] { return font; }
size_t gfx_free_bytes(void) { return PRIM_BYTES; }
const uint8_t *packart_resolve(const uint8_t *p) { return p; }

void gfx_upload_now(int x, int y, int w, int h, const void *data)
{
    const uint16_t *pixels = data;
    (void)x;
    (void)y;
    for (int i = 0; i < w * h; i++)
        boot_hash = (boot_hash ^ pixels[i]) * 16777619u;
}

int gfx_upload_tile(int x, int y, int sw, int th, const uint8_t *src, int stride, int tw, int step)
{
    (void)sw;
    (void)th;
    (void)src;
    (void)stride;
    (void)tw;
    (void)step;
    if (fail_next) {
        fail_next = 0;
        failed_uploads++;
        return 0;
    }
    uploaded[y - VR_IMG_Y][x] = uid;
    uploads++;
    return 1;
}

static int draw(uint32_t id, unsigned size)
{
    static const uint8_t pixels[64 * 64];
    DoomoImage img = { size, size, pixels, id };
    TexRef t;
    uid = id;
    if (!vram_image(&img, 0, 0, &t)) {
        assert(!t.ok);
        return 0;
    }
    assert(t.ok);
    assert(uploaded[t.v][(t.tpage & 15) * 64 + t.u / 2] == id);
    return 1;
}

int main(void)
{
    uint32_t rng = 1;
    for (int i = 0; i < 256; i++)
        g_pal15[i] = i ? (uint16_t)(i | 0x8000) : 0;
    for (unsigned i = 0; i < sizeof(font) / sizeof(font[0]); i++)
        for (unsigned x = 0; x < 5; x++)
            font[i][x] = (uint8_t)(17 * i + x);

    vram_init();
    /* All 384 entries fit one page. It stays pinned until next frame. */
    for (int i = 1; i <= 384; i++)
        assert(draw(i, 1));
    assert(!draw(385, 1));
    for (int i = 1; i <= 384; i++)
        assert(draw(i, 1));
    assert(uploads == 384);
    vram_frame();
    assert(draw(385, 1));
    /* A failed upload leaves a tombstone and retries on the next request. */
    fail_next = 1;
    assert(!draw(386, 1));
    assert(draw(386, 1));

    /* Repeated page evictions leave stale entries among live collision chains.
     * Vary tile size and revisit IDs across frames, including failed uploads. */
    for (int frame = 0; frame < 500; frame++) {
        vram_frame();
        fail_next = frame % 7 == 0;
        for (int item = 0; item < 70; item++) {
            uint32_t id;
            rng = rng * 1664525u + 1013904223u;
            id = 1000 + (rng >> 16) % 900;
            draw(id, id % 19 == 0 ? 64 : (id % 7) + 1);
        }
    }
    printf("vram_cache: boot %08x, %u uploads, %u failed uploads\n",
           (unsigned)boot_hash, (unsigned)uploads, (unsigned)failed_uploads);
    return 0;
}
