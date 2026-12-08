#!/usr/bin/env python3
"""Finite first-person range and pacing route on the canonical original PS1 disc.

COMBAT 3 is the existing perf_combat.txt first-person scene. Normal and Near each
get uninterrupted idle/turning timing windows and 64 completed-frame observations.
The host view_distance_test.c separately exercises an in-frustum fullbright body
under synthetic hot/cool workload; this real route does not place synthetic actors.
"""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
REQUIRED = {"g_loop_frames": 4, "s_view_dist": 4, "g_cam": None,
            "doomo_player": 48, "g_r3stats": 32, "g_perf": 24}
FIELDS = ("frame", "distance", "far_z", "angle", "camera", "hp", "cells",
          "faces", "polys", "sprites", "cpu_us", "view_cpu_us", "prim_bytes", "prims")
MODES = (("normal", 1, 18), ("near", 0, 12))


def check(ok, message):
    if not ok:
        raise ValueError(message)


def symbols(path):
    candidates = {name: [] for name in REQUIRED}
    for line in path.read_text().splitlines():
        p = line.split()
        if len(p) < 4 or p[0] not in candidates:
            continue
        try:
            address, size = int(p[2], 16) & 0xffffffff, int(p[3], 16)
        except ValueError:
            continue
        if REQUIRED[p[0]] is None or size == REQUIRED[p[0]]:
            candidates[p[0]].append({"addr": address, "size": size})
    result = {}
    for name, values in candidates.items():
        check(len(values) == 1, f"{name}: expected one matching symbol, found {values}")
        result[name] = values[0]
    check(result["g_cam"]["size"] >= 132, "unexpected R3Cam layout")
    return result


def route():
    lines = []
    samples = []
    for mode, option, distance in MODES:
        # Explicit first person, Classic controls and Balanced subdivision.
        # No cheats, map edits or synthetic workload are applied to the disc.
        lines += ["release", "seed 1", "opt 11 0", "opt 12 0", "opt 63 0",
                  f"opt 60 {option}", "scene TITLE", "wait 2", "push COMBAT 3",
                  "wait 200", "expect-scene COMBAT", f"fps fp_{mode}_idle",
                  "wait 180", f"fpsend fp_{mode}_idle",
                  f"expect-fps 27 fp_{mode}_idle", f"shot fp_{mode}_idle",
                  "down RIGHT", f"fps fp_{mode}_turn", "wait 180",
                  f"fpsend fp_{mode}_turn", "up RIGHT", "expect-scene COMBAT",
                  f"shot fp_{mode}_turn"]
        for direction in ("RIGHT", "LEFT"):
            lines += ["down " + direction]
            for tick in range(1, 33):
                label = f"{mode}_{direction.lower()}_{tick:02}"
                lines += ["wait 1", "observe " + label]
                samples.append((label, mode, distance))
            lines += ["up " + direction, "expect-scene COMBAT",
                      f"shot fp_{mode}_{direction.lower()}"]
    return "\n".join(lines) + "\n", samples


def inspect(raw, distance):
    values = [int(x) for x in raw.split()]
    check(len(values) == len(FIELDS), "incomplete first-person observation")
    result = dict(zip(FIELDS, values))
    check(result["distance"] == distance, "workload changed the selected draw distance")
    check(result["far_z"] == (distance * 64 * 32300 >> 12),
          "completed camera far plane differs from the selected distance")
    check(result["camera"] == 0 and 0 < result["hp"] <= 200,
          "route left live first-person play")
    check(0 <= result["angle"] < 4096, "invalid camera yaw")
    check(result["cells"] > 0 and result["faces"] > 0 and result["polys"] > 0,
          "completed first-person frame emitted no world geometry")
    check(result["prim_bytes"] > 0 and result["prims"] > 0,
          "completed frame has no GPU primitives")
    check(result["cpu_us"] > 0 and result["view_cpu_us"] > 0,
          "completed frame has no work timing")
    return result


def timing(text):
    windows = {}
    for name, fps, frames, vsyncs in re.findall(
            r"HARNESS: fps (fp_\w+) ([0-9.]+) \((\d+) frames / (\d+) vsyncs\)", text):
        windows[name] = {"fps": float(fps), "frames": int(frames), "vsyncs": int(vsyncs)}
    for name, histogram, worst, ms in re.findall(
            r"HARNESS: gaps (fp_\w+) vsyncs-per-frame histogram (.*?) max (\d+) \(([0-9.]+) ms\)", text):
        check(name in windows, "gap report without a timing window")
        windows[name].update(histogram=histogram, worst_vsyncs=int(worst), worst_ms=float(ms))
    for mode, _, _ in MODES:
        for activity in ("idle", "turn"):
            name = f"fp_{mode}_{activity}"
            check(name in windows and "worst_ms" in windows[name], f"missing {name} timing")
            check(windows[name]["frames"] >= 179 and windows[name]["fps"] > 0,
                  f"incomplete uninterrupted timing window {name}")
    return windows


