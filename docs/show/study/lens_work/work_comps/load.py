import json, glob, csv, collections
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
def cards():
    out={}
    for f in sorted(glob.glob(B+'shards/shard_*.json')):
        for c in json.load(open(f)):
            out[c['id']]=c
    return out
def codes():
    return list(csv.DictReader(open(B+'digest/codes.csv')))
def extract():
    return [json.loads(l) for l in open(B+'digest/lens_comps.jsonl')]
INNER=set(r['series'] for r in extract())
