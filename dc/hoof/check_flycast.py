"""Check the disc's VMU container and the distinct Flycast field cameras."""
import json
from pathlib import Path
import subprocess
import sys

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

    captures = {}
    for name in ("title", "park", "overview", "specimen", "notebook", "resumed-notebook", "completed-report", "missing-vmu"):
        with Image.open(build / "shots" / (name + ".png")) as im:
            frame = im.convert("RGB")
        if frame.size != (640, 480) or len(frame.getcolors(640 * 480)) < 4:
            raise ValueError(f"{name}: unexpected or blank Flycast frame")
        captures[name] = frame.crop((0, 65, 640, 350))
    if not ImageChops.difference(captures["park"], captures["overview"]).getbbox():
        raise ValueError("the park camera did not switch to the overview")
    print("Hoof disc: 8 Flycast captures, 2 cameras, both notebook checkpoints on VMU A1 and the missing-VMU prompt")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
