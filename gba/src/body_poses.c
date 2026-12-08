/* The live procedural painter remains the fallback for every altered or
 * unsupported appearance. Exact premade poses only avoid recomposition;
 * they decode into the same protected cache entries as procedural bodies. */
#include "doomo/doomo.h"
#include "doomo/look_pool.h"
#include "doomo/options_store.h"
#include "body_poses_format.h"

#if defined(GBA_BODY_POSES)
extern const uint8_t gba_body_poses[], gba_body_poses_end[];

static uint32_t body_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int body_record_matches(const uint8_t *record, const DoomoResident *r)
{
    return record[48] == r->species && record[49] == r->status &&
           !memcmp(record, r->gene, sizeof r->gene);
}

const uint8_t *gba_body_pose_find(const DoomoResident *r, int id, int dir, int frame)
{
    const uint8_t *record = NULL, *blob = gba_body_poses;
    uint32_t total = (uintptr_t)gba_body_poses_end - (uintptr_t)blob;
    uint32_t count, roster, offset;
    int run_length;
    if (!r || id < 0 || id > DOOMO_PLAYER_ID || r->status != RES_ALIVE ||
        opt2_get(OPT_SLIDER_RANGE) != 0 || doomo_colormap != doomo_art_colormap ||
        doomo_tintmap != doomo_art_tintmap || total < GBA_BODY_POSES_HEADER ||
        total > GBA_BODY_POSES_MAX_BYTES || body_u32(blob) != GBA_BODY_POSES_MAGIC ||
        body_u32(blob + 4) != total) return NULL;
    count = body_u32(blob + 8);
    roster = body_u32(blob + 12);
    if (roster != ROSTER_COUNT || count != roster + GBA_BODY_POSES_HEROES ||
        count > (total - GBA_BODY_POSES_HEADER) / GBA_BODY_POSES_RECORD) return NULL;
    if ((unsigned)id < roster) {
        const uint8_t *candidate = blob + GBA_BODY_POSES_HEADER + (unsigned)id * GBA_BODY_POSES_RECORD;
        if (body_record_matches(candidate, r)) record = candidate;
    }
    if (!record) {
        uint32_t hero;
        for (hero = roster; hero < count; hero++) {
            const uint8_t *candidate = blob + GBA_BODY_POSES_HEADER + hero * GBA_BODY_POSES_RECORD;
            if (body_record_matches(candidate, r)) { record = candidate; break; }
        }
    }
    if (!record) return NULL;
    /* A run can override a nonzero gene choice with zero. Reject the run
     * itself; a hash equal to zero does not prove that it is irrelevant. */
    if (look_pool_find(id, RUN_DEEP, &run_length)) return NULL;
    offset = body_u32(record + GBA_BODY_POSES_POSE_TABLE +
                      ((unsigned)(dir & 3) + (unsigned)(frame & 3) * 4u) * 4u);
    if (offset < GBA_BODY_POSES_HEADER + count * GBA_BODY_POSES_RECORD || offset > total - 4u)
        return NULL;
    return blob + offset;
}

int gba_body_pose_decode(const uint8_t *pose, uint8_t *out)
{
    uintptr_t address = (uintptr_t)pose, first = (uintptr_t)gba_body_poses;
    uintptr_t last = (uintptr_t)gba_body_poses_end;
    const uint8_t *end;
    unsigned length, n = 0;
    if (!out || address < first || address > last || last - address < 4u) return 0;
    length = (unsigned)pose[0] | (unsigned)pose[1] << 8;
    if (!length || length > GBA_BODY_POSES_MAX_PACKED || length > last - address - 4u ||
        ((unsigned)pose[2] | (unsigned)pose[3] << 8) != GBA_BODY_POSES_PIXELS) return 0;
    pose += 4;
    end = pose + length;
    while (pose < end && n < GBA_BODY_POSES_PIXELS) {
        unsigned command = *pose++, count;
        if (command < 128) {
            count = command + 1;
            if (count > (unsigned)(end - pose) || count > GBA_BODY_POSES_PIXELS - n) return 0;
            memcpy(out + n, pose, count);
            pose += count; n += count;
        } else {
            unsigned distance;
            if (end - pose < 2) return 0;
            distance = (unsigned)pose[0] | (unsigned)pose[1] << 8;
            pose += 2;
            count = (command & 127u) + 3u;
            if (!distance || distance > n || count > GBA_BODY_POSES_PIXELS - n) return 0;
            while (count--) { out[n] = out[n - distance]; n++; }
        }
    }
    return n == GBA_BODY_POSES_PIXELS && pose == end;
}
#endif
