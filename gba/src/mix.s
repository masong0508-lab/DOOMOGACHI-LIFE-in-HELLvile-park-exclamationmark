@ mix.s - the DirectSound mixer's loops, hand-scheduled ARM in resident IWRAM (owner: gba).
@
@ void mix_frame(MixVoice *m, uint32_t *out)
@ One frame of samples from the active voices into out. irq.iwram.c calls it inside the VBlank interrupt, so its time
@ comes off every picture twice (or more).
@ A sample is clamp(sum of pcm * vol >> 4) over the voices. The sums (GbaMixer.sum, right behind the voices) are held
@ two a word: of every four samples the first and third share one word, the second and fourth the next, so one
@ multiply does two samples. Each half starts at 0x800 (MIX_SUM0); a sum below 0 borrows from the half above it. The
@ last pass sees in one test whether one of its four samples needs the clamp, takes the borrow back only then, and
@ leaves the sums at their start value for the next frame.
@ The harness compares every byte with a plain mixer (--check-mix).

    .equ SAMPLES,   176         @ audio_int.h MIX_SAMPLES
    .equ VOICES,    4           @ MIX_VOICES
    .equ MV_POS,    4           @ MixVoice: pcm 0, pos 4, step 8, len 12 (loaded together)
    .equ MV_VOL,    20
    .equ MV_ACTIVE, 21
    .equ MV_SIZE,   24

    .section .iwram, "ax", %progbits
    .arm
    .align 2
    .global mix_frame
    .type mix_frame, %function
mix_frame:
    stmfd   sp!, {r1, r4-r11, lr}
    add     lr, r0, #VOICES * MV_SIZE   @ the voices' end, the sums' start
    mov     r1, #0                      @ still 0 at the end: no voice was active
.Lvoice:
    ldrb    r6, [r0, #MV_ACTIVE]
    cmp     r6, #0
    beq     .Lnext
    mov     r1, lr
    ldmia   r0, {r2-r5}                 @ pcm, pos, step, len
    ldrb    r6, [r0, #MV_VOL]
    @ r12: where the frame ends. r7: up to where whole fours go, there or before it the last place with four samples
    mov     r7, #SAMPLES
    mla     r12, r7, r4, r3
    sub     r7, r5, r4
    sub     r7, r7, r4, lsl #1
    cmp     r7, r12
    movgt   r7, r12
    cmp     r3, r7
    bge     .Llast
.Lfour:
    add     r8, r2, r3, lsr #12
    ldrsb   r8, [r8]
    add     r3, r3, r4
    add     r9, r2, r3, lsr #12
    ldrsb   r9, [r9]
    add     r3, r3, r4
    add     r10, r2, r3, lsr #12
    ldrsb   r10, [r10]
    add     r3, r3, r4
    add     r11, r2, r3, lsr #12
    ldrsb   r11, [r11]
    add     r3, r3, r4
    add     r8, r8, r10, lsl #16
    add     r9, r9, r11, lsl #16
    ldmia   r1, {r10, r11}
    mla     r10, r8, r6, r10
    mla     r11, r9, r6, r11
    stmia   r1!, {r10, r11}
    cmp     r3, r7
    blt     .Lfour
.Llast:                                 @ a sound that ends in this frame: its last samples, three at most
    mov     r7, #0
1:  cmp     r3, r12
    cmplo   r3, r5
    bhs     2f
    add     r8, r2, r3, lsr #12
    ldrsb   r8, [r8]
    add     r3, r3, r4
    mul     r9, r8, r6
    and     r10, r7, #1
    ldr     r11, [r1, r10, lsl #2]
    movs    r7, r7, lsr #1              @ (the third one goes to a high half)
    addeq   r11, r11, r9
    addne   r11, r11, r9, lsl #16
    str     r11, [r1, r10, lsl #2]
    add     r7, r10, #1
    b       1b
2:  str     r3, [r0, #MV_POS]
    cmp     r3, r5
    movhs   r8, #0
    strhsb  r8, [r0, #MV_ACTIVE]
.Lnext:
    add     r0, r0, #MV_SIZE
    cmp     r0, lr
    bne     .Lvoice

    ldr     r2, [sp]
    mov     r12, #SAMPLES / 4
    cmp     r1, #0
    beq     .Lsilence
    ldr     r7, =0x00FF00FF
    ldr     r6, =0x80808080
    mov     r10, #0x08000000
    orr     r10, r10, #0x800
    mov     r11, r10
    mov     r8, r10, lsr #11            @ 0x00010001
.Lpack:
    ldmia   r0, {r3, r4}
    stmia   r0!, {r10, r11}
    orr     r5, r3, r4
    tst     r5, #0xF0000000
    tsteq   r5, #0xF000
    bne     .Lclamp
.Lpacked:
    and     r3, r7, r3, lsr #4
    and     r4, r7, r4, lsr #4
    orr     r3, r3, r4, lsl #8
    eor     r3, r3, r6
    str     r3, [r2], #4
    subs    r12, r12, #1
    bne     .Lpack
.Lexit:
    ldmfd   sp!, {r1, r4-r11, lr}
    bx      lr

.Lclamp:                                @ r3 and r4, each half into 0..0xFFF (from here on only bits 4-11 count)
    mov     r9, #2
3:  and     r5, r3, #0x8000
    add     r3, r3, r5, lsl #1          @ the borrow back
    orr     r5, r3, r3, lsr #1
    and     r5, r8, r5, lsr #12
    rsb     r5, r5, r5, lsl #16         @ ones where a half is out of range
    orr     r5, r3, r5
    and     r3, r8, r3, lsr #15
    rsb     r3, r3, r3, lsl #16         @ ones where it is below 0
    bic     r5, r5, r3
    mov     r3, r4
    mov     r4, r5
    subs    r9, r9, #1
    bne     3b
    b       .Lpacked

.Lsilence:
    mov     r3, #0
4:  str     r3, [r2], #4
    subs    r12, r12, #1
    bne     4b
    b       .Lexit
    .ltorg
    .size mix_frame, . - mix_frame
