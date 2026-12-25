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
from home_day_checks import (home_snapshot, home_events, check_home_cancel, check_home_care,
                             check_home_shop, check_shop_negative_controls, check_home_work,
                             check_work_routine, check_work_negative_controls, check_relief_no_day)
from district_plan_checks import (plan_route, restart_route, check_district_day,
                                  check_district_restart, PLAN_RESULTS)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "gba/tools"))
from visual_clarity import read_rgb
FLASH_SIZE = 128 * 1024
BANKS = ((0, 0xA000), (0xA000, 0x16000))
NONE = 0xFFFFFFFF
BOOT = "wait 3\nsync on\nwait 3\n"


def notebook_content_matches(older, newer):
    """Old cartridges lack only the new '< Household' header hint.

    Compare every pixel outside that exact 66x8 text cell, retaining the
    complete case file, actor, title, counters and existing footer checks.
    Physical saved state is separately compared byte-for-byte below.
    """
    if older[:3] != newer[:3] or older[:2] != (240, 160):
        return False
    bpp = older[2]
    for y, (a, b) in enumerate(zip(older[3], newer[3])):
        if 16 <= y < 24:
            if a[:8*bpp] != b[:8*bpp] or a[74*bpp:] != b[74*bpp:]:
                return False
        elif a != b:
            return False
    return True


def check_notebook_comparison():
    """Corrupting a counter or any boundary outside the hint must fail."""
    rows = [bytes(240*3) for _ in range(160)]
    original = (240, 160, 3, rows)
    require(notebook_content_matches(original, original), "identical notebook failed")
    for x, y, allowed in ((8, 16, True), (73, 23, True), (7, 16, False),
                          (74, 23, False), (8, 15, False), (8, 24, False),
                          (192, 107, False), (44, 121, False), (188, 8, False)):
        changed = list(rows)
        line = bytearray(changed[y]); line[x*3] = 1; changed[y] = bytes(line)
        require(notebook_content_matches(original, (240, 160, 3, changed)) == allowed,
                f"notebook compatibility comparison accepted wrong region at {x},{y}")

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
JULES_LAB_TO_PEG = "hold LEFT 34\nhold UP 112\n"
WATCH_WEST = """press A
shot first-look
wait 34
shot crossing
fps start
wait 28
shot east-lift
wait 34
expect-fps 29 observation
expect-logic 29 observation
press LEFT
shot west
press A
"""


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def home_preview_events(log):
    return [tuple(map(int, values)) for values in re.findall(
        r"Hoof: home preview result=(\d+) day=(\d+) funds=(\d+) food=(\d+)", log)]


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
               "timing": [line for line in log.splitlines() if line.startswith("harness: fps ")],
               "audio": [line for line in log.splitlines() if line.startswith("harness: audio ")],
               "shots": {p.name: sha(p.read_bytes()) for p in sorted(folder.glob("*.png"))}}
        self.runs.append(run)
        print(f"Hoof GBA: {name} PASS", flush=True)
        return states

    def protected(self, name, image, status):
        path = self.out / (name + ".sav")
        path.write_bytes(image)
        self.run(name, path, "press A\npress START\nexpect-log Hoof: save rejected\n"
                 "press L\npress R\npress B\nshot protected\n", status, False)
        require(path.read_bytes() == image, f"{name}: protected flash was changed")


def timed_walk(direction, ticks, name):
    # The release frame still consumes the last sampled direction.
    return (f"fps start\nhold {direction} {ticks - 1}\nexpect-fps 29 {name}\n"
            f"expect-logic 29 {name}\n")


def music_study(journey, erased):
    path = journey.out / "studio.sav"
    path.write_bytes(erased)
    # Edit the opening note and phrase, then swap Jules into the lead slot.
    edit = ("press B\npress L\nexpect-log Hoof: music open HOUSEHOLD STUDIO\n"
            "press RIGHT\npress DOWN\npress RIGHT\npress UP\npress UP\npress RIGHT\n"
            "shot edited-score\naudio-reset\npress A\nwait 1\nshot rehearsal-solo\n"
            "wait 60\nshot rehearsal-duet\nexpect-audio 100 rehearsal\npress A\n"
            "press START\nexpect-log Hoof: save ok\n")
    result = journey.run("edit-and-rehearse", path, edit, 0)
    expect(result[-1], actor=0, generation=1, flags=0)
    score = bytes([1,3,4,0, 1,1,2,3, 1,3,2,3, 2,3,1,0])
    require(path.read_bytes()[468:484] == score, "edited score must reach real flash")

    # Walk from home to the concert as the other resident, then to the lab.
    concert = ("press L\nexpect-log Hoof: switch ok\n" +
               timed_walk("RIGHT", 136, "jules-home-stage") +
               "shot bandstand-field\npress A\n"
               "expect-log Hoof: music open PARK BANDSTAND\naudio-reset\npress A\n"
               "wait 1\nshot concert-solo\nwait 60\nshot concert-duet\n"
               "wait 185\nexpect-log Hoof: bandstand performance complete\n"
               "expect-audio 100 concert\nshot concert-complete\npress B\nshot stage-return\n"
               "press B\nexpect-log Hoof: notebook\npress L\n"
               "expect-log Hoof: music open PARK BANDSTAND\npress B\nshot stage-notebook\npress B\n" +
               timed_walk("RIGHT", 120, "jules-stage-lab") +
               "press START\nexpect-log Hoof: save ok\n")
    result = journey.run("concert-handoff", path, concert)
    expect(result[-1], actor=1, generation=2, x=1248, y=864, flags=0)
    require(path.read_bytes()[BANKS[1][0]+468:BANKS[1][0]+484] == score,
            "resident handoff must preserve the complete score")
    prior = path.read_bytes()
    jukebox = ("press B\npress L\nexpect-log Hoof: music open PARK JUKEBOX\n"
               "audio-reset\npress A\nwait 1\nshot jukebox-solo\nwait 60\nshot jukebox-duet\n"
               "wait 190\nexpect-audio 100 jukebox\npress B\npress B\n")
    result = journey.run("jukebox-restart", path, jukebox)
    expect(result[0], actor=1, generation=2, x=1248, y=864)
    require(prior == path.read_bytes(), "jukebox playback must leave both banks intact")
    for name in ("edit-and-rehearse", "concert-handoff", "jukebox-restart"):
        log = (journey.out / name / "run.log").read_text()
        # Both singers' actual onsets are derived from the saved score and cast.
        require("music line=1 singers=1 notes=345,0" in log and
                "music line=2 singers=3 notes=436,347" in log,
                f"{name}: missing edited Jules solo or Jules/Riley duet")
    log = (journey.out / "jukebox-restart/run.log").read_text()
    require(log.count("music line=1 singers=1") == 2, "the jukebox must loop")


def pocket_loupe(journey, erased):
    """The GBA's own toy: a zoomed live view at full speed, and a star grain."""
    path = journey.out / "loupe.sav"
    path.write_bytes(erased)
    body = ("hold RIGHT 136\nhold DOWN 54\nwait 80\nshot field\n"
            "press L\nexpect-log Hoof: loupe opened\nshot zoom2\nfps start\nwait 60\n"
            "expect-fps 29 loupe\nexpect-logic 29 loupe\npress R\nhold DOWN 7\nshot glint\n"
            "wait 24\nexpect-log Hoof: loupe grain=4 found=1\nshot grain\npress R\nshot zoom4\n"
            "press L\nwait 2\nshot out\n")
    journey.run("pocket-loupe", path, body, 0)
    shots = journey.out / "pocket-loupe"
    field, *zooms = (shots / f"{name}.png" for name in ("field", "zoom2", "glint", "zoom4"))
    require(len({p.read_bytes() for p in (field, *zooms)}) == 4, "each zoom must be its own picture")
    require(path.read_bytes() == erased, "the loupe must leave flash erased")


def practice_line(journey, erased):
    path = journey.out / "line-practice.sav"
    path.write_bytes(erased)
    # Line II is a duet. Hold each focus past its next barline so the ROM
    # reports both audible notes at the same point in the arrangement.
    body = ("press B\npress L\npress R\nshot selected-line\npress SELECT\n"
            "expect-log Hoof: line loop 2 / Choir\naudio-reset\nwait 65\n"
            "expect-audio 100 choir\nshot choir\n")
    for direction, singer in (("RIGHT", "Riley"), ("RIGHT", "Jules"),
                              ("LEFT", "Riley"), ("LEFT", "Choir")):
        body += (f"press {direction}\nexpect-log Hoof: line loop 2 / {singer}\n"
                 f"audio-reset\nwait 62\nexpect-audio 100 {singer}\nshot focus-{singer}\n")
    body += ("press A\nshot stopped-line\npress A\nwait 62\n"
             "shot whole-score\npress B\npress B\n")
    journey.run("line-practice", path, body, 0)
    log = (journey.out / "line-practice/run.log").read_text()
    # The original harmony voicing returns after isolation, and whole-score
    # playback starts again at line I.
    parts = re.split(r"^Hoof: line loop 2 / (Choir|Riley|Jules)$", log, flags=re.M)
    require(parts[1::2] == ["Choir", "Riley", "Jules", "Riley", "Choir"],
            "the two directions must move through the audible parts")
    onsets = [re.findall(r"Hoof: music line=(\d+) singers=(\d+) notes=(\d+),(\d+)", part)
              for part in parts[2::2]]
    duet = ("2", "3", "438", "345")
    lead = ("2", "1", "438", "0")
    harmony = ("2", "2", "0", "345")
    for events, expected in zip(onsets[:-1], (duet, lead, harmony, lead)):
        require(set(events) == {expected}, "the loop must preserve each singer's line and pitch")
    require(onsets[-1] == [duet, ("1", "1", "260", "0"), duet],
            "the choir must return, and normal song playback must start again at line I")
    shots = journey.out / "line-practice"
    require((shots / "selected-line.png").read_bytes() == (shots / "stopped-line.png").read_bytes(),
            "stopping practice must restore the editor to the same passage")
    require(path.read_bytes() == erased, "rehearsal alone must leave flash erased")


