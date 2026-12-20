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
    print("Hoof Flycast: native park and specimen, unchanged title/overview/notebook, HUD and matte")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
