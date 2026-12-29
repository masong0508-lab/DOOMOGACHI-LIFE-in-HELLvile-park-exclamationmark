@ r3d_px.s - the raycaster's pixel kernels (owner: gba): what paints one
@ ray's walls, floors, ceilings and sky, once r3d_loops.s and r3d.iwram.c
@ have worked out which rows.
@
@ Two kernels share one place in the IWRAM overlay's 3D group, r3d_px:
@   sharp  60 rays, four screen pixels wide each, painted straight onto the
@          finished 240x160 page. A wall ray holds two samples a row, two
@          pixels wide each. A floor or ceiling ray holds two samples of 2x2
@          pixels every other row.
@   full   120 rays, two screen pixels wide, two wall samples a row.
@ The overlay loads the sharp kernel. r3d.c (use_kernel) copies the full one
@ over it when a view has the time for it. The full kernel is linked in ROM
@ and moved, so it may only branch inside itself.
@ Page 1 can overlap OBJ VRAM while the previous tile-mode display is live:
@ word and halfword stores only.
@
@ Both begin with the same table of branches, the entry points:
@   face   r0 p, r1 n > 0, r2 / r8 the left / right sample's texture column,
@          r3 v, r4 dv (16.16), r5 colormap row, r7 = 0xFC0, and {r4-r9, lr}
@          pushed: returns to that lr
@   flat   r0 the plane's height, r1 p of the run's top row, r2 light, r3
@          that row, r4 the horizon row, r5 eye - plane (never 0), r8 tex,
@          r10 average texel, r11 s, r12 rows > 0 (heights in 1/16 units),
@          and {r4-r11, lr} pushed: returns to that lr
@   sky, strip, fill   C functions (r3d_int.h)
@   two    sprites: r3d_sprite_rays, in the full kernel r3d_sprite_two

    .equ FLL_CM,    0                   @ R3DFlat (r3d_int.h)
    .equ FLL_L,     4
    .equ FLL_HD,    8
    .equ FLL_FADE,  12
    .equ FLL_FAR,   16
    .equ FLL_AVG,   20
    .equ FLL_LATX,  24
    .equ CS_U0,     68                  @ ColState: u0 v0 rdx rdy rows
    .equ CS_RDX,    76
    .equ CS_RDY,    80
    .equ CS_PLANES, 204
    .equ R3D_PLANE_BYTES, 176
    .equ R3D_PLANE_ENTRY, 172

    .macro KERNEL_TABLE k
    b       \k\()_face
    b       \k\()_flat
    b       \k\()_sky
    b       \k\()_strip
    b       \k\()_fill
    b       \k\()_sprite
    .endm

@ ===========================================================================
@ the sharp kernel
    .section .iwram_3d, "ax", %progbits
    .arm
    .align 2
    .irp name, r3d_px, r3d_px_face, r3d_px_flat, r3d_sky_loop, r3d_copy_sky, r3d_fill_loop, r3d_sprite_rays, r3d_sprite_two
    .global \name
    .type   \name, %function
    .endr
r3d_px:
    .equ    r3d_px_face,   r3d_px
    .equ    r3d_px_flat,   r3d_px + 4
    .equ    r3d_sky_loop,  r3d_px + 8
    .equ    r3d_copy_sky,  r3d_px + 12
    .equ    r3d_fill_loop, r3d_px + 16
    .equ    r3d_sprite_rays, r3d_px + 20
    .equ    r3d_sprite_two, r3d_px + 20
    KERNEL_TABLE .Ls

@ ---- floors and ceilings
@ Both go from the horizon towards the viewer, so ceilings climb. m counts
@ rows from the horizon (one more when the horizon is on an odd row: then
@ samples of 2x2 pixels, which start at even m, sit on even screen rows).
@ u and v (26 fractional bits) are exact at the run's first block and then
@ linear between every eighth m. They travel in one register, u in the top
@ half, v in the bottom half, 6.10 each. The step comes from the distances,
@ not from u and v at both ends: far floors cross more than half a texture in
@ eight rows, and a difference of wrapped coordinates would go backwards.
@ What depends on the height of the plane and m alone is worked out once a
@ frame, for every eight rows, in the plane's record (.Ls_plane):
@   KH   distance factor at the block's first row: u = u0 + KH * rdx
@   EF   the step to the right-hand sample, packed as u : v; the low five
@        bits are the fade to subtract from the light (0-15), + 16 where a
@        row of picture holds so many texels that the texture's average
@        colour stands in (the block at the horizon, distances past FL.far)
@ A run that starts at an odd m begins one row early and mends that row at
@ the end.
@ Frame: rdx rdy avg, then the word to mend and its address, if any.
@ r0 p, r1 uv of the left sample, r2 record, r3 the step to the next pair,
@ r4 EF, r5 0xFC0 with bit 31 a row to mend, bits 28-29 pairs to skip in the
@ first block, r6 uv of the next block, r7 rows of the colormap from the light
@ down, r8 tex, r11 colormap row, r12 rows left (bit 31: this first block has
@ pairs to skip).
    .macro SPX_PAIR
    and     lr, r5, r1, lsr #4
    orr     lr, lr, r1, lsr #26
    add     r10, r1, r4
    ldrb    lr, [r8, lr]
    and     r9, r5, r10, lsr #4
    orr     r9, r9, r10, lsr #26
    ldrb    r9, [r8, r9]
    ldrb    lr, [r11, lr]
    ldrb    r9, [r11, r9]
    add     r1, r1, r3
    orr     lr, lr, r9, lsl #16
    orr     lr, lr, lr, lsl #8
    .endm
    .macro SHARPFLAT rs, name
