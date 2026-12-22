#!/usr/bin/env python3
"""Play the pet's card sniffing (core/src/pet_extra.inc, ps1/src/cardsniff.c) in PCSX-Redux.

Slot 1 holds three saves: this game's, the sequel's and somebody else's. The
pet must find all three, and the card must come out byte for byte as it went
in.
"""
import argparse
import functools
import operator
import os
from pathlib import Path
import struct
import subprocess
import sys

HERE = Path(__file__).resolve().parent
BLOCK, SECTOR = 8192, 128
NAMES = (b"BASLUS-DOOMO0", b"BASLUS-HOOFA", b"BASLUS-00594GAME")
SCRIPT = """scene PET
wait 20
press A
wait 10
type "Mochi\\n"
wait 40
shot sniff_pet
press L
wait 60
shot sniff_first
press RIGHT
wait 30
shot sniff_second
press RIGHT
wait 30
shot sniff_third
press A
wait 10
shot sniff_favourite
press B
wait 10
fps pet
wait 60
fpsend pet
expect-fps 29 pet
press START
wait 20
"""


def card_image():
    raw = bytearray(16 * BLOCK)
    raw[:2] = b"MC"
    raw[127] = ord("M") ^ ord("C")
    raw[63 * SECTOR:64 * SECTOR] = raw[:SECTOR]
    for i in range(1, 36):
        raw[i * SECTOR + 8:i * SECTOR + 10] = b"\xff\xff"
        if i <= 15:
            raw[i * SECTOR] = raw[i * SECTOR + 127] = 0xa0
        else:
            raw[i * SECTOR:i * SECTOR + 4] = b"\xff" * 4
    for i, name in enumerate(NAMES, 1):
        entry = bytearray(SECTOR)
        struct.pack_into("<IIh", entry, 0, 0x51, BLOCK, -1)
        entry[10:10 + len(name)] = name
        entry[-1] = functools.reduce(operator.xor, entry[:-1])
        raw[i * SECTOR:(i + 1) * SECTOR] = entry
        raw[i * BLOCK:(i + 1) * BLOCK] = bytes(range(256)) * 32
    return bytes(raw)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--build", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--emu", default="/opt/ps1emu/pcsx-redux")
    p.add_argument("--bios", default="/opt/ps1emu/openbios.bin")
    a = p.parse_args()
    build, out = a.build.resolve(), a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    if any(out.iterdir()):
        p.error("--out must be empty")
    frames = out / "frames"             # run.py empties its output directory's old shots
    frames.mkdir()
    (frames / "pcsx.json").write_text("{}\n")
    script, card, before = out / "sniff.txt", out / "sniff.mcd", card_image()
    script.write_text(SCRIPT)
    card.write_bytes(before)
    subprocess.run([sys.executable, str(HERE / "run.py"), "--exe", str(build / "doomogachi.exe"),
                    "--cue", str(build / "doomogachi.cue"), "--map", str(build / "doomogachi.map"),
                    "--script", str(script), "--out", str(frames), "--card", str(card), "--keep-card",
                    "--emu", a.emu, "--bios", a.bios, "--timeout", "480",
                    "--expect", "memcard: sniffed 3 files"],
                   env=dict(os.environ, SDL_AUDIODRIVER="dummy", LIBGL_ALWAYS_SOFTWARE="1"), check=True)
    after = card.read_bytes()
    for i in range(16):
        if after[i * BLOCK:(i + 1) * BLOCK] != before[i * BLOCK:(i + 1) * BLOCK]:
            raise SystemExit(f"card block {i} changed")
    shots = [frames / f"sniff_{name}.png" for name in ("pet", "first", "second", "third", "favourite")]
    if len({shot.read_bytes() for shot in shots}) != len(shots):
        raise SystemExit("two of the sniffing pictures are the same")
    print("PS1 card sniffing: three saves found, card unchanged")


if __name__ == "__main__":
    main()
