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
sys.path.insert(0, str(ROOT / "gba/tools"))
from visual_clarity import read_rgb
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
            body += ("hold DOWN 111\nhold LEFT 223\npress L\nexpect-log Hoof: switch ok\n"
                     "hold RIGHT 223\nhold UP 111\npress A\nshot other-reader\npress A\npress B\n")
        restored = journey.run(stem + "-restart", path, body)
        require(restored[0] == state and path.read_bytes() == signed,
                "revisiting the filed peg must restore state and leave the flash unchanged")
        log = (journey.out / (stem + "-restart/run.log")).read_text()
        require(log.count(f"Hoof: peg watch read by {name}") == 1 + actor
                and "peg watch signed by" not in log,
                "reading or replaying the card must retain its original byline")
        shots = journey.out / (stem + "-restart")
        card = (shots / "reloaded.png").read_bytes()
        require((shots / "replayed.png").read_bytes() == card and
                (not actor or (shots / "other-reader.png").read_bytes() == card),
                "a replay or a change of resident must show the same signed card")

    def toes(shot):
        _, _, bpp, rows = read_rgb(journey.out / "peg-jules-sign" / (shot + ".png"))
        return tuple(b"".join(row[x*bpp:(x+60)*bpp] for row in rows[26:90])
                     for x in (64, 124))

    resting, west, east = map(toes, ("first-look", "crossing", "east-lift"))
    require(west[0] != resting[0] and west[1] == resting[1] and
            east[1] != resting[1] and east[0] == resting[0],
            "the west half must move first, settle, and then the east half must move")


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
                        # A rest on the new phrase cannot send the household out to sing it.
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
            require(empty == rest and ready != empty,
                    "the field must direct residents to the stage only with a singable field verse")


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
    foreign[at+463] = ord("4")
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
        "press SELECT\nshot home-again\npress B\nshot notebook\npress A\nshot empty-collection\n"
        "press R\nshot order\n", 0)
    require(len(cold) == 3 and cold[0] == cold[1] == cold[2],
            "opening the overview and returning must preserve coordinates and fieldwork")
    cold_shots = journey.out / "fresh-no-autosave"
    start_frame = (cold_shots / "home.png").read_bytes()
    require(start_frame == (cold_shots / "home-again.png").read_bytes(),
            "returning from the overview must restore the same field view")
    require(start_frame != (cold_shots / "overview.png").read_bytes(),
            "SELECT must display the overview")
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
    peg_watch(journey, founder_path.read_bytes(), completed_image)
    field_lyrics(journey)
    district_walks(journey, erased)
    shared_collection(journey, erased)
    west_first_handoff(journey, erased)
    check_collection_screens(journey.out)
    check_work_orders(journey.out)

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
