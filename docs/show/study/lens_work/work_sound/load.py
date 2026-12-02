# Shared loader for the sound lens. Read-only on the study data.
import csv, json, glob, os, statistics
BASE = '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study'
DIG = BASE + '/digest'

def load_codes():
    rows = list(csv.DictReader(open(DIG + '/codes.csv', encoding='utf-8')))
    for r in rows:
        r['episode'] = int(r['episode'])
        r['comp'] = int(r['comp'])
    return rows

def load_cards():
    cards = {}
    for f in sorted(glob.glob(BASE + '/shards/shard_*.json')):
        for c in json.load(open(f, encoding='utf-8')):
            cards[c['id']] = c
    return cards

def load_extract():
    return [json.loads(l) for l in open(DIG + '/lens_sound.jsonl', encoding='utf-8')]

def q(vals):
    vals = sorted(v for v in vals if v is not None)
    n = len(vals)
    if n == 0:
        return dict(n=0)
    if n == 1:
        return dict(n=1, min=vals[0], q1=vals[0], med=vals[0], q3=vals[0], max=vals[0])
    qs = statistics.quantiles(vals, n=4, method='inclusive')
    return dict(n=n, min=vals[0], q1=round(qs[0], 1), med=round(qs[1], 1), q3=round(qs[2], 1), max=vals[-1])

def fmt(d):
    if d['n'] == 0:
        return 'n=0'
    return 'n=%d min %s q1 %s med %s q3 %s max %s' % (d['n'], d['min'], d['q1'], d['med'], d['q3'], d['max'])
