#!/usr/bin/env python3
"""roster_parse.py - read the game's 1000 premade citizens and write them as one table.

Survey tool (cast design pass). It READS core/data/roster/*.txt (the format is in
docs/ROSTER.md) and core/data/roster/edges.txt, and WRITES only under
show/build/cast_models/:

    roster.json          one row per citizen: id, name, district, species, life stage,
                         every look field by name, job, bio, traits, flags, pronoun,
                         archetype, story NPC, household and partner ids, and the
                         show's kid-look check for children
    roster_census.json   the counts the report quotes

It is a parser of its own (stdlib only), so it does not depend on the game's
builder. `--check` compares every look value with tools/roster_build.py's loader
(imported read-only, no bytecode written).

    python3 -B show/build/cast_models/tools/roster_parse.py [--check]
"""
import collections
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
DATA = os.path.join(ROOT, "core", "data", "roster")
OUT = os.path.abspath(os.path.join(HERE, ".."))

FILES = ["hillvile_000.txt", "hillvile_100.txt", "hillvile_200.txt", "hillvile_300.txt",
         "hillvile_400.txt", "hellvile_500.txt", "hellvile_600.txt", "hellvile_700.txt",
         "hellvile_800.txt", "hellvile_900.txt"]

# DoomoLook order (core/include/doomo/resident.h), by the roster text's key names
LOOK_ORDER = ["species", "body", "height", "build", "skin", "head", "head_size", "eyes",
              "eye_color", "eye_size", "eye_spacing", "eye_height", "eye_tilt", "eye_count",
              "brows", "brow_height", "nose", "nose_size", "mouth", "mouth_size", "fangs",
              "hair", "hair_color", "highlight", "facial_hair", "ears", "horns", "horn_color",
              "horn_size", "tail", "wings", "halo", "marking", "marking_color", "cheeks", "top",
              "top_color", "bottom", "bottom_color", "shoes", "shoes_color", "hat", "hat_color",
              "accessory", "accessory_color", "aura", "pattern", "pattern_color"]
INT_KEYS = {"height", "build", "head_size", "eye_size", "eye_spacing", "eye_height", "eye_tilt",
            "eye_count", "brow_height", "nose_size", "mouth_size", "fangs", "horn_size",
            "movement", "speech", "expression", "attitude", "quirk",
            "pitch", "speed", "quality", "intonation", "accent",
            "hunger", "happy", "hygiene", "energy", "health", "sanity", "corruption", "social"}
PERSONA = ["movement", "speech", "expression", "attitude", "quirk"]
VOICE = ["pitch", "speed", "quality", "intonation", "accent"]
STATS = ["hunger", "happy", "hygiene", "energy", "health", "sanity", "corruption", "social"]

# roster_build.py CRITTERS / DEMONIC (the audit's two families)
CRITTERS = {"CATFOLK", "FOXKIN", "BUNNYKIN", "BEARKIN", "PUPKIN", "MOUSEKIN",
            "SHEEPKIN", "RACCOONKIN", "OWLKIN", "FROGLING", "MOTHKIN"}
DEMONIC = {"IMP", "GHOUL", "SKELETON", "HELLHOUND", "CACOBLOB", "BATLING",
           "MUMMY", "SLIME", "GHOST"}

TOKEN_RE = re.compile(r'\s*([a-z_]+)=("(?:[^"\\]|\\.)*"|[^\s"]+)')


def life_stage(traits):
    """tools/roster_build.py life_stage(): KID wins, then TEEN, then ELDER."""
    if "KID" in traits:
        return "child"
    if "TEEN" in traits:
        return "teen"
    if "ELDER" in traits:
        return "elder"
    return "adult"


