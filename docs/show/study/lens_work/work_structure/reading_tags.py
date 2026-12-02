"""My close-reading tags (second attempt), 88 episode 1 cards: all 68 comps + 20 spread cards.
Per card: (jobs in the cold open, hand-off, what follows the song, closing beats before the ED).
jobs: 1/2/3 distinct jobs (None = no cold open or its content not known).
hand: what the last beat before the song leaves the viewer: P premise/engine promised, Q open question
      or unexplained image, T tone/place promise with no plot question, X threat or shock, J a punchline.
after: C the first scene after the song continues the cold open's thread; K cut away to another
       time/place/person (often the lead's ordinary present); U cannot tell.
end: closing story beats after the climax, before the ending song, as the card describes them."""
import sys, json, glob, collections
sys.path.insert(0, '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_structure')
from load import load, q, num, songs
N = None
TAGS = {
 # comps, episode 1
 'g01-01': (1,'P','C',1), 'g08-04': (N,N,N,1), 'g08-07': (1,'P','K',1), 'g09-01': (1,'Q','K',1),
 'g09-04': (1,'T','C',1), 'g09-07': (1,'T','K',1), 'g09-10': (3,'Q','C',1), 'g10-01': (2,'X','C',1),
 'g10-04': (1,'Q','C',1), 'g10-10': (N,N,N,1), 'g11-01': (2,'P','C',2), 'g11-04': (1,'P','K',2),
 'g11-07': (1,'Q','C',2), 'g11-10': (N,N,N,1), 'g12-01': (N,N,N,1), 'g12-04': (N,N,N,1),
 'g12-07': (1,'T','U',1), 'g12-10': (N,N,N,1), 'g13-01': (N,N,N,1), 'g13-04': (1,'P','K',1),
 'g13-07': (1,'P','K',1), 'g13-10': (1,'T','C',1), 'g15-04': (N,N,N,1), 'g15-07': (N,N,N,1),
 'g17-01': (N,N,N,3), 'g18-04': (N,N,N,1), 'g20-07': (N,N,N,1), 'g20-10': (1,'Q','C',1),
 'g21-07': (N,N,N,1), 'g21-10': (2,'P','C',1), 'h01-01': (2,'J','K',1), 'h01-04': (2,'T','C',1),
 'h01-07': (1,'P','K',1), 'h01-10': (1,'P','C',1), 'h02-01': (1,'P','K',1), 'h02-04': (1,'Q','K',1),
 'h02-07': (1,'P','K',1), 'h03-01': (N,N,N,1), 'h03-04': (1,'Q','C',1), 'h03-07': (N,N,N,1),
 'h03-10': (1,'T','C',1), 'h04-01': (2,'P','C',1), 'h04-04': (1,'J','C',2), 'h04-07': (N,N,N,1),
 'h04-10': (1,'P','C',1), 'h05-01': (N,N,N,1), 'h05-04': (N,N,N,1), 'h05-07': (1,'X','C',1),
 'h05-10': (1,'X','U',1), 'h06-01': (1,'X','K',2), 'h06-04': (2,'Q','C',1), 'h06-07': (1,'P','K',1),
 'h06-10': (N,N,N,1), 'h07-01': (N,N,N,1), 'h07-04': (1,'P','C',1), 'h07-07': (N,N,N,1),
 'h07-10': (1,'Q','C',1), 'h09-04': (1,'P','C',1), 'h11-01': (2,'X','C',1), 'h15-01': (2,'J','K',1),
 'h15-07': (3,'P','C',1), 'h15-10': (1,'X','C',1), 'r02-04': (N,N,N,2), 'r02-07': (1,'P','K',1),
 'r04-01': (N,N,N,1), 'r04-04': (N,N,N,1), 'r04-07': (1,'Q','K',2), 'r04-10': (3,'T','C',1),
 # spread: non-comp episode 1 subtitle cards, two per decade x family cell
 'g16-10': (1,'Q','C',1), 'g17-04': (N,N,N,1), 'g19-01': (N,N,N,1), 'h02-10': (N,N,N,1),
 'g16-07': (N,N,N,1), 'g23-10': (N,N,N,1), 'g01-04': (N,N,N,1), 'g01-10': (N,N,N,1),
 'g20-04': (1,'P','C',1), 'g23-04': (N,N,N,1), 'g08-10': (1,'P','C',1), 'g14-04': (3,'J','C',1),
 'g01-07': (1,'J','K',1), 'g02-04': (1,'T','C',1), 'g14-01': (2,'Q','C',1), 'g16-04': (1,'X','K',1),
 'g25-01': (2,'P','C',1), 'h11-04': (N,N,N,1), 'g02-10': (1,'J','C',1), 'g15-10': (3,'Q','C',1),
}
# cold-open endings that the ending explicitly answers or echoes (card text says so)
ECHO = {'g01-01', 'h15-01', 'h15-07', 'g09-01', 'g14-01', 'h06-04', 'g08-07', 'r04-07', 'h02-04'}

