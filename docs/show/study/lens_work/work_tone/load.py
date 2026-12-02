"""Loader for the tone lens. Read-only on the study data."""
import csv, json, glob, os
ROOT = '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study'
MULTI = ['exposition', 'comedy_engine', 'shift', 'payoff_style', 'music_story_use']

def codes():
    rows = []
    with open(os.path.join(ROOT, 'digest', 'codes.csv'), newline='') as f:
        for r in csv.DictReader(f):
            for m in MULTI:
                r[m] = [x for x in r[m].split('|') if x]
            r['episode'] = int(r['episode'])
            r['comp'] = int(r['comp'])
            rows.append(r)
    return rows

def cards():
    out = {}
    for fn in sorted(glob.glob(os.path.join(ROOT, 'shards', 'shard_*.json'))):
        for c in json.load(open(fn)):
            out[c['id']] = c
    return out

def tone_extract():
    rows = []
    with open(os.path.join(ROOT, 'digest', 'lens_tone.jsonl')) as f:
        for line in f:
            line = line.strip()
            if line:
                rows.append(json.loads(line))
    return rows