def self_test():
    valid = [100, 18, 18 * 64 * 32300 >> 12, 80, 0, 100,
             20, 40, 60, 2, 25000, 21000, 4096, 100]
    inspect(" ".join(map(str, valid)), 18)
    failures = 0
    for field, value in ((1, 17), (2, 17 * 64 * 32300 >> 12), (4, 1),
                         (5, 0), (8, 0), (12, 0), (10, 0)):
        bad = valid.copy()
        bad[field] = value
        try:
            inspect(" ".join(map(str, bad)), 18)
        except ValueError:
            failures += 1
    check(failures == 7, "a deliberately broken distance observation passed")
    script, samples = route()
    from run import compile_script
    commands, warnings, _ = compile_script(script.splitlines(), lockstep=True)
    check(not warnings and len(samples) == 128 and
          sum(c.startswith("observe ") for c in commands) == 128,
          "first-person route did not compile completely")
    fake_timing = "\n".join(
        f"HARNESS: fps fp_{mode}_{activity} 30.00 (180 frames / 360 vsyncs)\n"
        f"HARNESS: gaps fp_{mode}_{activity} vsyncs-per-frame histogram 2:180 max 2 (33.3 ms) at frame 100"
        for mode, _, _ in MODES for activity in ("idle", "turn"))
    check(len(timing(fake_timing)) == 4, "missing timing windows")
    print("PS1 first-person observer: valid frame, 7 rejected faults, 128-tick route and 4 timing windows")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--build", type=Path)
    p.add_argument("--out", type=Path)
    p.add_argument("--emu", default="/opt/ps1emu/pcsx-redux")
    p.add_argument("--bios", default="/opt/ps1emu/openbios.bin")
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args()
    if a.self_test:
        self_test()
        return
    if a.build is None or a.out is None:
        p.error("--build and --out are required")
    build, out = a.build.resolve(), a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    check(not any(out.iterdir()), "--out must be empty")
    layout = symbols(build / "doomogachi.map")
    script, samples = route()
    (out / "route.txt").write_text(script)
    (out / "frames").mkdir()
    (out / "frames" / "pcsx.json").write_text("{}\n")
    (out / "layout.json").write_text(json.dumps(layout, indent=2) + "\n")
    (out / "layout.lua").write_text("return {\n" + "".join(
        f"  {name} = {{addr = 0x{value['addr']:08x}, size = {value['size']}}},\n"
        for name, value in layout.items()) + "}\n")
    env = dict(os.environ, PS1_VIEW_LAYOUT=str(out / "layout.lua"),
               SDL_AUDIODRIVER="dummy", LIBGL_ALWAYS_SOFTWARE="1")
    subprocess.run([sys.executable, str(HERE / "run.py"), "--exe", str(build / "doomogachi.exe"),
                    "--cue", str(build / "doomogachi.cue"), "--map", str(build / "doomogachi.map"),
                    "--script", str(out / "route.txt"), "--out", str(out / "frames"),
                    "--observer", str(HERE / "view_distance.lua"),
                    "--emu", a.emu, "--bios", a.bios, "--timeout", "480"], env=env, check=True)
    results = []
    for label, mode, distance in samples:
        try:
            result = inspect((out / "frames" / (label + ".vds")).read_text(), distance)
        except (ValueError, OSError) as error:
            raise ValueError(f"{label}: {error}") from error
        result.update(sample=label, mode=mode)
        results.append(result)
    for mode, _, _ in MODES:
        rows = [r for r in results if r["mode"] == mode]
        check(all(b["frame"] == a["frame"] + 1 for a, b in zip(rows, rows[1:])),
              f"{mode}: turning observations are not consecutive")
        check(len({r["angle"] for r in rows}) >= 24, f"{mode}: camera did not turn")
    windows = timing((out / "frames" / "tty.log").read_text(errors="replace"))
    report = {"coverage": "Original PS1 COMBAT3 first-person; 64 turning ticks each at Normal/Near; finite route",
              "samples": results, "uninterrupted_timing_windows": windows,
              "sampled_cpu_us_mean": sum(r["cpu_us"] for r in results) / len(results),
              "sampled_cpu_us_max": max(r["cpu_us"] for r in results),
              "sampled_view_cpu_us_max": max(r["view_cpu_us"] for r in results)}
    (out / "view-distance.json").write_text(json.dumps(report, indent=2) + "\n")
    print("PS1 first-person: 128 consecutive turning samples across Normal/Near, selected range and world primitives intact")
    for name, window in windows.items():
        print(f"  {name}: {window['fps']:.2f} FPS, worst gap {window['worst_ms']:.1f} ms; {window['histogram']}")
    print(f"  observed CPU work: mean {report['sampled_cpu_us_mean']:.0f} us, max {report['sampled_cpu_us_max']} us")


if __name__ == "__main__":
    main()
