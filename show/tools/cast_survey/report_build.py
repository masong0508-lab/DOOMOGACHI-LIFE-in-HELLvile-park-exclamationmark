#!/usr/bin/env python3
"""report_build.py - fill the report template with tables made from the data (survey tool).

READS   tools/look_model_01.tpl                (the prose, with <<name>> placeholders)
        roster.json, roster_census.json, cast_looks.json, look_catalog.md, look_catalog.json
        build/look_model/ep101_crowds.json, core/src/palette.c
WRITES  01_look_model.md

Every number in a table comes from the data files, so the report cannot drift from them.

    show/build/venv/bin/python -B show/build/cast_models/tools/report_build.py
"""
import collections
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT = os.path.abspath(os.path.join(HERE, ".."))


def load(name):
    with open(os.path.join(OUT, name)) as f:
        return json.load(f)


ROSTER = load("roster.json")["citizens"]
CEN = load("roster_census.json")
CAST = load("cast_looks.json")
CAT = load("look_catalog.json")
CROWDS = load(os.path.join("build", "look_model", "ep101_crowds.json"))
BYID = {c["id"]: c for c in ROSTER}
F = {}


def table(head, rows, align=None):
    out = ["| " + " | ".join(head) + " |"]
    out.append("|" + "|".join((align[i] if align else "---") for i in range(len(head))) + "|")
    for r in rows:
        out.append("| " + " | ".join(str(x) for x in r) + " |")
    return "\n".join(out)


def dist(key, top=None, skip=()):
    rows = [r for r in CEN[key] if r["value"] not in skip]
    if top:
        rows = rows[:top]
    return table(["value", "Hillvile", "Hellvile", "all 1000"],
                 [[r["value"], r["hillvile"], r["hellvile"], r["total"]] for r in rows],
                 ["---", "--:", "--:", "--:"])


def inline(key, top=None, skip=()):
    rows = [r for r in CEN[key] if r["value"] not in skip]
    if top:
        rows = rows[:top]
    return ", ".join("%s %d (%d + %d)" % (r["value"], r["total"], r["hillvile"], r["hellvile"]) for r in rows)


# ---- palette ---------------------------------------------------------------------------
def palette():
    src = open(os.path.join(ROOT, "core", "src", "palette.c")).read()
    rows = re.findall(r"C3\(\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\),?\s*/\*\s*([A-Z_]+)\s*\*/", src)
    hx = lambda r, g, b: "#%02X%02X%02X" % (int(r), int(g), int(b))   # noqa: E731
    paints, skins = [], []
    for i, r in enumerate(rows):
        row = [r[9], hx(*r[0:3]), hx(*r[3:6]), hx(*r[6:9])]
        if i < 32:
            paints.append([i] + row)
        else:
            skins.append([i - 32] + row)
    assert len(paints) == 32 and len(skins) == 8
    F["paints"] = table(["#", "PAINT_*", "dark", "base", "light"], paints, ["--:", "---", "---", "---", "---"])
    F["skins"] = table(["#", "SKIN_*", "dark", "base", "light"], skins, ["--:", "---", "---", "---", "---"])


# ---- catalog ---------------------------------------------------------------------------
def catalog():
    md = open(os.path.join(OUT, "look_catalog.md")).read()
    head, _, lists = md.partition("\n\n")
    F["catalog_slots"] = head
    # shorter list headers
    lists = re.sub(r"\*\*(.+?)\*\* \(`(\w+)`, (core/data/parts/catalog/\w+\.txt)\)\. Values in order; a `\*` marks a value that "
                   r"is drawn but hidden, `\(test\)` a VM demo\.", r"**\1** (`\3`):", lists)
    F["catalog_lists"] = lists.strip()
    sets = CAT["sets"]
    F["catalog_sets"] = ", ".join("%s%s" % (v["name"], " (reward)" if v["reward"] else "") for v in sets.values())
    # the classic (v1) names each roster key may use: does the roster stay inside them?
    used = collections.defaultdict(set)
    for c in ROSTER:
        for k, v in c["look"].items():
            if isinstance(v, str):
                used[k].add(v)
    F["roster_values_used"] = ", ".join("%s %d" % (k, len(used[k])) for k in
                                         ("species", "body", "head", "eyes", "brows", "nose", "mouth", "hair",
                                          "facial_hair", "ears", "horns", "tail", "wings", "halo", "marking", "top",
                                          "bottom", "shoes", "hat", "accessory", "aura", "pattern"))


