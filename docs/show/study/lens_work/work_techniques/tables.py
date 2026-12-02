# Count tables for the technique-bank report. Writes tables.md next to this file.
import json, csv, os, glob, statistics as st
from collections import Counter, defaultdict
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
from families import NAMES, ORDER

A = json.load(open(os.path.join(HERE, "assign.json")))
rows = list(csv.DictReader(open(os.path.join(ROOT, "digest", "codes.csv"))))
out = []
P = out.append

# T1 base
P("### T1. The base (all techniques in the extract)\n")
P("| Base | cards | techniques |\n|---|---|---|")
cards = {a["id"]: a for a in A}
def base(name, f):
    ids = {a["id"] for a in A if f(a)}
    P(f"| {name} | {len(ids)} | {sum(1 for a in A if f(a))} |")
base("all", lambda a: True)
base("episode 1", lambda a: a["ep"] == 1)
base("episodes 2-3", lambda a: a["ep"] != 1)
base("on subtitles (S)", lambda a: a["conf"] == "S")
base("on synopsis (Y)", lambda a: a["conf"] == "Y")
base("closest comps", lambda a: a["comp"] == "1")
base("closest comps, episode 1", lambda a: a["comp"] == "1" and a["ep"] == 1)

# T2 families
groups = [("all", lambda a: True), ("ep 1", lambda a: a["ep"] == 1), ("ep 2-3", lambda a: a["ep"] != 1),
          ("on subs", lambda a: a["conf"] == "S"), ("comps", lambda a: a["comp"] == "1"),
          ("comps ep 1", lambda a: a["comp"] == "1" and a["ep"] == 1)]
tot = {g: sum(1 for a in A if f(a)) for g, f in groups}
P("\n### T2. Families by frequency (base: techniques; a technique has one family)\n")
P("| # | Family | " + " | ".join(f"{g} (N={tot[g]})" for g, f in groups) + " | cards with one (N=482) |")
P("|---|---|" + "---|" * (len(groups) + 1))
fam_c = Counter(a["fam"] for a in A)
ranked = sorted([k for k in ORDER + ["NONE"] if fam_c[k]], key=lambda k: -fam_c[k])
for i, k in enumerate(ranked, 1):
    cells = []
    for g, f in groups:
        n = sum(1 for a in A if f(a) and a["fam"] == k)
        cells.append(f"{n} ({100*n/tot[g]:.0f}%)")
    nc = len({a["id"] for a in A if a["fam"] == k})
    P(f"| {i} | {k}: {NAMES.get(k, 'not placed')} | " + " | ".join(cells) + f" | {nc} |")

# T3 codes tied to our weak points
def tab(dim, f, title, multi=False):
    sel = [r for r in rows if f(r)]
    c = Counter()
    for r in sel:
        for v in (r[dim].split("|") if multi else [r[dim]]):
            c[v] += 1
    P(f"\n**{title}** (base: {len(sel)} cards{'; a card can carry two codes' if multi else ''})\n")
    P("| code | n | share |\n|---|---|---|")
    for v, n in c.most_common():
        P(f"| {v} | {n} | {100*n/len(sel):.0f}% |")
ep1 = lambda r: r["episode"] == "1"
cep1 = lambda r: r["episode"] == "1" and r["comp"] == "1"
P("\n### T3. Codes that bear on our weak points (codes.csv)\n")
tab("want_shown_by", ep1, "How the lead's want is shown, episode 1")
tab("lead_agency", ep1, "What the lead does at the climax, episode 1")
tab("lead_agency", cep1, "What the lead does at the climax, comps episode 1")
tab("ending_kind", ep1, "Last story beat before the ending song, episode 1")
tab("c_part_job", ep1, "Scene after the ending song, episode 1")
tab("exposition", ep1, "How the rule is taught, episode 1", multi=True)
tab("payoff_style", ep1, "Setups and pay-offs, episode 1", multi=True)
tab("first_wrongness", ep1, "First dark or wrong signal, episode 1")
tab("avant_job", ep1, "Job of the cold open, episode 1")
# cross-tab newcomer leads
P("\n**Newcomer leads, episode 1: want shown by x lead agency** (base: episode 1 cards with lead_type newcomer)\n")
nl = [r for r in rows if ep1(r) and r["lead_type"] == "newcomer"]
ws = sorted({r["want_shown_by"] for r in nl}); la = ["acts", "helps", "watches", "fails", "na"]
P(f"N = {len(nl)}\n")
P("| want shown by | " + " | ".join(la) + " | total |\n|---|" + "---|" * (len(la) + 1))
for w in ws:
    cs = [sum(1 for r in nl if r["want_shown_by"] == w and r["lead_agency"] == x) for x in la]
    P(f"| {w} | " + " | ".join(map(str, cs)) + f" | {sum(cs)} |")
# ending kind by dark level ep1
P("\n**Ending kind by dark level, episode 1** (base: 162 episode 1 cards)\n")
dl = ["none", "hint", "threat", "death_or_gore"]
ek = [k for k, n in Counter(r["ending_kind"] for r in rows if ep1(r)).most_common()]
P("| ending | " + " | ".join(dl) + " |\n|---|" + "---|" * len(dl))
for e in ek:
    P(f"| {e} | " + " | ".join(str(sum(1 for r in rows if ep1(r) and r["ending_kind"] == e and r["dark_level"] == d)) for d in dl) + " |")

# T4 timing per card from shards
cardsfull = {}
for f in glob.glob(os.path.join(ROOT, "shards", "shard_*.json")):
    for c in json.load(open(f)):
        cardsfull[c["id"]] = c
_ids = {r["id"] for r in rows}
cardsfull = {k: v for k, v in cardsfull.items() if k in _ids}
comp = {r["id"]: r["comp"] for r in rows}
def tm(sel, key):
    v = [c["timing"][key] for c in sel if isinstance(c.get("timing"), dict) and isinstance(c["timing"].get(key), (int, float))]
    return v
P("\n### T4. Talk density and silence, per card (shards, subtitle timing)\n")
P("| Base | n with timing | lines/min median | lines/min q1 | cards at or under 10 lines/min | longest silence median (s) |\n|---|---|---|---|---|---|")
for name, f in [("all", lambda c: True), ("episode 1", lambda c: c["episode"] == 1),
                ("comps episode 1", lambda c: c["episode"] == 1 and comp.get(c["id"]) == "1")]:
    sel = [c for c in cardsfull.values() if f(c)]
    lpm = tm(sel, "lines_per_min"); sil = tm(sel, "longest_silence_s")
    q1 = st.quantiles(lpm, n=4)[0] if len(lpm) > 3 else 0
    P(f"| {name} | {len(lpm)} | {st.median(lpm):.1f} | {q1:.1f} | {sum(1 for x in lpm if x <= 10)} of {len(lpm)} | {st.median(sil):.1f} |")
open(os.path.join(HERE, "tables.md"), "w").write("\n".join(out) + "\n")
print("wrote tables.md", len(out), "lines; cards in shards", len(cardsfull))