def peg_watch(journey, founder_image, successor_image):
    for actor, name, image in ((0, "Riley", founder_image), (1, "Jules", successor_image)):
        path = journey.out / f"peg-{name.lower()}.sav"
        path.write_bytes(image)
        stem = f"peg-{name.lower()}"
        if actor:
            # Check the wrong inference, then leave without signing. A real
            # save at the peg lets a second boot begin the observation afresh.
            body = (JULES_LAB_TO_PEG + "shot field\npress A\n"
                    "press A\nshot listening\nwait 94\npress RIGHT\nshot east\n"
                    "press A\nshot retry\npress B\npress START\nexpect-log Hoof: save ok\n")
            state = journey.run(stem + "-retry", path, body)[-1]
            expect(state, actor=actor, flags=255, x=1120, y=416)
            unsigned = path.read_bytes()
            offset = physical_records(unsigned)[-1]["offset"]
            require(unsigned[offset+460:offset+468] == b"HFX1" + bytes([1, 1, 1, 0]),
                    "an early check, wrong guess and cancellation must leave the card unsigned")
            (journey.out / "at-south-peg.sav").write_bytes(unsigned)
            approach = ""
        else:
            approach = "hold LEFT 34\nhold UP 111\n"

        before = path.read_bytes()
        body = (approach + WATCH_WEST +
                f"expect-log Hoof: peg watch signed by {name}\nshot signed\n"
                "press B\npress START\nexpect-log Hoof: save ok\n")
        state = journey.run(stem + "-sign", path, body)[-1]
        expect(state, actor=actor, flags=255, x=1120, y=416, survey=60, archive=80, stock=0)
        signed = path.read_bytes()
        records = physical_records(signed)
        offset = records[-1]["offset"]
        older = records[0]["offset"]
        require(signed[offset+460:offset+468] == b"HFX2" + bytes([1, 1, 1, actor+1]),
                f"the physical card must carry {name}'s byline")
        require(signed[older:older+dict(BANKS)[older]] == before[older:older+dict(BANKS)[older]],
                "saving the sighting must preserve the preceding bank")
        body = (f"press A\nexpect-log Hoof: peg watch read by {name}\nshot reloaded\n"
                "press A\nwait 103\nshot replayed\npress B\n"
                "press B\npress A\nshot collection\npress B\n")
        if actor:
            body += ("hold DOWN 111\nhold LEFT 223\nshot signed-home-field\n"
                     "press L\nexpect-log Hoof: switch ok\nshot other-home-field\n"
                     "hold RIGHT 223\nhold UP 111\nshot other-peg-field\npress A\n"
                     "expect-log Hoof: second witness opened\nshot other-observer\n"
                     "press A\npress B\npress B\nshot other-collection\npress B\n")
        restored = journey.run(stem + "-restart", path, body)
        require(restored[0] == state and path.read_bytes() == signed,
                "revisiting the filed peg must restore state and leave the flash unchanged")
        log = (journey.out / (stem + "-restart/run.log")).read_text()
        require(log.count(f"Hoof: peg watch read by {name}") == 1
                and "peg watch signed by" not in log and "peg watch confirmed by" not in log,
                "replay and an unfinished second observation must retain the first byline")
        shots = journey.out / (stem + "-restart")
        card = (shots / "reloaded.png").read_bytes()
        require((shots / "replayed.png").read_bytes() == card,
                "replaying the first witness's card must retain the signed tracing")
        if actor:
            require((shots / "other-observer.png").read_bytes() != card,
                    "the second resident must observe before receiving a signed card")

    def toes(shot):
        _, _, bpp, rows = read_rgb(journey.out / "peg-jules-sign" / (shot + ".png"))
        return tuple(b"".join(row[x*bpp:(x+60)*bpp] for row in rows[26:90])
                     for x in (64, 124))

    resting, west, east = map(toes, ("first-look", "crossing", "east-lift"))
    require(west[0] != resting[0] and west[1] == resting[1] and
            east[1] != resting[1] and east[0] == resting[0],
            "the west half must move first, settle, and then the east half must move")

    def guide(shot, start, end):
        _, _, bpp, rows = read_rgb(journey.out / "peg-jules-restart" / (shot + ".png"))
        return b"".join(row[start*bpp:end*bpp] for row in rows[129:137])

    require(guide("signed-home-field", 5, 198) != guide("other-home-field", 5, 198)
            == guide("other-peg-field", 5, 198),
            "switching residents must replace the home handoff objective with the second observation")
    require(guide("signed-home-field", 208, 240) == guide("other-peg-field", 208, 240)
            != guide("other-home-field", 208, 240),
            "the witness compass must point to the peg and report arrival at the correct station")


def second_witness(journey):
    path = journey.out / "corroborated.sav"
    original = (journey.out / "peg-jules.sav").read_bytes()
    path.write_bytes(original)
    # Riley must make a separate observation. Early input, a wrong inference
    # and leaving the watch cannot borrow Jules's signature.
    body = ("hold DOWN 111\nhold LEFT 223\npress L\nexpect-log Hoof: switch ok\n"
            "hold RIGHT 223\nhold UP 111\npress A\n"
            "expect-log Hoof: second witness opened\npress LEFT\npress A\n"
            "shot early-choice\npress B\npress A\nwait 96\npress RIGHT\n"
            "press A\nshot wrong-choice\npress B\npress START\nexpect-log Hoof: save ok\n")
    state = journey.run("second-witness-retry", path, body)[-1]
    expect(state, actor=0, flags=255, x=1120, y=416, survey=60, archive=80, stock=0)
    unsigned = path.read_bytes()
    offset = physical_records(unsigned)[-1]["offset"]
    require(unsigned[offset+460:offset+468] == b"HFX2" + bytes([1, 1, 1, 2])
            and unsigned[offset+488:offset+492] == bytes(4),
            "an unfinished second observation must save only Jules's first signature")
    log = (journey.out / "second-witness-retry/run.log").read_text()
    require("peg watch confirmed by" not in log and "peg watch read by" not in log,
            "the second witness must neither confirm nor read a signed card prematurely")

    states = journey.run("second-witness-sign", path, WATCH_WEST +
        "expect-log Hoof: peg watch confirmed by Riley\nwait 76\nshot signed\n"
        "press B\npress START\nexpect-log Hoof: save ok\n")
    require(states[0] == state, "an unfinished second watch must survive a cold boot")
    state = states[-1]
    expect(state, actor=0, generation=states[0]["generation"]+1, flags=255,
           x=1120, y=416, survey=60, archive=80, stock=0)
    confirmed = path.read_bytes()
    records = physical_records(confirmed)
    offset, older = records[-1]["offset"], records[0]["offset"]
    require(confirmed[offset+460:offset+468] == b"HFX4" + bytes([1, 1, 1, 2])
            and confirmed[offset+488:offset+492] == bytes([1, 0, 0, 0]),
            "corroboration must write HFX4 while retaining the first witness")
    require(confirmed[older:older+dict(BANKS)[older]] == unsigned[older:older+dict(BANKS)[older]],
            "confirming the watch must preserve the preceding physical bank")

    body = ("press A\nexpect-log Hoof: peg watch read by Jules\nshot reloaded\n"
            "press A\nwait 103\nshot replayed\npress B\n"
            "press B\npress A\nshot collection\npress B\n"
            "hold DOWN 111\nhold LEFT 223\npress L\nexpect-log Hoof: switch ok\n"
            "hold RIGHT 223\nhold UP 111\npress A\nshot original-reader\npress B\n")
    states = journey.run("second-witness-restart", path, body)
    require(states[0] == state and path.read_bytes() == confirmed,
            "the corroborated tracing must reload without changing flash")
    log = (journey.out / "second-witness-restart/run.log").read_text()
    require(log.count("Hoof: peg watch read by Jules") == 2
            and "peg watch confirmed by" not in log and "second witness opened" not in log,
            "both residents must read the corroborated card without signing twice")
    shots = journey.out / "second-witness-restart"
    card = (shots / "reloaded.png").read_bytes()
    require(card == (journey.out / "second-witness-sign/signed.png").read_bytes()
            == (shots / "replayed.png").read_bytes() == (shots / "original-reader.png").read_bytes()
            and card != (journey.out / "peg-jules-restart/reloaded.png").read_bytes(),
            "the shared card must show both witnesses after replay, resident switch and reload")
    return confirmed


def relief_journey(journey, confirmed):
    path = journey.out / "relief.sav"
    path.write_bytes(confirmed)
    previous = confirmed
    previous_state = None
    offset = physical_records(confirmed)[-1]["offset"]
    first = confirmed[offset:offset+512]
    # HFS1 embeds HFW1 at 4; its HFH1 household starts 16 bytes later,
    # and household funds are the little-endian word at HFH1 offset 76.
    funds = struct.unpack_from("<I", first, 4+16+76)[0]

    def checkpoint(name, body, stage, courier, filer, actor, x):
        nonlocal previous, previous_state
        states = journey.run(name, path, body)
        if previous_state is not None:
            require(states[0] == previous_state, f"{name}: cold boot must restore the last checkpoint")
        image = path.read_bytes()
        before_records, records = physical_records(previous), physical_records(image)
        older, newest = records[0]["offset"], records[-1]["offset"]
        before_offset = before_records[-1]["offset"]
        before = previous[before_offset:before_offset+512]
        wire = image[newest:newest+512]
        paid = funds + (20 if stage == 4 else 0)
        require(older == before_offset and
                image[older:older+dict(BANKS)[older]] == previous[older:older+dict(BANKS)[older]],
                f"{name}: the last committed bank must remain recoverable")
        require(records[-1]["generation"] == before_records[-1]["generation"] + 1,
                f"{name}: exactly one manual save must advance the generation")
        require(wire[460:464] == (b"HFX5" if stage else b"HFX4") and
                wire[489:492] == bytes([stage, courier, filer]),
                f"{name}: the relief stage and both credits must reach physical flash")
        require(wire[464:489] == first[464:489],
                f"{name}: relief must preserve the field credits, first witness, full score and corroboration")
        require(struct.unpack_from("<I", wire, 4+16+76)[0] == paid,
                f"{name}: only filing the receipt may award the 20 household funds")
        expect(states[-1], generation=records[-1]["generation"], actor=actor,
               x=x, y=864, flags=255, survey=60, archive=80, stock=0,
               collector=0, custodian=NONE, analyst=1)
        log = (journey.out / name / "run.log").read_text()
        check_relief_no_day(before, wire, 20 if stage == 4 and before[489] != 4 else 0)
        require(not home_events(log), f"{name}: a story visit or cancelled Lab menu spent a household day")
        actions = [tuple(map(int, event)) for event in re.findall(
            r"^Hoof: relief stage=(\d+) courier=(\d+) filer=(\d+) funds=(\d+)$", log, re.M)]
        expected = [(stage, courier, filer, paid)] if before[489] != stage else []
        require(actions == expected, f"{name}: only the final A press may commit one relief action")
        if before[489] == stage:
            require(wire[12:432] == before[12:432],
                    f"{name}: reading or cancelling a scene must leave the embedded world unchanged")
        journey.runs[-1]["relief"] = {"stage": stage, "courier": courier, "filer": filer,
                                      "funds": paid, "first_witness": wire[467],
                                      "confirmed": wire[488]}
        previous, previous_state = image, states[-1]
        return states

    def scene(stage, actor, name):
        # Opening and reading the two pages are distinct from committing.
        return (f"press A\nexpect-log Hoof: relief scene stage={stage} page=0 actor={actor}\n"
                f"shot {name}-page-1\npress A\n"
                f"expect-log Hoof: relief scene stage={stage} page=1 actor={actor}\n"
                f"shot {name}-page-2\npress A\nexpect-log Hoof: relief stage={stage+1}\n")

    body = (timed_walk("DOWN", 112, "relief-peg-avenue") +
            timed_walk("RIGHT", 32, "relief-avenue-lab") +
            "shot lab\nhold A 12\nexpect-log Hoof: relief scene stage=0 page=0 actor=0\n"
            "shot cancel-page-1\npress B\nexpect-log Hoof: relief scene closed stage=0\n"
            "press B\npress RIGHT\nshot first-cancel-order\npress B\n"
            "hold A 12\nexpect-log Hoof: relief scene stage=0 page=0 actor=0\n"
            "hold A 12\nexpect-log Hoof: relief scene stage=0 page=1 actor=0\n"
            "shot cancel-page-2\npress START\nexpect-log Hoof: save ok\n"
            "press B\nexpect-log Hoof: relief scene closed stage=0\n"
            "press B\nshot second-cancel-order\npress B\n")
    states = checkpoint("relief-offer-cancel", body, 0, 0, 0, 0, 1248)
    expect(states[0], actor=0, x=1120, y=416)
    log = (journey.out / "relief-offer-cancel/run.log").read_text()
    pages = re.findall(r"^Hoof: relief scene stage=(\d+) page=(\d+) actor=(\d+)$", log, re.M)
    require(pages == [("0", "0", "0"), ("0", "0", "0"), ("0", "1", "0")],
            "holding A must open or advance one page without auto-accepting the order")
    require((journey.out / "relief-offer-cancel/first-cancel-order.png").read_bytes() ==
            (journey.out / "relief-offer-cancel/second-cancel-order.png").read_bytes(),
            "cancelling either page and saving mid-scene must leave the order unaccepted")

    checkpoint("relief-accept", scene(0, 0, "accept") +
               "press B\npress RIGHT\nshot order\npress B\npress START\nexpect-log Hoof: save ok\n",
               1, 0, 0, 0, 1248)
    checkpoint("relief-pack", "press B\npress RIGHT\nshot restored-order\npress B\n" +
               timed_walk("LEFT", 256, "relief-lab-home") +
               "press L\nexpect-log Hoof: switch ok\n" + scene(1, 1, "pack") +
               "press L\nexpect-log Hoof: switch rejected: Deliver the linens before switching.\n"
               "press B\nshot order\npress B\npress START\nexpect-log Hoof: save ok\n",
               2, 2, 0, 1, 224)

    body = ("press B\npress RIGHT\nshot restored-order\npress B\npress L\n"
            "expect-log Hoof: switch rejected: Deliver the linens before switching.\n" +
            timed_walk("RIGHT", 136, "relief-home-bandstand") +
            "press B\npress L\nexpect-log Hoof: music open PARK BANDSTAND\n"
            "shot courier-studio\npress B\npress B\nwait 76\nshot field-before\n"
            "press SELECT\npress SELECT\nshot map-before\npress SELECT\n" + scene(2, 1, "deliver") +
            "wait 76\nshot field-after\npress SELECT\npress SELECT\nshot map-after\npress SELECT\n"
            "press B\nshot order\npress B\npress START\nexpect-log Hoof: save ok\n")
    checkpoint("relief-deliver", body, 3, 2, 0, 1, 768)
    for view in ("field", "map"):
        before = read_rgb(journey.out / "relief-deliver" / (view + "-before.png"))
        after = read_rgb(journey.out / "relief-deliver" / (view + "-after.png"))
        require(before[:3] == after[:3] and before[3][15:124] != after[3][15:124],
                f"delivering supplies must visibly change the shelter in the {view} viewport")

    checkpoint("relief-file", "press B\npress RIGHT\nshot restored-order\npress B\n" +
               timed_walk("LEFT", 136, "relief-bandstand-home") +
               "press L\nexpect-log Hoof: switch ok\n" +
               timed_walk("RIGHT", 256, "relief-home-lab") + scene(3, 0, "file") +
               "hold A 12\nwait 1\nexpect-log Hoof: home plans opened day=0 actor=0\n"
               "shot completed-lab-work-plans\npress B\n"
               "press B\nshot order\npress B\npress START\nexpect-log Hoof: save ok\n",
               4, 2, 1, 0, 1248)

    body = ("press B\npress RIGHT\nshot restored-order\npress B\n"
            "hold A 12\nwait 1\nexpect-log Hoof: home plans opened day=0 actor=0\n"
            "shot completed-lab-work-plans\npress B\n" +
            timed_walk("LEFT", 120, "relief-lab-bandstand") +
            "press R\nexpect-log Hoof: relief scene stage=4 page=0 actor=0\nshot epilogue-page-1\n"
            "press A\nexpect-log Hoof: relief scene stage=4 page=1 actor=0\nshot epilogue-page-2\n"
            "press A\npress R\npress B\nexpect-log Hoof: relief scene closed stage=4\n"
            "press A\nexpect-log Hoof: music open PARK BANDSTAND\n"
            "audio-reset\npress A\nwait 62\nexpect-audio 100 shelter-concert\n"
            "press B\npress START\nexpect-log Hoof: save ok\n")
    checkpoint("relief-epilogue", body, 4, 2, 1, 0, 768)

    states = journey.run("relief-final-restart", path,
        "press B\npress RIGHT\nshot order\npress B\n"
        "press R\nexpect-log Hoof: relief scene stage=4 page=0 actor=0\nshot epilogue-page-1\n"
        "press A\nexpect-log Hoof: relief scene stage=4 page=1 actor=0\nshot epilogue-page-2\n"
        "press B\nexpect-log Hoof: relief scene closed stage=4\n"
        "press A\nexpect-log Hoof: music open PARK BANDSTAND\npress B\n")
    require(states[0] == previous_state and path.read_bytes() == previous,
            "the filed receipt, courier and filer must survive a read-only cold boot")
    for earlier, later in (("accept", "pack"), ("pack", "deliver"),
                           ("deliver", "file"), ("file", "epilogue")):
        require((journey.out / ("relief-" + earlier) / "order.png").read_bytes() ==
                (journey.out / ("relief-" + later) / "restored-order.png").read_bytes(),
                f"the {earlier} relief checklist and signatures must render identically after reload")
    for name in ("accept", "pack", "deliver", "file", "epilogue"):
        shots = journey.out / ("relief-" + name)
        require((shots / (name + "-page-1.png")).read_bytes() !=
                (shots / (name + "-page-2.png")).read_bytes(),
                f"the {name} scene must display two different story pages")
    for page in (1, 2):
        shot = f"epilogue-page-{page}.png"
        require((journey.out / "relief-epilogue" / shot).read_bytes() ==
                (journey.out / "relief-final-restart" / shot).read_bytes(),
                "the completed shelter note must reopen after a cold boot")


