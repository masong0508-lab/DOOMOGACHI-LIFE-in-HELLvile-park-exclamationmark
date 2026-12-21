#!/usr/bin/env python3
"""Profile Hoof's PS1 field in PCSX-Redux (CI diagnostic, report only).

usage: profile_field.py --build DIR --out DIR --emu EMU --bios BIOS

Boots the disc on a fresh seeded card, enters the field and samples the
CPU (ps1/harness run.py prof/profend, one PC sample a vsync) while the
walker stands at home and while it walks east, with the frame rate of
each. Prints harness/prof.py's per-function tables."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_card import seed_card  # noqa: E402


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--build", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--emu", required=True)
    p.add_argument("--bios", required=True)
    a = p.parse_args()
    build, out = Path(a.build), Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    run = out / "run"      # run.py empties its --out folder
    run.mkdir(exist_ok=True)
    (run / "pcsx.json").write_text("{}\n")
    card = out / "field.mcd"
    card.write_bytes(seed_card())
    script = out / "profile.txt"
    script.write_text("wait 5\npress A\nwait 30\n"
                      "prof\nfps home\nwait 150\nfpsend home\nprofend home\n"
                      "prof\nfps walk\nhold RIGHT 120\nfpsend walk\nprofend walk\n"
                      "press SELECT\nwait 12\nprof\nfps lower\nwait 150\nfpsend lower\nprofend lower\n")
    subprocess.run([sys.executable, str(ROOT / "ps1/harness/run.py"),
                    "--cue", str(build / "hoof.cue"), "--map", str(build / "hoof.map"),
                    "--out", str(run), "--script", str(script), "--card", str(card),
                    "--emu", a.emu, "--bios", a.bios],
                   env=dict(os.environ, SDL_AUDIODRIVER="dummy", LIBGL_ALWAYS_SOFTWARE="1"),
                   check=True)
    for name in ("home", "walk", "lower"):
        print(f"=== {name}: per-function samples")
        subprocess.run([sys.executable, str(ROOT / "ps1/harness/prof.py"),
                        str(build / "hoof.map"), str(run / f"prof_{name}.txt"), "-n", "30"],
                       check=False)


if __name__ == "__main__":
    main()
