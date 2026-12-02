#!/bin/sh
# Fetch the audio kit samples, SoundFonts and the Kokoro singing models from the
# public registries, lay them out where show/audio expects them, and print the env vars.
# Idempotent: finished steps are skipped (delete a folder under show/build to redo it).
# No secrets. Needs: sh, curl, npm, tar, sha256sum (or shasum), and for the last step
# python with onnx (set PYTHON=/path/to/python; default: the venv, else python3).
#
#   sh show/tools/fetch_audio_assets.sh
#
# Output (all git-ignored, under show/build):
#   kit_assets/   KIT_ASSETS  sonicpi vsco2 salamander tr808 teropa soundfonts
#   cache/kit/    KIT_CACHE   (filled by the kit)
#   models/kokoro/            kokoro-fp32.onnx, kokoro_analysis.onnx, kokoro_sing.onnx, voices/*.bin
#   dl/                       raw downloads (npm tarballs, the HF file)
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
SHOW=$(dirname "$HERE")
B="$SHOW/build"
DL="$B/dl"
NPM="$DL/npm"
X="$DL/x"
KA="$B/kit_assets"
MOD="$B/models/kokoro"
LOCK="$SHOW/vault.lock"
KOKORO_JS_VERSION=1.2.1   # the voices/*.bin of this version match vault.lock
HF_URL="https://huggingface.co/onnx-community/Kokoro-82M-v1.0-ONNX/resolve/main/onnx/model.onnx"