def home_day_journey(journey, filed):
    """A real controller visit after relief, with exact household wire checks."""
    path = journey.out / "home-day.sav"
    path.write_bytes(filed)

    def record(image):
        offset = physical_records(image)[-1]["offset"]
        return image[offset:offset + 512]

    def household(wire):
        # HFS1 -> HFW1 -> HFH1. Read the documented little-endian layout,
        # independently of the game model.
        at = 4 + 16
        return {"day": struct.unpack_from("<I", wire, at + 72)[0],
                "funds": struct.unpack_from("<I", wire, at + 76)[0],
                "food": struct.unpack_from("<H", wire, at + 80)[0],
                "people": [wire[at + 88 + 16*i:at + 104 + 16*i] for i in range(2)]}

    first = record(filed)
    initial = household(first)
    require(first[489] == 4, "home-day journey needs the filed relief checkpoint")
    body = (timed_walk("LEFT", 136, "home-day-bandstand-home") +
            "hold A 12\nexpect-log Hoof: home plans opened\nshot plans\npress B\n"
            "press A\npress UP\nshot tomorrow\npress A\n"
            "press START\nexpect-log Hoof: save ok\n")
    journey.run("home-day-cancel", path, body)
    (journey.out / "home-day-zero.sav").write_bytes(path.read_bytes())
    cancelled = record(path.read_bytes())
    saved = household(cancelled)
    require((saved["day"], saved["funds"], saved["food"]) ==
            (initial["day"], initial["funds"], initial["food"]),
            "opening, B and Maybe tomorrow must not spend a day or resources")
    require("Hoof: home day plan=" not in (journey.out / "home-day-cancel/run.log").read_text(),
            "holding the opening button cannot confirm the plan")

    body = ("press A\nexpect-log Hoof: home plans opened\nshot plans\n"
            "hold A 12\nexpect-log Hoof: home day plan=supper\nshot supper\n"
            "hold A 12\npress START\nexpect-log Hoof: save ok\n")
    journey.run("home-day-supper", path, body)
    supper_image = path.read_bytes()
    supper_wire = record(supper_image)
    supper = household(supper_wire)
    log = (journey.out / "home-day-supper/run.log").read_text()
    events = re.findall(r"Hoof: home day plan=supper day=(\d+) food=(\d+) serial=(\d+) kitchen=(\d+)", log)
    require(len(events) == 1, "one press may commit one supper, never repeat on the result screen")
    kitchen = int(events[0][3])
    require(saved["day"] == 0 and kitchen == 1,
            "the fixed founders' first supper must include the day-one kitchen return")
    require(supper["day"] == saved["day"] + 1 and supper["funds"] == saved["funds"] and
            supper["food"] == min(99, saved["food"] - 2 + 2*kitchen),
            "supper must spend exactly one real day and two food; kitchen returns are bounded")
    for i, (before, after) in enumerate(zip(saved["people"], supper["people"])):
        require(after[9] == min(100, max(0, before[9]-12)+35) and
                after[10] == max(0, before[10]-14) and
                after[11] == min(100, max(0, before[11]-8)+25) and after[13] == 5 and
                struct.unpack_from("<I", after, 4)[0] == 1-i,
                "both real residents must eat and record reciprocal social activities")
    require(supper_wire[460:492] == cancelled[460:492] and supper_wire[492:508] == bytes(16),
            "home days preserve HFX5, all relief/music credits and the reserved checkpoint tail")

    body = ("press A\nexpect-log Hoof: home plans opened\nshot restored-plans\npress B\n"
            "press R\nexpect-log Hoof: rest ok\npress B\nshot routine-notebook\npress B\n"
            "press START\nexpect-log Hoof: save ok\n")
    journey.run("home-day-routine", path, body)
    routine_image = path.read_bytes()
    routine = household(record(routine_image))
    require(routine["day"] == supper["day"] + 1, "ordinary R Rest must still advance one home day")
    journey.run("home-day-restart", path,
                "press A\nexpect-log Hoof: home plans opened\nshot plans\npress B\n"
                "press B\nshot saved-needs\npress B\n")
    require(path.read_bytes() == routine_image,
            "reading plans after cold boot must not repeat supper, a day or a kitchen return")


def home_care_journey(journey, routine_image):
    """Choose real recovery after work leaves supper's adults too tired."""
    path = journey.out / "home-care.sav"
    path.write_bytes(routine_image)

    def record(image):
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    before = record(routine_image)
    initial = home_snapshot(before)
    require(initial["day"] == 2 and all(p["energy"] < 50 for p in initial["people"]),
            "care route must start after supper and work, with tired residents")
    body = ("press A\npress DOWN\npress DOWN\nshot care-plan\npress B\n"
            "press A\npress DOWN\npress DOWN\npress DOWN\nshot care-cancel\npress A\n"
            "press START\nexpect-log Hoof: save ok\n")
    journey.run("home-care-cancel", path, body)
    cancelled = record(path.read_bytes())
    check_home_cancel(before, cancelled)
    require(not home_events((journey.out / "home-care-cancel/run.log").read_text()),
            "reading or cancelling care spent a day")

    body = ("press A\nhold A 12\nwait 1\nshot tired-supper-refused\n"
            "press A\npress DOWN\npress DOWN\nshot recovery-plan\n"
            "press START\nexpect-log Hoof: save ok\nshot plan-saved\n"
            "hold A 12\nexpect-log Hoof: home day plan=care\nshot care-unsaved\n"
            "press START\nexpect-log Hoof: save ok\nshot care-saved\n"
            "hold A 12\npress B\nshot cared-notebook\npress B\n")
    journey.run("home-care-day", path, body)
    care_image = path.read_bytes()
    cared = record(care_image)
    events = home_events((journey.out / "home-care-day/run.log").read_text())
    require(len(events) == 1 and events[0][0] == "care", "tired supper or held care confirmation advanced another day")
    state = check_home_care(cancelled, cared, events[0][-1])
    require(events[0][1:4] == (state["day"], state["food"], state["serial"]),
            "care's result log differs from the actual saved household")

    journey.run("home-care-restart", path,
                "press A\npress DOWN\npress DOWN\nshot restored-care-plan\npress B\n"
                "press B\nshot restored-needs\npress B\n")
    require(path.read_bytes() == care_image, "reading a cold-boot care day rewrote the flash")
    journey.run("home-care-resave", path, "press START\nexpect-log Hoof: save ok\n")
    restored = record(path.read_bytes())
    require(home_snapshot(restored) == dict(state, generation=state["generation"] + 1),
            "cold-boot live RAM did not retain the saved care day and actual needs")
    require(restored[436:508] == cared[436:508], "cold-boot care changed field or story progress")
    (journey.out / "home-care-state.json").write_text(json.dumps({
        "before": initial, "cared": state, "restored": home_snapshot(restored),
        "kitchen_return": events[0][-1], "payload_bytes": len(cared)}, indent=2) + "\n")


