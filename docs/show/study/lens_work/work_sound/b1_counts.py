# Sound lens, second attempt: every COUNTED table in one run. Read-only on the study data.
# Output: work_sound/b1_counts.txt (and printed).
import csv, json, glob, re, statistics, sys
from collections import Counter, defaultdict
BASE = '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study'
DIG = BASE + '/digest'
OUT = BASE + '/lens/work_sound/b1_counts.txt'
lines_out = []
def P(*a):
    s = ' '.join(str(x) for x in a)
    lines_out.append(s)

codes = list(csv.DictReader(open(DIG + '/codes.csv', encoding='utf-8')))
for r in codes:
    r['episode'] = int(r['episode']); r['comp'] = int(r['comp'])
by_se = {(r['series'], r['episode']): r for r in codes}
ext = [json.loads(l) for l in open(DIG + '/lens_sound.jsonl', encoding='utf-8')]
cards = {}
for f in sorted(glob.glob(BASE + '/shards/shard_*.json')):
    for c in json.load(open(f, encoding='utf-8')):
        cards[c['id']] = c
# join
J = []
miss = 0
for e in ext:
    r = by_se.get((e['series'], e['ep']))
    if r is None:
        miss += 1; continue
    c = cards[r['id']]
    d = dict(r)
    d['t'] = e.get('timing') or {}
    d['sound'] = e.get('sound') or ''
    d['tags'] = ' '.join(c.get('genre_tags') or []).lower()
    d['op_pos'] = (c.get('structure') or {}).get('op_position')
    d['avant_len'] = ((c.get('structure') or {}).get('avant') or {}).get('length_s')
    J.append(d)
P('joined', len(J), 'missing', miss, 'of extract', len(ext), '| codes rows', len(codes))

RX = {'comedy': r"slice|comedy|gag|school|daily|iyashikei|parody",
      'dark': r"horror|dark|thriller|psycholog|mystery|gore|suspense",
      'action': r"action|adventure|shonen|battle|mecha|fantasy"}
