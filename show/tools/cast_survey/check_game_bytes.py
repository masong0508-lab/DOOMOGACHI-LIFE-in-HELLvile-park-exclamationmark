#!/usr/bin/env python3
"""check_game_bytes.py - does roster.json say what the BUILT GAME says? (survey tool, read-only)

READS   show/build/cast_models/roster.json
        core/include/doomo/catalog.h, palette.h        (enum names -> numbers)
        the output of  build/look_model/castdump roster 0 .. 999   (the game's own unpacked records)
WRITES  nothing (prints one summary line, and the first few differences if any)

For every citizen it turns the parsed look (names) back into the 48 DoomoLook bytes and compares them with the
bytes the game returns, and it compares the name, the life stage, the job and the bio.

    show/build/venv/bin/python -B show/build/cast_models/tools/check_game_bytes.py
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT = os.path.abspath(os.path.join(HERE, ".."))
CASTDUMP = os.path.join(OUT, "build", "look_model", "castdump")
INC = os.path.join(ROOT, "core", "include", "doomo")

STAGE = {"adult": 0, "baby": 1, "toddler": 2, "child": 3, "teen": 4, "elder": 5}
# DoomoLook byte order (resident.h) -> (roster key, enum prefix or kind)
ORDER = [("species", "SPECIES_"), ("body", "BODY_"), ("height", int), ("build", int), ("skin", "skin"),
         ("head", "HEAD_"), ("head_size", int), ("eyes", "EYE_"), ("eye_color", "paint"), ("eye_size", int),
         ("eye_spacing", int), ("eye_height", int), ("eye_tilt", int), ("eye_count", int), ("brows", "BROW_"),
         ("brow_height", int), ("nose", "NOSE_"), ("nose_size", int), ("mouth", "MOUTH_"), ("mouth_size", int),
         ("fangs", int), ("hair", "HAIR_"), ("hair_color", "paint"), ("highlight", "paint_or_none"),
         ("facial_hair", "FHAIR_"), ("ears", "EARS_"), ("horns", "HORNS_"), ("horn_color", "paint"),
         ("horn_size", int), ("tail", "TAIL_"), ("wings", "WINGS_"), ("halo", "HALO_"), ("marking", "MARK_"),
         ("marking_color", "paint"), ("cheeks", "cheeks"), ("top", "TOP_"), ("top_color", "paint"),
         ("bottom", "BOTTOM_"), ("bottom_color", "paint"), ("shoes", "SHOES_"), ("shoes_color", "paint"),
         ("hat", "HAT_"), ("hat_color", "paint"), ("accessory", "ACC_"), ("accessory_color", "paint"),
         ("aura", "AURA_"), ("pattern", "PATTERN_"), ("pattern_color", "paint")]


def enums(path):
    """{NAME: value} for every plain enum in a header (implicit and explicit values)."""
    src = re.sub(r"/\*.*?\*/", "", open(path).read(), flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    out = {}
    for body in re.findall(r"enum\s*\w*\s*\{(.*?)\}", src, flags=re.S):
        v = -1
        for item in body.split(","):
            item = item.strip()
            if not item:
                continue
            m = re.match(r"([A-Z_0-9]+)\s*(?:=\s*(.+))?$", item)
            if not m:
                continue
            name, expr = m.groups()
            if expr is not None:
                expr = expr.strip()
                try:
                    v = int(expr, 0)
                except ValueError:
                    v = out.get(expr, v + 1) if re.match(r"^[A-Z_0-9]+$", expr) else eval(
                        re.sub(r"[A-Z_][A-Z_0-9]*", lambda mm: str(out.get(mm.group(0), 0)), expr))
            else:
                v += 1
            out[name] = v
    return out


def main():
    E = enums(os.path.join(INC, "catalog.h"))
    E.update(enums(os.path.join(INC, "palette.h")))
    rows = json.load(open(os.path.join(OUT, "roster.json")))["citizens"]
    ids = [str(r["id"]) for r in rows]
    dump = subprocess.run([CASTDUMP, "roster"] + ids, capture_output=True, text=True, check=True).stdout
    game = {}
    for ln in dump.splitlines():
        p = ln.split("|")
        if len(p) >= 6:
            game[int(p[0])] = p
    bad = []
    for r in rows:
        lk, b = r["look"], []
        for key, kind in ORDER:
            v = lk[key]
            if kind is int:
                b.append(int(v) & 0xFF)
            elif kind == "paint":
                b.append(E["PAINT_" + v])
            elif kind == "paint_or_none":
                b.append(0xFF if v == "NONE" else E["PAINT_" + v])
            elif kind == "skin":
                b.append(E[v] if v.startswith("SKIN_") else 8 + E["PAINT_" + v])
            elif kind == "cheeks":
                b.append(sum(E["CHEEK_" + f] for f in v))
            else:
                b.append(E[kind + v])
        mine = bytes(b).hex()
        g = game.get(r["id"])
        why = []
        if not g:
            why.append("missing from the game's dump")
        else:
            if g[3] != mine:
                diff = [ORDER[i // 2][0] for i in range(0, 96, 2) if g[3][i:i + 2] != mine[i:i + 2]]
                why.append("look bytes differ in " + ",".join(sorted(set(diff))))
            if g[1] != r["name"]:
                why.append("name")
            if int(g[2]) != STAGE[r["life_stage"]]:
                why.append("life stage %s vs %s" % (g[2], r["life_stage"]))
            if g[4] != r["job"] or g[5] != r["bio"]:
                why.append("job or bio")
        if why:
            bad.append("%d %s: %s" % (r["id"], r["name"], "; ".join(why)))
    print("game bytes check: %d citizens, %d with a difference" % (len(rows), len(bad)))
    for x in bad[:10]:
        print("  " + x)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
