#!/bin/sh
# run_yabause.sh CUE OUT.png [SECONDS] - boot a Saturn disc in Yabause with its emulated BIOS (-nb: no Sega BIOS file
# is read or needed), headless under Xvfb, and save one screenshot of the emulator's display as a PNG.
# Needs: apt install yabause-qt xvfb x11-apps imagemagick (Ubuntu 24.04: yabause 0.9.15).
# Emulator timing is not console timing: use this for pictures, not frame rates.
set -eu
cue=$1; out=$2; secs=${3:-15}
work=$(mktemp -d)
trap 'kill $yp 2>/dev/null; kill $xp 2>/dev/null; rm -rf "$work"' EXIT
disp=:$((70 + $$ % 20))
Xvfb "$disp" -screen 0 1024x768x24 >"$work/xvfb.log" 2>&1 & xp=$!
sleep 2
HOME=$work DISPLAY=$disp yabause -a -nb -i "$cue" >"$work/yabause.log" 2>&1 & yp=$!
sleep "$secs"
DISPLAY=$disp xwd -root -silent >"$work/shot.xwd"
# the emulator's 320x240 display sits at (0,64) in the window, 640 x 403 (2x wide, 1.68x high)
convert "xwd:$work/shot.xwd" -crop 640x403+0+64 +repage "$out"
echo "run_yabause: $out"
