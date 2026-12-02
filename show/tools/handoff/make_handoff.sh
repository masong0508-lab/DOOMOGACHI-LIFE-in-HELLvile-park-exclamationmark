#!/usr/bin/env bash
# make_handoff.sh OUT_DIR - build the pilot handoff for another assistant (for example ChatGPT).
#
# One self-contained zip, small enough to upload to a chat, that needs no internet and no other file:
#   OUT_DIR/boreagotchi_handoff.zip
#     START_HERE.md      the prompt to paste and the decisions already made (copy of docs/show/HANDOFF_START.md)
#     HANDOFF_GPT.md     how the engine works
#     src/               the engine and art source, tracked files only, from HEAD
#     baseline/          the look, rendered by that source: contact sheets, key frames, palette, title preview
#     audio/             the song as rendered: master and stems (FLAC), lyric timing, MIDI, QA numbers
# The script then unpacks the zip into an empty folder and builds the title from it alone (self-test).
set -eu
R=$(cd "$(dirname "$0")/../../.." && pwd)
OUT=${1:?usage: make_handoff.sh OUT_DIR}
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
W=$OUT/work
rm -rf "$W"; mkdir -p "$W/pkg/baseline/sheets" "$W/pkg/baseline/frames" "$W/pkg/audio"
P=$W/pkg
cd "$R"

# 1. Source: only tracked files, so nothing private or half-made goes out.
SRC_PATHS="CLAUDE.md pilot_proof trailer core/include core/src/palette.c core/src/portrait.c
  core/src/portrait_int.h core/data/roster show/audio show/engine show/tools/showtk/art show/tools/handoff
  docs/show docs/sequel/TV_CONTINUITY.md docs/design/held/status/PILOT.md"
EXIST=""
for p in $SRC_PATHS core/src/portrait_*.c; do
  git ls-files --error-unmatch "$p" >/dev/null 2>&1 && EXIST="$EXIST $p"
done
mkdir -p "$P/src" && git archive --format=tar HEAD $EXIST | tar -x -C "$P/src"
git show HEAD:docs/show/HANDOFF_GPT.md > "$P/HANDOFF_GPT.md"
git show HEAD:docs/show/HANDOFF_START.md > "$P/START_HERE.md"
git rev-parse HEAD > "$P/built_from_commit.txt"

# 2. Baseline renders from the engine itself.
B=$W/build
make -s -C pilot_proof BUILD="$B" "$B/title" "$B/castsheet" "$B/rigsheet" "$B/rigsheet2" "$B/sc49" "$B/sc50" "$B/pilot" >/dev/null
cp "$B/pal.h" "$P/baseline/pal.h"
for bin in title castsheet rigsheet rigsheet2 sc49 sc50 pilot; do
  "$B/$bin" --list > "$P/baseline/sheets/${bin}_shots.txt"
  awk '/start/{print $1, ($NF=="frames" ? $(NF-1) : 0)}' "$P/baseline/sheets/${bin}_shots.txt" | while read -r shot n; do
    step=$(( (n + 31) / 32 )); [ "$step" -lt 1 ] && step=1
    "$B/$bin" --sheet "$shot" "$P/baseline/sheets/${bin}_${shot}.png" "$step" || true
  done
done
# key frames of the main title, every 2 seconds, at 4x (960x640)
"$B/title" --list | awk '/start/{print $1, ($NF=="frames" ? $(NF-1) : 0)}' | while read -r shot n; do
  f=0; while [ "$f" -lt "$n" ]; do "$B/title" --png "$shot" "$f" "$P/baseline/frames/title_${shot}_f$(printf %04d $f).png"; f=$((f+60)); done
done
PV=$R/show/build/previews/huggle_up_title_v4_twos.mp4
[ -f "$PV" ] && cp "$PV" "$P/baseline/title_preview_v4.mp4"

# 3. The song as rendered (so nobody needs the 1 GB voice models to work on the picture).
S=$R/show/build/huggle_up
if [ -f "$S/huggle_up.wav" ]; then
  for f in "$S"/huggle_up.wav "$S"/bus_*.wav; do
    ffmpeg -v error -y -i "$f" -c:a flac "$P/audio/$(basename "${f%.wav}").flac"
  done
  for f in lyrics.json lyrics.srt qa.txt; do [ -f "$S/$f" ] && cp "$S/$f" "$P/audio/"; done
  [ -d "$S/midi" ] && cp -r "$S/midi" "$P/audio/midi"
fi

rm -f "$OUT/boreagotchi_handoff.zip" "$OUT/boreagotchi_engine_src.zip" "$OUT/boreagotchi_baseline.zip"
(cd "$P" && zip -q -r "$OUT/boreagotchi_handoff.zip" .)

# 4. Self-test: build the title from the zip alone, in an empty folder.
T=$W/selftest; rm -rf "$T"; mkdir -p "$T"
(cd "$T" && unzip -q "$OUT/boreagotchi_handoff.zip")
make -s -C "$T/src/pilot_proof" BUILD="$T/b" "$T/b/title" >/dev/null
LEN=$("$T/b/title" --list | tail -1)
[ "$LEN" = "total 98.00s" ] || { echo "SELF-TEST FAILED: $LEN"; exit 1; }
echo "self-test: the title builds from the zip alone ($LEN)"
rm -rf "$W"
ls -la "$OUT"
