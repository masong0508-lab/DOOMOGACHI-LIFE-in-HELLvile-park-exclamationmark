/* Listen at the output of the native recorder, after the DAC filter. */
#include "test.h"
#include "../native/plat_music_native.h"
#include "doomo/plat_ext.h"

TEST(native_wav_routes_each_tone_and_centers_the_next_note)
{
    char path[640];
    int16_t pcm[3 * 735 * 2];
    int16_t center[735];
    int channel;
    snprintf(path, sizeof(path), "%s/stereo.wav", test_tmp_dir);
    for (channel = 0; channel < 4; channel++) {
        static const int pans[] = { 1, 0, 2 };
        unsigned p;
        for (p = 0; p < DOOMO_COUNTOF(pans); p++) {
            int pan = pans[p], i, peak = 0;
            FILE *f;
            CHECK(nat_wav_open(path));
            nat_wav_frame();                            /* silence on a fresh recording */
            plat_tone_pan(channel, pan);
            plat_tone(channel, 440, 12, WAVE_PULSE50);
            nat_wav_frame();
            plat_tone_pan(channel, 1);
            plat_tone(channel, 330, 12, WAVE_PULSE50);
            nat_wav_frame();
            nat_wav_close();
            f = fopen(path, "rb");
            CHECK(f);
            CHECK_EQ(fseek(f, 44, SEEK_SET), 0);
            CHECK_EQ(fread(pcm, sizeof(pcm[0]), DOOMO_COUNTOF(pcm), f), DOOMO_COUNTOF(pcm));
            fclose(f);
            for (i = 0; i < 735; i++) {
                int16_t left = pcm[(735 + i) * 2], right = pcm[(735 + i) * 2 + 1];
                CHECK_EQ(pcm[i * 2], 0);
                CHECK_EQ(pcm[i * 2 + 1], 0);
                if (pan == 1) center[i] = left;
                CHECK_EQ(left, pan == 2 ? 0 : center[i]);
                CHECK_EQ(right, pan == 0 ? 0 : center[i]);
                if (center[i] > peak) peak = center[i];
            }
            CHECK(peak > 1000);
            /* Both speakers play the next note even after a hard pan.
             * Their independent DC filters can still have different tails. */
            CHECK(pcm[3 * 735 * 2 - 2] > 1000 || pcm[3 * 735 * 2 - 2] < -1000);
            CHECK(pcm[3 * 735 * 2 - 1] > 1000 || pcm[3 * 735 * 2 - 1] < -1000);
        }
    }
    remove(path);
}
