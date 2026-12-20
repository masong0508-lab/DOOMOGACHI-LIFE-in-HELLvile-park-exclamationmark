#!/usr/bin/env python3
"""Compare two unchanged Redux card journeys, software first and GPU second."""
from pathlib import Path
import sys
from PIL import Image, ImageChops

FIELD = (40, 55, 280, 164)
HOME_ROOF = (90, 60, 230, 100)


def home_roof_mask(frame):
    # Compare the roof silhouette. The native dormer, chimney and gable
    # replace parts of each row. Bridge enclosed gaps up to one dormer
    # wide, never a missing edge or a gap across the whole roof.
    roof = frame.crop(HOME_ROOF)
    mask = set()
    for y in range(roof.height):
        last = None
        for x in range(roof.width):
            r, g, b = roof.getpixel((x, y))
            if r > 140 and r * 4 > g * 5 and b > 90 and b > g:
                if last is not None and x - last <= 21:
                    mask.update((u, y) for u in range(last + 1, x))
                mask.add((x, y))
                last = x
    return mask


def check_home_anchor(soft, gpu):
    expected, candidate = home_roof_mask(soft), home_roof_mask(gpu)
    overlap = len(expected & candidate)
    assert len(expected) >= 400, "indexed field lacks the required pink roof landmark"
    assert overlap * 10 >= 9 * len(expected | candidate), (
        f"PS1 GPU home roof is missing or displaced: "
        f"{overlap} shared roof pixels, {len(expected)} indexed / {len(candidate)} GPU")
    return overlap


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
    overlap = check_home_anchor(soft, gpu)
    pixels = getattr(delta, "get_flattened_data", delta.getdata)
    differences = sum(pixel != (0, 0, 0) for pixel in pixels())
    assert differences >= 100, f"native field only changed {differences} pixels"
    for path in ("collect/overview.png", "resume/notebook.png"):
        assert ImageChops.difference(image(software, path), image(native, path)).getbbox() is None,             f"{path} changed outside native field mode"
    print(f"Hoof PS1 captures: {differences} field pixels differ, bounds {changed}; "
          f"{overlap} aligned roof pixels; HUD, matte, overview and notebook are unchanged")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} SOFT_JOURNEY GPU_JOURNEY")
    check(Path(sys.argv[1]), Path(sys.argv[2]))
