#!/usr/bin/env python3
"""Bake exact 160-row viewport samples from the sky textures compiled into this ROM."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

WIDTH, HEIGHT = 256, 96
SPAN = 160 * 3 // 4
DV = (88 << 16) // SPAN
ROWS = SPAN + ((8 << 16) + DV - 1) // DV
STRIDE = 132  # r3d_int.h R3D_SKY_ROWS: whole words
assert ROWS <= STRIDE


def write_frames(output, name, raw):
    frame_size = WIDTH * HEIGHT
    if not raw or len(raw) % frame_size:
        raise ValueError(f"invalid sky section for {name}")
    print(f".global {name}\n{name}:", file=output)
    for base in range(0, len(raw), frame_size):
        for x in range(WIDTH):
            # r3d_draw_sky places texture row 88 on the horizon.
            samples = [raw[base + (((88 << 16) - (SPAN - y) * DV) >> 16) * WIDTH + x]
                       for y in range(ROWS)]
            samples += samples[-1:] * (STRIDE - ROWS)
            print(".byte " + ",".join(map(str, samples)), file=output)


def main():
    objcopy, art_object, bone_object, target = sys.argv[1:]
    with TemporaryDirectory() as tmp, Path(target).open("w") as output:
        print('.section .rodata.sky_strips,"a",%progbits\n.balign 4', file=output)
        for obj, section, label in ((art_object, "doomo_art_sky_pix", "gba_sky_strips"),
                                    (bone_object, "bone_sky_pixels", "gba_bone_sky_strip")):
            raw = Path(tmp) / section
            subprocess.run([objcopy, "-O", "binary", "-j", ".rodata." + section,
                            obj, str(raw)], check=True)
            write_frames(output, label, raw.read_bytes())


if __name__ == "__main__":
    main()
