/*
** saturn/saturn.ld - the Saturn port's linker script (docs/SATURN.md section 6).
** Derived from Jo Engine 2026.13's Compiler/COMMON/jo.linker (MIT licence, Copyright (c) 2012-2026 Johannes Fetz).
**
** The boot image (cd/0.bin, read by the BIOS to 0x06004000) holds Jo Engine, saturn/src, the scene families' resident
** code and all zeroed buffers in the high work RAM. The other regions are not in the boot image: they are written to
** their own disc files by saturn/Makefile and read by saturn/src/regions.c (and overlay.c) before doomo_init():
**
**   .ovl_NN    0x00200000  low work RAM: the scene overlay slot (build/ovl_slot.ld) -> cd/OVL.BIN, one group at a time
**   .sat_low   after it    low work RAM: the core's resident code                  -> cd/LOW.BIN
**   .sat_data  after it    low work RAM: the core's const data                     -> cd/DATA.BIN
**   .sat_snd   0x25A20000  sound RAM: the packed art and the part icons            -> cd/SND.BIN
**
** (S3a used the 4 MB RAM cartridge for the const data and the biggest buffers; S3b's overlays and packed data made
** it unneeded.)
**
** Code here only uses absolute calls and literal pools, so the regions may call each other freely.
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
    /* the two biggest tables that are read only now and then (a texture or sprite frame unpacked on a cache miss,
    ** a part icon unpacked in the creator), in the sound RAM's upper 384 KB (S7 keeps the first 128 KB for the sound
    ** driver and the effects) -> cd/SND.BIN */
    .sat_snd 0x25A20000 :
    {
        __sat_snd_start = . ;
        */build/core/packart/packed_art.o(.rodata .rodata.*)
        */build/core/gen/part_icons_rle.o(.rodata .rodata.*)
        . = ALIGN(16);
        __sat_snd_end = . ;
    }
    /* the rest of the core's const data, after its code in the low work RAM -> cd/DATA.BIN */
    .sat_data ALIGN(__sat_low_end, 16) :
    {
        __sat_data_start = . ;
        */build/core/*(.rodata .rodata.*)
        . = ALIGN(16);
        __sat_data_end = . ;
    }
    /* buffers kept in the low work RAM after the const data (not on the disc: zeroed at start, sat_lw_bss_clear) */
    .sat_lwbss ALIGN(__sat_data_end, 16) (NOLOAD) :
    {
        __sat_lwbss_start = . ;
        *(.sat_lwbss .sat_lwbss.*)
        . = ALIGN(16);
        __sat_lwbss_end = . ;
    }
    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.eh_frame_hdr)
    }
}
ASSERT(__jo_work_end <= 0x060FBC00, "Program too big: the program and the engine work area overlap the stack at 0x060FBC00")
ASSERT(__jo_work_end <= 0x060F0000, "saturn: keep 47 KB under 0x060FBC00 for the stacks (with 28 KB the disc loader hung at LOW.BIN 8%): move big buffers to .sat_lwbss")
ASSERT(__sat_lwbss_end <= 0x00300000, "saturn: the overlay slot, core code and const data are over the low work RAM's 1 MB")
ASSERT(__sat_snd_end <= 0x25A80000, "saturn: the tables in the sound RAM are over its last 384 KB")
