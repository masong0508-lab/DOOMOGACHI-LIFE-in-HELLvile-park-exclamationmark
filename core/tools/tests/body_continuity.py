#!/usr/bin/env python3
"""Run continuity checks with native and actual GBA portrait-cache branches.

First build a native runner, which provides the unchanged core dependencies:
  make -C core -j8 runner BUILD=build-continuity/base
Then run:
  python3 core/tools/tests/body_continuity.py

An already complete native runner tree can be reused with --native-build.
--revision HEAD tests the committed painter/cache against the new regression
tests without modifying the worktree. Each branch gets its own objects and
executable; no native build objects are replaced. DOOMO_LIVE_RESIDENTS=1000
keeps the reused native town ABI, while DOOMO_PLATFORM_GBA selects the real
72-block cache, body scheduling, and five-slice production policy.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import subprocess
import sys


def main() -> int:
    root = Path(__file__).resolve().parents[3]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native-build", type=Path, default=root / "core/build-continuity/base")
    parser.add_argument("--out", type=Path, default=root / "core/build-continuity/fixtures")
    parser.add_argument("--revision", help="read portrait*.c from this Git revision")
    parser.add_argument("--cc", default="gcc")
    args = parser.parse_args()
    native = args.native_build.resolve()
    out = args.out.resolve()
    if not (native / "runner").is_file():
        parser.error(f"build the native runner first: {native / 'runner'}")
    objects = sorted((native / "obj").glob("src/*.o"))
    objects += sorted((native / "obj").glob("gen/*.o"))
    objects += sorted((native / "obj").glob("native/*.o"))
    objects = [p for p in objects if p.name != "runner_main.o" and not p.name.startswith("portrait")]
    if not objects:
        parser.error(f"native core objects are missing from {native / 'obj'}")
    out.mkdir(parents=True, exist_ok=True)
    sources = sorted((root / "core/src").glob("portrait*.c"))
    if args.revision:
        snapshot = out / "snapshot"
        snapshot.mkdir(exist_ok=True)
        copied = []
        for source in sources:
            relative = source.relative_to(root).as_posix()
            content = subprocess.check_output(["git", "show", f"{args.revision}:{relative}"], cwd=root)
            copy = snapshot / source.name
            copy.write_bytes(content)
            copied.append(copy)
        sources = copied
    flags = ["-std=c99", "-O2", "-g", "-Wall", "-Wextra", "-Werror",
             "-DDOOMO_LIVE_RESIDENTS=1000", "-D_POSIX_C_SOURCE=200809L",
             "-I" + str(root / "core/include"), "-I" + str(root / "core/native"),
             "-I" + str(root / "core/src"), "-I" + str(root / "core/tests")]
    failed = 0
    for branch in ("native", "gba"):
        build = out / branch
        build.mkdir(exist_ok=True)
        branch_flags = list(flags)
        own_sources = list(sources) + [root / "core/tests/test_main.c", root / "core/tests/test_body_continuity.c"]
        if branch == "gba":
            branch_flags += ["-DDOOMO_PLATFORM_GBA=1", "-DPORTRAIT_NO_IWRAM=1", "-DBODY_CONTINUITY_GBA=1"]
            own_sources.append(root / "core/tools/tests/body_continuity_clock.c")
        own_objects = []
        for source in own_sources:
            obj = build / (source.stem + ".o")
            subprocess.run([args.cc, *branch_flags, "-c", str(source), "-o", str(obj)], check=True, cwd=root)
            own_objects.append(obj)
        binary = build / "body_continuity"
        subprocess.run([args.cc, "-o", str(binary), *map(str, objects + own_objects)], check=True, cwd=root)
        print(f"=== {branch}: {args.revision or 'worktree'} portrait cache ===", flush=True)
        result = subprocess.run([str(binary), "--tmp", str(build / "testtmp"), "body_continuity"], cwd=root)
        failed |= result.returncode != 0
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