def parse_file(path):
    rel = os.path.relpath(path, ROOT)
    out, cur = [], None
    with open(path, encoding="ascii") as f:
        lines = f.read().split("\n")
    for ln, line in enumerate(lines, 1):
        s = line.rstrip()
        if not s.strip():
            continue
        if s.lstrip().startswith("#"):
            if cur is not None:
                t = s.strip()
                m = re.match(r"^#\s*archetype:\s*(.*)$", t)
                if m:
                    cur["archetype"] = m.group(1).strip()
                else:
                    cur["comments"].append(t.lstrip("# ").rstrip())
            continue
        m = re.match(r"^\[(\d+)\]\s+(.*\S)\s*$", s)
        if m:
            cur = {"id": int(m.group(1)), "name": m.group(2), "where": "%s:%d" % (rel, ln),
                   "archetype": "", "comments": [], "kv": {}}
            out.append(cur)
            continue
        m = re.match(r"^\s*(job|bio):\s?(.*)$", s)
        if m:
            cur[m.group(1)] = m.group(2).strip()
            continue
        pos = 0
        while pos < len(s) and s[pos:].strip():
            m = TOKEN_RE.match(s, pos)
            if not m:
                raise SystemExit("%s:%d: cannot parse %r" % (rel, ln, s[pos:]))
            key, val = m.group(1), m.group(2)
            pos = m.end()
            if val.startswith('"'):
                val = val[1:-1]
            if key in cur["kv"]:
                raise SystemExit("%s:%d: %s given twice" % (rel, ln, key))
            cur["kv"][key] = val
    return out


def split_list(v):
    return [] if v in (None, "", "NONE") else v.split(",")


def kid_problems(look):
    """The show's kid-look check (show/tools/showtk/art/cast/lookdata.py kid_problems, hard limit 3),
    on name values. An empty list means the look passes."""
    out = []
    if look["height"] > 4:
        out.append("height %d > 4" % look["height"])
    if look["body"] not in ("TINY", "ROUND", "AVERAGE"):
        out.append("body %s" % look["body"])
    if look["facial_hair"] != "NONE":
        out.append("facial hair")
    if look["top"] in ("CROP_TOP", "TANK", "LEATHER_JACKET", "NURSE", "MAID", "PRIEST", "SUIT",
                       "LAB_COAT", "ARMOR", "PLATE_ARMOR", "HAZMAT"):
        out.append("top %s" % look["top"])
    if look["shoes"] in ("HEELS", "PLATFORM"):
        out.append("shoes %s" % look["shoes"])
    if look["mouth"] in ("LIPSTICK", "TONGUE", "DROOL", "SHARK"):
        out.append("mouth %s" % look["mouth"])
    if look["marking"] in ("EYELINER", "TEARS", "SKULL_PAINT", "PENTAGRAM", "TRIBAL"):
        out.append("marking %s" % look["marking"])
    if set(look["cheeks"]) & {"BEAUTY_MARK", "TEAR_TATTOO", "SCAR"}:
        out.append("cheeks %s" % ",".join(look["cheeks"]))
    if look["accessory"] in ("CHAINS", "GAS_MASK", "SKULL_NECKLACE", "NOSE_RING", "EARRINGS"):
        out.append("accessory %s" % look["accessory"])
    if look["aura"] in ("FLAMES", "FLIES", "HEARTS", "SMOKE", "GLITCH"):
        out.append("aura %s" % look["aura"])
    if look["eyes"] in ("LASHES", "DEMON_SLIT", "VOID", "HOLLOW", "X", "GLOW"):
        out.append("eyes %s" % look["eyes"])
    return out