for d in J:
    d['fC'] = bool(re.search(RX['comedy'], d['tags']))
    d['fD'] = bool(re.search(RX['dark'], d['tags']))
    d['fA'] = bool(re.search(RX['action'], d['tags']))
    d['fam'] = ('dark+comedy' if d['fC'] and d['fD'] else 'comedy, not dark' if d['fC']
                else 'dark, no comedy' if d['fD'] else 'neither')
    d['dec'] = (int(d['year']) // 10) * 10 if d['year'] else None
    d['multi'] = {k: d[k].split('|') for k in ('music_story_use', 'shift', 'exposition', 'comedy_engine', 'payoff_style')}

def num(x):
    return x if isinstance(x, (int, float)) and not isinstance(x, bool) else None
def q(vals):
    v = sorted(x for x in vals if x is not None)
    if not v: return 'n=0'
    if len(v) == 1: return 'n=1 med %s' % v[0]
    qs = statistics.quantiles(v, n=4, method='inclusive')
    return 'n=%d med %.1f (q1 %.1f, q3 %.1f) min %.1f max %.1f' % (len(v), qs[1], qs[0], qs[2], v[0], v[-1])
def T(d, k): return num(d['t'].get(k))

timed = [d for d in J if T(d, 'lines_per_min') is not None]
P('timed (lines_per_min numeric):', len(timed), '| by conf', Counter(d['confidence'] for d in timed))

def table(title, groups, key):
    P('\n##', title)
    for name, ds in groups:
        P('  %-34s %s' % (name, q([T(d, key) for d in ds])))

# A. dialogue density
fam_ov = [('all timed', timed)] + [(n, [d for d in timed if d['f' + k]]) for n, k in (('comedy/slice (overlap)', 'C'), ('horror/dark (overlap)', 'D'), ('action/adv (overlap)', 'A'))]
table('A1 lines per minute, overlapping families (digest regex)', fam_ov, 'lines_per_min')
excl = [(f, [d for d in timed if d['fam'] == f]) for f in ('comedy, not dark', 'dark+comedy', 'dark, no comedy', 'neither')]
table('A2 lines per minute, exclusive split', excl, 'lines_per_min')
table('A3 lines per minute by ep_shape', [(s, [d for d in timed if d['ep_shape'] == s]) for s in sorted({d['ep_shape'] for d in timed})], 'lines_per_min')
table('A4 lines per minute by episode', [('ep %d' % e, [d for d in timed if d['episode'] == e]) for e in (1, 2, 3)], 'lines_per_min')
table('A5 lines per minute by dark_level', [(s, [d for d in timed if d['dark_level'] == s]) for s in ('none', 'hint', 'threat', 'death_or_gore')], 'lines_per_min')
table('A6 lines per minute, comps', [('comps', [d for d in timed if d['comp']]), ('comps ep1', [d for d in timed if d['comp'] and d['episode'] == 1]), ('non-comps', [d for d in timed if not d['comp']])], 'lines_per_min')
table('A7 lines per minute by decade', [(str(k), [d for d in timed if d['dec'] == k]) for k in sorted({d['dec'] for d in timed if d['dec']})], 'lines_per_min')
lp = [T(d, 'lines_per_min') for d in timed]
P('\n## A8 low-density counts (base: %d timed cards)' % len(lp))
for cut in (8, 10, 12, 14):
    P('  below %d lines/min: %d' % (cut, sum(1 for x in lp if x < cut)))
P('  lowest 8:', '; '.join('%s %d (%.1f, %s)' % (d['series'].split(' (')[0], d['episode'], T(d, 'lines_per_min'), d['fam']) for d in sorted(timed, key=lambda d: T(d, 'lines_per_min'))[:8]))
P('  highest 5:', '; '.join('%s %d (%.1f)' % (d['series'].split(' (')[0], d['episode'], T(d, 'lines_per_min')) for d in sorted(timed, key=lambda d: -T(d, 'lines_per_min'))[:5]))

# B. longest silence
table('B1 longest silence (s), overlapping families', fam_ov, 'longest_silence_s')
table('B2 longest silence (s), exclusive split', excl, 'longest_silence_s')
table('B3 longest silence by dark_level', [(s, [d for d in timed if d['dark_level'] == s]) for s in ('none', 'hint', 'threat', 'death_or_gore')], 'longest_silence_s')
table('B4 longest silence by ep_shape', [(s, [d for d in timed if d['ep_shape'] == s]) for s in sorted({d['ep_shape'] for d in timed})], 'longest_silence_s')
table('B5 longest silence by episode', [('ep %d' % e, [d for d in timed if d['episode'] == e]) for e in (1, 2, 3)], 'longest_silence_s')
table('B6 longest silence comps', [('comps', [d for d in timed if d['comp']]), ('comps ep1', [d for d in timed if d['comp'] and d['episode'] == 1])], 'longest_silence_s')
ls = [T(d, 'longest_silence_s') for d in timed if T(d, 'longest_silence_s') is not None]
P('\n## B7 longest-silence bins (base %d)' % len(ls))
for lo, hi in ((0, 15), (15, 30), (30, 45), (45, 60), (60, 90), (90, 999)):
    P('  %3d-%3d s: %d' % (lo, hi, sum(1 for x in ls if lo <= x < hi)))
P('  cross: dark_level x silence>=45s:', {s: '%d of %d' % (sum(1 for d in timed if d['dark_level'] == s and (T(d, 'longest_silence_s') or 0) >= 45), sum(1 for d in timed if d['dark_level'] == s)) for s in ('none', 'hint', 'threat', 'death_or_gore')})
top = sorted(timed, key=lambda d: -(T(d, 'longest_silence_s') or 0))[:24]
P('  top 24 silences:', ' | '.join('%s %s %d %.0fs lpm%.1f' % (d['id'], d['series'].split(' (')[0][:22], d['episode'], T(d, 'longest_silence_s'), T(d, 'lines_per_min')) for d in top))
json.dump([d['id'] for d in top], open(BASE + '/lens/work_sound/b1_top_silence_ids.json', 'w'))

# C. first line, episode 1
e1 = [d for d in timed if d['episode'] == 1 and T(d, 'first_dialogue_s') is not None]
P('\n## C1 first line ep1 (subtitle-timed, base %d)' % len(e1), q([T(d, 'first_dialogue_s') for d in e1]))
for lo, hi in ((0, 5), (5, 15), (15, 30), (30, 60), (60, 120), (120, 999)):
    P('  %3d-%3d s: %d' % (lo, hi, sum(1 for d in e1 if lo <= T(d, 'first_dialogue_s') < hi)))
P('  by op_position:')
for k in sorted({str(d['op_pos']) for d in e1}):
    ds = [d for d in e1 if str(d['op_pos']) == k]
    P('    %-12s %s' % (k, q([T(d, 'first_dialogue_s') for d in ds])))
P('  by avant_job (ep1, timed):')
for k, n in Counter(d['avant_job'] for d in e1).most_common():
    ds = [d for d in e1 if d['avant_job'] == k]
    P('    %-22s %s | first line >=30s: %d' % (k, q([T(d, 'first_dialogue_s') for d in ds]), sum(1 for d in ds if T(d, 'first_dialogue_s') >= 30)))
late = [d for d in e1 if T(d, 'first_dialogue_s') >= 60]
P('  first line >=60s ep1:', len(late), 'avant_job', Counter(d['avant_job'] for d in late).most_common(), 'op_pos', Counter(str(d['op_pos']) for d in late).most_common())
# relative to OP for after_avant cards: first line as share of avant length
aa = [d for d in e1 if d['op_pos'] == 'after_avant' and d['t'].get('song_gaps')]
rel = [T(d, 'first_dialogue_s') / d['t']['song_gaps'][0]['start_s'] for d in aa if d['t']['song_gaps'][0]['start_s']]
P('  after_avant ep1: first line as share of time-to-OP', q(rel), '| first line in first quarter of avant: %d of %d' % (sum(1 for x in rel if x < 0.25), len(rel)))
P('  first line ep1 comps:', q([T(d, 'first_dialogue_s') for d in e1 if d['comp']]))

# D. songs
P('\n## D songs (subtitle-measured song gaps)')
def gaps(d): return d['t'].get('song_gaps') or []
for e in (1, 2, 3):
    ds = [d for d in timed if d['episode'] == e]
    ops = [g[0]['start_s'] for g in (gaps(d) for d in ds) if g and g[0]['start_s'] < 400]
    P('  ep%d OP-like first gap start: %s' % (e, q(ops)))
    P('  ep%d op_position: %s' % (e, Counter(str(d['op_pos']) for d in [x for x in J if x['episode'] == e]).most_common()))
eds = []
cpart = 0; cbase = 0; tail = []
for d in timed:
    g = [x for x in gaps(d) if x['start_s'] > 600]
    if g:
        ed = g[-1]; eds.append(ed['start_s']); cbase += 1
        end = ed['start_s'] + ed['length_s']
        ld = T(d, 'last_dialogue_s') or 0
        if ld > end + 5: cpart += 1; tail.append(ld - end)
P('  ED start: %s' % q(eds))
P('  dialogue after ED gap (>5 s): %d of %d; seconds of talk-time after ED %s' % (cpart, cbase, q(tail)))
opg = [g[0]['length_s'] for g in (gaps(d) for d in timed) if g and g[0]['start_s'] < 400]
edg = [g[-1]['length_s'] for g in (gaps(d) for d in timed) if g and g[-1]['start_s'] > 600]
P('  OP gap length %s' % q(opg)); P('  ED gap length %s' % q(edg))
for lo, hi in ((0, 80), (80, 88), (88, 92), (92, 96), (96, 105), (105, 999)):
    P('    OP gap %d-%d: %d | ED gap: %d' % (lo, hi, sum(1 for x in opg if lo <= x < hi), sum(1 for x in edg if lo <= x < hi)))

# E. music codes cross-tabs
MC = ['diegetic_song_or_tune', 'music_stops_for_gag_or_scare', 'insert_song_at_climax', 'ed_over_final_scene', 'op_withheld_or_moved', 'leitmotif_noted']
P('\n## E1 music_story_use: any code other than none_noted:', sum(1 for d in J if d['multi']['music_story_use'] != ['none_noted']), 'of', len(J))
P('  by conf:', {c: '%d of %d' % (sum(1 for d in J if d['confidence'] == c and d['multi']['music_story_use'] != ['none_noted']), sum(1 for d in J if d['confidence'] == c)) for c in sorted({d['confidence'] for d in J})})
for grp, key, vals in (('dark_level', 'dark_level', ('none', 'hint', 'threat', 'death_or_gore')), ('fam', 'fam', ('comedy, not dark', 'dark+comedy', 'dark, no comedy', 'neither')), ('episode', 'episode', (1, 2, 3))):
    P('  by %s:' % grp)
    for v in vals:
        ds = [d for d in J if d[key] == v]
        cnt = Counter(m for d in ds for m in d['multi']['music_story_use'])
        P('    %-18s base %3d | %s' % (v, len(ds), ', '.join('%s %d' % (m[:12], cnt[m]) for m in MC)))
for m in MC:
    ds = [d for d in J if m in d['multi']['music_story_use']]
    P('  %s (%d): ep %s | ending_kind %s | climax %s | shift %s' % (m, len(ds), dict(Counter(d['episode'] for d in ds)), Counter(d['ending_kind'] for d in ds).most_common(3), Counter(d['climax_kind'] for d in ds).most_common(3), Counter(s for d in ds for s in d['multi']['shift']).most_common(3)))
    P('     cards:', ', '.join('%s %s %d' % (d['id'], d['series'].split(' (')[0][:20], d['episode']) for d in ds))
for s in ('hard_cut_silence', 'music_change'):
    ds = [d for d in J if s in d['multi']['shift']]
    P('  shift %s (%d): dark %s | cards: %s' % (s, len(ds), Counter(d['dark_level'] for d in ds).most_common(), ', '.join('%s %s %d' % (d['id'], d['series'].split(' (')[0][:20], d['episode']) for d in ds)))

# F. scene length (rough)
table('F1 seconds per scene estimate = story time / scene_count_est', [('all timed', timed)], 'scene_count_est')
sps = []
for d in timed:
    sc = T(d, 'scene_count_est'); g = gaps(d)
    if sc and T(d, 'last_dialogue_s'):
        story = T(d, 'last_dialogue_s') - sum(x['length_s'] for x in g)
        sps.append(story / sc)
P('  sec/scene', q(sps), '| below 40 s: %d of %d' % (sum(1 for x in sps if x < 40), len(sps)))

open(OUT, 'w').write('\n'.join(lines_out) + '\n')
print('\n'.join(lines_out))
