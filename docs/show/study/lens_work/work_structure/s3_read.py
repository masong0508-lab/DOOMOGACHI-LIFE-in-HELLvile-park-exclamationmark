"""Print card slices for close reading. usage: s3_read.py comps|spread START END"""
import sys, json, glob, collections
sys.path.insert(0, '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_structure')
from load import load, num, songs
cards, codes = load()
full = {}
for f in glob.glob('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/shards/shard_*.json'):
    for c in json.load(open(f)):
        full[c['id']] = c
e1 = [c for c in cards if c['ep'] == 1]

def fam(c):
    t = ' '.join(c['tags']).lower()
    if any(w in t for w in ('horror', 'dark', 'thriller', 'psycholog', 'tragedy')): return 'dark'
    if any(w in t for w in ('action', 'shonen', 'adventure', 'mecha', 'battle')): return 'action'
    return 'comedy_sol'

def spread():
    pool = [c for c in e1 if c['code']['comp'] == 0 and c['conf'] == 'S']
    cells = collections.defaultdict(list)
    for c in sorted(pool, key=lambda c: c['code']['id']):
        dec = min(c['year'] // 10 * 10, 2020)
        dec = 1990 if dec < 2000 else dec
        cells[(dec, fam(c))].append(c)
    pick = []
    for k in sorted(cells):
        pick += cells[k][:2]
    return pick

mode, a, b = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
sel = [c for c in e1 if c['code']['comp'] == 1] if mode == 'comps' else spread()
if mode == 'spread_list':
    pass
for c in sel[a:b]:
    k = c['code']; fc = full.get(k['id'], {}); s = fc.get('structure', {})
    av = c.get('avant') or {}
    T = c.get('timing') or {}
    op, ed = songs(c) if num(T.get('n_lines')) is not None else (None, None)
    ap = s.get('a_part') or []
    print(f"== {k['id']} {c['series'][:40]} ({c['year']},{c['conf']},{fam(c)}) av={av.get('length_s') if av.get('present') else '-'} [{k['avant_job']}] op={c.get('op')}"
          f" opgap={(round(op['start_s']), round(op['length_s'])) if op else '-'} line1={T.get('first_dialogue_s')} scenes={T.get('scene_count_est')}"
          f" | mid={k['midpoint_kind']} cl={k['climax_kind']}/{k['lead_agency']} end={k['ending_kind']} cp={k['c_part_job']} dark={k['dark_level']} lead={k['lead_type']}")
    print('AV:', (av.get('what_it_does') or '')[:420])
    print('A1:', (ap[0] if ap else '')[:200])
    print('MID:', (c.get('midpoint') or '')[:220])
    print('CL:', (c.get('climax') or '')[:200])
    print('END:', (c.get('ending') or '')[:260])
    print('CP:', (c.get('c_part') or '')[:180], '|| HOOK:', (c.get('next_hook') or '')[:110])
