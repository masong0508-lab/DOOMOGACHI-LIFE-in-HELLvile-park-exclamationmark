"""Loader for the structure lens: joins the extract with codes.csv on (series, episode)."""
import csv, json, os, statistics as st
D = '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/digest'
MULTI = ('exposition', 'comedy_engine', 'shift', 'payoff_style', 'music_story_use')

def load():
    codes = {}
    with open(os.path.join(D, 'codes.csv'), encoding='utf-8') as f:
        for r in csv.DictReader(f):
            r['episode'] = int(r['episode'])
            r['comp'] = int(r['comp'])
            for m in MULTI:
                r[m] = [x for x in r[m].split('|') if x]
            codes[(r['series'], r['episode'])] = r
    cards = []
    with open(os.path.join(D, 'lens_structure.jsonl'), encoding='utf-8') as f:
        for line in f:
            c = json.loads(line)
            k = (c['series'], c['ep'])
            c['code'] = codes.get(k)
            cards.append(c)
    return cards, codes

def q(vals):
    v = sorted(x for x in vals if x is not None)
    if not v:
        return None
    if len(v) == 1:
        return dict(n=1, min=v[0], q1=v[0], median=v[0], q3=v[0], max=v[0])
    qs = st.quantiles(v, n=4, method='inclusive')
    return dict(n=len(v), min=round(v[0], 1), q1=round(qs[0], 1), median=round(qs[1], 1), q3=round(qs[2], 1), max=round(v[-1], 1))

def num(x):
    return x if isinstance(x, (int, float)) and not isinstance(x, bool) else None

def songs(c):
    T = c.get('timing') or {}
    gaps = [g for g in (T.get('song_gaps') or []) if num(g.get('start_s')) is not None and num(g.get('length_s'))]
    last = num(T.get('last_dialogue_s')) or 1440
    op = next((g for g in gaps if g['start_s'] < 420 and 55 <= g['length_s'] <= 150), None)
    ed = next((g for g in reversed(gaps) if g['start_s'] > last * 0.75 and 55 <= g['length_s'] <= 200 and g is not op), None)
    return op, ed
