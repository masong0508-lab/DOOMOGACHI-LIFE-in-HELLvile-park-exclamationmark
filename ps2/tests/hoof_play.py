"""Play the shipping Hoof ISO through fieldwork and saved home days in Play!."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import time
import xml.etree.ElementTree as ET
import zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "sequel/slice"))
from home_day_checks import (home_snapshot, check_home_cancel, check_home_supper,
                             check_home_routine, check_home_care, check_home_shop, check_home_work,
                             check_work_routine, check_work_negative_controls, require)
from district_plan_checks import check_district_day, check_district_restart

HOME_FIXTURE_SHA256 = "0b374e9817b544f38b3aeb6812a1e0c4bf6a8371148ff137a7ba4a006fa08e21"


def setup_pad(config):
    profile = config / "Play Data Files/inputprofiles/default.xml"
    profile.parent.mkdir(parents=True)
    root = ET.Element("Config")
    for button, key in {"cross": 90, "circle": 88, "l1": 81, "r1": 69, "select": 83,
                        "dpad_right": 0x01000014, "dpad_left": 0x01000012,
                        "dpad_up": 0x01000013, "dpad_down": 0x01000015, "start": 0x01000004}.items():
        for name, value in {"bindingtype": 1, "bindingtarget1.keyType": 0,
                            "bindingtarget1.providerId": int.from_bytes(b"QtKy", "big"),
                            "bindingtarget1.keyId": key}.items():
            ET.SubElement(root, "Preference", Name=f"input.pad1.{button}.{name}",
                          Type="integer", Value=str(value))
    ET.ElementTree(root).write(profile)


def disable_key_repeat(out, env):
    """Keep keyboard holds equivalent to a held pad on this test's X display."""
    # Play! 0.70 forwards Qt's auto-repeat release/press pairs to the pad.
    # Keep the long held-button checks, but suppress those extra host edges.
    before = subprocess.check_output(["xset", "q"], env=env, text=True, timeout=10)
    subprocess.run(["xset", "r", "off"], env=env, check=True, timeout=10)
    after = subprocess.check_output(["xset", "q"], env=env, text=True, timeout=10)
    report = (f"PS2 test display: {env.get('DISPLAY', '')}\n"
              f"Before disabling keyboard repeat:\n{before}\n"
              f"After disabling keyboard repeat:\n{after}\n")
    (out / "x11-keyboard-repeat.log").write_text(report)
    print(report, end="", flush=True)
    require(re.search(r"^\s*auto repeat:\s+off(?:\s|$)", after, re.MULTILINE),
            "xset q did not confirm keyboard auto-repeat is off on the PS2 test display")


