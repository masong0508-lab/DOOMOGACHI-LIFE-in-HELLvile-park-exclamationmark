#!/usr/bin/env python3
"""digest.py - numbers and per-topic extracts from the anime structure cards.

    python3 docs/show/study/digest.py [CARDS_DIR] [OUT_DIR]

CARDS_DIR holds cards_*.json (default: docs/show/study/cards). Writes into OUT_DIR
(default: show/build/anime_study/digest):
    stats.json, stats.md       every count the study quotes (one place, recomputable)
    corpus.md                  the corpus table (series, year, tags, what each card stands on)
    lens_*.jsonl               compact per-topic extracts, one JSON object per line
No network, no randomness: the same cards give the same files.
"""
import collections
import glob
import json
import os
import re
import statistics as st
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
CARDS = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "cards")
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(REPO, "show", "build", "anime_study", "digest")

# The comps: series near this show. Matched on the series name, lower case, as a substring.
# COMPS (broad) flags a card in the counts: a cute, comic or everyday surface over horror, death or a
# secret; a small community with a rule nobody says aloud; a cute creature or invader in a town; dark or
# supernatural comedy.
COMPS = [
    "madoka", "school-live", "gakkou gurashi", "higurashi", "made in abyss", "zombie land saga",
    "dorohedoro", "dandadan", "chainsaw man", "paranoia agent", "mob psycho", "soul eater", "wonder egg",
    "shadows house", "hanako", "girls' last tour", "kemono friends", "promised neverland",
    "summer time rendering", "odd taxi", "kyousougiga", "natsume", "mushishi", "xxxholic", "mononoke",
    "hell girl", "gegege", "yo-kai watch", "from the new world", "erased", "another", "shiki",
    "dennou coil", "haibane", "ghost stories", "hell teacher", "dusk maiden", "ghost hunt",
    "dropkick", "mieruko", "iruma", "demon girl next door", "princess tutu", "penguindrum",
    "sarazanmai", "angel beats", "death parade", "magical girl raising", "yuki yuna",
    "humanity has declined", "sayonara zetsubou", "welcome to the n.h.k", "arakawa under the bridge",
    "land of the lustrous", "to your eternity", "kaiba", "sonny boy", "squid girl", "sgt. frog",
    "onegai my melody", "kirby", "tamagotchi", "hozuki", "devil is a part-timer", "panty & stocking",
    "gabriel dropout", "beelzebub", "nyaruko", "is this a zombie", "beastars", "flying witch",
]
# COMPS_DEEP: the two dozen closest, whose full cards go to the comps lens for close reading.
COMPS_DEEP = [
    "madoka", "school-live", "higurashi", "made in abyss", "zombie land saga", "dorohedoro",
    "kemono friends", "shadows house", "hanako", "wonder egg", "promised neverland",
    "summer time rendering", "another", "shiki", "from the new world", "dropkick", "mieruko",
    "princess tutu", "squid girl", "onegai my melody", "kirby", "tamagotchi", "gegege", "hell teacher",
    "humanity has declined",
]


def num(x):
    return x if isinstance(x, (int, float)) and not isinstance(x, bool) else None


def q(vals):
    v = sorted(x for x in vals if x is not None)
    if not v:
        return None
    if len(v) == 1:
        return dict(n=1, min=v[0], q1=v[0], median=v[0], q3=v[0], max=v[0])
    qs = st.quantiles(v, n=4, method="inclusive")
    return dict(n=len(v), min=round(v[0], 1), q1=round(qs[0], 1), median=round(qs[1], 1),
                q3=round(qs[2], 1), max=round(v[-1], 1))


dropped = []     # (series, episode) of cards left out because they stood on memory only
GROUND = {"subtitles": 3, "transcript": 3, "synopsis": 2, "memory": 1}


