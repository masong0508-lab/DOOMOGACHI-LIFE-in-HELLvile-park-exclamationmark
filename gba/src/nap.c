/* nap.c - the GBA's real sleep mode for the pet's pocket nap (plat_ext.h
 * plat_pocket_nap; core/src/pet_extra.inc).
 *
 * The screen is blanked and the sound master switched off, then the BIOS
 * Stop call halts the CPU, the clock, the LCD and the timers. Only the
 * keypad interrupt can end it, and it is set to need L and R together so a
 * button pressed in a pocket does not wake the console. An emulator that
 * ignores Stop simply waits here for the same two buttons.
 */
#include "gba_plat.h"
#include "gba_hw.h"
#include "audio_int.h"
#include "doomo/plat_ext.h"

#define REG_KEYCNT_   (*(volatile uint16_t *)0x04000132)
#define SOUND_REGS    ((volatile uint16_t *)0x04000060)   /* the PSG's, 0x60..0x81: lost with the master off */
#define SOUND_N       17
#define REG_SOUND_ON  (*(volatile uint16_t *)0x04000084)
#define KEYCNT_IRQ    0x4000
#define KEYCNT_ALL    0x8000
#define FORCE_BLANK   0x0080
#define WAKE          (KEY_L | KEY_R)

static void __attribute__((noinline)) bios_stop(void)
{
#ifdef __thumb__
    __asm__ volatile("swi 3" : : : "r0", "r1", "r2", "r3", "cc", "memory");
#else
    __asm__ volatile("swi 3 << 16" : : : "r0", "r1", "r2", "r3", "cc", "memory");
#endif
}

int plat_pocket_nap(void)
{
    uint16_t psg[SOUND_N], dispcnt, ie;
    int i;
    if (gba_nodraw == 1) return 0;              /* a catch-up tick: the pet asks again */
    gba_log("GBA: pocket nap");
    gba_flip_settle();                          /* (with interrupts on: the VBlank presents it) */
    REG_IME = 0;
    dispcnt = REG_DISPCNT;
    ie = REG_IE;
    for (i = 0; i < SOUND_N; i++) psg[i] = SOUND_REGS[i];
    REG_DISPCNT = (uint16_t)(dispcnt | FORCE_BLANK);
    REG_SOUND_ON = 0;
    REG_KEYCNT_ = WAKE | KEYCNT_IRQ | KEYCNT_ALL;
    REG_IE = IRQ_KEYPAD;
    REG_IF = 0xFFFF;
    REG_IME = 1;
    do {
        bios_stop();
    } while (REG_KEYINPUT & WAKE);              /* 0 = held */
    REG_IME = 0;
    REG_KEYCNT_ = 0;
    REG_IF = 0xFFFF;
    REG_SOUND_ON = 0x0080;
    for (i = 0; i < SOUND_N; i++) SOUND_REGS[i] = psg[i];
    /* start the sample stream again at the top of a frame, in step with its VBlank half */
    while (REG_VCOUNT >= 160) { }
    while (REG_VCOUNT < 160) { }
    mixer_init();
    REG_DISPCNT = dispcnt;
    REG_IF = 0xFFFF;
    REG_IE = ie;
    REG_IME = 1;
    gba_key_latch = 0;
    gba_pacing_reset();
    gba_log("GBA: awake");
    return 1;
}
