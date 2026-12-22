#!/bin/sh
# core/tools/xcheck.sh - compile EVERY portable core source (core/src/*.c,
# core/gen/*.c) with the -Werror toolchains from the team rules:
# host gcc, arm-none-eabi-gcc (GBA), mipsel-linux-gnu-gcc (PS1) and
# sh-elf-gcc (Dreamcast SH4; compile only, so apt's gcc-sh-elf +
# libnewlib-sh-elf-dev is enough, and a KOS sh-elf-gcc on PATH works too).
# A missing cross compiler skips its leg with a WARNING line (CI fails on it).
# Usage: sh core/tools/xcheck.sh [file.c ...]   (default: all core sources)
#        JOBS=N sh core/tools/xcheck.sh          (parallel compiles, default: CPU count)
# Exit status is non-zero if any compile fails. Owner: foundation.
CORE=$(cd "$(dirname "$0")/.." && pwd)
INC="$CORE/include"
if [ $# -gt 0 ]; then FILES="$*"; else FILES=$(ls "$CORE"/src/*.c "$CORE"/gen/*.c 2>/dev/null | sort); fi
# PSn00bSDK headers for the mipsel check: $PSN00BSDK_INCLUDE, else derived
# from $PSN00BSDK_LIBS (<prefix>/lib/libpsn00b, the variable the ps1 CMake
# presets use), else the default /opt/psn00bsdk install.
if [ -n "$PSN00BSDK_INCLUDE" ]; then PSN=$PSN00BSDK_INCLUDE
elif [ -n "$PSN00BSDK_LIBS" ]; then PSN=$PSN00BSDK_LIBS/../../include/libpsn00b
else PSN=/opt/psn00bsdk/include/libpsn00b; fi
# JOBS must be a plain positive number: empty, non-numeric or leading-zero
# values (0, 00, 08: zero or octal in $((...))) fall back to the CPU count
case "$JOBS" in ''|*[!0-9]*|0*) JOBS=$(nproc 2>/dev/null || echo 2) ;; esac
TMP=${TMPDIR:-/tmp}/doomo-xcheck.$$
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

have() { command -v "$1" >/dev/null 2>&1; }
MIPS_INC=""
MIPS=""
if have mipsel-linux-gnu-gcc && [ -f "$PSN/string.h" ]; then
    MIPS=1; MIPS_INC=$(mipsel-linux-gnu-gcc -print-file-name=include)
fi
# SH4 (Dreamcast): little-endian (-ml) with KallistiOS's FPU precision ABI:
# $KOS_SH4_PRECISION when a KOS environ.sh is sourced, else -m4-single, the
# KOS default since 2.2.0 (-m4-single-only is the older ABI; both are apt
# multilibs). Needs newlib's libc headers (libnewlib-sh-elf-dev on apt).
SH_FLAGS="-ml ${KOS_SH4_PRECISION:--m4-single}"
SH=""
if have sh-elf-gcc && printf '#include <string.h>\n' |
        sh-elf-gcc $SH_FLAGS -E -x c - -o /dev/null >/dev/null 2>&1; then
    SH=1
fi

# Sega Saturn (SH-2, big-endian; docs/SATURN.md): Jo Engine's own sh-elf-gcc and newlib headers, when
# $JO_ROOT (default /opt/joengine, saturn/tools/setup_jo.sh) is there. Compile only.
JO_ROOT=${JO_ROOT:-/opt/joengine}
SAT_CC="$JO_ROOT/Compiler/LINUX/bin/sh-elf-gcc"
SAT_INC="$JO_ROOT/Compiler/WINDOWS/sh-elf/include"
SAT=""
[ -x "$SAT_CC" ] && [ -f "$SAT_INC/string.h" ] && SAT=1

