import sys, collections, re
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter
timed=[c for c in cards if num((c.get('timing') or {}).get('n_lines')) and (c.get('runtime_min') or 0)>=21]
def body(c):
    op,ed=songs(c)
    last=num(c['timing'].get('last_dialogue_s'))
    if not last: return None
    return last - sum(g['length_s'] for g in (op,ed) if g and g['start_s']<last)
def per_scene(c):
    n=num(c['timing'].get('scene_count_est')); b=body(c)
    return b/n if n and b else None
rx=re.compile(r'(?:gaps?|pauses?|silences?|breaks?|jumps?)\s+(?:of|over|longer than|above|>=?|at least|exceeding|greater than)?\s*(?:at least\s*)?(\d+(?:\.\d+)?)\s*(?:s\b|sec|seconds)')
def thr(c):
    h=(c['timing'].get('how_estimated') or '').lower()
    judged = any(w in h for w in ('place and time jumps','speaker group','speaker-set','place or time jumps','by place','segment cards','part cards','sign cards','topic'))
    m=rx.search(h)
    if judged: return 'judged (place/time/speaker changes)'
    if m:
        v=float(m.group(1))
        if v<=5: return 'pause >= 4-5 s'
        if v<=7: return 'pause >= 6-7 s'
        if v<=9: return 'pause >= 8-9 s'
        if v<=12: return 'pause >= 10-12 s'
        if v<=30: return 'pause >= 15-30 s'
        return 'unparsed'
    return 'unparsed'
bym=collections.defaultdict(list)
for c in timed:
    bym[thr(c)].append(c)
tot=0
for k,v in sorted(bym.items(), key=lambda kv:kv[0]):
    tot+=len(v)
    print(f"{k:40s} n={len(v):3d} scenes", q(num(c['timing'].get('scene_count_est')) for c in v), ' sec/scene', q(per_scene(c) for c in v))
print(tot)
for h,n in C(c['timing'].get('how_estimated') for c in bym['unparsed']).most_common(30):
    print(n, '|', (h or '')[:260])
