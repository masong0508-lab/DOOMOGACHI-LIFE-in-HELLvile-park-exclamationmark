/* Build exact raw mapped copies from the already-verified BDY1 bank.
 * Only two standing poses and two uniform original colormaps are stored.
 * Source zero remains transparent; a nonzero source mapping to zero is
 * rejected because a raw sprite copy would otherwise lose that pixel.
 * The cartridge continues using its general renderer for every other case.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "doomo/palette.h"
#include "doomo/roster.h"
#include "doomo/sprites.h"
#include "body_poses_format.h"
#include "body_pose_shades_format.h"

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value; p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16); p[3] = (uint8_t)(value >> 24);
}

/* Independent host decoder: reject incomplete, trailing or out-of-range
 * commands before using any source pixels to construct the new asset. */
static int unpack(const uint8_t *blob, uint32_t length, uint32_t offset,
                  uint8_t raw[GBA_BODY_POSES_PIXELS])
{
    uint32_t i, end, n = 0, packed;
    if (offset > length || length - offset < 4u) return 0;
    packed = (uint32_t)blob[offset] | (uint32_t)blob[offset + 1u] << 8;
    if (!packed || packed > GBA_BODY_POSES_MAX_PACKED ||
        packed > length - offset - 4u ||
        ((uint32_t)blob[offset + 2u] | (uint32_t)blob[offset + 3u] << 8) != GBA_BODY_POSES_PIXELS)
        return 0;
    i = offset + 4u; end = i + packed;
    while (i < end && n < GBA_BODY_POSES_PIXELS) {
        unsigned command = blob[i++], count;
        if (command < 128u) {
            count = command + 1u;
            if (count > end - i || count > GBA_BODY_POSES_PIXELS - n) return 0;
            memcpy(raw + n, blob + i, count); i += count; n += count;
        } else {
            unsigned distance;
            if (end - i < 2u) return 0;
            distance = (unsigned)blob[i] | (unsigned)blob[i + 1u] << 8; i += 2u;
            count = (command & 127u) + 3u;
            if (!distance || distance > n || count > GBA_BODY_POSES_PIXELS - n) return 0;
            while (count--) { raw[n] = raw[n - distance]; n++; }
        }
    }
    return i == end && n == GBA_BODY_POSES_PIXELS;
}

static int build(const uint8_t *input, uint32_t input_bytes, uint8_t **result, uint32_t *bytes)
{
    uint32_t count, roster, first_payload, length, record, pose_index;
    uint8_t *out;
    if (input_bytes < GBA_BODY_POSES_HEADER ||
        get32(input) != GBA_BODY_POSES_MAGIC || get32(input + 4) != input_bytes)
        return 0;
    count = get32(input + 8); roster = get32(input + 12);
    if (roster != ROSTER_COUNT || count != roster + GBA_BODY_POSES_HEROES ||
        count > (input_bytes - GBA_BODY_POSES_HEADER) / GBA_BODY_POSES_RECORD)
        return 0;
    first_payload = GBA_BODY_POSES_HEADER + count * GBA_BODY_POSES_RECORD;
    length = GBA_BODY_POSE_SHADES_HEADER + count * GBA_BODY_POSE_SHADES_RECORD +
             GBA_BODY_POSE_SHADES_TAIL;
    out = calloc(length, 1u);
    if (!out) return 0;
    for (record = 0; record < count; record++) for (pose_index = 0; pose_index < 2u; pose_index++) {
        const unsigned pose = pose_index * 2u;
        const uint8_t *source_record = input + GBA_BODY_POSES_HEADER + record * GBA_BODY_POSES_RECORD;
        uint32_t offset = get32(source_record + GBA_BODY_POSES_POSE_TABLE + pose * 4u);
        uint8_t raw[GBA_BODY_POSES_PIXELS];
        uint8_t *dest = out + GBA_BODY_POSE_SHADES_HEADER + record * GBA_BODY_POSE_SHADES_RECORD +
                        pose_index * GBA_BODY_POSE_SHADES_POSE;
        unsigned y, level_index;
        if (offset < first_payload || !unpack(input, input_bytes, offset, raw)) goto invalid;
        for (y = 0; y < 24u; y++) {
            unsigned x, first = 16u, last = 0, opaque = 0;
            for (x = 0; x < 16u; x++) if (raw[y * 16u + x]) {
                if (first == 16u) first = x;
                last = x + 1u; opaque++;
            }
            dest[y * 2u] = (uint8_t)(last ? first : 0u);
            dest[y * 2u + 1u] = (uint8_t)(last | (last && opaque == last - first ? 128u : 0u));
        }
        for (level_index = 0; level_index < 2u; level_index++) {
            const unsigned level = level_index ? GBA_BODY_POSE_SHADES_LEVEL_HIGH : GBA_BODY_POSE_SHADES_LEVEL_LOW;
            uint8_t *pixels = dest + GBA_BODY_POSE_SHADES_BOUNDS + level_index * GBA_BODY_POSE_SHADES_PIXELS;
            unsigned k;
            for (k = 0; k < GBA_BODY_POSES_PIXELS; k++) {
                pixels[k] = raw[k] ? doomo_art_colormap[level][raw[k]] : 0;
                if (raw[k] && !pixels[k]) goto invalid;
            }
        }
    }
    put32(out, GBA_BODY_POSE_SHADES_MAGIC); put32(out + 4, length);
    put32(out + 8, count); put32(out + 12, roster);
    put32(out + 16, GBA_BODY_POSE_SHADES_PIXELS);
    put32(out + 20, GBA_BODY_POSE_SHADES_POSE_MASK);
    put32(out + 24, GBA_BODY_POSE_SHADES_LEVEL_MASK);
    put32(out + 28, GBA_BODY_POSE_SHADES_RECORD);
    *result = out; *bytes = length;
    return 1;
invalid:
    free(out);
    return 0;
}

int main(int argc, char **argv)
{
    FILE *in = NULL, *out = NULL;
    uint8_t *input = NULL, *blob = NULL;
    long file_bytes;
    uint32_t bytes = 0;
    int ok = 0;
    if (argc != 3) {
        fprintf(stderr, "usage: body_pose_shades BODY_POSES.bin OUTPUT.bin\n");
        return 2;
    }
    in = fopen(argv[1], "rb");
    if (!in || fseek(in, 0, SEEK_END) || (file_bytes = ftell(in)) < 0 ||
        file_bytes > (long)GBA_BODY_POSES_MAX_BYTES || fseek(in, 0, SEEK_SET)) goto done;
    input = malloc((size_t)file_bytes + 1u);
    if (!input || fread(input, 1, (size_t)file_bytes, in) != (size_t)file_bytes) goto done;
    if (fclose(in)) { in = NULL; goto done; }
    in = NULL;
    if (!build(input, (uint32_t)file_bytes, &blob, &bytes)) goto done;
    out = fopen(argv[2], "wb");
    if (!out) goto done;
    ok = fwrite(blob, 1, bytes, out) == bytes;
    if (fclose(out)) ok = 0;
    out = NULL;
done:
    if (in) fclose(in);
    if (out) fclose(out);
    free(input); free(blob);
    if (!ok) fprintf(stderr, "body_pose_shades: input, colour mapping or output validation failed\n");
    else printf("body pose shades: %u records, %u exact images, %u bytes; zero opaque-to-transparent mappings\n",
                ROSTER_COUNT + GBA_BODY_POSES_HEROES,
                (ROSTER_COUNT + GBA_BODY_POSES_HEROES) * 4u, bytes);
    return ok ? 0 : 1;
}
