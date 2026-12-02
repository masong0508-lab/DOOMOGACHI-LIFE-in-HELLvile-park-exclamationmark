import json, glob, os
S='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/shards'
def load_full():
    out={}
    for f in sorted(glob.glob(os.path.join(S,'shard_*.json'))):
        for c in json.load(open(f,encoding='utf-8')):
            if isinstance(c,dict) and c.get('series'):
                out[(c['series'], c.get('episode'))]=c
    return out
