/*
** saturn/saturn.ld - the Saturn port's linker script (docs/SATURN.md section 6).
** Derived from Jo Engine 2026.13's Compiler/COMMON/jo.linker (MIT licence, Copyright (c) 2012-2026 Johannes Fetz).
**
** The boot image (cd/0.bin, read by the BIOS to 0x06004000) holds Jo Engine, saturn/src and everything the core
** needs in the fast high work RAM. Two more regions are not in the boot image: they are written to their own disc
** files by saturn/Makefile (objcopy -j) and read by saturn/src/regions.c before doomo_init():
**
**   .sat_low       0x00200000  low work RAM (1 MB): the rest of the core's code   -> cd/LOW.BIN
**   .sat_cart_bss  0x02400000  4 MB RAM cartridge: the biggest zeroed buffers (zeroed by regions.c, not on the disc)
**   .sat_cart      after it    4 MB RAM cartridge: the core's const data            -> cd/CART.BIN
**
** No code goes in the cartridge: Yabause only fetches instructions from the first megabyte of the cartridge port, and
** the RAM cartridge is at 0x02400000, so all code is in work RAM (the scene families in the high work RAM, the rest
** in the low work RAM). The cartridge is the development layout of S3a: it lets the whole game run while S3b packs
** the data the PS1's way and moves it to the disc, after which the cartridge is not needed (docs/SATURN.md
** section 13). Code here only uses absolute calls and literal pools, so the regions may call each other freely.
*/
/* packed art (saturn/src/artcache.c): the core's three pixel arrays are virtual addresses, never read (nothing is
** mapped there); the core only computes frame pointers from them. (sh-elf adds a '_' to C names.) */
_doomo_art_tex_pix = 0x0C000000;
_doomo_art_sky_pix = 0x0C800000;
_doomo_art_spr_pix_v = 0x0D000000;

SECTIONS {
    /* S3b: the scene overlay slot at the start of the low work RAM (generated: saturn/tools/ovl_plan_sh.py). First,
    ** so its input sections are matched before the patterns below. */
    INCLUDE build/ovl_slot.ld
    JO_START 0x06004000 : {
        ___Start = .;
        KEEP(*(JO_START))
    }
    .text ALIGN(0x20) :
    {
        *(EXCLUDE_FILE(*/build/core/*) .text)
        *(EXCLUDE_FILE(*/build/core/*) .text.*)
        *(.strings)
        /* most scene families' code (about 450 KB): the rest of the core's code is in .sat_low */
        */build/core/src/studio*(.text .text.*)
        */build/core/src/weld*(.text .text.*)
        */build/core/src/concert*(.text .text.*)
        */build/core/src/cook*(.text .text.*)
        */build/core/src/exorcism*(.text .text.*)
        */build/core/src/fish*(.text .text.*)
        */build/core/src/dream*(.text .text.*)
        */build/core/src/cutscene*(.text .text.*)
        */build/core/src/levels*(.text .text.*)
        */build/core/src/grumbleguts*(.text .text.*)
        */build/core/src/family*(.text .text.*)
        */build/core/src/arena*(.text .text.*)
        */build/core/src/workshop*(.text .text.*)
        __etext = .;
    }
    .rodata ALIGN(0x20) :
    {
        *(EXCLUDE_FILE(*/build/core/*) .rodata)
        *(EXCLUDE_FILE(*/build/core/*) .rodata.*)
        __sat_hw_rodata_end = . ;
    }
    .tors ALIGN(0x10) :
    {
        ___jo_init_array_start = . ;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array))
        ___jo_init_array_end = . ;
        ___ctors = . ;
        KEEP(*(SORT(.ctors.*)))
        KEEP(*(.ctors))
        ___ctors_end = . ;
        ___dtors = . ;
        *(.dtors)
        ___dtors_end = . ;
    }
    .data ALIGN(0x10) :
    {
        *(.data)
        *(.data.*)
        __edata = . ;
    }
    ___jo_low_work_ram_load = ALIGN(__edata, 4);
    ___jo_low_work_ram_start = ___jo_low_work_ram_load;
    ___jo_low_work_ram_end = ___jo_low_work_ram_load;
    /* the biggest zeroed buffers (about 400 KB) in the cartridge, so the code fits in the high work RAM */
    .sat_cart_bss 0x02400000 (NOLOAD) :
    {
        __sat_cart_bss_start = . ;
        *(.bss.clips)
        */build/core/src/town.o(.bss.doomo_town)
        */build/core/src/map.o(.bss.doomo_map)
        */build/core/src/portrait.o(.bss.pool)
        */build/core/src/scene_scratch.o(.bss.block.0)
        */build/core/src/ui_raster.o(.bss.si_pool)
        *(.bss.artcache)
        . = ALIGN(16);
        __sat_cart_bss_end = . ;
    }
    .bss ALIGN(__edata, 0x10) (NOLOAD) :
    {
        __bstart = . ;
        *(.bss)
        *(.bss.*)
        * ( COMMON )
        . = ALIGN(4);
        __bend = . ;
        _end = .;
    }
    JO_WORK ALIGN(0x400) (NOLOAD) :
    {
        __jo_work_start = . ;
        *(JO_WORK_ALIGNED)
        *(SORT_BY_ALIGNMENT(JO_WORK))
        . = ALIGN(4);
        __jo_work_end = . ;
    }

    /* ---- regions read from the disc at boot (saturn/src/regions.c) ---- */
    .sat_low ALIGN(__ovl_slot_end, 16) :
    {
        __sat_low_start = . ;
        */build/core/*(.text .text.*)
        . = ALIGN(16);
        __sat_low_end = . ;
    }
    .sat_cart ALIGN(__sat_cart_bss_end, 16) :
    {
        __sat_cart_start = . ;
        */build/core/*(.rodata .rodata.*)
        . = ALIGN(16);
        __sat_cart_end = . ;
    }
    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.eh_frame_hdr)
    }
}
ASSERT(__jo_work_end <= 0x060FBC00, "Program too big: the program and the engine work area overlap the stack at 0x060FBC00")
ASSERT(__sat_low_end <= 0x00300000, "saturn: the core code for the low work RAM is over 1 MB (move a scene family to .text)")
ASSERT(__sat_cart_end <= 0x02800000, "saturn: the cartridge region is over 4 MB")
