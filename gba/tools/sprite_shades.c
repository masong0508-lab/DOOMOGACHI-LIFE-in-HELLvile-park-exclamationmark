/* sprite_shades.c - build exact static-prop light/night/tint variants.
 *
 * cc -O2 -std=c99 -Wall -Wextra -Werror -Icore/include -Igba/src \
 *   gba/tools/sprite_shades.c core/gen/art_data.c -o sprite_shades
 * sprite_shades OUTPUT.bin
 *
 * The scalar composition follows ow_sprite: colormap, night tint, then view
 * tint, with the same screen-space Bayer threshold. A variant that could
 * turn an opaque source pixel into zero is not emitted: the renderer falls
 * back to its mapped path, which can write an opaque palette index zero.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "doomo/sprites.h"
#include "sprite_shades_format.h"

enum { HASH_BUCKETS = 65536, KIND_PIXELS = 1, KIND_PHASES, KIND_STATE,
       KIND_MIRROR_ROWS, KIND_MIRROR_INDEX };
typedef struct Entry {
    uint64_t hash;
    uint32_t offset, length, next;
    unsigned kind;
} Entry;

static const uint8_t bayer[16] = {
    0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5
};
static uint8_t *blob, *wanted;
static uint32_t used, frames, heads[HASH_BUCKETS];
static Entry *entries;
static uint32_t nentry, entry_cap;
static uint32_t pixel_buffers, phase_tables, state_tables;
static uint64_t logical_pixels, padded_pixels, stored_pixels;

static void die(const char *message)
{
    fprintf(stderr, "sprite_shades: %s\n", message);
    exit(1);
}

static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static uint32_t reserve(uint32_t size)
{
    uint32_t aligned = (size + 3u) & ~3u, offset = used;
    if (size > GBA_SPRITE_SHADES_MAX_BYTES || aligned > GBA_SPRITE_SHADES_MAX_BYTES - used)
        die("blob exceeds the 16 MiB limit; no output written");
    used += aligned;
    return offset;
}

/* Compare complete buffers after hashing, including length and data kind.
 * Offsets, rather than pointers, remain stable as the entry array grows. */
static uint32_t intern(const uint8_t *data, uint32_t size, unsigned kind)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    uint32_t i, bucket, offset;
    for (i = 0; i < size; i++) hash = (hash ^ data[i]) * UINT64_C(1099511628211);
    hash = (hash ^ size) * UINT64_C(1099511628211);
    hash = (hash ^ kind) * UINT64_C(1099511628211);
    bucket = (uint32_t)hash & (HASH_BUCKETS - 1u);
    for (i = heads[bucket]; i != UINT32_MAX; i = entries[i].next) {
        const Entry *entry = &entries[i];
        if (entry->hash == hash && entry->length == size && entry->kind == kind &&
            memcmp(blob + entry->offset, data, size) == 0)
            return entry->offset;
    }
    if (nentry == entry_cap) {
        uint32_t next_cap = entry_cap ? entry_cap * 2u : 1024u;
        Entry *next = (Entry *)realloc(entries, (size_t)next_cap * sizeof(*next));
        if (!next) die("cannot allocate deduplication entries");
        entries = next;
        entry_cap = next_cap;
    }
    offset = reserve(size);
    memcpy(blob + offset, data, size);
    entries[nentry].hash = hash;
    entries[nentry].offset = offset;
    entries[nentry].length = size;
    entries[nentry].kind = kind;
    entries[nentry].next = heads[bucket];
    heads[bucket] = nentry++;
    if (kind == KIND_PIXELS) { pixel_buffers++; stored_pixels += size; }
    else if (kind == KIND_PHASES) phase_tables++;
    else if (kind == KIND_STATE) state_tables++;
    return offset;
}

static uint32_t state_key(int level, int night, int tint, int tl)
{
    if (level < 0 || level >= DOOMO_LIGHT_LEVELS || night < 0 || night > 16 ||
        (night & 1) || tint < 0 || tint >= TINT_COUNT || tl < 0 || tl > 8)
        die("invalid requested state");
    return (uint32_t)(((level * 9 + night / 2) * TINT_COUNT + tint) * 9 + tl);
}

static void want_state(int level, int night, int tint, int tl, int first, int last)
{
    uint32_t key = state_key(level, night, tint, tl);
    int spr;
    for (spr = first; spr <= last; spr++) {
        const DoomoArtSprite *art = &doomo_art_spr[spr];
        uint32_t i;
        if ((uint32_t)art->first + art->frames > frames) die("sprite frame range exceeds frame count");
        for (i = 0; i < art->frames; i++) wanted[(size_t)key * frames + art->first + i] = 1;
    }
}

static void want_day(int day, int tint, int tl, int first, int last)
{
    int level = 5 + day * 10 / 15, night = day < 8 ? (8 - day) * 2 : 0;
    want_state(level, night, tint, tl, first, last);
    want_state(15, night, tint, tl, first, last); /* fullbright props keep post-tints */
}

static void coverage(void)
{
    int day, tl;
    for (day = 4; day <= 15; day++) want_day(day, TINT_NONE, 0, SPR_TREE, SPR_PET);
    for (tl = 2; tl <= 3; tl++) {
        int enemy;
        uint32_t key = state_key(14, 0, TINT_RED, tl);
        want_state(12, 0, TINT_RED, tl, SPR_TREE, SPR_PET);
        want_state(15, 0, TINT_RED, tl, SPR_TREE, SPR_PET);
        /* The invasion's two walking demons carry +2 light over the
         * level-12 props. Their measured level-14 states otherwise use
         * the mapped raster on every frame of the red pulse. */
        for (enemy = 0; enemy < 2; enemy++) {
            const DoomoArtSprite *art = &doomo_art_spr[enemy ? SPR_PUFF_DEMON : SPR_IMPLING];
            if (art->frames <= DFRAME_WALK1 || (uint32_t)art->first + DFRAME_WALK1 >= frames)
                die("walking demon frame range exceeds generated art");
            wanted[(size_t)key * frames + art->first + DFRAME_WALK0] = 1;
            wanted[(size_t)key * frames + art->first + DFRAME_WALK1] = 1;
        }
    }
    for (day = 7; day <= 13; day++) want_day(day, TINT_PURPLE, 4, SPR_TREE, SPR_PET);
    for (day = 4; day <= 15; day++) for (tl = 1; tl <= 8; tl++) {
        want_day(day, TINT_PURPLE, tl, SPR_TREE, SPR_TREE);
        want_day(day, TINT_PURPLE, tl, SPR_LAMP, SPR_LAMP);
    }
}

/* Prove the complete phase set safe before storing any of its buffers. This
 * preserves source transparency even if a future palette uses index zero as
 * an opaque mapped colour. Such frames deliberately keep a zero table entry. */
static int colour_phases(uint8_t *out, const DoomoImage *img, int level, int night, int tint, int tl)
{
    uint32_t phase, x, y, capacity = (((uint32_t)img->w + 6u) & ~3u) * img->h;
    memset(out, 0, (size_t)capacity * GBA_SPRITE_SHADES_PHASE_COUNT);
    for (phase = 0; phase < GBA_SPRITE_SHADES_PHASE_COUNT; phase++) {
        uint32_t pad = phase & 3u, stride = ((uint32_t)img->w + pad + 3u) & ~3u;
        for (y = 0; y < img->h; y++) for (x = 0; x < img->w; x++) {
            uint32_t p = y * img->w + x;
            uint8_t src = img->pix[p], c = 0;
            if (src) {
                int threshold = bayer[(((y + (phase >> 2)) & 3u) << 2) | ((x + phase) & 3u)];
                c = doomo_art_colormap[level][src];
                if (threshold < night) c = doomo_art_tintmap[TINT_NIGHT][c];
                if (threshold < tl) c = doomo_art_tintmap[tint][c];
                if (!c) return 0;
            }
            out[phase * capacity + y * stride + pad + x] = c;
        }
    }
    return 1;
}

/* Every canonical image is eligible, independent of scene or resident.
 * Keep the source unlit: the existing span renderer applies the current
 * screen-space colour classes after reversal, including arbitrary maps. */
