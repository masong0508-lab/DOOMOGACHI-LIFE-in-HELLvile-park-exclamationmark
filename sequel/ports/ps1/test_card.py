#!/usr/bin/env python3
"""Boot the standalone disc in PCSX-Redux and exercise the field and physical card."""
import argparse
import functools
import operator
import os
from pathlib import Path
import struct
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "sequel/slice"))
from test_gba import PACK, AVENUE, COLLECT, DELIVER, ANALYZE, JULES_LAB_TO_PEG, WATCH_WEST, expect, snapshots

BLOCK = 8192
SECTOR = 128


def seed_card():
    """A formatted 15-block card with a synthetic first-game story file in block 1."""
    raw = bytearray(16 * BLOCK)
    raw[:2] = b"MC"
    raw[127] = ord("M") ^ ord("C")
    raw[63 * SECTOR:64 * SECTOR] = raw[:SECTOR]
    for i in range(1, 36):
        pos = i * SECTOR
        raw[pos + 8:pos + 10] = b"\xff\xff"
        if i <= 15:
            raw[pos] = raw[pos + 127] = 0xa0
        else:
            raw[pos:pos + 4] = b"\xff" * 4
    entry = bytearray(SECTOR)
    struct.pack_into("<IIh", entry, 0, 0x51, BLOCK, -1)
    entry[10:23] = b"BASLUS-DOOMO0"
    entry[-1] = functools.reduce(operator.xor, entry[:-1])
    raw[SECTOR:2 * SECTOR] = entry
    raw[BLOCK:2 * BLOCK] = bytes(range(256)) * 32
    return raw


def records(raw):
    found = {}
    for slot in range(1, 16):
        d = raw[slot * SECTOR:(slot + 1) * SECTOR]
        if d[0] != 0x51:
            continue
        name = d[10:30].split(b"\x00")[0].decode()
        if name == "BASLUS-DOOMO0":
            continue
        assert name in ("BASLUS-HOOFA", "BASLUS-HOOFB")
        assert struct.unpack_from("<Ih", d, 4) == (BLOCK, -1)
        data = raw[slot * BLOCK:(slot + 1) * BLOCK]
        assert data[:4] == b"SC\x11\x01" and data[384:400] == b"HOOF FIELD STUDY"
        wire = data[512:1024]
        assert wire[:8] == b"HFS1HFW1"
        assert zlib.crc32(wire[:508]) == struct.unpack_from("<I", wire, 508)[0]
        found[struct.unpack_from("<I", wire, 8)[0]] = slot
    return found


