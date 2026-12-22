#!/usr/bin/env python3
"""lcd_check.py - checks dcrun's vmu-shot pictures (48x32 PNGs of the VMU's screen).

  lcd_check.py SHOTS_DIR NAME [NAME ..]

Every named picture must have some dark dots but not be mostly dark, and no
two may be alike. Prints each as text, so a CI log shows what the VMU showed.
"""
from pathlib import Path
import sys

from PIL import Image


def main():
    folder, names = Path(sys.argv[1]), sys.argv[2:]
    seen, bad = {}, 0
    for name in names:
        image = Image.open(folder / f"{name}.png").convert("L")
        low, high = image.getextrema()
        dots = tuple(value < (low + high) / 2 for value in image.getdata()) if high - low > 40 else ()
        dark = sum(dots)
        print(f"{name}: {image.size[0]}x{image.size[1]}, {dark} dark dots")
        for y in range(image.size[1] if dots else 0):
            print("  " + "".join("#" if dot else "." for dot in dots[y * image.size[0]:(y + 1) * image.size[0]]))
        if image.size != (48, 32) or not 20 <= dark <= 900:
            print(f"FAIL {name}: not a picture"); bad += 1
        if dots in seen:
            print(f"FAIL {name}: the same as {seen[dots]}"); bad += 1
        seen[dots] = name
    print(f"lcd_check: {len(names)} pictures, {bad} failed")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