def home_shop_journey(journey, care_image):
    """Plan provisions explicitly, retain real costs through a cold save."""
    path = journey.out / "home-shop.sav"
    path.write_bytes(care_image)

    def record(image):
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    before = record(care_image)
    body = ("press A\nhold RIGHT A 12\nshot pantry-chord\npress B\n"
            "press A\npress RIGHT\npress DOWN\nshot pantry-cancel\nhold A 12\n"
            "press START\nexpect-log Hoof: save ok\n")
    journey.run("home-shop-cancel", path, body)
    cancelled = record(path.read_bytes())
    check_home_cancel(before, cancelled)
    require(not home_events((journey.out / "home-shop-cancel/run.log").read_text()),
            "page/confirm chord, held buttons or pantry cancellation spent a day")
    body = ("press A\nhold RIGHT 12\nshot pantry\n"
            "fps start\nwait 60\nexpect-fps 29 home-pantry-plan\nexpect-logic 29 home-pantry-plan\n"
            "press LEFT\nshot home-plans\npress RIGHT\n"
            "press START\nexpect-log Hoof: save ok\nshot pantry-saved\n"
            "hold A 12\nexpect-log Hoof: home day plan=shop\nshot shop-unsaved\n"
            "fps start\nwait 60\nexpect-fps 29 home-pantry-result\nexpect-logic 29 home-pantry-result\n"
            "press START\nexpect-log Hoof: save ok\nshot shop-saved\n"
            "hold A 12\nwait 80\npress B\nshot shop-needs\npress B\n")
    journey.run("home-shop-day", path, body)
    bought_image = path.read_bytes()
    bought = record(bought_image)
    events = home_events((journey.out / "home-shop-day/run.log").read_text())
    require(len(events) == 1 and events[0][0] == "shop", "held controls repeated a shopping day")
    state = check_home_shop(cancelled, bought, events[0][-1])
    require(events[0][1:4] == (state["day"], state["food"], state["serial"]),
            "shopping log and physical flash disagree")
    negatives = check_shop_negative_controls(cancelled, bought)
    journey.run("home-shop-restart", path,
                "press A\npress RIGHT\nshot restored-pantry\npress B\n"
                "press B\nshot restored-needs\npress B\n")
    require(path.read_bytes() == bought_image, "reading restored provisions auto-wrote the flash")
    require((journey.out / "home-shop-day/shop-needs.png").read_bytes() ==
            (journey.out / "home-shop-restart/restored-needs.png").read_bytes(),
            "displayed shopping needs changed after cold boot")
    journey.run("home-shop-resave", path, "press START\nexpect-log Hoof: save ok\n")
    restored = record(path.read_bytes())
    require(home_snapshot(restored) == dict(state, generation=state["generation"] + 1) and
            restored[436:508] == bought[436:508],
            "cold-boot live RAM lost provisions, charged again, or changed story credits")
    (journey.out / "home-shop-state.json").write_text(json.dumps({
        "before": home_snapshot(before), "cancelled": home_snapshot(cancelled),
        "bought": state, "restored": home_snapshot(restored),
        "kitchen_return": events[0][-1], "negative_controls": negatives,
        "payload_bytes": len(bought)}, indent=2) + "\n")


def gba_district_route(plan, align_home=False):
    # As in timed_walk, the release frame consumes the last sampled direction.
    # Shared PS1/DC holds count movement ticks; mGBA needs N-1 held ticks.
    def movement(match):
        ticks = int(match.group(2))
        require(ticks > 1, "GBA district movement needs at least two ticks")
        return f"hold {match.group(1)} {ticks - 1}"

    body = re.sub(r"^hold (LEFT|RIGHT|UP|DOWN) (\d+)$", movement,
                  plan_route(plan), flags=re.M)
    # The GBA's earned home saves are at x224. Walk three ticks left and
    # two right to the shared route's x220 while the actor stays at home.
    # A hold of zero defaults to one, so it cannot express a one-tick step.
    return ("hold LEFT 2\nhold RIGHT 1\n" if align_home else "") + body


def district_plans_journey(journey, zero_image, practiced_image):
    """Visit the market/work desk and continue an earned trained household."""
    summary = {}

    def record(image):
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    for branch, image, plans in (("market", zero_image, ("bulk", "shift")),
                                  ("household", practiced_image, ("learn", "personal", "outing"))):
        path = journey.out / f"district-{branch}.sav"
        path.write_bytes(image)
        before = record(image)
        require(struct.unpack_from("<HH", before, 436) == (224, 864) and
                struct.unpack_from("<I", before, 40)[0] == (1 if branch == "household" else 0),
                f"{branch}: district routes require their earned GBA home checkpoint")
        for plan in plans:
            body = gba_district_route(plan, plan == plans[0]).replace(f"shot {plan}-result\n", f"shot {plan}-result\n"
                f"fps start\nwait 60\nexpect-fps 29 district-{plan}\nexpect-logic 29 district-{plan}\n")
            name = f"district-{plan}"
            journey.run(name, path, body)
            after = record(path.read_bytes())
            state = check_district_day(before, after, plan)
            log = (journey.out / name / "run.log").read_text()
            events = home_events(log)
            require(len(events) == 1 and events[0][:4] == (plan, state["day"], state["food"], state["serial"]),
                    f"{plan}: held controls, preview or cancellation repeated a day")
            require(home_preview_events(log) == [(PLAN_RESULTS[plan], state["day"], state["funds"], state["food"])],
                    f"{plan}: preview disagrees with the real completed workday")
            require((journey.out / name / f"{plan}-plan.png").read_bytes() ==
                    (journey.out / name / f"{plan}-preview-returned.png").read_bytes(),
                    f"{plan}: preview did not return to the same choice")
            summary[plan] = state
            before = after
        plan = plans[-1]
        name = f"district-{branch}-restart"
        journey.run(name, path, restart_route(plan))
        summary[name] = check_district_restart(before, record(path.read_bytes()))
        require(not home_events((journey.out / name / "run.log").read_text()),
                "cold restart repeated a district day")
        require((journey.out / f"district-{plan}" / f"{plan}-household.png").read_bytes() ==
                (journey.out / name / f"{plan}-restored-household.png").read_bytes(),
                "the district household view changed after cold restart")
    (journey.out / "district-plans-state.json").write_text(json.dumps(summary, indent=2) + "\n")


TOWN_DESK_DAYS = (
    # desk, route from the last stop (movement ticks), menu downs, plan
    ("chapel", "hold RIGHT 464\nhold DOWN 272\nhold RIGHT 128\nhold UP 96\n", 0, "soup"),
    ("ferry", "hold DOWN 112\nhold LEFT 344\n", 0, "shift"),
)


def town_desks_journey(journey, zero_image):
    """Walk out to St Cuddles for a bowl, then down to the ferry for a shift."""
    path = journey.out / "town-desks.sav"
    path.write_bytes(zero_image)

    def record():
        image = path.read_bytes()
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    summary = {}
    for desk, route, downs, plan in TOWN_DESK_DAYS:
        before = record()
        walk = re.sub(r"^hold (LEFT|RIGHT|UP|DOWN) (\d+)$",
                      lambda m: f"hold {m.group(1)} {int(m.group(2)) - 1}", route, flags=re.M)
        body = (walk + f"shot {desk}-front\npress A\n" + "press DOWN\n" * downs +
                f"shot {desk}-desk\npress SELECT\nexpect-log Hoof: home preview result=\nshot {desk}-preview\n"
                f"press A\nshot {desk}-returned\nfps start\nwait 60\nexpect-fps 29 {desk}-desk\n"
                f"hold A 12\nwait 1\nexpect-log Hoof: home day plan={plan}\nshot {desk}-result\n"
                "press START\nexpect-log Hoof: save ok\npress B\n")
        name = f"town-{desk}"
        journey.run(name, path, body)
        after = record()
        old, new = home_snapshot(before), home_snapshot(after)
        x, y = struct.unpack_from("<HH", after, 436)
        log = (journey.out / name / "run.log").read_text()
        events, previews = home_events(log), home_preview_events(log)
        require(len(events) == 1 and len(previews) == 1 and events[0][0] == plan and
                new["day"] == old["day"] + 1 and previews[0][1:] == (new["day"], new["funds"], new["food"]),
                f"{desk}: the preview, the day and the save disagree: {previews} {events} {new}")
        rider, mate = new["people"]
        wage = 8 + mate["wage_skill"] // 20
        fee = -5 if plan == "soup" else 8 + rider["wage_skill"] // 20
        require(new["funds"] in (old["funds"] + wage + fee, old["funds"] + wage + fee + 6 * (plan == "shift")),
                f"{desk}: the fee or wage is wrong: {old['funds']} -> {new['funds']}")
        require(rider["action"] == (2 if plan == "soup" else 6) and rider["flags"] == 6,
                f"{desk}: Riley did not spend the day at the desk")
        require((journey.out / name / f"{desk}-desk.png").read_bytes() ==
                (journey.out / name / f"{desk}-returned.png").read_bytes(),
                f"{desk}: the preview did not return to the same choice")
        summary[desk] = {"x": x, "y": y, "day": new["day"], "funds": new["funds"], "food": new["food"]}
    require(summary["ferry"]["y"] > 1152 and summary["chapel"]["x"] > 1536, "the desks are out of the park")
    (journey.out / "town-desks-state.json").write_text(json.dumps(summary, indent=2) + "\n")


def gallery_rivals(journey, home):
    path = journey.out / "rivals.sav"
    path.write_bytes(home)
    # Exercise a held edit, then switch pages and poses during painting.
    # Measure visible frames separately from logic ticks and verify every
    # cell fills after we stop. A responsive grid of placeholders must fail.
    journey.run("creator-cadence", path,
                "press B\npress UP\npress START\npress UP\nfps start\nhold RIGHT 160\n"
                "expect-fps 28 species-repeat\nexpect-logic 29\npress START\npress START\nfps start\n" +
                "press R\nwait 8\npress SELECT\nwait 8\n" * 7 +
                "expect-fps 28 gallery-turn\nexpect-logic 29\npress B\npress SELECT\nfps start\n"
                "hold LEFT 144\nexpect-fps 28 face-repeat\nexpect-logic 29\n")
    journey.run("parts-gallery", path,
                "press B\npress UP\npress START\npress UP\npress START\npress START\nwait 34\nshot species\n"
                "press SELECT\nwait 24\nshot rear\npress SELECT\nwait 34\nshot faces\npress RIGHT\npress A\n"
                "press R\npress R\npress START\npress START\npress R\nwait 34\nshot eyes\npress B\n"
                "press A\npress B\npress START\nexpect-log Hoof: save ok\n")
    for shot in ("species", "rear", "faces", "eyes"):
        _, _, bpp, rows = read_rgb(journey.out / "parts-gallery" / (shot + ".png"))
        for cell in range(8):
            x, y = 5 + cell % 4 * 58, 16 + cell // 4 * 60
            inks = {bytes(row[k:k + bpp]) for row in rows[y+6:y+55]
                    for k in range((x+3)*bpp, (x+54)*bpp, bpp)}
            require(len(inks) > 8, f"{shot}: unfinished thumbnail {cell}")
    bank = physical_records(path.read_bytes())[-1]["offset"]
    original = path.read_bytes()[bank + 140:bank + 268]
    require(original[:5] == b"Riley" and any(original[17:64]), "gallery choice should reach the field")
    journey.run("pass-the-pad", path,
                "press B\npress SELECT\npress SELECT\nshot match\npress A\nhold UP 25\nwait 1200\n"
                "shot handoff\npress A\nhold UP 15\nhold LEFT 11\nhold UP 15\nwait 1200\n"
                "shot winner\npress START\nexpect-log Hoof: save ok\n")
    bank = physical_records(path.read_bytes())[-1]["offset"]
    both = path.read_bytes()[bank + 140:bank + 268]
    scores = tuple(struct.unpack_from("<H", both, off)[0] for off in (11, 75))
    require(scores == (100, 220), f"expected two independent game records, saw {scores}")
    require(original[17:64] == both[17:64], "match changed the first player's appearance")
    states = journey.run("rivals-restart", path, "press B\npress SELECT\nshot records\n")
    require(states[0]["actor"] == 0, "passing the pad switched the campaign actor")


