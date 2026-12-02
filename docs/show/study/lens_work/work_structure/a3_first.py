import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter
timed=[c for c in cards if num((c.get('timing') or {}).get('n_lines'))]
for ep in (1,2,3):
    cs=[c for c in timed if c['ep']==ep]
    print(f"\nep{ep} first line, all timed:", q(num(c['timing'].get('first_dialogue_s')) for c in cs))
    for opv in ('after_avant','at_start','none','at_end','unknown'):
        sub=[c for c in cs if c['op']==opv]
        print(f"   op={opv}: ", q(num(c['timing'].get('first_dialogue_s')) for c in sub))
    av=[c for c in cs if c['avant'].get('present') is True]
    print("   avant present:", q(num(c['timing'].get('first_dialogue_s')) for c in av))
    fd=[num(c['timing'].get('first_dialogue_s')) for c in av]
    fd=[x for x in fd if x is not None]
    print("   avant present: first line within 5s: %d, 10s: %d, 20s: %d, 30s: %d, 60s: %d of %d" % (sum(x<=5 for x in fd), sum(x<=10 for x in fd), sum(x<=20 for x in fd), sum(x<=30 for x in fd), sum(x<=60 for x in fd), len(fd)))
# ep1 at_start: show gaps
print()
for c in timed:
    if c['ep']==1 and c['op']=='at_start':
        print(c['series'][:40], '| first', c['timing'].get('first_dialogue_s'), '| gaps', [(g.get('start_s'), g.get('length_s')) for g in c['timing'].get('song_gaps') or []])
