@ video_loops.s - the 2D layer's span fill, ARM in IWRAM (owner: gba).

    .section .iwram, "ax", %progbits
    .arm
    .align 2

@ void plat_rect(int x, int y, int w, int h, uint8_t color)   (platform.h)
@ Clips against the screen and tail-calls the fill: vid_rect_full (DMA)
@ for full-width rects, else vid_rect. Nothing is drawn on a skipped
@ catch-up tick (gba_nodraw); colour index 0 means PAL_BLACK. The colour
@ argument's stack slot is handed on (rewritten) to the fill routine.
    .global plat_rect
    .type   plat_rect, %function
plat_rect:
    ldr     r12, =gba_nodraw
    ldr     r12, [r12]
    cmp     r12, #0
    bne     plat_rect_nz                @ (not taken on the Mode 4 path)
    .global plat_rect_m4
plat_rect_m4:                           @ the Mode 4 path (plat_rect_slow)
    add     r2, r0, r2                  @ x1
    add     r3, r1, r3                  @ y1
    bic     r0, r0, r0, asr #31         @ x0 = max(x, 0)
    bic     r1, r1, r1, asr #31         @ y0 = max(y, 0)
    cmp     r2, #240
    movgt   r2, #240
    cmp     r3, #160
    movgt   r3, #160
    cmp     r2, r0
    cmpgt   r3, r1
    bxle    lr                          @ nothing on screen
    ldrb    r12, [sp]                   @ colour
    cmp     r12, #0
    moveq   r12, #1                     @ PAL_BLACK
    str     r12, [sp]
    cmp     r0, #0
    cmpeq   r2, #240
    ldreq   r12, =vid_rect_full         @ ROM (THUMB): interworking jump
    bxeq    r12
    b       vid_rect
@ gba_nodraw != 0: a skipped catch-up tick draws nothing; G5: a tile frame
@ (GBA_NODRAW_CANVAS) fills into the canvas (ARM, the IWRAM 2D group, loaded
@ then); the estimate and a frame's first draw take the slow path (ROM,
@ THUMB: canvas.c), which calls plat_rect_m4 back
plat_rect_nz:
    cmp     r12, #1
    bxeq    lr
    cmp     r12, #2
    ldreq   r12, =cv_rect_fast
    bxeq    r12
    @ G2-EX: inside plat_clip (stage.c): the room group's clipped fill (plat_clip loaded the group)
    cmp     r12, #7
    ldreq   r12, =stage_clip_rect
    bxeq    r12
    @ G7: panels up (GBA_NODRAW_PANEL, panel.c): a rect that cannot touch
    @ them (pn_box, their bounding box; the whole screen while one is drawn)
    @ takes the Mode 4 path as if nothing were up
    cmp     r12, #5
    bne     2f
    push    {r4-r7}
    ldr     r12, =pn_box
    ldmia   r12, {r4-r7}                @ x0, y0, x1, y1
    add     r12, r0, r2                 @ x + w
    cmp     r12, r4
    cmpgt   r6, r0                      @ x + w > x0 && x1 > x
    addgt   r12, r1, r3                 @ y + h
    cmpgt   r12, r5
    cmpgt   r7, r1                      @ && y + h > y0 && y1 > y
    ble     .Lrect_panel_clear
    @ The objective's animated star is redrawn wholly inside a hole.
    @ panel.c proves this entire box cannot spoil any shown panel, and
    @ disables it during capture/put/suspension. Avoid the C tracking
    @ path only when the complete requested rectangle lies inside it.
    ldr     r12, =pn_hole
    ldmia   r12, {r4-r7}
    cmp     r0, r4
    cmpge   r1, r5
    addge   r12, r0, r2
    cmpge   r6, r12
    addge   r12, r1, r3
    cmpge   r7, r12
    pop     {r4-r7}
    bge     plat_rect_m4
2:  ldr     r12, =plat_rect_slow
    bx      r12
.Lrect_panel_clear:
    pop     {r4-r7}
    b       plat_rect_m4
    .size   plat_rect, . - plat_rect
    .ltorg

@ void plat_rect_run(const void *list, int n)   (island I3: fp_island_gfx.c, weak there; n >= 1, Mode 4 only:
@ the caller tests gba_nodraw == 0)
@ Draw n recorded rects in one call: 8-byte entries {int16 x, int16 y, u8 w, u8 h, u8 colour, u8 flag}, each
@ through plat_rect_m4 (the clip and fill of plat_rect without its call and gba_nodraw test and the thumb veneer).
    .global plat_rect_run
    .type   plat_rect_run, %function
plat_rect_run:
    stmfd   sp!, {r4, r5, lr}
    sub     sp, sp, #4                  @ the colour slot plat_rect_m4 reads at [sp]
    mov     r4, r0
    mov     r5, r1
