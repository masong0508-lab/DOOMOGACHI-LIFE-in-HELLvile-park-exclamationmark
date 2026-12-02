"""Structure lens: second batch of counts. Output -> out_more.txt"""
import sys, re, collections, io
sys.path.insert(0, '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_structure')
from load import load, q, num, songs
C = collections.Counter
cards, codes = load()
out = io.StringIO()
def P(*a):
    print(*a, file=out)
full = lambda c: (c.get('runtime_min') or 0) >= 21
timed = lambda c: num((c.get('timing') or {}).get('n_lines')) is not None
e1 = [c for c in cards if c['ep'] == 1]
e23 = [c for c in cards if c['ep'] in (2, 3)]
comp1 = [c for c in e1 if c['code']['comp'] == 1]

P('# runtime of ep1 cards:', dict(C('full>=21' if full(c) else 'short' for c in e1)), '| all:', dict(C('full' if full(c) else 'short' for c in cards)))

P('\n# A seconds per scene (story seconds outside OP/ED / scene estimate), full-length timed')
def story(c):
    last = num(c['timing'].get('last_dialogue_s'))
    if not last: return None
    op, ed = songs(c)
    return last - sum(g['length_s'] for g in (op, ed) if g and g['start_s'] < last)
for lab, cs in (('ep1', e1), ('ep1 comps', comp1), ('ep2-3', e23)):
    cs = [c for c in cs if timed(c) and full(c)]
    v = []; st = []
    for c in cs:
        s = story(c); n = num(c['timing'].get('scene_count_est'))
        if s: st.append(s)
        if s and n: v.append(s / n)
    P(f"{lab}: story s {q(st)}; s/scene {q(v)}; scenes under 45 s avg {sum(x < 45 for x in v)}, under 60 {sum(x < 60 for x in v)} of {len(v)}")

P('\n# B ep1 OP gap >= 95 s: what comes before (avant job, length) and op field')
big = []
for c in e1:
    if not (timed(c) and full(c)): continue
    op, _ = songs(c)
    if op and op['length_s'] >= 95: big.append((c, op))
P(f"n={len(big)}; avant job: {dict(C(c['code']['avant_job'] for c, _ in big).most_common())}")
P(f"   op field: {dict(C(c.get('op') for c, _ in big))}; OP start {q([o['start_s'] for _, o in big])}")
small = [(c, songs(c)[0]) for c in e1 if timed(c) and full(c) and songs(c)[0] and songs(c)[0]['length_s'] < 95]
P(f"ep1 OP gap < 95 s: n={len(small)}; OP start {q([o['start_s'] for _, o in small])}")

P('\n# C climax x agency, comps ep1; ritual_or_cure everywhere; newcomer agency')
x = C((c['code']['climax_kind'], c['code']['lead_agency']) for c in comp1)
P('comps ep1:', sorted(x.items(), key=lambda kv: -kv[1]))
P('ep1 lead_agency by lead_type:')
for lt in ('newcomer', 'ordinary_to_chosen', 'resident_meets_newcomer', 'expert', 'resident', 'ensemble'):
    cs = [c for c in e1 if c['code']['lead_type'] == lt]
    P(f"   {lt}: {dict(C(c['code']['lead_agency'] for c in cs).most_common())} (N={len(cs)})")
P('ep1 lead_agency by dark_level:')
for dl in ('none', 'hint', 'threat', 'death_or_gore'):
    cs = [c for c in e1 if c['code']['dark_level'] == dl]
    P(f"   {dl}: {dict(C(c['code']['lead_agency'] for c in cs).most_common())} (N={len(cs)})")
P('ritual_or_cure climaxes, all episodes:')
for c in cards:
    if c['code']['climax_kind'] == 'ritual_or_cure':
        k = c['code']
        P(f"   {c['series'][:38]} ep{c['ep']} comp={k['comp']} agency={k['lead_agency']} ending={k['ending_kind']} c_part={k['c_part_job']} dark={k['dark_level']}")

