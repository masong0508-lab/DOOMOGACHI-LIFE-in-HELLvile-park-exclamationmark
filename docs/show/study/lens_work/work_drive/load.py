import csv, json, glob, os
BASE='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study'
def codes():
    rows=list(csv.DictReader(open(BASE+'/digest/codes.csv', encoding='utf-8')))
    return rows
def ep1():
    return [r for r in codes() if r['episode']=='1']
def extract():
    return [json.loads(l) for l in open(BASE+'/digest/lens_drive.jsonl', encoding='utf-8')]
def cards():
    out={}
    for f in sorted(glob.glob(BASE+'/shards/shard_*.json')):
        for c in json.load(open(f, encoding='utf-8')):
            out[c['id']]=c
    return out
def multi(r,k):
    return [x for x in r[k].split('|') if x]
