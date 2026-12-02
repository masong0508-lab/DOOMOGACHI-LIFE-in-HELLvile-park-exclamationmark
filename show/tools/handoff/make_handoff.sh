#!/usr/bin/env bash
# make_handoff.sh OUT_DIR - build the pilot handoff package for another assistant (for example ChatGPT).
#
# It makes two zip files, each small enough to upload to a chat:
#   OUT_DIR/boreagotchi_engine_src.zip   the engine and art source (tracked files only, from HEAD)
#   OUT_DIR/boreagotchi_baseline.zip     the baseline look: contact sheets and key frames rendered by
#                                        the engine itself, the palette, and the current title preview
# Read docs/show/HANDOFF_GPT.md first; it is inside both zips.
set -eu
R=$(cd "$(dirname "$0")/../../.." && pwd)
OUT=${1:?usage: make_handoff.sh OUT_DIR}
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
W=$OUT/work
rm -rf "$W"; mkdir -p "$W/baseline/sheets" "$W/baseline/frames"
cd "$R"

# 1. Source: only tracked files, so nothing private or half-made goes out.
SRC_PATHS="CLAUDE.md pilot_proof trailer core/include core/src/palette.c core/src/portrait.c
  core/src/portrait_int.h core/data/roster show/audio show/engine show/tools/showtk/art
  docs/show/HANDOFF_GPT.md docs/show/HANDOVER.md docs/show/INTRO_REDO.md docs/show/SERIES_OVERVIEW.md
  docs/show/CAST_MODELS.md docs/show/ANIME_STRUCTURE_STUDY.md docs/show/GAG_BIBLE.md
  docs/show/PILOT_BEATSHEET.md docs/show/PILOT_TREATMENT.md docs/show/PILOT_COLD_OPEN.md
  docs/show/COLD_OPEN_SHOTLIST.md docs/show/SHOW_ENGINE_SPEC.md docs/show/ep101 docs/show/cast_survey
  docs/sequel/TV_CONTINUITY.md docs/design/held/status/PILOT.md"
EXIST=""
for p in $SRC_PATHS; do git ls-files --error-unmatch "$p" >/dev/null 2>&1 && EXIST="$EXIST $p"; done
for p in core/src/portrait_*.c; do git ls-files --error-unmatch "$p" >/dev/null 2>&1 && EXIST="$EXIST $p"; done
rm -f "$OUT/boreagotchi_engine_src.zip"
git archive --format=zip -o "$OUT/boreagotchi_engine_src.zip" --prefix=boreagotchi/ HEAD $EXIST

# 2. Baseline renders from the engine itself.
B=$W/build
make -s -C pilot_proof BUILD="$B" "$B/title" "$B/castsheet" "$B/rigsheet" "$B/rigsheet2" "$B/sc49" "$B/sc50" "$B/pilot" >/dev/null
cp "$B/pal.h" "$W/baseline/pal.h"
for bin in title castsheet rigsheet rigsheet2 sc49 sc50 pilot; do
  "$B/$bin" --list > "$W/baseline/sheets/${bin}_shots.txt"
  awk '/start/{print $1}' "$W/baseline/sheets/${bin}_shots.txt" | while read -r shot; do
    "$B/$bin" --sheet "$shot" "$W/baseline/sheets/${bin}_${shot}.png" || true
  done
done
# key frames of the main title, every 4 seconds, at 4x (960x640)
"$B/title" --list | awk '/start/{print $1, ($NF=="frames" ? $(NF-1) : 0)}' | while read -r shot n; do
  f=0; while [ "$f" -lt "$n" ]; do "$B/title" --png "$shot" "$f" "$W/baseline/frames/title_${shot}_f$(printf %04d $f).png"; f=$((f+120)); done
done
PV=$R/show/build/previews/huggle_up_title_v4_twos.mp4
[ -f "$PV" ] && cp "$PV" "$W/baseline/title_preview_v4.mp4"
git show HEAD:docs/show/HANDOFF_GPT.md > "$W/baseline/HANDOFF_GPT.md"
git rev-parse HEAD > "$W/baseline/built_from_commit.txt"
rm -f "$OUT/boreagotchi_baseline.zip"
(cd "$W" && zip -q -r "$OUT/boreagotchi_baseline.zip" baseline)
rm -rf "$W"
ls -la "$OUT"