check_one() {
    f="$1"
    b=$(basename "$f" .c)
    ok=1
    if ! gcc -std=c99 -Wall -Wextra -Werror -I"$INC" -c "$f" -o /dev/null 2>"$TMP/$b.gcc"; then
        echo "FAIL gcc    $f"; cat "$TMP/$b.gcc"; ok=0
    fi
    if have arm-none-eabi-gcc; then
        if ! arm-none-eabi-gcc -std=c99 -Wall -Wextra -Werror -mthumb -mcpu=arm7tdmi -O2 \
                -ffunction-sections -I"$INC" -c "$f" -o /dev/null 2>"$TMP/$b.arm"; then
            echo "FAIL arm    $f"; cat "$TMP/$b.arm"; ok=0
        fi
    fi
    if [ -n "$MIPS" ]; then
        if ! mipsel-linux-gnu-gcc -std=c99 -Wall -Wextra -Werror -O2 -march=r3000 -msoft-float \
                -G0 -fno-pic -mno-abicalls -ffreestanding -fno-builtin -nostdinc \
                -I"$PSN" -isystem "$MIPS_INC" -I"$INC" -c "$f" -o /dev/null 2>"$TMP/$b.mips"; then
            echo "FAIL mipsel $f"; cat "$TMP/$b.mips"; ok=0
        fi
    fi
    if [ -n "$SH" ]; then
        if ! sh-elf-gcc -std=c99 -Wall -Wextra -Werror $SH_FLAGS -O2 \
                -ffunction-sections -fdata-sections -fno-builtin \
                -I"$INC" -c "$f" -o /dev/null 2>"$TMP/$b.sh4"; then
            echo "FAIL sh4    $f"; cat "$TMP/$b.sh4"; ok=0
        fi
    fi
    if [ -n "$SAT" ]; then
        if ! "$SAT_CC" -std=c99 -Wall -Wextra -Werror -m2 -O2 -ffunction-sections -fdata-sections -fno-builtin \
                -DDOOMO_PLATFORM_SATURN=1 -isystem "$SAT_INC" -I"$INC" -c "$f" -o /dev/null 2>"$TMP/$b.sat"; then
            echo "FAIL saturn $f"; cat "$TMP/$b.sat"; ok=0
        fi
    fi
    [ $ok -eq 1 ] && echo "ok          $f"
    [ $ok -eq 1 ]
}

export INC PSN TMP MIPS_INC SH SH_FLAGS SAT SAT_CC SAT_INC
fail=0
n=0
for f in $FILES; do
    n=$((n + 1))
done
# Run in parallel batches of $JOBS.
pids=""
i=0
for f in $FILES; do
    ( check_one "$f" > "$TMP/$(basename "$f" .c).out" 2>&1; echo $? > "$TMP/$(basename "$f" .c).rc" ) &
    pids="$pids $!"
    i=$((i + 1))
    if [ $((i % JOBS)) -eq 0 ]; then wait; fi
done
wait
for f in $FILES; do
    b=$(basename "$f" .c)
    cat "$TMP/$b.out"
    rc=$(cat "$TMP/$b.rc" 2>/dev/null || echo 1)
    [ "$rc" = "0" ] || fail=1
done
have arm-none-eabi-gcc || echo "WARNING: arm-none-eabi-gcc not found (GBA check skipped)"
if ! have mipsel-linux-gnu-gcc; then echo "WARNING: mipsel-linux-gnu-gcc not found (PS1 check skipped)"
elif [ -z "$MIPS" ]; then echo "WARNING: PSn00bSDK headers not found in $PSN (set PSN00BSDK_LIBS or PSN00BSDK_INCLUDE; PS1 check skipped)"; fi
if ! have sh-elf-gcc; then echo "WARNING: sh-elf-gcc not found (Dreamcast SH4 check skipped; apt install gcc-sh-elf libnewlib-sh-elf-dev)"
elif [ -z "$SH" ]; then echo "WARNING: sh-elf-gcc cannot find newlib's <string.h> for $SH_FLAGS (install libnewlib-sh-elf-dev; SH4 check skipped)"; fi
if [ $fail -ne 0 ]; then echo "xcheck: FAILED"; exit 1; fi
legs="gcc"
have arm-none-eabi-gcc && legs="$legs arm"
[ -n "$MIPS" ] && legs="$legs mipsel"
[ -n "$SH" ] && legs="$legs sh4"
[ -n "$SAT" ] && legs="$legs saturn"
echo "xcheck: $n files OK on all compilers ($legs)"
