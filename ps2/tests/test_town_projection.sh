#!/usr/bin/env bash
# Exercise the shipping PS2 town, maps and art on the host with sanitizers.
set -eu
cd "$(dirname "$0")/../.."
testdir=$(mktemp -d)
trap 'rm -rf "$testdir"' EXIT
cc -std=c99 -O2 -g -Wall -Wextra -Werror \
   -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
   -ffunction-sections -fdata-sections -Wl,--gc-sections \
   -DPS2_TOWN_TEST -Ips2/tests/mock -Ips2/src -Icore/include \
   ps2/tests/town_projection_test.c ps2/src/ref_overworld.c \
   core/src/{fixmath,fixmath_table,map,texbank,textures,palette,plat_weak_ext}.c \
   core/gen/art_data.c -lm -o "$testdir/town"
"$testdir/town"
