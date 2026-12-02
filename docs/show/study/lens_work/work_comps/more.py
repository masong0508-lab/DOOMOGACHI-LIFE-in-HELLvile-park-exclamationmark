import csv, collections, json, glob, statistics
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
K=list(csv.DictReader(open(B+'digest/codes.csv')))
INNER=set(json.loads(l)['series'] for l in open(B+'digest/lens_comps.jsonl'))
C={}
for f in sorted(glob.glob(B+'shards/shard_*.json')):
    for c in json.load(open(f)): C[c['id']]=c
def g(comp,ep=None):
    return [r for r in K if r['comp']==comp and (ep is None or r['episode']==ep)]
def short(s): return s.split(' (')[0]
# compact one-dim counts
for dim in ['avant_job','want_kind','c_part_job','comedy_engine','ep_shape','midpoint_kind']:
    for lab,rows in [('comps ep1',g('1','1')),('rest ep1',g('0','1'))]:
        c=collections.Counter(v for r in rows for v in set(r[dim].split('|')))
        print(dim,lab,'N=%d'%len(rows),dict(c.most_common()))
print()
def xt(rows,a,b,lab):
    X=collections.Counter((r[a],r[b]) for r in rows)
    A=collections.Counter(r[a] for r in rows); Bc=collections.Counter(r[b] for r in rows)
    bs=[v for v,_ in Bc.most_common()]
    print('##',lab,a,'x',b,'N=%d'%len(rows)); print('   '+' | '.join(bs))
    for va,n in A.most_common(): print('  %-22s'%va+' | '.join(str(X[(va,vb)]) for vb in bs)+'  (%d)'%n)
xt(g('1','1'),'dark_level','ending_kind','comps ep1')
xt(g('0','1'),'dark_level','ending_kind','rest ep1')
xt(g('1','1'),'first_wrongness','dark_level','comps ep1')
xt(g('1'),'climax_kind','lead_agency','comps all')
print('\nritual_or_cure cards (all):')
for r in K:
    if r['climax_kind']=='ritual_or_cure': print('  ',r['id'],short(r['series']),'ep',r['episode'],'comp',r['comp'],'agency',r['lead_agency'],'end',r['ending_kind'],'dark',r['dark_level'])
print('\nwithheld exposition, comps ep1:', '; '.join(short(r['series']) for r in g('1','1') if 'withheld' in r['exposition']))
print('shown_by_breaking, comps ep1:', '; '.join(short(r['series']) for r in g('1','1') if 'shown_by_breaking' in r['exposition']))
# timing, subtitle-grounded
def med(xs):
    xs=[x for x in xs if isinstance(x,(int,float))]
    if not xs: return 'n=0'
    q=statistics.quantiles(xs,n=4) if len(xs)>1 else [xs[0]]*3
    return 'n=%d med %.1f (q1 %.1f, q3 %.1f)'%(len(xs),statistics.median(xs),q[0],q[2])
for lab,rows in [('comps ep1',g('1','1')),('rest ep1',g('0','1')),('comps all',g('1')),('rest all',g('0')),('deep23 ep1',[r for r in K if r['series'] in INNER and r['episode']=='1'])]:
    sub=[C[r['id']] for r in rows if r['confidence']=='subtitles' and r['id'] in C]
    T=[c.get('timing') or {} for c in sub]
    av=[(c['structure'].get('avant') or {}).get('length_s') for c in sub if (c['structure'].get('avant') or {}).get('present')]
    print('TIMING',lab,'| lpm',med([t.get('lines_per_min') for t in T]),'| silence',med([t.get('longest_silence_s') for t in T]),'| first line',med([t.get('first_dialogue_s') for t in T]),'| scenes',med([t.get('scene_count_est') for t in T]),'| avant len (present)',med(av))