cards, codes = load()
byid = {c['code']['id']: c for c in cards}
C = collections.Counter
read = [byid[i] for i in TAGS]
print('cards read:', len(read), '| comps', sum(c['code']['comp'] for c in read), '| synopsis-only', sum(c['conf'] == 'Y' for c in read))
co = [c for c in read if TAGS[c['code']['id']][0]]
print('cold opens with content read:', len(co))
print('jobs:', dict(C(TAGS[c['code']['id']][0] for c in co)))
for j in (1, 2, 3):
    L = [c['avant'].get('length_s') for c in co if TAGS[c['code']['id']][0] == j and num(c['avant'].get('length_s'))]
    print(f'  jobs={j} length', q(L))
print('hand-off:', dict(C(TAGS[c['code']['id']][1] for c in co)))
x = C((c['code']['avant_job'], TAGS[c['code']['id']][1]) for c in co)
print('hand by avant_job:', sorted(x.items(), key=lambda kv: (kv[0][0], -kv[1])))
print('after the song:', dict(C(TAGS[c['code']['id']][2] for c in co)))
x = C((c['code']['avant_job'], TAGS[c['code']['id']][2]) for c in co)
print('after by avant_job:', sorted(x.items()))
lg = []
for c in co:
    T = c.get('timing') or {}
    if num(T.get('n_lines')) is None: continue
    op = songs(c)[0]
    if op and op['length_s'] >= 95: lg.append(c)
print('long song (gap>=95) among read cold opens:', len(lg), 'after:', dict(C(TAGS[c['code']['id']][2] for c in lg)), 'jobs:', dict(C(TAGS[c['code']['id']][0] for c in lg)))
print('closing beats before ED (all read):', dict(C(TAGS[c['code']['id']][3] for c in read)))
print('story C-part among read:', sum(c['code']['c_part_job'] in ('gag_button','sting_or_reveal','epilogue','other') for c in read), 'of', len(read))
print('ending echoes the cold open (explicit in card):', len(ECHO), 'of', len(co))
# setups_payoffs that name the cold open, all ep1 full cards
full = {}
for f in glob.glob('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/shards/shard_*.json'):
    for c in json.load(open(f)):
        full[c['id']] = c
keys = ('avant', 'cold open', 'before the song', 'before the opening', 'before the title', 'prologue', 'opening narration')
e1 = [c for c in cards if c['ep'] == 1]
hit = [c for c in e1 if any(k in json.dumps(full[c['code']['id']].get('setups_payoffs', ''), ensure_ascii=False).lower() for k in keys)]
pres = [c for c in e1 if (c.get('avant') or {}).get('present') is True]
print('ep1 cards whose setup/payoff pairs name the cold open:', len(hit), 'of', len(e1), '| among cold-open episodes:', sum(c in pres for c in hit), 'of', len(pres))
# decade effect on OP at start, ep1
dec = lambda y: '1990s' if y < 2000 else ('2000s' if y < 2010 else ('2010s' if y < 2020 else '2020s'))
for d in ('1990s', '2000s', '2010s', '2020s'):
    cs = [c for c in e1 if dec(c['year']) == d]
    x = C(c.get('op') for c in cs)
    pr = sum((c.get('avant') or {}).get('present') is True for c in cs)
    print(f'ep1 {d}: N={len(cs)} cold open present {pr}; op after_avant {x["after_avant"]}, at_start {x["at_start"]}, none {x["none"]}, at_end {x["at_end"]}, unknown {x["unknown"]}')
lsil = [num(c['timing'].get('longest_silence_s')) for c in e1 if num((c.get('timing') or {}).get('n_lines')) is not None and (c.get('runtime_min') or 0) >= 21]
lsil = [v for v in lsil if v]
print('ep1 longest silence > 60 s:', sum(v > 60 for v in lsil), 'of', len(lsil))
