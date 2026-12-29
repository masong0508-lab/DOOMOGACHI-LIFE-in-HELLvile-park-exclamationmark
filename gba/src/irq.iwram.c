/* irq.iwram.c - interrupt dispatch and the DirectSound mixer (ARM, IWRAM;
 * owner: gba). crt0.s gba_irq_master acknowledges the interrupt and calls
 * gba_irq_dispatch() with IRQs disabled.
 *
 * Mixer: timer 0 runs DirectSound A at 10512 Hz = exactly 176 samples per
 * frame. DMA1 streams a 2 x 176 byte buffer into FIFO A; every VBlank it
 * is restarted at the buffer start every other frame, and the half that
 * plays next frame is mixed from up to MIX_VOICES voices (mix.s).
 */
#include "gba_plat.h"
#include "audio_int.h"
#include <stddef.h>

void gba_irq_dispatch(uint32_t flags);

/* the music clock (audio.c): timer 1 at 240 Hz runs the core's music driver, off the frame loop */
void (*volatile gba_music_hook)(void);

/* LS-IN, the press latch: the pad used to be read once per 30 Hz tick, so on the slow hub frames
 * (about 100 ms of drawing) a tap that began and ended between two reads was lost. Every VBlank now
 * ORs the held keys in here; read_pad() takes them with the live reading and clears the latch. */
volatile uint32_t gba_key_latch;

GbaMixer gba_mixer;
DOOMO_STATIC_ASSERT(offsetof(GbaMixer, sum) == MIX_VOICES * sizeof(MixVoice) && sizeof(MixVoice) == 24 &&
                    offsetof(MixVoice, vol) == 20 && MIX_SAMPLES == 176, mix_s_knows_this_layout);

static void audio_vblank_mix(void)
{
    GbaMixer *g = &gba_mixer;
    uint32_t *out = g->buf;
    uint32_t playing = g->playing;
    if (!playing) return;
    if (playing == 2) {
        /* the second half just finished: restart the stream at the start */
        REG_DMA1CNT = 0;
        REG_DMA1SAD = (uint32_t)out;
        REG_DMA1CNT = DMA_DST_FIXED | DMA_REPEAT | DMA_32 | DMA_AT_FIFO | DMA_ENABLE;
        out += MIX_SAMPLES / 4;
    }
    g->playing = playing ^ 3;
    mix_frame(g->voice, out);
}

void gba_irq_dispatch(uint32_t flags)
{
    void (*hook)(void);
    if ((flags & IRQ_TIMER1) && (hook = gba_music_hook) != 0) hook();
    if (flags & IRQ_VBLANK) {
        gba_vblanks++;
        gba_key_latch |= (~(uint32_t)REG_KEYINPUT) & KEY_MASK;
        audio_vblank_mix();
        if ((hook = gba_vbl_hook) != 0) hook();    /* SP5 G-LD: a loading fade (loadfade.c, THUMB) */
    }
}

ROM_COLD void mixer_init(void)
{
    int i;
    for (i = 0; i < MIX_VOICES; i++) gba_mixer.voice[i].active = 0;
    for (i = 0; i < MIX_SAMPLES / 2; i++) gba_mixer.sum[i] = MIX_SUM0;
    for (i = 0; i < 2 * MIX_SAMPLES / 4; i++) gba_mixer.buf[i] = 0;
    REG_TM0CNT = 0;
    REG_TM0D = (uint16_t)(65536u - 1596u);          /* 16777216 / 1596 = 10512 Hz */
    REG_DMA1CNT = 0;
    REG_DMA1SAD = (uint32_t)gba_mixer.buf;
    REG_DMA1DAD = (uint32_t)&REG_FIFO_A;
    REG_DMA1CNT = DMA_DST_FIXED | DMA_REPEAT | DMA_32 | DMA_AT_FIFO | DMA_ENABLE;
    gba_mixer.playing = 1;
    REG_TM0CNT = TM_ENABLE;
}

ROM_COLD void gba_irq_init(void)
{
    REG_IME = 0;
    REG_DISPSTAT = DSTAT_VBL_IRQ;
    REG_IE = IRQ_VBLANK | IRQ_TIMER1;
    REG_IF = 0xFFFF;
    BIOS_IF = 0;
    REG_IME = 1;
}
