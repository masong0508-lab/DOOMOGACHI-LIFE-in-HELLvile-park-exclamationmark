"""Pair the field tour's shots (old 2x field left, PVR field right) and
list the frame times: tour_sheet.py SHOTS LOG [SHEET.png]."""
import re
import sys
from pathlib import Path

from PIL import Image

VIEWS = ["home", "avenue", "bandstand", "market", "lab", "basin", "pond", "dusk",
         "slalom", "fireflies", "starfall", "southpond",
         "street", "sunset", "night", "mere-night", "home-night", "rain"]


def main(shots, log, sheet=None):
    shots = Path(shots)
    pairs = []
    for name in VIEWS:
        old, new = shots / f"old-{name}.png", shots / f"new-{name}.png"
        if not old.exists() or not new.exists():
            raise SystemExit(f"missing shots for {name}")
        im = Image.new("RGB", (1280, 480))
        im.paste(Image.open(old).convert("RGB"), (0, 0))
        im.paste(Image.open(new).convert("RGB"), (640, 0))
        im.save(shots / f"pair-{name}.png")
        pairs.append(im)
    grid = Image.new("RGB", (1280 * 2, 480 * ((len(pairs) + 1) // 2)))
    for i, im in enumerate(pairs):
        grid.paste(im, ((i % 2) * 1280, (i // 2) * 480))
    grid = grid.resize((1280, grid.height // 2))
    grid.save(sheet or shots / "sheet.png")
    worst = 0
    for line in Path(log).read_text(errors="replace").splitlines():
        m = re.search(r"TOUR time (\S+) work mean (\d+) us max (\d+) us", line)
        if m:
            worst = max(worst, int(m.group(3)))
    print(f"tour sheet: {len(pairs)} views, worst field frame {worst} us of SH4 work")


if __name__ == "__main__":
    main(*sys.argv[1:])
