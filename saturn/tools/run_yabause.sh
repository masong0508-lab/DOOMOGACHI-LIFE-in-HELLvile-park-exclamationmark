#!/bin/sh
# run_yabause.sh CUE OUTDIR [SECONDS] - boot a Saturn disc in Yabause with its emulated BIOS (-nb: no Sega BIOS file
# is read or needed), headless under Xvfb, and save one screenshot of the emulator's display per second:
# OUTDIR/s00.png, s01.png ... (the last one is also OUTDIR/last.png).
#
#   SAT_BKRAM=file      keep the backup RAM (saves) in that file between runs (default: a new one each run)
#   SAT_KEYS="9:Return 12:z 15:Down"   press a key at those seconds (pad 1, the keyboard map below; xdotool)
#   SAT_CART=dram                      with the 4 MB RAM cartridge (default: none; the game has not needed it since S3b)
#
# Needs: apt install yabause-qt xvfb x11-apps imagemagick xdotool (Ubuntu 24.04: yabause 0.9.15).
# Emulator timing is not console timing: use this for pictures, not frame rates.
#
# Pad 1 on the keyboard: arrows = D-pad, Return = START, z = A, x = B, c = C, a = X, s = Y, d = Z, q = L, e = R
# (Yabause's Qt settings live in the group [0.9.11] of ~/.config/yabause/qt/yabause.ini; type 7 = the 32 Mbit DRAM
# cartridge, controller type 2 = the standard pad, keys are Qt key codes.)
set -eu
cue=$1; outdir=$2; secs=${3:-15}
mkdir -p "$outdir"
work=$(mktemp -d)
trap 'kill $yp 2>/dev/null; kill $xp 2>/dev/null; rm -rf "$work"' EXIT
disp=:$((70 + $$ % 20))
mkdir -p "$work/.config/yabause/qt"
cart=0; [ "${SAT_CART:-}" = dram ] && cart=7
cat > "$work/.config/yabause/qt/yabause.ini" <<INI
[0.9.11]
Cartridge\\Type=$cart
Memory\\Path=${SAT_BKRAM:-$work/bkram.bin}
Input\\Port\\1\\Id\\1\\Type=2
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\0=16777235
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\1=16777236
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\2=16777237
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\3=16777234
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\4=69
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\5=81
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\6=16777220
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\7=90
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\8=88
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\9=67
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\10=65
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\11=83
Input\\Port\\1\\Id\\1\\Controller\\2\\Key\\12=68
INI
Xvfb "$disp" -screen 0 1024x768x24 >"$work/xvfb.log" 2>&1 & xp=$!
sleep 2
HOME=$work DISPLAY=$disp yabause -a -nb -i "$cue" >"$work/yabause.log" 2>&1 & yp=$!
sleep 1
i=0
while [ "$i" -lt "$secs" ]; do
    sleep 1
    for ev in ${SAT_KEYS:-}; do
        if [ "${ev%%:*}" = "$i" ]; then
            # (XTEST: the key goes to the window under the pointer, the emulator's display)
            DISPLAY=$disp xdotool mousemove 320 250 click 1 keydown "${ev#*:}" sleep 0.25 keyup "${ev#*:}"
        fi
    done
    DISPLAY=$disp xwd -root -silent >"$work/shot.xwd"
    # the emulator's 320x240 display: (0,53) in the window, 640 x 427 (2x wide, about 1.8x high)
    convert "xwd:$work/shot.xwd" -crop 640x427+0+53 +repage "$outdir/s$(printf %02d "$i").png"
    i=$((i + 1))
done
cp "$outdir/s$(printf %02d $((secs - 1))).png" "$outdir/last.png"
echo "run_yabause: $outdir (s00.png .. last.png)"
