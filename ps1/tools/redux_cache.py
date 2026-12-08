#!/usr/bin/env python3
"""Seal/verify the pinned source emulator cache before any game is launched.

The setup recipe keeps PCSX-Redux's source/resources beside its executable but
installs SDL3 outside that prefix. Copy the SDL runtime into the cache as well.
The manifest records every non-Git file, so a truncated or changed executable,
BIOS, resource or library fails verification instead of being silently reused.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess


MANIFEST = "source-cache.json"


def sha256(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def pins(recipe):
    text = recipe.read_text()
    commit = re.search(r"^REDUX_COMMIT=([0-9a-f]{40})(?:\s|$)", text, re.M)
    sdl = re.search(r"^SDL3_TAG=(release-[0-9.]+)(?:\s|$)", text, re.M)
    if not commit or not sdl:
        raise ValueError("setup recipe has no exact Redux/SDL3 pins")
    return {"version": 1, "commit": commit[1], "sdl_tag": sdl[1],
            "recipe_sha256": sha256(recipe)}


def check_source(prefix, expected):
    head = subprocess.check_output(
        ["git", "-C", str(prefix / "src"), "rev-parse", "HEAD"], text=True).strip()
    if head != expected["commit"] or (prefix / "redux.commit").read_text().strip() != head:
        raise ValueError("cached source/stamp differs from the pinned Redux commit")
    for name in ("pcsx-redux", "openbios.bin", "runtime-lib/libSDL3.so.0"):
        path = prefix / name
        if not path.resolve().is_relative_to(prefix.resolve()) or not path.is_file() or not path.stat().st_size:
            raise ValueError(f"missing, empty or external cached runtime: {name}")
    if not os.access(prefix / "pcsx-redux", os.X_OK):
        raise ValueError("cached emulator is not executable")


def snapshot(prefix):
    files = {}
    for base, dirs, names in os.walk(prefix, followlinks=False):
        dirs[:] = sorted(d for d in dirs if d != ".git")
        for name in sorted(names + [d for d in dirs if (Path(base) / d).is_symlink()]):
            path = Path(base) / name
            rel = path.relative_to(prefix).as_posix()
            if name == ".git" or rel == MANIFEST:
                continue
            if path.is_symlink():
                files[rel] = {"symlink": os.readlink(path)}
            elif path.is_file():
                files[rel] = {"sha256": sha256(path), "size": path.stat().st_size}
            else:
                raise ValueError(f"unexpected cached file type: {rel}")
    return files


def seal(prefix, recipe, sdl_dir, sdl_version):
    expected = pins(recipe)
    if "release-" + sdl_version != expected["sdl_tag"]:
        raise ValueError("installed SDL3 differs from the setup recipe pin")
    runtime = prefix / "runtime-lib"
    runtime.mkdir(exist_ok=True)
    libraries = sorted(sdl_dir.glob("libSDL3.so*"))
    if not libraries:
        raise ValueError("no SDL3 runtime libraries to cache")
    for library in libraries:
        # Dereference the installed links: cached runtime files must survive
        # a fresh runner without the original /usr/local SDL installation.
        shutil.copy2(library, runtime / library.name, follow_symlinks=True)
    check_source(prefix, expected)
    record = {**expected, "files": snapshot(prefix)}
    (prefix / MANIFEST).write_text(json.dumps(record, indent=2, sort_keys=True) + "\n")
    return record


def verify(prefix, recipe):
    expected = pins(recipe)
    record = json.loads((prefix / MANIFEST).read_text())
    if any(record.get(k) != v for k, v in expected.items()):
        raise ValueError("cached emulator pin or setup recipe differs")
    check_source(prefix, expected)
    actual = snapshot(prefix)
    if record.get("files") != actual:
        old = record.get("files", {})
        changed = sorted(k for k in old.keys() | actual.keys() if old.get(k) != actual.get(k))
        raise ValueError("cached runtime contents changed: " + ", ".join(changed[:8]))
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("seal", "verify"))
    parser.add_argument("prefix", type=Path)
    parser.add_argument("--recipe", required=True, type=Path)
    args = parser.parse_args()
    if args.action == "seal":
        sdl_dir = Path(subprocess.check_output(["pkg-config", "--variable=libdir", "sdl3"], text=True).strip())
        sdl_version = subprocess.check_output(["pkg-config", "--modversion", "sdl3"], text=True).strip()
        record = seal(args.prefix, args.recipe, sdl_dir, sdl_version)
    else:
        record = verify(args.prefix, args.recipe)
    print(f"Redux source cache {args.action}: {record['commit']}, {record['sdl_tag']}, "
          f"{len(record['files'])} verified files")
    print(f"{sha256(args.prefix / MANIFEST)}  {args.prefix / MANIFEST}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        raise SystemExit(f"Redux source cache rejected: {exc}")
