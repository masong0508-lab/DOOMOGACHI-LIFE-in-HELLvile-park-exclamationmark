"""Counts over my own reading notes (engine_notes.tsv, hook1.tsv)."""
import csv
from load import *
names = list(ser.keys())
FMAP = {'COMMUNITY': 'PLACE', 'EVENT': 'PLACE', 'NEWCOMER': 'PLACE', 'ANTHOLOGY': 'CASE'}
R = list(csv.DictReader(open('engine_notes.tsv'), delimiter='\t'))
H = dict(l.split() for l in open('hook1.tsv') if l.strip())
for n in R:
    n['i'] = int(n['idx']); s = names[n['i']]; n['s'] = s
    n['fam'] = FMAP.get(n['family'], n['family'])
    n['comp'] = ser[s][1]['comp']; n['conf'] = ser[s][1]['conf']
    t = n['thread']
    n['tk'] = ('none' if t.startswith('none') else 'piece' if t.startswith('piece') else 'big' if t.startswith('big') else
               'open' if t.startswith('open') else 'goal_or_meter' if t.startswith(('goal', 'meter')) else '?')
    n['hook'] = H.get(n['idx'], '?')
    n['rel23'] = [ser[s][e]['relation_to_ep1'] for e in (2, 3) if e in ser[s]]
print('read', len(R), 'series; comps', sum(n['comp'] for n in R), '; ep1 synopsis-only', sum(1 for n in R if n['conf'] == 'Y'))
print('years:', min(ser[n['s']][1]['year'] for n in R), '-', max(ser[n['s']][1]['year'] for n in R), '; sfam:', C(ser[n['s']][1]['sfam'] for n in R).most_common())
FAMS = [f for f, _ in C(n['fam'] for n in R).most_common()]
print('\nfamily  N  comps | unit FULL/PART/NO | end1 | thread | eps2-3 same_format share (codes)')
for f in FAMS:
    g = [n for n in R if n['fam'] == f]
    rel = [x for n in g for x in n['rel23']]
    print(f"{f:10s} {len(g):3d} {sum(n['comp'] for n in g):3d} | {dict(C(n['unit_in_ep1'] for n in g))} | {dict(C(n['end1'] for n in g))} | {dict(C(n['tk'] for n in g))} | same_format {sum(1 for x in rel if x=='same_format_new_case')} of {len(rel)}, serial {sum(1 for x in rel if x=='continues_serial')}")
for lab, g in (('ALL read', R), ('comps read', [n for n in R if n['comp']])):
    print(f"\n{lab} N={len(g)}: unit {dict(C(n['unit_in_ep1'] for n in g))}; end1 {dict(C(n['end1'] for n in g))}; thread {dict(C(n['tk'] for n in g))}; hook {dict(C(n['hook'] for n in g))}")
print('\nepisodic families (CASE, MONSTER, HOUSEGUEST, PLACE, SKETCH) vs SERIAL: end1 and hook')
EP = ('CASE', 'MONSTER', 'HOUSEGUEST', 'PLACE', 'SKETCH')
for lab, g in (('episodic', [n for n in R if n['fam'] in EP]), ('serial', [n for n in R if n['fam'] == 'SERIAL']), ('journey+goal', [n for n in R if n['fam'] in ('JOURNEY', 'GOAL')])):
    print(f"  {lab:12s} N={len(g)} end1 {dict(C(n['end1'] for n in g))} hook {dict(C(n['hook'] for n in g))} thread {dict(C(n['tk'] for n in g))}")
print('\nthread kind x family')
for f in FAMS:
    g = [n for n in R if n['fam'] == f]
    print(f"  {f:10s} " + ', '.join(f"{k}:{sum(1 for n in g if n['tk']==k)}" for k in ('none', 'piece', 'big', 'open', 'goal_or_meter')))
print('\nep1-only notes mentioning: origin/arrival', sum(1 for n in R if any(w in n['ep1_only'].lower() for w in ('arriv', 'origin', 'built', 'born', 'birth', 'death', 'killed', 'sold', 'wak', 'debt', 'find', 'find', 'the find', 'opens', 'capture', 'join'))),
      '; narration', sum(1 for n in R if 'narrat' in n['ep1_only'].lower()), '; nothing special', sum(1 for n in R if n['ep1_only'].lower().startswith('nothing')))
# compare with earlier attempt's notes
try:
    import notes as old
    pairs = [(old.N[n['i']]['family'], n['fam']) for n in R if n['i'] in old.N]
    print('\nearlier notes overlap', len(pairs), '; their labels x mine:')
    for k, v in C(pairs).most_common(40): print('  ', k, v)
except Exception as ex:
    print('old notes not loaded:', ex)
