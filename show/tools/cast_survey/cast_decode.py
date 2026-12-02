#!/usr/bin/env python3
"""cast_decode.py - decode the show's cast data into plain tables (survey tool, cast design pass).

READS   show/series/cast.shw, show/series/looks/*.shw   through the show's OWN resolver
        (show/tools/showtk/art/cast/lookdata.py, imported read-only, no bytecode written),
        show/build/cast_models/roster.json              (tools/roster_parse.py)
        show/build/cast_models/build/look_model/heroes_raw.json   (castdump heroes; optional)
WRITES  show/build/cast_models/cast_looks.json          every char, look and kset, field by field
        show/build/cast_models/build/look_model/render_list.txt   input of `castdump render`

One thing is patched IN MEMORY ONLY: showtk.art.cast.catalog reads the DoomoLook field order with
a pattern that only knows `uint8_t`, and resident.h now declares the 11 build sliders `int8_t`
(CR-SLIDERX, 2026-11-15), so the show's validator stops with "DoomoLook has 37 fields, expected 48".
This script gives it a pattern that accepts both. No file of the show or the game is changed.

    python3 -B show/build/cast_models/tools/cast_decode.py
"""
import collections
import json
import os
import re
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT = os.path.abspath(os.path.join(HERE, ".."))
BUILD = os.path.join(OUT, "build", "look_model")

sys.path.insert(0, os.path.join(ROOT, "show", "tools"))
from showtk.art.cast import catalog as shcat          # noqa: E402

VALIDATOR_BROKEN = None
try:
    shcat.Catalog()
except RuntimeError as e:                              # the int8_t slider fields
    VALIDATOR_BROKEN = str(e)


def _look_order():
    with open(os.path.join(shcat.INC, "resident.h")) as f:
        src = shcat._tp.strip_comments(f.read())
    m = re.search(r"typedef struct DoomoLook \{(.*?)\} DoomoLook;", src, flags=re.S)
    return re.findall(r"\bu?int8_t\s+(\w+)\s*;", m.group(1))


shcat.Catalog._look_order = staticmethod(_look_order)
shcat._CAT = None
from showtk.art.cast import lookdata                   # noqa: E402

LIFE = {"adult": 0, "baby": 1, "toddler": 2, "child": 3, "teen": 4, "elder": 5}


def names(values):
    order = sorted(lookdata.FIELDS, key=lambda k: lookdata.catalog().look_order.index(lookdata.FIELDS[k][0]))
    out = collections.OrderedDict()
    for k in order:
        out[k] = lookdata.value_name(k, values[k])
    return out


def short(v):
    """PAINT_HONEY -> HONEY, EYE_ROUND -> ROUND, SKIN_TAN stays SKIN_TAN (as the roster text writes it)"""
    if v.startswith("SKIN_"):
        return v
    for p in ("SPECIES_", "BODY_", "HEAD_", "EYE_", "BROW_", "NOSE_", "MOUTH_", "HAIR_", "FHAIR_", "EARS_",
              "HORNS_", "TAIL_", "WINGS_", "HALO_", "MARK_", "TOP_", "BOTTOM_", "SHOES_", "HAT_", "ACC_",
              "AURA_", "PATTERN_", "PAINT_"):
        if v.startswith(p):
            return v[len(p):]
    if v == "CHEEK_NONE":
        return ""
    return ",".join(x[len("CHEEK_"):] if x.startswith("CHEEK_") else x for x in v.split(","))


