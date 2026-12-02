import sys, collections, re
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter
timed=[c for c in cards if num((c.get('timing') or {}).get('n_lines'))]
def body(c):
    op,ed=songs(c)
    last=num(c['timing'].get('last_dialogue_s'))
    if not last: return None
    return last - sum(g['length_s'] for g in (op,ed) if g and g['start_s']<last)
def thr(c):
    h=(c['timing'].get('how_estimated') or '').lower()
    m=re.search(r'(\d+(?:\.\d+)?)\s*(?:s\b|sec|seconds)', h)
    if 'place and time jumps' in h or 'speaker group' in h or 'speaker-set' in h or 'location' in h or 'topic' in h:
        return 'judged'
    if m: return m.group(1)+'s'
    return 'other'
bym=collections.defaultdict(list)
for c in timed:
    bym[thr(c)].append(c)
for k,v in sorted(bym.items(), key=lambda kv:-len(kv[1])):
    print(k, len(v), 'scenes', q(num(c['timing'].get('scene_count_est')) for c in v))
print()
for k in ('other',):
    for h,n in C(c['timing'].get('how_estimated') for c in bym[k]).most_common(40):
        print(n, '|', (h or '')[:230])
