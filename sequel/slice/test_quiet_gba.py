#!/usr/bin/env python3
"""Replay the post-bell chapter from the full GBA journey's rim-path.sav."""
import argparse
from pathlib import Path
import struct
import zlib

from test_gba import Journey, physical_records, read_rgb, require, timed_walk


SAVE = "press START\nexpect-log Hoof: save ok\n"


def latest(image):
    offset = physical_records(image)[-1]["offset"]
    return image[offset:offset + 512]


def quiet_journey(journey, source, older=None):
    old = latest(source)
    x, y = struct.unpack_from("<HH", old, 436)   # one walking step of slack
    require(old[460:464] == b"HFX8" and old[503] == 6 and old[492] == 4 and
            abs(x - 636) <= 4 and y == 736,
            "use rim-path.sav after bell-replay in the standard GBA journey")

    def checkpoint(path, stage):
        image = path.read_bytes()
        record = latest(image)
        proposer = old[40] + 1 if stage >= 3 else 0
        require(record[460:464] == (b"HFXQ" if stage else b"HFX8") and
                record[503] == (6 | stage << 3 | proposer << 6),
                f"stage {stage}: incorrect tag, proposer or bell state")
        require(record[464:503] == old[464:503] and record[504:508] == old[504:508],
                f"stage {stage}: changed a signature, route, score or cart receipt")
        return image

    path = journey.out / "quiet.sav"
    path.write_bytes(source)
    journey.run("quiet-leave", path, "hold DOWN 31\n" +
                timed_walk("RIGHT", 153, "market-lab") +
                "press R\nshot jar\npress B\n" + SAVE)
    checkpoint(path, 0)
    journey.run("quiet-accept", path,
                "press R\npress A\nexpect-log Hoof: quiet beat stage=1\n" + SAVE)
    mixed = checkpoint(path, 1)
    if older:
        older.protected("quiet-mixed", mixed, -3)
    journey.run("quiet-trace", path, "hold LEFT 31\n" +
                timed_walk("UP", 112, "lab-peg") +
                "press R\npress A\nshot retry\npress LEFT\npress LEFT\nshot trace\n"
                "press A\nexpect-log Hoof: quiet beat stage=2\nshot vote\n" + SAVE)
    vote = checkpoint(path, 2)
    # Both banks now carry HFXQ. A future chapter is foreign even when
    # an older valid bank exists. Impossible signatures are damaged.
    for name, mask, status in (("future", 7 << 3, -3), ("bad-signer", 3 << 6, -1)):
        damaged = bytearray(vote)
        banks = physical_records(vote)
        for bank in (banks[-1:] if status == -3 else banks):
            at = bank["offset"]
            damaged[at+503] |= mask
            struct.pack_into("<I", damaged, at+508, zlib.crc32(damaged[at:at+508]))
        journey.protected("quiet-" + name, bytes(damaged), status)

    for name, choice, route, stage in (
            ("kitchen", "", "hold DOWN 111\nhold LEFT 119\nhold UP 31\n", 3),
            ("room", "press RIGHT\n", "hold DOWN 111\nhold RIGHT 31\n", 4)):
        branch = journey.out / f"quiet-{name}.sav"
        branch.write_bytes(vote)
        journey.run(f"{name}-sign", branch, "press R\n" + choice +
                    f"shot plan\npress A\nexpect-log Hoof: quiet beat stage={stage}\n" + SAVE)
        checkpoint(branch, stage)
        journey.run(f"{name}-open", branch, route + "press R\nshot key\npress A\n" +
                    f"expect-log Hoof: quiet beat stage={stage+2}\nshot ending\n" + SAVE)
        sealed = checkpoint(branch, stage+2)
        journey.run(f"{name}-return", branch, "press R\nshot ending\npress B\n")
        require(sealed == branch.read_bytes(), "rereading the ending changed flash")
        require(read_rgb(journey.out / f"{name}-open/ending.png") ==
                read_rgb(journey.out / f"{name}-return/ending.png"),
                "the ending changed after a cold reboot")
        if older:
            older.protected(f"quiet-{name}-old", sealed, -3)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("rom", "harness", "save", "out"):
        parser.add_argument("--" + flag, type=Path, required=True)
    parser.add_argument("--older-rom", type=Path, help="HFX8-only ROM for downgrade checks")
    args = parser.parse_args()
    require(args.out.resolve() not in args.save.resolve().parents,
            "keep the source checkpoint outside the destination")
    source = args.save.read_bytes()
    journey = Journey(args)
    older = Journey(argparse.Namespace(rom=args.older_rom, harness=args.harness,
                                       out=args.out / "downgrade")) if args.older_rom else None
    quiet_journey(journey, source, older)
    require(source == args.save.read_bytes(), "source checkpoint changed")


if __name__ == "__main__":
    main()
