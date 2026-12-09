"""Check the disc's VMU container and the distinct Flycast field cameras."""
import importlib.util
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "sequel/slice"))
from home_day_checks import (home_snapshot, home_events, check_home_cancel, check_home_supper,
                             check_home_routine, check_home_care, check_home_shop)


def vmu_records(vmu):
    checker = Path(__file__).resolve().parents[1] / "harness/vmu_check.py"
    result = subprocess.check_output(
        [sys.executable, checker, vmu, "--expect", "HOOF0.VMS", "--expect", "HOOF1.VMS", "--json"], text=True
    )
    files = json.loads(result)["files"]
    for bank in ("HOOF0.VMS", "HOOF1.VMS"):
        checkpoint = next(f for f in files if f["name"] == bank)
        if (checkpoint["app_id"], checkpoint["data_len"], checkpoint["blocks"]) != ("BORE HOOF", 512, 3):
            raise ValueError(f"wrong notebook container: {checkpoint}")
    if any(f["name"].startswith("DOOMO") for f in files):
        raise ValueError("first-game files appeared on the fresh Hoof VMU")

    # Inspect the physical payloads independently of the game's decoder.
    spec = importlib.util.spec_from_file_location("vmu_check", checker)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    volume = module.Vmu(vmu.read_bytes())
    records = []
    for checkpoint in files:
        if checkpoint["name"] not in ("HOOF0.VMS", "HOOF1.VMS"):
            continue
        blocks, error = volume.chain(checkpoint["first"], checkpoint["blocks"])
        if error:
            raise ValueError(error)
        data = b"".join(volume.block(block) for block in blocks)
        offset = checkpoint["data_off"]
        wire = data[offset:offset + 512]
        if wire[:8] != b"HFS1HFW1" or zlib.crc32(wire[:508]) != struct.unpack_from("<I", wire, 508)[0]:
            raise ValueError("damaged Hoof record inside the VMS container")
        records.append((struct.unpack_from("<I", wire, 8)[0], wire))
    records.sort()
    return records


