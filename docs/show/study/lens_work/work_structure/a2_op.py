import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter
timed=[c for c in cards if num((c.get('timing') or {}).get('n_lines'))]
print("timed cards", len(timed), C(c['ep'] for c in timed))
for ep in (1,2,3):
    cs=[c for c in timed if c['ep']==ep]
    ops=[]; eds=[]; noop=0
    for c in cs:
        op,ed=songs(c)
        if op: ops.append(op)
        else: noop+=1
        if ed: eds.append(ed)
    print(f"\nep{ep}: timed {len(cs)}; OP gap found {len(ops)}, not found {noop}; ED gap found {len(eds)}")
    print("  op start:", q(o['start_s'] for o in ops))
    print("  op length:", q(o['length_s'] for o in ops))
    print("  ed start:", q(e['start_s'] for e in eds))
    print("  ed length:", q(e['length_s'] for e in eds))
    # op start buckets
    b=C()
    for o in ops:
        s=o['start_s']
        b['0-10s' if s<10 else '10-60s' if s<60 else '60-120s' if s<120 else '120-180s' if s<180 else '180-300s' if s<300 else '300s+']+=1
    print("  op start buckets:", [(k,b[k]) for k in ('0-10s','10-60s','60-120s','120-180s','180-300s','300s+')])
    # op found vs op position field
    x=C()
    for c in cs:
        op,ed=songs(c)
        x[(c['op'], bool(op))]+=1
    print("  op field vs gap found:", sorted(x.items()))
    # op_withheld_or_moved
    w=[c for c in cards if c['ep']==ep and 'op_withheld_or_moved' in c['code']['music_story_use']]
    print("  op_withheld_or_moved (all cards this ep):", len(w), "of", sum(1 for c in cards if c['ep']==ep))
# closer: for ep1 with op after avant: the avant length vs op start
print()
cs=[c for c in timed if c['ep']==1]
for c in cs:
    op,ed=songs(c)
