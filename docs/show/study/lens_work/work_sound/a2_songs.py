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
    other=[g for g in gaps if g is not op and g is not ed]
    return op,ed,other,gaps
ngaps=Counter(); keysC=Counter()
allrows=[]
for r in codes:
    c=cards[r['id']]; T=c.get('timing') or {}
    op,ed,other,gaps=songs(c)
    for g in (T.get('song_gaps') or []):
        for k in g: keysC[k]+=1
    ngaps[len(T.get('song_gaps') or [])]+=1
    allrows.append((r,c,T,op,ed,other,gaps))
print('n gaps per card',sorted(ngaps.items()))
print('gap keys',keysC)
# show unusual gap keys examples
for r,c,T,op,ed,other,gaps in allrows:
    for g in (T.get('song_gaps') or []):
        if set(g)-{'start_s','length_s'}:
            print(r['id'],r['series'],r['episode'],json.dumps(g,ensure_ascii=False)[:300]); break

print('\n=== OP / ED positions (subtitle-timed cards) ===')
timed=[x for x in allrows if num((x[2] or {}).get('n_lines'))]
print('timed cards',len(timed))
for ep in (1,2,3,'all'):
    sub=[x for x in timed if ep=='all' or x[0]['episode']==ep]
    ops=[x[3] for x in sub if x[3]]; eds=[x[4] for x in sub if x[4]]
    print('ep',ep,'n',len(sub),'| OP found',len(ops),'start',fmt(q([o['start_s'] for o in ops])),'| len',fmt(q([o['length_s'] for o in ops])))
    print('      ED found',len(eds),'start',fmt(q([e['start_s'] for e in eds])),'| len',fmt(q([e['length_s'] for e in eds])))
    # OP start buckets
    b=Counter()
    for o in ops:
        s=o['start_s']
        b['0-10 s (song first)' if s<=10 else '10-30' if s<=30 else '30-60' if s<=60 else '60-120' if s<=120 else '120-180' if s<=180 else '180-300' if s<=300 else '300+']+=1
    print('      OP start buckets',dict(b))
# OP start by episode as end of avant where avant exists (start>10)
for ep in (1,2,3):
    v=[x[3]['start_s'] for x in timed if x[0]['episode']==ep and x[3] and x[3]['start_s']>10]
    print('ep',ep,'OP start when after a cold open (start>10 s):',fmt(q(v)))
# comps ep1
v=[x[3]['start_s'] for x in timed if x[0]['episode']==1 and x[0]['comp'] and x[3] and x[3]['start_s']>10]
print('comps ep1 OP start when after a cold open:',fmt(q(v)))
v=[x[3]['length_s'] for x in timed if x[0]['episode']==1 and x[3]]
print('ep1 OP gap length:',fmt(q(v)))

print('\n=== after the ED: spoken material ===')
for ep in (1,2,3,'all'):
    sub=[x for x in timed if (ep=='all' or x[0]['episode']==ep) and x[4]]
    after=[x for x in sub if num(x[2].get('last_dialogue_s')) and x[2]['last_dialogue_s']>x[4]['start_s']+x[4]['length_s']-1]
    tail=[x[2]['last_dialogue_s']-(x[4]['start_s']+x[4]['length_s']) for x in after]
    print('ep',ep,'ED found',len(sub),'| a spoken line after the ED gap:',len(after),'| seconds from ED end to last line',fmt(q(tail)))

print('\n=== ED start relative to last line of the file ===')
# ED gap start = end of last story line before the song. story end = ED start.
v=[x[4]['start_s'] for x in timed if x[4]]
print('ED start (all)',fmt(q(v)))
# ED start in minutes buckets
b=Counter()
for s in v:
    m=s/60
    b['<19' if m<19 else '19-20' if m<20 else '20-21' if m<21 else '21-22' if m<22 else '22-23' if m<23 else '23+']+=1
print(sorted(b.items()))

print('\n=== other long gaps (>=55 s, not OP, not ED) ===')
oth=[(x[0],g,x[2]) for x in timed for g in x[5]]
print('cards with at least one extra gap:',sum(1 for x in timed if x[5]),'of',len(timed),'| gaps',len(oth))
for r,g,T in sorted(oth,key=lambda z:-z[1]['length_s']):
    last=num(T.get('last_dialogue_s')) or 1440
    print('  %-48s ep%d start %6.0f len %6.1f  (%.0f%% in) first=%s lpm=%s msu=%s'%(r['series'][:48],r['episode'],g['start_s'],g['length_s'],100*g['start_s']/last,T.get('first_dialogue_s'),T.get('lines_per_min'),r['music_story_use']))
