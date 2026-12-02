from load import *
import statistics as st
def num(x): return x if isinstance(x,(int,float)) and not isinstance(x,bool) else None
def av(c):
    a=(c.get('structure') or {}).get('avant') or {}
    return a.get('present'), num(a.get('length_s'))
# per-series avant length
pairs12=[];pairs13=[]
longer=shorter=same=0
detail=[]
for s,v in ser.items():
    c1=cards[v[1]['id']]
    p1,l1=av(c1)
    for e,pp in ((2,pairs12),(3,pairs13)):
        if e in v:
            p,l=av(cards[v[e]['id']])
            if l1 is not None and l is not None and p1 and p:
                pp.append((l1,l,s))
print('paired series with avant length in ep1 and ep2:',len(pairs12))
d=[a-b for a,b,_ in pairs12]
print('  ep1 longer:',sum(1 for x in d if x>0),' shorter:',sum(1 for x in d if x<0),' equal:',sum(1 for x in d if x==0),' median diff',st.median(d), 'median ep1',st.median([a for a,_,_ in pairs12]),'median ep2',st.median([b for _,b,_ in pairs12]))
print('paired series with avant length in ep1 and ep3:',len(pairs13))
d=[a-b for a,b,_ in pairs13]
print('  ep1 longer:',sum(1 for x in d if x>0),' shorter:',sum(1 for x in d if x<0),' equal:',sum(1 for x in d if x==0),' median diff',st.median(d), 'median ep1',st.median([a for a,_,_ in pairs13]),'median ep3',st.median([b for _,b,_ in pairs13]))
# ep1 longer by at least 30 s than both later
both=[(s) for s,v in ser.items() if 2 in v and 3 in v]
cnt=0;tot=0
for s in both:
    v=ser[s]
    ls=[av(cards[v[e]['id']]) for e in (1,2,3)]
    if all(p and l is not None for p,l in ls):
        tot+=1
        if ls[0][1]>=ls[1][1]+30 and ls[0][1]>=ls[2][1]+30: cnt+=1
print('series with all three avant lengths:',tot,' ep1 at least 30 s longer than both:',cnt)
# avant length distribution by episode: all / comps
for e in (1,2,3):
    for lab,flt in (('all',lambda r:True),('comps',lambda r:r['comp']==1),('S only',lambda r:r['conf']=='S')):
        ls=[av(cards[r['id']])[1] for r in rows if r['episode']==e and flt(r) and av(cards[r['id']])[0]]
        ls=[x for x in ls if x is not None]
        if ls:
            qs=st.quantiles(ls,n=4)
            print(f'avant length ep{e} {lab}: n={len(ls)} median={st.median(ls)} q1={qs[0]:.0f} q3={qs[2]:.0f}  >=180s: {sum(1 for x in ls if x>=180)}  >=300s: {sum(1 for x in ls if x>=300)}')
# avant present
for e in (1,2,3):
    pr=C(str(av(cards[r['id']])[0]) for r in rows if r['episode']==e)
    print('avant present ep',e,dict(pr))
# op position
print()
for e in (1,2,3):
    print('op_position ep',e,dict(C((cards[r['id']].get('structure') or {}).get('op_position') for r in rows if r['episode']==e)))
for e in (1,2,3):
    print('op_position comps ep',e,dict(C((cards[r['id']].get('structure') or {}).get('op_position') for r in rows if r['episode']==e and r['comp']==1)))
# runtime
print()
for e in (1,2,3):
    rt=[num(cards[r['id']].get('runtime_min')) for r in rows if r['episode']==e]
    rt=[x for x in rt if x]
    print('runtime ep',e,'n',len(rt),'median',st.median(rt),'>=30 min:',sum(1 for x in rt if x>=30),'>=40:',sum(1 for x in rt if x>=40), '<=15:',sum(1 for x in rt if x<=15))
print([ (r['series'][:30],cards[r['id']].get('runtime_min')) for r in rows if (num(cards[r['id']].get('runtime_min')) or 0)>=30])
# op withheld
print()
for e in (1,2,3):
    n=sum(1 for r in rows if r['episode']==e and 'op_withheld_or_moved' in r['music_story_use'].split('|'))
    print('op_withheld_or_moved ep',e,n,'of',sum(1 for r in rows if r['episode']==e))
# series whose ep1 has no OP/at end but ep2 has
x=0;y=0;names=[]
for s,v in ser.items():
    if 2 in v:
        o1=(cards[v[1]['id']].get('structure') or {}).get('op_position'); o2=(cards[v[2]['id']].get('structure') or {}).get('op_position')
        if o1 in ('none','at_end'):
            x+=1
            if o2 in ('after_avant','at_start'): y+=1; names.append(s[:25])
print('ep1 OP none/at_end:',x,'; of these ep2 has a normal OP:',y)
print(names)