def load():
    cards, bad = [], []
    for f in sorted(glob.glob(os.path.join(CARDS, "cards_*.json"))):
        try:
            d = json.load(open(f, encoding="utf-8"))
        except Exception as e:  # noqa: BLE001
            bad.append((os.path.basename(f), str(e)))
            continue
        for c in d:
            if isinstance(c, dict) and c.get("series"):
                c["_group"] = os.path.basename(f)[6:-5]
                cards.append(c)
    # one card per episode: the one on the strongest source wins (subtitles or transcript, then synopsis);
    # between equals the later file wins (cards_r*: re-reads with subtitles)
    best = {}
    for i, c in enumerate(cards):
        k = (c["series"], c.get("episode"))
        if k not in best or GROUND.get(c.get("confidence"), 0) >= GROUND.get(cards[best[k]].get("confidence"), 0):
            best[k] = i
    cards = [c for i, c in enumerate(cards) if best[(c["series"], c.get("episode"))] == i]
    for c in cards:
        if c.get("confidence") == "memory":         # a card that stands on no fetched source is not evidence
            dropped.append((c["series"], c.get("episode")))
    cards = [c for c in cards if c.get("confidence") != "memory"]
    return cards, bad


def S(c):
    return c.get("structure") or {}


def T(c):
    return c.get("timing") or {}


def songs(c):
    """(op, ed) as dicts with start_s/length_s, from the song gaps (None when not seen)."""
    gaps = [g for g in (T(c).get("song_gaps") or []) if num(g.get("start_s")) is not None and num(g.get("length_s"))]
    last = num(T(c).get("last_dialogue_s")) or 1440
    op = next((g for g in gaps if g["start_s"] < 420 and 55 <= g["length_s"] <= 150), None)
    ed = next((g for g in reversed(gaps) if g["start_s"] > last * 0.75 and 55 <= g["length_s"] <= 200 and g is not op), None)
    return op, ed