# ---- census ----------------------------------------------------------------------------
def census():
    F["c_species"] = dist("species_by_district")
    F["c_family"] = dist("family_by_district")
    F["c_stage"] = dist("life_stage_by_district")
    F["c_pronoun"] = dist("pronoun_by_district")
    F["c_body"] = dist("body_by_district")
    F["c_head"] = inline("head_by_district")
    F["c_skin_top"] = dist("skin_by_district", top=20)
    F["c_skin_rest"] = inline("skin_by_district")
    F["c_skin_kind"] = inline("skin_kind_by_district")
    F["c_hair"] = inline("hair_by_district")
    F["c_hair_color"] = dist("hair_color_worn", top=14)
    F["c_hair_color_all"] = inline("hair_color_worn")
    F["c_highlight"] = inline("highlight_by_district")
    F["c_fhair"] = inline("facial_hair_by_district")
    F["c_eyes"] = inline("eyes_by_district")
    F["c_eye_color"] = inline("eye_color_by_district")
    F["c_eye_count"] = inline("eye_count_by_district")
    F["c_brows"] = inline("brows_by_district")
    F["c_nose"] = inline("nose_by_district")
    F["c_mouth"] = inline("mouth_by_district")
    F["c_fangs"] = inline("fangs_by_district")
    F["c_ears"] = inline("ears_by_district")
    F["c_horns"] = inline("horns_by_district")
    F["c_tail"] = inline("tail_by_district")
    F["c_wings"] = inline("wings_by_district")
    F["c_halo"] = inline("halo_by_district")
    F["c_marking"] = inline("marking_by_district")
    F["c_aura"] = inline("aura_by_district")
    F["c_cheeks"] = ", ".join("%s %d (%d + %d)" % (r["value"], r["total"], r["hillvile"], r["hellvile"]) for r in CEN["cheek_flags"])
    F["c_top"] = dist("top_by_district")
    F["c_top_color"] = dist("top_color_worn", top=14)
    F["c_top_color_all"] = inline("top_color_worn")
    F["c_pattern"] = inline("pattern_by_district")
    F["c_bottom"] = inline("bottom_by_district")
    F["c_bottom_color"] = inline("bottom_color_worn", top=12)
    F["c_shoes"] = inline("shoes_by_district")
    F["c_shoes_color"] = inline("shoes_color_by_district", top=10)
    F["c_hat"] = dist("hat_by_district")
    F["c_hat_color"] = inline("hat_color_worn", top=12)
    F["c_acc"] = dist("accessory_by_district")
    F["c_acc_color"] = inline("accessory_color_worn", top=12)
    F["c_height"] = dist("height_by_district")
    F["c_build"] = inline("build_by_district")
    F["c_head_size"] = inline("head_size_by_district")
    F["c_eye_size"] = inline("eye_size_by_district")
    F["c_traits"] = ", ".join("%s %d (%d + %d)" % (r["value"], r["total"], r["hillvile"], r["hellvile"]) for r in CEN["traits"])
    F["c_flags"] = ", ".join("%s %s %d" % (r["district"], r["flag"], r["n"]) for r in CEN["flags"])
    F["c_edges"] = ", ".join("%s %d" % (k, v) for k, v in CEN["edges"].items())
    F["c_jobs_n"] = str(CEN["distinct_jobs"])
    F["c_jobs_repeat"] = ", ".join("%s x%d" % (j["job"], j["n"]) for j in CEN["jobs_repeated"][:36])
    # heights: sort numerically
    rows = sorted(CEN["height_by_district"], key=lambda r: int(r["value"]))
    F["c_height"] = table(["height"] + [str(r["value"]) for r in rows],
                          [["Hillvile"] + [r["hillvile"] for r in rows], ["Hellvile"] + [r["hellvile"] for r in rows]],
                          ["---"] + ["--:"] * len(rows))
    for key in ("build", "head_size"):
        rows = sorted(CEN[key + "_by_district"], key=lambda r: int(r["value"]))
        F["c_" + key] = table([key] + [str(r["value"]) for r in rows],
                              [["Hillvile"] + [r["hillvile"] for r in rows], ["Hellvile"] + [r["hellvile"] for r in rows]],
                              ["---"] + ["--:"] * len(rows))
    # species x life stage
    sx = collections.defaultdict(lambda: collections.Counter())
    for c in ROSTER:
        sx[c["species"]][(c["district"], c["life_stage"])] += 1
    rows = []
    for sp in [r["value"] for r in CEN["species_by_district"]]:
        v = sx[sp]
        rows.append([sp] + [v[(d, s)] or "" for d in ("hillvile", "hellvile") for s in ("child", "teen", "adult", "elder")])
    F["c_species_stage"] = table(["species", "Hill child", "Hill teen", "Hill adult", "Hill elder", "Hell child", "Hell teen",
                                  "Hell adult", "Hell elder"], rows, ["---"] + ["--:"] * 8)
    # height and body by life stage: height alone does not mark a child
    def hspan(stage):
        hs = sorted(c["look"]["height"] for c in ROSTER if c["life_stage"] == stage)
        return "%d..%d" % (hs[0], hs[-1]) if hs else "-"
    kids = [c for c in ROSTER if c["life_stage"] == "child"]
    kb = collections.Counter(c["look"]["body"] for c in kids)
    small_grown = sum(1 for c in ROSTER if c["life_stage"] in ("adult", "elder") and c["look"]["height"] <= 4)
    F["kid_heights"] = (
        "Saved heights by life stage: children %s, teens %s, adults %s, elders %s. The children's bodies: %s. "
        "So every child is height 0..4, but %d adults and elders are height 0..4 too: a small citizen is not a child. "
        "Cast children by `life_stage` (the KID trait), never by height." % (
            hspan("child"), hspan("teen"), hspan("adult"), hspan("elder"),
            ", ".join("%s %d" % (k, v) for k, v in sorted(kb.items(), key=lambda x: (-x[1], x[0]))), small_grown))
    # kids, teens, elders by name
    def who(rows, flag=False):
        out = []
        for r in rows:
            c = BYID[r["id"]]
            s = "%d %s (%s, %s, %s)" % (c["id"], c["name"], c["species"], c["job"], c["pronoun"].lower())
            if flag and c.get("kid_look_problems"):
                s += " [show check: " + "; ".join(c["kid_look_problems"]) + "]"
            out.append(s)
        return out
    for d in ("hillvile", "hellvile"):
        F["kids_" + d] = "; ".join(who([r for r in CEN["children"] if r["district"] == d], True))
        F["teens_" + d] = "; ".join(who([r for r in CEN["teens"] if r["district"] == d]))
        F["elders_" + d] = "; ".join(who([r for r in CEN["elders"] if r["district"] == d]))
    F["kids_pass"] = "Hillvile %d of %d, Hellvile %d of %d" % (
        CEN["children_passing_show_kid_check"]["hillvile"], sum(1 for r in CEN["children"] if r["district"] == "hillvile"),
        CEN["children_passing_show_kid_check"]["hellvile"], sum(1 for r in CEN["children"] if r["district"] == "hellvile"))
    F["kids_pass_ids"] = ", ".join("%d %s" % (r["id"], r["name"]) for r in CEN["children"] if not r["kid_look_problems"])
    # jobs worth showing
    out = []
    for g in CEN["job_groups"]:
        names = []
        for x in g["citizens"]:
            tag = {"child": " KID", "teen": " TEEN", "elder": " elder", "adult": ""}[x["life_stage"]]
            names.append("%d %s (%s, %s%s)" % (x["id"], x["name"], x["job"], x["species"].lower(), tag))
        out.append("* **%s** (Hillvile %d, Hellvile %d): %s." % (g["group"], g["hillvile"], g["hellvile"], "; ".join(names)))
    F["jobs"] = "\n".join(out)
    # accessories and hats by who wears them (ids for casting)
    def wearers(key, value, n=10):
        w = [c for c in ROSTER if c["look"][key] == value and c["life_stage"] in ("adult", "elder")]
        return ", ".join("%d %s" % (c["id"], c["name"]) for c in w[:n]) + (" ..." if len(w) > n else "")
    F["wear_chef"] = wearers("hat", "CHEF", 30)
    F["wear_nurse"] = wearers("top", "NURSE", 30)
    F["wear_priest"] = wearers("top", "PRIEST", 30)
    F["wear_maid"] = wearers("top", "MAID", 30)
    F["wear_labcoat"] = wearers("top", "LAB_COAT", 30)
    F["wear_suit"] = wearers("top", "SUIT", 14)
    F["wear_armor"] = wearers("top", "ARMOR", 30)
    F["wear_spacesuit"] = wearers("top", "SPACESUIT", 30)
    F["wear_hazmat"] = wearers("top", "HAZMAT", 30)
    # archetypes
    arch = CEN["archetypes"]
    F["arch_n"] = str(len(arch))
    F["arch_hill"] = ", ".join("%s %d" % (a["archetype"].replace(" (Hillvile)", ""), a["n"]) for a in arch if "(Hillvile)" in a["archetype"])
    F["arch_hell"] = ", ".join("%s %d" % (a["archetype"].replace(" (Hellvile)", ""), a["n"]) for a in arch if "(Hellvile)" in a["archetype"])
    # households with children (families for crowd groups)
    fam = []
    for c in ROSTER:
        if c["life_stage"] == "child" and c["household"]:
            fam.append("%d %s with %s" % (c["id"], c["name"], ", ".join(
                "%d %s (%s)" % (h, BYID[h]["name"], BYID[h]["life_stage"]) for h in c["household"])))
    F["families"] = "; ".join(fam)
    F["households"] = str(CEN["households"])


