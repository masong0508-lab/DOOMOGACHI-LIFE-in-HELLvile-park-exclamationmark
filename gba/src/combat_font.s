@ Draw one whole 7x11 outlined glyph from ROM. Mode 4 takes halfword
@ stores. Each generated body paints all opaque pairs directly and
@ preserves the other byte of partial pairs. The table includes both
@ possible alignments of the glyph's left edge.
    .syntax unified
    .section .text.vid_combat_glyph, "ax", %progbits
    .thumb
    .align 2
    .global vid_combat_glyph
    .type vid_combat_glyph, %function
    .thumb_func
vid_combat_glyph:
    @ r0 row pointer, r1 glyph and phase, r2 foreground, r3 outline
    push {r4-r7, lr}
    lsls r1, r1, #2
    ldr  r4, =.Lglyphs
    ldr  r1, [r4, r1]
    movs r4, #1
    orrs r1, r4                 @ Thumb entry for the local code label
    mov  ip, r1

    movs r6, r3                 @ outline in low or high byte
    lsls r7, r3, #8
    movs r4, r2
    orrs r4, r7                 @ ink, outline
    lsls r5, r2, #8
    movs r3, r5
    orrs r3, r6                 @ outline, ink
    orrs r5, r2                 @ ink, ink
    movs r2, r6
    orrs r2, r7                 @ outline, outline
    bx   ip
    .ltorg
    .size vid_combat_glyph, . - vid_combat_glyph

#include "combat_font.inc"