def park_games(journey, home):
    """Drive the games through pad transitions. Start from an older household."""
    path = journey.out / "park-games.sav"
    path.write_bytes(home)

    def profiles():
        image = path.read_bytes()
        offset = physical_records(image)[-1]["offset"]
        require(image[offset + 441] == ord("P"), "expected both player records")
        return image[offset + 140:offset + 268]

    # Reach each gate on foot. At a rail stay grounded until contact, then
    # jump. A grounded player must never be allowed through the next gate.
    route = "press B\npress SELECT\nshot lobby\npress A\n"
    for index, lane in enumerate((0, -11, 0, 17, 11, -7, -16, -11, 16)):
        if lane:
            route += f"hold {'LEFT' if lane < 0 else 'RIGHT'} {abs(lane)}\nwait 3\n"
        route += "hold UP 20\n"
        if index % 3 == 2:
            route += "press A\nwait 5\n"
        route += f"shot gate-{index + 1}\n"
    finish = "shot result\npress START\nexpect-log Hoof: save ok\n"
    journey.run("ribbon", path, route + "expect-log hits=9\n" + finish)
    first = profiles()
    require(struct.unpack_from("<H", first, 11)[0] >= 800 and not any(first[64:]),
            "the ribbon should belong to the runner alone")

    journey.run("create-player", path,
                "press B\npress UP\npress START\nexpect-log Hoof: character workshop\n"
                "press RIGHT\npress R\npress A\npress RIGHT\npress A\npress RIGHT\npress A\n"
                "press START\npress UP\npress RIGHT\npress SELECT\nshot face\n" +
                "press R\npress RIGHT\n" * 15 +
                "press START\npress DOWN\npress DOWN\npress A\npress SELECT\nwait 8\nshot walk\n"
                "press A\nexpect-log Hoof: character applied ABC\npress B\npress START\nexpect-log Hoof: save ok\n")
    created = profiles()
    require(created[:3] == b"ABC" and created[11:17] == first[11:17] and any(created[17:64]),
            "player identity, deep parts and earned record must coexist")

    journey.run("second-player", path,
                "press L\npress B\npress UP\npress START\npress RIGHT\npress R\npress A\npress START\n"
                "press R\npress RIGHT\npress A\npress B\npress START\nexpect-log Hoof: save ok\n")
    both = profiles()
    require(both[:64] == created[:64] and both[64:66] == b"A\0" and any(both[81:]),
            "editing the other player must leave the runner intact")

    for game, moves in enumerate(("hold RIGHT 10\nhold UP 9\npress A\nwait 8\n", "wait 51\nhold RIGHT 10\n"), 1):
        journey.run(f"arcade-{game}", path,
                    "press B\npress SELECT\n" + "press RIGHT\n" * game +
                    "press A\nwait 5\n" + moves +
                    "shot playing\npress B\nshot paused\npress A\nwait 1208\n" + finish)
        updated = profiles()
        require(updated[:64] == created[:64] and updated[81:] == both[81:] and
                struct.unpack_from("<H", updated, 75 + 2 * game)[0] >= 100,
                "each event needs a separate personal best without changing the look")
    journey.run("park-games-restart", path, "press B\npress SELECT\nshot scores\n"
                "press B\npress B\npress L\nhold RIGHT 8\nshot trail\npress START\nexpect-log Hoof: save ok\n")
    require(profiles() == updated, "switching players after a restart must preserve both records")


def wardrobe_journey(journey, home):
    path = journey.out / "wardrobe.sav"
    path.write_bytes(home)
    journey.run("wardrobe-fit", path,
                "press B\npress UP\nshot before\npress RIGHT\npress UP\npress R\nshot visor-side\n"
                "press A\npress B\nwait 8\nshot wearing\npress START\nexpect-log Hoof: save ok\n")
    bank = physical_records(path.read_bytes())[-1]["offset"]
    wire = path.read_bytes()[bank:bank+512]
    actor = struct.unpack_from("<I",wire,40)[0]
    require(wire[441]==ord("W") and wire[442+actor]==5 and wire[443-actor]==0,
            "the other resident's outfit changed or the chosen dyes were lost")
    journey.run("wardrobe-restart", path,
                "shot restored\npress B\npress UP\npress R\nshot visor-restored\npress B\n")
    first = journey.out / "wardrobe-fit"
    second = journey.out / "wardrobe-restart"
    require((first/"wearing.png").read_bytes()==(second/"restored.png").read_bytes(),
            "resident or porch sprite changed across a cold boot")
    journey.run("wardrobe-style", path,
                "press B\npress UP\npress SELECT\npress SELECT\nshot overalls\n"
                "press A\npress B\nwait 8\nshot market\npress START\nexpect-log Hoof: save ok\n")
    bank = physical_records(path.read_bytes())[-1]["offset"]
    wire = path.read_bytes()[bank:bank+512]
    require(wire[441]==ord("F") and wire[442+actor]==37 and wire[443-actor]==0,
            "style change lost the hat, dye or other resident")
    journey.run("wardrobe-style-restart", path,
                "shot restored\npress B\npress UP\npress SELECT\npress B\npress B\nwait 8\nshot cancelled\n")
    wearing = (journey.out/"wardrobe-style"/"market.png").read_bytes()
    require(wearing != (first/"wearing.png").read_bytes(), "the new style never reached the field")
    for shot in ("restored", "cancelled"):
        require(wearing == (journey.out/"wardrobe-style-restart"/f"{shot}.png").read_bytes(),
                f"field style changed after {shot}")


def rim_path_journey(journey, home):
    """Carry the shelter decision over three cartridge boots using both residents."""
    path = journey.out / "rim-path.sav"
    path.write_bytes(home)

    def wire():
        flash = path.read_bytes()
        offset = physical_records(flash)[-1]["offset"]
        return flash[offset:offset + 512]

    start = wire()
    who = struct.unpack_from("<I", start, 40)[0] + 1
    save = "press START\nexpect-log Hoof: save ok\n"
    visit = "press L\npress A\n"
    journey.run("rim-baseline", path,
                "hold RIGHT 255\npress L\nshot commission\npress B\n" + visit +
                "expect-log Hoof: route plates step=1 stage=1\n"
                "hold LEFT 15\nhold UP 127\n" + visit + "hold LEFT 31\n" + visit + save)
    first = wire()
    require(first[460:464] == b"HFX6" and first[492:499] == bytes([1, who, who, 0, 0, 0, 0])
            and first[464:492] == start[464:492], "first plates must preserve custody and both bylines")
    journey.run("rim-return", path,
                "hold DOWN 127\nhold LEFT 207\npress L\nexpect-log Hoof: switch ok\n"
                "press A\npress A\npress B\nhold RIGHT 207\nhold UP 127\n" +
                visit + "hold RIGHT 31\n" + visit + "hold DOWN 127\nhold RIGHT 15\n"
                "press L\nshot overlay\npress A\npress LEFT\npress A\n"
                "expect-log Hoof: route plates step=7 stage=2\nhold LEFT 119\n"
                "press L\npress RIGHT\npress A\nexpect-log Hoof: route plates step=8 stage=4\n" + save)
    posted = wire()
    require(posted[492:499] == bytes([4, who, who, 3-who, 3-who, 3-who, 3-who])
            and home_snapshot(posted)["day"] == home_snapshot(start)["day"]+1
            and posted[464:492] == start[464:492], "posted road map lost day, route or credit")
    journey.run("rim-restart", path,
                "press L\nshot shelter-board\npress A\npress B\npress RIGHT\npress DOWN\n"
                "shot signed-plates\npress B\n" + save)
    expected = home_snapshot(posted)
    expected["generation"] += 1
    require(wire()[436:508] == posted[436:508] and home_snapshot(wire()) == expected,
            "reading the shelter board after cold boot changed the case or spent a day")

    # Continue from the map that just survived a reboot. The porter writes
    # the last voiced phrase from this household's actual bandstand score.
    journey.run("night-call-concert", path,
                "hold LEFT 31\nhold UP 31\npress L\nshot porter\npress A\n"
                "expect-log Hoof: night call requested\nhold DOWN 31\nhold RIGHT 31\n"
                "press A\npress A\nwait 335\nexpect-log Hoof: night call copied\npress B\n" + save)
    scored = wire()
    line = max(i for i in range(4) if posted[476+i])
    phrase = posted[472+line]
    require(scored[460:464] == b"HFX7" and scored[464:503] == posted[464:503] and
            scored[503:508] == bytes([2,phrase,posted[468+line],3-who,0]),
            "full concert failed to record the score and the resident who called it")
    keys = ["UP", "RIGHT", "DOWN", "LEFT"]
    answer = "".join(f"press {keys[(i-phrase)%4]}\n" for i in (1,3,0,2))
    journey.run("night-call-escort", path,
                "hold LEFT 135\npress L\nexpect-log Hoof: switch ok\nhold RIGHT 103\nhold UP 31\n"
                "press L\npress A\nwait 61\nshot cue-slip\n" + answer +
                "expect-log Hoof: night cart dispatched\npress B\nhold DOWN 31\n" + save)
    rolling = wire()
    require(rolling[503:508] == bytes([3,phrase,posted[468+line],3-who,who]),
            "cart did not keep both signatures across the change of residents")
    journey.run("night-call-arrival", path,
                "hold RIGHT 31\nshot cart-at-shelter\npress R\npress A\nexpect-log Hoof: night cart received\n"
                "shot receipt\npress B\n" + save)
    delivered = wire()
    require(delivered[503] == 4 and delivered[464:503] == posted[464:503] and
            delivered[504:508] == rolling[504:508], "unloading lost a route, singer or escort")

    # Old HFX7 delivery into a two-resident shift, with a cold restart at
    # each landing. No more concerts, route filings or day actions required.
    journey.run("bell-market", path,
                "hold LEFT 31\nhold UP 31\npress L\npress R\nshot porter\n"
                "press RIGHT\npress A\nshot retry\npress LEFT\npress A\n"
                "expect-log Hoof: lane requested\npress B\nshot market-post\n" + save)
    waiting = wire()
    require(waiting[460:464] == b"HFX8" and waiting[503] == 5 and
            waiting[464:503] == delivered[464:503] and waiting[504:508] == delivered[504:508],
            "requesting the lane changed the signed slip or route")
    journey.run("bell-watch", path,
                "hold DOWN 31\nhold LEFT 103\npress L\nexpect-log Hoof: switch ok\n"
                "hold RIGHT 135\npress R\npress RIGHT\npress A\nshot occupied\n"
                "wait 96\nshot clear\npress A\nexpect-log Hoof: bend cleared\n"
                "wait 43\nshot crossing\npress B\nwait 8\nshot two-flags\n" + save)
    cleared = wire()
    require(cleared[460:503] == waiting[460:503] and cleared[503] == 6 and
            cleared[504:508] == waiting[504:508] and struct.unpack_from("<I", cleared, 40)[0]+1 == 3-who,
            "the second bell did not retain the two roles across a restart")
    journey.run("bell-replay", path,
                "press R\npress A\nwait 94\nshot crossing\npress B\n"
                "hold LEFT 31\nhold UP 31\npress L\npress A\nwait 75\nshot reply\npress B\n" + save)
    require(wire()[460:508] == cleared[460:508], "replaying the crossing changed the delivery")