static void mirror_bank(void)
{
    uint8_t *index = (uint8_t *)calloc(frames, 8u);
    uint32_t frame, table, footer, start = used, supported = 0;
    if (!index) die("cannot allocate mirror index");
    for (frame = 0; frame < frames; frame++) {
        const DoomoImage *img = &doomo_art_frames[frame];
        uint32_t w = img->w, h = img->h, length = w * h, x, y;
        uint8_t *pixels, *rows;
        if (w > DOOMO_ART_ROW_END_MASK) continue;
        pixels = (uint8_t *)malloc(length + h * 2u);
        if (!pixels) die("cannot allocate mirrored image");
        rows = pixels + length;
        for (y = 0; y < h; y++) {
            uint32_t first = w, last = 0, opaque = DOOMO_ART_ROW_OPAQUE;
            for (x = 0; x < w; x++) {
                uint8_t value = img->pix[y * w + w - 1u - x];
                pixels[y * w + x] = value;
                if (value) { if (first == w) first = x; last = x + 1u; }
            }
            if (!last) { rows[y * 2u] = rows[y * 2u + 1u] = 0; continue; }
            for (x = first; x < last; x++) if (!pixels[y * w + x]) opaque = 0;
            rows[y * 2u] = (uint8_t)first;
            rows[y * 2u + 1u] = (uint8_t)(last | opaque);
        }
        put32(index + frame * 8u, intern(pixels, length, KIND_PIXELS));
        put32(index + frame * 8u + 4u, intern(rows, h * 2u, KIND_MIRROR_ROWS));
        free(pixels);
        supported++;
    }
    table = intern(index, frames * 8u, KIND_MIRROR_INDEX);
    footer = reserve(GBA_SPRITE_MIRROR_FOOTER_WORDS * 4u);
    put32(blob + footer, GBA_SPRITE_MIRROR_MAGIC);
    put32(blob + footer + 4u, frames);
    put32(blob + footer + 8u, table);
    put32(blob + footer + 12u, 0);
    free(index);
    printf("sprite_shades: MIR1 %u canonical frames, %u appended bytes, no runtime pixel storage\n",
           supported, used - start);
}

