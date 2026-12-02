from base import *
import re
F = [c for c in cards if timed(c) and full(c)]
def method(c):
    h = (T(c).get('how_estimated') or '').lower()
    if 'gap' in h and ('4 s' in h or 'seconds' in h or ' s ' in h): return 'gap_rule'
    if 'location' in h or 'place' in h or 'scene change' in h or 'counted' in h: return 'reading'
    return 'other'
G = [c for c in F if method(c) == "gap_rule"]
pat = re.compile(r'(?:gaps?|pauses?|silences?|breaks?)[^.;]{0,40}?(?:of|over|above|>=|≥|>|longer than|at least|exceeding|more than)\s*(\d+(?:\.\d+)?)\s*(?:s\b|sec)', re.I)
pat2 = re.compile(r'(\d+(?:\.\d+)?)\s*(?:s|sec|seconds)\s*(?:or more|or longer|\+|and over|and up)', re.I)
th = collections.Counter(); miss = []
for c in G:
    h = T(c).get('how_estimated') or ''
    m = pat.search(h) or pat2.search(h)
    if m: th[float(m.group(1))] += 1
    else: miss.append(h[:150])
print(sorted(th.items()), sum(th.values()))
print(len(miss))
for x in miss[:40]: print(" -", x)
