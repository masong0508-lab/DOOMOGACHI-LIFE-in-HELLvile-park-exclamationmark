@ r3d_loops.s - the raycaster's ray walk and span set-up, hand-scheduled ARM
@ in IWRAM (owner: gba). The pixels themselves are r3d_px.s's.
@ Section .iwram_3d: the IWRAM overlay's 3D group (G4, iwram_ovl.h),
@ loaded by plat_view3d(); never call these from outside it.

    .section .iwram_3d, "ax", %progbits
    .arm
    .align 2


@ ---------------------------------------------------------------------------
@ int r3d_column_asm(ColState *s)
@ The column pass: walks the ray through the grid (DDA) and handles each
@ boundary, until the column is finished or the ray is at the view distance.
@ Walk: step the ray until the next cell's look number (r3d.c setup_looks:
@ one byte a cell; the same number = the same region) differs from the
@ region's, the ray leaves the map, or reaches the max distance. R3DWalk
@ layout (r3d_int.h): 0 sdx, 4 sdy, 8 ddx, 12 ddy, 16 cx, 20 cy, 24 idx,
@ 28 ix, 32 iy, 36 look, 40 cls, 44 cells, 48 maxd, 52 sky; out: 64 side.
@ (maxd: where the walk stops to think. The view distance, or before that the
@ distance from which a near character hides rows: .Lw_far.)
@ Under the sky, once a column is closed up to the horizon, only something
@ taller than the line of sight over that edge can show. Look numbers are
@ sorted by height: .Lba_behind crosses the rest with one compare a cell.
@ Boundary (res 0 = the next cell differs, res 1 = the ray left the map):
@   open next cell : close the floor run and/or the ceiling run when their
@                    properties change, riser, upper face, take it over
@   solid with a top lower than the ceiling (or under the sky) : a block,
@                    draw its side and walk over its top
@   solid otherwise (or outside) : ceiling / sky, wall face, column done
@   a door, a lift, or a roof seen from under the sky : .Lba_heights
@ then push a clip checkpoint if the window changed and test for the end.
@ Returns 1 = column finished, 2 = max distance reached (the caller runs
@ the floor / ceiling to the horizon).
@ Stack frame: [sp] old ytop, [sp+4] old ybot, [sp+8] the next ceiling
@ (.Lba_heights only).
    .equ CS_IDX,    24
    .equ CS_IX,     28
    .equ CS_LOOK,   36
    .equ CS_CLS,    40
    .equ CS_CELLS,  44
    .equ CS_MAXD,   48
    .equ CS_SKY,    52
    .equ CS_FAR,    56                  @ the view distance
    .equ CS_HOLE,   60                  @ the next of the ray's R3DClip holes
    .equ CS_SIDE,   64
    .equ CS_RDX,    76
    .equ CS_RDY,    80
    .equ CS_STX,    88
    .equ CS_STY,    92
    .equ CS_FZ4,    96
    .equ CS_RECIP,  100
    .equ CS_PROJ,   104
    .equ CS_YTOP,   108
    .equ CS_YBOT,   112
    .equ CS_EZ4,    116
    .equ CS_HOR12R, 120
    .equ CS_CZ4,    124
    .equ CS_FTEX,   128
    .equ CS_CTEX,   132
    .equ CS_LIGHT,  136
    .equ CS_CP,     140
    .equ CS_CPEND,  144
    .equ CS_D16,    148
    .equ CS_FACE_STYLE, 152
    .equ CS_INVPROJ, 156
    .equ CS_CM,     160
    .equ CS_HOR,    164
    .equ CS_EZ,     168
    .equ CS_COL,    172
    .equ CS_EX,     176
    .equ CS_EY,     180
    .equ CS_ETOP,   184
    .equ CS_AMB,    188
    .equ CS_LIMIT,  192
    .equ CS_C,      196
    .equ CS_HIDE,   200                 @ the first row of the next four
    .equ CS_COVER,  208                 @ rows painted over by the core: first, end
    .equ CS_HOLE0,  216                 @ and by near characters: first, end
    @ what r3d_rays starts every ray with
    .equ CS_DIR,    224                 @ the next RayDirection: ddx ddy rdx rdy
    .equ CS_N,      228                 @ rays to cast (0: r3d_column_asm)
    .equ CS_STEP,   232                 @ from a ray's column to the next, bytes
    .equ CS_COVERS, 236                 @ DoomoView3D.cover, or 0
    .equ CS_COVSH,  240                 @ a ray's column there: c >> this
    .equ CS_HOLES,  244                 @ r3d_holes has some
    .equ CS_START,  248                 @ cz4 ftex ctex light cp cpend idx sky vh fz4
    .equ CS_CP0,    CS_START + 16
    .equ CS_CLS0,   288                 @ (256: every next cell is a boundary)
    .equ CS_AXES,   292                 @ x, y: a R3DRayAxis for a step up, one down
    .equ CS_BINS,   356                 @ the farthest wall of every eight rays
    .equ CLIP_LIST, 56                  @ bytes of a ray's checkpoints (R3D_MAXCP)
    .equ ROOF_BEFORE_LIMIT, 328         @ r3d_look_roof, from r3d_look_limit
    .equ THIN_ROWS, 3                   @ floor slivers below this many rows wait
    .equ TEX_COUNT, 256                 @ r3d_tex (R3DTexTables): pixels,
    .equ TEX_AVG,   384                 @ pixels painted, average texel,
    .equ TEX_PLANE, 448                 @ floor material
    .equ WK_DDX,    8
    .equ WK_DDY,    12
    .equ TEX_SKY,   255