def main():
    cards, bad = load()
    os.makedirs(OUT, exist_ok=True)
    series = collections.OrderedDict()
    for c in cards:
        series.setdefault(c["series"], []).append(c)
    for v in series.values():
        v.sort(key=lambda c: c.get("episode") or 0)
    conf = collections.Counter(c.get("confidence") or "unknown" for c in cards)
    timed = [c for c in cards if num(T(c).get("n_lines"))]
    stats = dict(n_cards=len(cards), n_series=len(series), unreadable_files=bad, confidence=dict(conf),
                 dropped_memory_only=dropped,
                 n_with_dialogue_timing=len(timed),
                 n_dialogue_lines_measured=int(sum(T(c).get("n_lines") or 0 for c in timed)))

    # ---- by episode number
    by_ep = {}
    for ep in (1, 2, 3):
        cs = [c for c in cards if c.get("episode") == ep]
        known = [c for c in cs if isinstance((S(c).get("avant") or {}).get("present"), bool)]
        av = [c for c in known if S(c)["avant"]["present"]]
        by_ep[ep] = dict(
            n=len(cs),
            avant_known=len(known), avant_present=len(av),
            avant_length_s=q(num((S(c).get("avant") or {}).get("length_s")) for c in av),
            op_position=dict(collections.Counter(S(c).get("op_position") or "unknown" for c in cs)),
            c_part_present=sum(1 for c in cs if S(c).get("c_part")),
            next_hook_present=sum(1 for c in cs if S(c).get("next_hook")),
            first_dialogue_s=q(num(T(c).get("first_dialogue_s")) for c in cs),
        )
    stats["by_episode"] = by_ep

    # ---- songs and the story time between them (cards with dialogue timing only)
    ops, eds, body = [], [], []
    for c in timed:
        op, ed = songs(c)
        if op:
            ops.append(op)
        if ed:
            eds.append(ed)
        last = num(T(c).get("last_dialogue_s"))
        if last:
            body.append(last - sum(g["length_s"] for g in (op, ed) if g and g["start_s"] < last))
    stats["op_start_s"] = q(o["start_s"] for o in ops)
    stats["op_length_s"] = q(o["length_s"] for o in ops)
    stats["ed_start_s"] = q(e["start_s"] for e in eds)
    stats["ed_length_s"] = q(e["length_s"] for e in eds)
    stats["story_seconds_outside_songs"] = q(body)
    stats["lines_per_min"] = q(num(T(c).get("lines_per_min")) for c in timed)
    stats["longest_silence_s"] = q(num(T(c).get("longest_silence_s")) for c in timed)
    stats["scene_count_est"] = q(num(T(c).get("scene_count_est")) for c in timed)
    sl = []
    for c, b in zip(timed, body):
        n = num(T(c).get("scene_count_est"))
        if n and b:
            sl.append(b / n)
    stats["seconds_per_scene_est"] = q(sl)
    stats["a_part_beats"] = q(len(S(c).get("a_part") or []) for c in cards)
    stats["b_part_beats"] = q(len(S(c).get("b_part") or []) for c in cards)
    stats["setups_payoffs_per_card"] = q(len(c.get("setups_payoffs") or []) for c in cards)
    stats["has_shift_technique"] = sum(1 for c in cards if (c.get("tone") or {}).get("shift_technique"))
    stats["has_dark_devices"] = sum(1 for c in cards if (c.get("tone") or {}).get("dark_or_horror_devices"))

    # ---- pace by rough family (from the genre tags)
    fam_rx = collections.OrderedDict([
        ("comedy / slice of life", r"slice|comedy|gag|school|daily|iyashikei|parody"),
        ("horror / dark / thriller", r"horror|dark|thriller|psycholog|mystery|gore|suspense"),
        ("action / adventure", r"action|adventure|shonen|battle|mecha|fantasy"),
    ])
    fam = {}
    for name, rx in fam_rx.items():
        cs = [c for c in timed if re.search(rx, " ".join(c.get("genre_tags") or []).lower())]
        fam[name] = dict(n=len(cs), lines_per_min=q(num(T(c).get("lines_per_min")) for c in cs),
                         longest_silence_s=q(num(T(c).get("longest_silence_s")) for c in cs),
                         scene_count_est=q(num(T(c).get("scene_count_est")) for c in cs))
    stats["pace_by_family"] = fam
    tags = collections.Counter(t.lower() for c in cards for t in (c.get("genre_tags") or []))
    stats["top_genre_tags"] = tags.most_common(40)

    json.dump(stats, open(os.path.join(OUT, "stats.json"), "w"), indent=1)

    # ---- stats.md
    L = ["# Anime structure study: the numbers", "",
         "Made by `docs/show/study/digest.py` from the cards. Do not edit by hand.", "",
         f"* Cards: **{len(cards)}** episodes of **{len(series)}** series (episodes 1 to 3 of each).",
         "* What each card stands on: " + ", ".join(f"{k} {v}" for k, v in sorted(conf.items(), key=lambda kv: -kv[1])) + ".",
         f"* Cards with measured dialogue timing: **{len(timed)}** ({stats['n_dialogue_lines_measured']:,} subtitle lines measured).",
         f"* Left out: {len(dropped)} cards that stood on memory only (no source could be fetched).", ""]

    def row(name, d, unit=""):
        if not d:
            return f"| {name} | 0 | | | | | |"
        return f"| {name} | {d['n']} | {d['min']}{unit} | {d['q1']}{unit} | **{d['median']}{unit}** | {d['q3']}{unit} | {d['max']}{unit} |"

    L += ["## The cold open (avant) and the opening song, by episode number", "",
          "| Episode | cards | avant present / known | avant length, median (quartiles) | OP after avant | OP at start | OP at end | no OP | unknown | after-credits scene | hook to next episode |",
          "|---|---|---|---|---|---|---|---|---|---|---|"]
    for ep in (1, 2, 3):
        b = by_ep[ep]
        al = b["avant_length_s"]
        op = b["op_position"]
        L.append(f"| {ep} | {b['n']} | {b['avant_present']} / {b['avant_known']} | "
                 + (f"{al['median']} s ({al['q1']} to {al['q3']}), n={al['n']}" if al else "no data")
                 + f" | {op.get('after_avant', 0)} | {op.get('at_start', 0)} | {op.get('at_end', 0)} | {op.get('none', 0)} | {op.get('unknown', 0)} | {b['c_part_present']} | {b['next_hook_present']} |")
    L += ["", "## Timing measured from subtitle files", "",
          "| Measure | n | min | q1 | median | q3 | max |", "|---|---|---|---|---|---|---|",
          row("First line of dialogue (s from the start), episode 1", by_ep[1]["first_dialogue_s"]),
          row("Opening song starts at (s)", stats["op_start_s"]),
          row("Opening song gap (s)", stats["op_length_s"]),
          row("Ending song starts at (s)", stats["ed_start_s"]),
          row("Ending song gap (s)", stats["ed_length_s"]),
          row("Story time outside the songs (s)", stats["story_seconds_outside_songs"]),
          row("Dialogue lines per minute", stats["lines_per_min"]),
          row("Longest silence outside the songs (s)", stats["longest_silence_s"]),
          row("Scenes per episode (estimate)", stats["scene_count_est"]),
          row("Seconds per scene (estimate)", stats["seconds_per_scene_est"]), "",
          "## Pace by rough family (genre tags)", "",
          "| Family | cards | lines per minute, median (quartiles) | longest silence, median | scenes, median |", "|---|---|---|---|---|"]
    for name, d in fam.items():
        lp, ls, sc = d["lines_per_min"], d["longest_silence_s"], d["scene_count_est"]
        L.append(f"| {name} | {d['n']} | " + (f"{lp['median']} ({lp['q1']} to {lp['q3']})" if lp else "") + " | "
                 + (f"{ls['median']} s" if ls else "") + " | " + (f"{sc['median']}" if sc else "") + " |")
    L += ["", "## Card shape", "",
          "| Measure | n | min | q1 | median | q3 | max |", "|---|---|---|---|---|---|---|",
          row("Beats listed before the midpoint", stats["a_part_beats"]),
          row("Beats listed after the midpoint", stats["b_part_beats"]),
          row("Setup and pay-off pairs per card", stats["setups_payoffs_per_card"]), "",
          f"* Cards that name a technique for moving between light and dark: {stats['has_shift_technique']} of {len(cards)}.",
          f"* Cards that list a dark or horror device: {stats['has_dark_devices']} of {len(cards)}.", "",
          "## Most common genre tags", "", ", ".join(f"{t} ({n})" for t, n in stats["top_genre_tags"]), ""]
    open(os.path.join(OUT, "stats.md"), "w").write("\n".join(L))

    # ---- corpus.md
    letter = {"subtitles": "S", "transcript": "T", "synopsis": "Y", "memory": "M"}
    C = ["| # | Series | Year | Tags | Ep 1, 2, 3 stand on | Avant ep 1 (s) | OP in ep 1 |", "|---|---|---|---|---|---|---|"]
    for i, (name, cs) in enumerate(series.items(), 1):
        e1 = next((c for c in cs if c.get("episode") == 1), cs[0])
        av = S(e1).get("avant") or {}
        C.append(f"| {i} | {name} | {e1.get('year') or ''} | {', '.join((e1.get('genre_tags') or [])[:3])} | "
                 + " ".join(letter.get(c.get('confidence'), '?') for c in cs) + " | "
                 + (str(av.get('length_s')) if av.get('present') and av.get('length_s') is not None else ('yes' if av.get('present') else 'none' if av.get('present') is False else '?'))
                 + f" | {S(e1).get('op_position') or '?'} |")
    C += ["", "S = English subtitle file with timing, T = transcript, Y = episode synopsis only, M = memory only."]
    open(os.path.join(OUT, "corpus.md"), "w").write("\n".join(C))

    # ---- lens extracts
    def head(c):
        return dict(series=c["series"], ep=c.get("episode"), year=c.get("year"), tags=(c.get("genre_tags") or [])[:4],
                    conf=letter.get(c.get("confidence"), "?"))

    def dump(name, rows):
        with open(os.path.join(OUT, name), "w", encoding="utf-8") as f:
            for r in rows:
                f.write(json.dumps(r, ensure_ascii=False, separators=(",", ":")) + "\n")
        return os.path.getsize(os.path.join(OUT, name))

    sizes = {}
    sizes["lens_structure.jsonl"] = dump("lens_structure.jsonl", [
        dict(head(c), title=c.get("title"), runtime_min=c.get("runtime_min"), avant=S(c).get("avant"), op=S(c).get("op_position"),
             midpoint=S(c).get("midpoint_turn"), climax=S(c).get("climax"), ending=S(c).get("ending"),
             c_part=S(c).get("c_part"), next_hook=S(c).get("next_hook"), timing=c.get("timing")) for c in cards])
    sizes["lens_drive.jsonl"] = dump("lens_drive.jsonl", [
        dict(head(c), protagonist=c.get("protagonist"), exposition=c.get("world_rule_exposition"),
             a_part=S(c).get("a_part"), midpoint=S(c).get("midpoint_turn"), b_part=S(c).get("b_part"),
             climax=S(c).get("climax")) for c in cards if c.get("episode") == 1])
    sizes["lens_tone.jsonl"] = dump("lens_tone.jsonl", [
        dict(head(c), tone=c.get("tone"), setups_payoffs=c.get("setups_payoffs")) for c in cards])
    sizes["lens_sound.jsonl"] = dump("lens_sound.jsonl", [
        dict(head(c), sound=c.get("sound_and_music_notes"), shift=(c.get("tone") or {}).get("shift_technique"),
             avant=(S(c).get("avant") or {}).get("what_it_does") if c.get("episode") == 1 else None,
             ending=S(c).get("ending"), timing=c.get("timing")) for c in cards])
    sizes["lens_engine.jsonl"] = dump("lens_engine.jsonl", [
        dict(series=name, year=cs[0].get("year"), tags=(cs[0].get("genre_tags") or [])[:4],
             eps=[dict(ep=c.get("episode"), conf=letter.get(c.get("confidence"), "?"), want=(c.get("protagonist") or {}).get("want"),
                       obstacle=(c.get("protagonist") or {}).get("obstacle"),
                       first_beat=(S(c).get("a_part") or [None])[0], midpoint=S(c).get("midpoint_turn"),
                       climax=S(c).get("climax"), ending=S(c).get("ending"), next_hook=S(c).get("next_hook")) for c in cs])
        for name, cs in series.items()])
    sizes["lens_techniques.jsonl"] = dump("lens_techniques.jsonl", [
        dict(head(c), borrowable=c.get("borrowable")) for c in cards])
    comp = [c for c in cards if any(k in c["series"].lower() for k in COMPS)]
    deep = [c for c in cards if any(k in c["series"].lower() for k in COMPS_DEEP)]
    sizes["lens_comps.jsonl"] = dump("lens_comps.jsonl", [{k: v for k, v in c.items() if k not in ("sources", "_group")} for c in deep])
    stats["comps_series"] = sorted({c["series"] for c in comp})
    stats["comps_deep_series"] = sorted({c["series"] for c in deep})
    stats["extract_bytes"] = sizes
    json.dump(stats, open(os.path.join(OUT, "stats.json"), "w"), indent=1)
    print(f"{len(cards)} cards, {len(series)} series, confidence {dict(conf)}, timed {len(timed)}")
    print("comps:", len(stats["comps_series"]), "series,", len(comp), "cards; deep:", len(stats["comps_deep_series"]), "series,", len(deep), "cards")
    for k, v in sizes.items():
        print(f"  {k:26s} {v / 1024:7.0f} KB")
    if bad:
        print("UNREADABLE:", bad)


if __name__ == "__main__":
    main()
