#!/usr/bin/env python3
"""Real-pad, separate-process Hoof journey and physical flash recovery checks.

The runner never posts the original game's scene/state mutation commands.
Generated scripts, full logs, native-resolution PNGs and flash images remain
in --out so a failed checkpoint can be replayed and inspected independently.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parents[2]
FLASH_SIZE = 128 * 1024
BANKS = ((0, 0xA000), (0xA000, 0x16000))
NONE = 0xFFFFFFFF
BOOT = "wait 3\nsync on\nwait 3\n"
STATE = re.compile(
    r"Hoof: state gen=(\d+) actor=(\d+) flags=([0-9a-f]+) "
    r"x=(\d+) y=(\d+) survey=(\d+) archive=(\d+) stock=(\d+)")
RECORD = re.compile(
    r"Hoof: record site=(\d+) collector=(\d+) custodian=(\d+) analyst=(\d+)")
PACK = "press A\nexpect-log Hoof: kit ok\n"
AVENUE = """hold RIGHT 112
shot avenue
fps start
hold RIGHT 96
expect-fps 29 walk-east
expect-logic 29
fps start
hold UP 128
expect-fps 29 walk-north
expect-logic 29
"""
GRAVEL = """hold RIGHT 48
fps start
hold UP 80
expect-fps 29 gravel-north
expect-logic 29
shot gravel
fps start
hold RIGHT 160
expect-fps 29 gravel-east
expect-logic 29
hold UP 48
"""
COLLECT = """shot rim
press A
expect-log Hoof: edge ok
hold RIGHT 32
press A
expect-log Hoof: soil ok
hold DOWN 16
hold LEFT 16
press A
expect-log Hoof: collect ok
shot sample
"""
DELIVER = """hold DOWN 112
hold RIGHT 32
shot lab
press A
expect-log Hoof: deliver ok
"""
ANALYZE = """press A
expect-log Hoof: compare ok
press A
expect-log Hoof: seal ok
press A
expect-log Hoof: report ok
shot complete
"""


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def snapshots(log):
    states, records = STATE.findall(log), RECORD.findall(log)
    require(len(states) == len(records), "state/record logs must be paired")
    result = []
    for s, r in zip(states, records):
        values = [int(v, 16 if i == 2 else 10) for i, v in enumerate(s)]
        result.append(dict(zip(
            ("generation", "actor", "flags", "x", "y", "survey", "archive", "stock",
             "site", "collector", "custodian", "analyst"), values + list(map(int, r)))))
    return result


def expect(state, **wanted):
    for key, value in wanted.items():
        require(state[key] == value, f"{key}: expected {value}, got {state[key]}")


def physical_records(image):
    """Independently check both committed envelopes and their physical trailers."""
    require(len(image) == FLASH_SIZE, "flash must remain exactly 128 KiB")
    records = []
    allowed = set()
    for bank, (offset, length) in enumerate(BANKS):
        allowed.update(range(offset, offset + 512))
        allowed.update(range(offset + length - 12, offset + length))
        trailer = image[offset + length - 12:offset + length]
        if trailer == b"\xff" * 12:
            require(image[offset:offset + length] == b"\xff" * length,
                    "an unused bank must be fully erased")
            continue
        require(trailer == b"HFSV" + struct.pack("<II", 512, (~512) & NONE),
                "Hoof must commit its own 512-byte trailer")
        record = image[offset:offset + 512]
        require(record[:8] == b"HFS1HFW1", "slice must retain the embedded HFW1 format")
        require(zlib.crc32(record[:508]) == struct.unpack_from("<I", record, 508)[0],
                "physical record CRC must verify")
        records.append({"bank": bank, "offset": offset,
                        "generation": struct.unpack_from("<I", record, 8)[0],
                        "sha256": sha(record)})
    require(all(byte == 255 or i in allowed for i, byte in enumerate(image)),
            "writes must stay inside the two payloads and trailers")
    return sorted(records, key=lambda r: r["generation"])


class Journey:
    def __init__(self, args):
        self.args = args
        self.out = args.out.resolve()
        marker = self.out / ".hoof-test-output"
        require(not self.out.exists() or marker.exists() or not any(self.out.iterdir()),
                "choose an empty output directory or an earlier Hoof test output")
        self.out.mkdir(parents=True, exist_ok=True)
        marker.touch()
        self.runs = []

    def run(self, name, save, body, status=1, enter=True):
        folder = self.out / name
        folder.mkdir(exist_ok=True)
        script = BOOT + f"expect-log Hoof: title load={status}\nshot title\n"
        if enter:
            script += "press A\nwait 2\n"
        script += body
        script_path = folder / "input.txt"
        script_path.write_text(script, encoding="utf-8")
        log_path = folder / "run.log"
        with log_path.open("w", encoding="utf-8") as log_file:
            result = subprocess.run(
                [str(self.args.harness), str(self.args.rom), "--script", str(script_path),
                 "--save", str(save), "--shots", str(folder), "--scale", "1"],
                stdout=log_file, stderr=subprocess.STDOUT, timeout=180, check=False)
        log = log_path.read_text(encoding="utf-8", errors="replace")
        require(result.returncode == 0, f"{name}: emulator failed:\n{log[-8000:]}")
        require("harness: done" in log and ": OK" in log, f"{name}: incomplete runner log")
        states = snapshots(log)
        if enter:
            require(states, f"{name}: missing live game state")
        else:
            require(not states and "Hoof: enter" not in log, f"{name}: protected save entered play")
        run = {"name": name, "states": states, "flash_sha256": sha(save.read_bytes()),
               "stack_bytes": list(map(int, re.findall(r"stack high-water (\d+) bytes", log))),
               "timing": [line for line in log.splitlines() if line.startswith("harness: fps ")]}
        self.runs.append(run)
        print(f"Hoof GBA: {name} PASS", flush=True)
        return states

    def protected(self, name, image, status):
        path = self.out / (name + ".sav")
        path.write_bytes(image)
        self.run(name, path, "press A\npress START\nexpect-log Hoof: save rejected\n"
                 "press L\npress R\npress B\nshot protected\n", status, False)
        require(path.read_bytes() == image, f"{name}: protected flash was changed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, default=ROOT / "gba/build/hoof.gba")
    parser.add_argument("--harness", type=Path, default=ROOT / "gba/build/harness")
    parser.add_argument("--out", type=Path, default=ROOT / "gba/build/hoof-journey")
    args = parser.parse_args()
    args.rom, args.harness = args.rom.resolve(), args.harness.resolve()
    require(args.rom.is_file() and args.harness.is_file(), "build the Hoof ROM and harness first")
    header = args.rom.read_bytes()[0xA0:0xB0]
    require(header[:4] == b"HOOF" and header[12:] == b"BHFE", "wrong game cartridge")
    journey = Journey(args)
    path = journey.out / "journey.sav"
    erased = b"\xff" * FLASH_SIZE
    path.write_bytes(erased)
    cold = journey.run("fresh-no-autosave", path,
        "shot home\npress SELECT\nshot overview\npress B\npress B\n"
        "press SELECT\nshot home-again\npress B\nshot notebook\n", 0)
    require(len(cold) == 3 and cold[0] == cold[1] == cold[2],
            "opening the overview and returning must preserve coordinates and fieldwork")
    cold_shots = journey.out / "fresh-no-autosave"
    start_frame = (cold_shots / "home.png").read_bytes()
    require(start_frame == (cold_shots / "home-again.png").read_bytes(),
            "returning from the overview must restore the same field view")
    require(start_frame != (cold_shots / "overview.png").read_bytes(),
            "SELECT must display the overview")
    expect(cold[-1], generation=0, actor=0, flags=0, survey=0, archive=0, stock=0,
           collector=NONE, custodian=NONE, analyst=NONE)
    require(path.read_bytes() == erased, "entering the game must not auto-write flash")

    collected = journey.run("collect", path, "shot home\n" + PACK + AVENUE + COLLECT +
        "press A\nexpect-log Hoof: collect rejected\npress L\nexpect-log Hoof: switch rejected\n"
        "press B\nshot notebook\npress B\npress START\nexpect-log Hoof: save ok\n", 0)[-1]
    expect(collected, generation=1, actor=0, flags=0x0F, survey=60, archive=0, stock=8,
           site=3, collector=0, custodian=0, analyst=NONE)
    collect_image = path.read_bytes()
    (journey.out / "collected.sav").write_bytes(collect_image)
    require([r["generation"] for r in physical_records(collect_image)] == [1], "first generation")

    delivery = journey.run("restart-deliver", path, DELIVER +
        "press B\nshot notebook\npress B\npress START\nexpect-log Hoof: save ok\n")
    require(delivery[0] == collected, "collection restart must preserve exact state and position")
    delivered = delivery[-1]
    expect(delivered, generation=2, actor=0, flags=0x1F, survey=60, archive=20, stock=6,
           site=3, collector=0, custodian=NONE, analyst=NONE)
    delivered_image = path.read_bytes()
    (journey.out / "delivered.sav").write_bytes(delivered_image)
    require(delivered_image[:0xA000] == collect_image[:0xA000], "second save must preserve older bank")
    require([r["generation"] for r in physical_records(delivered_image)] == [1, 2], "two generations")

    handoff = journey.run("restart-handoff-complete", path,
        "hold LEFT 256\npress L\nexpect-log Hoof: switch ok\nshot second-resident\n"
        "hold RIGHT 256\n" + ANALYZE +
        "press START\nexpect-log Hoof: save ok\npress A\npress A\n"
        "expect-log Hoof: report rejected\npress B\nshot notebook\n")
    require(handoff[0] == delivered, "delivery restart must retain lab custody and shared research")
    completed = handoff[-1]
    expect(completed, generation=3, actor=1, flags=0xFF, survey=60, archive=80, stock=0,
           site=3, collector=0, custodian=NONE, analyst=1)
    completed_image = path.read_bytes()
    (journey.out / "completed.sav").write_bytes(completed_image)
    require(completed_image[0xA000:] == delivered_image[0xA000:], "third save must preserve older bank")
    records = physical_records(completed_image)
    require([r["generation"] for r in records] == [2, 3], "alternating generations")
    restart = journey.run("restart-complete", path, "press B\nshot notebook\n")
    require(restart[0] == completed, "completion restart must preserve exact state and active resident")
    require(path.read_bytes() == completed_image, "read-only restart must not touch flash")

    founder_path = journey.out / "founder.sav"
    founder_path.write_bytes(erased)
    founder = journey.run("founder-complete", founder_path, PACK + GRAVEL + COLLECT + DELIVER + ANALYZE +
                          "press START\nexpect-log Hoof: save ok\n", 0)[-1]
    expect(founder, generation=1, actor=0, flags=0xFF, survey=60, archive=80, stock=0,
           site=3, collector=0, custodian=NONE, analyst=0)
    founder_restart = journey.run("founder-restart", founder_path, "press B\nshot notebook\n")
    require(founder_restart[0] == founder, "founder can finish without succession")

    newest, older = records[-1]["offset"], records[0]["offset"]
    corrupted = bytearray(completed_image)
    corrupted[newest + 200] ^= 1
    recovery_path = journey.out / "recover-crc.sav"
    recovery_path.write_bytes(corrupted)
    recovery = journey.run("recover-crc", recovery_path, "press B\nshot notebook\n")
    require(recovery[0] == delivered, "bad newest CRC must recover the exact older checkpoint")
    require(recovery_path.read_bytes() == corrupted, "recovery load must be read-only")
    resaved = journey.run("recover-save", recovery_path, "press START\nexpect-log Hoof: save ok\n")[-1]
    expect(resaved, **dict(delivered, generation=3))
    recovered_image = recovery_path.read_bytes()
    older_length = dict(BANKS)[older]
    require(recovered_image[older:older + older_length] == completed_image[older:older + older_length],
            "recovered save must preserve its surviving bank")
    physical_records(recovered_image)

    torn = bytearray(completed_image)
    newest_length = dict(BANKS)[newest]
    torn[newest + newest_length - 12:newest + newest_length] = b"\xff" * 12
    torn_path = journey.out / "recover-trailer.sav"
    torn_path.write_bytes(torn)
    require(journey.run("recover-trailer", torn_path, "press B\nshot notebook\n")[0] == delivered,
            "interrupted trailer must recover the older generation")
    require(torn_path.read_bytes() == torn, "torn-trailer load must be read-only")

    both_bad = bytearray(completed_image)
    for offset, _ in BANKS:
        both_bad[offset + 508] ^= 1
    journey.protected("both-corrupt", both_bad, -1)
    partial = bytearray(erased)
    partial[0] = ord("H")
    journey.protected("first-write-torn", partial, -1)
    foreign = (ROOT / "gba/harness/fixtures/gba500_old.flash").read_bytes()
    require(len(foreign) == FLASH_SIZE and b"DMSV" in foreign, "missing original-game flash fixture")
    journey.protected("original-save-protected", foreign, -3)
    unknown = bytearray(erased)
    unknown[1024:1028] = b"OLD!"
    journey.protected("unknown-save-protected", unknown, -3)
    mixed = bytearray(completed_image)
    mixed[newest + newest_length - 12:newest + newest_length - 8] = b"DMSV"
    journey.protected("mixed-save-protected", mixed, -3)

    report = {"rom_sha256": sha(args.rom.read_bytes()), "processes": len(journey.runs),
              "payload_bytes": 512, "physical_flash_bytes": FLASH_SIZE,
              "completed_banks": records, "runs": journey.runs}
    (journey.out / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"Hoof GBA: {len(journey.runs)} real-pad processes passed; evidence: {journey.out}")


if __name__ == "__main__":
    try:
        main()
    except (AssertionError, OSError, subprocess.SubprocessError) as error:
        print(f"Hoof GBA FAIL: {error}", file=sys.stderr)
        sys.exit(1)
