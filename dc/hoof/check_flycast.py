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
from home_day_checks import home_events, check_home_cancel, check_home_supper, check_home_routine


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
    routine = vmu_records(final_vmu)
    if [g for g, _ in home] != [7, 8] or [g for g, _ in routine] != [8, 9]:
        raise ValueError("home cancellation, supper and routine checkpoints did not alternate once per save")
    if home[1][1] != routine[0][1]:
        raise ValueError("saving the routine changed the prior supper checkpoint")
    if final_vmu.read_bytes() != (build / "home-day-routine-vmu.bin").read_bytes():
        raise ValueError("a read-only home visit changed the physical VMU")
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
    (build / "home-day-state.json").write_text(json.dumps({"cancelled": cancel_state,
        "supper": supper_state, "routine": routine_state, "kitchen_return": events[0][-1]}, indent=2) + "\n")

    captures = {}
    names = ["title", "park", "overview", "specimen", "notebook", "resumed-notebook", "completed-report", "missing-vmu",
             "shelter-before", "shelter-after"]
    names += [f"relief-{scene}-page-{page}" for scene in
              ("cancel", "accept", "pack", "deliver", "file", "epilogue", "reloaded") for page in (1, 2)]
    names += ["home-plans", "home-tomorrow", "home-plans-before-supper", "home-supper",
              "home-plans-reloaded", "home-routine-notebook", "home-saved-plans", "home-saved-needs"]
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
    print(f"Hoof disc: {len(captures)} Flycast captures, both witnesses, relief handovers and payment, "
          "home-day cancellation/supper/rest and read-only cold restart, 2 cameras, "
          "both notebook checkpoints on VMU A1 and the missing-VMU prompt")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