def build_rows():
    rows = []
    for fn in FILES:
        for c in parse_file(os.path.join(DATA, fn)):
            kv = c["kv"]
            missing = [k for k in LOOK_ORDER if k not in kv]
            if missing:
                raise SystemExit("%s: [%d] has no %s" % (c["where"], c["id"], ",".join(missing)))
            look = {}
            for k in LOOK_ORDER:
                v = kv[k]
                if k in INT_KEYS:
                    look[k] = int(v)
                elif k == "cheeks":
                    look[k] = split_list(v)
                else:
                    look[k] = v
            traits = split_list(kv.get("traits"))
            flags = split_list(kv.get("flags"))
            skin = look["skin"]
            row = collections.OrderedDict()
            row["id"] = c["id"]
            row["name"] = c["name"]
            row["district"] = "hillvile" if c["id"] < 500 else "hellvile"
            row["species"] = look["species"]
            row["family"] = ("critter" if look["species"] in CRITTERS else
                             "demonic" if look["species"] in DEMONIC else "other")
            row["life_stage"] = life_stage(traits)
            row["job"] = c.get("job", "")
            row["bio"] = c.get("bio", "")
            row["archetype"] = c["archetype"]
            row["traits"] = traits
            row["flags"] = flags
            row["hellborn"] = "HELLBORN" in flags
            row["story"] = kv.get("story", "")
            row["pronoun"] = kv.get("pronoun", "")
            row["romance"] = kv.get("romance", "")
            row["birthday"] = kv.get("birthday", "")
            row["skin_kind"] = "natural" if skin.startswith("SKIN_") else "paint"
            row["look"] = look
            row["persona"] = {k: int(kv[k]) for k in PERSONA if k in kv}
            row["voice"] = {k: int(kv[k]) for k in VOICE if k in kv}
            row["likes"] = {k: kv.get(k, "") for k in ("food", "hates", "hobby", "music", "color", "fear", "phrase")}
            row["stats"] = {k: int(kv[k]) for k in STATS if k in kv}
            row["mood"] = kv.get("mood", "")
            row["activity"] = kv.get("activity", "")
            row["notes"] = c["comments"]
            row["source"] = c["where"]
            if row["life_stage"] == "child":
                row["kid_look_problems"] = kid_problems(look)
            rows.append(row)
    rows.sort(key=lambda r: r["id"])
    ids = [r["id"] for r in rows]
    if ids != list(range(1000)):
        raise SystemExit("expected ids 0..999 exactly once, got %d rows" % len(rows))
    return rows


def add_edges(rows):
    by_name = {r["name"].lower(): r["id"] for r in rows}
    for r in rows:
        r["household"] = []
        r["partner"] = []
    n = collections.Counter()

    def res(tok):
        tok = tok.strip()
        if tok.startswith("#") and tok[1:].isdigit():
            return int(tok[1:])
        return by_name[tok.lower()]

    with open(os.path.join(DATA, "edges.txt"), encoding="ascii") as f:
        for line in f:
            s = line.strip()
            if not s or s.startswith("#"):
                continue
            p = [x.strip() for x in s.split("|")]
            a, b, kind = res(p[0]), res(p[1]), p[2]
            n[kind] += 1
            if kind == "FAMILY":
                rows[a]["household"].append(b)
                rows[b]["household"].append(a)
            elif kind in ("MARRIED", "DATING"):
                rows[a]["partner"].append({"id": b, "kind": kind})
                rows[b]["partner"].append({"id": a, "kind": kind})
    return dict(n)


