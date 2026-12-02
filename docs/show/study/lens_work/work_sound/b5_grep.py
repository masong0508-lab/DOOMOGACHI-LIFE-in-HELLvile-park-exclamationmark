import json,glob,re,sys
from collections import Counter
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
cards={}
for f in glob.glob(B+'shards/shard_*.json'):
    for c in json.load(open(f)): cards[c['id']]=c
RX=re.compile(sys.argv[1],re.I); mx=int(sys.argv[2]); w=int(sys.argv[3]) if len(sys.argv)>3 else 230
hits=[]
def walk(cid,k,v):
    if isinstance(v,str):
        for s in re.split(r'(?<=[.;])\s+',v):
            if RX.search(s): hits.append((cid,k,s))
    elif isinstance(v,dict):
        for kk,vv in v.items(): walk(cid,k+'.'+kk,vv)
    elif isinstance(v,list):
        for vv in v: walk(cid,k,vv)
for cid in sorted(cards):
    c=cards[cid]
    for k in ('sound_and_music_notes','structure','tone','setups_payoffs','borrowable'): walk(cid,k,c.get(k))
ids=sorted({h[0] for h in hits})
print('HITS',len(hits),'in',len(ids),'cards | ep1',sum(1 for i in ids if cards[i]['episode']==1),'| fields',Counter(h[1].split('.')[-1][:12] for h in hits).most_common(5))
seen=set()
for cid,k,s in hits:
    if cid in seen: continue
    seen.add(cid)
    if len(seen)>mx: break
    c=cards[cid]; print('[%s] %s %d %s: %s'%(cid,c['series'].split(' (')[0][:20],c['episode'],k.split('.')[-1][:8],s[:w]))
