from base import *
import re
F = [c for c in cards if timed(c) and full(c)]
print("full-length timed:", len(F), "ep1", sum(c["episode"]==1 for c in F), "eps2-3", sum(c["episode"]!=1 for c in F))
def method(c):
    h = (T(c).get('how_estimated') or '').lower()
    if 'gap' in h and ('4 s' in h or 'seconds' in h or ' s ' in h): return 'gap_rule'
    if 'location' in h or 'place' in h or 'scene change' in h or 'counted' in h: return 'reading'
    return 'other'
by = collections.defaultdict(list)
for c in F: by[method(c)].append(c)
for m, cs in by.items():
    print(m, len(cs), q(num(T(c).get("scene_count_est")) for c in cs))
# thresholds stated in the gap-rule notes
th = collections.Counter()
for c in by["gap_rule"]:
    h = (T(c).get('how_estimated') or '').lower()
    m = re.findall(r'(\d+(?:\.\d+)?)\s*(?:s\b|sec|seconds)', h)
    th[m[0] if m else "none"] += 1
print(sorted(th.items(), key=lambda x: (x[0]=="none", float(x[0]) if x[0]!="none" else 0)))
print("examples other:", [T(c).get('how_estimated')[:80] for c in by["other"][:6]])