P('\n# D midpoint time stated in the midpoint text (subtitle cards, full-length)')
rx_mmss = re.compile(r'(?<![\d:])(\d{1,2}):(\d{2})(?!\d)')
rx_min = re.compile(r'(?:about|around|at|near|roughly|by)\s+(?:the\s+)?(\d{1,2})(?:\s*(?:-|to)\s*(\d{1,2}))?[\s-]*(?:min\b|minutes?\b|minute mark)')
rx_s = re.compile(r'(?:about|around|at|near|roughly)\s+(\d{3,4})\s*s\b')
def mt(t):
    m = rx_mmss.search(t or '')
    if m: return int(m.group(1)) * 60 + int(m.group(2))
    m = rx_s.search(t or '')
    if m: return int(m.group(1))
    m = rx_min.search(t or '')
    if m:
        a = int(m.group(1)); b = int(m.group(2)) if m.group(2) else a
        return (a + b) / 2 * 60
    return None
sub = [c for c in cards if c['conf'] in ('S', 'T') and full(c)]
rows = [(c, mt(c.get('midpoint'))) for c in sub]
rows = [(c, v) for c, v in rows if v is not None and 300 <= v <= 1100]
P(f"cards with a plausible stated time (5:00-18:20): {len(rows)} of {len(sub)}; {q([v for _, v in rows])}")
for lab, f in (('ep1', lambda c: c['ep'] == 1), ('ep2-3', lambda c: c['ep'] > 1)):
    v = [v for c, v in rows if f(c)]
    P(f"   {lab}: {q(v)}; 10:00-14:00 {sum(600 <= x <= 840 for x in v)} of {len(v)}")
eyec = sum('eyecatch' in (c.get('midpoint') or '').lower() or 'eye-catch' in (c.get('midpoint') or '').lower() for c in e1)
P(f"ep1 midpoint texts that name the eyecatch: {eyec} of {len(e1)}")

P('\n# E bookends and the avant-to-ending link (ep1)')
pres = [c for c in e1 if (c.get('avant') or {}).get('present') is True]
story_c = ('gag_button', 'sting_or_reveal', 'epilogue', 'other')
P(f"ep1 avant present {len(pres)}: story c-part {sum(c['code']['c_part_job'] in story_c for c in pres)}; no avant {sum(1 for c in e1 if (c.get('avant') or {}).get('present') is False)}: story c-part {sum(c['code']['c_part_job'] in story_c for c in e1 if (c.get('avant') or {}).get('present') is False)}")
P(f"ep1 first_wrongness=cold_open by avant_job: {dict(C(c['code']['avant_job'] for c in e1 if c['code']['first_wrongness']=='cold_open').most_common())}")
P(f"ep1 payoff visual_echo {sum('visual_echo' in c['code']['payoff_style'] for c in e1)}, object_returns {sum('object_returns' in c['code']['payoff_style'] for c in e1)}, line_returns {sum('line_returns' in c['code']['payoff_style'] for c in e1)} of {len(e1)}")
P(f"ep1 music: {dict(C(t for c in e1 for t in c['code']['music_story_use']).most_common())}")
P(f"ep1 comps music: {dict(C(t for c in comp1 for t in c['code']['music_story_use']).most_common())}")

P('\n# F ep1 comps list for reading (id, series, avant s, job, op)')
for c in comp1:
    a = c.get('avant') or {}
    P(f"   {c['code']['id']} {c['series'][:34]} ({c['year']},{c['conf']}) av={a.get('length_s') if a.get('present') else '-'} {c['code']['avant_job']} op={c.get('op')} mid={c['code']['midpoint_kind']} cl={c['code']['climax_kind']} end={c['code']['ending_kind']} cp={c['code']['c_part_job']}")

open('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_structure/out_more.txt', 'w').write(out.getvalue())
print(out.getvalue())