# ---- cast ------------------------------------------------------------------------------
def words(v):
    """a look in words, field by field, with the palette names"""
    def no(x, what):
        return ("no " + what) if x in ("NONE", "") else None
    p = []
    p.append("species %s" % v["species"])
    p.append("body %s, height %s, build %s" % (v["body"], v["height"], v["build"]))
    p.append("skin / fur %s" % v["skin"])
    p.append("head %s, size %s" % (v["head"], v["head_size"]))
    p.append("eyes %s in %s (size %s, spacing %s, height %s, tilt %s, count %s)" % (
        v["eyes"], v["eye_color"], v["eye_size"], v["eye_spacing"], v["eye_height"], v["eye_tilt"], v["eye_count"]))
    p.append("brows %s (height %s)" % (v["brows"], v["brow_height"]))
    p.append("nose %s (size %s)" % (v["nose"], v["nose_size"]))
    p.append("mouth %s (size %s), fangs %s" % (v["mouth"], v["mouth_size"], v["fangs"]))
    p.append("cheeks %s" % (v["cheeks"] or "none"))
    if v["hair"] == "BALD":
        p.append("hair BALD (hair colour field %s, highlight %s)" % (v["hair_color"], v["highlight"]))
    else:
        p.append("hair %s in %s, highlight %s" % (v["hair"], v["hair_color"], v["highlight"]))
    p.append("facial hair %s" % v["facial_hair"])
    p.append("ears %s" % v["ears"])
    p.append(no(v["horns"], "horns (horn fields %s, size %s)" % (v["horn_color"], v["horn_size"])) or
             "horns %s in %s, size %s" % (v["horns"], v["horn_color"], v["horn_size"]))
    p.append("tail %s, wings %s, halo %s" % (v["tail"], v["wings"], v["halo"]))
    p.append(no(v["marking"], "marking (marking colour %s)" % v["marking_color"]) or
             "marking %s in %s" % (v["marking"], v["marking_color"]))
    p.append("aura %s" % v["aura"])
    p.append(no(v["top"], "top (top colour %s)" % v["top_color"]) or "top %s in %s" % (v["top"], v["top_color"]))
    p.append("print %s (print colour %s)" % (v["pattern"], v["pattern_color"]))
    p.append(no(v["bottom"], "bottom (colour %s)" % v["bottom_color"]) or "bottom %s in %s" % (v["bottom"], v["bottom_color"]))
    p.append("shoes %s in %s" % (v["shoes"], v["shoes_color"]))
    p.append(no(v["hat"], "hat (hat colour %s)" % v["hat_color"]) or "hat %s in %s" % (v["hat"], v["hat_color"]))
    p.append(no(v["accessory"], "accessory (colour %s)" % v["accessory_color"]) or
             "accessory %s in %s" % (v["accessory"], v["accessory_color"]))
    return "; ".join(p) + "."


