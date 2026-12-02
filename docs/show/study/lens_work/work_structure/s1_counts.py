"""Structure lens, second attempt: every count the report uses. Output -> out_counts.txt"""
import sys, re, collections, io
sys.path.insert(0, '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_structure')
from load import load, q, num, songs
C = collections.Counter
cards, codes = load()
assert all(c['code'] for c in cards), 'join failed'
out = io.StringIO()
def P(*a):
    print(*a, file=out)

SUBC = ('subtitles', 'transcript')
def base(name):
    return {
        'all': cards,
        'ep1': [c for c in cards if c['ep'] == 1],
        'ep1_sub': [c for c in cards if c['ep'] == 1 and c['code']['confidence'] in SUBC],
        'ep1_comp': [c for c in cards if c['ep'] == 1 and c['code']['comp'] == 1],
        'ep23': [c for c in cards if c['ep'] in (2, 3)],
        'ep2': [c for c in cards if c['ep'] == 2],
        'ep3': [c for c in cards if c['ep'] == 3],
        'sub': [c for c in cards if c['code']['confidence'] in SUBC],
    }[name]

def dist(cs, key, multi=False, order=None):
    x = C()
    for c in cs:
        v = c['code'][key]
        if multi:
            for t in v: x[t] += 1
        else:
            x[v] += 1
    keys = order or [k for k, _ in x.most_common()]
    return ', '.join(f"{k} {x[k]}" for k in keys if x[k]) + f"  (N={len(cs)})"

def xtab(cs, rkey, ckey, title):
    rows = C(c['code'][rkey] for c in cs)
    cols = C(c['code'][ckey] for c in cs)
    rk = [k for k, _ in rows.most_common()]
    ck = [k for k, _ in cols.most_common()]
    P(f"\n## {title}  rows={rkey} cols={ckey}  N={len(cs)}")
    P('| ' + rkey + ' | ' + ' | '.join(ck) + ' | total |')
    for r in rk:
        cells = [sum(1 for c in cs if c['code'][rkey] == r and c['code'][ckey] == k) for k in ck]
        P(f"| {r} | " + ' | '.join(str(v) if v else '.' for v in cells) + f" | {rows[r]} |")

full = lambda c: (c.get('runtime_min') or 0) >= 21
timed = lambda c: num((c.get('timing') or {}).get('n_lines')) is not None

# 1. avant presence and length
P('# 1 AVANT presence (card field avant.present) and length_s')
for b in ('ep1', 'ep1_sub', 'ep1_comp', 'ep2', 'ep3', 'ep23'):
    cs = base(b)
    pres = [c for c in cs if (c.get('avant') or {}).get('present') is True]
    absent = [c for c in cs if (c.get('avant') or {}).get('present') is False]
    L = [num(c['avant'].get('length_s')) for c in pres]
    L = [x for x in L if x is not None]
    P(f"{b}: N={len(cs)} present {len(pres)} absent {len(absent)} unknown {len(cs)-len(pres)-len(absent)}; length {q(L)}")
    if b in ('ep1', 'ep1_comp', 'ep23'):
        bins = [(0, 30), (31, 60), (61, 100), (101, 150), (151, 200), (201, 9999)]
        P('   bins: ' + ', '.join(f"{a}-{z}s {sum(a <= x <= z for x in L)}" for a, z in bins) + f" of {len(L)}")
        P(f"   <=100 s: {sum(x <= 100 for x in L)} of {len(L)}; <=120 s: {sum(x <= 120 for x in L)}; >150 s: {sum(x > 150 for x in L)}")

P('\n# 2 AVANT_JOB (codes)')
for b in ('ep1', 'ep1_comp', 'ep23', 'ep1_sub'):
    P(f"{b}: {dist(base(b), 'avant_job')}")
e1 = base('ep1')
has = [c for c in e1 if c['code']['avant_job'] not in ('none', 'unknown')]
P(f"ep1 with a coded avant job (not none/unknown): {len(has)}: {dist(has, 'avant_job')}")
P('ep1 avant length by job (cards with present and length):')
for j in C(c['code']['avant_job'] for c in has):
    L = [num(c['avant'].get('length_s')) for c in has if c['code']['avant_job'] == j and c['avant'].get('present') is True]
    L = [x for x in L if x is not None]
    P(f"   {j}: {q(L)}")
xtab([c for c in e1], 'avant_job', 'lead_type', 'ep1 avant_job x lead_type')
xtab([c for c in e1], 'avant_job', 'dark_level', 'ep1 avant_job x dark_level')
xtab([c for c in e1], 'first_wrongness', 'dark_level', 'ep1 first_wrongness x dark_level')

P('\n# 3 OP position (card field op) by episode, and music_story_use op_withheld_or_moved')
for b in ('ep1', 'ep1_sub', 'ep1_comp', 'ep2', 'ep3', 'ep23'):
    cs = base(b)
    x = C(c.get('op') for c in cs)
    w = sum('op_withheld_or_moved' in c['code']['music_story_use'] for c in cs)
    P(f"{b}: N={len(cs)} op: {dict(x.most_common())}; op_withheld_or_moved {w}")
