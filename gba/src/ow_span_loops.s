@ Exact row-bounded static sprite colour mapping. OVL_OW is loaded
@ before entry. Original source zero remains transparent even when the
@ colour map sends a nonzero source to palette zero. Aligned source word
@ lookaround is the same bounded read as ow_spr_rows and ow_out.
    .arm
    .align 2

    .macro MAP_QUAD
    and     r12, r11, #0xFF
    ldrb    r4, [r6, r12]
    and     r12, r11, #0xFF00
    ldrb    r12, [r7, r12, lsr #8]
    orr     r4, r4, r12, lsl #8
    mov     r11, r11, lsr #16
    and     r12, r11, #0xFF
    ldrb    r12, [r8, r12]
    orr     r4, r4, r12, lsl #16
    mov     r11, r11, lsr #8
    ldrb    r12, [r9, r11]
    orr     r4, r4, r12, lsl #24
    .endm

@ One mapped pair. The input zero tests precede colormap lookup, so a
@ nonzero source mapped to palette zero still overwrites the destination.
    .macro SP_PAIR qa, qb, off, lbl
    ands    r12, r11, #0xFF
    beq     \lbl\()_a0
    tst     r11, #0xFF00
    ldrb    r12, [\qa, r12]
    beq     \lbl\()_b0
    and     lr, r11, #0xFF00
    ldrb    lr, [\qb, lr, lsr #8]
    orr     r12, r12, lr, lsl #8
    strh    r12, [r0, #\off]
\lbl\()_done:
    .endm
    .macro SP_PAIR_COLD qb, off, lbl
\lbl\()_b0:
    ldrh    lr, [r0, #\off]
    and     lr, lr, #0xFF00
    orr     r12, r12, lr
    strh    r12, [r0, #\off]
    b       \lbl\()_done
\lbl\()_a0:
    ands    lr, r11, #0xFF00
    beq     \lbl\()_done
    ldrb    lr, [\qb, lr, lsr #8]
    ldrh    r12, [r0, #\off]
    and     r12, r12, #0xFF
    orr     r12, r12, lr, lsl #8
    strh    r12, [r0, #\off]
    b       \lbl\()_done
    .endm

@ OwSpanJob: dst/src/x/rows/stride/phase at 0..20, screen-phase q at24,
@ row bounds pointer at88. All rows are vertically clipped by the caller.
@ Each row trims and clips once, then stays in registers through its copy.
    .section .iwram_ow.batch, "ax", %progbits
    .align 2
    .global ow_span_rows
    .type ow_span_rows, %function
ow_span_rows:
    stmfd   sp!, {r0, r4-r11, lr}
    sub     sp, sp, #8                 @ flags, remaining pixel count; j at+8
.Lsp_row:
    ldr     lr, [sp, #8]
    ldr     r12, [lr, #20]
    add     r6, lr, #24
    add     r6, r6, r12, lsl #4
    ldmia   r6, {r6-r9}
    ldr     r2, [lr, #88]
    ldrb    r3, [r2], #1
    ldrb    r12, [r2], #1
    str     r2, [lr, #88]
    str     r12, [sp]
    and     r2, r12, #127
    cmp     r3, r2
    bge     .Lsp_next
    ldr     r10, [lr, #8]              @ image x
    add     r3, r3, r10                @ first visible screen column
    add     r2, r2, r10                @ last exclusive column
    cmp     r3, #0
    movlt   r3, #0
    cmp     r2, #240
    movgt   r2, #240
    cmp     r3, r2
    bge     .Lsp_next
    ldr     r0, [lr]
    ldr     r1, [lr, #4]
    sub     r12, r3, r10
    add     r1, r1, r12
    add     r0, r0, r3
    sub     r2, r2, r3
    and     r3, r3, #3
    tst     r3, #1
    beq     .Lsp_even
    ldrb    r12, [r1], #1              @ odd leading edge: one real texel
    cmp     r12, #0
    beq     .Lsp_lead_done
    cmp     r3, #1
    ldreqb  r12, [r7, r12]
    ldrneb  r12, [r9, r12]
    ldrh    lr, [r0, #-1]
    and     lr, lr, #0xFF
    orr     lr, lr, r12, lsl #8
    strh    lr, [r0, #-1]
.Lsp_lead_done:
    add     r0, r0, #1
    add     r3, r3, #1
    and     r3, r3, #3
    subs    r2, r2, #1
    beq     .Lsp_next
.Lsp_even:
    tst     r3, #2                    @ rotate the row tables to its x phase
    beq     .Lsp_tables
    mov     r12, r6
    mov     r6, r8
    mov     r8, r12
    mov     r12, r7
    mov     r7, r9
    mov     r9, r12
.Lsp_tables:
    str     r2, [sp, #4]
    and     r3, r1, #3
    bic     r1, r1, #3
    mov     r3, r3, lsl #3
    rsb     r10, r3, #32
    ldr     r4, [r1], #4
    movs    r2, r2, lsr #2
    beq     .Lsp_tail
    ldr     r12, [sp]
    tst     r12, #128
    beq     .Lsp_mixed
    tst     r0, #2
    bne     .Lsp_opaque_pairs
.Lsp_opaque_words:
    ldr     r5, [r1], #4
    mov     r11, r4, lsr r3
    orr     r11, r11, r5, lsl r10
    MAP_QUAD
    str     r4, [r0], #4
    mov     r4, r5
    subs    r2, r2, #1
    bne     .Lsp_opaque_words
    b       .Lsp_tail
.Lsp_opaque_pairs:
    ldr     r5, [r1], #4
    mov     r11, r4, lsr r3
    orr     r11, r11, r5, lsl r10
    MAP_QUAD
    strh    r4, [r0], #2
    mov     r4, r4, lsr #16
    strh    r4, [r0], #2
    mov     r4, r5
    subs    r2, r2, #1
    bne     .Lsp_opaque_pairs
    b       .Lsp_tail
.Lsp_mixed:
    ldr     r5, [r1], #4
    mov     r11, r4, lsr r3
    orrs    r11, r11, r5, lsl r10
    beq     .Lsp_mixed_next
    SP_PAIR r6, r7, 0, .Lspm0
    movs    r11, r11, lsr #16
    beq     .Lsp_mixed_next
    SP_PAIR r8, r9, 2, .Lspm1
.Lsp_mixed_next:
    add     r0, r0, #4
    mov     r4, r5
    subs    r2, r2, #1
    bne     .Lsp_mixed
.Lsp_tail:
    ldr     r2, [sp, #4]
    ands    r2, r2, #3
    beq     .Lsp_next
    ldr     r5, [r1]
    mov     r11, r4, lsr r3
    orr     r11, r11, r5, lsl r10
    rsb     r12, r2, #4
    mov     r12, r12, lsl #3
    mov     r11, r11, lsl r12
    movs    r11, r11, lsr r12
    beq     .Lsp_next
    SP_PAIR r6, r7, 0, .Lspt0
    movs    r11, r11, lsr #16
    beq     .Lsp_next
    SP_PAIR r8, r9, 2, .Lspt1
.Lsp_next:
    ldr     lr, [sp, #8]
    ldmia   lr, {r0-r5}
    add     r0, r0, #240
    add     r1, r1, r4
    add     r5, r5, #1
    and     r5, r5, #3
    subs    r3, r3, #1
    stmia   lr, {r0-r5}
    bgt     .Lsp_row
    add     sp, sp, #8
    ldmfd   sp!, {r0, r4-r11, lr}
    bx      lr
    SP_PAIR_COLD r7, 0, .Lspm0
    SP_PAIR_COLD r9, 2, .Lspm1
    SP_PAIR_COLD r7, 0, .Lspt0
    SP_PAIR_COLD r9, 2, .Lspt1
    .size ow_span_rows, . - ow_span_rows

@ Raw/identity spans: row state stays in registers for the entire image.
@ r8 source row, r9 destination row, r10 stride, r11 bounds, r12 image x.
@ The source end pointer and selected row entry are the stack loop state.
@ phase selects the aligned, wholly-in-view bounds path. Other rows clip
@ before reading; original zero remains transparent in mixed rows.
    .section .iwram_ow.raw, "ax", %progbits
    .align 2
    .macro RAW_PAIR off, lbl
    ands    r7, r6, #0xFF
    beq     \lbl\()_a0
    tst     r6, #0xFF00
    beq     \lbl\()_b0
    strh    r6, [r0, #\off]
\lbl\()_done:
    .endm
    .macro RAW_PAIR_COLD off, lbl
\lbl\()_b0:
    ldrh    lr, [r0, #\off]
    and     lr, lr, #0xFF00
    orr     r7, r7, lr
    strh    r7, [r0, #\off]
    b       \lbl\()_done
\lbl\()_a0:
    ands    lr, r6, #0xFF00
    beq     \lbl\()_done
    ldrh    r7, [r0, #\off]
    and     r7, r7, #0xFF
    orr     r7, r7, lr
    strh    r7, [r0, #\off]
    b       \lbl\()_done
    .endm
    .global ow_raw_span_rows
    .type ow_raw_span_rows, %function
ow_raw_span_rows:
    stmfd   sp!, {r4-r11, lr}
    sub     sp, sp, #8
    ldr     r8, [r0, #4]
    ldr     r9, [r0]
    ldr     r10, [r0, #16]
    ldr     r11, [r0, #88]
    ldr     r12, [r0, #8]
    ldr     lr, [r0, #12]
    ldr     r3, [r0, #20]
    mla     r7, lr, r10, r8
    str     r7, [sp]
    adr     r4, .Lraw_row
    cmp     r3, #0
    adrne   r4, .Lraw_inview
    str     r4, [sp, #4]
    bx      r4
.Lraw_inview:
    ldrh    r6, [r11], #2
    and     r1, r6, #255
    mov     r6, r6, lsr #8
    and     r2, r6, #127
    subs    r2, r2, r1
    ble     .Lraw_next
    add     r3, r1, r12
    add     r0, r9, r3
    add     r1, r8, r1
    b       .Lraw_edge
.Lraw_row:
    ldrb    r1, [r11], #1
    ldrb    r6, [r11], #1
    and     r2, r6, #127
    cmp     r1, r2
    bge     .Lraw_next
    add     r3, r1, r12
    add     r2, r2, r12
    cmp     r3, #0
    movlt   r3, #0
    cmp     r2, #240
    movgt   r2, #240
    cmp     r3, r2
    bge     .Lraw_next
    add     r0, r9, r3
    sub     r1, r3, r12
    add     r1, r8, r1
    sub     r2, r2, r3
.Lraw_edge:
    tst     r3, #1
    beq     .Lraw_even
    ldrb    r4, [r1], #1
    cmp     r4, #0
    beq     .Lraw_lead_done
    ldrh    r5, [r0, #-1]
    and     r5, r5, #0xFF
    orr     r5, r5, r4, lsl #8
    strh    r5, [r0, #-1]
.Lraw_lead_done:
    add     r0, r0, #1
    subs    r2, r2, #1
    beq     .Lraw_next
.Lraw_even:
    tst     r6, #128
    beq     .Lraw_funnel
    eor     r3, r1, r0
    tst     r3, #3
    beq     .Lraw_congruent
.Lraw_funnel:
    and     r3, r1, #3
    bic     r1, r1, #3
    mov     r3, r3, lsl #3
    rsb     r7, r3, #32
    ldr     r4, [r1], #4
    subs    r2, r2, #4
    blt     .Lraw_tail
    tst     r6, #128
    beq     .Lraw_mixed
    tst     r0, #2
    bne     .Lraw_pairs
    cmp     r3, #0
    beq     .Lraw_aligned
.Lraw_words:
    ldr     r5, [r1], #4
    mov     r6, r4, lsr r3
    orr     r6, r6, r5, lsl r7
    str     r6, [r0], #4
    mov     r4, r5
    subs    r2, r2, #4
    bge     .Lraw_words
    b       .Lraw_tail
.Lraw_aligned:
    str     r4, [r0], #4
    ldr     r4, [r1], #4
    subs    r2, r2, #4
    bge     .Lraw_aligned
    b       .Lraw_tail
.Lraw_pairs:
    ldr     r5, [r1], #4
    mov     r6, r4, lsr r3
    orr     r6, r6, r5, lsl r7
    strh    r6, [r0], #2
    mov     r6, r6, lsr #16
    strh    r6, [r0], #2
    mov     r4, r5
    subs    r2, r2, #4
    bge     .Lraw_pairs
    b       .Lraw_tail
.Lraw_mixed:
    ldr     r5, [r1], #4
    rsb     r7, r3, #32
    mov     r6, r4, lsr r3
    orrs    r6, r6, r5, lsl r7
    beq     .Lraw_mixed_next
    RAW_PAIR 0, .Lrm0
    movs    r6, r6, lsr #16
    beq     .Lraw_mixed_next
    RAW_PAIR 2, .Lrm1
.Lraw_mixed_next:
    add     r0, r0, #4
    mov     r4, r5
    subs    r2, r2, #4
    bge     .Lraw_mixed
.Lraw_tail:
    adds    r2, r2, #4
    beq     .Lraw_next
    ldr     r5, [r1]
    rsb     r7, r3, #32
    mov     r6, r4, lsr r3
    orr     r6, r6, r5, lsl r7
    rsb     r5, r2, #4
    mov     r5, r5, lsl #3
    mov     r6, r6, lsl r5
    movs    r6, r6, lsr r5
    beq     .Lraw_next
    RAW_PAIR 0, .Lrt0
    movs    r6, r6, lsr #16
    beq     .Lraw_next
    RAW_PAIR 2, .Lrt1
.Lraw_next:
    add     r8, r8, r10
    add     r9, r9, #240
    ldr     lr, [sp]
    cmp     r8, lr
    ldrlo   pc, [sp, #4]
    add     sp, sp, #8
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
    RAW_PAIR_COLD 0, .Lrm0
    RAW_PAIR_COLD 2, .Lrm1
    RAW_PAIR_COLD 0, .Lrt0
    RAW_PAIR_COLD 2, .Lrt1

@ The padded phase variants make source and destination congruent mod4
@ on every row. One halfword peel makes both word aligned; whole opaque
@ blocks then copy sixteen pixels at a time with no funnel or zero tests.
@ This is also valid for any original row that happens to be congruent.
.Lraw_congruent:
    tst     r0, #2
    beq     .Lraw_block16
    cmp     r2, #2
    blo     .Lraw_one
    ldrh    r4, [r1], #2
    strh    r4, [r0], #2
    subs    r2, r2, #2
    beq     .Lraw_next
.Lraw_block16:
    subs    r2, r2, #16
    blt     .Lraw_block4_start
.Lraw_copy16:
    ldmia   r1!, {r4-r7}
    stmia   r0!, {r4-r7}
    subs    r2, r2, #16
    bge     .Lraw_copy16
.Lraw_block4_start:
    add     r2, r2, #16
    subs    r2, r2, #4
    blt     .Lraw_small
.Lraw_copy4:
    ldr     r4, [r1], #4
    str     r4, [r0], #4
    subs    r2, r2, #4
    bge     .Lraw_copy4
.Lraw_small:
    adds    r2, r2, #4
    beq     .Lraw_next
    cmp     r2, #2
    blo     .Lraw_one
    ldrh    r4, [r1], #2
    strh    r4, [r0], #2
    subs    r2, r2, #2
    beq     .Lraw_next
.Lraw_one:
    ldrb    r4, [r1]
    ldrh    r5, [r0]
    and     r5, r5, #0xFF00
    orr     r4, r4, r5
    strh    r4, [r0]
    b       .Lraw_next
    .size ow_raw_span_rows, . - ow_raw_span_rows
