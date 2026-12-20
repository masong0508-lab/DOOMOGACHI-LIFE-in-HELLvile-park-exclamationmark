"""Compare the two build variants' matched, unedited Flycast captures.

The PVR build (DC_HOOF_FIELD=pvr) lays a park frame out as the PS2's GS
field does: the 3D field across the full 640-pixel width from y=46 to 392,
the HUD's top bar (game rows 0-14) at y=16 and its bottom bar (rows
124-159) at y=392, both at 2x over full-width ink. The 2x build has the same
bars at y=80 and 328 inside its matte. So the bars must match pixel for
pixel at their two places, every non-park screen must be identical, and
the field must be a real picture, not the indexed one."""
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
        # The HUD bars: soft at y=80 and 328 in the matte, PVR at 16 and 392.
        if not equal(a.crop((80, 80, 560, 110)), b.crop((80, 16, 560, 46))):
            raise ValueError(f"{name}: the PVR build changed the top HUD bar")
        if not equal(a.crop((80, 328, 560, 400)), b.crop((80, 392, 560, 464))):
            raise ValueError(f"{name}: the PVR build changed the bottom HUD bar")
        for box in ((0, 0, 640, 16), (0, 464, 640, 480), (0, 16, 80, 46), (560, 16, 640, 46)):
            if len(b.crop(box).getcolors(640 * 480)) != 1:
                raise ValueError(f"{name}: the ink round the HUD bars is not one colour")
        field = b.crop((0, 46, 640, 392))
        if len(field.getcolors(640 * 346) or []) < 256 or equal(a.crop((80, 110, 560, 328)), b.crop((80, 110, 560, 328))):
            raise ValueError(f"{name}: the PVR field is blank or matches the indexed fallback")
    print("Hoof Flycast: PVR park and specimen with the HUD bars as on the PS2, "
          "unchanged title/overview/notebook")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
