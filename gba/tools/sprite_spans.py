#!/usr/bin/env python3
"""Bake the column edges of the world sprites compiled into this ROM (r3d.c spans_of).

One word a column: first opaque row, end of the last one, then the first row and the end of the longest run
without a hole (bytes, low to high). An empty column is 255, 0, 0, 0."""
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

FRAME = 12                                      # sizeof(DoomoArtFrame): w, h, pixels, uid


def section(objcopy, obj, name, tmp):
    raw = Path(tmp) / name
    subprocess.run([objcopy, "-O", "binary", "-j", ".rodata." + name, obj, str(raw)], check=True)
    return raw.read_bytes()


def column(rows):
    """(first, end, run first, run end) of one column's texels"""
    solid = [y for y, texel in enumerate(rows) if texel]
    if not solid:
        return 255, 0, 0, 0
    best, start = (0, 0), None
    for y, texel in enumerate(list(rows) + [0]):
        if texel and start is None:
            start = y
        elif not texel and start is not None:
            if y - start > best[1] - best[0]:
                best = (start, y)
            start = None
    return solid[0], solid[-1] + 1, *best


def main():
    objcopy, art_object, target = sys.argv[1:]
    with TemporaryDirectory() as tmp:
        # an object file's pixel pointers are still offsets into spr_pix
        frames = section(objcopy, art_object, "doomo_art_frames", tmp)
        pixels = section(objcopy, art_object, "spr_pix", tmp)
    if not frames or len(frames) % FRAME:
        raise ValueError("unexpected doomo_art_frames section")
    first, words = [], []
    for at in range(0, len(frames), FRAME):
        w, h, offset, _ = struct.unpack_from("<HHII", frames, at)
        if h > 254 or offset + w * h > len(pixels):
            raise ValueError(f"frame {at // FRAME} does not fit the span table")
        first.append(len(words))
        for x in range(w):
            a, b, c, d = column(pixels[offset + x:offset + w * h:w])
            words.append(a | b << 8 | c << 16 | d << 24)
    if len(words) > 65535:
        raise ValueError("too many sprite columns")
    with Path(target).open("w") as out:
        print('.section .rodata.sprite_spans,"a",%progbits\n.balign 4', file=out)
        print(".global gba_sprite_spans\ngba_sprite_spans:", file=out)
        for i in range(0, len(words), 8):
            print(".word " + ",".join(f"0x{v:08x}" for v in words[i:i + 8]), file=out)
        print(".global gba_sprite_span_first\ngba_sprite_span_first:", file=out)
        for i in range(0, len(first), 16):
            print(".hword " + ",".join(map(str, first[i:i + 16])), file=out)
        print(f".global gba_sprite_span_frames\n.set gba_sprite_span_frames, {len(first)}", file=out)


if __name__ == "__main__":
    main()
