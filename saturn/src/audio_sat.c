/* saturn/src/audio_sat.c - sound on the SCSP through Jo Engine's audio module (docs/SATURN.md section 8, S7a).
 *
 * The core's four tone channels (plat_tone: pulse 12.5/25/50 %, triangle, saw, noise; the music's legacy bridge in
 * core/src/plat_weak_music.c plays the songs on them too) are Jo Engine channels 0 to 3, each a looped single-cycle
 * waveform in the sound RAM: the pitch is the channel's sample rate (frequency x cycle length; the cycle is 256, 128,
 * 64, 32 or 16 samples, the longest that keeps the rate under 88,200 Hz). Noise is a looped 8,192-sample noise.
 * The sound effects (plat_sample: SFX.BIN, signed 8-bit, as the PS1) are copied to the sound RAM once at boot and
 * play on channels 4 to 9, round robin.
 *
 * The sound RAM: Jo Engine's own area at its start (the 68000's idle loop and the sounds it copies when they play,
 * which this game never asks for), then SND.BIN (the packed art, regions.c) from 128 KB, then the waves and the
 * effects here, before the DSP's reverb ring (Jo Engine's last 16 KB, from 0x7C000). They are Jo Engine sounds marked
 * resident at their offset (jo_sound .resident = offset + 1), so nothing is copied when they play. The sound RAM takes
 * 16-bit writes.
 *
 * S7b: the music driver runs on the VBLANK interrupt (the music clock below), and plat_reverb() puts the four tone
 * channels through the SCSP's DSP reverb (Jo Engine's audio DSP module), as the PS1 puts its tone voices through the
 * SPU's. */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/doomo.h"
#include "doomo/audio.h"
#include <string.h>

void sat_music_clock_start(void);

#define SRAM        0x25A00000u
#define SRAM_END    0x7C000u                  /* (the DSP's reverb ring after it: 16 KB) */
#define N_LEN       5
#define NOISE_LEN   8192u
#define TONE_CH     4
#define SFX_FIRST   4
#define SFX_COUNT_CH 6
#define AMP         40                        /* of 127: four tones at full volume and the effects stay under the top */

extern char _sat_snd_end[];

static const uint16_t lens[N_LEN] = { 256, 128, 64, 32, 16 };
static jo_sound wave[WAVE_COUNT][N_LEN];      /* WAVE_NOISE uses [WAVE_NOISE][0] */
static jo_sound sfx[SFX_COUNT];
static struct { uint8_t on, wave, len, vol; uint16_t freq; } ch[TONE_CH];
static unsigned char tone_send;               /* the tones' send to the reverb (0: none; plat_reverb())  */
static int ready, next_sfx;

/* n signed 8-bit samples at sound RAM offset off (even), by 16-bit writes (first sample in the high byte) */
static void put8(uint32_t off, const int8_t *s, uint32_t n)
{
    volatile uint16_t *d = (volatile uint16_t *)(SRAM + off);
    uint32_t i;
    for (i = 0; i + 1 < n; i += 2)
        *d++ = (uint16_t)(((uint8_t)s[i] << 8) | (uint8_t)s[i + 1]);
    if (n & 1) *d = (uint16_t)((uint8_t)s[n - 1] << 8);
}

static int8_t sample_of(int w, uint32_t i, uint32_t len)
{
    uint32_t ph = (i << 8) / len;             /* 0..255 */
    switch (w) {
    case WAVE_PULSE12: return (int8_t)(ph < 32 ? AMP : -AMP);
    case WAVE_PULSE25: return (int8_t)(ph < 64 ? AMP : -AMP);
    case WAVE_PULSE50: return (int8_t)(ph < 128 ? AMP : -AMP);
    case WAVE_TRIANGLE: return (int8_t)(ph < 128 ? -AMP + (int)ph * 2 * AMP / 128 : AMP - ((int)ph - 128) * 2 * AMP / 128);
    default: return (int8_t)(-AMP + (int)ph * 2 * AMP / 256);   /* WAVE_SAW */
    }
}

static void mark(jo_sound *s, uint32_t off, uint32_t len)
{
    s->data = JO_NULL;
    s->data_length = len;
    s->mode = JoSoundMono8Bit;
    s->resident = off + 1;
    s->volume = 0;
    s->pan = 0;
    s->reverb = 0;
}

