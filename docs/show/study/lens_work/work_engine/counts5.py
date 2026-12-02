from load import *
import statistics as st
def num(x): return x if isinstance(x,(int,float)) and not isinstance(x,bool) else None
for e in (1,2,3):
    rt=C(num(cards[r['id']].get('runtime_min')) for r in rows if r['episode']==e)
    print('runtime ep',e,sorted(rt.items(),key=lambda x:(x[0] is None,x[0])))
# last dialogue as a proxy for length
for e in (1,2,3):
    ld=[num((cards[r['id']].get('timing') or {}).get('last_dialogue_s')) for r in rows if r['episode']==e]
    ld=[x for x in ld if x]
    print('last dialogue s ep',e,'n',len(ld),'median',st.median(ld),'max',max(ld),'>1500:',sum(1 for x in ld if x>1500))
# pairwise ep1 longer than ep2 by 120s+
n=0;names=[]
for s,v in ser.items():
    if 2 in v:
        a=num((cards[v[1]['id']].get('timing') or {}).get('last_dialogue_s')); b=num((cards[v[2]['id']].get('timing') or {}).get('last_dialogue_s'))
        if a and b and a-b>=120: n+=1; names.append((s[:30],a,b))
print('ep1 last line at least 2 min later than ep2:',n,names)
# first dialogue, lines per minute, longest silence, scenes by episode
for key in ('first_dialogue_s','lines_per_min','longest_silence_s','scene_count_est'):
    for e in (1,2,3):
        xs=[num((cards[r['id']].get('timing') or {}).get(key)) for r in rows if r['episode']==e]
        xs=[x for x in xs if x is not None]
        qs=st.quantiles(xs,n=4)
        print(f'{key} ep{e}: n={len(xs)} median={st.median(xs):.1f} q1={qs[0]:.1f} q3={qs[2]:.1f}')
# paired lines per minute ep1 vs ep2
d=[]
for s,v in ser.items():
    if 2 in v and 3 in v:
        a=[num((cards[v[e]['id']].get('timing') or {}).get('lines_per_min')) for e in (1,2,3)]
        if all(x is not None for x in a): d.append(a)
print('paired lpm n',len(d),'ep1<ep2:',sum(1 for a in d if a[0]<a[1]),'ep1<ep3:',sum(1 for a in d if a[0]<a[2]),'ep1 lowest of three:',sum(1 for a in d if a[0]<a[1] and a[0]<a[2]),'median diff ep2-ep1',st.median([a[1]-a[0] for a in d]))
# stats.json keys
import json
sj=json.load(open(BASE+'digest/stats.json'))
print(list(sj.keys()))
