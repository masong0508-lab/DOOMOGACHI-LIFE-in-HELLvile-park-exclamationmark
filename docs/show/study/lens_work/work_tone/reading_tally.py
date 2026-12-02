"""My close-reading judgments as data, so every READING count in tone.md is computed here."""
import collections, statistics as st, load
R = {r['id']: r for r in load.codes()}
COMP1_READ = ('g01-01 g08-07 g09-01 g09-04 g09-07 g09-10 g10-01 g10-04 g11-01 g11-07 g12-04 g12-07 '
 'g12-10 g13-01 g13-07 g15-07 g20-07 g20-10 g21-07 h01-01 h01-04 h01-07 h01-10 h02-01 '
 'h02-04 h02-07 h03-01 h03-07 h03-10 h04-01 h04-04 h04-07 h04-10 h05-01 h05-04 h05-10 '
 'h05-07 h06-01 h06-04 h06-07 h06-10 h07-01 h07-10 h11-01 h15-01 '
 'h15-07 h15-10 r02-04 r02-07 r04-01 r04-04 r04-07 r04-10 h03-04 '
 'g11-04 g12-01 g15-04 g17-01 g18-04 h09-04 g13-10 h07-07').split()
OTHER_READ = ('g17-07 g18-07 g19-01 g25-01 h10-10 r02-10 g26-04 r05-10 g17-04 h09-01 '
 'r03-10 g02-10 g07-10 g07-07 g23-07 h12-10 r01-04 g01-07 g05-10 g08-01').split()
# wrong signals before the first ON-SCREEN danger, and where that danger sits (from beats + tone fields)
SIGNALS = {'g09-04': (3, 'none'), 'g09-07': (5, 'end'), 'g20-10': (6, 'end'), 'h02-01': (4, 'second_half'),
 'h03-07': (4, 'tag'), 'h04-01': (2, 'midpoint'), 'r04-07': (4, 'second_half'), 'r04-10': (5, 'end'),
 'g09-01': (4, 'second_half'), 'g12-04': (3, 'second_half'), 'h06-01': (3, 'midpoint'), 'g12-10': (2, 'end'),
 'g19-01': (2, 'second_half'), 'g18-07': (3, 'midpoint'), 'g11-07': (3, 'first_half')}
# runners: id, gag, appearances, first, last, last one changed
RUNNERS = [('g01-07', 'things that hit her', 4, 'first_scene', 'first_third', 1), ('g05-10', 'the are-you-upset loop', 4, 'first_third', 'middle', 1),
 ('g11-01', 'percent counter', 3, 'first_third', 'final_scene', 1), ('g11-01', 'salt as a weapon', 3, 'cold_open', 'middle', 1),
 ('h04-07', 'song through the wall', 3, 'first_third', 'middle', 0), ('g19-01', 'the crying', 3, 'first_scene', 'climax', 1),
 ('r04-01', 'the debt total', 3, 'first_scene', 'climax', 1), ('g11-05', 'three rules recited', 4, 'first_third', 'climax', 1),
 ('h06-08', 'stuck-door line', 3, 'cold_open', 'tag', 1), ('g12-04', 'plea not to be eaten', 2, 'first_scene', 'final_scene', 1),
 ('g21-07', 'generation-gap line', 2, 'middle', 'final_scene', 1), ('g25-01', 'peanuts', 2, 'first_third', 'final_scene', 1),
 ('g01-01', 'invasion vow', 2, 'cold_open', 'final_scene', 1), ('r04-10', 'dream and slap', 2, 'cold_open', 'final_scene', 1),
 ('h15-07', 'fairy-tale narration', 2, 'cold_open', 'tag', 1), ('r02-10', 'the costly meal', 2, 'first_third', 'final_scene', 1),
 ('g23-07', 'the meat-less meal', 2, 'first_scene', 'final_scene', 1), ('h15-01', 'the chant', 2, 'middle', 'climax', 1),
 ('r03-10', 'the cat chase', 2, 'cold_open', 'final_scene', 0)]
