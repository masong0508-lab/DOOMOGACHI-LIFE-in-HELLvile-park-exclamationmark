"""recount.py - the figures ANIME_STRUCTURE_STUDY.md marks "recount", and the ones its check corrected.
Run from the repository root:  python3 show/build/anime_study/doc_work/recount.py
Uses digest.py's own loader, song rule and quartile rule, so it agrees with stats.md.
Part 5 reads codes.csv as step 2 of section 8 writes it (here: show/build/anime_study/digest/).
"""
import collections, csv, glob, json, os, sys
sys.argv = sys.argv[:1]
sys.path.insert(0, "docs/show/study")
import codebook as B, digest as D
cards, _ = D.load()
T, S, num, q = D.T, D.S, D.num, D.q
comp = lambda c: any(k in c["series"].lower() for k in D.COMPS)
files = sorted(glob.glob("docs/show/study/cards/cards_*.json"))
raw = sum(1 for f in files for c in json.load(open(f)) if isinstance(c, dict) and c.get("series"))
episodes = B.load_cards("docs/show/study/cards")
print("card entries:", raw, "| episodes:", len(episodes), "| kept:", len(cards))     # 552 | 495 | 482
timed = [c for c in cards if num(T(c).get("n_lines"))]
print("lines:", {k: sum(T(c)["n_lines"] for c in timed if c["confidence"] == k) for k in ("subtitles", "transcript")})  # 144567, 282
syn = [c for c in cards if c["confidence"] == "synopsis"]
print("synopses citing Wikipedia:", sum(any("wikipedia.org" in s.get("url", "") for s in c.get("sources", [])) for c in syn), "of", len(syn))  # 43 of 54
# 1. talk after the ending song (sound.md: 232 of 323 by its own gap rule)
after, n_ed = [], 0
for c in timed:
    ed = D.songs(c)[1]
    if ed:
        n_ed += 1
        last = num(T(c).get("last_dialogue_s"))
        if last and last > ed["start_s"] + ed["length_s"]:
            after.append(last - ed["start_s"] - ed["length_s"])
print("talk after the ending song:", len(after), "of", n_ed, q(after))               # 243 of 315, 18.5 s
# 2. cold-open lengths; three Yuki Yuna synopsis cards carry lengths from a signs-only subtitle file
av = lambda c: (S(c).get("avant") or {}).get("present") is True
L = lambda cs: q(num((S(c).get("avant") or {}).get("length_s")) for c in cs if av(c))
e1 = [c for c in cards if c["episode"] == 1]
e23 = [c for c in cards if c["episode"] in (2, 3)]
for name, cs in (("ep 1", e1), ("eps 2-3", e23), ("comps ep 1", [c for c in e1 if comp(c)])):
    print("cold open", name, L(cs), "| no synopsis:", L([c for c in cs if c["confidence"] != "synopsis"]))
    # ep 1: 100 s, n=98 | 97; eps 2-3: 60 s, n=197 | 195; comps: 102.5 s, n=42 | 100 s, n=41
# 3. long opening songs, full-length timed episode 1 cards (structure.md gave all 43's 1:45 for the 37)
full = lambda c: c.get("runtime_min") is None or (num(c.get("runtime_min")) or 0) >= 21
ops = [(c, D.songs(c)[0]) for c in e1 if num(T(c).get("n_lines")) and full(c)]
lng = [(c, o) for c, o in ops if o and o["length_s"] >= 95]
print("long songs:", q(o["start_s"] for c, o in lng), "| after a cold open:", q(o["start_s"] for c, o in lng if av(c)))
# 43: 105 s (51.5 to 135.7); 37: 114 s (58 to 144)
# 4. series by decade of episode 1 (structure.md's "1990s" row is everything before 2000)
print("by decade:", sorted(collections.Counter(int(c["year"]) // 10 * 10 for c in e1).items()))
old = [c for c in e1 if int(c["year"]) < 2000]
print("before 2000:", len(old), sum(av(c) for c in old))                             # 17, 4
# 5. engine pairings from the codes (engine.md)
code = {(r["series"], int(r["episode"])): r for r in csv.DictReader(open("show/build/anime_study/digest/codes.csv"))}
by = collections.defaultdict(dict)
for c in cards:
    by[c["series"]][c["episode"]] = c
three = [s for s, d in by.items() if set(d) == {1, 2, 3}]
f = "same_format_new_case"
for end in ("cliffhanger", "gag_button", "new_normal", "ominous_hint"):
    rel = [(code[(s, 2)]["relation_to_ep1"], code[(s, 3)]["relation_to_ep1"]) for s in three if code[(s, 1)]["ending_kind"] == end]
    print(end, len(rel), "format twice", sum(a == b == f for a, b in rel), "once", sum((a == f) != (b == f) for a, b in rel))
nl = [s for s in three if code[(s, 1)]["lead_type"] == "newcomer"]
print("newcomer-led, all three eps:", len(nl), "resident by ep 2:", sum(code[(s, 2)]["lead_type"] == "resident" for s in nl))  # 46, 26
pairs = [(L([d[1]]), L([d[2]])) for d in by.values() if 1 in d and 2 in d and L([d[1]]) and L([d[2]])]
print("cold open in eps 1 and 2:", len(pairs), "ep 1 longer:", sum(a["median"] > b["median"] for a, b in pairs))  # 86, 56
# 6. mid-episode break: the sound lens's list (work_sound/b6_reading.py) less three midpoint times
brk = [615, 615, 615, 694, 698, 712, 709, 748, 758, 720, 727, 655, 664, 556, 816, 695, 787, 681, 717, 629, 870, 700]
print("break:", q(brk))                                                              # n=22, 699 s (657.2 to 725.2)
# 7. agreement beyond chance (Cohen's kappa), one-code questions, the 48 double-coded cards
g = ("g02", "g11", "g20", "h01")
A = {r["id"]: r for x in g for r in B.read_codes(f"docs/show/study/codes/codes_{x}.jsonl")}
Z = {r["id"]: r for x in g for r in B.read_codes(f"docs/show/study/codes_second/codes_{x}.jsonl")}
ids = sorted(set(A) & set(Z))
for d, (_, multi, _c) in B.BOOK.items():
    if not multi:
        po = sum(A[i][d] == Z[i][d] for i in ids) / len(ids)
        ca, cz = collections.Counter(A[i][d] for i in ids), collections.Counter(Z[i][d] for i in ids)
        pe = sum(ca[k] * cz[k] for k in ca) / len(ids) ** 2
        print(f"kappa {d}: {(po - pe) / (1 - pe):.2f}")                              # want_shown_by: 0.15
# 8. code rows left over from cards that a re-read replaced ("unknown id" in codebook.py check)
known = {c["id"] for c in episodes}
rows = [json.loads(x) for p in glob.glob("docs/show/study/codes/codes_*.jsonl") for x in open(p) if x.strip()]
print("code rows for replaced cards:", sum(r.get("id") not in known for r in rows))  # 53
# 9. technique families, from the technique lens's own assignment file (its report table is one pass older)
a = "show/build/anime_study/lens/work_techniques/assign.json"
if os.path.exists(a):
    print(collections.Counter(x["fam"] for x in json.load(open(a))).most_common())