/* the waves, the noise and SFX.BIN into the sound RAM after SND.BIN (after regions.c loaded it) */
void sat_audio_init(void)
{
    static int8_t tmp[256];
    uint32_t off = ((uint32_t)(_sat_snd_end - (char *)SRAM) + 31u) & ~31u;
    int w, l, k;
    jo_file f;
    for (w = 0; w < WAVE_NOISE; w++)
        for (l = 0; l < N_LEN; l++) {
            for (k = 0; k < lens[l]; k++) tmp[k] = sample_of(w, (uint32_t)k, lens[l]);
            put8(off, tmp, lens[l]);
            mark(&wave[w][l], off, lens[l]);
            off += (lens[l] + 31u) & ~31u;
        }
    {
        uint32_t lfsr = 0xACE1u, i;
        for (i = 0; i < NOISE_LEN; i += sizeof(tmp)) {
            for (k = 0; k < (int)sizeof(tmp); k++) {
                lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);
                tmp[k] = (int8_t)((lfsr & 1u) ? AMP : -AMP);
            }
            put8(off + i, tmp, sizeof(tmp));
        }
        mark(&wave[WAVE_NOISE][0], off, NOISE_LEN);
        off += NOISE_LEN;
    }
    if (jo_fs_open(&f, "SFX.BIN")) {          /* the effects at their own offsets, by sectors */
        static uint32_t sec[512];
        uint32_t base = off, got = 0;
        int r;
        while ((r = jo_fs_read_next_bytes(&f, (char *)sec, sizeof(sec))) > 0 && base + got + (uint32_t)r <= SRAM_END) {
            put8(base + got, (const int8_t *)sec, (uint32_t)r);
            got += (uint32_t)r;
        }
        jo_fs_close(&f);
        for (k = 1; k < SFX_COUNT; k++) {
            const DoomoSfxInfo *in = &doomo_sfx_info[k];
            if (!in->len || in->offset + in->len > got) continue;
            mark(&sfx[k], base + in->offset, in->len);
            sfx[k].sample_rate = in->rate;
        }
    }
    ready = 1;
    sat_music_clock_start();
}

/* the core's volume 0..15 is linear in amplitude; Jo Engine's 0..127 is the SCSP's total level, 0.75 dB a step
 * (JO_SCSP_TOTAL_LEVEL): 127 + 20 log10(v / 15) / 0.75 */
static unsigned vol127(uint8_t v)
{
    static const uint8_t tab[16] = { 0, 96, 104, 108, 112, 114, 116, 118, 120, 121, 122, 123, 124, 125, 126, 127 };
    return tab[v > 15 ? 15 : v];
}

/* ---- the music clock ---------------------------------------------------------------------------------------------
 * As the GBA (gba/src/audio.c): the core's music driver runs on an interrupt, not in the frame loop, so a slow frame
 * (a town at 20 fps) neither stalls the notes nor rushes them when the game catches up. Jo Engine's VBLANK interrupt
 * runs 240 mt a second (4 a field at 60 Hz; 24 every 5 fields at 50 Hz), and every 8th mt (a 30 Hz control frame) the
 * tones go out at once (audio_seq_irq_flush()). The core sees CAP_DRV_IRQ on the legacy bridge tier (mus_core.c:
 * drv_irq): the same music, a steady clock. Jo Engine's VBLANK handler keeps the CPU's divider for the code it
 * interrupted. */
static void tone_body(int channel, uint16_t freq_hz, uint8_t vol, uint8_t wave_id);
static volatile uint8_t music_ready;
static unsigned music_acc, music_n, music_fields = 60;
static volatile unsigned music_mt;              /* driver ticks so far (the test build's frame line) */

static inline uint32_t sh2_sr(void) { uint32_t sr; __asm__ volatile ("stc sr, %0" : "=r"(sr)); return sr; }
static inline void sh2_set_sr(uint32_t sr) { __asm__ volatile ("ldc %0, sr" : : "r"(sr) : "memory"); }

uint32_t plat_irq_save(void)
{
    uint32_t sr = sh2_sr();
    sh2_set_sr(sr | 0xF0u);                    /* all interrupts masked (the music runs in the VBLANK interrupt) */
    return sr;
}

void plat_irq_restore(uint32_t saved) { sh2_set_sr((sh2_sr() & ~0xF0u) | (saved & 0xF0u)); }

void plat_audio_caps(DoomoAudioCaps *out)
{
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->tier = AT_BRIDGE;
    out->flags = CAP_DRV_IRQ;
    music_ready = 1;
}

static void music_vblank(void)
{
    if (!music_ready) return;
    music_acc += 240u;
    while (music_acc >= music_fields) {
        music_acc -= music_fields;
        mus_drv_tick();
        music_mt++;
        if (mus_drv_take_frame() || ++music_n >= 8) {
            music_n = 0;
            audio_seq_irq_flush();
        }
    }
}

