#!/usr/bin/env python3
"""Check the shared first-person reference and link both PS2 world renderers."""
from pathlib import Path

root = Path(__file__).resolve().parents[2]
# First-person reference geometry has a native pixel oracle. The PS2 town
# now uses the close polygon camera and has its own compiled rendering tests.
native = (root / "core/native/raycast.c").read_text()
expected = native.replace('#include "native.h"', '#include "frame_ref.h"')
if (root / "ps2/src/ref_view3d.c").read_text() != expected:
    raise SystemExit("PS2 first-person reference diverged from core/native/raycast.c")
print("PS2 first-person reference parity PASS")
make = (root / "ps2/Makefile").read_text()
screen = (root / "ps2/src/game2d.c").read_text()
for path in ("build/ref_overworld.o", "build/ref_view3d.o"):
    assert path in make, path
for name in ("plat_view3d(", "plat_overworld("):
    assert name not in screen, "duplicate placeholder in game2d: "+name
print("PS2 shared-map renderer wiring PASS")
