# Print compact cards for close reading. Usage: python3 read.py comp1 START END | ids ID,ID,...
import json, glob, csv, sys, os
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
rows = {r["id"]: r for r in csv.DictReader(open(os.path.join(ROOT, "digest", "codes.csv")))}
cards = {}
for f in glob.glob(os.path.join(ROOT, "shards", "shard_*.json")):
    for c in json.load(open(f)):
        if c["id"] in rows: cards[c["id"]] = c
A = json.load(open(os.path.join(HERE, "assign.json")))
fam = {}
for a in A: fam.setdefault(a["id"], []).append((a["tid"], a["fam"], a["text"]))
if sys.argv[1] == "comp1":
    sel = sorted([i for i, r in rows.items() if r["comp"] == "1" and r["episode"] == "1"], key=lambda i: rows[i]["series"])
    sel = sel[int(sys.argv[2]):int(sys.argv[3])]
else:
    sel = sys.argv[2].split(",")
def cut(x, n): x = (x or "").replace("\n", " "); return x if len(x) <= n else x[:n] + "~"
for i in sel:
    c = cards[i]; r = rows[i]; s = c["structure"]
    print(f"## {i} {cut(r['series'],30)} e{r['episode']} {r['year']} {r['confidence'][0]} | lead {r['lead_type']} agency {r['lead_agency']} end {r['ending_kind']}")
    av = s.get("avant") or {}
    print("  AV:", cut(av.get("what_it_does", ""), 120), "| WANT:", cut(c["protagonist"].get("want", ""), 70))
    print("  CLX:", cut(s.get("climax", ""), 100), "| END:", cut(s.get("ending", ""), 100))
    for tid, f, t in fam.get(i, []):
        print(f"  {tid[-1]} [{f}] {t}")
