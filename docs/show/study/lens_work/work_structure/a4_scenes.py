import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter
timed=[c for c in cards if num((c.get('timing') or {}).get('n_lines'))]
def body(c):
    op,ed=songs(c)
    last=num(c['timing'].get('last_dialogue_s'))
    if not last: return None
    return last - sum(g['length_s'] for g in (op,ed) if g and g['start_s']<last)
def per_scene(c):
    n=num(c['timing'].get('scene_count_est')); b=body(c)
    return b/n if n and b else None
print("how_estimated variants:", C(c['timing'].get('how_estimated') for c in timed).most_common(8))
for ep in (1,2,3):
    cs=[c for c in timed if c['ep']==ep]
    print(f"\nep{ep} (timed {len(cs)})")
    print("  scenes:", q(num(c['timing'].get('scene_count_est')) for c in cs))
    print("  sec/scene:", q(per_scene(c) for c in cs))
    print("  lines/min:", q(num(c['timing'].get('lines_per_min')) for c in cs))
    print("  longest silence:", q(num(c['timing'].get('longest_silence_s')) for c in cs))
    print("  story time outside songs:", q(body(c) for c in cs))
    print("  n_lines:", q(num(c['timing'].get('n_lines')) for c in cs))
    print("  last line at:", q(num(c['timing'].get('last_dialogue_s')) for c in cs))
# full-length only (runtime >= 21 min)
full=[c for c in timed if (c.get('runtime_min') or 0)>=21]
print("\nfull-length (runtime>=21) timed:", len(full))
for ep in (1,2,3):
    cs=[c for c in full if c['ep']==ep]
    print(f" ep{ep} n={len(cs)} scenes:", q(num(c['timing'].get('scene_count_est')) for c in cs), " sec/scene:", q(per_scene(c) for c in cs))
print("\nby ep_shape (full-length, all eps)")
for sh in ('single_story','a_plot_b_plot','two_or_three_segments','many_sketches'):
    cs=[c for c in full if c['code']['ep_shape']==sh]
    print(f" {sh} n={len(cs)} scenes:", q(num(c['timing'].get('scene_count_est')) for c in cs), " sec/scene:", q(per_scene(c) for c in cs), 'lpm', q(num(c['timing'].get('lines_per_min')) for c in cs))
print("\nby ep_shape (full-length, ep1)")
for sh in ('single_story','a_plot_b_plot','two_or_three_segments','many_sketches'):
    cs=[c for c in full if c['code']['ep_shape']==sh and c['ep']==1]
    print(f" {sh} n={len(cs)} scenes:", q(num(c['timing'].get('scene_count_est')) for c in cs), " sec/scene:", q(per_scene(c) for c in cs), 'lpm', q(num(c['timing'].get('lines_per_min')) for c in cs))
print("\ncomps, ep1, full-length")
cs=[c for c in full if c['ep']==1 and c['code']['comp']==1]
print(f" n={len(cs)} scenes:", q(num(c['timing'].get('scene_count_est')) for c in cs), " sec/scene:", q(per_scene(c) for c in cs), 'lpm', q(num(c['timing'].get('lines_per_min')) for c in cs), 'silence', q(num(c['timing'].get('longest_silence_s')) for c in cs))
print("\nby dark level, ep1, full-length")
for dl in ('none','hint','threat','death_or_gore'):
    cs=[c for c in full if c['ep']==1 and c['code']['dark_level']==dl]
    print(f" {dl} n={len(cs)} scenes:", q(num(c['timing'].get('scene_count_est')) for c in cs), " sec/scene:", q(per_scene(c) for c in cs), 'lpm', q(num(c['timing'].get('lines_per_min')) for c in cs), 'silence', q(num(c['timing'].get('longest_silence_s')) for c in cs))
# lines per minute under 10
lo=[c for c in timed if num(c['timing'].get('lines_per_min')) is not None and c['timing']['lines_per_min']<10]
print("\ncards under 10 lines/min:", len(lo), "of", len(timed))
for c in sorted(lo, key=lambda c:c['timing']['lines_per_min']): print("  ", c['series'], c['ep'], c['timing']['lines_per_min'], c.get('runtime_min'))
lo=[c for c in timed if num(c['timing'].get('lines_per_min')) is not None and c['timing']['lines_per_min']<=7.5]
print("at or under 7.5:", len(lo))
