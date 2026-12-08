@ Exact shadow/contact remapping in the already-loaded OW overlay.
@ void ow_shade(int x0, int x1, int y0, int y1, const uint8_t *cm)
@ Bounds are clipped by the caller. Zero is an ordinary source palette
@ index here. Odd edge pixels preserve their neighbouring byte; VRAM is
@ only written with halfword stores, never byte stores.
    .section .iwram_ow.shade, "ax", %progbits
    .arm
    .align 2
    .global ow_shade
    .type ow_shade, %function
ow_shade:
    cmp     r0, r1
    bxge    lr
    subs    r3, r3, r2                 @ rows
    bxle    lr
    stmfd   sp!, {r4-r8}
    ldr     r4, [sp, #20]              @ colour map
    ldr     r12, =gba_back
    ldr     r12, [r12]
    rsb     r2, r2, r2, lsl #4         @ y0 * 15
    add     r12, r12, r2, lsl #4
    bic     r5, r0, #1
    add     r5, r12, r5                @ first row's first halfword
    and     r8, r0, #1                 @ leading high byte
    sub     r6, r1, r0
    sub     r6, r6, r8
    mov     r6, r6, lsr #1             @ complete pairs per row
    tst     r1, #1
    orrne   r8, r8, #2                 @ trailing low byte
1:  mov     r0, r5
    tst     r8, #1
    beq     2f
    ldrh    r7, [r0]
    ldrb    r12, [r4, r7, lsr #8]
    and     r7, r7, #0xFF
    orr     r7, r7, r12, lsl #8
    strh    r7, [r0], #2
2:  movs    r2, r6
    beq     4f
3:  ldrh    r7, [r0]
    and     r12, r7, #0xFF
    ldrb    r12, [r4, r12]
    ldrb    r7, [r4, r7, lsr #8]
    orr     r12, r12, r7, lsl #8
    strh    r12, [r0], #2
    subs    r2, r2, #1
    bne     3b
4:  tst     r8, #2
    beq     5f
    ldrh    r7, [r0]
    and     r12, r7, #0xFF
    ldrb    r12, [r4, r12]
    bic     r7, r7, #0xFF
    orr     r7, r7, r12
    strh    r7, [r0]
5:  add     r5, r5, #240
    subs    r3, r3, #1
    bne     1b
    ldmfd   sp!, {r4-r8}
    bx      lr
    .size ow_shade, . - ow_shade
    .ltorg
