import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C=collections.Counter
e1=[c for c in cards if c['ep']==1 and c['conf'] in ('S','T')]
print("ep1 subtitle-grounded:", len(e1))
for job,_ in C(c['code']['avant_job'] for c in e1).most_common():
    cs=[c for c in e1 if c['code']['avant_job']==job and c['avant'].get('present') is True]
    v=[num(c['timing'].get('first_dialogue_s')) for c in cs]
    v=[x for x in v if x is not None]
    if not v: continue
    print(f"  {job:20s} n={len(v):2d} first line {q(v)}  within 10 s: {sum(x<=10 for x in v)}; after 30 s: {sum(x>30 for x in v)}; after 55 s: {sum(x>55 for x in v)}")
cs=[c for c in e1 if c['avant'].get('present') is True]
v=[num(c['timing'].get('first_dialogue_s')) for c in cs]; v=[x for x in v if x is not None]
print("all ep1 cold opens n=%d: within 5 s %d; within 10 s %d; within 30 s %d; after 30 s %d; after 55 s %d; after 60 s %d"%(len(v), sum(x<=5 for x in v), sum(x<=10 for x in v), sum(x<=30 for x in v), sum(x>30 for x in v), sum(x>55 for x in v), sum(x>60 for x in v)))
print("late first lines (>45 s) with a cold open:")
for c in sorted(cs, key=lambda c: -(num(c['timing'].get('first_dialogue_s')) or 0)):
    f=num(c['timing'].get('first_dialogue_s'))
    if f and f>45: print(f"   {f:6.1f}  {c['series'][:36]:36s} avant {c['avant'].get('length_s')} job {c['code']['avant_job']} op {c['op']}")
# share of cold open that is wordless: first line / avant length
r=[]
for c in cs:
    f=num(c['timing'].get('first_dialogue_s')); L=num(c['avant'].get('length_s'))
    if f is not None and L: r.append(min(1,f/L))
print("share of the cold open that passes before the first line:", q(r), " n over half:", sum(x>0.5 for x in r), "of", len(r))
# comps
cs2=[c for c in cs if c['code']['comp']==1]
v=[num(c['timing'].get('first_dialogue_s')) for c in cs2]; v=[x for x in v if x is not None]
print("comps ep1 cold opens n=%d: first line %s; within 10 s %d; after 30 s %d"%(len(v), q(v), sum(x<=10 for x in v), sum(x>30 for x in v)))
# episode 2-3
for ep in (2,3):
    cs3=[c for c in cards if c['ep']==ep and c['conf'] in ('S','T') and c['avant'].get('present') is True]
    v=[num(c['timing'].get('first_dialogue_s')) for c in cs3]; v=[x for x in v if x is not None]
    print(f"ep{ep} cold opens n={len(v)}: first line {q(v)}; within 10 s {sum(x<=10 for x in v)}; after 30 s {sum(x>30 for x in v)}")
# longest silence ep1 vs others
tm=[c for c in cards if num((c.get('timing') or {}).get('n_lines')) and (c.get('runtime_min') or 0)>=21]
for ep in (1,2,3):
    v=[num(c['timing'].get('longest_silence_s')) for c in tm if c['ep']==ep]
    v=[x for x in v if x is not None]
    print(f"ep{ep}: longest silence {q(v)}; >=45 s: {sum(x>=45 for x in v)} of {len(v)}; lines/min {q([num(c['timing'].get('lines_per_min')) for c in tm if c['ep']==ep])}")
v=[num(c['timing'].get('lines_per_min')) for c in tm]; v=[x for x in v if x is not None]
print("full-length lines/min:", q(v), " below 10:", sum(x<10 for x in v), " below 12:", sum(x<12 for x in v), "of", len(v))
v=[num(c['timing'].get('n_lines')) for c in tm]; v=[x for x in v if x is not None]
print("full-length n_lines:", q(v))
