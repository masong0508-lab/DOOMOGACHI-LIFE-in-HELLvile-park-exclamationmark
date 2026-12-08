/* Compare the particle specialization to the unchanged public animation
 * API, including all possible first-fold values and signed-clock edges. */
#include "test.h"
#include "../src/overworld_wave.h"
#include <limits.h>

TEST(ow_particle_wave_matches_original_folded_domain)
{
    int t;
    /* Every uint32_t magnitude becomes a value in this interval after
     * the first 16-bit fold. Exercise the entire second-fold/quotient
     * domain with both signs, not just the usual first seconds of play. */
    for (t = 0; t <= 1114095; ++t) {
        CHECK_EQ(owfx_wave40_3(t), ui_wave(t, 40, 3));
        CHECK_EQ(owfx_wave40_3(-t), ui_wave(-t, 40, 3));
    }
}

TEST(ow_particle_wave_matches_full_clock_and_phase_edges)
{
    static const uint32_t clocks[] = {
        0u, 39u, 40u, 65535u, 65536u, 1048575u, 1114095u,
        0x7fffff00u, 0x7fffffffu, 0x80000000u, 0xfffffeffu, 0xffffffffu
    };
    uint32_t state = 0x8a4d56f1u;
    unsigned i, phase;
    CHECK_EQ(owfx_wave40_3(INT_MIN), ui_wave(INT_MIN, 40, 3));
    CHECK_EQ(owfx_wave40_3(INT_MAX), ui_wave(INT_MAX, 40, 3));
    for (i = 0; i < sizeof clocks / sizeof clocks[0]; ++i)
        for (phase = 0; phase < 256; ++phase) {
            int t = (int32_t)(clocks[i] + phase);
            CHECK_EQ(owfx_wave40_3(t), ui_wave(t, 40, 3));
        }
    for (i = 0; i < 65536; ++i) {
        int t;
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        t = (int32_t)state;
        CHECK_EQ(owfx_wave40_3(t), ui_wave(t, 40, 3));
    }
}