# ---- census ------------------------------------------------------------------------------
JOB_GROUPS = [
    # (label, regex on the job title, case-insensitive; every word starts at a word boundary)
    ("bakers and sweet makers", r"\b(baker|bread|muffin|pastry|pie judge|cake|candy|toast|cookie|donut|lollipop|sundae)"),
    ("cooks, cafes, food stalls", r"\b(chef|cook|barista|waiter|waitress|ramen|noodle|sushi|dumpling|takoyaki|smoothie|boba|tea (sommelier|master|bot)|cafe|grocer|ice cream|butcher|fishmonger|sandwich artist|latte|chip shop)"),
    ("mail and delivery", r"\b(mail|postmaster|courier|delivery|parcel)"),
    ("crossing guards, rescue, wardens", r"\b(crossing guard|lifeguard|firefighter|fire chief|rescue|park ranger|night watch|parking warden)"),
    ("gate and guard work", r"\b(gate guard|royal guard|guard dog|night shift guard|gatekeeper|gate laborer|fence patroller|knight)"),
    ("town hall and law", r"\b(mayor|judge|lawyer|clerk|notary|town mascot|mascot)"),
    ("bouncers and muscle", r"\b(bouncer|enforcer|gym brute|bully|hell biker)"),
    ("accountants, money, paperwork", r"\b(accountant|auditor|bookkeeper|banker|tax|landlord|bookie|loan shark|rent agent|contract devil|telemarketer|queue manager)"),
    ("doctors, nurses, care", r"\b(doctor|nurse|dentist|vet$|therapist|nanny|babysitter|daycare|pet sitter)"),
    ("teachers, librarians, school", r"\b(teacher|headteacher|librarian|student|high schooler|scout)"),
    ("church folk", r"\b(priest|priestess|nun$|choir|organist|bell ringer|bell toller|exorcist|altar)"),
    ("musicians and performers", r"\b(dj|drummer|singer|idol$|dancer|clown|comedian|magician|juggler|mime|puppeteer|actor|busker|bagpiper|vocalist|conductor|xylophone)"),
    ("artists and makers", r"\b(painter|sculptor|potter|tailor|weaver|quilt|knitter|carpenter|blacksmith|welder|welding|toymaker|florist|gardener|inventor|tattoo|piercer|photographer)"),
    ("farmers, fishers, outdoors", r"\b(farmer|farm helper|fisher|beekeeper|shepherd|orchard|forager|hiker)"),
    ("shopkeepers and sellers", r"\b(shopkeeper|cashier|merchant|shop owner|pawnbroker|vendor|seller|stock clerk)"),
    ("cleaners, diggers, drivers", r"\b(janitor|cleaning|sweeper|plumber|digger|miner|driver|ferry captain|train conductor|reporter)"),
    ("vape and smoke trade", r"\b(vape|vapor|smoke|cloud (courtier|engineer|captain|dropout|promoter|chaser|hauler|nine))"),
    ("pirates, cultists, petty crime", r"\b(pirate|cultist|thief|villain|gangster|smuggler|bandit|burglar|con fox)"),
    ("retired and grandparents", r"\b(retired|retiree|grandma|grandpa|granny|fossil elder)"),
    ("ghost and graveyard jobs", r"\b(ghost|haunted|undertaker|coffin|crypt|witch|fortune|reaper|jump scarer|grave)"),
]


