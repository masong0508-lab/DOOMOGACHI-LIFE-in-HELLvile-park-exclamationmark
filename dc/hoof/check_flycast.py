"""Check the disc's VMU container and the distinct Flycast field cameras."""
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import zlib

from PIL import Image, ImageChops


def main(build):
    vmu = build / "run/system/dc/vmu_save_A1.bin"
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
    if [generation for generation, _ in records] != [5, 6]:
        raise ValueError("the courier and completed-relief checkpoints were not both retained")
    for (generation, wire), relief, funds in zip(records, (bytes([2, 2, 0]), bytes([4, 2, 1])), (60, 80)):
        if (wire[460:468] != b"HFX5" + bytes([1, 1, 1, 2]) or
                wire[488] != 1 or wire[489:492] != relief or struct.unpack_from("<I", wire, 96)[0] != funds):
            raise ValueError(f"generation {generation}: relief, witness credits or household payment changed")

    captures = {}
    names = ["title", "park", "overview", "specimen", "notebook", "resumed-notebook", "completed-report", "missing-vmu",
             "shelter-before", "shelter-after"]
    names += [f"relief-{scene}-page-{page}" for scene in
              ("cancel", "accept", "pack", "deliver", "file", "epilogue", "reloaded") for page in (1, 2)]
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
    print(f"Hoof disc: {len(captures)} Flycast captures, both witnesses, relief handovers and payment, "
          "read-only epilogue restart, 2 cameras, both notebook checkpoints on VMU A1 and the missing-VMU prompt")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