\name:
    and     r6, r4, #1
    .if \rs < 0
    sub     r9, r4, r3                  @ start at the far end
    sub     r9, r9, r12
    sub     r7, r12, #1
    add     r0, r0, r7, lsl #8
    sub     r0, r0, r7, lsl #4
    .else
    sub     r9, r3, r4
    .endif
    add     r9, r9, r6
    mov     r7, #0xFC0
    tst     r9, #1
    beq     1f
    sub     r0, r0, #\rs
    sub     r9, r9, #1
    add     r12, r12, #1
    ldr     r6, [r0]
    stmfd   sp!, {r0, r6}
    orr     r7, r7, #0x80000000
1:  add     r3, r11, #CS_U0
    ldmia   r3, {r3-r6, r11}            @ u0 v0 rdx rdy rows
    stmfd   sp!, {r5, r6, r10}
    and     r10, r9, #7
    add     r1, lr, r9
    sub     r1, r1, r10
    cmp     r10, #0
    orrne   r12, r12, #0x80000000
    ldr     r9, [r1]
    mla     lr, r9, r5, r3
    orr     r5, r7, r10, lsl #27
    mla     r3, r9, r6, r4
    add     r7, r11, r2, lsl #2
    mov     r2, r1
    mov     lr, lr, lsr #18
    mov     r3, r3, lsr #16
    orr     r6, r3, lr, lsl #18