# the pilot proof's skins today (pilot_proof/rig.c, read 2026-12-02 at head 648f1505; others edit it): kind, fur,
# outfit, accent, bits. Copied by hand from the source lines named here; the rig is not part of the game.
RIG = {
    "sunny": ("rig.c:1184", "bunny, BONE fur, SKY jacket, ROSE accent, a tuft, SKY iris"),
    "pip": ("rig.c:1185", "bunny (scale 0.55, head +7%), WHITE fur, SKY outfit, LEMON accent, sash, Mr. Flops"),
    "fuzz": ("rig.c:1186", "bear, CARAMEL fur, CHARCOAL outfit, collar, satchel, robe"),
    "bloom": ("rig.c:1187", "ghoul, MINT, BUBBLEGUM scrubs, GRAPE accent, stethoscope, bun, one fang"),
    "nana": ("rig.c:1188", "sheep, BONE wool, LAVENDER knit, ROSE accent, apron, glasses, horns"),
    "steamy": ("rig.c:1189", "frog, LIME, CYAN outfit, LEMON accent, scarf, towel, spots"),
    "hattie": ("rig.c:1190", "plush, ROSE, GRAPE outfit, LEMON accent, bow, patch, one button eye"),
    "kevin": ("rig.c:1191", "cat, HONEY, TEAL outfit, CHERRY accent, third eye, scarf, whiskers, spots"),
    "mascotty": ("rig.c:1192", "mascot, WHITE, SKY outfit, BUBBLEGUM accent"),
    "mayor": ("mayor.c:68-91", "its own turkey: TEAL coat, LAVENDER hat, MAGENTA band and bow"),
    "bonejangles": ("cast.c:107", "its own skeleton figure in BONE"),
    "pet": ("rig.c:1225-1237", "`rig_pet_draw`: a MINT hatchling wearing its BONE shell cap"),
}


