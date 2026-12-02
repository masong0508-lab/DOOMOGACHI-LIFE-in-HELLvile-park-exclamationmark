import sys,re,json
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
from collections import Counter, defaultdict
codes=load_codes(); cards=load_cards()
def num(x): return x if isinstance(x,(int,float)) and not isinstance(x,bool) else None
def songs(c):
    T=c.get('timing') or {}
    gaps=[g for g in (T.get('song_gaps') or []) if num(g.get('start_s')) is not None and num(g.get('length_s'))]
    last=num(T.get('last_dialogue_s')) or 1440
    op=next((g for g in gaps if g['start_s']<420 and 55<=g['length_s']<=150),None)
    ed=next((g for g in reversed(gaps) if g['start_s']>last*0.75 and 55<=g['length_s']<=200 and g is not op),None)
    return op,ed
ep1=[r for r in codes if r['episode']==1]
rows=[]
for r in ep1:
    c=cards[r['id']]; T=c.get('timing') or {}; S=c.get('structure') or {}
    f=num(T.get('first_dialogue_s'))
    op,ed=songs(c)
    av=S.get('avant') or {}
    rows.append(dict(r=r,c=c,f=f,op=op,ed=ed,oppos=S.get('op_position'),avp=av.get('present'),avl=num(av.get('length_s')),T=T))
have=[x for x in rows if x['f'] is not None]
print('ep1 cards',len(rows),'with first line time',len(have))
print('first line:',fmt(q([x['f'] for x in have])))
b=Counter()
def bucket(f):
    return '0-2 s' if f<=2 else '2-5 s' if f<=5 else '5-10 s' if f<=10 else '10-20 s' if f<=20 else '20-30 s' if f<=30 else '30-60 s' if f<=60 else '60-90 s' if f<=90 else '90-120 s' if f<=120 else '120+ s'
order=['0-2 s','2-5 s','5-10 s','10-20 s','20-30 s','30-60 s','60-90 s','90-120 s','120+ s']
for x in have: b[bucket(x['f'])]+=1
for k in order: print('  %-9s %d'%(k,b[k]))
print('cum: <=5 s',sum(1 for x in have if x['f']<=5),'| <=10',sum(1 for x in have if x['f']<=10),'| <=20',sum(1 for x in have if x['f']<=20),'| <=30',sum(1 for x in have if x['f']<=30),'| >30',sum(1 for x in have if x['f']>30),'| >60',sum(1 for x in have if x['f']>60))
# what fills the time before the first line, when first > 30 s
late=[x for x in have if x['f']>30]
print('\nfirst line later than 30 s: n=',len(late))
cl=Counter()
for x in late:
    op=x['op']; f=x['f']
    if x['oppos']=='at_start' or (op and op['start_s']<=10 and f>=op['start_s']+op['length_s']-15):
        k='opening song first'
    elif op and op['start_s']<f:  # song begins before the first line but after some wordless picture
        k='wordless picture, then song, then first line'
    else:
        k='wordless (or unsubtitled) cold open; first line before any song'
    x['k']=k; cl[k]+=1
for k,v in cl.most_common(): print('  ',k,v)
for k in cl:
    print('\n --',k)
    for x in sorted([y for y in late if y['k']==k],key=lambda y:-y['f']):
        print('   %-46s first=%6.1f oppos=%-11s op=%s avant=%s/%s job=%s comp=%d'%(x['r']['series'][:46],x['f'],x['oppos'],(x['op'] or {}).get('start_s'),x['avp'],x['avl'],x['r']['avant_job'],x['r']['comp']))
# first line by avant_job
print('\nfirst line by avant_job (ep1, subtitle-timed):')
g=defaultdict(list)
for x in have: g[x['r']['avant_job']].append(x['f'])
for k,v in sorted(g.items(),key=lambda kv:-len(kv[1])): print('  %-20s %s'%(k,fmt(q(v))))
print('\nfirst line by op_position (ep1):')
g=defaultdict(list)
for x in have: g[x['oppos']].append(x['f'])
for k,v in sorted(g.items(),key=lambda kv:-len(kv[1])): print('  %-20s %s'%(k,fmt(q(v))))
# ep1 cards with a cold open (OP not at start): first line
co=[x for x in have if x['oppos']!='at_start' and not (x['op'] and x['op']['start_s']<=10)]
print('\nep1, no song-first: n=%d first line %s'%(len(co),fmt(q([x['f'] for x in co]))))
print('  <=5 s:',sum(1 for x in co if x['f']<=5),' <=10:',sum(1 for x in co if x['f']<=10),' <=20:',sum(1 for x in co if x['f']<=20),' <=30:',sum(1 for x in co if x['f']<=30),' >30:',sum(1 for x in co if x['f']>30),' >60:',sum(1 for x in co if x['f']>60))
cc=[x for x in co if x['r']['comp']]
print('  comps: n=%d first line %s'%(len(cc),fmt(q([x['f'] for x in cc]))), ' <=10:',sum(1 for x in cc if x['f']<=10),' >30:',sum(1 for x in cc if x['f']>30))
# ep 2,3 for comparison
for ep in (2,3):
    v=[]
    for r in codes:
        if r['episode']!=ep: continue
        c=cards[r['id']]; f=num((c.get('timing') or {}).get('first_dialogue_s'))
        if f is not None: v.append(f)
    print('ep',ep,'first line',fmt(q(v)),'<=10 s:',sum(1 for f in v if f<=10),'>30:',sum(1 for f in v if f>30))