def surveyor_journey(journey, trained_image):
    """Play the unlocked Park Lab job from Jules's earned practice checkpoint."""
    path = journey.out / "surveyor.sav"
    path.write_bytes(trained_image)

    def latest():
        flash = path.read_bytes()
        offset = physical_records(flash)[-1]["offset"]
        return flash[offset:offset + 512]

    trained = latest()
    start = home_snapshot(trained)
    require(start["day"] == 1 and struct.unpack_from("<I", trained, 40)[0] == 1 and
            [p["wage_skill"] for p in start["people"]] == [20, 40],
            "surveyor journey needs Jules's earned promotion")
    # Recover at home, then walk the avenue from x224 to the lab at x1248.
    journey.run("surveyor-map", path,
                "press A\npress R\npress A\nexpect-log Hoof: home day plan=personal\npress B\n"
                "hold RIGHT 255\npress A\npress RIGHT\npress DOWN\npress SELECT\n"
                "expect-log Hoof: home preview result=18\nshot mapping-preview\npress B\n"
                "hold A 12\nexpect-log Hoof: home day plan=map\nshot mapping-receipt\n"
                "press START\nexpect-log Hoof: save ok\npress B\nwait 80\n"
                "press B\npress LEFT\nshot household-ranks\n")
    mapped = latest()
    after = home_snapshot(mapped)
    log = (journey.out / "surveyor-map/run.log").read_text()
    # Leaving home records a presence change between the two workday events.
    require(home_events(log) == [("personal", 2, 7, start["serial"] + 1, 0),
                                  ("map", 3, 7, start["serial"] + 3, 0)] and
            home_preview_events(log) == [(18, 3, after["funds"], after["food"])] and
            after["day"] == 3 and after["serial"] == start["serial"] + 3 and
            after["funds"] == start["funds"] + 9 + 13 and
            [p["wage_skill"] for p in after["people"]] == [20, 45] and
            struct.unpack_from("<I", mapped, 40)[0] == 1 and
            struct.unpack_from("<HH", mapped, 436) == (1248, 864) and
            after["people"][1]["action"] == 6 and mapped[440:508] == trained[440:508],
            "mapping must pay Jules once, preserve Riley's rank and retain field credits")
    journey.run("surveyor-restart", path, restart_route("surveyor"))
    check_district_restart(mapped, latest())
    require(not home_events((journey.out / "surveyor-restart/run.log").read_text()) and
            (journey.out / "surveyor-map/household-ranks.png").read_bytes() ==
            (journey.out / "surveyor-restart/surveyor-restored-household.png").read_bytes(),
            "the household ranks or completed workday changed after cold boot")


def home_shop_compat(journey, old_rom):
    """Prove an actual earlier cartridge can read and resave SHOP history."""
    old_rom = old_rom.resolve()
    require(old_rom.is_file(), "old compatibility cartridge is missing")
    path = journey.out / "home-shop-compat.sav"
    path.write_bytes((journey.out / "home-shop.sav").read_bytes())

    def record(image):
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    before = record(path.read_bytes())
    before_state = home_snapshot(before)
    require(any(p["action"] == 3 for p in before_state["people"]),
            "compatibility requires actual recorded SHOP history")
    candidate = journey.args.rom
    try:
        journey.args.rom = old_rom
        journey.run("home-shop-old-reader", path,
                    "press B\nshot old-needs\npress B\npress A\nshot old-plans\npress B\n"
                    "press START\nexpect-log Hoof: save ok\n")
    finally:
        journey.args.rom = candidate
    older = record(path.read_bytes())
    require(home_snapshot(older) == dict(before_state, generation=before_state["generation"] + 1) and
            older[12:432] == before[12:432] and older[436:508] == before[436:508],
            "earlier cartridge lost SHOP state, needs, resources or story credits")
    journey.run("home-shop-old-resave-reload", path,
                "press A\npress RIGHT\nshot pantry-after-old-save\npress B\n"
                "press B\nshot reloaded-needs\npress B\npress START\nexpect-log Hoof: save ok\n")
    restored = record(path.read_bytes())
    require(home_snapshot(restored) == dict(before_state, generation=before_state["generation"] + 2) and
            restored[12:432] == before[12:432] and restored[436:508] == before[436:508],
            "candidate did not retain the earlier cartridge's live resave")
    require(notebook_content_matches(read_rgb(journey.out / "home-shop-old-reader/old-needs.png"),
            read_rgb(journey.out / "home-shop-old-resave-reload/reloaded-needs.png")),
            "old and new cartridge disagree on the displayed shopping needs")
    (journey.out / "home-shop-compat.json").write_text(json.dumps({
        "old_rom_sha256": sha(old_rom.read_bytes()), "candidate_rom_sha256": sha(candidate.read_bytes()),
        "before": before_state, "older_live_resave": home_snapshot(older),
        "candidate_live_resave": home_snapshot(restored), "payload_bytes": len(restored)}, indent=2) + "\n")


def home_work_journey(journey, source_image):
    """Branch the earned day-zero card; never patch needs or story progress."""
    path = journey.out / "home-work.sav"
    path.write_bytes(source_image)

    def record(image):
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    source = record(source_image)
    require(home_snapshot(source)["day"] == 0, "work practice needs the earned day-zero checkpoint")
    body = ("press L\nexpect-log Hoof: switch ok\npress A\nhold LEFT RIGHT A 12\n"
            "shot work-chord\npress B\npress A\npress LEFT\npress UP\nshot work-cancel\n"
            "hold A 12\nwait 1\npress A\npress LEFT\nshot work-preview-plan\npress SELECT\n"
            "expect-log Hoof: home preview result=8\nshot work-preview-readonly\n"
            "press B\nshot work-preview-returned\npress SELECT\n"
            "expect-log Hoof: home preview result=8\nshot work-preview-save\n"
            "press START\nexpect-log Hoof: save ok\nshot work-preview-saved\n")
    journey.run("home-work-cancel", path, body)
    cancelled = record(path.read_bytes())
    check_home_cancel(source, cancelled)
    require(not home_events((journey.out / "home-work-cancel/run.log").read_text()),
            "work page/confirm chord, held buttons or cancellation spent a day")
    body = ("press A\nhold LEFT 12\nshot work-plan\n"
            "fps start\nwait 60\nexpect-fps 29 home-work-plan\nexpect-logic 29 home-work-plan\n"
            "press SELECT\nexpect-log Hoof: home preview result=8\nshot work-preview\n"
            "fps start\nwait 60\nexpect-fps 29 home-work-preview\nexpect-logic 29 home-work-preview\n"
            "press A\nshot work-preview-returned\n"
            "press RIGHT\nshot work-home-plans\npress LEFT\n"
            "press START\nexpect-log Hoof: save ok\nshot work-plan-saved\n"
            "hold A 12\nexpect-log Hoof: home day plan=practice\nshot work-unsaved\n"
            "fps start\nwait 60\nexpect-fps 29 home-work-result\nexpect-logic 29 home-work-result\n"
            "press START\nexpect-log Hoof: save ok\nshot work-saved\n"
            "hold A 12\nwait 80\npress B\nshot work-needs\n"
            "press LEFT\nshot work-household\n"
            "fps start\nwait 60\nexpect-fps 29 household-notebook\nexpect-logic 29 household-notebook\n"
            "press LEFT\nshot work-needs-returned\npress B\n")
    journey.run("home-work-day", path, body)
    practiced_image = path.read_bytes()
    (journey.out / "home-work-practiced.sav").write_bytes(practiced_image)
    practiced = record(practiced_image)
    events = home_events((journey.out / "home-work-day/run.log").read_text())
    require(len(events) == 1 and events[0][0] == "practice", "held practice confirmation repeated a day")
    state = check_home_work(cancelled, practiced, events[0][-1])
    require(events[0][1:4] == (state["day"], state["food"], state["serial"]),
            "practice log differs from the physical flash")
    expected_preview = (8, state["day"], state["funds"], state["food"])
    read_previews = home_preview_events((journey.out / "home-work-cancel/run.log").read_text())
    practice_previews = home_preview_events((journey.out / "home-work-day/run.log").read_text())
    require(read_previews == [expected_preview, expected_preview] and practice_previews == [expected_preview],
            "read-only previews must match the later real day, funds and food without spending them")
    for name, plan, preview in (("home-work-cancel", "work-preview-plan", "work-preview-readonly"),
                                ("home-work-day", "work-plan", "work-preview")):
        shots = journey.out / name
        require((shots / f"{plan}.png").read_bytes() == (shots / "work-preview-returned.png").read_bytes(),
                "leaving a preview must restore the same selected work plan")
        require((shots / f"{plan}.png").read_bytes() != (shots / f"{preview}.png").read_bytes(),
                "preview input did not display a separate plan preview")
    journey.run("home-work-restart", path,
                "press A\npress LEFT\nshot work-restored-plan\npress B\n"
                "press B\nshot work-restored-needs\npress LEFT\nshot work-restored-household\n"
                "press LEFT\npress B\n"
                "press START\nexpect-log Hoof: save ok\n")
    restored = record(path.read_bytes())
    require(home_snapshot(restored) == dict(state, generation=state["generation"] + 1) and
            restored[12:432] == practiced[12:432] and restored[436:508] == practiced[436:508],
            "cold-boot live save lost practiced skill, needs or credits, or charged again")
    require((journey.out / "home-work-day/work-needs.png").read_bytes() ==
            (journey.out / "home-work-restart/work-restored-needs.png").read_bytes(),
            "practice needs display changed after cold boot")
    require((journey.out / "home-work-day/work-needs.png").read_bytes() ==
            (journey.out / "home-work-day/work-needs-returned.png").read_bytes(),
            "household overview did not return to the same case file")
    require((journey.out / "home-work-day/work-household.png").read_bytes() ==
            (journey.out / "home-work-restart/work-restored-household.png").read_bytes(),
            "household overview changed after cold restart")
    require((journey.out / "home-work-day/work-household.png").read_bytes() !=
            (journey.out / "home-work-day/work-needs.png").read_bytes(),
            "Left did not open a distinct household overview")
    body = ("press A\npress DOWN\nshot work-routine-plan\nhold A 12\n"
            "expect-log Hoof: home day plan=routine\nshot work-wages\nhold A 12\n"
            "wait 80\npress B\nshot work-wage-needs\npress B\n"
            "press START\nexpect-log Hoof: save ok\n")
    journey.run("home-work-wages", path, body)
    paid = record(path.read_bytes())
    paid_state = check_work_routine(restored, paid)
    paid_events = home_events((journey.out / "home-work-wages/run.log").read_text())
    require(paid_events == [("routine", 2, 8, paid_state["serial"], 0)],
            "held routine repeated the training, wages or kitchen return")
    negatives = check_work_negative_controls(cancelled, practiced, paid)
    journey.run("home-work-wages-restart", path,
                "press B\nshot work-wage-restored-needs\npress B\n"
                "press START\nexpect-log Hoof: save ok\n")
    final = record(path.read_bytes())
    require(home_snapshot(final) == dict(paid_state, generation=paid_state["generation"] + 1) and
            final[12:432] == paid[12:432] and final[436:508] == paid[436:508],
            "cold-boot live save changed the later paid workday")
    require((journey.out / "home-work-wages/work-wage-needs.png").read_bytes() ==
            (journey.out / "home-work-wages-restart/work-wage-restored-needs.png").read_bytes(),
            "later paid needs display changed after cold boot")
    (journey.out / "home-work-state.json").write_text(json.dumps({
        "source_file": "home-day-zero.sav", "source_flash_sha256": sha(source_image),
        "source_payload_sha256": sha(source), "source": home_snapshot(source),
        "cancelled": home_snapshot(cancelled), "practiced": state, "restored": home_snapshot(restored),
        "read_previews": read_previews, "practice_previews": practice_previews,
        "paid": paid_state, "paid_restored": home_snapshot(final),
        "negative_controls": negatives, "payload_bytes": len(final)}, indent=2) + "\n")


