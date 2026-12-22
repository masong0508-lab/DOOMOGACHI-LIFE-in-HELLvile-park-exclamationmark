#!/usr/bin/env python3
"""Boot the standalone disc in PCSX-Redux and exercise the field and physical card."""
import argparse
import functools
import hashlib
import json
import operator
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "sequel/slice"))
from test_gba import (PACK, AVENUE, COLLECT, DELIVER, ANALYZE, JULES_LAB_TO_PEG,
                      WATCH_WEST, expect, snapshots, home_preview_events)
from home_day_checks import (home_snapshot, home_events, check_home_cancel, check_home_supper,
                             check_home_routine, check_home_care, check_home_shop,
                             check_home_work, check_work_routine, check_work_negative_controls, check_relief_no_day)
from district_plan_checks import (plan_route, restart_route, check_district_day,
                                  check_district_restart, PLAN_RESULTS)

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


def newest(raw):
    found = records(raw)
    generation = max(found)
    start = found[generation] * BLOCK + 512
    return raw[start:start + 512]


def relief_and_home_days(boot, card, out, previous_state):
    """Continue the existing real-card music checkpoint through home life."""
    save = "press START\nexpect-log Hoof: save ok\n"
    prior_wire = newest(card.read_bytes())
    assert prior_wire[460:464] == b"HFX2" and prior_wire[484:488] == bytes(4), \
        "the existing tracing-song route must retain its HFX2 score and reserved drum bytes"
    # HFX2 omits the four default kick/snare/kick/snare drum patterns.
    # Corroboration writes them explicitly in HFX4; compare the full saved
    # music after that valid format upgrade, including all four drum bytes.
    score = prior_wire[464:484] + bytes([0x99] * 4)
    initial_funds = home_snapshot(prior_wire)["funds"]

    def checkpoint(name, body, stage=None, actor=None):
        nonlocal previous_state
        before = card.read_bytes()
        prior = records(before)
        generation = max(prior)
        states = boot(name, body + save)
        assert states[0] == previous_state, f"{name}: cold boot changed the saved state"
        after = card.read_bytes()
        found = records(after)
        assert set(found) == {generation, generation + 1}, f"{name}: one save must advance one generation"
        old_slot = prior[generation]
        assert after[old_slot*BLOCK:(old_slot+1)*BLOCK] == before[old_slot*BLOCK:(old_slot+1)*BLOCK], \
            f"{name}: the previous committed card block changed"
        previous_state = states[-1]
        expect(previous_state, generation=generation+1, flags=255, survey=60, archive=80, stock=0,
               collector=0, custodian=0xFFFFFFFF, analyst=1)
        if actor is not None:
            expect(previous_state, actor=actor)
        wire = newest(after)
        if stage is not None:
            assert wire[489:492] == bytes(stage)
            assert wire[460:464] == (b"HFX5" if stage[0] else b"HFX4")
            assert wire[464:488] == score and wire[488] == 1
            assert home_snapshot(wire)["funds"] == initial_funds + (20 if stage[0] == 4 else 0)
        if name.startswith("relief-"):
            prior_payload = newest(before)
            check_relief_no_day(prior_payload, wire, 20 if wire[489] == 4 and prior_payload[489] != 4 else 0)
            assert not home_events((out / name / "tty.log").read_text(errors="replace")), \
                f"{name}: story visits or cancelling work plans spent a household day"
        return wire

    # The first reader was Jules. Riley makes their own observation before
    # the relief chain is offered; the earlier field/music/recovery route stays.
    checkpoint("second-witness", "press L\nexpect-log Hoof: switch ok\n"
               "hold RIGHT 224\nhold UP 112\n" + WATCH_WEST +
               "expect-log Hoof: peg watch confirmed by Riley\nshot corroborated\npress B\n",
               (0, 0, 0), 0)

    def scene(stage, actor, name):
        return (f"press A\nexpect-log Hoof: relief scene stage={stage} page=0 actor={actor}\n"
                f"shot {name}-page-1\npress A\n"
                f"expect-log Hoof: relief scene stage={stage} page=1 actor={actor}\n"
                f"shot {name}-page-2\npress A\nexpect-log Hoof: relief stage={stage+1}\n")

    cancelled = checkpoint("relief-cancel", "hold DOWN 112\nhold RIGHT 32\n"
               "hold A 12\nwait 1\nexpect-log Hoof: relief scene stage=0 page=0 actor=0\n"
               "shot cancel-page-1\npress B\npress A\npress A\n"
               "expect-log Hoof: relief scene stage=0 page=1 actor=0\nshot cancel-page-2\npress B\n",
               (0, 0, 0), 0)
    assert "Hoof: relief stage=" not in (out / "relief-cancel/tty.log").read_text(errors="replace")
    checkpoint("relief-pack", scene(0, 0, "accept") + "hold LEFT 256\npress L\n"
               "expect-log Hoof: switch ok\n" + scene(1, 1, "pack") +
               "press L\nexpect-log Hoof: switch rejected: Deliver the linens before switching.\n",
               (2, 2, 0), 1)
    filed = checkpoint("relief-file", "press L\n"
               "expect-log Hoof: switch rejected: Deliver the linens before switching.\n"
               "hold RIGHT 136\nwait 80\nshot shelter-before\n" + scene(2, 1, "deliver") +
               "wait 80\nshot shelter-after\nhold LEFT 136\npress L\n"
               "expect-log Hoof: switch ok\nhold RIGHT 256\n" + scene(3, 0, "file") +
               "hold A 12\nwait 1\nexpect-log Hoof: home plans opened day=0 actor=0\n"
               "shot completed-lab-work-plans\npress B\nhold LEFT 120\npress R\n"
               "expect-log Hoof: relief scene stage=4 page=0 actor=0\nshot epilogue-page-1\n"
               "press A\nshot epilogue-page-2\npress B\n", (4, 2, 1), 0)
    assert home_snapshot(filed)["funds"] == home_snapshot(cancelled)["funds"] + 20
    paid_card = card.read_bytes()
    replay = boot("relief-readonly", "press R\nshot epilogue-page-1\npress A\n"
                  "shot epilogue-page-2\npress B\npress R\npress B\n")
    assert replay[0] == previous_state and card.read_bytes() == paid_card
    for page in (1, 2):
        name = f"epilogue-page-{page}.png"
        assert (out / "relief-file" / name).read_bytes() == (out / "relief-readonly" / name).read_bytes()

    cancelled = checkpoint("home-day-cancel", "hold LEFT 136\nhold A 12\nwait 1\n"
               "expect-log Hoof: home plans opened\nshot plans\npress B\n"
               "press A\npress UP\nshot tomorrow\npress A\n", (4, 2, 1), 0)
    cancel_state = check_home_cancel(filed, cancelled)
    assert not home_events((out / "home-day-cancel/tty.log").read_text(errors="replace"))
    supper = checkpoint("home-day-supper", "press A\nexpect-log Hoof: home plans opened\n"
               "shot plans\nhold A 12\nwait 1\nexpect-log Hoof: home day plan=supper\n"
               "shot supper\nhold A 12\nwait 1\n", (4, 2, 1), 0)
    events = home_events((out / "home-day-supper/tty.log").read_text(errors="replace"))
    assert len(events) == 1 and events[0][0] == "supper", "held input repeated the supper"
    supper_state = check_home_supper(cancelled, supper, events[0][-1])
    assert events[0][1:4] == (supper_state["day"], supper_state["food"], supper_state["serial"])
    routine = checkpoint("home-day-routine", "press A\nexpect-log Hoof: home plans opened\n"
               "shot restored-plans\npress B\npress R\nexpect-log Hoof: rest ok\n"
               "press B\nshot routine-notebook\npress B\n", actor=0)
    routine_state = check_home_routine(supper, routine)
    assert not home_events((out / "home-day-routine/tty.log").read_text(errors="replace"))
    saved = card.read_bytes()
    restored = boot("home-day-restart", "press A\nexpect-log Hoof: home plans opened\n"
                    "shot plans\npress B\npress B\nshot saved-needs\npress B\n")
    assert restored[0] == previous_state and card.read_bytes() == saved, "reading plans rewrote the card"
    assert not home_events((out / "home-day-restart/tty.log").read_text(errors="replace"))

    care = checkpoint("home-day-care", "press A\nexpect-log Hoof: home plans opened\n"
                      "press DOWN\npress DOWN\nshot care-plan\nhold A 12\nwait 1\n"
                      "expect-log Hoof: home day plan=care\nshot care-result\n"
                      "hold A 12\nwait 1\nwait 80\npress B\nshot care-needs\npress B\n", actor=0)
    care_events = home_events((out / "home-day-care/tty.log").read_text(errors="replace"))
    assert len(care_events) == 1 and care_events[0][0] == "care", "held input repeated the recovery day"
    care_state = check_home_care(routine, care, care_events[0][-1])
    assert care_events[0][1:4] == (care_state["day"], care_state["food"], care_state["serial"])
    # Save the cold-boot live state after reading/cancelling plans. The exact
    # physical payload must retain the care effects and advance only once.
    care_restored = checkpoint("home-day-care-restart", "hold A 12\nwait 1\n"
                      "expect-log Hoof: home plans opened\npress DOWN\npress DOWN\n"
                      "shot care-plans-restored\npress B\nwait 80\npress B\n"
                      "shot care-needs-restored\npress B\n", actor=0)
    assert care_restored[12:432] == care[12:432] and care_restored[436:508] == care[436:508], \
        "cold-boot live RAM lost the saved recovery day"
    assert not home_events((out / "home-day-care-restart/tty.log").read_text(errors="replace"))
    assert (out / "home-day-care/care-needs.png").read_bytes() == \
           (out / "home-day-care-restart/care-needs-restored.png").read_bytes(), \
        "displayed care needs changed after cold boot"
    shop_cancelled = checkpoint("home-day-shop-cancel", "press A\npress RIGHT A\nshot pantry-chord\npress B\n"
                      "press A\npress RIGHT\npress UP\nshot pantry-cancel\nhold A 12\nwait 1\n", actor=0)
    check_home_cancel(care_restored, shop_cancelled)
    assert not home_events((out / "home-day-shop-cancel/tty.log").read_text(errors="replace"))
    bought = checkpoint("home-day-shop", "press A\nhold RIGHT 12\nwait 1\nshot pantry\n"
                      "press LEFT\nshot home-plans\npress RIGHT\nhold A 12\nwait 1\n"
                      "expect-log Hoof: home day plan=shop\nshot shop-result\n"
                      "hold A 12\nwait 1\nwait 80\npress B\nshot shop-needs\npress B\n", actor=0)
    shop_events = home_events((out / "home-day-shop/tty.log").read_text(errors="replace"))
    assert len(shop_events) == 1 and shop_events[0][0] == "shop", "held input repeated shopping"
    shop_state = check_home_shop(shop_cancelled, bought, shop_events[0][-1])
    assert shop_events[0][1:4] == (shop_state["day"], shop_state["food"], shop_state["serial"])
    bought_restored = checkpoint("home-day-shop-restart", "press A\npress RIGHT\n"
                      "shot pantry-restored\npress B\nwait 80\npress B\nshot shop-needs-restored\npress B\n", actor=0)
    assert bought_restored[12:432] == bought[12:432] and bought_restored[436:508] == bought[436:508], \
        "cold-boot live RAM lost provisions, charged again, or changed story credits"
    assert not home_events((out / "home-day-shop-restart/tty.log").read_text(errors="replace"))
    assert (out / "home-day-shop/shop-needs.png").read_bytes() == \
           (out / "home-day-shop-restart/shop-needs-restored.png").read_bytes(), \
        "displayed shopping needs changed after cold boot"
    (out / "home-day-state.json").write_text(json.dumps({"cancelled": cancel_state,
        "supper": supper_state, "routine": routine_state, "care": care_state,
        "care_restored": home_snapshot(care_restored), "shop": shop_state,
        "shop_restored": home_snapshot(bought_restored), "kitchen_return": events[0][-1]}, indent=2) + "\n")

    # A separate copy of the earned day-zero card keeps the full care/pantry
    # journey intact, without patching needs to force training or wages.
    source_path = out / "home-day-cancel/card.mcd"
    source_card = source_path.read_bytes()
    source_wire = newest(source_card)
    card.write_bytes(source_card)
    previous_state = snapshots((out / "home-day-cancel/tty.log").read_text(errors="replace"))[-1]
    work_cancelled = checkpoint("home-work-cancel", "press L\nexpect-log Hoof: switch ok\n"
                      "press A\ndown LEFT\ndown RIGHT\ndown A\nwait 12\nrelease\nwait 1\nshot work-chord\npress B\n"
                      "press A\npress LEFT\npress UP\nshot work-cancel\nhold A 12\nwait 1\n"
                      "press A\npress LEFT\nshot work-preview-plan\npress SELECT\n"
                      "expect-log Hoof: home preview result=8\nshot work-preview-readonly\n"
                      "press B\nshot work-preview-returned\npress SELECT\n"
                      "expect-log Hoof: home preview result=8\nshot work-preview-save\n", actor=1)
    check_home_cancel(source_wire, work_cancelled)
    assert not home_events((out / "home-work-cancel/tty.log").read_text(errors="replace"))
    practiced = checkpoint("home-work-day", "press A\nhold LEFT 12\nwait 1\nshot work-plan\n"
                      "press SELECT\nexpect-log Hoof: home preview result=8\nshot work-preview\n"
                      "press A\nshot work-preview-returned\n"
                      "press RIGHT\nshot work-home-plans\npress LEFT\nhold A 12\nwait 1\n"
                      "expect-log Hoof: home day plan=practice\nshot work-result\n"
                      "hold A 12\nwait 1\nwait 80\npress B\nshot work-needs\n"
                      "press LEFT\nshot work-household\npress LEFT\nshot work-needs-returned\npress B\n", actor=1)
    practice_events = home_events((out / "home-work-day/tty.log").read_text(errors="replace"))
    assert len(practice_events) == 1 and practice_events[0][0] == "practice"
    practice_state = check_home_work(work_cancelled, practiced, practice_events[0][-1])
    assert practice_events[0][1:4] == (practice_state["day"], practice_state["food"], practice_state["serial"])
    expected_preview = (8, practice_state["day"], practice_state["funds"], practice_state["food"])
    read_previews = home_preview_events((out / "home-work-cancel/tty.log").read_text(errors="replace"))
    practice_previews = home_preview_events((out / "home-work-day/tty.log").read_text(errors="replace"))
    assert read_previews == [expected_preview, expected_preview] and practice_previews == [expected_preview], \
        "read-only previews must match the real committed practice without spending a day"
    for name, plan, preview in (("home-work-cancel", "work-preview-plan", "work-preview-readonly"),
                                ("home-work-day", "work-plan", "work-preview")):
        assert (out / name / f"{plan}.png").read_bytes() == (out / name / "work-preview-returned.png").read_bytes(), \
            "returning from preview changed the selected work plan"
        assert (out / name / f"{plan}.png").read_bytes() != (out / name / f"{preview}.png").read_bytes(), \
            "preview input did not display the plan preview"
    practice_restored = checkpoint("home-work-restart", "press A\npress LEFT\nshot work-restored-plan\n"
                      "press B\nwait 80\npress B\nshot work-restored-needs\n"
                      "press LEFT\nshot work-restored-household\npress LEFT\npress B\n", actor=1)
    assert practice_restored[12:432] == practiced[12:432] and practice_restored[436:508] == practiced[436:508]
    assert not home_events((out / "home-work-restart/tty.log").read_text(errors="replace"))
    assert (out / "home-work-day/work-needs.png").read_bytes() == \
           (out / "home-work-restart/work-restored-needs.png").read_bytes()
    assert (out / "home-work-day/work-needs.png").read_bytes() == \
           (out / "home-work-day/work-needs-returned.png").read_bytes()
    assert (out / "home-work-day/work-household.png").read_bytes() == \
           (out / "home-work-restart/work-restored-household.png").read_bytes()
    assert (out / "home-work-day/work-household.png").read_bytes() != \
           (out / "home-work-day/work-needs.png").read_bytes()
    paid = checkpoint("home-work-wages", "press A\npress DOWN\nshot work-routine-plan\n"
                      "hold A 12\nwait 1\nexpect-log Hoof: home day plan=routine\nshot work-wages\n"
                      "hold A 12\nwait 1\nwait 80\npress B\nshot work-wage-needs\npress B\n", actor=1)
    paid_state = check_work_routine(practice_restored, paid)
    assert home_events((out / "home-work-wages/tty.log").read_text(errors="replace")) == \
           [("routine", 2, 8, paid_state["serial"], 0)]
    negatives = check_work_negative_controls(work_cancelled, practiced, paid)
    paid_restored = checkpoint("home-work-wages-restart", "wait 80\npress B\n"
                      "shot work-wage-restored-needs\npress B\n", actor=1)
    assert paid_restored[12:432] == paid[12:432] and paid_restored[436:508] == paid[436:508]
    assert (out / "home-work-wages/work-wage-needs.png").read_bytes() == \
           (out / "home-work-wages-restart/work-wage-restored-needs.png").read_bytes()
    (out / "home-work-state.json").write_text(json.dumps({
        "source_file": str(source_path.relative_to(out)), "source_card_sha256": hashlib.sha256(source_card).hexdigest(),
        "source_payload_sha256": hashlib.sha256(source_wire).hexdigest(), "source": home_snapshot(source_wire),
        "cancelled": home_snapshot(work_cancelled), "practiced": practice_state,
        "read_previews": read_previews, "practice_previews": practice_previews,
        "restored": home_snapshot(practice_restored), "paid": paid_state,
        "paid_restored": home_snapshot(paid_restored), "negative_controls": negatives}, indent=2) + "\n")

    # Keep both established journeys intact. Each new branch starts from
    # their physical, already-earned card image, with no edited needs.
    district_summary = {}
    for branch, source, plans in (("market", "home-day-cancel", ("bulk", "shift")),
                                    ("household", "home-work-day", ("learn", "personal", "outing"))):
        card.write_bytes((out / source / "card.mcd").read_bytes())
        previous_state = snapshots((out / source / "tty.log").read_text(errors="replace"))[-1]
        before = newest(card.read_bytes())
        assert struct.unpack_from("<HH", before, 436) == (216, 864) and \
               struct.unpack_from("<I", before, 40)[0] == (0 if branch == "market" else 1), \
            f"{branch}: district routes require their earned PS1 home checkpoint"
        for plan in plans:
            name = f"district-{plan}"
            # The earned PS1 card is at x216; the shared route starts at x220.
            # press holds RIGHT for one game tick, then releases for one tick.
            body = ("press RIGHT\n" if plan == plans[0] else "") + plan_route(plan).replace(save, "")
            after = checkpoint(name, body, actor=0)
            state = check_district_day(before, after, plan)
            log = (out / name / "tty.log").read_text(errors="replace")
            events = home_events(log)
            assert len(events) == 1 and events[0][:4] == (plan, state["day"], state["food"], state["serial"])
            assert home_preview_events(log) == [(PLAN_RESULTS[plan], state["day"], state["funds"], state["food"])]
            assert (out / name / f"{plan}-plan.png").read_bytes() == \
                   (out / name / f"{plan}-preview-returned.png").read_bytes()
            district_summary[plan] = state
            before = after
        plan = plans[-1]
        name = f"district-{branch}-restart"
        after = checkpoint(name, restart_route(plan).replace(save, ""), actor=0)
        district_summary[name] = check_district_restart(before, after)
        assert not home_events((out / name / "tty.log").read_text(errors="replace"))
        assert (out / f"district-{plan}" / f"{plan}-household.png").read_bytes() == \
               (out / name / f"{plan}-restored-household.png").read_bytes()
    (out / "district-plans-state.json").write_text(json.dumps(district_summary, indent=2) + "\n")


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
    runs = []

    def boot(name, body, status=1, enter=True):
        folder = out / name
        folder.mkdir()
        # A private configuration with working defaults prevents emulators
        # prompting for a first-run setup or reusing somebody else's card.
        (folder / "pcsx.json").write_text("{}\n")
        script = out / (name + ".txt")
        script.write_text(f"wait 5\nexpect-log Hoof: title load={status}\ndshot title\n" +
                          ("press A\nwait 3\n" if enter else "") + route(body))
        trace = {"HOOF_TRACE_INPUT": "1"} if name == "district-outing" else {}
        subprocess.run([sys.executable, str(ROOT / "ps1/harness/run.py"),
                        "--cue", str(build / "hoof.cue"), "--map", str(build / "hoof.map"),
                        "--out", str(folder), "--script", str(script), "--card", str(card),
                        "--emu", a.emu, "--bios", a.bios],
                       env=dict(os.environ, SDL_AUDIODRIVER="dummy", LIBGL_ALWAYS_SOFTWARE="1", **trace),
                       check=True)
        raw = card.read_bytes()
        assert len(raw) == 16 * BLOCK and raw[BLOCK:2 * BLOCK] == initial[BLOCK:2 * BLOCK]
        assert raw[SECTOR:2 * SECTOR] == initial[SECTOR:2 * SECTOR]
        states = snapshots((folder / "tty.log").read_text(errors="replace"))
        (folder / "card.mcd").write_bytes(raw)
        runs.append({"name": name, "states": states, "card_sha256": hashlib.sha256(raw).hexdigest(),
                     "shots": [p.name for p in sorted(folder.glob("*.png"))]})
        return states

    save = "press START\nexpect-log Hoof: save ok\n"
    walk = AVENUE.replace("hold RIGHT 96", "fps avenue\nhold RIGHT 96\nfpsend avenue")
    field = ("dshot home\nfps home\nwait 90\nfpsend home\n"
             "press SELECT\nwait 12\ndshot lower\nfps lower\nwait 90\nfpsend lower\n"
             "press SELECT\ndshot overview\nfps overview\nwait 90\nfpsend overview\npress SELECT\nwait 12\n")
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
    song_states = boot("peg-watch-song", "hold DOWN 112\nhold LEFT 224\npress B\npress L\npress DOWN\n"
         "press LEFT\nshot new-words\npress SELECT\nwait 48\nshot new-phrase\npress A\n" + save)
    sung = card.read_bytes()
    new_song = records(sung)[6] * BLOCK + 512
    assert sung[new_song + 460:new_song + 472] == saved_again[new + 460:new + 472]
    assert sung[new_song + 472] == 8
    assert sung[new_song + 473:new_song + 484] == saved_again[new + 473:new + 484]
    before = card.read_bytes()
    # The echo: hear the call in one boot, sing the same call back in the next.
    listen = "hold RIGHT 40\nwait 20\npress L\nexpect-log Hoof: echo opened\ndshot echo-listen\nwait 56\n"
    boot("echo-missed", listen + "wait 200\ndshot echo-over\n")
    phrases = re.findall(r"Hoof: echo phrase=(\d+)", (out / "echo-missed/tty.log").read_text(errors="replace"))
    assert len(phrases) == 1 and len(phrases[0]) == 3, phrases
    sing = "".join(f"press {'ABXY'[int(note) - 1]}\nwait 6\n" for note in phrases[0])
    boot("echo-sung", listen + sing + "expect-log Hoof: echo call=1\ndshot echo-again\nwait 40\npress L\n"
         "wait 4\nexpect-log Hoof: echo answered=1 best=1\n")
    assert card.read_bytes() == before
    relief_and_home_days(boot, card, out, song_states[-1])
    (out / "summary.json").write_text(json.dumps({"processes": len(runs), "runs": runs}, indent=2) + "\n")
    print(f"Hoof PS1: {len(runs)} boots passed; fieldwork, music, both witnesses, relief, "
          "home-day cancellation/supper/rest/care/shop/practice/later wages/reload, card recovery and guest play")


if __name__ == "__main__":
    main()
