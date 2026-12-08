@ Exact canonical standing-body colour variants; original cartridges only.
#ifndef GBA_BODY_POSE_SHADES_BIN
#error GBA_BODY_POSE_SHADES_BIN must name this cartridge variant's generated blob
#endif
    .section .rodata.body_pose_shades, "a", %progbits
    .align 2
    .global gba_body_pose_shades
    .global gba_body_pose_shades_end
    .type gba_body_pose_shades, %object
gba_body_pose_shades:
    .incbin GBA_BODY_POSE_SHADES_BIN
gba_body_pose_shades_end:
    .size gba_body_pose_shades, gba_body_pose_shades_end - gba_body_pose_shades