def census(rows, edge_counts):
    C = collections.Counter
    out = collections.OrderedDict()
    dists = ("hillvile", "hellvile")

    def by_district(key):
        t = {d: C() for d in dists}
        for r in rows:
            t[r["district"]][key(r)] += 1
        # most common first; ties in name order, so two runs give the same file (sets have no order)
        keys = sorted(set(t["hillvile"]) | set(t["hellvile"]),
                      key=lambda k: (-(t["hillvile"][k] + t["hellvile"][k]), str(k)))
        return [{"value": k, "hillvile": t["hillvile"][k], "hellvile": t["hellvile"][k],
                 "total": t["hillvile"][k] + t["hellvile"][k]} for k in keys]

    out["count"] = len(rows)
    out["species_by_district"] = by_district(lambda r: r["species"])
    out["family_by_district"] = by_district(lambda r: r["family"])
    out["life_stage_by_district"] = by_district(lambda r: r["life_stage"])
    out["pronoun_by_district"] = by_district(lambda r: r["pronoun"])
    for k in ("body", "head", "eyes", "brows", "nose", "mouth", "hair", "facial_hair", "ears", "horns",
              "tail", "wings", "halo", "marking", "top", "bottom", "shoes", "hat", "accessory", "aura",
              "pattern", "skin", "hair_color", "eye_color", "top_color", "bottom_color", "shoes_color",
              "hat_color", "accessory_color", "marking_color", "horn_color", "pattern_color", "highlight",
              "eye_count", "fangs", "height", "build", "head_size", "eye_size"):
        out[k + "_by_district"] = by_district(lambda r, k=k: r["look"][k])
    # worn-only colour counts (a hat colour only counts when a hat is worn, and so on)
    out["hat_color_worn"] = by_district(lambda r: r["look"]["hat_color"] if r["look"]["hat"] != "NONE" else "(no hat)")
    out["accessory_color_worn"] = by_district(
        lambda r: r["look"]["accessory_color"] if r["look"]["accessory"] != "NONE" else "(none)")
    out["top_color_worn"] = by_district(lambda r: r["look"]["top_color"] if r["look"]["top"] != "NONE" else "(no top)")
    out["bottom_color_worn"] = by_district(
        lambda r: r["look"]["bottom_color"] if r["look"]["bottom"] != "NONE" else "(no bottom)")
    out["horn_color_worn"] = by_district(
        lambda r: r["look"]["horn_color"] if r["look"]["horns"] != "NONE" else "(no horns)")
    out["marking_color_worn"] = by_district(
        lambda r: r["look"]["marking_color"] if r["look"]["marking"] != "NONE" else "(no marking)")
    out["pattern_color_worn"] = by_district(
        lambda r: r["look"]["pattern_color"] if r["look"]["pattern"] != "SOLID" else "(solid)")
    out["hair_color_worn"] = by_district(
        lambda r: r["look"]["hair_color"] if r["look"]["hair"] != "BALD" else "(bald)")
    out["skin_kind_by_district"] = by_district(lambda r: r["skin_kind"])
    ch = {d: C() for d in dists}
    for r in rows:
        for f in r["look"]["cheeks"] or ["(none)"]:
            ch[r["district"]][f] += 1
    out["cheek_flags"] = [{"value": k, "hillvile": ch["hillvile"][k], "hellvile": ch["hellvile"][k],
                           "total": ch["hillvile"][k] + ch["hellvile"][k]}
                          for k in sorted(set(ch["hillvile"]) | set(ch["hellvile"]),
                                          key=lambda k: (-(ch["hillvile"][k] + ch["hellvile"][k]), k))]
    tr = {d: C() for d in dists}
    for r in rows:
        for t in r["traits"] or ["(none)"]:
            tr[r["district"]][t] += 1
    out["traits"] = [{"value": k, "hillvile": tr["hillvile"][k], "hellvile": tr["hellvile"][k],
                      "total": tr["hillvile"][k] + tr["hellvile"][k]}
                     for k in sorted(set(tr["hillvile"]) | set(tr["hellvile"]),
                                     key=lambda k: (-(tr["hillvile"][k] + tr["hellvile"][k]), k))]
    fl = C()
    for r in rows:
        for f in r["flags"]:
            fl[(r["district"], f)] += 1
    out["flags"] = [{"district": d, "flag": f, "n": n} for (d, f), n in sorted(fl.items())]
    # species x life stage
    sx = collections.defaultdict(C)
    for r in rows:
        sx[(r["district"], r["species"])][r["life_stage"]] += 1
    out["species_life_stage"] = [dict({"district": d, "species": s}, **dict(v))
                                 for (d, s), v in sorted(sx.items())]
    # children and teens, with the show's kid check
    kids = [r for r in rows if r["life_stage"] == "child"]
    teens = [r for r in rows if r["life_stage"] == "teen"]
    elders = [r for r in rows if r["life_stage"] == "elder"]
    out["children"] = [{"id": r["id"], "name": r["name"], "district": r["district"], "species": r["species"],
                        "job": r["job"], "kid_look_problems": r["kid_look_problems"],
                        "height": r["look"]["height"], "body": r["look"]["body"]} for r in kids]
    out["teens"] = [{"id": r["id"], "name": r["name"], "district": r["district"], "species": r["species"],
                     "job": r["job"]} for r in teens]
    out["elders"] = [{"id": r["id"], "name": r["name"], "district": r["district"], "species": r["species"],
                      "job": r["job"]} for r in elders]
    out["children_passing_show_kid_check"] = {
        d: sum(1 for r in kids if r["district"] == d and not r["kid_look_problems"]) for d in dists}
    # jobs
    jobs = C(r["job"] for r in rows)
    out["distinct_jobs"] = len(jobs)
    out["jobs_repeated"] = [{"job": j, "n": n} for j, n in jobs.most_common() if n > 1]
    groups = []
    for label, rx in JOB_GROUPS:
        pat = re.compile(rx, re.I)
        m = [r for r in rows if pat.search(r["job"])]
        groups.append({"group": label,
                       "hillvile": sum(1 for r in m if r["district"] == "hillvile"),
                       "hellvile": sum(1 for r in m if r["district"] == "hellvile"),
                       "citizens": [{"id": r["id"], "name": r["name"], "job": r["job"], "species": r["species"],
                                     "life_stage": r["life_stage"]} for r in m]})
    out["job_groups"] = groups
    arch = collections.defaultdict(list)
    for r in rows:
        arch[r["archetype"]].append(r["id"])
    out["archetypes"] = [{"archetype": a, "n": len(v), "ids": v} for a, v in sorted(arch.items(), key=lambda x: x[1][0])]
    out["edges"] = edge_counts
    out["households"] = sum(1 for r in rows if r["household"])
    return out