void sat_music_clock_start(void)
{
    music_fields = (*(volatile uint16_t *)0x25F80004 & 1u) ? 50u : 60u;   /* VDP2 TVSTAT: PAL */
    jo_core_add_vblank_callback(music_vblank);
}

void plat_tone(int channel, uint16_t freq_hz, uint8_t vol, uint8_t wave_id)
{
    uint32_t sv = plat_irq_save();             /* (also called by the music interrupt: one at a time) */
    tone_body(channel, freq_hz, vol, wave_id);
    plat_irq_restore(sv);
}

static void tone_body(int channel, uint16_t freq_hz, uint8_t vol, uint8_t wave_id)
{
    uint32_t rate;
    int l = 0, w = wave_id < WAVE_COUNT ? wave_id : WAVE_PULSE50;
    if (!ready || channel < 0 || channel >= TONE_CH) return;
    if (!freq_hz || !vol) {
        if (ch[channel].on) jo_audio_stop_channel((unsigned char)channel);
        ch[channel].on = 0;
        return;
    }
    if (w == WAVE_NOISE) {
        rate = (uint32_t)freq_hz * 4u;
    } else {
        while (l < N_LEN - 1 && (uint32_t)freq_hz * lens[l] > 88200u) l++;
        rate = (uint32_t)freq_hz * lens[l];
    }
    if (rate < 1378u) rate = 1378u;
    if (rate > 88200u) rate = 88200u;
    if (!ch[channel].on || ch[channel].wave != w || ch[channel].len != l) {
        jo_sound *s = &wave[w][w == WAVE_NOISE ? 0 : l];
        if (ch[channel].on) jo_audio_stop_channel((unsigned char)channel);
        s->sample_rate = rate;
        s->volume = (unsigned char)vol127(vol);
        s->reverb = tone_send;
        jo_audio_play_sound_loop_on_channel(s, (unsigned char)channel);
        ch[channel].on = 1;
        ch[channel].wave = (uint8_t)w;
        ch[channel].len = (uint8_t)l;
    } else {
        if (ch[channel].freq != freq_hz) jo_audio_set_channel_sample_rate((unsigned char)channel, rate);
        if (ch[channel].vol != vol) jo_audio_set_channel_volume((unsigned char)channel, (unsigned char)vol127(vol));
    }
    ch[channel].freq = freq_hz;
    ch[channel].vol = vol;
}

void plat_sample(int sfx_id, uint8_t vol)
{
    jo_sound *s;
    if (!ready || sfx_id <= SFX_NONE || sfx_id >= SFX_COUNT || !vol) return;
    s = &sfx[sfx_id];
    if (!s->resident) return;
    s->volume = (unsigned char)vol127(vol);
    {
        uint32_t sv = plat_irq_save();         /* (not between the music interrupt's register writes) */
        jo_audio_play_sound_on_next_channel(s, SFX_FIRST, SFX_COUNT_CH, &next_sfx);
        plat_irq_restore(sv);
    }
}

/* The reverb (PLAT_REVERB_ROOM / HALL, the studio asks for the room): the DSP's room and the tones' send, -12 dB (6
 * dB steps; the PS1's SPU reverb sits at -15 dB for the room, -11 dB for the hall). The effects stay dry. */
void plat_reverb(int mode)
{
    int c;
    uint32_t sv;
    if (!ready) return;
    sv = plat_irq_save();
    if (mode == PLAT_REVERB_ROOM || mode == PLAT_REVERB_HALL) {
        jo_audio_set_reverb(&jo_audio_reverb_presets[mode == PLAT_REVERB_HALL ? JO_AUDIO_REVERB_HALL
                                                                             : JO_AUDIO_REVERB_ROOM]);
        tone_send = 5;
    } else {
        jo_audio_set_reverb(JO_NULL);
        tone_send = 0;
    }
    for (c = 0; c < TONE_CH; c++)
        if (ch[c].on) jo_audio_set_channel_reverb((unsigned char)c, tone_send);
    plat_irq_restore(sv);
}

#ifdef SAT_SHOW_FPS
unsigned sat_music_mt(void) { return music_mt; }

/* the test build's frame line: which of the 10 channels play */
unsigned sat_audio_channels_on(void)
{
    unsigned m = 0, k;
    for (k = 0; k < TONE_CH + SFX_COUNT_CH; k++)
        if (jo_audio_is_channel_playing((unsigned char)k)) m |= 1u << k;
    return m;
}
#endif
