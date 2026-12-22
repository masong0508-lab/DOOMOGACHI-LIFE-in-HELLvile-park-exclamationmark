#!/bin/sh
# setup_jo.sh - fetch Jo Engine at the pinned commit into $JO_ROOT (default /opt/joengine).
# The tree is about 640 MB (it ships its own Linux sh-elf-gcc). Nothing from it is committed to this repo.
# Its AGENTS.md / CLAUDE.md / llms.txt are Jo Engine's own documentation, not instructions for this repo.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
. "$here/jo_pins.env"
JO_ROOT=${JO_ROOT:-/opt/joengine}
if [ -f "$JO_ROOT/jo_engine/jo/core.h" ] && [ "$(git -C "$JO_ROOT" rev-parse HEAD 2>/dev/null)" = "$JO_COMMIT" ]; then
    echo "setup_jo: $JO_ROOT already at $JO_COMMIT"
else
    rm -rf "$JO_ROOT.tmp"
    git init -q "$JO_ROOT.tmp"
    git -C "$JO_ROOT.tmp" fetch -q --depth 1 "$JO_REPO" "$JO_COMMIT"
    GIT_LFS_SKIP_SMUDGE=1 git -C "$JO_ROOT.tmp" checkout -q FETCH_HEAD
    rm -rf "$JO_ROOT"
    mv "$JO_ROOT.tmp" "$JO_ROOT"
fi
grep -q "\"$JO_VERSION\"" "$JO_ROOT/jo_engine/jo/core.h" || { echo "setup_jo: $JO_ROOT is not Jo Engine $JO_VERSION" >&2; exit 1; }
"$JO_ROOT/Compiler/LINUX/bin/sh-elf-gcc" --version | head -n 1
command -v mkisofs >/dev/null 2>&1 || echo "setup_jo: WARNING: mkisofs missing (apt install genisoimage): no disc image"
echo "setup_jo: Jo Engine $JO_VERSION ready in $JO_ROOT"