def check_against_builder(rows):
    """Compare every look value and the stage with the game's own loader (read-only import)."""
    sys.dont_write_bytecode = True
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import roster_build as rb
    schema, by_id, _edges, _story, errors, _w = rb.load()
    if errors:
        raise SystemExit("roster_build.load(): %s" % errors[0])
    inv = {k: {v: n for n, v in schema.enums[k].items()} for k in schema.enums}
    paints = {v: n for n, v in schema.paints.items()}
    skins = {v: n for n, v in schema.skins.items()}
    bad = 0
    for r in rows:
        c = by_id[r["id"]]
        if c.name != r["name"] or (c.job or "") != r["job"] or (c.bio or "") != r["bio"]:
            bad += 1
            print("MISMATCH", r["id"], "name/job/bio")
        for k in LOOK_ORDER:
            v = c.v[k]
            kind = schema.fields[k][0]
            if kind == "enum":
                name = inv[k][v]
            elif kind == "int":
                name = v
            elif kind == "paint":
                name = paints[v]
            elif kind == "paint_or_none":
                name = "NONE" if v == 0xFF else paints[v]
            elif kind == "skin":
                name = "SKIN_" + skins[v] if v < 8 else paints[v - 8]
            elif kind == "cheeks":
                name = sorted(n for n, b in schema.cheeks.items() if v & b)
            mine = r["look"][k]
            if kind == "cheeks":
                mine = sorted(mine)
            if name != mine:
                bad += 1
                print("MISMATCH", r["id"], k, name, mine)
        stage = {0: "adult", 3: "child", 4: "teen", 5: "elder"}[rb.life_stage(c.v["traits"])]
        if stage != r["life_stage"]:
            bad += 1
            print("MISMATCH", r["id"], "stage", stage, r["life_stage"])
    print("check against tools/roster_build.py: %d citizens, %d mismatches" % (len(rows), bad))
    return bad


def main(argv):
    rows = build_rows()
    edge_counts = add_edges(rows)
    cen = census(rows, edge_counts)
    with open(os.path.join(OUT, "roster.json"), "w", encoding="utf-8") as f:
        json.dump({"source": "core/data/roster/*.txt (docs/ROSTER.md)", "look_order": LOOK_ORDER,
                   "note": "look values are catalog.h names without their prefix; skin is SKIN_* (natural) or a "
                           "paint name; highlight NONE = no highlight; cheeks is a list of CHEEK_* flags; "
                           "life_stage: child = trait KID, teen = TEEN, elder = ELDER, else adult; "
                           "kid_look_problems (children only) is the show's kid-look check, empty = passes",
                   "citizens": rows}, f, indent=1)
        f.write("\n")
    with open(os.path.join(OUT, "roster_census.json"), "w", encoding="utf-8") as f:
        json.dump(cen, f, indent=1)
        f.write("\n")
    print("wrote roster.json (%d citizens) and roster_census.json" % len(rows))
    if "--check" in argv:
        return 1 if check_against_builder(rows) else 0
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