def route(text):
    # Use precisely the GBA movement/interaction route. Its timing counters
    # belong to the GBA harness; the Redux harness samples displayed VRAM.
    return "\n".join(line.replace("shot ", "dshot ", 1) if line.startswith("shot ") else line
                     for line in text.splitlines()
                     if not line.startswith(("expect-fps ", "expect-logic ")) and line != "fps start") + "\n"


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
    card = out / "field.mcd"
    initial = seed_card()
    card.write_bytes(initial)

    def boot(name, body, status=1, enter=True):
        folder = out / name
        folder.mkdir()
        # A private configuration with working defaults prevents emulators
        # prompting for a first-run setup or reusing somebody else's card.
        (folder / "pcsx.json").write_text("{}\n")
        script = out / (name + ".txt")
        script.write_text(f"wait 5\nexpect-log Hoof: title load={status}\ndshot title\n" +
                          ("press A\nwait 3\n" if enter else "") + route(body))
        subprocess.run([sys.executable, str(ROOT / "ps1/harness/run.py"),
                        "--cue", str(build / "hoof.cue"), "--map", str(build / "hoof.map"),
                        "--out", str(folder), "--script", str(script), "--card", str(card),
                        "--emu", a.emu, "--bios", a.bios],
                       env=dict(os.environ, SDL_AUDIODRIVER="dummy", LIBGL_ALWAYS_SOFTWARE="1"),
                       check=True)
        raw = card.read_bytes()
        assert len(raw) == 16 * BLOCK and raw[BLOCK:2 * BLOCK] == initial[BLOCK:2 * BLOCK]
        assert raw[SECTOR:2 * SECTOR] == initial[SECTOR:2 * SECTOR]
        return snapshots((folder / "tty.log").read_text(errors="replace"))

    save = "press START\nexpect-log Hoof: save ok\n"
    walk = AVENUE.replace("hold RIGHT 96", "fps avenue\nhold RIGHT 96\nfpsend avenue")
    field = ("dshot home\nfps home\nwait 90\nfpsend home\n"
             "press SELECT\ndshot overview\nfps overview\nwait 90\nfpsend overview\npress SELECT\n")
    practice = """press B
press L
press R
press SELECT
expect-log Hoof: line loop 2 / Choir
wait 75
press RIGHT
expect-log Hoof: line loop 2 / Riley
shot riley-rehearsal
press RIGHT
expect-log Hoof: line loop 2 / Jules
shot jules-rehearsal
press A
press B
press B
"""
    s1 = boot("collect", field + practice + PACK + walk + COLLECT + save, 0)[-1]
    expect(s1, generation=1, flags=15, actor=0, survey=60, collector=0)
    assert set(records(card.read_bytes())) == {1}
    assert (out / "collect/home.png").read_bytes() != (out / "collect/overview.png").read_bytes()
    s2 = boot("deliver", DELIVER + save)
    assert s2[0] == s1
    expect(s2[-1], generation=2, flags=31, actor=0, archive=20)
    assert set(records(card.read_bytes())) == {1, 2}
    s3 = boot("handoff", "hold LEFT 256\npress L\nexpect-log Hoof: switch ok\n"
              "dshot second-resident\nhold RIGHT 256\n" + ANALYZE + save)
    assert s3[0] == s2[-1]
    expect(s3[-1], generation=3, flags=255, actor=1, archive=80, analyst=1)
    complete = card.read_bytes()
    banks = records(complete)
    assert set(banks) == {2, 3}
    assert boot("resume", "press B\ndshot notebook\nfps notebook\nwait 90\nfpsend notebook\n")[0] == s3[-1]
    assert card.read_bytes() == complete
    (out / "completed.mcd").write_bytes(complete)

    damaged = bytearray(complete)
    damaged[banks[3] * BLOCK + 512 + 200] ^= 1
    card.write_bytes(damaged)
    assert boot("recover-crc", "press B\ndshot notebook\n")[0] == s2[-1]
    assert card.read_bytes() == damaged

    for name, committed in (("recover-allocation", 0), ("recover-title-sector", 128)):
        torn = bytearray(complete)
        start = banks[3] * BLOCK
        torn[start + committed:start + 1024] = bytes(1024 - committed)
        card.write_bytes(torn)
        fixed = boot(name, save)
        assert fixed[0] == s2[-1] and fixed[-1] == dict(s2[-1], generation=3)
        assert set(records(card.read_bytes())) == {2, 3}

    foreign = bytearray(complete)
    foreign[banks[3] * BLOCK + 384] ^= 1
    card.write_bytes(foreign)
    assert not boot("foreign", "press A\npress START\nexpect-log Hoof: save rejected\n"
                    "press B\ndshot protected\n", -3, False)
    assert card.read_bytes() == foreign
    damaged_dir = bytearray(initial)
    damaged_dir[3 * SECTOR + 127] ^= 1
    card.write_bytes(damaged_dir)
    boot("unreadable-directory", "press B\nexpect-log Hoof: guest fieldwork\npress A\n"
         "expect-log Hoof: kit ok\npress START\nexpect-log Hoof: save rejected\n", -2, False)
    assert card.read_bytes() == damaged_dir
    card.write_bytes(complete)
    old = banks[3] * BLOCK + 512
    assert complete[old + 460:old + 468] == b"HFX1\x01\x01\x01\x00"
    watch = JULES_LAB_TO_PEG + WATCH_WEST + (
        "expect-log Hoof: peg watch signed by Jules\nshot signed\npress B\n" + save)
    observed = boot("peg-watch", watch)[-1]
    expect(observed, generation=4, actor=1, flags=255, survey=60, archive=80, stock=0)
    signed = card.read_bytes()
    location = records(signed)[4] * BLOCK + 512
    assert signed[old:old + 512] == complete[old:old + 512]
    assert signed[location + 460:location + 468] == b"HFX2\x01\x01\x01\x02"
    assert signed[location + 468:location + 484] == complete[old + 468:old + 484]
    resumed = boot("reopen-peg-watch", "press A\nexpect-log Hoof: peg watch read by Jules\n"
                   "shot signed\npress RIGHT\npress A\nwait 103\nshot replayed\npress B\n" + save)
    assert resumed[0] == observed and resumed[-1] == dict(observed, generation=5)
    replay = out / "reopen-peg-watch"
    assert (replay / "signed.png").read_bytes() == (replay / "replayed.png").read_bytes()
    saved_again = card.read_bytes()
    new = records(saved_again)[5] * BLOCK + 512
    # Resaving advances HFW1's generation and its embedded world CRC.
    assert saved_again[new + 12:new + 432] == signed[location + 12:location + 432]
    assert zlib.crc32(saved_again[new + 4:new + 432]) == struct.unpack_from("<I", saved_again, new + 432)[0]
    assert saved_again[new + 436:new + 508] == signed[location + 436:location + 508]
    boot("peg-watch-song", "hold DOWN 112\nhold LEFT 224\npress B\npress L\npress DOWN\n"
         "press LEFT\nshot new-words\npress SELECT\nwait 48\nshot new-phrase\npress A\n" + save)
    sung = card.read_bytes()
    new_song = records(sung)[6] * BLOCK + 512
    assert sung[new_song + 460:new_song + 472] == saved_again[new + 460:new + 472]
    assert sung[new_song + 472] == 8
    assert sung[new_song + 473:new_song + 484] == saved_again[new + 473:new + 484]
    print("Hoof PS1: rehearsal, field route, signed peg watch, card recovery and guest play passed")


if __name__ == "__main__":
    main()