say() { printf '== %s\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

sha() {
  if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1" | cut -d' ' -f1
  else shasum -a 256 "$1" | cut -d' ' -f1; fi
}

# pinned hash from vault.lock: lock_hash <path suffix>
lock_hash() {
  grep -F "$1\"" "$LOCK" | head -n 1 | sed 's/.*= *"\([0-9a-f]*\)".*/\1/'
}

command -v npm >/dev/null 2>&1 || die "npm not found"
command -v curl >/dev/null 2>&1 || die "curl not found"
[ -f "$LOCK" ] || die "vault.lock not found at $LOCK"
mkdir -p "$NPM" "$X" "$KA" "$MOD/voices" "$B/cache/kit" "$B/dl/hf"

# ---- 1. npm tarballs -------------------------------------------------------
pack() {  # pack <name@ver> <tarball file name>
  if [ ! -s "$NPM/$2" ]; then
    say "npm pack $1"
    (cd "$NPM" && npm pack "$1" --silent >/dev/null)
  fi
  [ -s "$NPM/$2" ] || die "missing $NPM/$2"
  if [ ! -d "$X/${2%.tgz}/package" ]; then
    mkdir -p "$X/${2%.tgz}"
    tar xzf "$NPM/$2" -C "$X/${2%.tgz}"
  fi
}

pack supersonic-scsynth-samples@0.91.0 supersonic-scsynth-samples-0.91.0.tgz
pack tiny-orchestra@0.2.0 tiny-orchestra-0.2.0.tgz
for v in 3 6 8 11 14 16; do
  pack "@audio-samples/piano-mp3-velocity$v@1.0.5" "audio-samples-piano-mp3-velocity$v-1.0.5.tgz"
done
pack @fluid-music/tr-808@0.0.2 fluid-music-tr-808-0.0.2.tgz
pack @teropa/drumkit@1.1.0 teropa-drumkit-1.1.0.tgz
pack generaluser@1.47.1 generaluser-1.47.1.tgz
pack @librescore/sf3@0.8.0 librescore-sf3-0.8.0.tgz
pack "kokoro-js@$KOKORO_JS_VERSION" "kokoro-js-$KOKORO_JS_VERSION.tgz"

# ---- 2. kit layout (derived from kit/samplers.py, drums.py, fx.py) ------------
P() { echo "$X/$1/package"; }

if [ ! -f "$KA/.done_sonicpi" ]; then
  say "assets/sonicpi (flat *.flac)"
  mkdir -p "$KA/sonicpi"
  cp "$(P supersonic-scsynth-samples-0.91.0)"/samples/*.flac "$KA/sonicpi/"
  for f in LICENSE PROVENANCE.md README.md; do cp "$(P supersonic-scsynth-samples-0.91.0)/$f" "$KA/sonicpi/" 2>/dev/null || true; done
  touch "$KA/.done_sonicpi"
fi

if [ ! -f "$KA/.done_vsco2" ]; then
  say "assets/vsco2 (manifest.json + <inst>/<note>.mp3)"
  mkdir -p "$KA/vsco2"
  cp -R "$(P tiny-orchestra-0.2.0)"/samples/. "$KA/vsco2/"
  for f in LICENSE CREDITS.md; do cp "$(P tiny-orchestra-0.2.0)/$f" "$KA/vsco2/" 2>/dev/null || true; done
  touch "$KA/.done_vsco2"
fi

if [ ! -f "$KA/.done_salamander" ]; then
  say "assets/salamander (flat <Note><oct>v<layer>.mp3)"
  mkdir -p "$KA/salamander"
  for v in 3 6 8 11 14 16; do
    cp "$(P "audio-samples-piano-mp3-velocity$v-1.0.5")"/audio/*.mp3 "$KA/salamander/"
  done
  touch "$KA/.done_salamander"
fi

if [ ! -f "$KA/.done_tr808" ]; then
  say "assets/tr808 (<CLASS>/<NAME>.WAV)"
  mkdir -p "$KA/tr808"
  cp -R "$(P fluid-music-tr-808-0.0.2)"/TR808WAV/. "$KA/tr808/"
  touch "$KA/.done_tr808"
fi

if [ ! -f "$KA/.done_teropa" ]; then
  say "assets/teropa (flat *.mp3)"
  mkdir -p "$KA/teropa"
  cp "$(P teropa-drumkit-1.1.0)"/src/assets/*.mp3 "$KA/teropa/"
  touch "$KA/.done_teropa"
fi

if [ ! -f "$KA/.done_soundfonts" ]; then
  say "assets/soundfonts (GeneralUser_GS_1.471.sf2, *.sf3)"
  mkdir -p "$KA/soundfonts"
  cp "$(P generaluser-1.47.1)/GeneralUser.sf2" "$KA/soundfonts/GeneralUser_GS_1.471.sf2"
  cp "$(P generaluser-1.47.1)/LICENSE.txt" "$KA/soundfonts/GeneralUser_GS_LICENSE.txt"
  S=$(P librescore-sf3-0.8.0)
  # librescore ships the sf3 files renamed to .wasm (same RIFF data)
  cp "$S/MuseScore_General_Lite.sf3.wasm" "$KA/soundfonts/MuseScore_General_Lite.sf3"
  cp "$S/FluidR3Mono_GM.sf3.wasm" "$KA/soundfonts/FluidR3Mono_GM.sf3"
  cp "$S"/*.copyright "$S"/*License* "$KA/soundfonts/" 2>/dev/null || true
  touch "$KA/.done_soundfonts"
fi

# ---- 3. Kokoro model + voices (sha256 pinned in vault.lock) --------------------
FP32_WANT=$(lock_hash "kokoro-fp32.onnx")
[ -n "$FP32_WANT" ] || die "no kokoro-fp32.onnx hash in vault.lock"
if [ ! -s "$MOD/kokoro-fp32.onnx" ] || [ "$(sha "$MOD/kokoro-fp32.onnx")" != "$FP32_WANT" ]; then
  if [ ! -s "$DL/hf/kokoro-model.onnx" ]; then
    say "download Kokoro-82M-v1.0 fp32 onnx from huggingface.co (about 326 MB)"
    curl -L -sS -f -o "$DL/hf/kokoro-model.onnx.part" "$HF_URL"
    mv "$DL/hf/kokoro-model.onnx.part" "$DL/hf/kokoro-model.onnx"
  fi
  GOT=$(sha "$DL/hf/kokoro-model.onnx")
  if [ "$GOT" != "$FP32_WANT" ]; then
    printf 'WARNING: kokoro fp32 sha256 differs from vault.lock\n  want %s\n  got  %s\n' "$FP32_WANT" "$GOT" >&2
  fi
  cp "$DL/hf/kokoro-model.onnx" "$MOD/kokoro-fp32.onnx"
fi
say "kokoro-fp32.onnx sha256 $(sha "$MOD/kokoro-fp32.onnx")"

bad=0
for f in "$(P "kokoro-js-$KOKORO_JS_VERSION")"/voices/*.bin; do
  n=$(basename "$f")
  want=$(lock_hash "/voices/$n")
  got=$(sha "$f")
  if [ -n "$want" ] && [ "$want" != "$got" ]; then
    printf 'WARNING: voice %s differs from vault.lock\n' "$n" >&2; bad=$((bad + 1))
  elif [ -z "$want" ]; then
    printf 'note: voice %s is not pinned in vault.lock\n' "$n" >&2
  fi
  cp "$f" "$MOD/voices/$n"
done
say "voices copied: $(ls "$MOD/voices" | wc -l), hash mismatches: $bad"

# ---- 4. patched models (kokoro_analysis.onnx, kokoro_sing.onnx) ------------------
if [ -z "${PYTHON:-}" ]; then
  if [ -x "$B/venv/bin/python" ]; then PYTHON="$B/venv/bin/python"; else PYTHON=python3; fi
fi
if [ ! -s "$MOD/kokoro_analysis.onnx" ] || [ ! -s "$MOD/kokoro_sing.onnx" ]; then
  if "$PYTHON" -c 'import onnx' >/dev/null 2>&1; then
    say "kokoro_patch.py ($PYTHON)"
    KOKORO_SRC="$MOD/kokoro-fp32.onnx" KOKORO_MODELS="$MOD" "$PYTHON" "$SHOW/audio/voice/kokoro_patch.py"
  else
    printf 'WARNING: python "%s" has no onnx; install the Python deps, then re-run this script\n' "$PYTHON" >&2
  fi
fi
for f in kokoro_analysis.onnx kokoro_sing.onnx; do
  [ -s "$MOD/$f" ] && say "$f sha256 $(sha "$MOD/$f")  (vault.lock: $(lock_hash "models/$f"))"
done

# ---- 5. done ---------------------------------------------------------------------
cat <<EOF

Done. Export these:
  export KIT_ASSETS="$KA"
  export KIT_CACHE="$B/cache/kit"
  export KOKORO_SRC="$MOD/kokoro-fp32.onnx"
  export KOKORO_MODELS="$MOD"
  export KOKORO_VOICES="$MOD/voices"
Python: $PYTHON
(the downloads under $DL can be deleted to save about 700 MB once the layout is built)
EOF
