@ r3d_loops.s - the raycaster's pixel loops, hand-scheduled ARM in IWRAM
@ (owner: gba). Mode 4 stores each ray's two pixels in one halfword.
@ Page 1 can overlap OBJ VRAM while the previous tile-mode display is live.
@ Use halfword stores for both equal-colour rays and split wall samples.
@ Section .iwram_3d: the IWRAM overlay's 3D group (G4, iwram_ovl.h),
@ loaded by plat_view3d(); never call these from outside it.

    .section .iwram_3d, "ax", %progbits
    .arm
    .align 2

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

@ void r3d_sky_loop(uint16_t *p, int n, const uint8_t *col, int32_t v16,
@                   int32_t dv16)
@ Sky column: n > 0 rows from p. col = sky + u (row stride 256); sky row =
@ v16 >> 16, v16 += dv16 per screen row (the caller keeps it inside the
@ texture for all n rows). The sky is untinted.
    .global r3d_sky_loop
    .type   r3d_sky_loop, %function
r3d_sky_loop:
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
    .size   r3d_sky_loop, . - r3d_sky_loop

@ void r3d_fill_loop(uint16_t *p, int n, uint32_t c2, int stride_bytes)
@ Solid halfword column / row fill.
    .global r3d_fill_loop
    .type   r3d_fill_loop, %function
r3d_fill_loop:
    @ Two stores per branch; the signed condition skips an odd tail.
    @ Callers supply n > 0 and a halfword-aligned stride.
1:  subs    r1, r1, #2
    strh    r2, [r0], r3
    strgeh  r2, [r0], r3
    bgt     1b
    bx      lr
    .size   r3d_fill_loop, . - r3d_fill_loop


