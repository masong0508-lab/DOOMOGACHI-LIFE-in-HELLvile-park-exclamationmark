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
 * S7b: the music driver runs on the VBLANK interrupt (the music clock below) and plays its voices on channels 10 to
 * 13 (plat_voice, the native tier), and plat_reverb() puts the tone and music channels through the SCSP's DSP reverb
 * (Jo Engine's audio DSP module), as the PS1 puts its tone voices through the SPU's. */
#include <jo/jo.h>
#include "sat.h"
#include "doomo/doomo.h"
#include "doomo/audio.h"
#include <string.h>

#if defined(SAT_PIC) && !defined(SAT_MUSIC_BRIDGE)
#define SAT_MUSIC_BRIDGE                       /* (S2's picture checks: the runner's music, plat_audio_caps) */
#endif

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
#ifdef SAT_MUSIC_BRIDGE
    out->tier = AT_BRIDGE;                     /* the core's four tones through plat_tone() */
#else
    out->tier = AT_NATIVE;                     /* plat_voice() below (S7b) */
    out->soft_voices = 4;
#endif
#ifdef SAT_PIC
    out->flags = 0;                            /* (S2's picture checks: the music driver in the frame, as the runner
                                                  runs it, so what follows the music's clock lands on the same frames) */
#else
    out->flags = CAP_DRV_IRQ;
    music_ready = 1;
#endif
}

#ifndef SAT_MUSIC_BRIDGE
static void music_sync(void);
#endif

static void music_vblank(void)
{
    if (!music_ready) return;
    music_acc += 240u;
    while (music_acc >= music_fields) {
        music_acc -= music_fields;
#ifndef SAT_MUSIC_BRIDGE
        if (!(music_mt & 7u)) music_sync();
#endif
        mus_drv_tick();
        music_mt++;
        if (mus_drv_take_frame() || ++music_n >= 8) {
            music_n = 0;
            audio_seq_irq_flush();
        }
    }
}

/* ---- the music engine's own voices (S7b): the native tier ----------------------------------------------------------
 * plat_audio_caps() says AT_NATIVE with the IRQ driver, as the Dreamcast's mixer does (dc/src/musvoice.c): the core's
 * driver then runs 60 Hz control frames on the VBLANK clock above and hands each changed voice record to plat_voice(),
 * which plays it on its own SCSP channel (10 to 13), apart from the game's four tone channels (0 to 3: the babble, the
 * comedy kit and the other plat_tone() users no longer cut the music's notes). What the bridge rounded is kept: the
 * pitch to 1/16 semitone (the bridge sent whole Hz: up to 30 cents off in the bass), the pulse's duty from the
 * instrument (12.5, 25 or 50 %), the volume in 64 steps. Kit hits and the noise timbres play the classic noise sweep, as
 * on the bridge. S1's mute, duck and tape stop (audio_fx.c) are asked once per 8 driver ticks (a probe, as the
 * Dreamcast does) and applied to every voice. SAT_MUSIC_BRIDGE=1 (make) keeps the old bridge. */
#ifndef SAT_MUSIC_BRIDGE
#include "../../core/src/mus_int.h"           /* MUS_INST, mus_kit_classic */
#include "../../core/src/audio_int.h"         /* audio_fx_music */

#define MUS_CH0  10
#define MUS_N    4

