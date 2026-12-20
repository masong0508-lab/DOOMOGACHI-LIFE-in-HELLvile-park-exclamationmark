"""Compare the two build variants' matched, unedited Flycast captures."""
from pathlib import Path
import sys

from PIL import Image, ImageChops


def shot(build, name):
    with Image.open(build / "field-capture" / f"{name}.png") as source:
        assert source.size == (640, 480), (name, source.size)
        return source.convert("RGB")


def equal(a, b):
    return ImageChops.difference(a, b).getbbox() is None


def main(soft, native):
    run = (native / "field-capture.log").read_text(errors="replace")
    if "Hoof: native PVR field submitted" not in run:
        raise ValueError("the PVR build never submitted the native field")
    for name in ("title", "overview", "notebook"):
        if not equal(shot(soft, name), shot(native, name)):
            raise ValueError(f"the PVR build changed the indexed {name} screen")
    for name in ("park", "specimen"):
        a, b = shot(soft, name), shot(native, name)
        for box in ((0, 0, 640, 110), (0, 328, 640, 480), (0, 110, 80, 328), (560, 110, 640, 328)):
            if not equal(a.crop(box), b.crop(box)):
                raise ValueError(f"{name}: native park touched the HUD or matte")
        region = (80, 110, 560, 328)
        a, b = a.crop(region), b.crop(region)
        if len(b.getcolors(480 * 218)) < 24 or equal(a, b):
            raise ValueError(f"{name}: native field is blank or matches the indexed fallback")
    # Landmark proof beyond color-count: both fixed route cameras must
    # contain walkable ochre road/sand, not a blue screen-sized overwrite.
    for name, box in (("park", (200, 225, 470, 310)), ("specimen", (180, 230, 460, 310))):
        colors = list(shot(native, name).crop(box).getdata())
        warm = sum(r - b >= 27 and g - b >= 12 for r, g, b in colors) / len(colors)
        print(f"{name} warm path witness: {warm:.1%}")
        if warm < 0.50:
            raise ValueError(f"{name}: road/sand occluded: warm pixel coverage {warm:.1%} < 50%")
    # South-bank approach: artifacts must show actual water beneath the
    # skyline in both modes, not blank blue or a completely dry pond.
    for path in (soft, native):
        for name in ("pond", "pond-later"):
            colors = list(shot(path, name).crop((135, 210, 510, 316)).getdata())
            blue = {(r, g, b) for r, g, b in colors if b - r >= 12 and b > g and g > r}
            shore = sum((g - b >= 20 and g - r >= 10) or (r - b >= 25 and g - b >= 15)
                        for r, g, b in colors)
            if len(blue) < 5 or shore < 700:
                raise ValueError(f"{path.name}/{name}: lost blue pond detail or foreground shore")
    print("Hoof Flycast: native park and specimen, unchanged title/overview/notebook, HUD and matte")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
