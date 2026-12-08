@ Exact clipped even-width terrain strips, for already-loaded OVL_OW.
    .section .iwram_ow, "ax", %progbits
    .arm
    .align 2
    .global ow_tile_strip16
    .type ow_tile_strip16, %function
@ Halfword-aligned r0 destination (stride240) and r1 source (stride16).
@ r2 positive rows; r3 halfwords per row,1..7. Immediate DMA is complete
@ before the CPU resumes. The source and destination must not overlap.
ow_tile_strip16:
    stmfd sp!, {r4-r6}
    mov r4, r1
    mov r5, r0
    orr r6, r3, #0x80000000
    mov r3, #0x04000000
    add r3, r3, #0xd4
1:  stmia r3, {r4-r6}
    add r4, r4, #16
    add r5, r5, #240
    subs r2, r2, #1
    bne 1b
    ldmfd sp!, {r4-r6}
    bx lr
    .size ow_tile_strip16, .-ow_tile_strip16
