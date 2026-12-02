import json,csv,glob,re,sys
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
codes={r['id']:r for r in csv.DictReader(open(B+'digest/codes.csv'))}
cards={}
for f in glob.glob(B+'shards/shard_*.json'):
    for c in json.load(open(f)): cards[c['id']]=c
RX=re.compile(sys.argv[2] if len(sys.argv)>2 else r'\bhum|sings?\b|sang|song|tune|lullaby|melod|music|chant|\bband\b|karaoke|whistl|silen|quiet|score|sting|eye-?catch',re.I)
def sents(c):
    out=[]
    def walk(k,v):
        if isinstance(v,str):
            for s in re.split(r'(?<=[.;])\s+',v):
                if RX.search(s): out.append((k,s))
        elif isinstance(v,dict):
            for kk,vv in v.items(): walk(k+'.'+kk,vv)
        elif isinstance(v,list):
            for vv in v: walk(k,vv)
    for k in ('structure','tone','setups_payoffs','borrowable','world_rule_exposition','protagonist'):
        walk(k,c.get(k))
    return out
for i in sys.argv[1].split(','):
    c=cards[i]; r=codes[i]
    print('\n[%s] %s %s (%s,%s) music=%s shift=%s'%(i,c['series'].split(' (')[0][:28],c['episode'],c['year'],r['confidence'][0],r['music_story_use'],r['shift']))
    print('  SOUND:',(c.get('sound_and_music_notes') or '')[:420])
    for k,s in sents(c)[:3]: print('  >%s: %s'%(k.split('.')[-1][:10],s[:260]))