\name\()_blk:
    ldmia   r2, {r1, r4, r9}            @ KH, EF, the next KH
    add     r2, r2, #8
    ldmia   sp, {r3, r10}
    sub     r9, r9, r1
    mov     r9, r9, asr #2              @ (halfway round it would wrap)
    mul     r1, r3, r9
    mul     r3, r10, r9
    movs    lr, r4, lsl #27
    mov     r1, r1, lsr #16
    mov     r3, r3, asr #16
    add     r3, r3, r1, lsl #16
    sub     r1, r6, r4, asr #1
    add     r6, r6, r3, lsl #2
    bmi     \name\()_far
    ldr     r11, [r7, -lr, lsr #25]
    cmp     r12, #8
    blt     \name\()_tail
\name\()_run:
    .rept 3
    SPX_PAIR
    str     lr, [r0], #\rs
    str     lr, [r0], #\rs
    .endr
    SPX_PAIR
    str     lr, [r0], #\rs
    subs    r12, r12, #8
    strge   lr, [r0], #\rs              @ (an odd run ends on the first row)
    bgt     \name\()_blk
    b       .Ls_flat_done
\name\()_tail:
    @ fewer than eight rows: the block's rows by the tail of the samples
    cmp     r12, #0
    bge     2f
    @ the first block: past the pairs before the run's start
    mov     r9, r5, lsr #28
    and     r9, r9, #3
    mla     r1, r3, r9, r1
    bic     r5, r5, #0x30000000
    bic     r12, r12, #0x80000000
    mov     r9, r9, lsl #1
    rsb     lr, r9, #8
    cmp     r12, lr
    bge     3f
2:  add     r9, r12, #1
    bic     r9, r9, #1
    rsb     r9, r9, #8
3:  add     r12, r12, r9
    rsb     r9, r9, r9, lsl #3
    adr     lr, \name\()_run
    add     pc, lr, r9, lsl #2          @ fourteen instructions a pair
\name\()_far:
    mov     r9, #\rs
    bl      .Ls_average
    bne     \name\()_blk
    b       .Ls_flat_done
    .endm

@ r0 the plane's height, r1 p of the run's top row, r2 light, r3 its row,
@ r4 the horizon row, r5 eye - plane (never 0), r8 tex, r10 average texel,
@ r11 s, r12 rows > 0; heights are 1/16 units
.Ls_flat:
    ldr     lr, [r11, #CS_PLANES]
    tst     r0, #0x7F
    bne     .Ls_plane_moving
    ldr     lr, [lr, r0, asr #5]
.Ls_plane_check:
    cmp     lr, #0
    beq     .Ls_plane_new
.Ls_plane_ready:
    mov     r0, r1
    cmp     r5, #0
    bmi     .Ls_ceil
    SHARPFLAT 240, .Ls_floor
    SHARPFLAT -240, .Ls_ceil

@ Up to eight rows (less the first block's skipped ones) of the texture's
@ average colour, r9 bytes apart. EQ: that was the run's last row.
.Ls_average:
    mov     r10, r5, lsr #28
    and     r10, r10, #3
    rsb     r10, r10, #8 >> 1
    mov     r10, r10, lsl #1
    bic     r5, r5, #0x30000000
    bic     r12, r12, #0x80000000
    cmp     r10, r12
    movgt   r10, r12
    ldr     r3, [sp, #8]
    and     r11, r4, #15                @ (the fade without its flag)
    ldr     r11, [r7, -r11, lsl #2]
    ldrb    r3, [r11, r3]
    rsb     r1, r10, #8
    orr     r3, r3, r3, lsl #8
    orr     r3, r3, r3, lsl #16
    subs    r12, r12, r10
    add     pc, pc, r1, lsl #2
    nop
    .rept 8
    str     r3, [r0], r9
    .endr
    bx      lr
.Ls_flat_done:
    cmp     r5, #0
    add     sp, sp, #12
    ldmmifd sp!, {r1, r3}
    strmi   r3, [r1]
    ldmfd   sp!, {r4-r11, lr}
    bx      lr

@ A moving floor or ceiling is at no multiple of a height step. The table
@ has no entry for it: r3d_plane remembers the last one.
.Ls_plane_moving:
    ldr     r6, =r3d_plane
    ldr     r7, [r6, #28]
    cmp     r7, r0
    str     r0, [r6, #28]
    ldreq   lr, [r6, #20]
    movne   lr, #0
    b       .Ls_plane_check
@ First sight of a plane this frame: fill a record, note it in s->planes.
.Ls_plane_new:
    stmfd   sp!, {r0-r12}
    ldr     r12, =r3d_plane
    ldmia   r12, {r1, r2, r3, r7}       @ next record, wrap, wrap to, end
    cmp     r1, r2
    moveq   r1, r3
    cmp     r1, r7                      @ all in use: the last one again
    subeq   r1, r1, #R3D_PLANE_BYTES
    ldreq   lr, [r12, #16]              @ (its entry)
    moveq   r6, #0
    streq   r6, [lr]
    add     r6, r1, #R3D_PLANE_BYTES
    str     r6, [r12]
    ands    r9, r0, #0x7F
    ldreq   lr, [r11, #CS_PLANES]
    addeq   lr, lr, r0, asr #5
    addne   lr, r12, #20                @ (no entry: a word nobody reads)
    str     lr, [r12, #16]
    @ rows of m in view
    and     r6, r4, #1
    cmp     r5, #0
    rsbmi   r5, r5, #0
    ldr     r7, [r12, #24]              @ view height
    subpl   r7, r7, r4                  @ floor: rows below the horizon,
    rsbpl   r0, r4, #0                  @        hidden ones above the view
    submi   r0, r4, r7
    movmi   r7, r4
    cmp     r0, #0
    movlt   r0, #0
    add     r0, r0, r6
    add     r7, r7, r6                  @ one past the last m
    mov     r0, r0, lsr #3
    add     r7, r7, #7
    rsb     r3, r0, r7, lsr #3          @ blocks
    sub     r8, r1, r0, lsl #3          @ record of block 0
    str     r8, [lr]
    str     lr, [r1, #R3D_PLANE_ENTRY]  @ (forget_planes, r3d.c)
    str     r8, [sp, #-4]!
    ldr     r2, =r3d_rowk_buf + 32
    add     r2, r2, r0, lsl #5
    sub     r2, r2, r6, lsl #2          @ K at the block's first row
    cmp     r5, #0x4000
    movge   r5, #0x4000
    subge   r5, r5, #1
    mov     r4, r5
    mov     r5, r5, lsr #4
    add     r5, r5, #1
    cmp     r0, #0
    movne   r0, #0
    moveq   r0, #16                     @ the horizon's block: no picture
    ldr     r12, =FL
    ldr     r6, [r12, #FLL_LATX]
    ldr     r7, [r12, #FLL_LATX + 4]
    ldr     r8, [r12, #FLL_FADE]
    ldr     r9, [r12, #FLL_FAR]
1:  ldr     r10, [r2], #16
    mov     r10, r10, lsr #3
    mul     lr, r10, r4
    mov     r10, lr, lsr #7             @ KH
    subs    r3, r3, #1
    strmi   r10, [r1]
    bmi     2f
    ldr     lr, [r2], #16               @ the middle row's distance, 24.8
    mov     lr, lr, lsr #8
    mul     r12, lr, r5
    mov     lr, r12, lsr #13
    cmp     lr, #127
    movhi   lr, #127
    ldrb    lr, [r8, lr]
    cmp     lr, #15
    movhi   lr, #15
    orr     r0, r0, lr
    cmp     r12, r9
    orrhi   r0, r0, #16
    mul     lr, r12, r6
    mul     r11, r12, r7
    mov     lr, lr, asr #13
    bic     lr, lr, #1                  @ (halved as one word)
    mov     r11, r11, asr #13
    add     r11, r11, lr, lsl #16
    bic     r11, r11, #31
    orr     r11, r11, r0
    stmia   r1!, {r10, r11}
    mov     r0, #0
    b       1b
2:  ldr     lr, [sp], #4
    ldmfd   sp!, {r0-r12}
    b       .Ls_plane_ready
    .ltorg

@ ---- wall faces
    .macro SPX_ONE
    and     r6, r7, r3, lsr #10
    add     r3, r3, r4
    ldrb    r6, [r2, r6]
    ldrb    r6, [r5, r6]
    orr     r6, r6, r6, lsl #8
    orr     r6, r6, r6, lsl #16
    str     r6, [r0], #240
    .endm
    .macro SPX_TWO
    and     r12, r7, r3, lsr #10
    add     r3, r3, r4
    ldrb    r6, [r2, r12]
    ldrb    r12, [r8, r12]
    ldrb    r6, [r5, r6]
    ldrb    r12, [r5, r12]
    orr     r6, r6, r12, lsl #16
    orr     r6, r6, r6, lsl #8
    str     r6, [r0], #240
    .endm
.Ls_face:
    @ Four or more rows with more than four to a texel (one shared column:
    @ more than five): paint in runs of one colour. The reverse subtraction leaves C
    @ clear exactly when n >= 4.
    rsbs    r12, r1, #3
    bhs     1f
    cmp     r2, r8
    moveq   r12, #0x3000
    movne   r12, #0x4000                @ (no more: four steps stay in 32 bits)
    cmp     r4, r12
    blo     .Ls_mag
1:  cmp     r2, r8
    bne     .Ls_two
    rsb     r12, r1, #0
    and     r12, r12, #7                @ rows skipped in the first round
    add     r1, r1, r12
    rsb     r12, r12, r12, lsl #3
    add     pc, pc, r12, lsl #2         @ seven instructions a row
    nop
1:  .rept 8
    SPX_ONE
    .endr
    subs    r1, r1, #8
    bne     1b
.Ls_face_done:
    ldmfd   sp!, {r4-r9, lr}
    bx      lr
.Ls_two:
    rsb     r6, r1, #0
    and     r6, r6, #3
    add     r1, r1, r6
    add     r6, r6, r6, lsl #3
    add     pc, pc, r6, lsl #2          @ nine instructions a row
    nop
1:  .rept 4
    SPX_TWO
    .endr
    subs    r1, r1, #4
    bne     1b
    b       .Ls_face_done

@ r9 the wrapped 64-byte row offset; r3 / r4 the fraction and its step, 0.32:
@ carry means the texture row advanced.
.Ls_mag:
    and     r9, r7, r3, lsr #10
    mov     r3, r3, lsl #16
    mov     r4, r4, lsl #16
.Ls_mag_load:
    ldrb    r6, [r2, r9]
    ldrb    r6, [r5, r6]
    cmp     r2, r8
    ldrneb  r12, [r8, r9]
    ldrneb  r12, [r5, r12]
    moveq   r12, r6
    orr     r6, r6, r12, lsl #16
    orr     r6, r6, r6, lsl #8
.Ls_mag_group:
    cmp     r1, #4
    blo     .Ls_mag_two
    adds    r12, r3, r4, lsl #2
    bcs     .Ls_mag_two
    str     r6, [r0], #240
    str     r6, [r0], #240
    str     r6, [r0], #240
    str     r6, [r0], #240
    mov     r3, r12
    subs    r1, r1, #4
    bne     .Ls_mag_group
    b       .Ls_face_done
.Ls_mag_two:
    cmp     r1, #2
    blo     .Ls_mag_single
    adds    r12, r3, r4, lsl #1
    bcs     .Ls_mag_single
    str     r6, [r0], #240
    str     r6, [r0], #240
    mov     r3, r12
    subs    r1, r1, #2
    bne     .Ls_mag_group
    b       .Ls_face_done
.Ls_mag_single:
    str     r6, [r0], #240
    subs    r1, r1, #1
    beq     .Ls_face_done
    adds    r3, r3, r4
    bcc     .Ls_mag_group
    add     r9, r9, #64
    and     r9, r9, r7
    b       .Ls_mag_load

@ ---- sky and plain colours
@ void r3d_sky_loop(uint16_t *p, int n, const uint8_t *col, int32_t v16,
@                   int32_t dv16)
@ n > 0 rows from p; the sky's row is v16 >> 16 (stride 256).
.Ls_sky:
    ldr     r12, [sp]
    str     r4, [sp, #-4]!
1:  mov     r4, r3, lsr #16
    ldrb    r4, [r2, r4, lsl #8]
    add     r3, r3, r12
    subs    r1, r1, #1
    orr     r4, r4, r4, lsl #8
    orr     r4, r4, r4, lsl #16
    str     r4, [r0], #240
    bne     1b
    ldr     r4, [sp], #4
    bx      lr

@ void r3d_copy_sky(uint16_t *p, int n, const uint8_t *src)
@ n > 0 rows of a sky strip (one byte a row, projected in advance).
.Ls_strip:
    stmfd   sp!, {r4-r6}
    ldr     r4, =0x01010101
    mov     r5, #0xFF
1:  tst     r2, #3
    beq     2f
    ldrb    r3, [r2], #1
    mul     r6, r4, r3
    str     r6, [r0], #240
    subs    r1, r1, #1
    bne     1b
    b       5f
2:  subs    r1, r1, #4
    blo     4f
3:  ldr     r3, [r2], #4
    cmp     r3, r3, ror #8              @ most of a sky is even
    bne     7f
    str     r3, [r0], #240
    str     r3, [r0], #240
    str     r3, [r0], #240
    str     r3, [r0], #240
    subs    r1, r1, #4
    bhs     3b
    b       4f
7:  and     r12, r5, r3
    mul     r6, r4, r12
    and     r12, r5, r3, lsr #8
    str     r6, [r0], #240
    mul     r6, r4, r12
    and     r12, r5, r3, lsr #16
    str     r6, [r0], #240
    mul     r6, r4, r12
    mov     r12, r3, lsr #24
    str     r6, [r0], #240
    mul     r6, r4, r12
    str     r6, [r0], #240
    subs    r1, r1, #4
    bhs     3b
4:  adds    r1, r1, #4
    beq     5f
6:  ldrb    r3, [r2], #1
    mul     r6, r4, r3
    str     r6, [r0], #240
    subs    r1, r1, #1
    bne     6b
5:  ldmfd   sp!, {r4-r6}
    bx      lr

@ void r3d_fill_loop(uint16_t *p, int n, uint32_t c4)
@ n > 0 rows of one colour (c4: the palette index in all four bytes).
.Ls_fill:
1:  subs    r1, r1, #2
    str     r2, [r0], #240
    strge   r2, [r0], #240
    bgt     1b
    bx      lr

@ ---- sprites: r3d_sprite_rays (r3d_int.h)
@ The rays that a sprite covers from edge to edge, one after the other. Both
@ halfword columns of a ray change texel on the same rows, so they share the
@ walk down the image. The image's column edges (r3d.c r3d_spans) say between
@ which rows the two columns hold anything: the rest is never looked at.
    .equ SR_PIX,    0                   @ SpriteRays: pix iw spans top12 rpt12
    .equ SR_R0,     20                  @ r0 r1 v0
    .equ SR_DV,     32
    .equ SR_CM,     36
    .equ SR_DEPTH,  40
    .equ SR_DU,     44
    .equ SR_LEFT,   48                  @ rays left, p (odd: see-through), u, clips, counts
    .equ SR_COVER,  68
    .equ CLIP_BYTES, 56                 @ a ray's checkpoints (R3D_MAXCP * 4)
.Ls_sprite:
    stmfd   sp!, {r4-r11, lr}
    mov     r11, r0
.Lsr_ray:
    add     r12, r11, #SR_LEFT
    ldmia   r12, {r0-r4}
    subs    r0, r0, #1
    bmi     .Lsr_exit
    ldr     r5, [r11, #SR_DU]
    add     r6, r1, #4
    add     r10, r2, r5                 @ the right column's u
    add     r7, r10, r5
    add     r8, r3, #CLIP_BYTES
    add     r9, r4, #1
    stmia   r12, {r0, r6-r9}
    @ ---- the open rows at the sprite's depth (r3d_clip_take)
    ldr     r6, [r11, #SR_DEPTH]
    ldrb    r5, [r4]
    mov     r7, r5
1:  subs    r7, r7, #1
    ldrpl   lr, [r3, r7, lsl #2]
    bmi     .Lsr_near
    cmp     r6, lr, lsl #16
    blo     1b
.Lsr_open:
    add     r7, r7, #1
    cmp     r7, r5
    strneb  r7, [r4]                    @ (sprites come far to near)
    @ ---- the two image columns, from their first texel to their last
    ldmia   r11, {r3-r7}                @ pix iw spans top12 rpt12
    mov     r2, r2, asr #16
    mov     r10, r10, asr #16
    cmp     r2, r4
    cmplo   r10, r4
    bhs     .Lsr_edge
3:  cmp     r5, #0                      @ no table: texel 0 (= r5) and on
    moveq   r8, #255
    beq     4f
    ldr     r8, [r5, r2, lsl #2]
    ldr     r9, [r5, r10, lsl #2]
    and     r5, r8, #255
    and     r12, r9, #255
    cmp     r5, r12
    movhi   r5, r12                     @ the first texel of either
    mov     r8, r8, lsl #16
    cmp     r8, r9, lsl #16
    movlo   r8, r9, lsl #16
    mov     r8, r8, lsr #24             @ the end of the longer one
4:  mla     r9, r7, r5, r6
    mla     r12, r7, r8, r6
    add     r0, r11, #SR_R0
    ldmia   r0, {r5-r7}                 @ r0 r1 v0
    mov     r0, lr, lsl #8
    mov     r0, r0, lsr #24
    cmp     r0, r5
    movlt   r0, r5
    cmp     r0, r9, asr #12
    movlt   r0, r9, asr #12             @ first row
    cmp     r6, lr, lsr #24
    movgt   r6, lr, lsr #24             @ end of the open rows
    cmp     r0, r6
    bge     .Lsr_ray
    mov     r12, r12, asr #12
    add     r12, r12, #2                @ end of the last texel's, or one more
    ldr     r9, [r11, #SR_DV]
    cmp     r9, #0x10000
    blo     5f
    cmp     r12, r6
    movlt   r6, r12
    subs    lr, r6, r0                  @ a texel or more a row: count rows
    ble     .Lsr_ray
    b       6f
5:  cmp     r12, r6
    movle   lr, #0                      @ all of its rows are open
    ble     6f
    sub     r8, r6, r5
    sub     r8, r8, #1
    mla     r12, r9, r8, r7
    mov     r8, r12, lsr #16            @ the texel that their end cuts
    rsb     lr, r6, r6, lsl #4
    add     lr, r1, lr, lsl #4          @ p of that end
6:  sub     r5, r0, r5
    mla     r6, r9, r5, r7              @ v of the first row
    rsb     r0, r0, r0, lsl #4
    add     r0, r1, r0, lsl #4          @ p
    add     r3, r3, r2                  @ the left column
    sub     r7, r10, r2                 @ from there to the right one
    mla     r1, r4, r8, r3
    add     r1, r1, #1                  @ later texels may be cut
    mov     r5, r6, lsr #16
    mla     r2, r4, r5, r3              @ the first texel
    mov     r3, r6, lsl #16             @ fraction, carries into the next one
    mov     r6, r4
    mov     r4, r9, lsl #16
    mov     r8, lr
    ldr     r5, [r11, #SR_CM]
    cmp     r9, #0x10000
    bhs     .Lsr_small
    tst     r0, #1
    beq     .Lsr_texel

    @ ---- a see-through sprite (p is odd): of every pair of rows the left column shows in the even one, the right
    @ column in the odd one. r0 is where this row's column is: + 240, and over to the other column
    bic     r0, r0, #1
    bic     r8, r8, #1
    ldr     r12, [r11, #SR_LEFT + 4]    @ p of the next ray: 4 further, and odd too
    sub     r12, r0, r12
    tst     r12, #16                    @ 240 a row: set in the even ones
    addeq   r0, r0, #2
.Lst_texel:
    ldrb    r9, [r2]
    ldrb    r10, [r2, r7]
    add     r2, r2, r6
    cmp     r9, #0
    cmpne   r10, #0
    cmpne   r1, r2
    bls     .Lst_slow
    ldrb    r9, [r5, r9]
    ldrb    r10, [r5, r10]
    orr     r9, r9, r9, lsl #8
    orr     r10, r10, r10, lsl #8
    tst     r0, #2
    bne     2f
1:  strh    r9, [r0], #242
    adds    r3, r3, r4
    bcs     .Lst_texel
2:  strh    r10, [r0], #238
    adds    r3, r3, r4
    bcc     1b
    b       .Lst_texel
.Lst_slow:                              @ (as .Lsr_slow)
    cmp     r9, #0
    ldrneb  r9, [r5, r9]
    orrne   r9, r9, r9, lsl #8
    orrne   r9, r9, #0x10000
    cmp     r10, #0
    ldrneb  r10, [r5, r10]
    orrne   r10, r10, r10, lsl #8
    orrne   r10, r10, #0x10000
    cmp     r2, r1
    mvnlo   r12, #0
    movhs   r12, r8
1:  cmp     r0, r12
    bhs     .Lsr_ray
    tst     r0, #2
    moveq   lr, r9
    movne   lr, r10
    tst     lr, #0x10000
    strneh  lr, [r0]
    add     r0, r0, #240
    eor     r0, r0, #2
    adds    r3, r3, r4
    bcc     1b
    b       .Lst_texel

    @ ---- no checkpoint as near: every row, or those above a panel
.Lsr_near:
    ldr     r8, [r11, #SR_COVER]
    mov     lr, #0xFF000000
    cmp     r8, #0
    addne   r8, r8, r4, lsl #1
    ldrneh  r8, [r8]                    @ first, end << 8
    cmp     r8, #160 << 8
    movhs   lr, r8, lsl #24
    b       .Lsr_open

    @ ---- a texel with a hole in it, or one that the open rows' end may cut
.Lsr_slow:
    cmp     r9, #0
    ldrneb  r9, [r5, r9]
    orrne   r9, r9, r9, lsl #8
    orrne   r9, r9, #0x10000            @ (a colour can be 0)
    cmp     r10, #0
    ldrneb  r10, [r5, r10]
    orrne   r10, r10, r10, lsl #8
    orrne   r10, r10, #0x10000
    cmp     r2, r1
    mvnlo   r12, #0
    movhs   r12, r8                     @ (0: the image ends here)
1:  cmp     r0, r12
    bhs     .Lsr_ray
    tst     r9, #0x10000
    strneh  r9, [r0]
    tst     r10, #0x10000
    strneh  r10, [r0, #2]
    add     r0, r0, #240
    adds    r3, r3, r4
    bcc     1b
    @ ---- r0 p, r1 end of the whole texels, r2 texel, r3 fraction, r4 dv,
    @ r5 colormap row, r6 iw, r7 du, r8 end of p
.Lsr_texel:
    ldrb    r9, [r2]
    ldrb    r10, [r2, r7]
    add     r2, r2, r6
    cmp     r9, #0
    cmpne   r10, #0
    cmpne   r1, r2
    bls     .Lsr_slow
    ldrb    r9, [r5, r9]
    ldrb    r10, [r5, r10]
    orr     r9, r9, r10, lsl #16
    orr     r9, r9, r9, lsl #8
2:  str     r9, [r0], #240
    adds    r3, r3, r4
    bcs     .Lsr_texel
    str     r9, [r0], #240
    adds    r3, r3, r4
    bcs     .Lsr_texel
    str     r9, [r0], #240
    adds    r3, r3, r4
    bcs     .Lsr_texel
    str     r9, [r0], #240
    adds    r3, r3, r4
    bcc     2b
    b       .Lsr_texel

    @ ---- a texel or more a row: r8 rows
.Lsr_small:
    mov     r1, r8
    mov     r9, r9, lsr #16
    mul     r8, r6, r9                  @ whole texel rows, in bytes
1:  ldrb    r9, [r2]
    ldrb    r10, [r2, r7]
    add     r2, r2, r8
    adds    r3, r3, r4
    addcs   r2, r2, r6
    cmp     r9, #0
    ldrneb  r9, [r5, r9]
    orrne   r9, r9, r9, lsl #8
    strneh  r9, [r0]
    cmp     r10, #0
    ldrneb  r10, [r5, r10]
    orrne   r10, r10, r10, lsl #8
    strneh  r10, [r0, #2]
    add     r0, r0, #240
    subs    r1, r1, #1
    bne     1b
    b       .Lsr_ray

.Lsr_edge:                              @ (rounding, at the image's sides)
    cmp     r2, #0
    movlt   r2, #0
    cmp     r2, r4
    subge   r2, r4, #1
    cmp     r10, #0
    movlt   r10, #0
    cmp     r10, r4
    subge   r10, r4, #1
    b       3b
.Lsr_exit:
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
    .ltorg
.Ls_end:

@ ===========================================================================
@ the full kernel
    .section .rodata.r3d_px_full, "a", %progbits
    .align 2
    .global r3d_px_full, r3d_px_full_size
r3d_px_full:
    KERNEL_TABLE .Lf

.Lf_flat:
    ldr     lr, =FL
    str     r2, [lr, #FLL_L]
    str     r10, [lr, #FLL_AVG]
    mov     r0, r1
    mov     r1, r5                      @ (its sign: floor or ceiling)
    cmp     r5, #0
    rsbmi   r5, r5, #0
    sub     r4, r3, r4                  @ floor: m0 = y0 - hor
    mvnmi   r4, r4                      @ ceiling: m0 = hor - y0 - 1
    cmp     r4, #0
    movlt   r4, #0
    cmp     r4, #255
    movgt   r4, #255
    ldr     r2, =r3d_rowk_buf + 32
    add     r2, r2, r4, lsl #2          @ kp = &r3d_rowk[m0]
    cmp     r5, #0x4000
    movge   r5, #0x4000
    subge   r5, r5, #1                  @ hd4 <= 0x3FFF
    ldr     r7, [r11, #CS_RDX]
    mul     r6, r7, r5
    ldr     r3, [r11, #CS_RDY]
    mul     r7, r3, r5
    mov     r6, r6, asr #10             @ A = rdx * hd4 >> 10
    mov     r7, r7, asr #10             @ B = rdy * hd4 >> 10
    mov     r3, r5, asr #4
    add     r3, r3, #1
    str     r3, [lr, #FLL_HD]
    add     r3, r11, #CS_U0
    ldmia   r3, {r4, r5}
    cmp     r1, #0
    bmi     .Lf_ceil
    b       .Lf_floor

@ ---- floors and ceilings: exact every fourth row, linear in between, the
@ light every 16 rows
    .macro FLATLOOP kstep, name
\name:
\name\()_group:
    @ Load the five consecutive flat parameters in one transfer.
    @ r1=cm, r3=L, r9=hd, r10=fade, r11=far. Reload K only for
    @ textured rows; the distant constant-colour path does not need it.
    ldr     lr, =FL + FLL_CM
    ldmia   lr, {r1, r3, r9, r10, r11}
    ldr     lr, [r2]
    mov     lr, lr, lsr #8
    mul     r9, lr, r9
    mov     lr, r9, lsr #13
    cmp     lr, #127
    movhi   lr, #127
    ldrb    lr, [r10, lr]
    sub     r3, r3, lr
    cmp     r3, #1
    movlt   r3, #1
    cmp     r9, r11
    ldr     r11, [r1, r3, lsl #2]
    bhi     \name\()_far
    @ The row-table K can be much wider than A/B. ARM7TDMI's multiply
    @ time follows Rs, so keep A/B there, as the later rows already do.
    @ The colormap pointer in r1 is dead after the row load above.
    ldr     r1, [r2]
    mla     r3, r1, r6, r4              @ exact u, v of the current row
    mla     r10, r1, r7, r5
    tst     r12, #3
    beq     \name\()_blk
\name\()_single:
    and     lr, r10, #0xFC000000
    orr     lr, lr, r3, lsr #6
    ldrb    lr, [r8, lr, lsr #20]
    ldrb    lr, [r11, lr]
    orr     lr, lr, lr, lsl #8
    strh    lr, [r0], #240
    subs    r12, r12, #1
    beq     .Lf_flat_done
    ldr     r9, [r2, #\kstep]!
    tst     r12, #15
    beq     \name\()_group
    mla     r3, r9, r6, r4
    mla     r10, r9, r7, r5
    tst     r12, #3
    bne     \name\()_single
\name\()_blk:
    @ 4 rows: linear, by the distances (as the sharp floors)
    ldr     r1, [r2]
    ldr     r9, [r2, #4*\kstep]!
    sub     r9, r9, r1
    mov     r9, r9, asr #2
    mul     r1, r6, r9
    mul     r9, r7, r9
    FLATPX
    FLATPX
    FLATPX
    FLATPX
    subs    r12, r12, #4
    tstne   r12, #12
    bne     \name\()_blk
    cmp     r12, #0
    bne     \name\()_group
    b       .Lf_flat_done
\name\()_far:
    @ Both directions share the complete distant fill kernel. The
    @ signed table stride is the only difference. LR is available
    @ here (the original caller's LR was saved on the stack).
    mov     r10, #\kstep
    bl      .Lf_far_group
    cmp     r12, #0
    bne     \name\()_group
    b       .Lf_flat_done
    .endm
    @ one row: texel = tex[(v >> 26) * 64 + (u >> 26)], built as
    @ ((v & 0xFC000000) | (u >> 6)) >> 20 in the load's address
    .macro FLATPX
    and     lr, r10, #0xFC000000
    orr     lr, lr, r3, lsr #6
    ldrb    lr, [r8, lr, lsr #20]
    add     r3, r3, r1
    add     r10, r10, r9
    ldrb    lr, [r11, lr]
    orr     lr, lr, lr, lsl #8
    strh    lr, [r0], #240
    .endm

    FLATLOOP 4, .Lf_floor
    FLATLOOP -4, .Lf_ceil

.Lf_far_group:
    ldr     r3, =FL
    ldr     r3, [r3, #FLL_AVG]
    ldrb    r3, [r11, r3]
    orr     r3, r3, r3, lsl #8
    ands    r1, r12, #15
    moveq   r1, #16
    subs    r12, r12, r1
    @ Only a subsequent lighting group reads the next row-table pointer.
    mlane   r2, r10, r1, r2           @ kp += signed stride * count
    rsb     r1, r1, #16
    add     pc, pc, r1, lsl #2
    nop
    .rept 16
    strh    r3, [r0], #240
    .endr
    bx      lr
.Lf_flat_done:
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
    .ltorg

@ ---- wall faces
@ FACEBODY: the one-texel vertical span loop.
@ In: r0 p, r1 n > 0, r2 texcol, r3 v, r4 dv, r5 cm,
@ r7 = 0xFC0; trashes r1, r3, r6, r12, advances r0. Unrolled 8 times; the
@ first round enters part-way (a computed jump skips (8 - n % 8) % 8 pixels).
    .macro FACEPX
    and     r6, r7, r3, lsr #10
    add     r3, r3, r4
    ldrb    r6, [r2, r6]
    ldrb    r6, [r5, r6]
    orr     r6, r6, r6, lsl #8
    strh    r6, [r0], #240
    .endm
    .macro FACEBODY
    rsb     r12, r1, #0
    and     r12, r12, #7                @ pixels skipped in the first round
    add     r1, r1, r12
    add     r12, r12, r12, lsl #1
    add     pc, pc, r12, lsl #3         @ 6 instructions (24 bytes) per pixel
    nop
1:  FACEPX
    FACEPX
    FACEPX
    FACEPX
    FACEPX
    FACEPX
    FACEPX
    FACEPX
    subs    r1, r1, #8
    bne     1b
    .endm
.Lf_face:
    cmp     r2, r8
    bne     .Lf_pair_pixels
    @ Shared lanes: four or more rows below 1/8 texel reuse one shade.
    @ The reverse subtraction leaves C clear exactly when n >= 4;
    @ shorter spans retain C set and skip the step comparison.
    rsbs    r12, r1, #3
    cmplo   r4, #0x2000
    blo     .Lf_pair_mag
.Lf_single_normal:
    FACEBODY
.Lf_pixels_done:
    ldmfd   sp!, {r4-r9, lr}
    bx      lr

    .macro PAIRPX
    and     r12, r7, r3, lsr #10
    add     r3, r3, r4
    ldrb    r6, [r2, r12]
    ldrb    r12, [r8, r12]
    ldrb    r6, [r5, r6]
    ldrb    r12, [r5, r12]
    orr     r6, r6, r12, lsl #8
    strh    r6, [r0], #240
    .endm
.Lf_pair_pixels:
    @ Magnified, sufficiently long split-lane spans often use one
    @ texture row for several framebuffer rows. Reuse the exact
    @ lit pair, rather than re-fetching and shading it each row.
    rsbs    r12, r1, #3
    cmplo   r4, #0x4000
    blo     .Lf_pair_mag
.Lf_pair_normal:
    @ Four exact paired samples per iteration. Enter part-way for
    @ the first short group: PAIRPX is eight ARM instructions (32 B).
    @ This preserves the two independent texels and the v step.
    rsb     r6, r1, #0
    and     r6, r6, #3
    add     r1, r1, r6
    add     pc, pc, r6, lsl #5
    nop
1:  PAIRPX
    PAIRPX
    PAIRPX
    PAIRPX
    subs    r1, r1, #4
    bne     1b
    b       .Lf_pixels_done

@ Magnified wall: split lanes dv < 1/4 texel, shared lanes dv < 1/8.
@ r9 is the wrapped 64-byte row offset; r3/r4 hold the fractional
@ coordinate/step in 0.32. Carry means the integer row advanced.
@ Four- or two-row bursts require every advance to stay in the texel.
@ At a boundary draw and advance one row exactly.
.Lf_pair_mag:
    and     r9, r7, r3, lsr #10
    mov     r3, r3, lsl #16
    mov     r4, r4, lsl #16
.Lf_mag_load:
    ldrb    r6, [r2, r9]
    ldrb    r6, [r5, r6]
    cmp     r2, r8
    ldrneb  r12, [r8, r9]
    ldrneb  r12, [r5, r12]
    moveq   r12, r6
    orr     r6, r6, r12, lsl #8
.Lf_mag_group:
    cmp     r1, #4
    blo     .Lf_mag_two
    adds    r12, r3, r4, lsl #2
    bcs     .Lf_mag_two
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    mov     r3, r12
    subs    r1, r1, #4
    bne     .Lf_mag_group
    b       .Lf_pixels_done
.Lf_mag_two:
    cmp     r1, #2
    blo     .Lf_mag_single
    adds    r12, r3, r4, lsl #1
    bcs     .Lf_mag_single
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    mov     r3, r12
    subs    r1, r1, #2
    bne     .Lf_mag_group
    b       .Lf_pixels_done
.Lf_mag_single:
    strh    r6, [r0], #240
    subs    r1, r1, #1
    beq     .Lf_pixels_done
    adds    r3, r3, r4
    bcc     .Lf_mag_group
    add     r9, r9, #64
    and     r9, r9, r7
    b       .Lf_mag_load

@ ---- sky and plain colours
.Lf_sky:
    push    {r4, r5}
    ldr     r4, [sp, #8]                @ dv16
    tst     r1, #1
    addne   r1, r1, #1
    bne     2f
1:  mov     r5, r3, lsr #16
    ldrb    r5, [r2, r5, lsl #8]
    add     r3, r3, r4
    orr     r5, r5, r5, lsl #8
    strh    r5, [r0], #240
2:  mov     r5, r3, lsr #16
    ldrb    r5, [r2, r5, lsl #8]
    add     r3, r3, r4
    orr     r5, r5, r5, lsl #8
    strh    r5, [r0], #240
    subs    r1, r1, #2
    bne     1b
    pop     {r4, r5}
    bx      lr
.Lf_strip:
    @ (rows are read a byte at a time: this kernel runs where time is left)
1:  ldrb    r3, [r2], #1
    subs    r1, r1, #1
    orr     r3, r3, r3, lsl #8
    strh    r3, [r0], #240
    bne     1b
    bx      lr
.Lf_fill:
    @ Two stores per branch; the signed condition skips an odd tail.
    @ Callers supply n > 0 and a halfword-aligned stride.
1:  subs    r1, r1, #2
    strh    r2, [r0], #240
    strgeh  r2, [r0], #240
    bgt     1b
    bx      lr

@ ---- sprites: r3d_sprite_two (r3d_int.h)
@ A clipped opaque sprite span with distinct source columns. r2 = first
@ column, du = signed offset to the second. Zero texels leave the VRAM
@ lane below untouched. An opaque pair needs no read from VRAM.
.Lf_sprite:
    push    {r4-r9}
    add     r7, sp, #24
    ldmia   r7, {r4-r7}                 @ dv, cm, iw, du
1:  mov     r8, r3, lsr #16
    mla     r9, r8, r6, r2
    ldrb    r8, [r9]
    ldrb    r9, [r9, r7]
    orrs    r12, r8, r9
    beq     2f
    cmp     r8, #0
    ldrneb  r8, [r5, r8]
    ldreqh  r8, [r0]
    andeq   r8, r8, #255
    cmp     r9, #0
    ldrneb  r9, [r5, r9]
    ldreqh  r9, [r0]
    moveq   r9, r9, lsr #8
    orr     r8, r8, r9, lsl #8
    strh    r8, [r0]
2:  add     r0, r0, #240
    add     r3, r3, r4
    subs    r1, r1, #1
    bne     1b
    pop     {r4-r9}
    bx      lr
    .ltorg
.Lf_end:
    .equ    r3d_px_full_size, .Lf_end - r3d_px_full     @ (gba.ld: no larger than the place)

@ the place in the overlay: room for either (an error here: the sharp kernel
@ has outgrown it)
    .section .iwram_3d, "ax", %progbits
    .org    r3d_px + 3424
r3d_px_end:
    .global r3d_px_end