def glance():
    """One row per named character: game record, show look, pilot rig."""
    chars = CAST["chars"]
    rows = []

    def short(v):
        if not v:
            return ""
        fur = v["skin"]
        bits = []
        for k in ("horns", "wings", "halo"):
            if v.get(k) not in (None, "NONE"):
                bits.append("%s %s" % (k, v[k]))
        if v.get("aura") not in (None, "NONE"):
            bits.append("aura " + v["aura"])
        out = "%s %s; %s %s eyes%s; %s%s; %s %s" % (
            v["species"].lower(), fur, v["eyes"], v["eye_color"],
            " x%s" % v["eye_count"] if str(v["eye_count"]) != "2" else "",
            "hair %s %s; " % (v["hair"], v["hair_color"]) if v["hair"] != "BALD" else "",
            "beard %s" % v["facial_hair"] if v["facial_hair"] != "NONE" else "bald" if v["hair"] == "BALD" else "",
            "no" if v["top"] == "NONE" else v["top"], "top" if v["top"] == "NONE" else v["top_color"])
        if v["bottom"] != "NONE":
            out += ", %s %s" % (v["bottom"], v["bottom_color"])
        if v["hat"] != "NONE":
            out += ", hat %s %s" % (v["hat"], v["hat_color"])
        if v["accessory"] != "NONE":
            out += ", %s %s" % (v["accessory"], v["accessory_color"])
        if bits:
            out += "; " + ", ".join(bits)
        return out.replace("; ;", ";").replace(";  ", "; ")

    for cid, c in chars.items():
        if "values" not in c or cid in ("big_puff",):
            continue
        r = c.get("roster")
        if r is not None:
            g = BYID[r]
            game = "%d %s, %s %s%s" % (r, g["name"], g["life_stage"], g["species"].lower(),
                                       "" if not c.get("changed_from_roster") else "")
            nchg = len(c.get("changed_from_roster") or {})
            game += "; %s" % ("same 48 bytes" if not nchg else "%d field%s changed" % (nchg, "" if nchg == 1 else "s"))
        else:
            game = "none"
        tags = ",".join(t for t in c["tags"] if t in ("KID", "SILENT", "LEAD", "VOICE_ONLY", "PET", "DEMON",
                                                      "SILHOUETTE", "HELLVILE", "SILENT_IN_101"))
        rig = RIG.get(cid)
        rows.append(["`%s`" % cid, c["age"] + (" " + tags if tags else ""), game, short(c["values"]),
                     ("%s (`pilot_proof/%s`)" % (rig[1], rig[0])) if rig else ""])
    F["glance"] = table(["id", "show age, tags", "game citizen", "show look (species fur; eyes; hair; outfit; extras)",
                         "pilot rig today"], rows)