@ CPSTORE: push the clip checkpoint (d8, ytop = r2, ybot = r3) as one word.
@ The window rows are inside [0, vh] and d8 < 20480 (d < maxd), so the
@ fields need no clamping. A full list keeps its last place for the newest.
@ Trashes r0, r1, r12.
    .macro CPSTORE
    add     r0, r11, #CS_CP
    ldmia   r0, {r0, r1, r12}           @ next, end, d16
    mov     r12, r12, lsr #13           @ d8
    orr     r12, r12, r2, lsl #16       @ top
    orr     r12, r12, r3, lsl #24       @ bot
    cmp     r0, r1
    subhs   r0, r0, #4
    str     r12, [r0], #4
    str     r0, [r11, #CS_CP]
    .endm

@ void r3d_rays(ColState *s): casts the rays of a view, s->c to s->n. What is
@ the same for all of them was worked out once (r3d.iwram.c, frame_constants).
    .global r3d_rays
    .type   r3d_rays, %function
r3d_rays:
    stmfd   sp!, {r4-r11, lr}
    sub     sp, sp, #12
    mov     r11, r0
.Lray:
    add     r12, r11, #CS_START
    ldmia   r12, {r0-r9}
    add     r10, r11, #CS_CZ4
    stmia   r10, {r0-r5}                @ the region, cp, cpend
    add     r4, r4, #CLIP_LIST
    add     r5, r5, #CLIP_LIST
    add     r12, r12, #16
    stmia   r12, {r4, r5}
    str     r7, [r11, #CS_SKY]
    str     r9, [r11, #CS_FZ4]
    mov     r7, #0
    add     r12, r11, #CS_YTOP
    stmia   r12, {r7, r8}               @ ytop, ybot
    ldr     r0, [r11, #CS_COVERS]
    cmp     r0, #0
    beq     1f
    ldr     r1, [r11, #CS_COVSH]
    ldr     r2, [r11, #CS_C]
    mov     r1, r2, lsr r1
    ldrb    r2, [r0, r1, lsl #1]!
    ldrb    r3, [r0, #1]
    cmp     r3, r8                      @ rows down to the last one: the ray
    cmphs   r8, r2                      @ ends above them, and so does every
    strhi   r2, [r11, #CS_YBOT]         @ character (r3d_clip_at)
    movhi   r3, r2                      @ (.Lba_close_floor)
    movhi   r2, #255
    add     r12, r11, #CS_COVER
    stmia   r12, {r2, r3}
    str     r2, [r11, #CS_HIDE]
1:  ldr     r0, [r11, #CS_HOLES]
    cmp     r0, #0
    bne     .Lray_holes
.Lray_axes:
    ldr     r12, [r11, #CS_DIR]
    ldmia   r12!, {r2-r5}               @ ddx ddy rdx rdy
    str     r12, [r11, #CS_DIR]
    add     r12, r11, #CS_RDX
    stmia   r12, {r4, r5}
    add     r12, r11, #CS_AXES
    cmp     r4, #0
    addlt   r12, r12, #16
    ldmia   r12, {r4, r7, r9, r10}      @ cells left, cell step, sign, fraction
    umull   r0, lr, r2, r10
    mov     r0, r0, lsr #16
    orr     r0, r0, lr, lsl #16         @ sdx
    add     r12, r11, #CS_AXES + 32
    cmp     r5, #0
    addlt   r12, r12, #16
    ldmia   r12, {r5, r8, r10, r12}
    umull   r1, lr, r3, r12
    mov     r1, r1, lsr #16
    orr     r1, r1, lr, lsl #16         @ sdy
    add     r12, r11, #CS_STX
    stmia   r12, {r9, r10}
    add     r12, r11, #CS_IX
    stmia   r12, {r7, r8}
    ldr     r9, [r11, #CS_LOOK]
    ldr     r10, [r11, #CS_CLS0]
    add     r6, r9, r6
    cmp     r0, r1
    bhs     .Lw_y
    b       .Lw_x
.Lray_holes:
    mov     r0, r11
    bl      r3d_ray_holes
    b       .Lray_axes
.Lray_done:                             @ r0 = result, r4 = s->n
    add     r12, r11, #CS_YTOP
    ldmia   r12, {r1, r2}
    cmp     r1, r2
    mov     r1, r0
    mov     r0, r11
    bllt    r3d_ray_end                 @ rows are still open
    ldr     r5, [r11, #CS_C]
    ldr     r0, [r11, #CS_CP]
    ldr     r1, [r11, #CS_CP0]          @ (the next ray's)
    ldr     r2, =r3d_nclips
    sub     r1, r0, r1
    adds    r1, r1, #CLIP_LIST
    ldrne   r0, [r0, #-4]               @ the last checkpoint: d8, top, bot
    moveq   r0, #1 << 24                @ (none: open)
    mov     r1, r1, lsr #2
    strb    r1, [r2, r5]
    @ r3d_bounds.h r3d_wall_bounds, a ray at a time: open rays and those
    @ whose last wall is the farthest of the eight so far
    ldr     r3, [r11, #CS_BINS]
    mov     r1, r0, lsl #8
    mov     r2, r0, lsr #24
    cmp     r2, r1, lsr #24             @ rows are open below the top
    mvnhi   r0, #0
    mov     r1, r5, lsr #3
    add     r3, r3, r1, lsl #1
    ldrh    r2, [r3]
    mov     r0, r0, lsl #16
    cmp     r2, r0, lsr #16
    movlo   r0, r0, lsr #16
    strloh  r0, [r3]
    add     r5, r5, #1
    str     r5, [r11, #CS_C]
    ldr     r0, [r11, #CS_COL]
    ldr     r1, [r11, #CS_STEP]
    add     r0, r0, r1
    str     r0, [r11, #CS_COL]
    cmp     r5, r4
    blo     .Lray
.Lray_ret:
    add     sp, sp, #12
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
    .size r3d_rays, . - r3d_rays
    .ltorg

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
    add     r8, r11, #CS_CELLS
    ldmia   r8, {r8, r9, r12}           @ cells, max distance, under the sky?
    cmp     r10, r9
    bhs     .Lw_far
    str     r7, [r11, #CS_SIDE]
    str     lr, [r11, #CS_CLS]          @ the next cell is the region from now on
    add     r8, r8, r6, lsl #3
    ldmia   r8, {r4, r5}
    mov     r9, #0

    @ ==== boundary: r11 = s, r4 / r5 = next cell, r9 = res, r12 = sky ====
.Lc_bnd:
    tst     r5, #0x30000                @ a door or a lift
    bne     .Lba_mover
    tst     r4, #0xFF
    bne     .Lba_known
    cmp     r12, #0
    beq     .Lba_known
    and     r1, r4, #0xFF0000
    cmp     r1, #(TEX_SKY << 16)
    beq     .Lba_open_sky
    b       .Lba_roofed
.Lba_known:
    @ ---- scale at this boundary (r10 = d < maxd = 40 cells, so the
    @ table index d16 >> 13 is below 20480)
    mov     r6, r10, lsl #6
    str     r6, [r11, #CS_D16]
    mov     r6, r6, lsr #13
    add     r0, r11, #CS_FZ4
    ldmia   r0, {r0, r1, r2, r3, r7, r8}   @ fz4 recip proj ytop ybot ez4
    ldr     r1, [r1, r6, lsl #2]
    mul     r10, r1, r2
    mov     r10, r10, lsr #15           @ r10 = k8, r8 = ez4
    @ A solid interior wall always closes the window. Its final
    @ checkpoint never compares against the old window on the stack.
    tst     r4, #0xFF
    beq     .Lba_open_in
    cmp     r12, #0
    beq     .Lba_wall
    stmia   sp, {r3, r7}
    b       .Lba_solid
.Lba_open_in:
    stmia   sp, {r3, r7}

    @ ======== open next cell ========
    mov     r7, r0                      @ r7 = region fz4
    mov     r6, r4, asr #24
    mov     r6, r6, lsl #7              @ r6 = nfz4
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
    cmp     r6, r7
    blgt    .Lba_riser                  @ the next floor is higher
    and     r0, r4, #0xFF0000
    cmp     r0, #(TEX_SKY << 16)        @ the ceiling opens to the sky: no face
    beq     .Lba_set_open
    mov     r0, r5, lsl #24
    mov     r0, r0, asr #17
    ldr     r1, [r11, #CS_CZ4]
    cmp     r0, r1
    bllt    .Lba_upper                  @ the next ceiling is lower
.Lba_set_open:
    mov     r0, r5, lsl #24
    mov     r0, r0, asr #17             @ ceil height
.Lba_set_sector:
    @ the next cell is the region now
    str     r6, [r11, #CS_FZ4]
    mov     r1, r4, lsr #8
    and     r1, r1, #0xFF               @ floor texture
    mov     r2, r4, lsr #16
    and     r2, r2, #0xFF               @ ceiling texture
    cmp     r2, #TEX_SKY
    moveq   r7, #1
    movne   r7, #0                     @ sky
    mov     r3, r9                      @ resolved incoming light
    @ Four consecutive words: cz4, ftex, ctex, light.
    @ r7 is dead at the checkpoint; the next walk reloads r0-r11.
    add     r12, r11, #CS_CZ4
    stmia   r12, {r0-r3}
    str     r7, [r11, #CS_SKY]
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
    mov     r6, r10, lsl #6
    str     r6, [r11, #CS_D16]
    mov     r6, r6, lsr #13
    add     r0, r11, #CS_FZ4
    ldmia   r0, {r0, r1, r2, r3, r7, r8, lr} @ outgoing floor, recip, proj,
    ldr     r1, [r1, r6, lsl #2]         @ ytop (kept in r3 up to the flat),
    mul     r10, r1, r2                  @ ybot, ez4, hor12r
    mov     r10, r10, lsr #15
    mov     r6, r4, asr #24
    mov     r6, r6, lsl #7               @ incoming floor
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
    bne     1f
    mov     r1, r5, lsr #8
    ands    r1, r1, #255
    ldreq   r1, [r11, #CS_AMB]
    ldr     r2, [r11, #CS_LIGHT]
    cmp     r1, r2
    beq     .Lba_sky_sector
1:  sub     r1, r7, r9                  @ the same plane goes on: a sliver
    cmp     r1, #THIN_ROWS              @ of it takes the next cell's texture
    bge     .Lba_sky_drop
    ldr     r1, [r11, #CS_COVER + 4]    @ (not where it goes on behind a panel)
    cmp     r1, r7
    bne     .Lba_sky_sector
.Lba_sky_drop:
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
    sub     r1, r8, r6
    mla     r6, r10, r1, lr
    cmp     r7, r6, asr #12
    ble     .Lba_sky_sector
    cmp     r2, #0
    ble     .Lba_sky_side
    cmp     r7, r9
    ble     .Lba_sky_side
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
    str     r0, [r11, #CS_FZ4]
    mov     r0, r5, lsr #8
    ands    r0, r0, #255
    ldreq   r0, [r11, #CS_AMB]
    str     r0, [r11, #CS_LIGHT]
    mov     r0, r4, lsr #8
    and     r0, r0, #255
    str     r0, [r11, #CS_FTEX]         @ (no ceiling to remember: a step
    mov     r3, r7                      @ indoors goes through C)
    ldr     r2, [r11, #CS_YTOP]
    cmp     r2, r3
    bge     .Lba_done
    ldr     r12, [r11, #CS_HOR]
    subs    r12, r12, r3                @ (.Lba_sky_end_test)
    bmi     .Lc_walk_s
    b       .Lba_behind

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
.Lba_behind:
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
.Lc_exit:
    ldr     r4, [r11, #CS_N]
    cmp     r4, #0
    bne     .Lray_done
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
    mvn     lr, #0                      @ the map's edge
    sub     r6, r6, r9
    stmia   r11, {r0-r6}
.Lw_edge:
    ldr     r8, [r11, #CS_MAXD]
    cmp     r10, r8
    bhs     .Lw_far
    str     r7, [r11, #CS_SIDE]
    ldr     r12, [r11, #CS_SKY]
    mov     r4, #1                      @ solid, texture 1
    mov     r5, #0
    mov     r9, #1
    b       .Lc_bnd
.Lw_far:
    @ What stands nearer than this boundary will be painted over everything
    @ that is still to come. r3d_hide_behind() listed the rows that a near
    @ character covers without a gap, one R3DClip a distance (each has the
    @ rows of those before it too): the last one that the ray has passed
    @ counts from here on.
    add     r8, r11, #CS_FAR
    ldmia   r8, {r8, r9}
    cmp     r10, r8
    movhs   r0, #2
    bhs     .Lc_exit
    ldr     r0, [r9], #4                @ distance (eighths), first row, end
1:  mov     r2, r0
    ldr     r0, [r9], #4
    mov     r1, r0, lsl #16
    cmp     r10, r1, lsr #9
    bhs     1b
    sub     r9, r9, #4
    str     r9, [r11, #CS_HOLE]
    cmp     r8, r1, lsr #9
    movhi   r8, r1, lsr #9
    str     r8, [r11, #CS_MAXD]
    mov     r1, r2, lsr #24
    and     r0, r2, #0xFF0000
    mov     r0, r0, lsr #16
    add     r2, r11, #CS_HOLE0
    stmia   r2, {r0, r1}
    ldr     r2, [r11, #CS_COVER]
    cmp     r2, r0
    movhi   r2, r0
    str     r2, [r11, #CS_HIDE]
    cmp     lr, #0
    bpl     .Lw_hit
    b       .Lw_edge

    @ ======== a door, a lift, or a roof seen from under the sky ========
.Lba_mover:
    mov     r0, #256                    @ heights of its own: every cell that
    str     r0, [r11, #CS_CLS]          @ comes after it is a boundary
    tst     r4, #0xFF
    bne     .Lba_known                  @ (solid: a block like any other)
    ldr     r6, =r3d_mover
    ldmia   r6, {r0, r1, r2}            @ whose heights, floor, ceiling
    ldr     r3, [r11, #CS_IDX]
    cmp     r0, r3
    beq     1f
    mov     r0, r11
    mov     r1, r5
    ldr     r12, =r3d_mover_look_up
    mov     lr, pc
    bx      r12
    ldmia   r6, {r0, r1, r2}
1:  mov     r6, r1
    mov     r9, r2
    b       .Lba_heights
.Lba_roofed:
    mov     r6, r4, asr #24
    mov     r6, r6, lsl #7
    mov     r9, r5, lsl #24
    mov     r9, r9, asr #17
.Lba_heights:                           @ r6 = the next floor, r9 = the next ceiling
ba_heights:                             @ (named for the profiler)
    str     r9, [sp, #8]
    orr     r4, r4, #1                  @ .Lba_close_floor: no sliver waits for it
    mov     r9, r10, lsl #6
    str     r9, [r11, #CS_D16]
    mov     r9, r9, lsr #13
    add     r0, r11, #CS_FZ4
    ldmia   r0, {r0, r1, r2, r3, r7, r8}   @ fz4 recip proj ytop ybot ez4
    stmia   sp, {r3, r7}
    mov     r7, r0                      @ r7 = region fz4
    ldr     r1, [r1, r9, lsl #2]
    mul     r10, r1, r2
    mov     r10, r10, lsr #15           @ r10 = k8, r8 = ez4
    mov     r9, r5, lsr #8
    ands    r9, r9, #255
    ldreq   r9, [r11, #CS_AMB]          @ r9 = the next light
    @ the floor run goes on at the same height, in the same material and light
    ldr     r0, [r11, #CS_LIGHT]
    cmp     r0, r9
    cmpeq   r6, r7
    ldreq   r1, [r11, #CS_FTEX]
    eoreq   r1, r4, r1, lsl #8
    tsteq   r1, #0xFF00
    blne    .Lba_close_floor
    @ so does the ceiling run of a region under a roof
    ldr     r0, [r11, #CS_SKY]
    cmp     r0, #0
    bne     1f
    ldr     r0, [r11, #CS_LIGHT]
    ldr     r2, [sp, #8]
    ldr     r3, [r11, #CS_CZ4]
    cmp     r0, r9
    cmpeq   r2, r3
    ldreq   r1, [r11, #CS_CTEX]
    eoreq   r1, r4, r1, lsl #16
    tsteq   r1, #0xFF0000
    blne    .Lba_close_ceil
1:  cmp     r6, r7
    blgt    .Lba_riser
    and     r0, r4, #0xFF0000
    cmp     r0, #(TEX_SKY << 16)
    beq     5f
    ldr     r0, [r11, #CS_SKY]
    cmp     r0, #0
    beq     4f
    @ From under the sky: sky above its roof, a lintel (or the door) below.
    @ The roof is as tall as its solid neighbours' tops, else as a default
    @ wall under the sky (floor + 256).
    ldr     r0, [r11, #CS_IDX]
    ldr     r1, [r11, #CS_LOOK]
    ldrb    r1, [r1, r0]
    cmp     r1, #255
    beq     2f
    ldr     r2, [r11, #CS_LIMIT]
    sub     r2, r2, #ROOF_BEFORE_LIMIT
    ldrsb   r0, [r2, r1]
    b       3f
2:  ldr     r12, =r3d_cell_roof
    mov     lr, pc
    bx      r12
3:  cmp     r0, #127
    movne   r0, r0, lsl #7
    addeq   r0, r7, #(256 << 4)
    ldr     r2, [sp, #8]
    cmp     r0, r2
    movlt   r0, r2
    mov     r7, r0                      @ (the region's floor is done with)
    ldr     r12, [r11, #CS_HOR12R]
    sub     r0, r8, r0
    mla     r1, r10, r0, r12
    add     r12, r11, #CS_YTOP
    ldmia   r12, {r0, r2}
    cmp     r2, r1, asr #12
    movgt   r2, r1, asr #12
    cmp     r0, r2
    strlt   r2, [r11, #CS_YTOP]
    movlt   r1, r2
    bllt    .Lba_sky
    ldr     r0, [sp, #8]
    cmp     r0, r7
    bllt    .Lba_upper
    b       5f
4:  ldr     r0, [sp, #8]                @ under a roof: a lower ceiling
    ldr     r1, [r11, #CS_CZ4]
    cmp     r0, r1
    bllt    .Lba_upper
5:  ldr     r0, [sp, #8]
    b       .Lba_set_sector

@ ---- riser: up to the next floor r6, from the region's r7 (keeps r4-r11)
.Lba_riser:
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
    bxge    lr
    str     r2, [r11, #CS_YBOT]
    mov     r0, r2
    cmp     r3, r1, asr #12
    movgt   r3, r1, asr #12             @ clipped bottom
    cmp     r0, r3
    bxge    lr
    mov     r1, r3
    mov     r2, r4, lsr #8              @ next floor texture
    b       .Lba_step_face

@ ---- upper face: down to the height r0, a lower ceiling's, a lintel's or a
@ door's (keeps r4-r11)
.Lba_upper:
    ldr     r12, [r11, #CS_HOR12R]
    sub     r0, r8, r0
    mla     r1, r10, r0, r12
    mov     r1, r1, asr #12
    add     r12, r11, #CS_YTOP
    ldmia   r12, {r0, r3}
    cmp     r1, r3
    movgt   r1, r3
    cmp     r0, r1
    bxge    lr
    str     r1, [r11, #CS_YTOP]
    mov     r2, r4, lsr #16             @ next ceiling texture
.Lba_step_face:
    and     r2, r2, #0xFF
    ldr     r3, [r11, #CS_LIGHT]
    sub     r3, r3, #1                  @ step faces: one level darker
    b       .Lba_face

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
    subs    r2, r12, r3
    bxle    lr
    cmp     r2, #THIN_ROWS
    bge     1f
    tst     r4, #0xFF                   @ a sliver of a plane that goes on
    moveq   r2, r4, asr #24             @ in the next cell: drawn with it
    cmpeq   r0, r2, lsl #7
    bne     1f
    ldr     r2, [r11, #CS_COVER + 4]    @ (not where it goes on behind a panel)
    cmp     r2, r12
    bxne    lr
1:  ldr     r1, [r11, #CS_YTOP]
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
    subs    r1, r12, r3
    bxle    lr
    cmp     r1, #THIN_ROWS
    bge     1f
    tst     r4, #0xFF                   @ as for the floor, if the next cell
    moveq   r1, r4, lsr #16             @ is under a roof too
    andeq   r1, r1, #0xFF
    eoreqs  r1, r1, #TEX_SKY
    beq     1f
    tst     r4, #0xFF
    moveq   r1, r5, lsl #24
    cmpeq   r0, r1, asr #17
    bxeq    lr
1:  ldr     r1, [r11, #CS_YBOT]
    cmp     r12, r1
    movgt   r12, r1                     @ bt = min(yc, ybot)
    str     r12, [r11, #CS_YTOP]
    ldr     r1, [r11, #CS_CTEX]
    ldr     r2, [r11, #CS_LIGHT]
    @ rows [old ytop, bt) fall through to the shared span setup

@ ---- flat: r0 = z4, r1 = tex, r2 = light, r3 = y0, r12 = y1 (keeps r4-r11).
@ Enters the pixel kernel's floors and ceilings (r3d_px.s), whose exit pops
@ what is pushed here and returns to the caller.
.Lba_flat:
ba_flat:                              @ (named for the profiler)
    cmp     r3, r12
    bxge    lr
    stmfd   sp!, {r4-r11, lr}
.Lfl_rows:
    ldr     r4, [r11, #CS_HIDE]
    cmp     r12, r4
    bhi     .Lfl_hide
.Lfl_go:
    sub     r5, r8, r0                  @ ez4 - z4 (never 0 here)
    and     r1, r1, #63                 @ texture id
    ldr     r7, =r3d_tex
    add     r6, r7, #TEX_AVG
    add     r1, r1, #TEX_PLANE - TEX_AVG
    ldrb    r1, [r6, r1]                @ the floor's material
    ldr     r8, [r7, r1, lsl #2]        @ pixels (per-frame cache)
    ldrb    r10, [r6, r1]               @ average texel
    cmp     r8, #0
    cmpne   r10, #0
    bleq    .Lfl_texslow
    sub     r12, r12, r3                @ n
    add     r7, r7, r1, lsl #1          @ pixels per texture (VRAM cache)
    add     r7, r7, #TEX_COUNT
    ldrh    r6, [r7]
    add     r6, r6, r12
    strh    r6, [r7]
    ldr     r1, [r11, #CS_COL]
    ldr     r4, [r11, #CS_HOR]
    add     r1, r1, r3, lsl #8
    sub     r1, r1, r3, lsl #4          @ p = col + y0 * 240
    b       r3d_px_flat

@ The run reaches rows that the core paints over: only what shows of it.
.Lfl_hide:
    ldr     r5, [r11, #CS_HOLE0]
    cmp     r5, #255
    bne     .Lfl_holes
    ldr     r5, [r11, #CS_COVER + 4]
    cmp     r3, r5
    bge     .Lfl_go                     @ all below them
    cmp     r12, r5
    ble     1f
    stmfd   sp!, {r0-r3, r12}           @ the rows below them first
    mov     r3, r5
    adr     lr, 2f
    stmfd   sp!, {r4-r11, lr}
    b       .Lfl_go
2:  ldmfd   sp!, {r0-r3, r12}
1:  mov     r12, r4
    cmp     r3, r12
    blt     .Lfl_go
    ldmfd   sp!, {r4-r11, lr}
    bx      lr
@ The same with the rows of a near character: two gaps, in any order.
.Lfl_holes:
    add     r4, r11, #CS_COVER
    ldmia   r4, {r4-r7}
    cmp     r12, r6
    cmphi   r7, r3
    movhi   r4, r6
    movhi   r5, r7
    bhi     1f
    cmp     r12, r4
    cmphi   r5, r3
    bls     .Lfl_go                     @ all of it
1:  cmp     r12, r5
    bls     2f
    stmfd   sp!, {r0-r4, r12}
    mov     r3, r5                      @ the rows below them
    bl      .Lba_flat
    ldmfd   sp!, {r0-r4, r12}
2:  mov     r12, r4
    cmp     r3, r12
    blo     .Lfl_rows
    ldmfd   sp!, {r4-r11, lr}
    bx      lr

@ r1 = texture id, r8 = r3d_texc[id], r10 = r3d_avgc[id] (one of them 0):
@ resolve both through the THUMB helpers (keeps r0-r7, r9, r11, r12)
.Lfl_texslow:
    stmfd   sp!, {r0-r3, r12, lr}
    cmp     r8, #0
    bne     1f
    mov     r0, r1
    ldr     r12, =r3d_texture
    mov     lr, pc
    bx      r12
    mov     r8, r0
    ldr     r1, [sp, #4]
1:  cmp     r10, #0
    bne     2f
    mov     r0, r1
    ldr     r12, =r3d_texavg
    mov     lr, pc
    bx      r12
    mov     r10, r0
2:  ldmfd   sp!, {r0-r3, r12, lr}
    bx      lr

@ void r3d_boundary_flat(int z4, int tex, int light, int y0, int y1,
@                        ColState *s): the same for a ray's far end
    .global r3d_boundary_flat
    .type r3d_boundary_flat, %function
r3d_boundary_flat:
    stmfd   sp!, {r8, r11, lr}
    ldr     r12, [sp, #12]
    ldr     r11, [sp, #16]
    ldr     r8, [r11, #CS_EZ4]
    bl      .Lba_flat
    ldmfd   sp!, {r8, r11, lr}
    bx      lr
    .size r3d_boundary_flat, . - r3d_boundary_flat

@ ---- face: r0 = y0, r1 = y1 (y0 < y1), r2 = tex id, r3 = light (keeps r4-r11)
.Lba_face:
ba_face:                              @ (named for the profiler)
    stmfd   sp!, {r4-r9, lr}
.Lfa_rows:
    ldr     r4, [r11, #CS_HIDE]
    cmp     r1, r4
    bhi     .Lfa_hide
.Lfa_go:
    mov     r4, r0                      @ y0
    sub     r5, r1, r0                  @ n
    mov     r9, r3                      @ light
    and     r0, r2, #63
    ldr     r6, =r3d_tex
    add     r8, r6, r0, lsl #1          @ pixels per texture (VRAM cache)
    add     r8, r8, #TEX_COUNT
    ldrh    r7, [r8]
    ldr     r6, [r6, r0, lsl #2]
    add     r7, r7, r5
    strh    r7, [r8]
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
    add     r12, r11, #CS_CM
    ldmia   r12, {r0, r2, r3, r12}      @ rows, hor, ez, col
    ldr     r9, [r0, r9, lsl #2]        @ colormap row
    @ dv = d16 / proj, v = ((y0 - hor) * 2 + 1) * (dv / 2) - ez
    sub     r2, r4, r2
    mov     r2, r2, lsl #1
    add     r2, r2, #1
    mov     r1, r7, lsr #1
    mul     r0, r1, r2                  @ Rs = small signed row coefficient
    sub     r3, r0, r3                  @ v
    add     r0, r12, r4, lsl #8
    sub     r0, r0, r4, lsl #4          @ p = col + y0 * 240
    mov     r1, r5                      @ n
    mov     r2, r6                      @ texcol
    mov     r4, r7                      @ dv
    mov     r5, r9                      @ cm
    mov     r7, #0xFC0
    b       r3d_px_face                 @ returns to this face's caller

@ as .Lfl_hide
.Lfa_hide:
    ldr     r5, [r11, #CS_HOLE0]
    cmp     r5, #255
    bne     .Lfa_holes
    ldr     r5, [r11, #CS_COVER + 4]
    cmp     r0, r5
    bge     .Lfa_go
    cmp     r1, r5
    ble     1f
    stmfd   sp!, {r0-r3}
    mov     r0, r5
    adr     lr, 2f
    stmfd   sp!, {r4-r9, lr}
    b       .Lfa_go
2:  ldmfd   sp!, {r0-r3}
1:  mov     r1, r4
    cmp     r0, r1
    blt     .Lfa_go
    ldmfd   sp!, {r4-r9, lr}
    bx      lr
.Lfa_holes:
    add     r4, r11, #CS_COVER
    ldmia   r4, {r4-r7}
    cmp     r1, r6
    cmphi   r7, r0
    movhi   r4, r6
    movhi   r5, r7
    bhi     1f
    cmp     r1, r4
    cmphi   r5, r0
    bls     .Lfa_go
1:  cmp     r1, r5
    bls     2f
    stmfd   sp!, {r0-r4, r12}
    mov     r0, r5
    bl      .Lba_face
    ldmfd   sp!, {r0-r4, r12}
2:  mov     r1, r4
    cmp     r0, r1
    blo     .Lfa_rows
    ldmfd   sp!, {r4-r9, lr}
    bx      lr

.Lba_split_u:
    @ Half a logical pixel from the centre is (distance/focal)/2, then
    @ the reciprocal of the hit-axis component projects it along the wall.
    @ Use the DDA's existing reciprocal and keep the sample in this tile.
    @ (A sharp ray is four pixels wide: its samples sit one pixel out.)
    tst     r0, #2
    moveq   lr, r7, lsr #1
    movne   lr, r7
    cmp     r3, #0
    ldreq   r0, [r11, #WK_DDX]
    ldrne   r0, [r11, #WK_DDY]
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
