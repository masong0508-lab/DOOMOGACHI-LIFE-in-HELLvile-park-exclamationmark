@ blit2_rows.s - the inner loops of the UI group's scale-2 blit (blit2.c; docs/GBA.md "The concerts at 30").
@ Four source pixels come in one load (EWRAM's bus is 16 bits: a word is 6 cycles, four bytes 12) and are taken apart
@ in registers; each lands on its own halfword of two rows: ~10 cycles a source pixel, ~14 on an odd x (~22 in C).
    .section .iwram_ui, "ax", %progbits
    .arm
    .align  2

@ void vid_blit2_even(volatile uint16_t *a, const uint32_t *s, int words): source pixel j on halfword j of the row a
@ and of the row below it; index 0 is transparent.
    .global vid_blit2_even
    .type   vid_blit2_even, %function
vid_blit2_even:
    stmfd   sp!, {r4, lr}
.Lev_loop:
    ldr     r3, [r1], #4
    cmp     r3, #0
    beq     .Lev_next
    ands    r12, r3, #0xFF
    orrne   r12, r12, r12, lsl #8
    strneh  r12, [r0]
    strneh  r12, [r0, #240]
    ands    r12, r3, #0xFF00
    orrne   r12, r12, r12, lsr #8
    strneh  r12, [r0, #2]
    strneh  r12, [r0, #242]
    ands    r12, r3, #0xFF0000
    movne   r12, r12, lsr #16
    orrne   r12, r12, r12, lsl #8
    strneh  r12, [r0, #4]
    strneh  r12, [r0, #244]
    movs    r12, r3, lsr #24
    orrne   r12, r12, r12, lsl #8
    strneh  r12, [r0, #6]
    strneh  r12, [r0, #246]
.Lev_next:
    add     r0, r0, #8
    subs    r2, r2, #1
    bne     .Lev_loop
    ldmfd   sp!, {r4, lr}
    bx      lr
    .size   vid_blit2_even, . - vid_blit2_even

@ uint32_t vid_blit2_odd(volatile uint16_t *a, const uint32_t *s, int words, uint32_t carry): an odd x. A halfword
@ holds two neighbouring source pixels: the one before s (carry) and s[0], then s[0] and s[1] ... Returns the last
@ pixel, the next halfword's left one. A half-transparent halfword is merged with the page.
    .macro PUT_ODD off
    tst     r12, #0xFF
    tstne   r12, #0xFF00
    strneh  r12, [r0, #\off]
    strneh  r12, [r0, #\off + 240]
    bne     1f
    cmp     r12, #0
    addne   r5, r0, #\off
    blne    .Lod_merge
1:
    .endm

    .global vid_blit2_odd
    .type   vid_blit2_odd, %function
vid_blit2_odd:
    stmfd   sp!, {r4-r6, lr}
.Lod_loop:
    ldr     r4, [r1], #4
    orrs    r12, r3, r4
    beq     .Lod_next
    and     r12, r4, #0xFF
    orr     r12, r3, r12, lsl #8
    PUT_ODD 0
    mov     r12, r4, lsl #16
    mov     r12, r12, lsr #16
    PUT_ODD 2
    mov     r12, r4, lsl #8
    mov     r12, r12, lsr #16
    PUT_ODD 4
    mov     r12, r4, lsr #16
    PUT_ODD 6
.Lod_next:
    mov     r3, r4, lsr #24
    add     r0, r0, #8
    subs    r2, r2, #1
    bne     .Lod_loop
    mov     r0, r3
    ldmfd   sp!, {r4-r6, lr}
    bx      lr
.Lod_merge:                             @ r12: one opaque byte, r5: the halfword on the first row
    tst     r12, #0xFF
    ldrh    r6, [r5]
    andne   r6, r6, #0xFF00
    andeq   r6, r6, #0xFF
    orr     r6, r6, r12
    strh    r6, [r5]
    ldrh    r6, [r5, #240]
    andne   r6, r6, #0xFF00
    andeq   r6, r6, #0xFF
    orr     r6, r6, r12
    strh    r6, [r5, #240]
    bx      lr
    .size   vid_blit2_odd, . - vid_blit2_odd

#ifndef DOOMO_HOOF_SLICE               /* (Hoof has no concerts: the group's room is its park's) */
@ void vid_wordrows(uint32_t *page, const uint8_t *head, const uint32_t *px, int rows): a picture of whole words (its x
@ is a multiple of 4), row by row from page: head holds each row's first word and its number of words, px those words;
@ index 0 is transparent (concert_int.h SingPic: the concert's lead). ~18 cycles for four opaque pixels.
    .macro HALF_KEY off                 @ r12: a halfword's two pixels
    tst     r12, #0xFF
    tstne   r12, #0xFF00
    strneh  r12, [r5, #\off]
    bne     1f
    cmp     r12, #0
    beq     1f
    ldrh    lr, [r5, #\off]
    tst     r12, #0xFF
    andne   lr, lr, #0xFF00
    andeq   lr, lr, #0xFF
    orr     lr, lr, r12
    strh    lr, [r5, #\off]
1:
    .endm

    .global vid_wordrows
    .type   vid_wordrows, %function
vid_wordrows:
    stmfd   sp!, {r4-r8, lr}
    ldr     r7, =0x01010101
.Lwr_row:
    ldrb    r5, [r1], #1
    ldrb    r6, [r1], #1
    cmp     r6, #0
    beq     .Lwr_next
    add     r5, r0, r5, lsl #2
.Lwr_word:
    ldr     r4, [r2], #4
    sub     r12, r4, r7
    bic     r12, r12, r4
    tst     r12, r7, lsl #7             @ a zero byte: a transparent pixel among the four
    streq   r4, [r5]
    bne     .Lwr_mixed
.Lwr_step:
    add     r5, r5, #4
    subs    r6, r6, #1
    bne     .Lwr_word
.Lwr_next:
    add     r0, r0, #240
    subs    r3, r3, #1
    bne     .Lwr_row
    ldmfd   sp!, {r4-r8, lr}
    bx      lr
.Lwr_mixed:
    cmp     r4, #0
    beq     .Lwr_step
    mov     r12, r4, lsl #16
    mov     r12, r12, lsr #16
    HALF_KEY 0
    mov     r12, r4, lsr #16
    HALF_KEY 2
    b       .Lwr_step
    .size   vid_wordrows, . - vid_wordrows

@ void vid_maskrows(uint32_t *page, const uint16_t *mask, int rows, int shift, uint32_t color4): a silhouette 16 pixels
@ wide in one colour, bit i of a row's mask the pixel i + shift (0..3) from page: the concert's back rows.
    .global vid_maskrows
    .type   vid_maskrows, %function
vid_maskrows:
    stmfd   sp!, {r4-r8, lr}
    ldr     r4, [sp, #24]               @ the colour in four bytes
.Lmr_row:
    ldrh    r5, [r1], #2
    movs    r5, r5, lsl r3
    mov     r6, r0
    beq     .Lmr_next
.Lmr_word:
    and     r7, r5, #15
    cmp     r7, #15
    streq   r4, [r6]
    beq     .Lmr_step
    cmp     r7, #0
    beq     .Lmr_step
    and     r8, r7, #3
    cmp     r8, #3
    streqh  r4, [r6]
    beq     2f
    cmp     r8, #0
    beq     2f
    ldrh    lr, [r6]
    cmp     r8, #1
    andeq   lr, lr, #0xFF00
    andne   lr, lr, #0xFF
    andeq   r12, r4, #0xFF
    andne   r12, r4, #0xFF00
    orr     lr, lr, r12
    strh    lr, [r6]
2:  mov     r8, r7, lsr #2
    cmp     r8, #3
    streqh  r4, [r6, #2]
    beq     .Lmr_step
    cmp     r8, #0
    beq     .Lmr_step
    ldrh    lr, [r6, #2]
    cmp     r8, #1
    andeq   lr, lr, #0xFF00
    andne   lr, lr, #0xFF
    andeq   r12, r4, #0xFF
    andne   r12, r4, #0xFF00
    orr     lr, lr, r12
    strh    lr, [r6, #2]
.Lmr_step:
    add     r6, r6, #4
    movs    r5, r5, lsr #4
    bne     .Lmr_word
.Lmr_next:
    add     r0, r0, #240
    subs    r2, r2, #1
    bne     .Lmr_row
    ldmfd   sp!, {r4-r8, lr}
    bx      lr
    .ltorg
    .size   vid_maskrows, . - vid_maskrows

@ void vid_checker_rows(uint8_t *row, int x0, int x1, int rows, uint32_t color): a narrow checker (at most 33 pixels
@ wide, on the screen whole) from screen row `row`: the pixels x0, x0 + 2 ... < x1, one further on every second row.
@ The light beams' bands (blit2.c vid_beam_ui): an unrolled word step entered at the row's length.
    .macro RMW_HALF
    ldrh    lr, [r5]
    and     lr, lr, r7
    orr     lr, lr, r8
    strh    lr, [r5], #2
    .endm

    .global vid_checker_rows
    .type   vid_checker_rows, %function
vid_checker_rows:
    stmfd   sp!, {r4-r9, lr}
    ldr     r4, [sp, #28]
    orr     r4, r4, r4, lsl #16         @ the colour on even pixels
    mov     r9, #1
.Lcr_row:
    subs    r6, r2, r1
    ble     .Lcr_next
    add     r6, r6, #1
    mov     r6, r6, lsr #1              @ halfwords
    bic     r5, r1, #1
    add     r5, r0, r5
    tst     r1, #1
    ldr     r7, =0x00FF00FF
    movne   r8, r4, lsl #8
    moveq   r8, r4
    mvneq   r7, r7
    tst     r5, #2
    beq     1f
    RMW_HALF
    subs    r6, r6, #1
    beq     .Lcr_next
1:  movs    r12, r6, lsr #1             @ words; carry: one halfword more
    rsb     r12, r12, #8
    add     pc, pc, r12, lsl #4
    nop
    .rept 8
    ldr     lr, [r5]
    and     lr, lr, r7
    orr     lr, lr, r8
    str     lr, [r5], #4
    .endr
    tst     r6, #1
    beq     .Lcr_next
    RMW_HALF
.Lcr_next:
    add     r1, r1, r9
    rsb     r9, r9, #0
    add     r0, r0, #240
    subs    r3, r3, #1
    bne     .Lcr_row
    ldmfd   sp!, {r4-r9, lr}
    bx      lr
    .ltorg
    .size   vid_checker_rows, . - vid_checker_rows
#endif
