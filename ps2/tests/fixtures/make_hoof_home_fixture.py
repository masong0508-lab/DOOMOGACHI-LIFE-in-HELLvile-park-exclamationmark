#!/usr/bin/env python3
"""Extract an untouched portable checkpoint after a real mGBA home visit."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "sequel/slice"))
from test_gba import Journey, physical_records
from home_day_checks import check_home_cancel, home_snapshot, require

ROUTE = ("hold LEFT 136\nhold A 12\nexpect-log Hoof: home plans opened\n"
         "shot plans\npress B\npress START\nexpect-log Hoof: save ok\n")


def latest_wire(image):
    record = physical_records(image)[-1]
    return image[record["offset"]:record["offset"] + 512]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, required=True)
    parser.add_argument("--harness", type=Path, required=True)
    parser.add_argument("--relief-save", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--source-commit", required=True)
    args = parser.parse_args()
    args.rom, args.harness = args.rom.resolve(), args.harness.resolve()
    image = args.relief_save.read_bytes()
    before = latest_wire(image)
    require(home_snapshot(before)["day"] == 0 and before[489:492] == bytes((4, 2, 1)) and
            struct.unpack_from("<HH", before, 436) == (768, 864),
            "run the complete GBA journey first: relief.sav must be at the bandstand after filing")
    journey = Journey(args)
    save = journey.out / "home-day.sav"
    save.write_bytes(image)
    journey.run("home-day-fixture", save, ROUTE)
    wire = latest_wire(save.read_bytes())
    state = check_home_cancel(before, wire)
    require(state["day"] == 0 and struct.unpack_from("<HH", wire, 436) == (220, 864),
            "the controller route did not return home without spending a day")
    args.fixture.parent.mkdir(parents=True, exist_ok=True)
    args.fixture.write_bytes(wire)
    report = {"source_commit": args.source_commit,
              "rom_sha256": hashlib.sha256(args.rom.read_bytes()).hexdigest(),
              "relief_flash_sha256": hashlib.sha256(image).hexdigest(),
              "fixture_sha256": hashlib.sha256(wire).hexdigest(),
              "fixture_bytes": len(wire), "home": state,
              "position": list(struct.unpack_from("<HH", wire, 436)),
              "route": ROUTE.splitlines(),
              "extraction": "Newest valid HFS1 record, copied unchanged from physical GBA flash"}
    args.fixture.with_suffix(".json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
