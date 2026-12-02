@ Starter and story weapon poses rasterized from weld_gfx.c by the native runner.
    .section .rodata.weapon_poses, "a", %progbits
    .align 2
    .global gba_weapon_poses, gba_weapon_poses_end
gba_weapon_poses:
    .incbin GBA_WEAPON_POSES_BIN
gba_weapon_poses_end:
