#!/usr/bin/env python3
"""catalog_dump.py - the game's part catalog as one table (survey tool, cast design pass).

READS  core/data/parts/catalog/*.txt  (format: tools/partcat_build.py header),
       core/data/look/fields.txt      (the 384-bit gene: field widths),
       core/include/doomo/catalog.h   (the classic enum names, for the v1 counts)
WRITES show/build/cast_models/look_catalog.json   every slot, every value: name, set, tags, state
       show/build/cast_models/look_catalog.md     the same as tables (pasted into the report)

    python3 -B show/build/cast_models/tools/catalog_dump.py
"""
import collections
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
CAT = os.path.join(ROOT, "core", "data", "parts", "catalog")
OUT = os.path.abspath(os.path.join(HERE, ".."))
META = ("tags.txt", "hides.txt", "sets.txt", "costs.txt", "planned.txt")

# creator tab order (docs/CREATOR.md "The tabs"), then the gene-only and deep slots
ORDER = ["species", "body", "fur_pattern", "head", "eyes", "pupil", "sclera", "lash", "lid", "liner",
         "bags", "brows", "nose", "mouth", "ears", "ear_fold", "blush", "freckle", "mole", "scar",
         "hair", "beard", "horns", "tail", "wings", "halo", "marking", "aura", "top", "outer", "print",
         "bottom", "legwear", "shoes", "hat", "hood", "glasses", "accessory"]


def toks(line):
    out = []
    for m in re.finditer(r'(\w+)="([^"]*)"|"([^"]*)"|(\S+)', line):
        if m.group(1) is not None:
            out.append(("w", "%s=%s" % (m.group(1), m.group(2))))
        elif m.group(3) is not None:
            out.append(("q", m.group(3)))
        else:
            out.append(("w", m.group(4)))
    return out


def strip_comment(s):
    out, q = [], False
    for ch in s:
        if ch == '"':
            q = not q
        if ch == "#" and not q:
            break
        out.append(ch)
    return "".join(out).strip()


def gene_fields():
    out = collections.OrderedDict()
    with open(os.path.join(ROOT, "core", "data", "look", "fields.txt")) as f:
        for line in f:
            s = strip_comment(line)
            if s:
                name, bits = s.split()
                out[name] = int(bits)
    return out


def load():
    genes = gene_fields()
    sets = collections.OrderedDict()
    with open(os.path.join(CAT, "sets.txt")) as f:
        for line in f:
            s = strip_comment(line)
            if not s:
                continue
            t = toks(s)
            key = t[1][1]
            name = [x[1] for x in t if x[0] == "q"]
            kv = dict(x[1].split("=", 1) for x in t if x[0] == "w" and "=" in x[1])
            sets[key] = {"name": name[0], "theme": kv.get("theme", ""), "reward": kv.get("reward") == "yes",
                         "blurb": name[1] if len(name) > 1 else ""}
    slots = collections.OrderedDict()
    for fn in sorted(os.listdir(CAT)):
        if not fn.endswith(".txt") or fn in META:
            continue
        slot = None
        with open(os.path.join(CAT, fn)) as f:
            for ln, line in enumerate(f, 1):
                s = strip_comment(line)
                if not s:
                    continue
                t = toks(s)
                kv = dict(x[1].split("=", 1) for x in t if x[0] == "w" and "=" in x[1])
                if t[0][1] == "slot":
                    key = t[1][1]
                    field = kv.get("list") or kv.get("deep")
                    slot = {"key": key, "file": "core/data/parts/catalog/" + fn, "name": kv.get("name", key),
                            "kind": "deep" if "deep" in kv else ("species" if field == "species" else "gene"),
                            "field": field, "bits": genes.get(field), "method": kv.get("method", "P"),
                            "target": int(kv.get("target", 0)), "gate": kv.get("gate", ""),
                            "shapes": kv.get("shapes", "").split(",") if kv.get("shapes") else [], "parts": []}
                    slots[key] = slot
                    continue
                value = int(t[0][1])
                name = [x[1] for x in t if x[0] == "q"][0]
                slot["parts"].append({"value": value, "name": name, "set": kv.get("set", ""),
                                      "tags": kv.get("tags", "").split(","), "age": kv.get("age", "all"),
                                      "method": kv.get("method", slot["method"]),
                                      "state": kv.get("state", "live"), "shape": kv.get("shape", ""),
                                      "hides": kv.get("hides", ""), "line": ln})
    for s in slots.values():
        s["parts"].sort(key=lambda p: p["value"])
        s["live"] = sum(1 for p in s["parts"] if p["state"] == "live")
        s["hidden"] = sum(1 for p in s["parts"] if p["state"] == "hidden")
        s["other"] = len(s["parts"]) - s["live"] - s["hidden"]
    return genes, sets, slots


def main():
    genes, sets, slots = load()
    keys = [k for k in ORDER if k in slots] + [k for k in slots if k not in ORDER]
    data = {"gene_fields": genes, "sets": sets, "slots": [slots[k] for k in keys]}
    with open(os.path.join(OUT, "look_catalog.json"), "w") as f:
        json.dump(data, f, indent=1)
        f.write("\n")
    md = []
    tot_live = tot_hidden = tot = 0
    md.append("| slot (creator row) | stored in | bits | live | hidden | test | catalog file |")
    md.append("|---|---|--:|--:|--:|--:|---|")
    for k in keys:
        s = slots[k]
        where = {"gene": "gene `%s`" % s["field"], "species": "the hot `species` byte",
                 "deep": "look pool `%s`" % s["field"]}[s["kind"]]
        md.append("| %s (`%s`) | %s | %s | %d | %d | %d | `%s` |" % (
            s["name"], k, where, s["bits"] if s["bits"] else "-", s["live"], s["hidden"], s["other"], s["file"]))
        tot_live += s["live"]
        tot_hidden += s["hidden"]
        tot += len(s["parts"])
    md.append("| **total: %d slots** | | | **%d** | **%d** | **%d** | |" % (
        len(keys), tot_live, tot_hidden, tot - tot_live - tot_hidden))
    md.append("")
    for k in keys:
        s = slots[k]
        md.append("**%s** (`%s`, %s). Values in order; a `*` marks a value that is drawn but hidden, `(test)` a VM demo." % (
            s["name"], k, s["file"]))
        parts = []
        for p in s["parts"]:
            mark = "" if p["state"] == "live" else ("*" if p["state"] == "hidden" else " (%s)" % p["state"])
            parts.append("%d %s%s" % (p["value"], p["name"], mark))
        md.append(", ".join(parts) + ".")
        md.append("")
    with open(os.path.join(OUT, "look_catalog.md"), "w") as f:
        f.write("\n".join(md))
    print("%d slots, %d parts (%d live, %d hidden, %d other), %d sets" % (
        len(keys), tot, tot_live, tot_hidden, tot - tot_live - tot_hidden, len(sets)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