def home_work_compat(journey, old_rom):
    """An actual old cartridge reads/resaves practiced skill and pays its wage."""
    path = journey.out / "home-work-compat.sav"
    path.write_bytes((journey.out / "home-work-practiced.sav").read_bytes())

    def record(image):
        at = physical_records(image)[-1]["offset"]
        return image[at:at + 512]

    before = record(path.read_bytes())
    state = home_snapshot(before)
    require(state["day"] == 1 and state["people"][1]["action"] == 7 and
            state["people"][1]["wage_skill"] == 40, "old reader needs the actual practiced checkpoint")
    candidate = journey.args.rom
    try:
        journey.args.rom = old_rom.resolve()
        journey.run("home-work-old-reader", path,
                    "press B\nshot old-work-needs\npress B\npress START\nexpect-log Hoof: save ok\n")
    finally:
        journey.args.rom = candidate
    older = record(path.read_bytes())
    require(home_snapshot(older) == dict(state, generation=state["generation"] + 1) and
            older[12:432] == before[12:432] and older[436:508] == before[436:508],
            "old cartridge lost practiced skill, study history, needs or credits")
    journey.run("home-work-old-resave-reload", path,
                "press A\npress LEFT\nshot work-after-old-save\npress B\n"
                "press B\nshot reloaded-work-needs\npress B\npress START\nexpect-log Hoof: save ok\n")
    restored = record(path.read_bytes())
    require(home_snapshot(restored) == dict(state, generation=state["generation"] + 2) and
            restored[12:432] == before[12:432] and restored[436:508] == before[436:508],
            "candidate did not retain old cartridge's practiced live resave")
    require(notebook_content_matches(read_rgb(journey.out / "home-work-old-reader/old-work-needs.png"),
            read_rgb(journey.out / "home-work-old-resave-reload/reloaded-work-needs.png")),
            "old and candidate cartridge disagree on restored practiced needs")
    try:
        journey.args.rom = old_rom.resolve()
        journey.run("home-work-old-wages", path,
                    "press R\nexpect-log Hoof: rest ok\npress B\nshot old-work-wages\npress B\n"
                    "press START\nexpect-log Hoof: save ok\n")
    finally:
        journey.args.rom = candidate
    paid = record(path.read_bytes())
    paid_state = check_work_routine(restored, paid)
    journey.run("home-work-old-wages-reload", path,
                "press B\nshot reloaded-work-wages\npress B\npress START\nexpect-log Hoof: save ok\n")
    final = record(path.read_bytes())
    require(home_snapshot(final) == dict(paid_state, generation=paid_state["generation"] + 1) and
            final[12:432] == paid[12:432] and final[436:508] == paid[436:508],
            "candidate failed to preserve the old cartridge's actual trained wage")
    (journey.out / "home-work-compat.json").write_text(json.dumps({
        "old_rom_sha256": sha(old_rom.read_bytes()), "candidate_rom_sha256": sha(candidate.read_bytes()),
        "before": state, "old_live_resave": home_snapshot(older), "candidate_live_resave": home_snapshot(restored),
        "old_paid": paid_state, "candidate_paid_resave": home_snapshot(final), "payload_bytes": len(final)}, indent=2) + "\n")


def field_lyrics(journey):
    for signed in (False, True):
        # Both checkpoints are at the south peg with the Parks report filed.
        source = "peg-jules.sav" if signed else "at-south-peg.sav"
        name = "signed" if signed else "unsigned"
        path = journey.out / f"{name}-words.sav"
        path.write_bytes((journey.out / source).read_bytes())
        # Step back through line II's words from phrase 1 to phrase 0, then
        # to the last phrase available to this household.
        body = ("hold DOWN 111\nhold LEFT 223\nshot before-arranging\npress B\npress L\npress R\npress DOWN\n"
                "press LEFT\npress LEFT\nshot words\npress SELECT\n"
                "expect-log Hoof: line loop 2 / Choir\nwait 24\nshot chorus\n"
                "press RIGHT\npress RIGHT\nexpect-log Hoof: line loop 2 / Jules\n"
                "audio-reset\nwait 62\nexpect-audio 100 sung-verse\nshot harmony\n"
                "press A\npress START\nexpect-log Hoof: save ok\n")
        journey.run(f"{name}-field-verse", path, body)
        saved = path.read_bytes()
        offset = physical_records(saved)[-1]["offset"]
        require(saved[offset+473] == (8 if signed else 7),
                "only a household with a signed tracing can select the field verse")
        if signed:
            singers = "press B\npress L\npress R\npress DOWN\npress DOWN\n"
            back_to_field = "press B\npress B\n"
            journey.run("signed-verse-restart", path,
                        "press B\npress L\npress R\npress DOWN\nshot words\npress SELECT\n"
                        "expect-log Hoof: line loop 2 / Choir\nwait 24\nshot chorus\n"
                        + back_to_field + "shot home-field\n"
                        # A rest cannot hide the outstanding witness task.
                        + singers + "press RIGHT\n" + back_to_field + "shot rest-field\n"
                        + singers + "press LEFT\n" + back_to_field +
                        "hold RIGHT 135\nshot bandstand-field\n"
                        "press A\nexpect-log Hoof: music open PARK BANDSTAND\naudio-reset\npress A\n"
                        "wait 61\nshot field-verse-concert\nwait 185\n"
                        "expect-log Hoof: bandstand performance complete\nexpect-audio 100 field-verse\n"
                        "press B\nshot stage-return\npress B\nexpect-log Hoof: notebook\n")
            for shot in ("words.png", "chorus.png"):
                require((journey.out / "signed-field-verse" / shot).read_bytes() ==
                        (journey.out / "signed-verse-restart" / shot).read_bytes(),
                        "the filed lyric must reach the score and play after a cold boot")
            require(path.read_bytes() == saved, "performing the saved field verse must be read-only")
            def objective(run, shot):
                return read_rgb(journey.out / run / (shot + ".png"))[3][129:137]
            empty = objective("signed-field-verse", "before-arranging")
            ready = objective("signed-verse-restart", "home-field")
            rest = objective("signed-verse-restart", "rest-field")
            handoff = objective("peg-jules-restart", "signed-home-field")
            require(empty == rest == ready == handoff,
                    "arranging or resting a field verse must preserve the unfinished witness objective")

            # Left from the original tracing selects the last appended verse.
            # It needs HFX4 even before a second resident signs the watch.
            body = ("press B\npress L\npress R\npress DOWN\npress LEFT\nshot words\n"
                    "press SELECT\nwait 24\nshot chorus\naudio-reset\nwait 62\n"
                    "expect-audio 100 appended-verse\npress START\nexpect-log Hoof: save ok\n")
            journey.run("appended-field-verse", path, body)
            appended = path.read_bytes()
            offset = physical_records(appended)[-1]["offset"]
            require(appended[offset+460:offset+464] == b"HFX4" and
                    appended[offset+473] == 12 and appended[offset+467] == 2 and not appended[offset+488],
                    "an appended verse must save as HFX4 without inventing corroboration")
            journey.run("appended-verse-restart", path,
                        "press B\npress L\npress R\npress DOWN\nshot words\n"
                        "press SELECT\nwait 24\nshot chorus\n")
            for shot in ("words.png", "chorus.png"):
                require((journey.out / "appended-field-verse" / shot).read_bytes() ==
                        (journey.out / "appended-verse-restart" / shot).read_bytes(),
                        "the appended verse must render and sing identically after a cold boot")
            require(path.read_bytes() == appended, "replaying an appended verse must preserve flash")


def district_walks(journey, erased):
    # Independently time the return paths, using both bodies and the sloped basin.
    for actor, name in enumerate(("riley", "jules")):
        path = journey.out / (name + "-walk.sav")
        path.write_bytes(erased)
        route = "press L\n" if actor else ""
        legs = (("RIGHT",136,"home-stage"), ("RIGHT",120,"stage-lab"),
                ("LEFT",16,"lab-path"), ("UP",128,"lab-soil"),
                ("LEFT",32,"soil-rim"), ("DOWN",16,"rim-south"),
                ("RIGHT",16,"south-peg"), ("DOWN",112,"peg-avenue"),
                ("LEFT",88,"return-stage"), ("LEFT",136,"stage-home"))
        for direction, ticks, label in legs:
            route += timed_walk(direction, ticks, name + "-" + label)
            if label in ("stage-lab", "soil-rim", "south-peg", "return-stage"):
                route += f"shot {label}\npress B\npress B\n"
        result = journey.run(name + "-district-walk", path, route + "press B\n", 0)
        positions = [(entry["x"], entry["y"]) for entry in result[-5:]]
        require(positions == [(1248,864), (1056,352), (1120,416), (768,864), (224,864)],
                f"{name} must actually reach each timed station, saw {positions}")
        expect(result[-1], actor=actor, flags=0, stock=0)


def shared_collection(journey, erased):
    path = journey.out / "field-crew.sav"
    path.write_bytes(erased)
    # Riley files just the soil card. Inspecting the sample now names the
    # missing rubbing. Jules takes over at home and completes the field kit.
    route = (PACK + "hold RIGHT 239\nhold UP 127\npress A\nexpect-log Hoof: soil ok\n"
             "press B\npress R\nshot soil-only\npress R\npress B\n"
             "hold DOWN 15\nhold LEFT 15\npress A\n"
             "expect-log Hoof: collect rejected: Need the rubbing from the west rim.\n"
             "shot missing-rubbing\nhold DOWN 111\nhold LEFT 223\npress L\n"
             "expect-log Hoof: switch ok\nhold RIGHT 207\nhold UP 127\npress A\n"
             "press A\nexpect-log Hoof: edge rejected: Rim rubbing already filed.\n"
             "hold DOWN 15\nhold RIGHT 15\npress A\nexpect-log Hoof: collect ok\n"
             "press B\npress A\nshot shared-collection\npress R\nshot order\npress START\nexpect-log Hoof: save ok\n")
    state = journey.run("shared-collection", path, route, 0)
    expect(state[-1], actor=1, generation=1, collector=1, custodian=1, flags=15, stock=8)
    require(path.read_bytes()[464:467] == bytes([1,2,1]), "field credits must follow each resident")
    restored = journey.run("shared-collection-restart", path,
                           "press B\npress A\nshot shared-collection\npress R\nshot order\n")
    require(restored[0] == state[-1], "reloading must keep both signatures and the carrier")


def west_first_handoff(journey, erased):
    path = journey.out / "west-first.sav"
    path.write_bytes(erased)
    rim = journey.run("west-first", path, PACK + "hold RIGHT 207\nhold UP 127\npress A\n"
                      "press B\npress R\nshot order\npress START\nexpect-log Hoof: save ok\n", 0)
    expect(rim[-1], actor=0, flags=3, generation=1)
    # After a cold boot Jules adds the east card, collects the specimen and
    # compares it. Riley picks up the archive work with only sealing and filing left.
    finish = journey.run("west-first-handoff", path,
        "press B\npress R\nshot restored-rim\npress B\nhold DOWN 127\nhold LEFT 207\npress L\n"
        "hold RIGHT 239\nhold UP 127\npress A\nexpect-log Hoof: soil ok\n"
        "hold DOWN 15\nhold LEFT 15\npress A\nexpect-log Hoof: collect ok\n" + DELIVER +
        "press A\nexpect-log Hoof: compare ok\npress B\nshot compared\npress B\n"
        "hold LEFT 256\npress L\nhold RIGHT 256\npress A\nexpect-log Hoof: seal ok\n"
        "press A\nexpect-log Hoof: report ok\nshot complete\npress A\npress B\nshot order\n")
    require(finish[0] == rim[-1], "one observation must survive a cold boot")
    expect(finish[-1], actor=0, flags=255, analyst=0, collector=1, archive=80, stock=0)


def check_collection_screens(out):
    def entries(relative, acquired):
        w, h, bpp, rows = read_rgb(out / relative)
        require((w, h) == (240, 160), "inspect the native GBA notebook")
        signatures = []
        for y in (44, 58, 72, 86):
            outer = rows[y+1][8*bpp:9*bpp]
            inner = rows[y+2][9*bpp:10*bpp]
            paper = rows[y][4*bpp:5*bpp]
            require(outer != paper and (inner == outer if acquired else inner == paper),
                    f"{relative}: collection box at y={y} has the wrong state")
            signatures.append(b"".join(row[174*bpp:228*bpp] for row in rows[y:y+8]))
        return signatures
    empty = entries("fresh-no-autosave/empty-collection.png", False)
    carried = entries("collect/carried-collection.png", True)
    legacy = entries("legacy-carried/unsigned-collection.png", True)
    require(len(set(empty)) == len(set(carried)) == 1 and carried[0] != empty[0],
            "the collector name must replace the empty credit on all four rows")
    require(legacy[0] == legacy[1] == legacy[2] and legacy[3] == carried[3]
            and legacy[0] not in (carried[0], empty[0]),
            "unsigned historic entries must remain distinct from missing or signed items")
    split = entries("shared-collection/shared-collection.png", True)
    require(split[0] == split[2] == carried[0] and split[1] == split[3] != carried[0],
            "the case must display Riley on the kit and soil card, Jules on the rubbing and specimen")
    require(entries("shared-collection-restart/shared-collection.png", True) == split,
            "the signed collection must reappear on a separate emulator boot")
    require(legacy == entries("legacy-restart/deposited-collection.png", True),
            "deposition and reload must preserve the displayed field credits")