def season1():
    """The series bible's Season 1 cast (Appendix B) against the roster records."""
    path = os.path.join(ROOT, "docs", "show", "SERIES_OVERVIEW.md")
    lines = open(path).read().split("\n")
    a = next(i for i, ln in enumerate(lines) if ln.startswith("## Appendix B"))
    rows, odd = [], []
    in101 = {c.get("roster") for c in CAST["chars"].values() if c.get("roster") is not None}
    for i in range(a, min(a + 60, len(lines))):
        m = re.match(r"\| (.+?) \| (.+?) \| (.+?) \|$", lines[i])
        if not m or m.group(1) in ("Character", "---"):
            continue
        name, pron, note = m.groups()
        ids = [int(x) for x in re.findall(r"\((\d+)\)", name)]
        prons = [p.strip() for p in pron.split("/")]
        for j, rid in enumerate(ids):
            r = BYID[rid]
            lk = r["look"]
            p = prons[j] if j < len(prons) else prons[0]
            if p.upper() != r["pronoun"]:
                odd.append("%s (%d): the bible says %s, the roster %s" % (r["name"], rid, p, r["pronoun"]))
            wear = "%s %s" % (lk["top"], lk["top_color"]) if lk["top"] != "NONE" else "no top"
            if lk["hat"] != "NONE":
                wear += ", %s" % lk["hat"]
            if lk["accessory"] != "NONE":
                wear += ", %s" % lk["accessory"]
            rows.append(["%d" % rid, r["name"], "`SERIES_OVERVIEW.md:%d`" % (i + 1), note.replace("|", "/"),
                         r["species"], r["life_stage"] + (" KID" if "KID" in r["traits"] else "") +
                         (" TEEN" if "TEEN" in r["traits"] else ""), r["job"], lk["skin"], wear,
                         "yes" if rid in in101 else ""])
    F["season1"] = table(["id", "name", "line", "the bible's note", "roster species", "stage", "job", "fur / skin",
                          "outfit", "in cast.shw"], rows)
    F["season1_odd"] = "; ".join(odd) or "none"


