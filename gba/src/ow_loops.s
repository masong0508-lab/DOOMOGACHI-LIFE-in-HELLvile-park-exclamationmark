@ ow_loops.s - overworld copy loops, ARM, in the overworld's IWRAM group
@ (owner: gba). The loops the house draws with too are in ow_pix.s.

    .section .iwram_ow, "ax", %progbits
    .arm
    .align 2

@ void ow_tile16(uint16_t *dst, const uint8_t *src, int rows)
@ Copy an unclipped 16-pixel-wide block: rows x 16 bytes from src (word
@ aligned, stride 16) to VRAM at dst (halfword aligned, stride 240 bytes).
    .global ow_tile16
    .type   ow_tile16, %function
ow_tile16:
    stmfd   sp!, {r4-r8}
    tst     r0, #2
    bne     2f
    @ dst word aligned: 4 words per row
1:  ldmia   r1!, {r4-r7}
    stmia   r0, {r4-r7}
    add     r0, r0, #240
    subs    r2, r2, #1
    bne     1b
    ldmfd   sp!, {r4-r8}
    bx      lr
    @ dst at +2: eight halfwords through DMA3 avoid realigning every row.
    @ Immediate DMA completes before the CPU resumes; SAD/DAD/CNT are
    @ consecutive registers, so one STM starts each exact 16-byte copy.
2:  mov     r3, #0x04000000
    add     r3, r3, #0xd4
    mov     r4, r1                     @ DMA3SAD
    mov     r5, r0                     @ DMA3DAD
    mov     r6, #0x80000000
    orr     r6, r6, #8                 @ DMA_ENABLE | DMA_16 | count 8
3:  stmia   r3, {r4-r6}
    add     r4, r4, #16
    add     r5, r5, #240
    subs    r2, r2, #1
    bne     3b
    ldmfd   sp!, {r4-r8}
    bx      lr
    .size   ow_tile16, . - ow_tile16

@ void ow_tile16_run(uint16_t *dst, const uint8_t *src, int rows, int tiles)
@ Halfword-aligned repeated ground tiles from a word-aligned source. Read
@ each 16-byte source row once, including when scrolling puts dst at +2.
@ Both counts are positive, and clipping is done by plat_overworld. Only
@ the Mode 4 overworld calls this helper, with OVL_OW already loaded.

    .align 2
    .global ow_tile16_run
    .type   ow_tile16_run, %function
ow_tile16_run:
    stmfd   sp!, {r4-r8}
    add     r3, r0, r3, lsl #4         @ exclusive row end
    tst     r0, #2
    bne     3f
1:  ldmia   r1!, {r4-r7}
    mov     r12, r0
2:  stmia   r12!, {r4-r7}
    cmp     r12, r3
    blo     2b
    add     r0, r0, #240
    add     r3, r3, #240
    subs    r2, r2, #1
    bne     1b
    ldmfd   sp!, {r4-r8}
    bx      lr
    @ One leading halfword aligns the complete run, not each tile.
    @ Rotate the repeated pattern by two pixels, emit whole words, then
    @ finish with 14 pixels. The final word's high half wraps to pixel 0.
3:  sub     r3, r3, #14                @ start of the final 14 pixels
4:  ldmia   r1!, {r4-r7}
    strh    r4, [r0]
    mov     r8, r4
    mov     r4, r4, lsr #16
    orr     r4, r4, r5, lsl #16
    mov     r5, r5, lsr #16
    orr     r5, r5, r6, lsl #16
    mov     r6, r6, lsr #16
    orr     r6, r6, r7, lsl #16
    mov     r7, r7, lsr #16
    orr     r7, r7, r8, lsl #16
    add     r12, r0, #2
    cmp     r12, r3
    bhs     6f                        @ also supports a one-tile run
5:  stmia   r12!, {r4-r7}
    cmp     r12, r3
    blo     5b
6:  stmia   r12!, {r4-r6}
    strh    r7, [r12]
    add     r0, r0, #240
    add     r3, r3, #240
    subs    r2, r2, #1
    bne     4b
    ldmfd   sp!, {r4-r8}
    bx      lr
    .size   ow_tile16_run, . - ow_tile16_run

@ void ow_build_tile(uint8_t *dst, const uint8_t *src, const uint8_t *cm)
@ Exact 64x64 texture downsample into a 16x16 EWRAM tile. Hoist frame
@ maps and thresholds; each packed Bayer row repeats every four pixels.
@ Source index zero is a colour here, not sprite transparency. OVL_OW
@ is loaded by the caller; tile-mode and absent textures use the C path.
    .global ow_build_tile
    .type   ow_build_tile, %function
ow_build_tile:
    stmfd   sp!, {r4-r10, lr}
    ldr     r4, =owf
    add     r4, r4, #28
    ldmia   r4, {r5-r8}               @ night, tint, night_map, tint_map
    add     r1, r1, #65               @ sample (1,1)
    mov     r9, #16
    @ Gameplay uses strength-specific maps with either zero or full
    @ coverage. In that case the Bayer phase cannot affect any texel.
    @ Retain the original loop for every other (including custom) value.
    orr     r3, r5, r6
    bics    r3, r3, #16
    beq     3f
    ldr     r4, =ow_bayer             @ word aligned; one word per y phase
1:  rsb     r10, r9, #16
    and     r10, r10, #3
    ldr     r10, [r4, r10, lsl #2]
    mov     r12, #16
2:  ldrb    r3, [r1], #4
    ldrb    r3, [r2, r3]
    and     lr, r10, #255
    cmp     lr, r5
    ldrltb  r3, [r7, r3]
    cmp     lr, r6
    ldrltb  r3, [r8, r3]
    strb    r3, [r0], #1
    mov     r10, r10, ror #8
    subs    r12, r12, #1
    bne     2b
    add     r1, r1, #192              @ four source rows per output row
    subs    r9, r9, #1
    bne     1b
    ldmfd   sp!, {r4-r10, lr}
    bx      lr
    @ The same samples, maps and byte stores, without per-texel Bayer
    @ extraction or rotation. No new scratch, tables or stack words.
3:  mov     r12, #16
4:  ldrb    r3, [r1], #4
    ldrb    r3, [r2, r3]
    cmp     r5, #0
    ldrneb  r3, [r7, r3]
    cmp     r6, #0
    ldrneb  r3, [r8, r3]
    strb    r3, [r0], #1
    subs    r12, r12, #1
    bne     4b
    add     r1, r1, #192
    subs    r9, r9, #1
    bne     3b
    ldmfd   sp!, {r4-r10, lr}
    bx      lr
    .size   ow_build_tile, . - ow_build_tile
    .ltorg