static const uint32_t p2_192[192] = {       /* 2^(i / 192) x 65536 */
    65536, 65773, 66011, 66250, 66489, 66730, 66971, 67213, 67456, 67700, 67945, 68191,
    68438, 68685, 68933, 69183, 69433, 69684, 69936, 70189, 70443, 70698, 70953, 71210,
    71468, 71726, 71985, 72246, 72507, 72769, 73032, 73297, 73562, 73828, 74095, 74363,
    74632, 74902, 75172, 75444, 75717, 75991, 76266, 76542, 76819, 77096, 77375, 77655,
    77936, 78218, 78501, 78785, 79069, 79355, 79642, 79930, 80220, 80510, 80801, 81093,
    81386, 81681, 81976, 82273, 82570, 82869, 83169, 83469, 83771, 84074, 84378, 84683,
    84990, 85297, 85606, 85915, 86226, 86538, 86851, 87165, 87480, 87796, 88114, 88433,
    88752, 89073, 89396, 89719, 90043, 90369, 90696, 91024, 91353, 91684, 92015, 92348,
    92682, 93017, 93354, 93691, 94030, 94370, 94711, 95054, 95398, 95743, 96089, 96436,
    96785, 97135, 97487, 97839, 98193, 98548, 98905, 99262, 99621, 99982, 100343, 100706,
    101070, 101436, 101803, 102171, 102540, 102911, 103283, 103657, 104032, 104408, 104786, 105165,
    105545, 105927, 106310, 106694, 107080, 107468, 107856, 108246, 108638, 109031, 109425, 109821,
    110218, 110617, 111017, 111418, 111821, 112226, 112631, 113039, 113448, 113858, 114270, 114683,
    115098, 115514, 115932, 116351, 116772, 117194, 117618, 118043, 118470, 118899, 119329, 119760,
    120194, 120628, 121065, 121502, 121942, 122383, 122825, 123270, 123715, 124163, 124612, 125063,
    125515, 125969, 126425, 126882, 127341, 127801, 128263, 128727, 129193, 129660, 130129, 130600,
};
static const uint8_t vol127_of63[64] = { 0, 79, 87, 92, 95, 98, 100, 102, 103, 104, 106, 107, 108, 109, 110, 110, 111, 112, 112, 113, 114, 114, 115, 115, 116, 116, 117, 117, 118, 118, 118, 119, 119, 120, 120, 120, 121, 121, 121, 121, 122, 122, 122, 123, 123, 123, 123, 124, 124, 124, 124, 125, 125, 125, 125, 125, 126, 126, 126, 126, 126, 127, 127, 127 };

static DoomoVoice mvoice[MUS_N];
static struct { uint8_t on, wave, len, vol; uint32_t rate; } mch[MUS_N];
static int mus_bus = 255, mus_tape;            /* S1: the bus gain (255 = full), the tape stop in 1/16 semitones */

/* the sample rate of a wave cycle of 256 >> l samples at pitch p (1/16 semitones above C0) */
static uint32_t rate_of(int32_t p, int l)
{
    uint32_t oct, f256_q4;
    if (p < 0) p = 0;
    if (p > 192 * 10 - 1) p = 192 * 10 - 1;
    oct = (uint32_t)p / 192u;
    f256_q4 = (uint32_t)((4186009ull * p2_192[p % 192]) >> 16) * 16u / 1000u;   /* C8 = C0 x 256 = 4186.009 Hz */
    return (uint32_t)(((uint64_t)f256_q4 << oct) >> (4 + l));
}

static void voice_out(int i, int restart)
{
    const DoomoVoice *v = &mvoice[i];
    unsigned char c = (unsigned char)(MUS_CH0 + i);
    uint32_t rate;
    int w = WAVE_PULSE50, l = 0, vol = v->vol_l & 63;
    vol = (vol * mus_bus + 127) / 255;
    if (!v->pitch16 || (v->flags & DVF_CUT) || !vol) {
        if (mch[i].on) jo_audio_stop_channel(c);
        mch[i].on = 0;
        return;
    }
    if (v->inst >= MUS_INST_KIT0) {
        const MusKitHit *d = &mus_kit_classic[v->pitch16 & 7];
        int t = v->tparam;
        uint32_t f = (t >= d->ticks_sweep || d->ticks_sweep == 0) ? d->f1 :
                     (uint32_t)(d->f0 + ((int32_t)d->f1 - d->f0) * t / d->ticks_sweep);
        w = WAVE_NOISE;
        rate = f * 4u;
        restart |= (v->flags & DVF_KEYON) != 0;          /* every hit sounds the same */
    } else {
        int32_t p = (int32_t)v->pitch16 - mus_tape;
        switch (MUS_INST(v->inst)->timbre) {
        case TIMBRE_PULSE: case TIMBRE_PWM: {
            int d = v->tparam ? v->tparam : 4;              /* in 32nds; 0: the bridge's 12.5 % */
            if (d > 16) d = 32 - d;
            w = d <= 5 ? WAVE_PULSE12 : d <= 11 ? WAVE_PULSE25 : WAVE_PULSE50;
            break;
        }
        case TIMBRE_SAW: case TIMBRE_SYNC_SAW: w = WAVE_SAW; break;
        case TIMBRE_TRI: case TIMBRE_TRI4: case TIMBRE_SINE: w = WAVE_TRIANGLE; break;
        case TIMBRE_NOISE15: case TIMBRE_NOISE7: w = WAVE_NOISE; break;
        default: break;
        }
        if (w == WAVE_NOISE) {
            rate = (uint32_t)audio_int_hz(p) * 4u;
            restart |= (v->flags & DVF_KEYON) != 0;
        } else {
            while (l < N_LEN - 1 && rate_of(p, l) > 88200u) l++;
            rate = rate_of(p, l);
        }
    }
    if (rate < 1378u) rate = 1378u;
    if (rate > 88200u) rate = 88200u;
    if (restart || !mch[i].on || mch[i].wave != w || mch[i].len != l) {
        jo_sound *s = &wave[w][w == WAVE_NOISE ? 0 : l];
        if (mch[i].on) jo_audio_stop_channel(c);
        s->sample_rate = rate;
        s->volume = vol127_of63[vol];
        s->reverb = tone_send;
        jo_audio_play_sound_loop_on_channel(s, c);
        mch[i].on = 1;
        mch[i].wave = (uint8_t)w;
        mch[i].len = (uint8_t)l;
    } else {
        if (mch[i].rate != rate) jo_audio_set_channel_sample_rate(c, rate);
        if (mch[i].vol != vol) jo_audio_set_channel_volume(c, vol127_of63[vol]);
    }
    mch[i].rate = rate;
    mch[i].vol = (uint8_t)vol;
}