int main(int argc, char **argv)
{
    uint8_t *frame_offsets, *phases;
    uint32_t key, i, max_pixels = 0, requested = 0, emitted = 0, skipped = 0, states = 0;
    uint32_t shaded_buffers;
    uint64_t shaded_bytes;
    uint32_t zero_maps = 0, nonzero_maps = 0;
    FILE *file;
    if (argc != 2) {
        fprintf(stderr, "usage: %s OUTPUT.bin\n", argv[0]);
        return 2;
    }
    frames = doomo_art_frame_total;
    if (!frames || frames > DOOMO_SPR_MAX_IMAGES) die("invalid generated frame count");
    blob = (uint8_t *)calloc(1, GBA_SPRITE_SHADES_MAX_BYTES);
    wanted = (uint8_t *)calloc((size_t)GBA_SPRITE_SHADES_KEY_COUNT, frames);
    frame_offsets = (uint8_t *)calloc(frames, sizeof(uint32_t));
    if (!blob || !wanted || !frame_offsets) die("cannot allocate generation buffers");
    for (i = 0; i < HASH_BUCKETS; i++) heads[i] = UINT32_MAX;
    for (i = 0; i < frames; i++) {
        const DoomoImage *img = &doomo_art_frames[i];
        uint32_t length = (((uint32_t)img->w + 6u) & ~3u) * img->h;
        if (!img->pix || !img->w || !img->h || img->uid != DOOMO_ART_SPR_UID + i) die("invalid canonical image");
        if (length > max_pixels) max_pixels = length;
    }
    if (max_pixels > GBA_SPRITE_SHADES_MAX_BYTES / GBA_SPRITE_SHADES_PHASE_COUNT)
        die("image too large for phase buffers");
    phases = (uint8_t *)malloc((size_t)max_pixels * GBA_SPRITE_SHADES_PHASE_COUNT);
    if (!phases) die("cannot allocate phase pixels");
    /* Report palette zero behavior explicitly. Per-image safety is proven
     * below; transparent source pixels always bypass all three mappings. */
    for (i = 0; i < DOOMO_LIGHT_LEVELS + TINT_COUNT; i++) {
        const uint8_t *map = i < DOOMO_LIGHT_LEVELS ? doomo_art_colormap[i] : doomo_art_tintmap[i - DOOMO_LIGHT_LEVELS];
        uint32_t c;
        zero_maps += map[0] != 0;
        for (c = 1; c < 256; c++) nonzero_maps += map[c] == 0;
    }
    coverage();
    reserve((GBA_SPRITE_SHADES_HEADER_WORDS + GBA_SPRITE_SHADES_KEY_COUNT) * 4u);
    for (key = 0; key < GBA_SPRITE_SHADES_KEY_COUNT; key++) {
        uint32_t q = key, valid = 0;
        int tl = (int)(q % 9u), tint, night, level;
        q /= 9u; tint = (int)(q % TINT_COUNT); q /= TINT_COUNT;
        night = (int)(q % 9u) * 2; level = (int)(q / 9u);
        memset(frame_offsets, 0, (size_t)frames * 4u);
        for (i = 0; i < frames; i++) if (wanted[(size_t)key * frames + i]) {
            const DoomoImage *img = &doomo_art_frames[i];
            uint32_t phase, capacity = (((uint32_t)img->w + 6u) & ~3u) * img->h;
            uint8_t table[GBA_SPRITE_SHADES_PHASE_COUNT * 4u];
            requested++;
            if (!colour_phases(phases, img, level, night, tint, tl)) { skipped++; continue; }
            for (phase = 0; phase < GBA_SPRITE_SHADES_PHASE_COUNT; phase++) {
                uint32_t stride = ((uint32_t)img->w + (phase & 3u) + 3u) & ~3u;
                uint32_t length = stride * img->h;
                put32(table + phase * 4u, intern(phases + phase * capacity, length, KIND_PIXELS));
                padded_pixels += length;
            }
            put32(frame_offsets + i * 4u, intern(table, sizeof(table), KIND_PHASES));
            logical_pixels += (uint64_t)img->w * img->h * GBA_SPRITE_SHADES_PHASE_COUNT;
            valid++; emitted++;
        }
        if (valid) {
            put32(blob + (GBA_SPRITE_SHADES_HEADER_WORDS + key) * 4u,
                  intern(frame_offsets, frames * 4u, KIND_STATE));
            states++;
        }
    }
    shaded_buffers = pixel_buffers;
    shaded_bytes = stored_pixels;
    mirror_bank();
    put32(blob, GBA_SPRITE_SHADES_MAGIC);
    put32(blob + 4, used);
    put32(blob + 8, frames);
    put32(blob + 12, GBA_SPRITE_SHADES_KEY_COUNT);
    file = fopen(argv[1], "wb");
    if (!file) die("cannot open output file");
    if (fwrite(blob, 1, used, file) != used) { fclose(file); remove(argv[1]); die("cannot write complete output"); }
    if (fclose(file) != 0) { remove(argv[1]); die("cannot close output file"); }
    printf("sprite_shades: %u bytes; %u frames, %u/%u states, %u/%u requested frame states; %u unsafe fallbacks\n",
           used, frames, states, (unsigned)GBA_SPRITE_SHADES_KEY_COUNT, emitted, requested, skipped);
    printf("sprite_shades: %u unique shaded padded buffers (%llu/%llu padded bytes, %llu original pixel bytes), %u phase tables, %u state tables\n",
           shaded_buffers, (unsigned long long)shaded_bytes, (unsigned long long)padded_pixels,
           (unsigned long long)logical_pixels, phase_tables, state_tables);
    printf("sprite_shades: palette zero->nonzero %u; nonzero->zero %u; source transparency preserved\n",
           zero_maps, nonzero_maps);
    free(phases); free(frame_offsets); free(wanted); free(entries); free(blob);
    return 0;
}