# child or cute creature near danger: how it is kept safe (a proxy takes the hit / told or off-screen / child's comic POV / gag releases scare / the child wins)
CHILD = {'g25-01': ['pov'], 'g12-04': ['offscreen', 'gag_release'], 'g17-07': ['proxy'], 'g17-04': ['proxy'], 'h02-01': ['proxy'],
 'h06-07': ['proxy'], 'h06-01': ['child_wins'], 'g18-07': ['gag_release', 'child_wins'], 'g19-01': ['child_wins'], 'g20-07': ['offscreen'],
 'g15-04': ['offscreen'], 'g26-04': ['pov', 'child_wins'], 'r02-10': ['proxy', 'pov'], 'g11-01': ['offscreen'], 'g09-07': ['offscreen'], 'h10-10': ['silence']}
CHILD_COUNTER = ['r04-07', 'g09-10', 'g11-07']
# one serious beat in a comedy: how it is set and how the show gets back
SERIOUS = {'r03-10': ('interrupted twice, told in full in a quiet bar', 'sharp gag'), 'h15-07': ('placed once near the end', 'denial in the tag'),
 'r01-04': ('one quiet line inside a gag', 'slapstick by the bird'), 'h06-10': ('volume drops in an elevator', 'next gag'),
 'h05-01': ('crowd leaves, ambient drops', 'none: held'), 'h07-01': ('one flat line', 'held, then next joke'),
 'g13-01': ('flashback as a plain image', 'food joke, then a gift of buns'), 'h10-10': ('child asks about death', 'silence, then feeding her'),
 'g23-07': ('tragedy between two meals', 'the same meal'), 'h04-07': ('flashback and a flat voice', 'the song gag'),
 'h06-07': ('music and face change, same character', 'the class cheers'), 'g17-07': ('partner takes the hit, jokes stop', 'the rainbow bird')}
# failed tries before the working fix
FAILS = {'g12-04': 3, 'g11-01': 2, 'h06-07': 1, 'h01-04': 2, 'h15-01': 1, 'g11-05': 3, 'g01-07': 3, 'g19-01': 2}
def main():
    read = COMP1_READ + OTHER_READ
    assert len(set(read)) == len(read)
    print('closely read: %d cards (%d comps ep1 of %d; %d others)' % (len(read), len(COMP1_READ), sum(1 for r in R.values() if r['comp'] == 1 and r['episode'] == 1), len(OTHER_READ)))
    print('synopsis among read:', sum(1 for i in read if R[i]['confidence'] == 'synopsis'))
    print('decades of read cards:', sorted(collections.Counter(int(R[i]['year']) // 10 * 10 for i in read).items()))
    v = [n for n, p in SIGNALS.values()]
    print('signals before first on-screen danger: n=%d cards, min %d max %d median %s mean %.1f' % (len(v), min(v), max(v), st.median(v), st.mean(v)))
    pos = collections.Counter(p for n, p in SIGNALS.values()); print('  first danger position:', dict(pos))
    print('  at midpoint or later:', sum(pos[k] for k in ['midpoint', 'second_half', 'end', 'tag']), 'of', len(SIGNALS))
    print('runners verified: %d gags in %d cards' % (len(RUNNERS), len(set(r[0] for r in RUNNERS))))
    print('  appearances:', sorted(collections.Counter(r[2] for r in RUNNERS).items()))
    print('  last at climax/final/tag:', sum(1 for r in RUNNERS if r[4] in ('climax', 'final_scene', 'tag')), '; first in cold open or first scene:', sum(1 for r in RUNNERS if r[3] in ('cold_open', 'first_scene')), '; last one changed:', sum(r[5] for r in RUNNERS))
    m = collections.Counter(x for v in CHILD.values() for x in v)
    print('child-safety cards: %d; methods: %s; counter-examples: %d' % (len(CHILD), dict(m), len(CHILD_COUNTER)))
    print('serious-beat cards: %d; held with no joke right after: %d' % (len(SERIOUS), sum(1 for a, b in SERIOUS.values() if 'held' in b or 'silence' in b)))
    f = list(FAILS.values()); print('failed tries before the fix: n=%d, %s' % (len(f), sorted(collections.Counter(f).items())))
    open('read_ids.txt', 'w').write('\n'.join(read) + '\n')
main()