def check_work_orders(out):
    def entry(run, y, shot="order", x=8, end=232):
        _, _, bpp, rows = read_rgb(out / run / (shot + ".png"))
        return b"".join(row[x*bpp:end*bpp] for row in rows[y:y+8])

    blank, solo, crew = "fresh-no-autosave", "collect", "shared-collection"
    # A soil-first field visit cannot describe the rubbing before someone takes it.
    require(entry(crew, 54, "soil-only") == entry(blank, 54) != entry(solo, 54)
            and entry(crew, 80, "soil-only") == entry(solo, 80) != entry(blank, 80),
            "only the examined peg should contribute an observation")
    require(entry(crew, 54) != entry(solo, 54) and entry(crew, 80) == entry(solo, 80),
            "Jules's rubbing and Riley's soil card must retain their own voices")
    west, other = "west-first", "west-first-handoff"
    require(entry(west, 54) == entry(other, 54, "restored-rim") == entry(solo, 54)
            and entry(west, 80) == entry(other, 80, "restored-rim") == entry(blank, 80),
            "a saved rubbing must not invent an east soil observation")
    require(entry(other, 54) == entry(solo, 54)
            and entry(other, 80) not in (entry(solo, 80), entry(blank, 80)),
            "the second crew must show Riley's rubbing and Jules's soil observation")
    require(entry("legacy-carried", 54) not in (entry(blank, 54), entry(crew, 54), entry(solo, 54)),
            "an unsigned rubbing needs a neutral description")
    for y in (43, 54, 69, 80, 95, 107):
        require(entry(crew, y) == entry("shared-collection-restart", y),
                "the field handoff must survive a cold boot")
    filed, founder = "restart-complete", "founder-restart"
    require(entry(filed, 107) == entry(founder, 107) != entry(solo, 107),
            "filing either report must retain the lab finding")
    require(entry(other, 107, "compared") == entry(filed, 107)
            and entry(other, 120, "compared") == entry(blank, 120),
            "comparing the grains reveals the match before a filing decision exists")
    require(entry(filed, 120) != entry(founder, 120)
            and entry(filed, 120) == entry(filed, 120, "order-as-riley"),
            "the filed decision must follow the analyst even when another resident reads it")
    require(entry(filed, 95, x=8, end=110) == entry(founder, 95, x=8, end=110)
            and entry(filed, 95, x=115) != entry(founder, 95, x=115),
            "the report must distinguish the sample collector from the lab analyst")


def legacy_study(journey, erased):
    # This fixture is embedded by the native test and came from the previous
    # release's real encoder. Reproduce its single committed flash region.
    header = (ROOT / "sequel/slice/test_slice_legacy.h").read_text()
    record = bytes(int(v, 16) for v in re.findall(r"0x([0-9a-f]{2})", header))
    require(sha(record) == "03c50fc20096f27b11fb454b3c30d6d161dbf4cbde733c45b3bd6fe981ed7270",
            "unexpected 66b0c904 fixture")
    flash = bytearray(erased)
    flash[:512] = record
    flash[BANKS[0][1]-12:BANKS[0][1]] = b"HFSV" + struct.pack("<II", 512, (~512) & NONE)
    path = journey.out / "legacy.sav"
    path.write_bytes(flash)
    state = journey.run("legacy-carried", path, "press B\npress A\nshot unsigned-collection\npress R\nshot order\n"
                        "press B\n" + DELIVER + "press START\nexpect-log Hoof: save ok\n")
    expect(state[0], actor=0, generation=3, flags=15, custodian=0, collector=0)
    expect(state[-1], generation=4, flags=31, custodian=NONE, collector=0)
    upgraded = path.read_bytes()
    require(upgraded[:BANKS[0][1]] == flash[:BANKS[0][1]], "legacy bank must stay intact")
    at = BANKS[1][0]
    require(upgraded[at+460:at+467] == b"HFX1\0\0\0", "original field entries stay unsigned")
    state = journey.run("legacy-restart", path, "press B\npress A\nshot deposited-collection\n")
    expect(state[0], generation=4, flags=31, collector=0)
    foreign = bytearray(upgraded)
    foreign[at+463] = ord("9")
    struct.pack_into("<I", foreign, at+508, zlib.crc32(foreign[at:at+508]))
    journey.protected("future-extension-protected", foreign, -3)


def drum_study(journey, erased):
    path = journey.out / "drum-desk.sav"
    path.write_bytes(erased)
    open_grid = ("press B\npress L\n" + "press DOWN\n" * 4 +
                 "press A\nexpect-log Hoof: drum kit open\n")
    edit = ("press DOWN\npress RIGHT\npress UP\nshot edited-kit\n"
            "audio-reset\npress A\nexpect-log Hoof: drum loop line=1\n"
            "fps start\nwait 90\nexpect-fps 29 kit-loop\nexpect-logic 29 kit-loop\n"
            "expect-audio 100 kit-solo\npress START\nexpect-log Hoof: save ok\n")
    states = journey.run("drum-edit", path, open_grid + edit, 0)
    expect(states[-1], generation=1)
    image = path.read_bytes()
    physical_records(image)
    require(image[460:464] == b"HFX3" and image[484:488] == bytes([0x9c,0x99,0x99,0x99]),
            "rest and hi-hat on beats one and two must reach the cartridge")

    restore = ("press RIGHT\nshot restored-kit\npress LEFT\npress UP\npress RIGHT\npress DOWN\n"
               "press START\nexpect-log Hoof: save ok\n")
    states = journey.run("drum-restart", path, open_grid + restore)
    expect(states[0], generation=1)
    expect(states[-1], generation=2)
    require(read_rgb(journey.out / "drum-edit" / "edited-kit.png") ==
            read_rgb(journey.out / "drum-restart" / "restored-kit.png"),
            "the restored instruments must match the saved grid on screen")
    # The old custom bank stays intact when a restored kit writes HFX1.
    restored = path.read_bytes()
    physical_records(restored)
    offset = BANKS[1][0]
    require(image[:512] == restored[:512] and restored[offset+460:offset+464] == b"HFX1"
            and restored[offset+484:offset+488] == bytes(4),
            "restoring the factory beat should leave the custom bank recoverable")


def main():
    check_notebook_comparison()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, default=ROOT / "gba/build/hoof.gba")
    parser.add_argument("--harness", type=Path, default=ROOT / "gba/build/harness")
    parser.add_argument("--compat-rom", type=Path, help="optional prior Hoof cartridge for SHOP and practiced-skill round trips and later wages")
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
        "shot home\npress SELECT\nwait 12\nshot lower\npress SELECT\nshot overview\npress B\npress B\n"
        "press SELECT\nwait 12\nshot home-again\npress B\nshot notebook\npress A\nshot empty-collection\n"
        "press R\nshot order\n", 0)
    require(len(cold) == 3 and cold[0] == cold[1] == cold[2],
            "opening the overview and returning must preserve coordinates and fieldwork")
    cold_shots = journey.out / "fresh-no-autosave"
    start_frame = (cold_shots / "home.png").read_bytes()
    require(start_frame == (cold_shots / "home-again.png").read_bytes(),
            "returning from the overview must restore the same field view")
    require(start_frame != (cold_shots / "overview.png").read_bytes(),
            "SELECT twice must display the overview")
    lower = read_rgb(cold_shots / "lower.png")
    home = read_rgb(cold_shots / "home.png")
    require(lower[3][15:124] != home[3][15:124] and lower[3][124:] != home[3][124:],
            "SELECT must lower the field view and name the map as the next view")
    require((cold_shots / "order.png").read_bytes() != (cold_shots / "empty-collection.png").read_bytes(),
            "R must open the park work order in the notebook")
    expect(cold[-1], generation=0, actor=0, flags=0, survey=0, archive=0, stock=0,
           collector=NONE, custodian=NONE, analyst=NONE)
    require(path.read_bytes() == erased, "entering the game must not auto-write flash")

    collected = journey.run("collect", path, "shot home\n" + PACK + AVENUE + COLLECT +
        "press A\nexpect-log Hoof: collect rejected\npress L\nexpect-log Hoof: switch rejected\n"
        "press B\nshot notebook\npress A\nshot carried-collection\npress R\nshot order\npress B\npress START\nexpect-log Hoof: save ok\n", 0)[-1]
    expect(collected, generation=1, actor=0, flags=0x0F, survey=60, archive=0, stock=8,
           site=3, collector=0, custodian=0, analyst=NONE)
    collect_image = path.read_bytes()
    require(collect_image[460:467] == b"HFX1\x01\x01\x01",
            "kit, rim rubbing and soil card must carry Riley's signature")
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
    restart = journey.run("restart-complete", path, "press B\nshot notebook\npress R\nshot order\n"
                          "press B\nhold LEFT 256\npress L\npress B\nshot order-as-riley\n")
    require(restart[0] == completed, "completion restart must preserve exact state and active resident")
    require(path.read_bytes() == completed_image, "read-only restart must not touch flash")

    founder_path = journey.out / "founder.sav"
    founder_path.write_bytes(erased)
    founder = journey.run("founder-complete", founder_path, PACK + GRAVEL + COLLECT + DELIVER + ANALYZE +
                          "press START\nexpect-log Hoof: save ok\n", 0)[-1]
    expect(founder, generation=1, actor=0, flags=0xFF, survey=60, archive=80, stock=0,
           site=3, collector=0, custodian=NONE, analyst=0)
    founder_restart = journey.run("founder-restart", founder_path, "press B\nshot notebook\npress R\nshot order\n")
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

    legacy_study(journey, erased)
    music_study(journey, erased)
    drum_study(journey, erased)
    practice_line(journey, erased)
    pocket_loupe(journey, erased)
    peg_watch(journey, founder_path.read_bytes(), completed_image)
    confirmed = second_witness(journey)
    field_lyrics(journey)
    district_walks(journey, erased)
    shared_collection(journey, erased)
    west_first_handoff(journey, erased)
    check_collection_screens(journey.out)
    check_work_orders(journey.out)
    relief_journey(journey, confirmed)
    home_day_journey(journey, (journey.out / "relief.sav").read_bytes())
    home_care_journey(journey, (journey.out / "home-day.sav").read_bytes())
    home_shop_journey(journey, (journey.out / "home-care.sav").read_bytes())
    home_work_journey(journey, (journey.out / "home-day-zero.sav").read_bytes())
    district_plans_journey(journey, (journey.out / "home-day-zero.sav").read_bytes(),
                           (journey.out / "home-work-practiced.sav").read_bytes())
    town_desks_journey(journey, (journey.out / "home-day-zero.sav").read_bytes())
    surveyor_journey(journey, (journey.out / "home-work-practiced.sav").read_bytes())
    gallery_rivals(journey, (journey.out / "home-day-zero.sav").read_bytes())
    park_games(journey, (journey.out / "home-day-zero.sav").read_bytes())
    wardrobe_journey(journey, (journey.out / "home-day-zero.sav").read_bytes())
    rim_path_journey(journey, (journey.out / "home-day-zero.sav").read_bytes())
    if args.compat_rom:
        home_shop_compat(journey, args.compat_rom)
        home_work_compat(journey, args.compat_rom)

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
