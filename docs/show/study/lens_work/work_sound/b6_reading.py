# Sound lens, second attempt: my own close-reading log (cards whose sound note I read in full this session,
# most with other card fields too) and the tallies the report quotes as READING. Plus a few extra COUNTED items.
import csv, json, statistics
from collections import Counter
B = '/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
codes = {r['id']: r for r in csv.DictReader(open(B + 'digest/codes.csv'))}
# Tags. AUD: the note names something heard (a tune, chant, cue, stop, bed), not only song positions.
# SIL_*: what fills a long wordless stretch. HC_DARK: hard cut to silence going from light into dark or grief.
# MSTOP_DARK: score stops or nearly stops under a scare, death or dread. TUNE_RET: an in-story tune, chant or
# rhyme returns 2+ times in the episode. TUNE_CHANGED: its last return is changed (new singer, better, turned
# against the threat, source revealed). TUNE_THREAT: the tune or voice belongs to the threat or the mask.
# TUNE_UNFIN: a tune nobody can finish. ED_CUT: ending song straight after a last line (cliff or gag).
# ED_OVER: ending song over the last scene or after a held quiet beat. OP_BUTTON: cold open ends on a reveal,
# gag or bang and cuts to the song. OP_EXHALE: cold open ends quiet; the song is the exhale. OP_NARR: a voice
# (narrator, hook, recitation) leads into or runs under the song. OP_MUNDANE: a mundane sound before the title.
# SIGNAL: one named world sound used as a signal. EYE: eyecatch or break is a card, gag or bumper.
# SWITCH: music used as a plot switch. SILENT_LEAD: a silent lead carried by a talking observer.
R = {
 # long silences, mid-episode song-sized gaps (full notes)
 'g02-04': 'SIL_SCENERY SIL_OPEN', 'g02-07': 'SIL_SCENERY ED_OVER', 'g02-08': 'SIL_SCENERY', 'g11-12': 'AUD SIGNAL EYE',
 'g12-08': 'AUD SIL_SCENERY', 'g14-02': 'AUD SIL_GRIEF MSTOP_DARK ED_OVER', 'g19-10': 'AUD EYE', 'g20-02': 'SIL_ACTION',
 'g25-01': '', 'g26-04': '', 'h01-04': 'SIL_OPEN HC_DARK', 'h04-02': 'SIL_ACTION', 'h05-11': '', 'h06-04': '',
 'h07-01': 'SIL_ACTION', 'h07-02': 'AUD OP_NARR', 'h07-03': 'SIL_UNEXPL', 'h07-04': 'SIL_GRIEF', 'h07-05': '',
 'h07-06': 'SIL_UNEXPL', 'h07-10': 'SIL_OPEN', 'h07-12': 'SIL_UNEXPL', 'h08-09': 'SIL_UNEXPL', 'h10-01': 'SIL_UNEXPL',
 'h10-04': 'SIL_THINK', 'h10-10': 'SIL_GRIEF', 'h11-04': 'SIL_UNEXPL', 'h11-07': 'AUD TUNE_RET', 'h13-04': '',
 'h13-05': '', 'h13-06': 'AUD SIGNAL', 'h13-08': 'AUD', 'h13-12': '', 'h14-09': '', 'r03-05': 'AUD SIL_MUSIC HC_DARK',
 'r03-10': '', 'r04-03': '', 'r04-07': 'AUD TUNE_RET TUNE_THREAT ED_OVER', 'r04-08': 'AUD SIL_SCENERY TUNE_RET',
 'r04-10': 'AUD SIGNAL', 'r05-08': '',
 # closest comps, episode 1 (full notes)
 'g01-01': '', 'g08-04': '', 'g09-01': 'AUD OP_EXHALE HC_DARK', 'g09-04': 'AUD', 'g09-07': 'AUD SIGNAL',
 'g11-07': 'AUD', 'g11-10': 'EYE', 'g12-04': 'AUD SIGNAL', 'g13-01': '', 'g13-04': 'SIL_OTHER OP_NARR',
 'g13-10': 'SIL_UNEXPL', 'g20-07': '', 'g21-07': 'AUD SIL_MUSIC SIGNAL', 'h01-07': 'OP_NARR EYE', 'h02-04': 'AUD SIL_MUSIC',
 'h02-07': 'AUD', 'h03-01': 'AUD SIL_MUSIC', 'h03-10': 'AUD SIGNAL', 'h05-01': 'AUD OP_NARR ED_OVER', 'h05-04': '',
 'h05-10': '', 'h06-07': '', 'h07-07': '', 'h11-01': 'HC_DARK', 'h15-01': 'AUD TUNE_RET ED_CUT SIGNAL', 'h15-10': 'AUD',
 'r02-07': 'AUD OP_NARR EYE', 'r04-01': 'AUD SIL_ACTION',
 # music codes: tune in the story, score stops (full notes and other fields)
 'g02-01': 'AUD SIL_MUSIC', 'g02-10': '', 'g07-10': 'AUD EYE', 'g07-11': 'AUD EYE', 'g10-01': 'AUD SIL_OPEN SIL_GRIEF SWITCH',
 'g10-03': 'AUD SIL_MUSIC', 'g11-04': 'AUD OP_NARR', 'g12-06': 'AUD TUNE_RET TUNE_CHANGED', 'g14-01': 'AUD ED_CUT',
 'g17-10': 'TUNE_CHANGED', 'g17-11': 'AUD', 'h02-08': 'AUD', 'h04-07': 'AUD TUNE_RET ED_CUT', 'h04-08': 'AUD TUNE_RET TUNE_CHANGED',
 'r01-04': 'AUD TUNE_UNFIN', 'r04-06': 'AUD TUNE_RET TUNE_THREAT OP_NARR', 'r05-02': 'AUD', 'g14-03': 'AUD MSTOP_DARK EYE',
 'g14-04': 'AUD MSTOP_DARK HC_DARK TUNE_RET TUNE_CHANGED OP_BUTTON', 'g14-05': 'AUD MSTOP_DARK', 'g22-07': 'AUD MSTOP_DARK SIGNAL',
 'g23-05': 'AUD MSTOP_DARK', 'g23-11': 'AUD MSTOP_DARK HC_DARK',
 # repeated tunes, handovers, silent lead (full notes and other fields)
 'h02-01': 'AUD SIL_MUSIC OP_NARR', 'h03-03': 'AUD SIL_MUSIC', 'r04-05': 'AUD TUNE_RET TUNE_CHANGED TUNE_THREAT OP_NARR',
 'h12-07': 'AUD TUNE_RET TUNE_CHANGED OP_NARR', 'g19-03': 'AUD TUNE_THREAT OP_NARR SIGNAL', 'g14-06': 'AUD TUNE_RET SIGNAL',
 'r03-02': 'AUD TUNE_RET TUNE_THREAT SIGNAL', 'g13-11': 'ED_OVER OP_EXHALE', 'h03-08': 'ED_CUT', 'h14-10': 'AUD SILENT_LEAD',
 'h14-12': 'AUD SILENT_LEAD',
}
# Cards read for one field only (handover or shift sentences from the full card), counted separately.
PART = {
 'g02-09': 'OP_BUTTON', 'g07-01': 'OP_BUTTON', 'g02-12': 'OP_BUTTON', 'g11-02': 'OP_BUTTON', 'g01-07': 'OP_BUTTON',
 'g09-08': 'OP_BUTTON', 'g01-08': 'OP_BUTTON', 'g08-01': 'OP_BUTTON', 'g08-09': 'OP_EXHALE', 'g21-10': 'OP_NARR',
 'g10-06': 'OP_NARR', 'g15-10': 'OP_MUNDANE HC_DARK SIGNAL', 'g09-02': 'ED_CUT', 'g09-03': 'ED_CUT', 'g11-09': 'ED_CUT',
 'g10-05': '', 'g13-06': '', 'g16-04': 'HC_DARK', 'g22-02': 'HC_DARK', 'g23-03': 'HC_DARK', 'h03-02': 'HC_DARK',
 'g11-01': 'HC_DARK SIL_ACTION', 'h01-01': 'EYE', 'g16-05': 'EYE', 'g16-06': 'EYE', 'g19-01': 'EYE', 'g07-07': 'EYE', 'g07-08': 'EYE',
 'h02-10': 'SIL_MUSIC', 'h02-11': 'SIL_MUSIC', 'g08-03': 'SIL_MUSIC', 'g05-11': 'SIL_MUSIC', 'g25-06': 'SIL_MUSIC',
 'g17-09': 'SIL_SCENERY', 'g12-07': 'SIL_SCENERY', 'g13-12': 'SIL_UNEXPL', 'g22-06': 'SIL_UNEXPL', 'g04-12': 'SIL_UNEXPL',
 'g25-09': 'SIL_UNEXPL', 'g21-11': 'OP_NARR',
}
full = set(R); allr = set(R) | set(PART)
def tal(src):
    c = Counter()
    for k, v in src.items():
        for t in set(v.split()): c[t] += 1
    return c