def main():
    bible = lookdata.Bible()
    with open(os.path.join(OUT, "roster.json")) as f:
        roster = {c["id"]: c for c in json.load(f)["citizens"]}
    heroes = []
    hp = os.path.join(BUILD, "heroes_raw.json")
    if os.path.exists(hp):
        with open(hp) as f:
            heroes = json.load(f)

    out = collections.OrderedDict()
    out["validator_error_before_the_in_memory_fix"] = VALIDATOR_BROKEN
    out["resolver_errors"] = bible.errors
    render = []

    def base_roster(lk_id):
        """the roster citizen a look chain starts from, or None"""
        seen = set()
        while lk_id in bible.looks and lk_id not in seen:
            seen.add(lk_id)
            b = bible.looks[lk_id].base[0] if bible.looks[lk_id].base else ""
            m = re.match(r"^roster:(\d+)$", b)
            if m:
                return int(m.group(1))
            m = re.match(r"^(?:look|show):([\w-]+)$", b)
            if not m:
                return None
            lk_id = m.group(1)
        return None

    # ---- looks ----
    looks = collections.OrderedDict()
    for lid, lk in bible.looks.items():
        if lk.values is None:
            continue
        vals = names(lk.values)
        rid = base_roster(lid)
        diff = collections.OrderedDict()
        if rid is not None:
            rl = roster[rid]["look"]
            for k, v in vals.items():
                rv = rl[k]
                rv = ",".join(rv) if isinstance(rv, list) else str(rv)
                if (sorted(short(v).split(",")) != sorted(rv.split(","))) if k == "cheeks" else (short(v) != rv):
                    diff[k] = {"roster": rv, "show": short(v)}
        looks[lid] = {"where": lk.where, "base": lk.base[0] if lk.base else None, "base_where": lk.base[1] if lk.base else None,
                      "age": lk.age, "tags": lk.tags, "note": lk.note,
                      "overrides": [{"key": k, "value": v, "where": w} for k, v, w in lk.over],
                      "roster": rid, "changed_from_roster": diff,
                      "values": {k: short(v) for k, v in vals.items()}, "hex": lk.pack().hex()}
    out["looks"] = looks

    # ---- chars ----
    chars = collections.OrderedDict()
    for cid in bible.order:
        c = bible.chars[cid]
        o = {k: v[0] for k, v in c.opts.items()}
        row = collections.OrderedDict()
        row["where"] = c.where
        row["name"] = o.get("name", "")
        row["look_ref"] = o.get("look", o.get("sprite", ""))
        row["age"] = o.get("age", "")
        row["tags"] = o.get("tags", "").split(",") if o.get("tags") else []
        row["kinds"] = o.get("kinds", "").split(",") if o.get("kinds") else []
        row["voice"] = o.get("voice", "")
        for k in ("squash", "phase", "idle", "first", "register", "note"):
            row[k] = o.get(k, "")
        row["roster"] = int(o["roster"]) if "roster" in o else None
        if c.look:
            vals = names(c.look.values)
            row["values"] = {k: short(v) for k, v in vals.items()}
            row["hex"] = c.look.pack().hex()
            rid = row["roster"]
            if rid is not None:
                r = roster[rid]
                row["roster_name"] = r["name"]
                row["roster_job"] = r["job"]
                row["roster_bio"] = r["bio"]
                row["roster_life_stage"] = r["life_stage"]
                row["roster_traits"] = r["traits"]
                row["roster_flags"] = r["flags"]
                row["roster_pronoun"] = r["pronoun"]
                row["roster_source"] = r["source"]
                diff = collections.OrderedDict()
                for k, v in vals.items():
                    rv = r["look"][k]
                    rv = ",".join(rv) if isinstance(rv, list) else str(rv)
                    if (sorted(short(v).split(",")) != sorted(rv.split(","))) if k == "cheeks" else (short(v) != rv):
                        diff[k] = {"roster": rv, "show": short(v)}
                row["changed_from_roster"] = diff
            # pictures: as the show engine draws it (every show resident is stage ADULT, show_cast.c) ...
            render.append("show_%s|0|1|0|%s" % (cid, row["hex"]))
            # ... and as the GAME draws that citizen (their own roster look and roster stage)
            if rid is not None:
                r = roster[rid]
                rl = lookdata.Look("r", "")
                rl.values = dict(lookdata.roster()[rid][1])
                render.append("game_%s_r%d|%d|1|0|%s" % (cid, rid, LIFE[r["life_stage"]], rl.pack().hex()))
        chars[cid] = row
    out["chars"] = chars
    # possessed Bonejangles: a state, never another look
    if "bonejangles" in chars and "hex" in chars["bonejangles"]:
        render.append("show_bonejangles_possessed|0|2|0|%s" % chars["bonejangles"]["hex"])
    # looks no char uses directly (storybook crowd kids): draw them as children are drawn in the show (raw)
    for lid, lk in looks.items():
        if lid.startswith("sb_"):
            render.append("show_%s|0|1|0|%s" % (lid, lk["hex"]))
    # the game's hero presets (hero.c)
    for h in heroes:
        render.append("game_hero_%s|0|1|0|%s" % (h["key"], h["look"]))

    # ---- ksets ----
    ksets = collections.OrderedDict()
    for kid, ks in bible.ksets.items():
        members = []
        for m in ks.members:
            if m[0] == "roster":
                r = roster[m[1]]
                members.append({"roster": m[1], "name": r["name"], "species": r["species"], "job": r["job"],
                                "life_stage": r["life_stage"], "district": r["district"], "pronoun": r["pronoun"],
                                "body": r["look"]["body"], "skin": r["look"]["skin"], "top": r["look"]["top"],
                                "top_color": r["look"]["top_color"], "hat": r["look"]["hat"],
                                "accessory": r["look"]["accessory"],
                                "kid_look_problems": r.get("kid_look_problems")})
            elif m[0] == "look":
                lk = looks[m[1]]
                members.append({"look": m[1], "species": lk["values"]["species"], "age": lk["age"],
                                "skin": lk["values"]["skin"], "top": lk["values"]["top"],
                                "top_color": lk["values"]["top_color"]})
            else:
                members.append({"gen_seed": m[1], "hell": m[2], "species": m[3]})
        sp = collections.Counter(m.get("species") for m in members)
        ksets[kid] = {"where": ks.where, "age": ks.age, "register": ks.register, "note": ks.note,
                      "k": len(members), "species": dict(sp.most_common()), "members": members}
    out["ksets"] = ksets
    # ---- the game's hero presets, decoded with the same names ----
    PRON = ["THEY", "SHE", "HE", "IT", "XE"]
    order = lookdata.catalog().look_order
    by_struct = {lookdata.FIELDS[k][0]: k for k in lookdata.FIELDS}
    hs = collections.OrderedDict()
    for h in heroes:
        raw = bytes.fromhex(h["look"])
        vals = {by_struct[f]: raw[i] for i, f in enumerate(order)}
        hs[h["key"]] = {"name": h["name"], "source": "core/src/hero.c hero_preset()", "pronoun": PRON[h["pronoun"]],
                        "stage": h["stage"], "persona_type": h["persona_type"], "voice": h["voice"],
                        "persona": h["persona"], "title": h.get("title", ""), "hex": h["look"],
                        "values": {k: short(v) for k, v in names(vals).items()}}
    out["game_heroes"] = hs
    named_ids = sorted({c["roster"] for c in chars.values() if c.get("roster") is not None})
    in_ksets = sorted({m["roster"] for k in ksets.values() for m in k["members"] if "roster" in m})
    out["named_cast_roster_ids"] = named_ids
    out["crowd_roster_ids"] = in_ksets
    out["named_cast_in_a_kset"] = sorted(set(named_ids) & set(in_ksets))

    os.makedirs(BUILD, exist_ok=True)
    with open(os.path.join(OUT, "cast_looks.json"), "w") as f:
        json.dump(out, f, indent=1)
        f.write("\n")
    with open(os.path.join(BUILD, "render_list.txt"), "w") as f:
        f.write("\n".join(render) + "\n")
    print("validator before fix:", VALIDATOR_BROKEN)
    print("%d looks, %d chars, %d ksets, %d resolver errors, %d sheets to render" % (
        len(looks), len(chars), len(ksets), len(bible.errors), len(render)))
    for e in bible.errors:
        print("  ERROR", e)
    return 0


if __name__ == "__main__":
    sys.exit(main())