def main(build):
    relief = vmu_records(build / "relief-saved-vmu.bin")
    if [generation for generation, _ in relief] != [5, 6]:
        raise ValueError("the courier and completed-relief checkpoints were not both retained")
    for (generation, wire), credits, funds in zip(relief, (bytes([2, 2, 0]), bytes([4, 2, 1])), (60, 80)):
        if (wire[460:468] != b"HFX5" + bytes([1, 1, 1, 2]) or
                wire[488] != 1 or wire[489:492] != credits or struct.unpack_from("<I", wire, 96)[0] != funds):
            raise ValueError(f"generation {generation}: relief, witness credits or household payment changed")

    home = vmu_records(build / "home-day-saved-vmu.bin")
    final_vmu = build / "run/system/dc/vmu_save_A1.bin"
    routine = vmu_records(build / "home-day-routine-vmu.bin")
    if [g for g, _ in home] != [7, 8] or [g for g, _ in routine] != [8, 9]:
        raise ValueError("home cancellation, supper and routine checkpoints did not alternate once per save")
    if home[1][1] != routine[0][1]:
        raise ValueError("saving the routine changed the prior supper checkpoint")
    cancel_state = check_home_cancel(relief[1][1], home[0][1])
    home_log = (build / "home-day.log").read_text(errors="replace")
    events = home_events(home_log)
    if len(events) != 1 or events[0][0] != "supper":
        raise ValueError("held input or cancellation committed an extra home plan")
    supper_state = check_home_supper(home[0][1], home[1][1], events[0][-1])
    if events[0][1:4] != (supper_state["day"], supper_state["food"], supper_state["serial"]):
        raise ValueError("the live supper result and physical VMU disagree")
    openings = re.findall(r"Hoof: home plans opened day=(\d+) actor=(\d+) serial=(\d+)", home_log)
    if len(openings) != 3 or len(set(openings)) != 1:
        raise ValueError("reading, B or Maybe tomorrow changed the pending household day")
    if tuple(map(int, openings[0])) != (cancel_state["day"], 0, cancel_state["serial"]):
        raise ValueError("the cancelled menu did not save its original household event")
    routine_state = check_home_routine(home[1][1], routine[1][1])
    for name in ("home-day-routine.log", "home-day-readonly.log"):
        if home_events((build / name).read_text(errors="replace")):
            raise ValueError(f"{name}: reading plans repeated a meal")

    care = vmu_records(build / "home-day-care-vmu.bin")
    restored = vmu_records(build / "home-day-care-restored-vmu.bin")
    if [g for g, _ in care] != [9, 10] or [g for g, _ in restored] != [10, 11]:
        raise ValueError("the recovery day and cold-boot live save must each advance one generation")
    if routine[1][1] != care[0][1] or care[1][1] != restored[0][1]:
        raise ValueError("a recovery-day save changed the prior committed VMU record")
    care_events = home_events((build / "home-day-care.log").read_text(errors="replace"))
    if len(care_events) != 1 or care_events[0][0] != "care":
        raise ValueError("held input repeated the recovery day")
    care_state = check_home_care(routine[1][1], care[1][1], care_events[0][-1])
    if care_events[0][1:4] != (care_state["day"], care_state["food"], care_state["serial"]):
        raise ValueError("the live recovery result and physical VMU disagree")
    if home_events((build / "home-day-care-restart.log").read_text(errors="replace")):
        raise ValueError("reading restored care plans repeated a household day")
    if (restored[1][1][12:432] != care[1][1][12:432] or
            restored[1][1][436:508] != care[1][1][436:508]):
        raise ValueError("cold-boot live RAM lost the recovery day or changed its story credits")
    bought = vmu_records(build / "home-day-shop-vmu.bin")
    bought_restored = vmu_records(final_vmu)
    if [g for g, _ in bought] != [11, 12] or [g for g, _ in bought_restored] != [12, 13]:
        raise ValueError("shopping and its cold live save must each advance one generation")
    if restored[1][1] != bought[0][1] or bought[1][1] != bought_restored[0][1]:
        raise ValueError("saving provisions changed the prior VMU checkpoint")
    shop_log = (build / "home-day-shop.log").read_text(errors="replace")
    shop_events = home_events(shop_log)
    if len(shop_events) != 1 or shop_events[0][0] != "shop":
        raise ValueError("page/confirm chord, held controls or pantry cancellation spent an extra day")
    shop_state = check_home_shop(restored[1][1], bought[1][1], shop_events[0][-1])
    if shop_events[0][1:4] != (shop_state["day"], shop_state["food"], shop_state["serial"]):
        raise ValueError("the live shopping result and physical VMU disagree")
    openings = re.findall(r"Hoof: home plans opened day=(\d+) actor=(\d+) serial=(\d+)", shop_log)
    if len(openings) != 3 or len(set(openings)) != 1:
        raise ValueError("opening/cancelling pantry plans changed the pending household day")
    if home_events((build / "home-day-shop-restart.log").read_text(errors="replace")):
        raise ValueError("reading restored provisions repeated a shopping day")
    if (bought_restored[1][1][12:432] != bought[1][1][12:432] or
            bought_restored[1][1][436:508] != bought[1][1][436:508]):
        raise ValueError("cold-boot live RAM lost provisions, charged again, or changed story credits")
    (build / "home-day-state.json").write_text(json.dumps({"cancelled": cancel_state,
        "supper": supper_state, "routine": routine_state, "care": care_state,
        "care_restored": home_snapshot(restored[1][1]), "shop": shop_state,
        "shop_restored": home_snapshot(bought_restored[1][1]), "kitchen_return": events[0][-1]}, indent=2) + "\n")

    captures = {}
    names = ["title", "park", "overview", "specimen", "notebook", "resumed-notebook", "completed-report", "missing-vmu",
             "shelter-before", "shelter-after"]
    names += [f"relief-{scene}-page-{page}" for scene in
              ("cancel", "accept", "pack", "deliver", "file", "epilogue", "reloaded") for page in (1, 2)]
    names += ["home-plans", "home-tomorrow", "home-plans-before-supper", "home-supper",
              "home-plans-reloaded", "home-routine-notebook", "home-saved-plans", "home-saved-needs",
              "home-care-plan", "home-care-result", "home-care-needs",
              "home-care-plans-restored", "home-care-needs-restored",
              "home-pantry-chord", "home-pantry-cancel", "home-pantry-plan", "home-plans-from-pantry",
              "home-shop-result", "home-shop-needs", "home-pantry-restored", "home-shop-needs-restored"]
    for name in names:
        with Image.open(build / "shots" / (name + ".png")) as im:
            frame = im.convert("RGB")
        if frame.size != (640, 480) or len(frame.getcolors(640 * 480)) < 4:
            raise ValueError(f"{name}: unexpected or blank Flycast frame")
        captures[name] = frame
    viewport = (0, 65, 640, 350)
    if not ImageChops.difference(captures["park"].crop(viewport), captures["overview"].crop(viewport)).getbbox():
        raise ValueError("the park camera did not switch to the overview")
    for scene in ("accept", "pack", "deliver", "file", "epilogue"):
        if not ImageChops.difference(captures[f"relief-{scene}-page-1"], captures[f"relief-{scene}-page-2"]).getbbox():
            raise ValueError(f"{scene}: the two relief pages are identical")
    for page in (1, 2):
        if ImageChops.difference(captures[f"relief-epilogue-page-{page}"], captures[f"relief-reloaded-page-{page}"]).getbbox():
            raise ValueError("the completed note changed after a read-only cold boot")
    shelter = [captures[name].crop(viewport) for name in ("shelter-before", "shelter-after")]
    if not ImageChops.difference(*shelter).getbbox():
        raise ValueError("delivering the linens did not change the shelter view")
    if not ImageChops.difference(captures["home-plans"], captures["home-supper"]).getbbox():
        raise ValueError("the household plan did not show its supper result")
    if ImageChops.difference(captures["home-routine-notebook"], captures["home-saved-needs"]).getbbox():
        raise ValueError("the saved household needs changed after the read-only cold boot")
    if not ImageChops.difference(captures["home-care-plan"], captures["home-care-result"]).getbbox():
        raise ValueError("the recovery plan did not display its result")
    if ImageChops.difference(captures["home-care-needs"], captures["home-care-needs-restored"]).getbbox():
        raise ValueError("displayed recovery needs changed after cold boot")
    if not ImageChops.difference(captures["home-pantry-plan"], captures["home-shop-result"]).getbbox():
        raise ValueError("the pantry plan did not display its shopping result")
    if ImageChops.difference(captures["home-shop-needs"], captures["home-shop-needs-restored"]).getbbox():
        raise ValueError("displayed shopping needs changed after cold boot")
    print(f"Hoof disc: {len(captures)} Flycast captures, both witnesses, relief handovers and payment, "
          "home-day cancellation/supper/rest/recovery/shopping and cold restart, 2 cameras, "
          "both notebook checkpoints on VMU A1 and the missing-VMU prompt")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
