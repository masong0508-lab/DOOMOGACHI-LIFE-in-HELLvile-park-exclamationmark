@ Exact citizen body pixels baked by the native core renderer.
@ Each cartridge variant supplies its own completed binary.
#ifndef GBA_BODY_POSES_BIN
#error GBA_BODY_POSES_BIN must name this cartridge variant's generated blob
#endif
    .section .rodata.body_poses, "a", %progbits
    .align 2
    .global gba_body_poses
    .global gba_body_poses_end
    .type gba_body_poses, %object
gba_body_poses:
    .incbin GBA_BODY_POSES_BIN
gba_body_poses_end:
    .size gba_body_poses, gba_body_poses_end - gba_body_poses
