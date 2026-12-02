# Assign each technique a primary (and secondary) family; write assign.json.
# Usage: python3 run.py [counts|sample CODE N|unassigned N|second CODE N]
import json, sys, os, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from families import rank, NAMES, ORDER

HERE = os.path.dirname(os.path.abspath(__file__))
fl = json.load(open(os.path.join(HERE, "flat.json")))
ovr_path = os.path.join(HERE, "overrides.json")
OVR = json.load(open(ovr_path)) if os.path.exists(ovr_path) else {}

assign = []
for t in fl:
    r, sc = rank(t["text"])
    prim = r[0] if r else "NONE"
    # an ending beat whose job is to pull to the next episode is a HOOK
    if prim == "ENDING" and sc.get("HOOK", 0) >= 1.5:
        prim = "HOOK"
    prim = OVR.get(t["tid"], prim)
    sec = [c for c in r if c != prim][:2]
    assign.append(dict(tid=t["tid"], id=t["id"], series=t["series"], ep=t["ep"], year=t["year"],
                       conf=t["conf"], comp=t["comp"], text=t["text"], fam=prim, sec=sec,
                       top=round(sc.get(prim, 0), 1)))
json.dump(assign, open(os.path.join(HERE, "assign.json"), "w"), indent=0)

mode = sys.argv[1] if len(sys.argv) > 1 else "counts"
if mode == "counts":
    from collections import Counter
    c = Counter(a["fam"] for a in assign)
    c1 = Counter(a["fam"] for a in assign if a["ep"] == 1)
    cc = Counter(a["fam"] for a in assign if a["comp"] == "1")
    for k in ORDER + ["NONE"]:
        print(f"{k:9s} {c[k]:4d} ep1 {c1[k]:3d} comp {cc[k]:3d}  {NAMES.get(k,'')}")
    print("total", len(assign), "overrides", len(OVR))
elif mode == "sample":
    code, n = sys.argv[2], int(sys.argv[3])
    pool = [a for a in assign if a["fam"] == code]
    random.seed(int(sys.argv[4]) if len(sys.argv) > 4 else 1)
    for a in random.sample(pool, min(n, len(pool))):
        print(a["tid"], ",".join(a["sec"]), "|", a["text"][:115])
elif mode == "unassigned":
    pool = [a for a in assign if a["fam"] == "NONE"]
    for a in pool[: int(sys.argv[2])]:
        print(a["tid"], "|", a["text"][:120])