for dl in ('none', 'hint', 'threat', 'death_or_gore'):
    cs = [c for c in e1 if c['code']['dark_level'] == dl]
    w = sum('op_withheld_or_moved' in c['code']['music_story_use'] for c in cs)
    x = C(c.get('op') for c in cs)
    P(f"   ep1 dark={dl}: N={len(cs)} withheld/moved {w}; op none {x['none']}, at_end {x['at_end']}")

P('\n# 4 OP measured (full-length timed cards, songs() heuristic)')
for b in ('ep1', 'ep1_comp', 'ep23'):
    cs = [c for c in base(b) if timed(c) and full(c)]
    ops = [songs(c)[0] for c in cs]
    ops = [o for o in ops if o]
    st = [o['start_s'] for o in ops]; ln = [o['length_s'] for o in ops]; en = [o['start_s'] + o['length_s'] for o in ops]
    P(f"{b}: timed full {len(cs)}, OP found {len(ops)}; start {q(st)}; gap length {q(ln)}; song over at {q(en)}")
    P(f"   OP starts at 0-10 s {sum(s <= 10 for s in st)}, 11-60 {sum(10 < s <= 60 for s in st)}, 61-120 {sum(60 < s <= 120 for s in st)}, 121-180 {sum(120 < s <= 180 for s in st)}, >180 {sum(s > 180 for s in st)}")
    P(f"   song over by 2:30 {sum(e <= 150 for e in en)}, by 3:00 {sum(e <= 180 for e in en)}, by 3:20 {sum(e <= 200 for e in en)}, by 4:00 {sum(e <= 240 for e in en)}, later than 5:00 {sum(e > 300 for e in en)} of {len(en)}")
    P(f"   gap >= 95 s: {sum(x >= 95 for x in ln)}; >= 98 s {sum(x >= 98 for x in ln)}; 85-100 {sum(85 <= x <= 100 for x in ln)}; < 85 {sum(x < 85 for x in ln)} of {len(ln)}")
    noop = [c for c in cs if not songs(c)[0]]
    P(f"   no OP gap found: {len(noop)}; of those card op field: {dict(C(c.get('op') for c in noop))}")

P('\n# 5 FIRST LINE (ep1, timed)')
for b in ('ep1', 'ep1_comp', 'ep23'):
    cs = [c for c in base(b) if timed(c)]
    f = [num(c['timing'].get('first_dialogue_s')) for c in cs]
    f = [x for x in f if x is not None]
    P(f"{b}: {q(f)}; <=5 s {sum(x <= 5 for x in f)}, <=10 {sum(x <= 10 for x in f)}, <=30 {sum(x <= 30 for x in f)}, <=60 {sum(x <= 60 for x in f)}, >90 {sum(x > 90 for x in f)} of {len(f)}")
cs = [c for c in e1 if timed(c)]
for lab, sub in (('avant present', [c for c in cs if c['avant'].get('present') is True]), ('no avant', [c for c in cs if c['avant'].get('present') is False])):
    f = [num(c['timing'].get('first_dialogue_s')) for c in sub]
    f = [x for x in f if x is not None]
    P(f"   ep1 {lab}: {q(f)}; <=10 s {sum(x <= 10 for x in f)}, <=30 {sum(x <= 30 for x in f)} of {len(f)}")
# first line vs avant length: share of avant that is wordless before first line
pre = [(c['timing']['first_dialogue_s'], c['avant']['length_s']) for c in cs if c['avant'].get('present') is True and num(c['avant'].get('length_s')) and num(c['timing'].get('first_dialogue_s')) is not None]
P(f"   ep1 avant present: first line inside the avant {sum(f < L for f, L in pre)} of {len(pre)}; first line before 25% of avant {sum(f <= 0.25 * L for f, L in pre)}")

P('\n# 6 EP_SHAPE and MIDPOINT')
for b in ('ep1', 'ep1_comp', 'ep23'):
    P(f"{b} ep_shape: {dist(base(b), 'ep_shape')}")
    P(f"{b} midpoint: {dist(base(b), 'midpoint_kind')}")
xtab(cards, 'midpoint_kind', 'ep_shape', 'ALL midpoint_kind x ep_shape')
xtab(e1, 'midpoint_kind', 'ep_shape', 'EP1 midpoint_kind x ep_shape')
ss1 = [c for c in e1 if c['code']['ep_shape'] in ('single_story', 'a_plot_b_plot')]
P(f"ep1 single_story+a_plot_b_plot midpoint: {dist(ss1, 'midpoint_kind')}")
xtab(ss1, 'midpoint_kind', 'dark_level', 'EP1 one-story shows midpoint_kind x dark_level')
xtab(ss1, 'midpoint_kind', 'lead_type', 'EP1 one-story shows midpoint_kind x lead_type')

P('\n# 7 CLIMAX, AGENCY, ENDING')
for b in ('ep1', 'ep1_comp', 'ep23'):
    P(f"{b} climax: {dist(base(b), 'climax_kind')}")
    P(f"{b} ending: {dist(base(b), 'ending_kind')}")
    P(f"{b} lead_agency: {dist(base(b), 'lead_agency')}")