def run_disc(emulator, iso, out, env, again, *, tag=None, exercise=None, save=True):
    tag = tag or ("reload" if again else "first")
    # A surviving window would accept input intended for a different card.
    # All boots in this harness run on its dedicated X display.
    deadline = time.monotonic() + 10
    while True:
        prior = subprocess.run(["xdotool", "search", "--onlyvisible", "--name", "Play! -"],
                               env=env, capture_output=True, text=True, timeout=10)
        if not prior.stdout.strip():
            break
        if time.monotonic() >= deadline:
            raise RuntimeError(f"Previous Play! window survived before {tag}: {prior.stdout.strip()}")
        time.sleep(0.1)
    with (out / f"{tag}.log").open("wb") as log:
        proc = subprocess.Popen([emulator, "--disc", iso], env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            result = subprocess.check_output(
                ["xdotool", "search", "--sync", "--onlyvisible", "--name", "Play! -"],
                text=True, timeout=45)
            window = result.splitlines()[-1]
            subprocess.run(["xdotool", "windowfocus", "--sync", window], check=True)

            def key(name, duration=0.4):
                subprocess.run(["xdotool", "keydown", "--delay", "0", *name.split()], check=True)
                try:
                    time.sleep(duration)
                finally:
                    subprocess.run(["xdotool", "keyup", "--delay", "0", *name.split()], check=True)
                time.sleep(0.7)

            def screenshot(stage):
                subprocess.run(["import", "-window", window, str(out / f"{tag}-{stage}.png")],
                               check=True, timeout=15)

            time.sleep(12)
            screenshot("title")
            key("z")                        # Cross enters the district
            screenshot("field")
            if exercise is not None:
                exercise(key, screenshot)
            elif not again:
                key("z")                    # Pack the kit at the home station
                key("Right", 1.3)
                screenshot("walk")
            if save:
                key("Return")               # Start writes via PADMAN and libmc
                time.sleep(2)
                screenshot("save")
            if proc.poll() is not None:
                raise RuntimeError(f"Play! exited early with code {proc.returncode}")
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()


def field_sample(png):
    # The centre contains the play surface at either window size. Exclude Qt
    # chrome and the lower HUD so a changed label cannot satisfy the walk check.
    rgb = subprocess.check_output(["convert", png, "-gravity", "center", "-crop", "60%x40%+0+0",
                                   "+repage", "-sample", "64x32!", "-depth", "8", "rgb:-"])
    if len(rgb) != 64 * 32 * 3:
        raise ValueError(f"Missing field pixels in {png.name}")
    return list(zip(rgb[::3], rgb[1::3], rgb[2::3]))


def dump_thumbnails(out):
    # Probe only: print small PNGs as base64 so the pictures can be read from the log.
    import base64, os
    if not os.environ.get("HOOF_DUMP_SHOTS"):
        return
    for stage in ("field", "walk"):
        png = out / f"first-{stage}.png"
        small = subprocess.check_output(["convert", str(png), "-resize", "200x", "png:-"])
        print(f"SHOT-{stage}-BEGIN")
        data = base64.b64encode(small).decode()
        for i in range(0, len(data), 200):
            print(data[i:i + 200])
        print(f"SHOT-{stage}-END", flush=True)


def verify_field(out):
    dump_thumbnails(out)
    title, home, walk = [field_sample(out / f"first-{stage}.png")
                         for stage in ("title", "field", "walk")]
    for name, before, after in (("title->field", title, home), ("field->walk", home, walk)):
        colours = len(set(after))
        changed = sum(x != y for x, y in zip(before, after))
        print(f"{name}: {colours} colours, {changed}/{len(after)} samples changed", flush=True)
        if colours < 12 or changed < len(after) // 20:
            # Print the sample as coarse colours so a failure can be read from the log.
            print("colours seen:", sorted(set(after))[:16])
            for row in range(0, 32, 2):
                print("".join("%x" % ((r >> 6) << 2 | (g >> 7) << 1 | (b >> 7))
                              for r, g, b in after[row * 64:row * 64 + 64:2]))
            raise ValueError("Expected visible district geometry to change after entering and walking")


def record(card, name, generation):
    data = (card / name).read_bytes()
    if len(data) != 512 or data[:8] != b"HFS1HFW1" or zlib.crc32(data[:508]) != int.from_bytes(data[508:], "little"):
        raise ValueError(f"Invalid Hoof card record {name}")
    if struct.unpack_from("<I", data, 8)[0] != generation:
        raise ValueError(f"Unexpected save generation in {name}")
    x, y, flags = struct.unpack_from("<HHB", data, 436)
    if x <= 224 or y != 864 or flags != 1:
        raise ValueError(f"Expected the walker east of home with kit packed, got {x}, {y}, {flags}")
    return x, y, flags


def home_fixture():
    """An unchanged checkpoint earned by the documented real GBA pad route."""
    wire = (Path(__file__).with_name("fixtures") / "hoof_home_plans.hfs").read_bytes()
    require(hashlib.sha256(wire).hexdigest() == HOME_FIXTURE_SHA256,
            "home-day fixture differs from its recorded controller provenance")
    saved = home_snapshot(wire)
    require(saved["generation"] == 14 and saved["day"] == 0 and saved["serial"] == 28,
            "home-day fixture must precede the founders' first household day")
    require(struct.unpack_from("<HH", wire, 436) == (220, 864) and
            wire[460:464] == b"HFX5" and wire[489:492] == bytes((4, 2, 1)),
            "home-day fixture must be at home after the filed relief order")
    require([person["id"] for person in saved["people"]] == [0, 1] and
            all(person["flags"] & 1 for person in saved["people"]),
            "both original residents must be at home")
    return wire


def card_images(card):
    banks = {name: (card / name).read_bytes() for name in ("FIELDA", "FIELDB")
             if (card / name).is_file()}
    require(banks, "the PS2 run did not leave a Hoof card checkpoint")
    generations = [home_snapshot(wire)["generation"] for wire in banks.values()]
    require(all(zlib.crc32(wire[4:432]) == struct.unpack_from("<I", wire, 432)[0]
                for wire in banks.values()), "embedded HFW1 checkpoint CRC changed")
    require(len(set(generations)) == len(generations), "card generations must be distinct")
    return banks


def newest_bank(banks):
    return max(banks, key=lambda name: home_snapshot(banks[name])["generation"])


def one_save(before, after):
    """Independently require one new generation and an intact rollback bank."""
    old_name = newest_bank(before)
    generation = home_snapshot(before[old_name])["generation"]
    require(len(after) == 2 and
            {home_snapshot(wire)["generation"] for wire in after.values()} ==
            {generation, generation + 1}, "one Start press must commit one new card generation")
    require(after[old_name] == before[old_name], "saving changed the previous committed bank")
    return after[newest_bank(after)]


def home_days(emulator, iso, out, base_env):
    """Drive the ordinary PS2 UI; verify actual libmc bytes, not claimed logs.

    Play!'s Qt build does not send EE printf output to this process's stdout.
    The shared independent wire checker therefore checks the resulting day,
    serial, food, needs, reciprocal activities, story credits and reserved tail.
    """
    folder = out / "home-days"
    folder.mkdir()
    config = folder / "config"
    setup_pad(config)
    env = dict(base_env, XDG_CONFIG_HOME=str(config))
    card = config / "Play Data Files/vfs/mc0/HOOF"
    card.mkdir(parents=True)
    fixture = home_fixture()
    (card / "FIELDA").write_bytes(fixture)

    def boot(name, exercise, save=True):
        before = card_images(card)
        run_disc(emulator, iso, folder, env, True, tag=name, exercise=exercise, save=save)
        after = card_images(card)
        # Keep the exact physical bytes for every separate-process observation.
        checkpoint = folder / name
        checkpoint.mkdir()
        for bank, wire in after.items():
            (checkpoint / bank).write_bytes(wire)
        if save:
            return one_save(before, after)
        require(after == before, "reading home plans changed the memory card")
        return after[newest_bank(after)]

    def cancel(key, shot):
        key("z", 1.2)                       # Holding the opening Cross cannot also accept.
        shot("plans")
        key("x")                            # Circle closes without a household day.
        key("z")
        key("Up")                           # Wrap from supper to Maybe tomorrow.
        shot("tomorrow")
        key("z")

    cancelled = boot("cancel", cancel)
    cancel_state = check_home_cancel(fixture, cancelled)
    # The outer generation and embedded HFW1 CRC change on an ordinary save.
    require(cancelled[12:432] == fixture[12:432] and cancelled[436:508] == fixture[436:508],
            "opening and cancelling plans changed the loaded checkpoint")
    field, plans = [field_sample(folder / f"cancel-{stage}.png") for stage in ("field", "plans")]
    require(len(set(plans)) >= 3 and sum(a != b for a, b in zip(field, plans)) >= len(plans) // 20,
            "Cross did not display the Home Together conversation")

    def supper(key, shot):
        key("z", 1.2)
        shot("plans")
        key("z", 1.2)                       # One held confirmation must spend exactly one day.
        shot("supper")
        key("z", 1.2)                       # Dismiss the result without repeating the meal.

    shared = boot("supper", supper)
    # The founders' fixed day-one encounter must return two kitchen portions;
    # check_home_supper derives and checks all saved effects independently.
    supper_state = check_home_supper(cancelled, shared, kitchen=1)
    supper_banks = card_images(card)

    def routine(key, shot):
        key("z")
        key("Down")                         # Choose Follow our usual routine in the actual menu.
        shot("plans")
        key("z", 1.2)
        shot("routine")
        key("x")

    usual = boot("routine", routine)
    routine_state = check_home_routine(shared, usual)
    before_reading = card_images(card)

    def read_only(key, shot):
        key("z", 1.2)
        shot("plans")
        key("x")
        key("x")                            # Notebook shows the restored household needs.
        shot("needs")
        key("x")
        # Check while the emulator is still running, before run_disc presses
        # Start. Then save live RAM to prove that cold boot restored the data.
        require(card_images(card) == before_reading,
                "reading home plans auto-wrote the card before the explicit save")

    restored = boot("readonly-restart", read_only)
    require(restored[12:432] == usual[12:432] and restored[436:508] == usual[436:508],
            "saving live RAM after cold-boot plans lost the saved home day")

    def care(key, shot):
        key("z", 1.2)
        key("Down")
        key("Down")                         # Rest and eat is the third plan.
        shot("plans")
        key("z", 1.2)                       # One held confirmation spends one day.
        shot("result")
        key("z", 1.2)                       # Dismiss without repeating the care plan.
        key("x")
        shot("needs")
        key("x")

    cared = boot("care", care)
    care_state = check_home_care(restored, cared)
    before_care_reading = card_images(card)

    def care_read_only(key, shot):
        key("z", 1.2)
        key("Down")
        key("Down")
        shot("plans")
        key("x")
        key("x")
        shot("needs")
        key("x")
        require(card_images(card) == before_care_reading,
                "reading the restored care day auto-wrote the memory card")

    care_restored = boot("care-restart", care_read_only)
    require(care_restored[12:432] == cared[12:432] and care_restored[436:508] == cared[436:508],
            "saving cold-boot live RAM lost the recovery day or repeated its resource effects")

    def pantry_cancel(key, shot):
        key("z", 1.2)
        key("Right", 1.2)                  # Held page navigation does not spend a day.
        shot("pantry")
        key("x")
        key("z")
        key("Right")
        key("Up")
        shot("tomorrow")
        key("z", 1.2)

    pantry_cancelled = boot("pantry-cancel", pantry_cancel)
    check_home_cancel(care_restored, pantry_cancelled)

    def shop(key, shot):
        key("z", 1.2)
        key("Right", 1.2)                   # Holding a page direction switches only once.
        shot("pantry")
        key("Left")
        shot("home-plans")
        key("Right")
        key("z", 1.2)
        shot("result")
        key("z", 1.2)
        key("x")
        shot("needs")
        key("x")

    bought = boot("shop", shop)
    shop_state = check_home_shop(pantry_cancelled, bought)
    before_shop_reading = card_images(card)

    def shop_read_only(key, shot):
        key("z", 1.2)
        key("Right")
        shot("pantry")
        key("x")
        key("x")
        shot("needs")
        key("x")
        require(card_images(card) == before_shop_reading,
                "reading the restored pantry auto-wrote the card")

    bought_restored = boot("shop-restart", shop_read_only)
    require(bought_restored[12:432] == bought[12:432] and bought_restored[436:508] == bought[436:508],
            "saving cold-boot live RAM lost provisions, charged again, or changed story credits")
    # Exercise the established R1 Rest shortcut from the same saved supper.
    # This independent card also proves menu routine and R1 have the same result.
    rest_folder = folder / "r1-rest"
    rest_folder.mkdir()
    rest_config = rest_folder / "config"
    setup_pad(rest_config)
    rest_card = rest_config / "Play Data Files/vfs/mc0/HOOF"
    rest_card.mkdir(parents=True)
    for bank, wire in supper_banks.items():
        (rest_card / bank).write_bytes(wire)

    def rest(key, shot):
        key("z")
        shot("plans")
        key("x")
        key("e", 1.2)                       # Mapped DualShock R1; one held rest, no duplicate day.
        key("x")
        shot("needs")
        key("x")

    run_disc(emulator, iso, rest_folder, dict(base_env, XDG_CONFIG_HOME=str(rest_config)),
             True, tag="rest", exercise=rest)
    rested = one_save(supper_banks, card_images(rest_card))
    rest_state = check_home_routine(shared, rested)
    require(rested == usual, "menu routine and R1 Rest produced different saved household state")
    (folder / "summary.json").write_text(json.dumps({
        "fixture_sha256": HOME_FIXTURE_SHA256, "cancelled": cancel_state,
        "supper": supper_state, "routine": routine_state, "r1_rest": rest_state,
        "care": care_state, "care_restored": home_snapshot(care_restored),
        "shop": shop_state, "shop_restored": home_snapshot(bought_restored),
        "restored": home_snapshot(restored), "read_only_phase_left_card_unchanged": True,
        "restored_sha256": hashlib.sha256(restored).hexdigest(),
        "care_restored_sha256": hashlib.sha256(care_restored).hexdigest(),
        "kitchen_return": 1, "processes": 10,
    }, indent=2) + "\n")
    print("PS2 Home Together: cancellation, held supper, menu routine, R1, recovery, shopping and cold-boot persistence passed")


def home_work(emulator, iso, out, base_env):
    """A documented day-zero card branch, driven only through DualShock input."""
    folder = out / "home-work"
    folder.mkdir()
    config = folder / "config"
    setup_pad(config)
    env = dict(base_env, XDG_CONFIG_HOME=str(config))
    card = config / "Play Data Files/vfs/mc0/HOOF"
    card.mkdir(parents=True)
    fixture = home_fixture()
    (card / "FIELDA").write_bytes(fixture)

    def boot(name, exercise):
        before = card_images(card)
        run_disc(emulator, iso, folder, env, True, tag=name, exercise=exercise)
        after = card_images(card)
        checkpoint = folder / name
        checkpoint.mkdir()
        for bank, wire in after.items():
            (checkpoint / bank).write_bytes(wire)
        return one_save(before, after)

    def cancel(key, shot):
        key("q")                           # Mapped DualShock L1 selects Jules.
        key("z", 1.2)
        key("Left Right z", 1.2)           # A page/confirm chord must not commit.
        shot("chord")
        key("x")
        key("z")
        key("Left")
        key("Up")
        shot("tomorrow")
        key("z", 1.2)
        before_preview = card_images(card)
        key("z")
        key("Left")
        shot("preview-plan")
        key("s")                           # Mapped DualShock Select previews the real plan.
        shot("preview-readonly")
        key("x")
        shot("preview-returned")
        key("s")
        shot("preview-save")
        require(card_images(card) == before_preview, "reading work previews auto-wrote the card")
        # run_disc's existing Start save now writes while preview remains open.

    cancelled = boot("cancel", cancel)
    check_home_cancel(fixture, cancelled)

    def practice(key, shot):
        key("z", 1.2)
        key("Left", 1.2)
        shot("plan")
        before_preview = card_images(card)
        key("s")
        shot("preview")
        key("z")
        shot("preview-returned")
        require(card_images(card) == before_preview, "leaving a work preview auto-wrote the card")
        key("Right")
        shot("home-plans")
        key("Left")
        key("z", 1.2)
        shot("result")
        key("z", 1.2)
        key("x")
        shot("needs")
        key("Left")
        shot("household")
        key("Left")
        shot("needs-returned")
        key("x")

    practiced = boot("practice", practice)
    practice_state = check_home_work(cancelled, practiced)
    before_reading = card_images(card)

    def restored_practice(key, shot):
        key("z", 1.2)
        key("Left")
        shot("plan")
        key("x")
        key("x")
        shot("needs")
        key("Left")
        shot("household")
        key("Left")
        key("x")
        require(card_images(card) == before_reading, "reading restored practice auto-wrote the card")

    restored = boot("practice-restart", restored_practice)
    require(restored[12:432] == practiced[12:432] and restored[436:508] == practiced[436:508],
            "cold-boot live save lost practiced skill, needs or credits, or charged again")

    def wages(key, shot):
        key("z")
        key("Down")
        shot("plan")
        key("z", 1.2)
        shot("result")
        key("z", 1.2)
        key("x")
        shot("needs")
        key("x")

    paid = boot("wages", wages)
    paid_state = check_work_routine(restored, paid)
    before_paid_reading = card_images(card)

    def restored_wages(key, shot):
        key("x")
        shot("needs")
        key("x")
        require(card_images(card) == before_paid_reading, "reading later wages auto-wrote the card")

    final = boot("wages-restart", restored_wages)
    require(final[12:432] == paid[12:432] and final[436:508] == paid[436:508],
            "cold-boot live save changed the actual paid workday")
    negatives = check_work_negative_controls(cancelled, practiced, paid)
    for phase, plan, preview in (("cancel", "preview-plan", "preview-readonly"), ("practice", "plan", "preview")):
        before = field_sample(folder / f"{phase}-{plan}.png")
        require(before == field_sample(folder / f"{phase}-preview-returned.png"),
                "returning from preview changed the selected work plan")
        require(before != field_sample(folder / f"{phase}-{preview}.png"),
                "Select did not display a separate plan preview")
    for phase in ("practice", "wages"):
        require(field_sample(folder / f"{phase}-needs.png") == field_sample(folder / f"{phase}-restart-needs.png"),
                "displayed workday needs changed after cold boot")
    require(field_sample(folder / "practice-needs.png") == field_sample(folder / "practice-needs-returned.png"),
            "household overview did not return to the same case file")
    require(field_sample(folder / "practice-household.png") == field_sample(folder / "practice-restart-household.png"),
            "household overview changed after cold restart")
    require(field_sample(folder / "practice-household.png") != field_sample(folder / "practice-needs.png"),
            "Left did not open a distinct household overview")
    (folder / "summary.json").write_text(json.dumps({
        "source_file": "ps2/tests/fixtures/hoof_home_plans.hfs", "source_payload_sha256": HOME_FIXTURE_SHA256,
        "cancelled": home_snapshot(cancelled), "practiced": practice_state, "restored": home_snapshot(restored),
        "paid": paid_state, "paid_restored": home_snapshot(final), "negative_controls": negatives,
        "preview_returns_match": True, "preview_reading_left_card_unchanged": True,
        "processes": 5}, indent=2) + "\n")
    print("PS2 Home Work: cancellation, practice, trained wages and cold live saves passed")


def district_plans(emulator, iso, out, base_env):
    """Walk to real stations, then continue the trained household's plans."""
    summary = {}
    practiced = card_images(out / "home-work/practice")
    for branch, source, plans in (("market", {"FIELDA": home_fixture()}, ("bulk", "shift")),
                                    ("household", practiced, ("learn", "personal", "outing"))):
        folder = out / f"district-{branch}"
        folder.mkdir()
        config = folder / "config"
        setup_pad(config)
        env = dict(base_env, XDG_CONFIG_HOME=str(config))
        card = config / "Play Data Files/vfs/mc0/HOOF"
        card.mkdir(parents=True)
        for bank, wire in source.items():
            (card / bank).write_bytes(wire)

        def boot(name, exercise):
            before = card_images(card)
            run_disc(emulator, iso, folder, env, True, tag=name, exercise=exercise)
            after = card_images(card)
            checkpoint = folder / name
            checkpoint.mkdir()
            for bank, wire in after.items():
                (checkpoint / bank).write_bytes(wire)
            return one_save(before, after)

        before = source[newest_bank(source)]
        for plan in plans:
            if plan == "shift":
                # A separate saved visit proves the completed Lab's menu is
                # read-only before the paid day is allowed to run.
                def lab_cancel(key, shot):
                    key("Down", 32/30)
                    key("Right", 152/30)
                    shot("lab-front")
                    saved = card_images(card)
                    key("z", 1.2)
                    shot("completed-lab-work-plans")
                    key("x")
                    require(card_images(card) == saved, "opening/cancelling Lab work wrote the card")

                cancelled = boot("lab-work-cancel", lab_cancel)
                require(cancelled[12:432] == before[12:432] and cancelled[440:508] == before[440:508],
                        "revisiting the completed Lab changed a day, needs, resources, report credits or rewards")
                x, y = struct.unpack_from("<HH", cancelled, 436)
                require(abs(x - 1248) + abs(y - 864) <= 40, "the read-only Lab visit missed its work station")
                summary["lab-work-cancel"] = home_snapshot(cancelled)
                before = cancelled

            def exercise(key, shot):
                if plan == "bulk":
                    key("Right", 3.5)       # 105 household logic ticks, 420 world units.
                    key("Up", 32/30)
                    shot("market-front")
                elif plan == "shift":
                    shot("lab-work-front")
                elif plan == "learn":
                    key("q")              # L1 switches to Riley before the lesson.

                def choose():
                    key("z")
                    if plan in ("learn", "personal", "outing"):
                        key("e")          # R1 opens the separate household plans.
                    for _ in range(1 if plan in ("bulk", "learn") else 2 if plan == "outing" else 0):
                        key("Down")

                choose()
                shot("plan")
                saved = card_images(card)
                key("s")
                shot("preview")
                key("z")
                shot("preview-returned")
                key("x")
                require(card_images(card) == saved, "reading/cancelling a district plan wrote the card")
                choose()
                key("z", 1.2)
                shot("result")
                key("z", 1.2)
                shot("after-continue")
                key("x")
                shot("needs")
                key("Left")
                shot("household")
                key("x")

            after = boot(plan, exercise)
            # Qt key holds are measured in wall time, so require the exact
            # interaction radius rather than inventing frame-exact movement.
            summary[plan] = check_district_day(before, after, plan, position_tolerance=40)
            require(field_sample(folder / f"{plan}-plan.png") ==
                    field_sample(folder / f"{plan}-preview-returned.png"), "district preview changed the chosen plan")
            require(field_sample(folder / f"{plan}-plan.png") !=
                    field_sample(folder / f"{plan}-preview.png"), "Select did not display the district preview")
            before = after

        def restored(key, shot):
            key("x")
            key("Left")
            shot("household")
            key("x")

        after = boot("restart", restored)
        summary[f"{branch}-restart"] = check_district_restart(before, after)
        require(field_sample(folder / f"{plans[-1]}-household.png") == field_sample(folder / "restart-household.png"),
                "district household needs changed after cold restart")
    (out / "district-plans-state.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("PS2 district plans: market basket, paid shift, shared learning, personal recovery and park outing passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("play", type=Path)
    parser.add_argument("iso", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    config = out / "config"
    setup_pad(config)                       # Fails if the run directory already has a card/profile.
    env = dict(os.environ, XDG_CONFIG_HOME=str(config), QT_QPA_PLATFORM="xcb",
               LIBGL_ALWAYS_SOFTWARE="1", GALLIUM_DRIVER="llvmpipe", ALSOFT_DRIVERS="null")
    disable_key_repeat(out, env)
    card = config / "Play Data Files/vfs/mc0/HOOF"
    run_disc(args.play.resolve(), args.iso.resolve(), out, env, False)
    first = record(card, "FIELDA", 1)
    verify_field(out)
    run_disc(args.play.resolve(), args.iso.resolve(), out, env, True)
    if record(card, "FIELDB", 2) != first:
        raise ValueError("Cold boot did not restore the original walk and kit")
    if record(card, "FIELDA", 1) != first:
        raise ValueError("Second save lost the previous generation")
    print(f"PS2 disc entered the field, earned its kit, walked to {first[:2]}, saved and restored")
    original_banks = card_images(card)
    home_days(args.play.resolve(), args.iso.resolve(), out, env)
    home_work(args.play.resolve(), args.iso.resolve(), out, env)
    district_plans(args.play.resolve(), args.iso.resolve(), out, env)
    require(card_images(card) == original_banks, "home-day checks changed the fresh-game test card")


if __name__ == "__main__":
    main()
