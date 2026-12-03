#!/bin/sh
# Rebuild the October pilot against the game revision it was drawn with.
set -eu

repo=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
out=${1:-"$repo/show/build/ep101-original-ps1"}
mkdir -p "$out"
out=$(CDPATH= cd -- "$out" && pwd)
src=$(mktemp -d "$out/.show-build.XXXXXX")
trap 'rm -rf "$src"' EXIT
revision=b15283495f964fb189680be5c0156f243b891032
: "${PSN00BSDK_LIBS:=/opt/psn00bsdk/lib/libpsn00b}"
export PSN00BSDK_LIBS

# The October compiler also uses the roster authoring tools and end-card art.
git -C "$repo" archive --output="$src/source.tar" "$revision" \
    core/src core/gen core/include core/tools core/art core/native core/data \
    ps1 show tools docs/media/dippinn_productions.png
tar -xf "$src/source.tar" -C "$src"
rm "$src/source.tar"
cp "$repo/show/engine/show_host_wrap.c" "$src/show/engine/show_host_wrap.c"

episode="$src/show/build/ep101/EP101.SHW"
"$src/show/tools/show" compile ep101
cd "$src/show/engine"
cmake --preset ps1-show "-DSHOW_ISO_FILES=EP101.SHW=$episode"
cmake --build --preset ps1-show
build="$src/show/build/ps1-show"
cp "$build/show.bin" "$build/show.cue" "$out"
printf 'Episode 101 disc: %s/show.cue\n' "$out"
