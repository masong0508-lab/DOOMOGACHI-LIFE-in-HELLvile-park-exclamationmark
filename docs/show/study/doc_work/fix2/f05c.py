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
seen = set()
for c in G:
    h = T(c).get('how_estimated') or ''
    m = pat.search(h)
    if m and float(m.group(1)) in (60.0, 20.0, 65.0, 102.0):
        k = h[:120]
        if k in seen: continue
        seen.add(k); print("-", h[:260])
