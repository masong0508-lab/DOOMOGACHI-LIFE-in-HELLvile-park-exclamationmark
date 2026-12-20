#!/usr/bin/env bash
# The real GS packet stream on a software GS, then the complete presenter
# with DMA recording and the ordinary indexed renderer available as fallback.
set -eu
cd "$(dirname "$0")/../.."
testdir=$(mktemp -d)
trap 'rm -rf "$testdir"' EXIT
flags=(-std=c99 -O1 -g -Wall -Wextra -Werror
       -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
       -ffunction-sections -fdata-sections -Wl,--gc-sections
       -DPS2_TOWN_GS=1 -DDOOMO_PLATFORM_PS2=1 -Ips2/tests/mock -Ips2/tests -Ips2/src -Icore/include)
for src in ps2/src/town3d/{t3_town,t3_tex}.c \
           core/src/{fixmath,fixmath_table,map,texbank,textures,palette,plat_weak_ext,sprites}.c \
           core/gen/art_data.c; do
    cc "${flags[@]}" -c "$src" -o "$testdir/$(basename "$src" .c).o"
done
cc "${flags[@]}" "$testdir"/*.o ps2/tests/town_gs_test.c ps2/tests/h3_soft_gs.c \
    ps2/tests/t3_soft_upload.c -lm -o "$testdir/town_gs"
"$testdir/town_gs"
cc "${flags[@]}" -Dplat_overworld=plat_overworld_soft -c ps2/src/ref_overworld.c -o "$testdir/ref.o"
cc "${flags[@]}" "$testdir"/*.o ps2/tests/town_present_test.c ps2/src/town_gs.c \
    ps2/src/town3d/t3_ps2.c ps2/src/game2d.c -lm -o "$testdir/town_present"
"$testdir/town_present"