def cast():
    looks, chars = CAST["looks"], CAST["chars"]
    for cid, c in chars.items():
        lines = []
        tags = ",".join(c["tags"]) or "none"
        lines.append("* **Cast line** (`%s`): look `%s`; age `%s`; tags `%s`; kinds `%s`; voice `%s`%s%s%s%s%s." % (
            c["where"], c["look_ref"] or "none", c["age"], tags, ",".join(c["kinds"]) or "none", c["voice"] or "none",
            "; squash `%s`" % c["squash"] if c["squash"] else "", "; phase %s" % c["phase"] if c["phase"] else "",
            "; idle `%s`" % c["idle"] if c["idle"] else "", "; first seen `%s`" % c["first"] if c["first"] else "",
            "; register `%s`" % c["register"] if c["register"] else ""))
        if c["note"]:
            lines.append("* **Cast note:** \"%s\"" % c["note"])
        if c.get("roster") is not None:
            lines.append("* **Game citizen:** `roster=%d`, \"%s\", %s, pronoun %s, life stage %s, traits %s, flags %s. Bio: \"%s\" (`%s`)." % (
                c["roster"], c["roster_name"], c["roster_job"], c["roster_pronoun"], c["roster_life_stage"],
                ",".join(c["roster_traits"]) or "none", ",".join(c["roster_flags"]) or "none", c["roster_bio"], c["roster_source"]))
        else:
            lines.append("* **Game citizen:** none (no `roster=`).")
        ref = c["look_ref"]
        lk = looks.get(ref.split(":", 1)[1]) if ref.startswith("look:") else None
        if lk:
            lines.append("* **Look block** (`%s`): `base=%s`%s%s. Note in the file: \"%s\"" % (
                lk["where"], lk["base"], ", `age=%s`" % lk["age"] if lk["age"] else "",
                ", tags `%s`" % ",".join(lk["tags"]) if lk["tags"] else "", lk["note"]))
        if "values" in c:
            if cid == "big_puff":
                lines.append("* **The show look:** the same 48 bytes as `puff_demon`.")
            else:
                lines.append("* **The show look in words:** " + words(c["values"]))
            ch = c.get("changed_from_roster") or {}
            if c.get("roster") is not None and ch:
                lines.append("* **Differences from the game's roster record %d** (game value -> show value), %d of 48 "
                             "fields: %s. Every other field is equal." % (c["roster"], len(ch), ", ".join(
                                 "`%s` %s -> %s" % (k, d["roster"] or "none", d["show"] or "none") for k, d in ch.items())))
                if len(ch) > 8:
                    lines.append("* **The game look in words** (roster %d): %s" % (c["roster"], words(
                        {k: (",".join(v) if isinstance(v, list) else str(v)) for k, v in BYID[c["roster"]]["look"].items()})))
            elif c.get("roster") is not None:
                lines.append("* The show look and the game's roster record %d are the same 48 bytes%s." % (
                    c["roster"], "" if not (lk and lk["overrides"]) else " (the overrides repeat roster values)"))
            lines.append("* **Look bytes** (DoomoLook order, hex): `%s`" % c["hex"])
        F["char_" + cid] = "\n".join(lines)
    # game heroes
    for k, h in CAST["game_heroes"].items():
        F["hero_" + k] = "pronoun %s; persona sliders %s (type \"%s\"); voice %s. Look: %s" % (
            h["pronoun"], h["persona"], h["persona_type"], h["voice"], words(h["values"]))
    # KID list
    kid_chars = [(cid, c) for cid, c in chars.items() if "KID" in c["tags"] or c["age"] == "child"]
    F["kid_chars"] = "; ".join("`%s` (%s, `%s`)" % (cid, c["name"] or "no name plate", c["where"]) for cid, c in kid_chars)
    kid_looks = [(lid, l) for lid, l in looks.items() if l["age"] == "child"]
    F["kid_looks"] = ", ".join("`%s` (`%s`)" % (lid, l["where"]) for lid, l in kid_looks)
    # storybook kids
    rows = []
    for lid, l in looks.items():
        if lid.startswith("sb_"):
            v = l["values"]
            rows.append([lid, l["where"].split(":")[-1], v["species"], v["skin"], "%s %s" % (v["hair"], v["hair_color"]),
                         "%s %s" % (v["top"], v["top_color"]), "%s %s" % (v["bottom"], v["bottom_color"]), v["height"],
                         v["horns"] if v["horns"] != "NONE" else "", v["cheeks"]])
    F["storybook_kids"] = table(["look", "line", "species", "skin", "hair", "top", "bottom", "height", "horns", "cheeks"], rows)
    # ksets
    out = []
    for kid, ks in CAST["ksets"].items():
        out.append("**`kset %s`** (`%s`): `age=%s`, register `%s`, K = %d. Note: \"%s\"" % (
            kid, ks["where"], ks["age"], ks["register"], ks["k"], ks["note"]))
        if ks["members"] and "roster" in ks["members"][0]:
            out.append("")
            out.append(table(["roster id", "name", "species", "job", "stage", "pronoun", "body", "fur / skin", "top", "hat", "accessory"],
                             [[m["roster"], m["name"], m["species"], m["job"], m["life_stage"], m["pronoun"], m["body"], m["skin"],
                               "%s %s" % (m["top"], m["top_color"]), m["hat"] if m["hat"] != "NONE" else "",
                               m["accessory"] if m["accessory"] != "NONE" else ""] for m in ks["members"]]))
        else:
            out.append("Members: " + ", ".join("`look:%s`" % m["look"] for m in ks["members"]) + ".")
        out.append("Species in the set: " + ", ".join("%s %d" % (k, v) for k, v in ks["species"].items()) + ".")
        out.append("")
    F["ksets"] = "\n".join(out).strip()
    F["named_ids"] = ", ".join(str(i) for i in CAST["named_cast_roster_ids"])
    F["crowd_ids_n"] = str(len(CAST["crowd_roster_ids"]))
    F["named_in_kset"] = ", ".join(str(i) for i in CAST["named_cast_in_a_kset"]) or "none"
    F["validator_error"] = CAST["validator_error_before_the_in_memory_fix"] or "none"
    F["n_looks"] = str(len(looks))
    F["n_chars"] = str(len(chars))
    F["n_ksets"] = str(len(CAST["ksets"]))
    # the episode's crowd statements
    by = collections.Counter(r["type"] for r in CROWDS)
    mem = collections.Counter()
    for r in CROWDS:
        mem[r["type"]] += r["n"]
    F["crowd_stmt_counts"] = ", ".join("%s %d statements (%d members)" % (k, by[k], mem[k]) for k in ("randomize", "one_look", "kset", "cast"))
    F["crowd_stmts"] = table(["file:line", "shot", "crowd", "how it is cast", "n", "age", "looks / who", "seed"],
                             [["`show/ep101/shots/%s:%d`" % (r["file"], r["line"]), r["shot"], r["id"], r["type"], r["n"], r["age"] or "(from cast)",
                               r["looks"] or r["who"] or "(the generator's own)", r["seed"]] for r in CROWDS],
                             ["---", "---", "---", "---", "--:", "---", "---", "---"])
    used = {r["looks"][5:] for r in CROWDS if r["looks"].startswith("kset:")}
    amb = load(os.path.join("build", "look_model", "set_amb_crowds.json"))
    F["amb_crowds"] = table(["file:line", "set", "variant", "layer", "kset", "n", "form"],
                            [["`show/series/sets/%s:%d`" % (r["file"], r["line"]), r["set"], r["variant"] or "", r["id"],
                              r["kset"], r["n"], r["form"] + (" (hidden)" if r["hidden"] else "")] for r in amb],
                            ["---", "---", "---", "---", "---", "--:", "---"])
    F["amb_counts"] = "%d layers, %d members" % (len(amb), sum(r["n"] for r in amb))
    byk = collections.Counter()
    for r in amb:
        byk[r["kset"]] += r["n"]
    F["amb_by_kset"] = ", ".join("`%s` %d" % (k, v) for k, v in byk.most_common())
    used_sets = {r["kset"] for r in amb}
    F["ksets_shot_only_unused"] = ", ".join("`%s`" % k for k in CAST["ksets"] if k not in used and not k.startswith("storybook"))
    F["ksets_unused"] = ", ".join("`%s`" % k for k in CAST["ksets"] if k not in used and k not in used_sets
                                  and not k.startswith("storybook")) or "none"