1:  ldrsh   r0, [r4]                    @ x
    ldrsh   r1, [r4, #2]                @ y
    ldrb    r2, [r4, #4]                @ w
    ldrb    r3, [r4, #5]                @ h
    ldrb    r12, [r4, #6]               @ colour
    add     r4, r4, #8
    str     r12, [sp]
    bl      plat_rect_m4
    subs    r5, r5, #1
    bne     1b
    add     sp, sp, #4
    ldmfd   sp!, {r4, r5, lr}
    bx      lr

@ void vid_rect(int x0, int y0, int x1, int y1, uint32_t color)
@ Fill [x0, x1) x [y0, y1) of the back page (already clipped, non-empty).
@ Mode 4 VRAM takes halfword / word writes only: an odd first or last
@ pixel is a halfword read-modify-write; the middle is halfwords to word
@ alignment, then 16-byte stm bursts and words. The core's UI draws
@ thousands of small spans a frame, so the per-row overhead is kept low.
    .global vid_rect
    .type   vid_rect, %function
vid_rect:
    sub     r12, r2, #1
    eor     r12, r12, r0
    bics    r12, r12, #1               @ endpoints in the same halfword?
    bne     1f
    @ One halfword per row: single dots, vertical lines and aligned
    @ two-pixel spans can all fill directly without a stack frame.
    sub     r2, r2, r0                 @ width
    rsb     r12, r1, r1, lsl #4         @ y0 * 15
    sub     r1, r3, r1                 @ rows
    ldr     r3, =gba_back
    ldr     r3, [r3]
    add     r3, r3, r12, lsl #4         @ row y0
    add     r3, r3, r0
    bic     r3, r3, #1                 @ address of the halfword
    ldrb    r12, [sp]                  @ colour
    cmp     r2, #2
    beq     3f
    tst     r0, #1
    moveq   r0, #0xFF00                @ preserve the high byte
    movne   r0, #0xFF                  @ preserve the low byte
    movne   r12, r12, lsl #8
2:  ldrh    r2, [r3]
    and     r2, r2, r0
    orr     r2, r2, r12
    strh    r2, [r3], #240
    subs    r1, r1, #1
    bne     2b
    bx      lr
3:  orr     r12, r12, r12, lsl #8
4:  strh    r12, [r3], #240
    subs    r1, r1, #1
    bne     4b
    bx      lr
1:  sub     r12, r2, r0                 @ narrow spans (< 32 px): word masks
    cmp     r12, #32
    blt     vid_rect_narrow
    stmfd   sp!, {r4-r9, lr}
    ldr     r12, [sp, #28]              @ color
    and     r12, r12, #0xFF
    sub     r3, r3, r1                  @ rows
    sub     r2, r2, r0                  @ width
    ldr     r4, =gba_back
    ldr     r4, [r4]
    rsb     r5, r1, r1, lsl #4          @ y0 * 15
    add     r4, r4, r5, lsl #4          @ + y0 * 240
    add     r4, r4, r0                  @ byte address of (x0, y0)
    mov     r0, r12, lsl #8             @ c << 8  (odd first pixel)
    mov     r1, r12                     @ c       (odd last pixel)
    orr     r12, r12, r12, lsl #8
    orr     r12, r12, r12, lsl #16      @ c in all four bytes
    mov     r8, r12
    mov     r9, r12
    mov     lr, r12
.Lr_row:
    mov     r6, r2                      @ n
    tst     r4, #1
    moveq   r5, r4
    beq     1f
    sub     r5, r4, #1                  @ odd x: high byte of the halfword
    ldrh    r7, [r5]
    and     r7, r7, #0xFF
    orr     r7, r7, r0
    strh    r7, [r5], #2
    subs    r6, r6, #1
    beq     .Lr_next
1:  cmp     r6, #2
    blt     .Lr_tail
    tst     r5, #2                      @ halfword to word alignment
    strneh  r12, [r5], #2
    subne   r6, r6, #2
    subs    r7, r6, #16
    blt     3f
2:  stmia   r5!, {r8, r9, r12, lr}
    subs    r7, r7, #16
    bge     2b
3:  add     r6, r7, #16                 @ 0..15 left
    movs    r7, r6, lsr #2
    beq     .Lr_half
4:  str     r12, [r5], #4
    subs    r7, r7, #1
    bne     4b
.Lr_half:
    tst     r6, #2
    strneh  r12, [r5], #2
.Lr_tail:
    tst     r6, #1                      @ odd last pixel: low byte
    beq     .Lr_next
    ldrh    r7, [r5]
    and     r7, r7, #0xFF00
    orr     r7, r7, r1
    strh    r7, [r5]
.Lr_next:
    add     r4, r4, #240
    subs    r3, r3, #1
    bgt     .Lr_row
    ldmfd   sp!, {r4-r9, lr}
    bx      lr
    .ltorg

@ void vid_shade_words(uint32_t *p, int n, const uint8_t *lut)
@ Remap every byte of n >= 1 aligned VRAM words through lut (the
@ colormap row, ideally a copy in IWRAM): the middle of plat_shade_rect.
@ Two words per iteration through ldm/stm; byte lookups use the barrel
@ shifter, so each pixel is one and + one ldrb (about 6 cycles a pixel).
    .global vid_shade_words
    .type   vid_shade_words, %function
vid_shade_words:
    stmfd   sp!, {r4-r8, lr}
    mov     r12, #0xFF
    subs    r1, r1, #2
    blt     2f
1:  ldmia   r0, {r3, r4}
    and     r5, r12, r3
    ldrb    r5, [r2, r5]
    and     r6, r12, r3, lsr #8
    ldrb    r6, [r2, r6]
    and     r7, r12, r3, lsr #16
    ldrb    r7, [r2, r7]
    ldrb    r8, [r2, r3, lsr #24]
    orr     r5, r5, r6, lsl #8
    orr     r5, r5, r7, lsl #16
    orr     r3, r5, r8, lsl #24
    and     r5, r12, r4
    ldrb    r5, [r2, r5]
    and     r6, r12, r4, lsr #8
    ldrb    r6, [r2, r6]
    and     r7, r12, r4, lsr #16
    ldrb    r7, [r2, r7]
    ldrb    r8, [r2, r4, lsr #24]
    orr     r5, r5, r6, lsl #8
    orr     r5, r5, r7, lsl #16
    orr     r4, r5, r8, lsl #24
    stmia   r0!, {r3, r4}
    subs    r1, r1, #2
    bge     1b
2:  adds    r1, r1, #2                  @ 0 or 1 word left
    beq     3f
    ldr     r3, [r0]
    and     r5, r12, r3
    ldrb    r5, [r2, r5]
    and     r6, r12, r3, lsr #8
    ldrb    r6, [r2, r6]
    and     r7, r12, r3, lsr #16
    ldrb    r7, [r2, r7]
    ldrb    r8, [r2, r3, lsr #24]
    orr     r5, r5, r6, lsl #8
    orr     r5, r5, r7, lsl #16
    orr     r3, r5, r8, lsl #24
    str     r3, [r0]
3:  ldmfd   sp!, {r4-r8, lr}
    bx      lr
    .size   vid_shade_words, . - vid_shade_words

@ vid_rect for spans narrower than 32 pixels (the UI's typical rect: an
@ outline column, a corner band, a dot). Mode 4 VRAM takes word writes, so
@ each row is: the first word through a byte mask (read-modify-write),
@ whole words, the last word through a byte mask. No halfword alignment
@ steps: a span inside one word costs one masked read-modify-write per row.
    .type   vid_rect_narrow, %function
vid_rect_narrow:
    stmfd   sp!, {r4-r8, lr}
    ldrb    r12, [sp, #24]              @ colour; retain only its low byte
    orr     r12, r12, r12, lsl #8
    orr     r12, r12, r12, lsl #16      @ colour in all four bytes
    sub     r3, r3, r1                  @ rows
    ldr     r4, =gba_back
    ldr     r4, [r4]
    rsb     r5, r1, r1, lsl #4          @ y0 * 15
    add     r4, r4, r5, lsl #4          @ + y0 * 240
    mov     r5, r0, lsr #2              @ first word
    sub     r6, r2, #1
    mov     r6, r6, lsr #2              @ last word
    add     r4, r4, r5, lsl #2          @ address of the first word, row y0
    and     r7, r0, #3
    mov     r7, r7, lsl #3
    mvn     r0, #0
    mov     r0, r0, lsl r7              @ head mask: bytes x0 & 3 .. 3
    sub     r7, r2, #1
    and     r7, r7, #3
    rsb     r7, r7, #3
    mov     r7, r7, lsl #3
    mvn     r1, #0
    mov     r1, r1, lsr r7              @ tail mask: bytes 0 .. (x1 - 1) & 3
    subs    r8, r6, r5                  @ words after the first
    bne     .Ln_multi
    and     r0, r0, r1                  @ one word: both masks
    and     r1, r12, r0
.Ln_single:
    ldr     r7, [r4]
    bic     r7, r7, r0
    orr     r7, r7, r1
    str     r7, [r4], #240
    subs    r3, r3, #1
    bne     .Ln_single
    b       .Ln_done
.Ln_multi:
    and     r2, r12, r0                 @ head colour bits
    and     lr, r12, r1                 @ tail colour bits
    subs    r8, r8, #1                  @ whole words in between
    bne     .Ln_row
    @ Adjacent endpoint words (many thin columns/corners): load and store
    @ together. The masks still preserve every pixel outside the rectangle.
.Ln_pair:
    ldmia   r4, {r5, r6}
    bic     r5, r5, r0
    orr     r5, r5, r2
    bic     r6, r6, r1
    orr     r6, r6, lr
    stmia   r4, {r5, r6}
    add     r4, r4, #240
    subs    r3, r3, #1
    bne     .Ln_pair
    b       .Ln_done
.Ln_row:
    mov     r5, r4
    ldr     r7, [r5]
    bic     r7, r7, r0
    orr     r7, r7, r2
    str     r7, [r5], #4
    mov     r6, r8                      @ at least one; adjacent words used .Ln_pair
1:  str     r12, [r5], #4
    subs    r6, r6, #1
    bne     1b
    ldr     r7, [r5]
    bic     r7, r7, r1
    orr     r7, r7, lr
    str     r7, [r5]
    add     r4, r4, #240
    subs    r3, r3, #1
    bne     .Ln_row
.Ln_done:
    ldmfd   sp!, {r4-r8, lr}
    bx      lr
    .size   vid_rect_narrow, . - vid_rect_narrow
    .ltorg

@ void pn_rows(d, s, x0, x1, rows): copy a clipped rectangle between Mode 4
@ pages. The DMA bounds and odd edge masks are invariant across its rows.
    .section .iwram,"ax",%progbits
    .arm
    .align 2
    .global pn_rows
    .type pn_rows,%function
pn_rows:
    push    {r4-r8, lr}
    ldr     r4, [sp, #24]              @ nonzero row count
    add     r5, r2, #1
    bic     r5, r5, #1                  @ first whole pair
    bic     r6, r3, #1                  @ end of whole pairs
    sub     r6, r6, r5                  @ byte offset of the trailing edge
    add     r0, r0, r5
    add     r1, r1, r5
    mov     r7, r6, asr #1
    orr     r7, r7, #0x80000000        @ DMA_ENABLE, 16-bit
    ldr     r8, =0x040000D4
.Lpnrow:
    tst     r2, #1
    beq     .Lpnmid
    ldrh    lr, [r1, #-2]
    ldrh    r12, [r0, #-2]
    bic     lr, lr, #0xff
    and     r12, r12, #0xff
    orr     lr, lr, r12
    strh    lr, [r0, #-2]
.Lpnmid:
    cmp     r6, #0
    strgt   r1, [r8]
    strgt   r0, [r8, #4]
    strgt   r7, [r8, #8]
    tst     r3, #1
    beq     .Lpnnext
    ldrh    lr, [r1, r6]
    ldrh    r12, [r0, r6]
    and     lr, lr, #0xff
    bic     r12, r12, #0xff
    orr     lr, lr, r12
    strh    lr, [r0, r6]
.Lpnnext:
    add     r0, r0, #240
    add     r1, r1, #240
    subs    r4, r4, #1
    bne     .Lpnrow
    pop     {r4-r8, lr}
    bx      lr
    .size pn_rows,.-pn_rows
    .ltorg

@ Expand each byte in a packed pair twice. Equal bytes naturally keep
@ the original single-sample pixel.
    .macro DUP_PAIR dst, src, tmp
    and     \tmp, \src, #0xFF00
    and     \dst, \src, #0xFF
    orr     \dst, \dst, \tmp, lsl #8
    orr     \dst, \dst, \dst, lsl #8
    .endm


@ Fast expansion for a known zero-extended halfword (LDRH or LSR #16).
@ OR spreads the high byte into lane 2; the mask removes both odd lanes,
@ including the overlap in lane 1. Never use on a full packed word.
    .macro DUP_PAIR16 dst
    orr     \dst, \dst, \dst, lsl #8
    and     \dst, \dst, r5
    orr     \dst, \dst, \dst, lsl #8
    .endm

@ In-place 2x upscale. The source uses halfword pairs and 240-byte rows.
@ Process bottom to top and right to left so the source stays readable.
    .section .text.r3d_up2, "ax", %progbits
    .arm
    .align 2
    .global r3d_up2
    .type   r3d_up2, %function
r3d_up2:
    cmp     r1, #0                     @ empty width has no writes
    bxle    lr
    subs    r3, r2, #1                  @ r = vh2 - 1
    bxlt    lr
    push    {r4-r11, lr}
    mov     lr, #240
    @ Calculate the bottom row ends just once. The loop leaves r4/r6
    @ at the starts of those rows; subtract the unused row tail to
    @ reach the preceding source/destination row ends.
    mla     r4, r3, lr, r0
    add     r6, r3, r3
    mla     r6, lr, r6, r0              @ Rd != Rm (ARMv4)
    add     r4, r4, r1, lsl #1
    add     r6, r6, r1, lsl #2
    sub     r0, lr, r1, lsl #1         @ source row tail: 240 - 2*hw
    mov     lr, r0, lsl #1             @ output step: 480 - 4*hw
    mov     r5, #0xFF
    orr     r5, r5, r5, lsl #16        @ 0x00FF00FF for zero-extended pairs
    ldr     pc, =r3d_up2_rows
    .ltorg
    .size   r3d_up2, . - r3d_up2

    .section .iwram_3d, "ax", %progbits
    .align 2
    .macro EXPAND_WORD lo, hi
    mov     \hi, \lo, lsr #16
    DUP_PAIR \lo, \lo, lr
    DUP_PAIR16 \hi
    .endm
    .type   r3d_up2_rows, %function
r3d_up2_rows:
    push    {r0, r1, r3, lr}            @ row tails, width and last row
.Lup2_row:
    add     r7, r6, #240
    ldr     r1, [sp, #4]
    @ Consume the one to three rightmost pairs, then a four-pair
    @ remainder if needed. The packed groups start word-aligned.
    ands    r12, r1, #3
    beq     .Lup2_packed
.Lup2_tail:
    ldrh    r8, [r4, #-2]!
    DUP_PAIR16 r8
    str     r8, [r6, #-4]!
    str     r8, [r7, #-4]!
    subs    r12, r12, #1
    bne     .Lup2_tail
.Lup2_packed:
    mov     r12, r1, lsr #3
    tst     r1, #4
    beq     .Lup2_groups
    ldmdb   r4!, {r8, r10}
    EXPAND_WORD r8, r9
    EXPAND_WORD r10, r11
    stmdb   r6!, {r8-r11}
    stmdb   r7!, {r8-r11}
.Lup2_groups:
    cmp     r12, #0
    beq     .Lup2_next
    @ A word with four identical bytes already contains its expanded
    @ colour. Each of the four words can have a DIFFERENT colour:
    @ independently test byte-rotation equality, using exactly the
    @ old four comparisons. Duplicate each matching word, preserving
    @ floor/wall colour changes. After the first nonuniform word, use
    @ the general expansion for the remaining groups in this row.
.Lup2_uniform:
    ldmdb   r4!, {r0, r2, r8, r10}
    cmp     r0, r0, ror #8
    cmpeq   r2, r2, ror #8
    cmpeq   r8, r8, ror #8
    cmpeq   r10, r10, ror #8
    bne     .Lup2_expand
    mov     r1, r0
    mov     r3, r2
    mov     r9, r8
    mov     r11, r10
    stmdb   r6!, {r0-r3, r8-r11}
    stmdb   r7!, {r0-r3, r8-r11}
    subs    r12, r12, #1
    bne     .Lup2_uniform
    b       .Lup2_next
.Lup2_textured:
    ldmdb   r4!, {r0, r2, r8, r10}
    @ Four source words become eight destination words in register order.
.Lup2_expand:
    EXPAND_WORD r0, r1
    EXPAND_WORD r2, r3
    EXPAND_WORD r8, r9
    EXPAND_WORD r10, r11
    stmdb   r6!, {r0-r3, r8-r11}
    stmdb   r7!, {r0-r3, r8-r11}
    subs    r12, r12, #1
    bne     .Lup2_textured
.Lup2_next:
    ldmia   sp, {r0, r1, r3, lr}
    subs    r3, r3, #1
    strge   r3, [sp, #8]
    subge   r4, r4, r0
    subge   r6, r6, lr
    bge     .Lup2_row
    add     sp, sp, #16
    pop     {r4-r11, lr}
    bx      lr
    .size   r3d_up2_rows, . - r3d_up2_rows

@ r3d_up4: exact direct quarter-resolution (4x horizontal and vertical)
@ expansion. Previously 60x40 -> 120x80 -> 240x160 used two r3d_up2
@ passes and wrote/read a redundant intermediate VRAM image.
@ Each source halfword holds two palette indices. Expand a,b to
@ aaaabbbb, never abababab. Identical indices retain the previous output.
@ The one-pass scaler reads each halfword once, without an intermediate.
@ Source/destination overlap: process rows bottom-up, columns right-to-
@ left exactly like r3d_up2. No extra RAM or intermediate framebuffers.
@ Arguments: r0 base, r1 source halfwords/row, r2 source rows;
@ stride is 240 bytes/row, as in r3d_up2.
@ This retired quality tier stays in ROM for the engine pixel fixtures.
    .section .text.r3d_up4, "ax", %progbits
    .arm
    .align 2
    .global r3d_up4
    .type   r3d_up4, %function
r3d_up4:
    push    {r4-r11, lr}
    subs    r3, r2, #1
    blt     .Lup4_done
    mov     r2, #240
    mla     r4, r3, r2, r0          @ first source row (bottom row of the view)
    ldr     r0, =0x01010101         @ multiply one index into four identical bytes
.Lup4_row:
    mov     r2, #720
    mla     r5, r3, r2, r4          @ output row 4r = source row r + 720*r bytes
    add     r4, r4, r1, lsl #1       @ source end (2 bytes/halfword)
    add     r5, r5, r1, lsl #3       @ output end (8 bytes/halfword)
    add     r6, r5, #240            @ output row 4r+1
    add     r7, r6, #240            @ output row 4r+2
    add     r12, r7, #240           @ output row 4r+3
    tst     r1, #1
    beq     .Lup4_words
    ldrh    r8, [r4, #-2]!
    mov     r9, r8, lsr #8
    and     r8, r8, #255
    orr     r8, r8, r8, lsl #8
    orr     r8, r8, r8, lsl #16
    orr     r9, r9, r9, lsl #8
    orr     r9, r9, r9, lsl #16
    stmdb   r5!, {r8, r9}           @ 8 pixels/halfword
    stmdb   r6!, {r8, r9}
    stmdb   r7!, {r8, r9}
    stmdb   r12!, {r8, r9}
.Lup4_words:
    movs    r2, r1, lsr #1          @ each word holds two halfwords
    beq     .Lup4_next
    bl      r3d_up4_row
.Lup4_next:
    sub     r4, r4, #240            @ all reads ended at the source row start
    subs    r3, r3, #1
    bge     .Lup4_row
.Lup4_done:
    pop     {r4-r11, lr}
    bx      lr
    .ltorg
    .size   r3d_up4, . - r3d_up4

    .section .text.r3d_up4, "ax", %progbits
    .align 2
    .type   r3d_up4_row, %function
r3d_up4_row:
.Lup4_loop:
    ldr     r8, [r4, #-4]!          @ low halfword a, high halfword b
    mov     r11, r8, lsr #24
    mov     r10, r8, lsr #16
    and     r10, r10, #255
    mov     r9, r8, lsr #8
    and     r9, r9, #255
    and     r8, r8, #255
    mul     r8, r0, r8
    mul     r9, r0, r9
    mul     r10, r0, r10
    mul     r11, r0, r11
    stmdb   r5!, {r8-r11}           @ aaaa AAAA bbbb BBBB
    stmdb   r6!, {r8-r11}
    stmdb   r7!, {r8-r11}
    stmdb   r12!, {r8-r11}
    subs    r2, r2, #1
    bne     .Lup4_loop
    bx      lr
    .size   r3d_up4_row, . - r3d_up4_row

@ 96x64 -> 240x160 (5/2 in both axes). Expand each source pair's left
@ sample twice and its right sample three times. Four input pairs give
@ five packed output words.
@ Source and destination are the SAME Mode 4 VRAM page; reverse order
@ preserves unread input. Even input rows repeat twice, odd rows thrice:
@ 32*2 + 32*3 = 160 output rows. The scaler uses the existing VRAM page.
@ This retired quality tier stays in ROM for the engine pixel fixtures.
    .section .text.r3d_up5x2, "ax", %progbits
    .arm
    .align 2
    .global r3d_up5x2
    .type   r3d_up5x2, %function
r3d_up5x2:
    stmfd   sp!, {r0, r4-r11, lr}
    mov     r1, #63
.Lup5_row:
    ldr     r0, [sp]
    mov     r10, #240
    mla     r2, r1, r10, r0         @ source row start
    add     r2, r2, #96             @ source row end (48 halfwords)
    add     r3, r1, r1, lsl #2      @ 5 * source row
    mov     r3, r3, lsr #1          @ floor(2.5 * source row)
    add     r3, r3, #1
    mla     r3, r10, r3, r0         @ end of first output row
    add     r4, r3, #240            @ end of second output row
    add     r5, r4, #240            @ end of optional third row
    mov     r0, #12                 @ 48 rays / 4 input rays per group
    bl      r3d_up5x2_row
    subs    r1, r1, #1
    bge     .Lup5_row
    ldmfd   sp!, {r0, r4-r11, lr}
    bx      lr
    .ltorg
    .size   r3d_up5x2, . - r3d_up5x2

    .section .text.r3d_up5x2, "ax", %progbits
    .align 2
    .type   r3d_up5x2_row, %function
r3d_up5x2_row:
    ldmdb   r2!, {r6, r7}           @ a,A,b,B and c,C,d,D
    DUP_PAIR r8, r6, r9            @ a,a,A,A
    mov     r9, r6, lsr #8
    bic     r9, r9, #0xFF0000
    mov     r10, r6, lsr #16
    orr     r9, r9, r10, lsl #16    @ A,b,b,B
    mov     r10, r6, lsr #24
    and     r12, r7, #0xFF
    orr     r10, r10, r12, lsl #16
    orr     r10, r10, r10, lsl #8   @ B,B,c,c
    and     r11, r7, #0xFF00
    orr     r12, r11, r11, lsl #8
    orr     r11, r12, r11, lsr #8
    and     r12, r7, #0xFF0000
    orr     r11, r11, r12, lsl #8   @ C,C,C,d
    mov     r12, r7, lsr #16
    mov     r7, r7, lsr #24
    orr     r12, r12, r7, lsl #16
    orr     r12, r12, r7, lsl #24   @ d,D,D,D
    stmdb   r3!, {r8-r12}
    stmdb   r4!, {r8-r12}
    tst     r1, #1
    stmnedb r5!, {r8-r12}
    subs    r0, r0, #1
    bne     r3d_up5x2_row
    bx      lr
    .size   r3d_up5x2_row, . - r3d_up5x2_row


@ Expand an 80x54 full-screen view to 240x160, discarding one padded
@ row at each end to keep the horizon centred. Draw backwards in place.
@ Three output pixels per source byte, packed into aligned word writes.
    .section .text.r3d_up3, "ax", %progbits
    .align 2
    .global r3d_up3
    .type   r3d_up3, %function
r3d_up3:
    push    {r4-r10, lr}
    mov     r1, #53
1:  mov     r10, #240
    mla     r2, r1, r10, r0         @ input row
    add     r3, r1, r1, lsl #1      @ 3 * row
    mla     r3, r10, r3, r0         @ end of the first output row
    add     r2, r2, #80
    add     r4, r3, #240
    add     r5, r4, #240
    @ The two clipped rows can repeat their adjacent visible row.
    cmp     r1, #0
    moveq   r3, r4
    cmp     r1, #53
    moveq   r5, r4
    mov     r12, #20
    bl      .Lup3_row
    subs    r1, r1, #1
    bge     1b
    pop     {r4-r10, lr}
    bx      lr
    .ltorg
    .size   r3d_up3, . - r3d_up3

@ This retired quality tier stays in ROM for the engine pixel fixtures.
    .section .text.r3d_up3, "ax", %progbits
    .align 2
.Lup3_row:
2:  ldr     r7, [r2, #-4]!
    and     r6, r7, #0xFF
    orr     r6, r6, r6, lsl #8
    orr     r6, r6, r6, lsl #8
    and     r8, r7, #0xFF00
    orr     r6, r6, r8, lsl #16        @ a,a,a,A
    orr     r8, r8, r8, lsr #8
    and     r10, r7, #0xFF0000
    orr     r8, r8, r10
    orr     r10, r8, r10, lsl #8       @ A,A,b,b
    mov     r7, r7, lsr #16
    and     r8, r7, #0xFF00
    orr     r7, r7, r8, lsl #8
    orr     r8, r7, r8, lsl #16        @ b,B,B,B
    mov     r7, r10
    stmdb   r3!, {r6-r8}
    stmdb   r4!, {r6-r8}
    stmdb   r5!, {r6-r8}
    subs    r12, r12, #1
    bne     2b
    bx      lr


@ 160x108 -> 240x162, cropped symmetrically to 240x160.
@ Sample pixel centres: each pair a,A becomes a,A,A; geometry has 80 rays.
@ Work bottom-up/right-to-left inside the existing Mode 4 page. Use ROM
@ code, not additional IWRAM overlay space or an intermediate buffer.
    .section .text.r3d_up3x2, "ax", %progbits
    .arm
    .align 2
    .global r3d_up3x2
    .type r3d_up3x2, %function
r3d_up3x2:
    push    {r4-r11, lr}
    mov     r1, #107
    mov     lr, #240
.Lup15_row:
    mla     r2, r1, lr, r0
    add     r2, r2, #160
    add     r3, r1, r1, lsl #1
    mov     r3, r3, lsr #1
    mla     r3, lr, r3, r0
    add     r4, r3, #240
    mov     r5, #20
    cmp     r1, #107
    moveq   r12, #0
    movne   r12, r1
.Lup15_group:
    ldmdb   r2!, {r6, r7}           @ a,A,b,B and c,C,d,D
    mov     r8, r6, lsl #16
    mov     r8, r8, lsr #16
    mov     r11, r6, lsl #8
    bic     r11, r11, #0xFF00
    orr     r8, r8, r11             @ a,A,A,b
    mov     r9, r6, lsr #24
    orr     r9, r9, r9, lsl #8
    orr     r9, r9, r7, lsl #16     @ B,B,c,C
    mov     r10, r7, lsr #8
    mov     r11, r7, lsr #24
    orr     r10, r10, r11, lsl #24  @ C,d,D,D
    stmdb   r3!, {r8-r10}
    tst     r12, #1
    beq     .Lup15_no_second
    stmdb   r4!, {r8-r10}
.Lup15_no_second:
    subs    r5, r5, #1
    bne     .Lup15_group
    subs    r1, r1, #1
    bne     .Lup15_row
    pop     {r4-r11, lr}
    bx      lr
    .size r3d_up3x2, . - r3d_up3x2

@ BLIT_TAIL loop: the pair v (r3) is in hand, p r1, end r2. Zero: skip. Both
@ pixels set: one halfword store (post-incremented). One pixel: the only read
@ -modify-write. Falls to .Lbl_mdone at the end of the row.
    .macro BLIT_TAIL L
    cmp     r3, #0
    beq     8f
    tst     r3, #0xFF00
    tstne   r3, #0xFF
    strneh  r3, [r1], #2
    cmpne   r1, r2
    bne     \L
    cmp     r1, r2
    beq     .Lbl_mdone
    tst     r3, #0xFF
    ldrh    r4, [r1]
    andne   r4, r4, #0xFF00
    andeq   r4, r4, #0xFF
    orr     r4, r4, r3
    strh    r4, [r1]
8:  add     r1, r1, #2
    cmp     r1, r2
    bne     \L
    b       .Lbl_mdone
    .endm

@ SIL_TAIL loop: BLIT_TAIL with the colour: the pair v (r3) says which pixels are opaque, the pixels written are
@ the colour (r10; both: one halfword store of colour * 0x101, one: the read-modify-write).
    .macro SIL_TAIL L
    cmp     r3, #0
    beq     8f
    tst     r3, #0xFF00
    tstne   r3, #0xFF
    orrne   r4, r10, r10, lsl #8
    strneh  r4, [r1], #2
    cmpne   r1, r2
    bne     \L
    cmp     r1, r2
    beq     .Lbl_mdone
    tst     r3, #0xFF
    ldrh    r4, [r1]
    andne   r4, r4, #0xFF00
    andeq   r4, r4, #0xFF
    orrne   r4, r4, r10
    orreq   r4, r4, r10, lsl #8
    strh    r4, [r1]
8:  add     r1, r1, #2
    cmp     r1, r2
    bne     \L
    b       .Lbl_mdone
    .endm

@ ---------------------------------------------------------------------------
@ void vid_blit(int x, int y, const DoomoImage *img, int scale, int flags, uint32_t color)
@ The common case (scale 1, no flip: cached chibis, building sprites, shape
@ images) in ARM; anything scaled or flipped goes on to vid_blit_c (video.iwram.c).
@ Exactly the pixels the C loop wrote (docs/STUDIO_30FPS_PLAN.md, option A):
@ pairs are walked in VRAM halfwords; an opaque pair is stored with no VRAM
@ read, a transparent pair is skipped, an edge pair is the only read-modify-
@ write. Silhouettes use the same tail. Register map:
@   r0 s (source)   r1 p (VRAM)   r2 end of the middle pairs   r3 pair v
@   r4 scratch   r5 prev pixel / scratch   r6 rows left   r7 image w
@   r8 source base (pix + (yy - y) * w - x)   r9 VRAM row base (+ yy * 240)
@   r10 colour   r11 x0   r12 x1 (clipped)   lr silhouette flag
@ A pixel at screen X is at r8 + X in the source and r9 + X in VRAM.
    .section .iwram, "ax", %progbits
    .arm
    .align 2
    .global vid_blit
    .type   vid_blit, %function
vid_blit:
    ldr     r12, [sp]                   @ flags
    cmp     r3, #1
    tsteq   r12, #1                     @ IMG_FLIPX
    bne     vid_blit_c                  @ scaled or flipped: the C path
    stmfd   sp!, {r4-r11, lr}
    ldrh    r7, [r2]                    @ w
    ldrh    r6, [r2, #2]                @ h
    ldr     r8, [r2, #4]                @ pix
    ldr     lr, [sp, #36]               @ flags
    ldr     r10, [sp, #40]              @ colour
    and     lr, lr, #4                  @ IMG_SILHOUETTE
    add     r4, r0, r7
    cmp     r4, #240
    movgt   r4, #240                    @ x1
    bic     r5, r0, r0, asr #31         @ x0
    cmp     r5, r4
    bge     .Lbl_done
    add     r9, r1, r6
    cmp     r9, #160
    movgt   r9, #160                    @ y1
    bic     r3, r1, r1, asr #31         @ y0
    cmp     r3, r9
    bge     .Lbl_done
    sub     r6, r9, r3                  @ rows
    rsb     r9, r3, r3, lsl #4          @ 15 * y0
    sub     r3, r3, r1                  @ y0 - y
    mul     r12, r3, r7
    add     r8, r8, r12
    sub     r8, r8, r0                  @ source base
    ldr     r12, =gba_back
    ldr     r12, [r12]
    add     r9, r12, r9, lsl #4         @ VRAM row base (240 * y0)
    mov     r11, r5                     @ x0
    mov     r12, r4                     @ x1
.Lbl_row:
    tst     r11, #1                     @ odd x0: only the right pixel of its pair
    beq     .Lbl_nolead
    ldrb    r5, [r8, r11]
    cmp     r5, #0
    beq     .Lbl_nolead
    cmp     lr, #0
    movne   r5, r10
    add     r4, r9, r11
    sub     r4, r4, #1
    ldrh    r3, [r4]
    and     r3, r3, #0xFF
    orr     r3, r3, r5, lsl #8
    strh    r3, [r4]
.Lbl_nolead:
    add     r0, r11, #1
    bic     r0, r0, #1                  @ first whole pair
    bic     r2, r12, #1                 @ end of the whole pairs
    add     r1, r9, r0
    add     r2, r9, r2
    add     r0, r8, r0
    cmp     r1, r2
    bhs     .Lbl_mdone
    cmp     lr, #0
    bne     .Lbl_sil
    tst     r0, #1
    bne     .Lbl_odd
.Lbl_al:                                @ aligned source: a halfword a pair
    ldrh    r3, [r0], #2
    BLIT_TAIL .Lbl_al
.Lbl_odd:                               @ odd source: aligned halfwords, each pair is
    sub     r0, r0, #1                  @ the high byte of one and the low byte of the next
    ldrh    r5, [r0], #2
    mov     r5, r5, lsr #8
.Lbl_od:
    ldrh    r4, [r0], #2
    and     r3, r4, #0xFF
    orr     r3, r5, r3, lsl #8
    mov     r5, r4, lsr #8
    BLIT_TAIL .Lbl_od
.Lbl_sil:                               @ silhouette: opaque pixels become the colour (S4-C: a halfword a pair,
    tst     r0, #1                      @ the pair's two pixels tested in place; the old loop read two bytes and
    bne     .Lbl_siodd                  @ built the pair first: 22 cycles a pair, now ~13)
.Lbl_sial:                              @ aligned source
    ldrh    r3, [r0], #2
    SIL_TAIL .Lbl_sial
.Lbl_siodd:                             @ odd source: as .Lbl_odd
    sub     r0, r0, #1
    ldrh    r5, [r0], #2
    mov     r5, r5, lsr #8
.Lbl_sio:
    ldrh    r4, [r0], #2
    and     r3, r4, #0xFF
    orr     r3, r5, r3, lsl #8
    mov     r5, r4, lsr #8
    SIL_TAIL .Lbl_sio
.Lbl_mdone:
    tst     r12, #1                     @ odd x1: only the left pixel of its pair
    beq     .Lbl_nodrow
    sub     r4, r12, #1
    ldrb    r5, [r8, r4]
    cmp     r5, #0
    beq     .Lbl_nodrow
    cmp     lr, #0
    movne   r5, r10
    add     r4, r9, r4
    ldrh    r3, [r4]
    and     r3, r3, #0xFF00
    orr     r3, r3, r5
    strh    r3, [r4]
.Lbl_nodrow:
    add     r8, r8, r7
    add     r9, r9, #240
    subs    r6, r6, #1
    bne     .Lbl_row
.Lbl_done:
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
    .ltorg
    .size   vid_blit, . - vid_blit