/* (the music interrupt) a changed record of voice 0..3 */
void plat_voice(int voice, const DoomoVoice *v)
{
    if (voice < 0 || voice >= MUS_N || !v) return;
    mus_bridge_tone(v, &mus_bridge_tones[voice]);        /* the jukebox's meters read the classic tone */
    mvoice[voice] = *v;
    if (ready) voice_out(voice, 0);
}

/* S1's state, as the bridge's flush would apply it (the Dreamcast's probe): once per 8 driver ticks */
static void music_sync(void)
{
    uint16_t f = 60000;
    int v = 256, bus, tape = 0, i;
    audio_fx_music(0, &f, &v);
    bus = v > 255 ? 255 : v;
    if (f && f < 60000) {                                  /* 192 log2(60000 / f), from the table */
        uint32_t r = 60000u * 65536u / f;                  /* 2^(tape / 192) x 65536 */
        while (r >= 131072u) { r >>= 1; tape += 192; }
        for (i = 191; i > 0 && p2_192[i] > r; i--) {}
        tape += i;
    }
    if (bus == mus_bus && tape == mus_tape) return;
    mus_bus = bus;
    mus_tape = tape;
    for (i = 0; i < MUS_N; i++) voice_out(i, 0);
}

/* the jukebox's meters (core/src/audio_seq.c has a weak alias): the classic tone of voice c through S1's gains */
void audio_channel_state(int c, DoomoToneState *out)
{
    const DoomoToneState *t;
    uint16_t f;
    int v;
    if (!out) return;
    if (c < 0 || c >= 4) { memset(out, 0, sizeof(*out)); return; }
    t = &mus_bridge_tones[c];
    f = t->freq;
    v = t->vol;
    audio_fx_music(c, &f, &v);
    out->freq = v ? f : 0;
    out->vol = (uint8_t)v;
    out->wave = t->wave;
}
#endif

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
#ifndef SAT_MUSIC_BRIDGE
    for (c = 0; c < MUS_N; c++)
        if (mch[c].on) jo_audio_set_channel_reverb((unsigned char)(MUS_CH0 + c), tone_send);
#endif
    plat_irq_restore(sv);
}

#ifdef SAT_SHOW_FPS
unsigned sat_music_mt(void) { return music_mt; }

/* the test build's frame line: which of the 14 channels play (0-3 tones, 4-9 effects, 10-13 music) */
unsigned sat_audio_channels_on(void)
{
    unsigned m = 0, k;
    for (k = 0; k < JO_SOUND_MAX_CHANNEL; k++)
        if (jo_audio_is_channel_playing((unsigned char)k)) m |= 1u << k;
    return m;
}
#endif
