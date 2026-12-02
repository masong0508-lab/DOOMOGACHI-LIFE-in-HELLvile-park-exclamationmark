"""Keyword counts on the shift_technique text (a rough measure of HOW the move is staged)."""
import load, re, collections
rows = load.codes(); ext = load.tone_extract()
E = {(e['series'], e['ep']): e for e in ext}
K = [
 ('a cut (hard cut / cut to / cuts)', r'\bcut(s|ting)?\b|hard.cut'),
 ('quiet or silence (silence, quiet, hush, drops, no music)', r'silen|quiet|hush|\bdrops?\b|no music|still\b|stillness'),
 ('music or sound changes', r'music|score|song|tone[s]? (shift|change)|sting|jingle|sound|chant|alarm'),
 ('same voice / same tone kept (flat, calm, same register)', r'same (voice|tone|register|cheerful|cute|plain|style|school|bright|flat)|flat|calm|deadpan|never chang|does not change|stays (bright|calm|flat|cheer)'),
 ('a face or look (face, stare, smile, eyes, glare)', r'\bface|stare|smile|eyes|glare|look'),
 ('a joke or gag right after', r'gag|joke|punch|reaction shot|undercut|deflat|comic'),
 ('food or a meal', r'food|meal|eat|ramen|dinner|breakfast|lunch|snack|bun|soup|pie|cake|bread'),
 ('told, heard or off-screen (not shown)', r'off.screen|unseen|never shown|not shown|heard|told|report|news|radio|narrat'),
 ('a caption or on-screen text', r'caption|card|text|label|title'),
 ('one line or one image (a single beat)', r'\bone (line|image|shot|beat|detail|quiet|cold|flat|slow)|single|a line\b'),
]
def run(base, label):
    B = [r for r in rows if base(r)]
    T = [(r, (E[(r['series'], r['episode'])]['tone'].get('shift_technique') or '')) for r in B]
    T = [(r, t) for r, t in T if t.strip() and not re.match(r'^(none|not known|n/?a)', t.strip(), re.I)]
    print('base %s: %d cards, %d with a shift_technique text' % (label, len(B), len(T)))
    for name, pat in K:
        n = sum(1 for r, t in T if re.search(pat, t, re.I))
        print('  %-62s %3d of %d' % (name, n, len(T)))
    return T
run(lambda r: True, 'all')
run(lambda r: r['comp'] == 1, 'comps')
# shift-coded cards only: what changes, by main shift code
for code in ['gag_undercuts_dark', 'calm_reaction', 'wrong_detail_in_cute_frame', 'slow_dread_build', 'dark_undercuts_gag']:
    T = run(lambda r, c=code: c in r['shift'], code)
