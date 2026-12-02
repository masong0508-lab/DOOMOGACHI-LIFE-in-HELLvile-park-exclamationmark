import json,csv,collections,os
BASE='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
rows=list(csv.DictReader(open(BASE+'digest/codes.csv')))
for r in rows:
    r['episode']=int(r['episode']); r['year']=int(r['year']); r['comp']=int(r['comp'])
    r['conf']={'subtitles':'S','synopsis':'Y','transcript':'T'}[r['confidence']]
ser=collections.OrderedDict()
for r in rows: ser.setdefault(r['series'],{})[r['episode']]=r
ext=[json.loads(l) for l in open(BASE+'digest/lens_engine.jsonl')]
extby={e['series']:e for e in ext}
C=collections.Counter
def tab(counter, order=None, total=None):
    total=total or sum(counter.values())
    keys=order or [k for k,_ in counter.most_common()]
    return [(k,counter.get(k,0),total) for k in keys]
import glob,re
cards={}
for f in sorted(glob.glob(BASE+'shards/shard_*.json')):
    for c in json.load(open(f)):
        cards[c['id']]=c
for r in rows:
    c=cards.get(r['id'])
    r['tags']=[t.lower() for t in (c.get('genre_tags') or [])] if c else []
FAM=collections.OrderedDict([
    ("comedy / slice of life", r"slice|comedy|gag|school|daily|iyashikei|parody"),
    ("horror / dark / thriller", r"horror|dark|thriller|psycholog|mystery|gore|suspense"),
    ("action / adventure", r"action|adventure|shonen|battle|mecha|fantasy"),
])
def fams(r):
    t=" ".join(r['tags'])
    return [n for n,rx in FAM.items() if re.search(rx,t)]
# series-level tags = union over the series' cards; exclusive family for this lens
stags={}
for s,v in ser.items():
    t=set()
    for r in v.values(): t|=set(r['tags'])
    stags[s]=" ".join(sorted(t))
def sfam(s):
    t=stags[s]
    d=bool(re.search(FAM["horror / dark / thriller"],t))
    c=bool(re.search(FAM["comedy / slice of life"],t))
    a=bool(re.search(FAM["action / adventure"],t))
    if d and c: return 'dark+comedy'
    if d: return 'dark, no comedy tag'
    if c and a: return 'comedy+action, no dark tag'
    if c: return 'comedy / everyday only'
    if a: return 'action only'
    return 'other'
SF=['comedy / everyday only','comedy+action, no dark tag','dark+comedy','dark, no comedy tag','action only','other']
for r in rows: r['sfam']=sfam(r['series'])
DL=['none','hint','threat','death_or_gore']
def smaxdark(s):
    return max((DL.index(r['dark_level']) for r in ser[s].values()))
def sfunny(s):
    v=list(ser[s].values())
    return sum(1 for r in v if r['comedy_engine']!='none')>=len(v)/2.0
def tone(s):
    d=smaxdark(s); f=sfunny(s)
    if d>=2 and f: return 'dark and funny'
    if d>=2: return 'dark, not funny'
    if f: return 'light and funny'
    return 'light, not funny'
TONE=['light and funny','dark and funny','dark, not funny','light, not funny']
for r in rows: r['tone']=tone(r['series'])