xtab(e1, 'climax_kind', 'ending_kind', 'EP1 climax_kind x ending_kind')
xtab(e1, 'ending_kind', 'dark_level', 'EP1 ending_kind x dark_level')
xtab(e1, 'climax_kind', 'lead_agency', 'EP1 climax_kind x lead_agency')
xtab(base('ep1_comp'), 'climax_kind', 'ending_kind', 'EP1 COMPS climax_kind x ending_kind')

P('\n# 8 C-PART')
STORY = ('gag_button', 'sting_or_reveal', 'epilogue', 'other')
for b in ('ep1', 'ep1_sub', 'ep1_comp', 'ep2', 'ep3', 'ep23'):
    cs = base(b)
    x = C(c['code']['c_part_job'] for c in cs)
    P(f"{b}: {dict(x.most_common())}; story scene after ED {sum(x[k] for k in STORY)} of {len(cs)}")
xtab(e1, 'ending_kind', 'c_part_job', 'EP1 ending_kind x c_part_job')
xtab(e1, 'dark_level', 'c_part_job', 'EP1 dark_level x c_part_job')
for b in ('ep1', 'ep23'):
    cs = [c for c in base(b) if timed(c) and full(c)]
    for job in STORY + ('preview_only',):
        v = []
        for c in cs:
            if c['code']['c_part_job'] != job: continue
            op, ed = songs(c)
            last = num(c['timing'].get('last_dialogue_s'))
            if ed and last and last > ed['start_s'] + ed['length_s']:
                v.append(last - (ed['start_s'] + ed['length_s']))
        P(f"   {b} after-ED dialogue span, job={job}: {q(v)}")

P('\n# 9 ED position, story time, scenes, pace (timed, full-length)')
for b in ('ep1', 'ep1_comp', 'ep23'):
    cs = [c for c in base(b) if timed(c) and full(c)]
    eds = [songs(c)[1] for c in cs]; eds = [e for e in eds if e]
    P(f"{b}: N timed full {len(cs)}; ED found {len(eds)} start {q([e['start_s'] for e in eds])}")
    both = [(songs(c)[0], songs(c)[1]) for c in cs]
    both = [(o, e) for o, e in both if o and e]
    body = [e['start_s'] - (o['start_s'] + o['length_s']) for o, e in both]
    mid = [((o['start_s'] + o['length_s']) + e['start_s']) / 2 for o, e in both]
    P(f"   body from OP end to ED start (s) {q(body)}; middle of body at (s) {q(mid)}")
    sc = [num(c['timing'].get('scene_count_est')) for c in cs]; sc = [x for x in sc if x]
    P(f"   scenes {q(sc)}; <=10 {sum(x <= 10 for x in sc)}, 11-15 {sum(11 <= x <= 15 for x in sc)}, 16-20 {sum(16 <= x <= 20 for x in sc)}, >20 {sum(x > 20 for x in sc)} of {len(sc)}")
    lp = [num(c['timing'].get('lines_per_min')) for c in cs]; lp = [x for x in lp if x]
    ls = [num(c['timing'].get('longest_silence_s')) for c in cs]; ls = [x for x in ls if x]
    P(f"   lines/min {q(lp)}; <=8 {sum(x <= 8 for x in lp)} of {len(lp)}; longest silence {q(ls)}")
# scene count by how it was estimated
cs = [c for c in cards if timed(c) and full(c)]
def method(c):
    h = (c['timing'].get('how_estimated') or '').lower()
    if 'gap' in h and ('4 s' in h or 'seconds' in h or ' s ' in h): return 'gap_rule'
    if 'location' in h or 'place' in h or 'scene change' in h or 'counted' in h: return 'reading'
    return 'other'
for m in ('gap_rule', 'reading', 'other'):
    sub = [c for c in cs if method(c) == m]
    sc = [num(c['timing'].get('scene_count_est')) for c in sub]; sc = [x for x in sc if x]
    P(f"   scene method {m}: n={len(sub)} scenes {q(sc)}")
for sh in ('single_story', 'a_plot_b_plot', 'two_or_three_segments', 'many_sketches', 'other'):
    sub = [c for c in cs if c['code']['ep_shape'] == sh and c['ep'] == 1]
    sc = [num(c['timing'].get('scene_count_est')) for c in sub]; sc = [x for x in sc if x]
    P(f"   ep1 shape {sh}: scenes {q(sc)}")

P('\n# 10 relation_to_ep1 (ep2-3)')
P(dist(base('ep23'), 'relation_to_ep1'))
P(dist(base('ep2'), 'relation_to_ep1'))
P(dist(base('ep3'), 'relation_to_ep1'))
P('lead_type ep1: ' + dist(e1, 'lead_type'))
P('lead_type ep1 comps: ' + dist(base('ep1_comp'), 'lead_type'))

open('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_structure/out_counts.txt', 'w').write(out.getvalue())
print(out.getvalue())