cf, ca = tal(R), tal({**PART, **R})
print('read closely, full note:', len(full), '| plus one-field reads:', len(set(PART) - full), '| total', len(allr))
print('  full reads: ep1 %d | comps %d | comps ep1 %d | decades %s' % (
    sum(1 for i in full if codes[i]['episode'] == '1'), sum(1 for i in full if codes[i]['comp'] == '1'),
    sum(1 for i in full if codes[i]['comp'] == '1' and codes[i]['episode'] == '1'),
    sorted(Counter(int(codes[i]['year']) // 10 * 10 for i in full).items())))
print('  AUD (names something heard) among full reads: %d of %d' % (cf['AUD'], len(full)))
print('  tallies over all reads:', sorted(ca.items()))
sil = [t for t in ca if t.startswith('SIL_')]
named = {i for i, v in {**PART, **R}.items() if any(t.startswith('SIL_') and t != 'SIL_UNEXPL' for t in v.split())}
print('  long-silence cards read: %d, scene named in %d' % (sum(1 for i, v in {**PART, **R}.items() if 'SIL_' in v), len(named)))
for t in ('TUNE_RET', 'TUNE_CHANGED', 'TUNE_THREAT', 'ED_CUT', 'ED_OVER', 'OP_BUTTON', 'OP_NARR', 'SIGNAL', 'HC_DARK', 'MSTOP_DARK'):
    ids = sorted(i for i, v in {**PART, **R}.items() if t in v.split())
    print('  %s %d: %s' % (t, len(ids), ', '.join('%s %s' % (codes[i]['series'].split(' (')[0][:18], codes[i]['episode']) for i in ids)))
# extra COUNTED items
rows = list(csv.DictReader(open(B + 'digest/codes.csv')))
e1 = [r for r in rows if r['episode'] == '1']
print('\nc_part_job ep1 (base 162):', Counter(r['c_part_job'] for r in e1).most_common())
print('c_part_job comps ep1 (base %d):' % sum(1 for r in e1 if r['comp'] == '1'), Counter(r['c_part_job'] for r in e1 if r['comp'] == '1').most_common())
print('avant_job ep1 (base 162):', Counter(r['avant_job'] for r in e1).most_common())
ext = {(json.loads(l)['series'], json.loads(l)['ep']): json.loads(l) for l in open(B + 'digest/lens_sound.jsonl')}
wn = [ext[(r['series'], 1)]['timing'].get('first_dialogue_s') for r in e1 if r['avant_job'] == 'world_narration']
wn = [x for x in wn if isinstance(x, (int, float))]
print('world_narration ep1 first line: n %d, within 7 s %d, within 10 s %d' % (len(wn), sum(1 for x in wn if x <= 7), sum(1 for x in wn if x <= 10)))
# eyecatch / break positions where a card gives a time (list from attempt 1; 16 of 25 checked against notes)
BREAK_AT = {'g19-01': 615, 'g19-02': 615, 'g19-03': 615, 'g19-10': 694, 'g11-10': 698, 'g11-11': 712, 'g11-12': 709, 'h01-07': 748,
            'h01-08': 758, 'h04-04': 720, 'r02-04': 727, 'r02-07': 655, 'r02-09': 664, 'g16-05': 556, 'g16-06': 816, 'g02-04': 695,
            'g02-07': 787, 'g02-08': 681, 'g02-09': 717, 'r04-10': 629, 'r04-11': 870, 'r04-12': 700, 'g02-01': 690, 'g02-10': 720, 'h04-11': 780}
v = sorted(BREAK_AT.values()); qs = statistics.quantiles(v, n=4, method='inclusive')
print('break position (s): n %d median %.0f q1 %.0f q3 %.0f min %d max %d' % (len(v), qs[1], qs[0], qs[2], v[0], v[-1]))
print('ending_kind ep1 (base 162):', Counter(r['ending_kind'] for r in e1).most_common())
