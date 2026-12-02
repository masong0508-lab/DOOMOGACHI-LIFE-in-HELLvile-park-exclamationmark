#!/usr/bin/env bash
# assemble_title.sh - the main title "Huggle Up!" as a 1080p mp4.
#   usage: assemble_title.sh TITLE_BIN SONG_DIR OUT.mp4
# TITLE_BIN: the built scene (make BUILD=dir dir/title).
# SONG_DIR:  the output folder of song/huggle_up.py (huggle_up.wav, lyrics.srt).
# The song is the master at -14 LUFS; the picture's own sound effects (title --wav, the
# teaser's chiptune synth) are laid under it at -9 dB. Frames are scaled 6x nearest-neighbour
# to 1440x960 and pillarboxed in 1920x1080, like the rest of the pilot. The lyric is a soft
# subtitle track (off by default in most players).
set -euo pipefail
bin="$1"; song="$2"; out="$3"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
"$bin" --wav "$tmp/sfx.wav"
ffmpeg -v error -y -i "$song/huggle_up.wav" -i "$tmp/sfx.wav" -filter_complex \
  "[1]aresample=48000,volume=-9dB,pan=stereo|c0=c0|c1=c0[s];[0][s]amix=inputs=2:normalize=0:duration=first,alimiter=limit=0.89:level=disabled[o]" \
  -map "[o]" -ar 48000 -ac 2 "$tmp/mix.wav"
subs=(); maps=(-map 0:v -map 1:a)
if [ -f "$song/lyrics.srt" ]; then subs=(-i "$song/lyrics.srt"); maps+=(-map 2:s -c:s mov_text -metadata:s:s:0 language=eng -metadata:s:s:0 title=Lyrics); fi
"$bin" --raw | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 240x160 -r 30 -i - -i "$tmp/mix.wav" "${subs[@]}" "${maps[@]}" \
  -vf "scale=1440:960:flags=neighbor,pad=1920:1080:240:60:black,format=yuv420p" \
  -c:v libx264 -crf 16 -preset medium -tune animation -r 30 -c:a aac -b:a 192k -ar 48000 -ac 2 \
  -t 90 -movflags +faststart "$out"
echo "wrote $out"
