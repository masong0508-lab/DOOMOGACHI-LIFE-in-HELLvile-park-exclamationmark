#!/usr/bin/env bash
# The PS2 GS town on the host (packets through the host software GS),
# with the production maps' cell rules, palette, textures and sprites.
set -eu
cd "$(dirname "$0")/../.."
testdir=$(mktemp -d)
trap 'rm -rf "$testdir"' EXIT
cc -std=c99 -O2 -g -Wall -Wextra -Werror \
   -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
   -ffunction-sections -fdata-sections -Wl,--gc-sections \
   -Ips2/tests/mock -Ips2/tests -Ips2/src -Icore/include \
   ps2/tests/town_gs_test.c ps2/src/town3d/t3_town.c ps2/src/town3d/t3_tex.c \
   ps2/tests/h3_soft_gs.c ps2/tests/t3_soft_upload.c \
   core/src/{fixmath,fixmath_table,map,texbank,textures,palette,plat_weak_ext,sprites}.c \
   core/gen/art_data.c -lm -o "$testdir/town_gs"
"$testdir/town_gs"
