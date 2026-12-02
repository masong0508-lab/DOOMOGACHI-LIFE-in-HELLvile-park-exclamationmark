import sys, os, collections
sys.argv = sys.argv[:1]
sys.path.insert(0, "/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/docs/show/study")
import codebook as B
a = {r["id"]: r for r in B.read_codes("A.jsonl")}
b = {r["id"]: r for r in B.read_codes("B.jsonl")}
ids = sorted(set(a) & set(b))
print("n", len(ids))
for d, (_, multi, _c) in B.BOOK.items():
    if multi:
        continue
    n = len(ids)
    po = sum(1 for i in ids if a[i].get(d) == b[i].get(d)) / n
    ca = collections.Counter(a[i].get(d) for i in ids)
    cb = collections.Counter(b[i].get(d) for i in ids)
    pe = sum(ca[k] * cb[k] for k in set(ca) | set(cb)) / n / n
    k = (po - pe) / (1 - pe) if pe < 1 else float("nan")
    top = ca.most_common(1)[0]
    print(f"{d:16s} raw {po*100:5.1f}%  chance {pe*100:5.1f}%  kappa {k:5.2f}   A top {top}  B top {cb.most_common(1)[0]}")
