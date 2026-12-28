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