@ void r3d_flat_loop(R3DFlat *f)
@ Floor / ceiling cast down one column: f->n > 0 rows from f->p (stride
@ 240 bytes). Per row: K = *kp (16.16 proj/(m+.5)), kp += +-4 (floors walk
@ the table up, ceilings down); u = u0 + K*A, v = v0 + K*B with 26
@ fractional bits, so the top 6 bits are the texel (wraps mod 64 for
@ free); texel = tex[v_int * 64 + u_int]. u and v are exact every 4th
@ row and linear in between (the perspective error over 4 rows is far
@ below a texel wherever texels are bigger than a row; nearer the horizon
@ the texture is minified and aliased anyway). The distance light is
@ refreshed every 16 rows (when the rows left reach a multiple of 16): D = (K >> 8) * hd (8 frac bits), level = L -
@ fade[D >> 13]; rows beyond `far` (same units) use the texture's
@ average colour (no far-away shimmer).
@ R3DFlat: 0 p, 4 n, 8 kp, 12 kdir (+4 / -4), 16 u0, 20 v0, 24 A, 28 B,
@          32 tex, 36 cm (16 x 256 colormap base), 40 L, 44 hd, 48 fade,
@          52 far, 56 avg
@ Registers: r0 p, r12 rows left, r2 kp (the current row), r4 u0, r5 v0,
@ r6 A, r7 B, r8 tex, r11 lit colormap row, r3 / r10 u / v of the current
@ row, r1 / r9 four-row u / v deltas, lr scratch (FL reloaded at each light refresh).
@ The K table has guard entries on both sides (one block may read up to
@ 4 rows past the end of the run).
    .equ FLL_U0,    16
    .equ FLL_V0,    20
    .equ FLL_CM,    36
    .equ FLL_L,     40
    .equ FLL_HD,    44
    .equ FLL_FADE,  48
    .equ FLL_FAR,   52
    .equ FLL_AVG,   56
    .macro FLATLOOP kstep, name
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
    beq     .Lfl_done
    ldr     r9, [r2, #\kstep]!
    tst     r12, #15
    beq     \name\()_group
    mla     r3, r9, r6, r4
    mla     r10, r9, r7, r5
    tst     r12, #3
    bne     \name\()_single
\name\()_blk:
    @ 4 rows: exact at both ends, linear in between
    ldr     r9, [r2, #4*\kstep]!
    mla     r1, r9, r6, r4
    mla     lr, r9, r7, r5
    sub     r1, r1, r3
    sub     r9, lr, r10
    FLATPX
    FLATPX
    FLATPX
    FLATPX
    subs    r12, r12, #4
    tstne   r12, #12
    bne     \name\()_blk
    cmp     r12, #0
    bne     \name\()_group
    b       .Lfl_done
\name\()_far:
    @ Both directions share the complete distant fill kernel. The
    @ signed table stride is the only difference. LR is available
    @ here (the original caller's LR was saved on the stack).
    mov     r10, #\kstep
    bl      .Lfl_far_group
    cmp     r12, #0
    bne     \name\()_group
    b       .Lfl_done
    .endm
    @ one row: texel = tex[(v >> 26) * 64 + (u >> 26)], built as
    @ ((v & 0xFC000000) | (u >> 6)) >> 20 in the load's address
    .macro FLATPX
    and     lr, r10, #0xFC000000
    orr     lr, lr, r3, lsr #6
    ldrb    lr, [r8, lr, lsr #20]
    add     r3, r3, r1, asr #2          @ use the same signed quarter-steps
    add     r10, r10, r9, asr #2
    ldrb    lr, [r11, lr]
    orr     lr, lr, lr, lsl #8
    strh    lr, [r0], #240
    .endm

    .global r3d_flat_loop
    .type   r3d_flat_loop, %function
r3d_flat_loop:
    stmfd   sp!, {r4-r11, lr}
    ldmia   r0, {r0-r8}                 @ p n kp kdir u0 v0 A B tex
    mov     r12, r1
    cmp     r3, #0
    blt     .Lfl_ceiling_group
    @ the column pass enters the two loops below directly with
    @ {r4-r11, lr} pushed and r0 p, r12 n, r2 kp, r4 u0, r5 v0, r6 A,
    @ r7 B, r8 tex in registers (FL holds L, hd, fade, cm, far, avg)
    FLATLOOP 4, .Lfl_floor
    FLATLOOP -4, .Lfl_ceiling

.Lfl_far_group:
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
.Lfl_done:
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
    .ltorg
    .size   r3d_flat_loop, . - r3d_flat_loop

@ ---------------------------------------------------------------------------
@ int r3d_column_asm(ColState *s)
@ The column pass in assembly: walks the ray through the grid (DDA) and
@ handles each boundary, until the column is finished or something needs
@ the C reference (boundary() in r3d.iwram.c, which handles door / lift
@ cells and roofed cells seen from under the sky).
@ Walk: step the ray until the next cell's look number (r3d.c setup_looks:
@ one byte a cell; the same number = the same region) differs from the
@ region's, the ray leaves the map, or reaches the max distance. R3DWalk
@ layout (r3d_int.h): 0 sdx, 4 sdy, 8 ddx, 12 ddy, 16 cx, 20 cy, 24 idx,
@ 28 ix, 32 iy, 36 look, 40 cls, 44 cells, 48 maxd; out: 52 d, 56 w0,
@ 60 w1, 64 side.
@ Under the sky, once a column is closed up to the horizon, only something
@ taller than the line of sight over that edge can show. Look numbers are
@ sorted by height: .Lba_behind crosses the rest with one compare a cell.
@ Boundary (res 0 = the next cell differs, res 1 = the ray left the map):
@   open next cell : close the floor run and/or the ceiling run when their
@                    properties change, riser, upper face, take it over
@   solid with a top lower than the ceiling (or under the sky) : a block,
@                    draw its side and walk over its top
@   solid otherwise (or outside) : ceiling / sky, wall face, column done
@ then push a clip checkpoint if the window changed and test for the end.
@ Returns 1 = column finished, 2 = max distance reached (the caller runs
@ the floor / ceiling to the horizon), 3 / 4 = boundary with res 0 / 1
@ not handled here (the caller runs the C boundary(), then calls again).
@ Stack frame: [sp] old ytop, [sp+4] old ybot, [sp+8] alignment.
    .equ CS_D,      52
    .equ CS_W0,     56
    .equ CS_W1,     60
    .equ CS_SIDE,   64
    .equ CS_IDX,    24
    .equ CS_CLS,    40
    .equ CS_CELLS,  44
    .equ CS_MAXD,   48
    .equ CS_RDX,    68
    .equ CS_RDY,    72
    .equ CS_STX,    76
    .equ CS_STY,    80
    .equ CS_FZ4,    84
    .equ CS_CZ4,    88
    .equ CS_FTEX,   92
    .equ CS_CTEX,   96
    .equ CS_LIGHT,  100
    .equ CS_SKY,    104
    .equ CS_YTOP,   108
    .equ CS_YBOT,   112
    .equ CS_C,      116
    .equ CS_NCP,    120
    .equ CS_COL,    124
    .equ CS_CM,     128
    .equ CS_CPS,    132
    .equ CS_EZ4,    136
    .equ CS_HOR12R, 140
    .equ CS_PROJ,   144
    .equ CS_ETOP,   148
    .equ CS_EX,     152
    .equ CS_EY,     156
    .equ CS_HOR,    160
    .equ CS_INVPROJ, 164
    .equ CS_EZ,     168
    .equ CS_D16,    172
    .equ CS_K8,     176
    .equ CS_AMB,    180
    .equ CS_FACE_STYLE, 184
    .equ CS_LIMIT,  188
    .equ WK_DDX,    8
    .equ WK_DDY,    12
    .equ FL_P,      0
    .equ FL_N,      4
    .equ FL_KP,     8
    .equ FL_KDIR,   12
    .equ FL_A,      24
    .equ FL_B,      28
    .equ FL_TEX,    32
    .equ FL_L,      40
    .equ FL_HD,     44
    .equ FL_AVG,    56
    .equ MAXCP,     14
    .equ TEX_SKY,   255

@ CPSTORE: push the clip checkpoint (d8, ytop = r2, ybot = r3) as one word.
@ The window rows are inside [0, vh] and d8 < 20480 (d < maxd), so the
@ fields need no clamping. Trashes r0, r1, r12.
    .macro CPSTORE
    ldr     r0, [r11, #CS_NCP]
    ldr     r1, [r11, #CS_CPS]
    cmp     r0, #MAXCP
    addlt   r12, r0, #1
    strlt   r12, [r11, #CS_NCP]
    movge   r0, #MAXCP - 1
    ldr     r12, [r11, #CS_D16]
    mov     r12, r12, lsr #13           @ d8
    orr     r12, r12, r2, lsl #16       @ top
    orr     r12, r12, r3, lsl #24       @ bot
    str     r12, [r1, r0, lsl #2]
    .endm

    .global r3d_column_asm
    .type   r3d_column_asm, %function
r3d_column_asm:
    stmfd   sp!, {r4-r11, lr}
    sub     sp, sp, #12
    mov     r11, r0

    @ ======== walk (r11 = s) ========
.Lc_walk_s:
    ldmia   r11, {r0-r10}               @ sdx sdy ddx ddy cx cy idx ix iy look cls
    add     r6, r9, r6                  @ carry the look pointer through the walk
    cmp     r10, #255                   @ no number: every next cell is a boundary
    moveq   r10, #256
    cmp     r0, r1
    bhs     .Lw_y
    @ ---- x step
.Lw_x:
    subs    r4, r4, #1
    bmi     .Lw_out_x
    add     r0, r0, r2
    ldrb    lr, [r6, r7]!
    cmp     lr, r10
    @ On an unchanged cell, decide the next axis here rather than
    @ taking a branch back to the common dispatch and another to Y.
    bne     .Lw_x_diff
    cmp     r0, r1
    blo     .Lw_x
.Lw_y:
    subs    r5, r5, #1
    bmi     .Lw_out_y
    add     r1, r1, r3
    ldrb    lr, [r6, r8]!
    cmp     lr, r10
    bne     .Lw_y_diff
    cmp     r0, r1
    bhs     .Lw_y
    b       .Lw_x
.Lw_x_diff:
    sub     r10, r0, r2                 @ distance and side of this boundary
    mov     r7, #0
    b       .Lw_diff
.Lw_y_diff:
    sub     r10, r1, r3
    mov     r7, #1
.Lw_diff:
    @ Far and visible boundaries both publish the same final walk.
    sub     r6, r6, r9
    stmia   r11, {r0-r6}
.Lw_hit:                                @ r6 idx, r7 side, r10 d, lr look number
    ldr     r8, [r11, #CS_MAXD]
    cmp     r10, r8
    bhs     .Lw_far
    str     r7, [r11, #CS_SIDE]
    str     lr, [r11, #CS_CLS]          @ the next cell is the region from now on
    ldr     r12, [r11, #CS_CELLS]
    add     r12, r12, r6, lsl #3
    ldmia   r12, {r4, r5}
    mov     r9, #0

    @ ======== boundary: r11 = s, r4 / r5 = next cell, r9 = res ========
.Lc_bnd:
    tst     r5, #0x30000                @ door / lift -> C
    bne     .Lba_slow
    tst     r4, #0xFF
    bne     1f
    @ open: a roofed cell seen from under the sky -> C
    ldr     r0, [r11, #CS_SKY]
    cmp     r0, #0
    beq     1f
    and     r1, r4, #0xFF0000
    cmp     r1, #(TEX_SKY << 16)
    bne     .Lba_slow
    b       .Lba_open_sky
1:
    @ ---- scale at this boundary (r10 = d < maxd = 40 cells, so the
    @ table index d16 >> 13 is below 20480)
    mov     r0, r10, lsl #6
    str     r0, [r11, #CS_D16]
    mov     r1, r0, lsr #13
    ldr     r2, =gba_recip8
    ldr     r1, [r2, r1, lsl #2]
    ldr     r2, [r11, #CS_PROJ]
    mul     r10, r1, r2
    mov     r10, r10, lsr #15           @ r10 = k8
    ldr     r8, [r11, #CS_EZ4]          @ r8 = ez4
    @ A solid interior wall always closes the window. Its final
    @ checkpoint never compares against the old window on the stack.
    tst     r4, #0xFF
    beq     .Lba_open_in
    ldr     r0, [r11, #CS_SKY]
    cmp     r0, #0
    beq     .Lba_wall
    add     r2, r11, #CS_YTOP
    ldmia   r2, {r0, r1}
    stmia   sp, {r0, r1}
    b       .Lba_solid
.Lba_open_in:
    add     r2, r11, #CS_YTOP
    ldmia   r2, {r0, r1}
    stmia   sp, {r0, r1}

    @ ======== open next cell ========
    mov     r6, r4, asr #24
    mov     r6, r6, lsl #7              @ r6 = nfz4
    ldr     r7, [r11, #CS_FZ4]          @ r7 = region fz4
    @ The open-to-open path here starts indoors. Resolve the incoming
    @ light once for both planes and for the new sector state.
    mov     r9, r5, lsr #8
    ands    r9, r9, #255
    ldreq   r9, [r11, #CS_AMB]
    @ A changed effective light already ends both plane spans.
    @ Cathedral's nave crosses many such boundaries. Skip redundant
    @ geometry/material comparisons, keeping floor then ceiling order.
    ldr     r0, [r11, #CS_LIGHT]
    cmp     r0, r9
    bne     .Lba_both_planes
    cmp     r6, r7
    bne     2f
    ldr     r1, [r11, #CS_FTEX]
    eor     r1, r4, r1, lsl #8
    tst     r1, #0xFF00
    beq     3f
2:  bl      .Lba_close_floor
3:  mov     r2, r5, lsl #24
    mov     r2, r2, asr #17             @ incoming ceiling height
    ldr     r3, [r11, #CS_CZ4]
    cmp     r2, r3
    bne     4f
    ldr     r1, [r11, #CS_CTEX]         @ old ceiling is not sky
    eor     r1, r4, r1, lsl #16
    tst     r1, #0xFF0000
    beq     .Lba_indoor_faces
4:  bl      .Lba_close_ceil
.Lba_indoor_faces:
    @ riser: the next floor is higher
    cmp     r6, r7
    ble     6f
    ldr     r12, [r11, #CS_HOR12R]
    sub     r0, r8, r6
    mla     r0, r10, r0, r12
    sub     r1, r8, r7
    mla     r1, r10, r1, r12
    add     r12, r11, #CS_YTOP
    ldmia   r12, {r2, r3}
    cmp     r2, r0, asr #12
    movlt   r2, r0, asr #12             @ clipped top of the step
    cmp     r2, r3
    bge     6f
    str     r2, [r11, #CS_YBOT]
    mov     r0, r2
    cmp     r3, r1, asr #12
    movgt   r3, r1, asr #12             @ clipped bottom
    cmp     r0, r3
    bge     6f
    mov     r1, r3
    mov     r2, r4, lsr #8
    and     r2, r2, #0xFF               @ next floor texture
    ldr     r3, [r11, #CS_LIGHT]
    sub     r3, r3, #1                  @ step faces: one level darker
    bl      .Lba_face
6:
    @ upper face: the next ceiling is lower (region not under the sky)
    mov     r0, r4, lsr #16
    and     r0, r0, #0xFF
    cmp     r0, #TEX_SKY                @ the ceiling opens to the sky: no face
    beq     7f
    mov     r0, r5, lsl #24
    mov     r0, r0, asr #17             @ ncz4
    ldr     r1, [r11, #CS_CZ4]
    cmp     r0, r1
    bge     7f
    bl      .Lba_rowof                  @ yu
    ldr     r3, [r11, #CS_YBOT]
    cmp     r0, r3
    movgt   r0, r3                      @ y1 = min(yu, ybot)
    mov     r1, r0
    ldr     r0, [r11, #CS_YTOP]
    cmp     r0, r1
    bge     7f
    str     r1, [r11, #CS_YTOP]
    mov     r2, r4, lsr #16
    and     r2, r2, #0xFF
    ldr     r3, [r11, #CS_LIGHT]
    sub     r3, r3, #1
    bl      .Lba_face
7:
.Lba_set_open:
    @ the next cell is the region now
    str     r6, [r11, #CS_FZ4]
    mov     r0, r5, lsl #24
    mov     r0, r0, asr #17             @ ceil height
    mov     r1, r4, lsr #8
    and     r1, r1, #0xFF               @ floor texture
    mov     r2, r4, lsr #16
    and     r2, r2, #0xFF               @ ceiling texture
    cmp     r2, #TEX_SKY
    moveq   r7, #1
    movne   r7, #0                     @ sky
    mov     r3, r9                      @ resolved incoming light
    @ Five consecutive words: cz4, ftex, ctex, light, sky.
    @ r7 is dead at the checkpoint; the next walk reloads r0-r11.
    add     r12, r11, #CS_CZ4
    stmia   r12, {r0-r3, r7}
    b       .Lba_checkpoint

.Lba_both_planes:
    bl      .Lba_close_floor
    bl      .Lba_close_ceil
    b       .Lba_indoor_faces

    @ Two outdoor open sectors share their sky. Only their floor can
    @ narrow the clip window. Reuse the old projected edge for the
    @ flat and the riser and skip the indoor ceiling tests.
.Lba_open_sky:
    @ Only the floor can change between outdoor sectors. Keep the open
    @ bottom in r7 and write one new checkpoint if either floor closes it.
    mov     r0, r10, lsl #6
    str     r0, [r11, #CS_D16]
    mov     r1, r0, lsr #13
    ldr     r2, =gba_recip8
    ldr     r1, [r2, r1, lsl #2]
    ldr     r2, [r11, #CS_PROJ]
    mul     r10, r1, r2
    mov     r10, r10, lsr #15
    mov     r6, r4, asr #24
    mov     r6, r6, lsl #7               @ incoming floor
    ldr     r0, [r11, #CS_FZ4]           @ outgoing floor
    ldr     r8, [r11, #CS_EZ4]
    ldr     r7, [r11, #CS_YBOT]
    ldr     lr, [r11, #CS_HOR12R]
    sub     r2, r8, r0
    mla     r9, r10, r2, lr
    mov     r9, r9, asr #12              @ outgoing edge
    cmp     r6, r0
    bgt     .Lba_sky_step
    @ At equal or lower height no riser is possible.
    cmp     r2, #0
    cmpgt   r7, r9
    ble     .Lba_sky_sector
    @ Equal floor, material and light may span a change in ceiling height.
    cmp     r6, r0
    bne     .Lba_sky_drop
    ldr     r1, [r11, #CS_FTEX]
    eor     r1, r4, r1, lsl #8
    tst     r1, #0xff00
    bne     .Lba_sky_drop
    mov     r1, r5, lsr #8
    ands    r1, r1, #255
    ldreq   r1, [r11, #CS_AMB]
    ldr     r2, [r11, #CS_LIGHT]
    cmp     r1, r2
    beq     .Lba_sky_sector
.Lba_sky_drop:
    ldr     r3, [r11, #CS_YTOP]
    cmp     r3, r9
    movlt   r3, r9
    mov     r12, r7
    mov     r7, r3
    ldr     r1, [r11, #CS_FTEX]
    ldr     r2, [r11, #CS_LIGHT]
    bl      .Lba_flat
    b       .Lba_sky_changed
.Lba_sky_step:
    @ Keep the incoming projected edge across the flat call. Its
    @ callee-saved r6 survives; the raw cell still owns the floor height.
    sub     r3, r8, r6
    mla     r6, r10, r3, lr
    cmp     r7, r6, asr #12
    ble     .Lba_sky_sector
    cmp     r2, #0
    ble     .Lba_sky_side
    cmp     r7, r9
    ble     .Lba_sky_side
    ldr     r3, [r11, #CS_YTOP]
    cmp     r3, r9
    movlt   r3, r9
    mov     r12, r7
    mov     r7, r3
    ldr     r1, [r11, #CS_FTEX]
    ldr     r2, [r11, #CS_LIGHT]
    bl      .Lba_flat
.Lba_sky_side:
    ldr     r2, [r11, #CS_YTOP]
    cmp     r2, r6, asr #12
    movlt   r2, r6, asr #12
    cmp     r7, r2
    ble     .Lba_sky_changed
    cmp     r7, r9
    movlt   r9, r7
    mov     r7, r2
    mov     r0, r2
    cmp     r0, r9
    bge     .Lba_sky_changed
    mov     r1, r9
    mov     r2, r4, lsr #8
    and     r2, r2, #255
    ldr     r3, [r11, #CS_LIGHT]
    sub     r3, r3, #1
    bl      .Lba_face
.Lba_sky_changed:
    ldr     r3, [r11, #CS_YBOT]
    cmp     r7, r3
    beq     .Lba_sky_sector
    mov     r3, r7
    str     r3, [r11, #CS_YBOT]
    ldr     r2, [r11, #CS_YTOP]
    CPSTORE
.Lba_sky_sector:
    mov     r0, r4, asr #24             @ incoming floor (r6 may hold its row edge)
    mov     r0, r0, lsl #7
    mov     r1, r5, lsl #24
    mov     r1, r1, asr #17
    mov     r2, r4, lsr #8
    and     r2, r2, #255
    add     r12, r11, #CS_FZ4
    stmia   r12, {r0-r2}
    mov     r3, r5, lsr #8
    ands    r3, r3, #255
    ldreq   r3, [r11, #CS_AMB]
    str     r3, [r11, #CS_LIGHT]
    mov     r3, r7
    ldr     r2, [r11, #CS_YTOP]
    cmp     r2, r3
    bge     .Lba_done
    b       .Lba_sky_end_test

    @ ======== solid next cell (or outside) ========
.Lba_solid:
ba_solid:                              @ (named for the profiler)
    bl      .Lba_close_floor
    @ ---- under the sky: a block as tall as its ceil_h, else 256 units
    ldr     r7, [r11, #CS_FZ4]
    add     r6, r7, #(256 << 4)         @ default top
    cmp     r9, #0
    bne     1f
    mov     r0, r4, asr #24             @ fh
    mov     r1, r5, lsl #24
    mov     r1, r1, asr #24             @ ch
    cmp     r1, r0
    movgt   r6, r1, lsl #7              @ explicit top
1:  cmp     r6, r7
    ble     2f
    ldr     r12, [r11, #CS_HOR12R]
    sub     r0, r8, r6
    mla     r0, r10, r0, r12
    sub     r1, r8, r7
    mla     r1, r10, r1, r12
    add     r12, r11, #CS_YTOP
    ldmia   r12, {r2, r3}
    cmp     r2, r0, asr #12
    movlt   r2, r0, asr #12
    cmp     r2, r3
    strlt   r2, [r11, #CS_YBOT]
    cmp     r3, r1, asr #12
    movgt   r3, r1, asr #12
    cmp     r2, r3
    bge     2f
    mov     r0, r2
    mov     r1, r3
    and     r2, r4, #0xFF               @ wall texture
    ldr     r3, [r11, #CS_LIGHT]
    bl      .Lba_face
2:  cmp     r9, #0
    beq     3f
    @ the map's edge: sky above, column done
    ldr     r0, [r11, #CS_YTOP]
    ldr     r1, [r11, #CS_YBOT]
    cmp     r0, r1
    blt     .Lba_edge_sky
    b       .Lba_mark_done
3:  @ walk across its roof
    str     r6, [r11, #CS_FZ4]
    mov     r0, r4, lsr #8
    ands    r0, r0, #0xFF
    andeq   r0, r4, #0xFF               @ roof texture: floor_tex or the wall's
    str     r0, [r11, #CS_FTEX]
    mov     r0, r5, lsr #8
    ands    r0, r0, #0xFF
    ldreq   r0, [r11, #CS_AMB]
    str     r0, [r11, #CS_LIGHT]
    b       .Lba_checkpoint

.Lba_edge_sky:
    bl      .Lba_sky
    b       .Lba_mark_done

.Lba_wall:
    bl      .Lba_close_floor
    @ ---- under a roof: a wall up to the ceiling closes the column
    bl      .Lba_close_ceil
    ldr     r0, [r11, #CS_YTOP]
    ldr     r1, [r11, #CS_YBOT]
    cmp     r0, r1
    bge     .Lba_mark_done
    and     r2, r4, #0xFF
    ldr     r3, [r11, #CS_LIGHT]
    bl      .Lba_face
.Lba_mark_done:
    ldr     r3, [r11, #CS_YBOT]
    str     r3, [r11, #CS_YTOP]
    mov     r2, r3
    @ Drawn boundaries enter with ytop < ybot: column() starts open,
    @ and both boundary paths stop before another walk if it closes.
    @ This terminal path sets ytop = ybot, so the saved open window
    @ must have changed and its closing checkpoint is always required.
    CPSTORE
    b       .Lba_done

    @ ======== checkpoint + end tests ========
.Lba_checkpoint:
ba_checkpoint:                              @ (named for the profiler)
    ldr     r2, [r11, #CS_YTOP]
    ldr     r3, [r11, #CS_YBOT]
    ldmia   sp, {r0, r1}
    cmp     r2, r0
    cmpeq   r3, r1
    beq     4f
    CPSTORE
4:  cmp     r2, r3
    bge     .Lba_done
    @ under the sky: done when the open rows are above the tallest top
    ldr     r0, [r11, #CS_SKY]
    cmp     r0, #0
    beq     .Lc_walk_s
.Lba_sky_end_test:
    ldr     r12, [r11, #CS_HOR]
    subs    r12, r12, r3                @ rows between the edge and the horizon
    bmi     .Lc_walk_s                  @ floors at any distance can still show
    @ ======== behind: closed up to the horizon or above it ========
    @ A height h beyond this distance d shows only if it passes the line
    @ of sight over the edge: h > ez + rows * d / proj (less a sixteenth,
    @ for the reciprocals' rounding). Nothing as low as the region shows
    @ either: the edge is at or above that height's row here, and a height
    @ above the eye only sinks towards the horizon.
    ldr     r0, [r11, #CS_D16]
    ldr     r1, [r11, #CS_INVPROJ]
    umull   r2, r1, r0, r1              @ world units a row, 16.16
    mul     r0, r12, r1
    mov     r0, r0, lsr #12
    sub     r0, r0, r0, lsr #4
    add     r0, r0, r8                  @ the line of sight, 1/16 units
    ldr     r1, [r11, #CS_FZ4]
    cmp     r0, r1
    movlt   r0, r1
    ldr     r1, [r11, #CS_ETOP]
    cmp     r1, r0
    ble     .Lba_done                   @ nothing on the map is taller
    mov     r0, r0, asr #7
    cmp     r0, #126
    movgt   r0, #126
    cmn     r0, #72
    mvnlt   r0, #71                     @ (-72: no limit)
    ldr     r12, [r11, #CS_LIMIT]
    ldrb    r12, [r12, r0]              @ look numbers below this cannot show
    ldmia   r11, {r0-r9}
    add     r6, r9, r6
    mov     r10, r6
    cmp     r0, r1
    bhs     .Lh_y
.Lh_x:
    subs    r4, r4, #1
    bmi     .Lh_out_x
    add     r0, r0, r2
    ldrb    lr, [r6, r7]!
    cmp     lr, r12
    bhs     .Lh_x_stop
    cmp     r0, r1
    blo     .Lh_x
.Lh_y:
    subs    r5, r5, #1
    bmi     .Lh_out_y
    add     r1, r1, r3
    ldrb    lr, [r6, r8]!
    cmp     lr, r12
    bhs     .Lh_y_stop
    cmp     r0, r1
    bhs     .Lh_y
    b       .Lh_x
.Lh_out_x:
    mov     r12, r6
    mov     r8, r0
    mov     r4, #0
    mov     r7, #0
    b       .Lh_out
.Lh_out_y:
    mov     r12, r6
    mov     r8, r1
    mov     r5, #0
    mov     r7, #1
.Lh_out:
    mvn     lr, #0                      @ the map's edge
    b       .Lh_stop
.Lh_x_stop:
    sub     r12, r6, r7
    sub     r8, r0, r2
    mov     r7, #0
    b       .Lh_stop
.Lh_y_stop:
    sub     r12, r6, r8
    sub     r8, r1, r3
    mov     r7, #1
.Lh_stop:
    @ r12 = the last cell crossed, r8 = d. That cell is the region now.
    sub     r6, r6, r9
    stmia   r11, {r0-r6}
    cmp     r12, r10
    mov     r10, r8
    beq     1f
    sub     r12, r12, r9
    ldr     r0, [r11, #CS_CELLS]
    add     r0, r0, r12, lsl #3
    ldmia   r0, {r1, r2}
    ands    r3, r1, #0xFF               @ a block: walked over its roof
    movne   r0, r2, lsl #24
    movne   r0, r0, asr #17
    moveq   r0, r1, asr #24
    moveq   r0, r0, lsl #7
    str     r0, [r11, #CS_FZ4]
    mov     r0, r1, lsr #8
    ands    r0, r0, #0xFF
    moveq   r0, r3
    str     r0, [r11, #CS_FTEX]
    mov     r0, r2, lsr #8
    ands    r0, r0, #0xFF
    ldreq   r0, [r11, #CS_AMB]
    str     r0, [r11, #CS_LIGHT]
1:  cmp     lr, #0
    bpl     .Lw_hit
    b       .Lw_edge
.Lba_done:
    mov     r0, #1
    b       .Lc_exit
.Lba_slow:
    str     r10, [r11, #CS_D]
    add     r0, r11, #CS_W0
    stmia   r0, {r4, r5}
    add     r0, r9, #3                  @ 3 / 4: the C boundary, res 0 / 1
.Lc_exit:
    add     sp, sp, #12
    ldmfd   sp!, {r4-r11, lr}
    bx      lr

@ Map exits are less common. Keep them off the changed-cell path.
.Lw_out_x:
    mov     r4, #0
    mov     r10, r0
    mov     r7, #0
    b       .Lw_out
.Lw_out_y:
    mov     r5, #0
    mov     r10, r1
    mov     r7, #1
.Lw_out:
    sub     r6, r6, r9
    stmia   r11, {r0-r6}
.Lw_edge:
    ldr     r8, [r11, #CS_MAXD]
    cmp     r10, r8
    bhs     .Lw_far
    str     r7, [r11, #CS_SIDE]
    mov     r4, #1                      @ solid, texture 1
    mov     r5, #0
    mov     r9, #1
    b       .Lc_bnd
.Lw_far:
    mov     r0, #2
    b       .Lc_exit

@ ---- r0 = z4 -> r0 = row edge (uses r8 = ez4, r10 = k8); keeps r1-r11
.Lba_rowof:
ba_rowof:                              @ (named for the profiler)
    sub     r0, r8, r0
    ldr     r12, [r11, #CS_HOR12R]
    mla     r0, r10, r0, r12
    mov     r0, r0, asr #12
    bx      lr

@ ---- close the region's floor run (keeps r4-r11)
.Lba_close_floor:
ba_close_floor:                              @ (named for the profiler)
    ldr     r0, [r11, #CS_FZ4]
    subs    r1, r8, r0
    bxle    lr                          @ eye at / below the floor: invisible
    ldr     r2, [r11, #CS_HOR12R]
    ldr     r12, [r11, #CS_YBOT]
    mla     r3, r10, r1, r2
    mov     r3, r3, asr #12             @ yf = rowof(fz4)
    cmp     r3, r12
    bxge    lr
    ldr     r1, [r11, #CS_YTOP]
    cmp     r3, r1
    movlt   r3, r1                      @ tp = max(yf, ytop)
    str     r3, [r11, #CS_YBOT]
    ldr     r1, [r11, #CS_FTEX]
    ldr     r2, [r11, #CS_LIGHT]
    b       .Lba_flat                   @ rows [tp, old ybot)

@ ---- close the region's ceiling run (keeps r4-r11)
.Lba_close_ceil:
ba_close_ceil:                              @ (named for the profiler)
    ldr     r0, [r11, #CS_CZ4]
    subs    r1, r8, r0
    bxge    lr
    ldr     r2, [r11, #CS_HOR12R]
    ldr     r3, [r11, #CS_YTOP]
    mla     r12, r10, r1, r2
    mov     r12, r12, asr #12           @ yc = rowof(cz4)
    cmp     r12, r3
    bxle    lr
    ldr     r1, [r11, #CS_YBOT]
    cmp     r12, r1
    movgt   r12, r1                     @ bt = min(yc, ybot)
    str     r12, [r11, #CS_YTOP]
    ldr     r1, [r11, #CS_CTEX]
    ldr     r2, [r11, #CS_LIGHT]
    @ rows [old ytop, bt) fall through to the shared span setup

@ ---- flat: r0 = z4, r1 = tex, r2 = light, r3 = y0, r12 = y1 (keeps r4-r11).
@ Sets up the registers of r3d_flat_loop's floor / ceiling loop and enters
@ it (its exit pops what is pushed here and returns to the caller).
.Lba_flat:
ba_flat:                              @ (named for the profiler)
    cmp     r3, r12
    bxge    lr
    stmfd   sp!, {r4-r11, lr}
    and     r1, r1, #63                 @ texture id
    ldr     r7, =r3d_plane_ids          @ flat-only material table
    ldrb    r1, [r7, r1]
    ldr     r6, =r3d_texc
    ldr     r6, [r6, r1, lsl #2]        @ pixels (per-frame cache)
    ldr     r7, =r3d_avgc
    ldrb    r7, [r7, r1]                @ average texel
    cmp     r6, #0
    cmpne   r7, #0
    bleq    .Lfl_texslow
    ldr     lr, =FL
    str     r2, [lr, #FLL_L]
    str     r7, [lr, #FLL_AVG]
    sub     r12, r12, r3                @ n
    ldr     r7, =r3d_texpix             @ pixels per texture (VRAM cache)
    add     r7, r7, r1, lsl #1
    ldrh    r2, [r7]
    add     r2, r2, r12
    strh    r2, [r7]
    ldr     r4, [r11, #CS_HOR]
    ldr     r2, [r11, #CS_COL]
    ldr     r7, [r11, #CS_RDY]
    ldr     r11, [r11, #CS_RDX]
    add     r2, r2, r3, lsl #8
    sub     r2, r2, r3, lsl #4          @ p = col + y0 * 240
    subs    r5, r8, r0                  @ hd4 = ez4 - z4 (never 0 here)
    mov     r8, r6                      @ tex
    mov     r0, r2
    sub     r4, r3, r4                  @ floor: m0 = y0 - hor
    mvnle   r4, r4                      @ ceiling: m0 = hor - y0 - 1
    rsble   r5, r5, #0
    movle   r3, #1
    movgt   r3, #0
    cmp     r4, #0
    movlt   r4, #0
    cmp     r4, #255
    movgt   r4, #255
    ldr     r2, =r3d_rowk_buf + 16
    add     r2, r2, r4, lsl #2          @ kp = &r3d_rowk[m0]
    cmp     r5, #0x4000
    movge   r5, #0x4000
    subge   r5, r5, #1                  @ hd4 <= 0x3FFF
    mul     r6, r11, r5
    mov     r6, r6, asr #10             @ A = rdx * hd4 >> 10
    mul     r1, r7, r5
    mov     r7, r1, asr #10             @ B = rdy * hd4 >> 10
    mov     r1, r5, asr #4
    add     r1, r1, #1
    str     r1, [lr, #FLL_HD]
    ldr     r4, [lr, #FLL_U0]
    ldr     r5, [lr, #FLL_V0]
    cmp     r3, #0
    beq     .Lfl_floor_group
    b       .Lfl_ceiling_group

@ r1 = texture id, r6 = r3d_texc[id], r7 = r3d_avgc[id] (one of them 0):
@ resolve both through the THUMB helpers (keeps r0-r5, r8-r12)
.Lfl_texslow:
    stmfd   sp!, {r0-r3, r12, lr}
    cmp     r6, #0
    bne     1f
    mov     r0, r1
    ldr     r12, =r3d_texture
    mov     lr, pc
    bx      r12
    mov     r6, r0
    ldr     r1, [sp, #4]
1:  cmp     r7, #0
    bne     2f
    mov     r0, r1
    ldr     r12, =r3d_texavg
    mov     lr, pc
    bx      r12
    mov     r7, r0
2:  ldmfd   sp!, {r0-r3, r12, lr}
    bx      lr

@ C fallback addresses the same textured face loop as the DDA fast path.
    .global r3d_boundary_face
    .type r3d_boundary_face, %function
r3d_boundary_face:
    push    {r11, lr}
    ldr     r11, [sp, #8]
    bl      .Lba_face
    pop     {r11, lr}
    bx      lr
    .size r3d_boundary_face, . - r3d_boundary_face

@ ---- face: r0 = y0, r1 = y1 (y0 < y1), r2 = tex id, r3 = light (keeps r4-r11)
.Lba_face:
ba_face:                              @ (named for the profiler)
    stmfd   sp!, {r4-r9, lr}
    mov     r4, r0                      @ y0
    sub     r5, r1, r0                  @ n
    mov     r9, r3                      @ light
    and     r0, r2, #63
    ldr     r6, =r3d_texpix             @ pixels per texture (VRAM cache)
    add     r6, r6, r0, lsl #1
    ldrh    r7, [r6]
    add     r7, r7, r5
    strh    r7, [r6]
    ldr     r6, =r3d_texc
    ldr     r6, [r6, r0, lsl #2]
    cmp     r6, #0
    bne     1f
    @ The id is already masked and the cache miss is known. The
    @ remaining setup reloads r0-r3; only the callee-saved face state
    @ must survive this ARM-to-THUMB call.
    ldr     r12, =r3d_texture
    mov     lr, pc
    bx      r12
    mov     r6, r0                      @ texture
1:
    @ u = hit coordinate along the boundary
    ldr     r2, [r11, #CS_D16]
    ldr     r3, [r11, #CS_SIDE]        @ 0 or 1 (DDA hit axis)
    sub     r0, r11, r3, lsl #2
    ldr     r1, [r0, #CS_EY]           @ EY for X side; EX for Y
    ldr     r0, [r0, #CS_RDY]          @ RDY for X side; RDX for Y
    smull   r12, lr, r2, r0            @ Rs = signed ray
    mov     r12, r12, lsr #16
    orr     r12, r12, lr, lsl #16
    add     r12, r12, r1
    add     r0, r11, r3, lsl #2
    ldr     r1, [r0, #CS_STX]          @ STX / STY are always +/-1
    ldr     r0, [r11, #CS_FACE_STYLE]
    cmp     r1, #0                      @ the face normal opposes the ray step
    addpl   r9, r9, r0, lsr #8         @ north/west faces catch the key light
    submi   r9, r9, r0, lsr #8
    eor     r1, r1, r3, lsl #31        @ invert sign on Y side
    eor     r12, r12, r1, asr #31
    bic     r12, r12, #0xFF000000
    bic     r12, r12, #0x00C00000
    ldr     lr, [r11, #CS_INVPROJ]
    umull   r1, r7, r2, lr              @ v step, 16.16
    tst     r0, #1                      @ split wall samples
    bne     .Lba_split_u
    add     r6, r6, r12, lsr #16
    mov     r8, r6
.Lba_u_ready:
    @ light - side - fade[d16 >> 21] -> colormap row
    sub     r9, r9, r3
    mov     r1, r2, lsr #21
    cmp     r1, #127
    movhi   r1, #127
    ldr     r0, =r3d_fade
    ldrb    r1, [r0, r1]
    sub     r9, r9, r1
    cmp     r9, #1
    movlt   r9, #1
    cmp     r9, #15
    movgt   r9, #15
    ldr     r0, [r11, #CS_CM]
    ldr     r9, [r0, r9, lsl #2]        @ colormap row
    @ dv = d16 / proj, v = ((y0 - hor) * 2 + 1) * (dv / 2) - ez
    ldr     r2, [r11, #CS_HOR]
    sub     r2, r4, r2
    mov     r2, r2, lsl #1
    add     r2, r2, #1
    mov     r1, r7, lsr #1
    mul     r3, r1, r2                @ Rs = small signed row coefficient
    ldr     r2, [r11, #CS_EZ]
    sub     r3, r3, r2                  @ v
    ldr     r0, [r11, #CS_COL]
    add     r0, r0, r4, lsl #8
    sub     r0, r0, r4, lsl #4          @ p = col + y0 * 240
    mov     r1, r5                      @ n
    mov     r2, r6                      @ texcol
    mov     r4, r7                      @ dv
    mov     r5, r9                      @ cm
    mov     r7, #0xFC0
    cmp     r2, r8
    bne     .Lba_pair_pixels
    @ Shared lanes: four or more rows below 1/8 texel reuse one shade.
    @ The reverse subtraction leaves C clear exactly when n >= 4;
    @ shorter spans retain C set and skip the step comparison.
    rsbs    r12, r1, #3
    cmplo   r4, #0x2000
    blo     .Lba_pair_mag
.Lba_single_normal:
    FACEBODY
.Lba_pixels_done:
    ldmfd   sp!, {r4-r9, lr}
    bx      lr

.Lba_split_u:
    @ Half a logical pixel from the centre is (distance/focal)/2, then
    @ the reciprocal of the hit-axis component projects it along the wall.
    @ Use the DDA's existing reciprocal and keep the sample in this tile.
    cmp     r3, #0
    ldreq   r0, [r11, #WK_DDX]
    ldrne   r0, [r11, #WK_DDY]
    mov     lr, r7, lsr #1
    umull   r0, r1, lr, r0
    cmp     r1, #8
    movhs   lr, #0x80000               @ limit grazing-angle samples
    movlo   lr, r0, lsr #16
    orrlo   lr, lr, r1, lsl #16
    subs    r0, r12, lr
    movmi   r0, #0
    add     r12, r12, lr
    cmp     r12, #0x400000
    movhs   r12, #0x3F0000             @ stay within the hit cell's texture
    add     r8, r6, r12, lsr #16
    add     r6, r6, r0, lsr #16
    b       .Lba_u_ready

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
.Lba_pair_pixels:
    @ Magnified, sufficiently long split-lane spans often use one
    @ texture row for several framebuffer rows. Reuse the exact
    @ lit pair, rather than re-fetching and shading it each row.
    rsbs    r12, r1, #3
    cmplo   r4, #0x4000
    blo     .Lba_pair_mag
.Lba_pair_normal:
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
    b       .Lba_pixels_done

@ Magnified wall: split lanes dv < 1/4 texel, shared lanes dv < 1/8.
@ r9 is the wrapped 64-byte row offset; r3/r4 hold the fractional
@ coordinate/step in 0.32. Carry means the integer row advanced.
@ Four- or two-row bursts require every advance to stay in the texel.
@ At a boundary draw and advance one row exactly.
.Lba_pair_mag:
    and     r9, r7, r3, lsr #10
    mov     r3, r3, lsl #16
    mov     r4, r4, lsl #16
.Lba_mag_load:
    ldrb    r6, [r2, r9]
    ldrb    r6, [r5, r6]
    cmp     r2, r8
    ldrneb  r12, [r8, r9]
    ldrneb  r12, [r5, r12]
    moveq   r12, r6
    orr     r6, r6, r12, lsl #8
.Lba_mag_group:
    cmp     r1, #4
    blo     .Lba_mag_two
    adds    r12, r3, r4, lsl #2
    bcs     .Lba_mag_two
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    mov     r3, r12
    subs    r1, r1, #4
    bne     .Lba_mag_group
    b       .Lba_pixels_done
.Lba_mag_two:
    cmp     r1, #2
    blo     .Lba_mag_single
    adds    r12, r3, r4, lsl #1
    bcs     .Lba_mag_single
    strh    r6, [r0], #240
    strh    r6, [r0], #240
    mov     r3, r12
    subs    r1, r1, #2
    bne     .Lba_mag_group
    b       .Lba_pixels_done
.Lba_mag_single:
    strh    r6, [r0], #240
    subs    r1, r1, #1
    beq     .Lba_pixels_done
    adds    r3, r3, r4
    bcc     .Lba_mag_group
    add     r9, r9, #64
    and     r9, r9, r7
    b       .Lba_mag_load

@ ---- sky: rows [r0, r1) (keeps r4-r11)
.Lba_sky:
ba_sky:                              @ (named for the profiler)
    mov     r3, r1
    mov     r2, r0
    ldr     r0, [r11, #CS_COL]
    ldr     r1, [r11, #CS_C]
    b       r3d_draw_sky

    .pool
    .size   r3d_column_asm, . - r3d_column_asm

@ ---------------------------------------------------------------------------
@ one sprite row: texel = src[(v >> 16) * iw], 0 = transparent
    .macro SPRPX
    mov     r7, r3, lsr #16
    mul     r7, r8, r7                  @ row * iw (Rs = row: 1-cycle multiply)
    add     r3, r3, r4
    ldrb    r7, [r2, r7]
    add     r0, r0, r6
    cmp     r7, #0
    ldrneb  r7, [r5, r7]
    orrne   r7, r7, r7, lsl #8
    strneh  r7, [r0, -r6]
    .endm
@ void r3d_sprite_loop(uint16_t *p, int n, const uint8_t *src, uint32_t v,
@                      uint32_t dv, const uint8_t *cm, int stride, int iw)
@ One sprite column: n > 0 rows from p (stride bytes apart: 240, or 480
@ for the translucent checkerboard). src = image + u; v / dv = texture
@ row in 16.16 (texel = src[(v >> 16) * iw]); index 0 is transparent,
@ everything else goes through the colormap row cm.
    .global r3d_sprite_loop
    .type   r3d_sprite_loop, %function
r3d_sprite_loop:
    stmfd   sp!, {r4-r8}
    ldr     r4, [sp, #20]               @ dv
    ldr     r5, [sp, #24]               @ cm
    ldr     r6, [sp, #28]               @ stride
    ldr     r8, [sp, #32]               @ iw
    cmp     r4, #0x10000
    blo     .Lsm_texel                  @ magnified: runs of equal texels
1:  SPRPX
    subs    r1, r1, #1
    bne     1b
.Lsm_done:
    ldmfd   sp!, {r4-r8}
    bx      lr
    @ magnified (less than a texel per row): fetch and light each texel
    @ once, then emit (or skip) its rows
.Lsm_texel:
    mov     r7, r3, lsr #16
    mul     r12, r8, r7
    ldrb    r12, [r2, r12]
    add     r7, r7, #1
    mov     r7, r7, lsl #16             @ v of the next texel row
    cmp     r12, #0
    beq     .Lsm_skip
    ldrb    r12, [r5, r12]
    orr     r12, r12, r12, lsl #8
.Lsm_put:
    strh    r12, [r0], r6
    add     r3, r3, r4
    subs    r1, r1, #1
    beq     .Lsm_done
    cmp     r3, r7
    blo     .Lsm_put
    b       .Lsm_texel
.Lsm_skip:
    add     r0, r0, r6
    add     r3, r3, r4
    subs    r1, r1, #1
    beq     .Lsm_done
    cmp     r3, r7
    blo     .Lsm_skip
    b       .Lsm_texel
    .size   r3d_sprite_loop, . - r3d_sprite_loop

@ A clipped opaque sprite span with distinct source columns. r2 = first
@ column, du = signed offset to the second. Zero texels leave the VRAM
@ lane below untouched. An opaque pair needs no read from VRAM.
    .global r3d_sprite_pair_loop
    .type   r3d_sprite_pair_loop, %function
r3d_sprite_pair_loop:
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
    .size   r3d_sprite_pair_loop, . - r3d_sprite_pair_loop

#ifdef R3D_STRIP_SKY
    .section .iwram_3d,"ax",%progbits
    .arm
    .align 2
@ Copy paired sky pixels down a screen column. Align the source once,
@ then fetch four rows together from sequential cartridge addresses.
    .global r3d_copy_sky
    .type r3d_copy_sky,%function
r3d_copy_sky:
    tst r2, #2
    ldrneh r3,[r2],#2
    strneh r3,[r0],#240
    subne r1,r1,#1
    cmp r1,#4
    blo 2f
1:  ldmia r2!,{r3,r12}
    strh r3,[r0],#240
    mov r3,r3,lsr #16
    strh r3,[r0],#240
    strh r12,[r0],#240
    mov r12,r12,lsr #16
    strh r12,[r0],#240
    sub r1,r1,#4
    cmp r1,#4
    bhs 1b
2:  cmp r1,#0
    bxeq lr
3:  ldrh r3,[r2],#2
    strh r3,[r0],#240
    subs r1,r1,#1
    bne 3b
    bx lr
    .size r3d_copy_sky,.-r3d_copy_sky
#endif
