import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C=collections.Counter
by={}
for c in cards: by[(c['series'],c['ep'])]=c
e1=[c for c in cards if c['ep']==1]
print("== avant length by avant_job, ep1 (cards with a length)")
for job,_ in C(c['code']['avant_job'] for c in e1).most_common():
    v=[num(c['avant'].get('length_s')) for c in e1 if c['code']['avant_job']==job and c['avant'].get('present') is True]
    print(f"  {job:20s}", q(v))
print("== avant length by avant_job, ep2-3")
e23=[c for c in cards if c['ep']>1]
for job,_ in C(c['code']['avant_job'] for c in e23).most_common():
    v=[num(c['avant'].get('length_s')) for c in e23 if c['code']['avant_job']==job and c['avant'].get('present') is True]
    print(f"  {job:20s}", q(v))
# ep1 length buckets
v=[num(c['avant'].get('length_s')) for c in e1 if c['avant'].get('present') is True]
v=[x for x in v if x is not None]
b=C('<30' if x<30 else '30-59' if x<60 else '60-89' if x<90 else '90-119' if x<120 else '120-179' if x<180 else '180-299' if x<300 else '300+' for x in v)
print("ep1 avant length buckets (n=%d):"%len(v), [(k,b[k]) for k in ('<30','30-59','60-89','90-119','120-179','180-299','300+')])
print("  <=100 s:", sum(x<=100 for x in v), " <=120:", sum(x<=120 for x in v), " >=180:", sum(x>=180 for x in v), " 80..120:", sum(80<=x<=120 for x in v))
for ep in (2,3):
    v2=[num(c['avant'].get('length_s')) for c in cards if c['ep']==ep and c['avant'].get('present') is True]
    v2=[x for x in v2 if x is not None]
    b=C('<30' if x<30 else '30-59' if x<60 else '60-89' if x<90 else '90-119' if x<120 else '120-179' if x<180 else '180-299' if x<300 else '300+' for x in v2)
    print(f"ep{ep} avant length buckets (n={len(v2)}):", [(k,b[k]) for k in ('<30','30-59','60-89','90-119','120-179','180-299','300+')])
# paired: avant length ep1 vs ep2 same series
pairs=[]
for c in e1:
    c2=by.get((c['series'],2))
    if not c2: continue
    a=num(c['avant'].get('length_s')) if c['avant'].get('present') is True else None
    b2=num(c2['avant'].get('length_s')) if c2['avant'].get('present') is True else None
    if a is not None and b2 is not None: pairs.append((a,b2,c['series']))
print("\npaired series with avant length in ep1 and ep2:", len(pairs), " ep1 longer:", sum(a>b for a,b,_ in pairs), " shorter:", sum(a<b for a,b,_ in pairs), " equal:", sum(a==b for a,b,_ in pairs))
print("  median diff:", q([a-b for a,b,_ in pairs]))
# avant presence pattern across eps
pat=C()
for s in sorted(set(c['series'] for c in cards)):
    p=[]
    for ep in (1,2,3):
        c=by.get((s,ep))
        p.append('?' if not c or not isinstance(c['avant'].get('present'),bool) else ('Y' if c['avant']['present'] else 'N'))
    pat[''.join(p)]+=1
print("\navant presence pattern ep1,ep2,ep3 by series:", pat.most_common())
# OP position pattern
pat=C()
for s in sorted(set(c['series'] for c in cards)):
    p=[]
    for ep in (1,2,3):
        c=by.get((s,ep))
        p.append('?' if not c else {'after_avant':'A','at_start':'S','none':'0','at_end':'E','unknown':'?'}[c['op']])
    pat[''.join(p)]+=1
print("OP position pattern (A after avant, S at start, 0 none, E at end):", pat.most_common())
# for ep1 none/at_end: what does ep2 do
print("\nep1 with OP none or at_end -> ep2 position:")
x=C()
for c in e1:
    if c['op'] in ('none','at_end'):
        c2=by.get((c['series'],2))
        x[(c['op'], c2['op'] if c2 else 'missing')]+=1
print(sorted(x.items()))
# op_withheld list
print("\nop_withheld_or_moved ep1 list:")
for c in e1:
    if 'op_withheld_or_moved' in c['code']['music_story_use']:
        print(f"   {c['series'][:36]:36s} comp{c['code']['comp']} op={c['op']:11s} avant={c['avant'].get('present')}/{c['avant'].get('length_s')} dark={c['code']['dark_level']} end={c['code']['ending_kind']}")
print("comps ep1 withheld:", sum(1 for c in e1 if c['code']['comp']==1 and 'op_withheld_or_moved' in c['code']['music_story_use']), "of", sum(1 for c in e1 if c['code']['comp']==1))
# withheld by dark level ep1
x=C((c['code']['dark_level'], 'op_withheld_or_moved' in c['code']['music_story_use']) for c in e1)
print("withheld by dark level (ep1):", sorted(x.items()))
x=C((c['code']['ending_kind'], 'op_withheld_or_moved' in c['code']['music_story_use']) for c in e1)
print("withheld by ending kind (ep1):", sorted(x.items()))
