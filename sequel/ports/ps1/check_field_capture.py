#!/usr/bin/env python3
"""Compare two unchanged Redux card journeys, software first and GPU second."""
from pathlib import Path
import sys
from PIL import Image, ImageChops

FIELD = (40, 55, 280, 164)


def image(journey, path):
    frame = Image.open(journey / path).convert("RGB")
    if frame.size != (320, 240):
        raise AssertionError(f"{journey / path}: expected 320x240, got {frame.size}")
    return frame


def check(software, native):
    path = "collect/home.png"
    soft, gpu = image(software, path), image(native, path)
    delta = ImageChops.difference(soft, gpu)
    changed = delta.getbbox()
    x0, y0, x1, y1 = FIELD
    assert changed is not None, "native field matched software exactly"
    assert x0 <= changed[0] < changed[2] <= x1 and y0 <= changed[1] < changed[3] <= y1,         f"matte or HUD changed outside the field: {changed}"
    differences = sum(pixel != (0, 0, 0) for pixel in delta.getdata())
    assert differences >= 100, f"native field only changed {differences} pixels"
    for path in ("collect/overview.png", "resume/notebook.png"):
        assert ImageChops.difference(image(software, path), image(native, path)).getbbox() is None,             f"{path} changed outside native field mode"
    print(f"Hoof PS1 captures: {differences} field pixels differ, bounds {changed}; "
          "HUD, matte, overview and notebook are unchanged")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} SOFT_JOURNEY GPU_JOURNEY")
    check(Path(sys.argv[1]), Path(sys.argv[2]))
