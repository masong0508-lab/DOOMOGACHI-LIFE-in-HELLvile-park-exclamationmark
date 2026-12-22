#!/bin/sh
# objcopy_boot.sh ARGS... - Jo Engine's makefile writes game.raw and cd/0.bin (the boot image) with objcopy -O binary;
# the regions the game reads from the disc itself (.sat_low, .sat_data, .sat_snd, the overlay groups .ovl_NN) must stay out of them, or the
# binary would span from 0x00200000 to 0x06xxxxxx. saturn/Makefile exports SAT_OBJCOPY (Jo's sh-elf-objcopy).
exec "$SAT_OBJCOPY" --wildcard -R .sat_low -R .sat_data -R .sat_snd -R .sat_lwbss -R '.ovl_*' "$@"