def main():
    palette()
    catalog()
    census()
    cast()
    glance()
    season1()
    tpl = open(os.path.join(HERE, "look_model_01.tpl")).read()
    missing = []

    def sub(m):
        k = m.group(1)
        if k not in F:
            missing.append(k)
            return m.group(0)
        return F[k]
    text = re.sub(r"<<([\w:]+)>>", sub, tpl)
    # a contents block with line numbers, so a reader can open one section at a time
    marker = "\n## 0. The short version\n"
    heads = re.findall(r"(?m)^(#{2,3}) (.+)$", text)
    n_toc = len(heads) + 4
    lines = text.split("\n")
    at = text[:text.index(marker)].count("\n") + 1          # 0-based index of the "## 0." line
    toc = ["## Contents (line numbers in this file)", ""]
    for i, ln in enumerate(lines):
        m = re.match(r"^(#{2,3}) (.+)$", ln)
        if m:
            real = i + 1 + (n_toc if i >= at else 0)
            toc.append("%s* line %d: %s" % ("  " if len(m.group(1)) == 3 else "", real, m.group(2)))
    toc += ["", ""]
    assert len(toc) == n_toc, (len(toc), n_toc)
    lines[at:at] = toc
    text = "\n".join(lines)
    with open(os.path.join(OUT, "01_look_model.md"), "w") as f:
        f.write(text)
    unused = sorted(k for k in F if "<<%s>>" % k not in tpl)
    print("wrote 01_look_model.md: %d lines, %d bytes; placeholders missing: %s" % (
        text.count("\n"), len(text), missing or "none"))
    print("fragments not used by the template:", ", ".join(unused) or "none")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
