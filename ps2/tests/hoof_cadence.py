"""Measure the shipping Hoof ISO through the Linux Play! Qt/OpenGL swap path."""
import argparse
import csv
import os
from pathlib import Path
import subprocess
import time

from hoof_play import setup_pad


def refresh_count(trace):
    if not trace.exists():
        return 0
    return max(0, trace.read_bytes().count(b"\n") - 1)


def wait_refreshes(trace, target):
    deadline = time.monotonic() + 90
    while refresh_count(trace) < target:
        if time.monotonic() >= deadline:
            raise TimeoutError("Play! did not present the requested number of fields")
        time.sleep(.008)


def measure(trace, windows):
    with trace.open(newline="") as file:
        swaps = [(float(row["time"]), row["field_hash"]) for row in csv.DictReader(file)]
    all_swaps = all_changes = 0
    elapsed = 0
    passed = True
    for key, start, stop in windows:
        frames = swaps[start:stop]
        if len(frames) < 100:
            raise ValueError(f"{key} had fewer than 100 measured refreshes")
        intervals = len(frames) - 1
        changes = sum(a[1] != b[1] for a, b in zip(frames, frames[1:]))
        duration = frames[-1][0] - frames[0][0]
        print(f"{key}: {changes}/{intervals} refreshes changed, {changes / duration:.2f} wall fps")
        passed &= changes >= .97 * intervals
        all_swaps += intervals
        all_changes += changes
        elapsed += duration
    print(f"Total {all_changes}/{all_swaps}, {all_changes / elapsed:.2f} wall fps")
    if not passed:
        raise SystemExit("perspective movement fell below 97% of display refresh")


def record(emulator, iso, out):
    config = out / "config"
    setup_pad(config)
    trace = out / "swaps.csv"
    probe = out / "swap.so"
    subprocess.run([os.environ.get("CC", "cc"), "-O2", "-shared", "-fPIC",
                    Path(__file__).with_name("hoof_swap_probe.c"), "-o", probe, "-lGL", "-ldl"],
                   check=True)
    env = dict(os.environ, XDG_CONFIG_HOME=str(config), QT_QPA_PLATFORM="xcb",
               LIBGL_ALWAYS_SOFTWARE="1", GALLIUM_DRIVER="llvmpipe", ALSOFT_DRIVERS="null",
               HOOF_REFRESH_TRACE=str(trace), LD_PRELOAD=str(probe))
    windows = []

    def key(name, fields):
        subprocess.run(["xdotool", "keydown", name], check=True)
        start = refresh_count(trace)
        wait_refreshes(trace, start + fields)
        subprocess.run(["xdotool", "keyup", name], check=True)
        return start, start + fields

    with (out / "emulator.log").open("wb") as log:
        app = subprocess.Popen([emulator, "--disc", iso], env=env, stdout=log, stderr=log)
        try:
            ids = subprocess.check_output(["xdotool", "search", "--sync", "--onlyvisible",
                                           "--name", "Play! -"], text=True, timeout=45)
            window = ids.splitlines()[-1]
            # Keep the full 240x160 game visible while limiting software GL readback.
            subprocess.run(["xdotool", "windowsize", "--sync", window, "520", "418"], check=True)
            subprocess.run(["xdotool", "windowfocus", "--sync", window], check=True)
            wait_refreshes(trace, 360)
            key("z", 12)  # enter home
            wait_refreshes(trace, refresh_count(trace) + 24)
            key("z", 12)  # collect kit
            wait_refreshes(trace, refresh_count(trace) + 24)
            # Walk from home to the northbound path, up to the rim and back.
            # Count emulated fields so host load cannot turn early into a wall.
            for name, fields in [("Right", 416), ("Up", 256), ("Down", 256), ("Left", 392)]:
                start, stop = key(name, fields)
                windows.append((name, start + 12, stop - 12))
                wait_refreshes(trace, refresh_count(trace) + 16)
        finally:
            app.terminate()
            try:
                app.wait(timeout=5)
            except subprocess.TimeoutExpired:
                app.kill()
                app.wait()
    with (out / "windows.csv").open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["direction", "first_swap_index", "end_swap_index"])
        writer.writerows(windows)
    measure(trace, windows)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("emulator", "iso", "out"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    record(args.emulator.resolve(), args.iso.resolve(), args.out.resolve())
