"""Markdown count tables for the tone lens. Every number in tone.md comes from here."""
import load, collections, io, sys
rows = load.codes()
MULTI = load.MULTI
def vals(r, d):
    v = r[d]; return v if isinstance(v, list) else [v]
BASES = {
 'all': lambda r: True, 'ep1': lambda r: r['episode'] == 1, 'ep23': lambda r: r['episode'] != 1,
 'sub': lambda r: r['confidence'] != 'synopsis', 'comp': lambda r: r['comp'] == 1,
 'comp1': lambda r: r['comp'] == 1 and r['episode'] == 1,
 'noncomp1': lambda r: r['comp'] == 0 and r['episode'] == 1,
 'sub1': lambda r: r['confidence'] != 'synopsis' and r['episode'] == 1,
}
LAB = {'all': 'all cards', 'ep1': 'episode 1', 'ep23': 'episodes 2-3', 'sub': 'on subtitles',
       'comp': 'comps', 'comp1': 'comps ep 1', 'noncomp1': 'non-comps ep 1', 'sub1': 'subtitles ep 1'}
def B(name): return [r for r in rows if BASES[name](r)]
out = io.StringIO()
def p(*a): print(*a, file=out)
def count_table(dim, bases=('all', 'ep1', 'ep23', 'sub', 'comp', 'comp1'), order=None):
    cs = {b: collections.Counter(v for r in B(b) for v in vals(r, dim)) for b in bases}
    keys = order or sorted(set(k for c in cs.values() for k in c), key=lambda k: -cs[bases[0]][k])
    p('Table: %s. Each cell is n of N cards in that column (share).%s' % (dim, ' Multi-code: columns can add to more than 100%.' if dim in MULTI else ''))
    p('| code | ' + ' | '.join('%s (N=%d)' % (LAB[b], len(B(b))) for b in bases) + ' |')
    p('|---|' + '---|' * len(bases))
    for k in keys:
        p('| %s | ' % k + ' | '.join('%d (%d%%)' % (cs[b][k], round(100 * cs[b][k] / len(B(b)))) for b in bases) + ' |')
    p()
def xtab(d1, d2, base, order1=None, order2=None, rowpct=True):
    R = B(base)
    t = collections.defaultdict(collections.Counter); tot = collections.Counter()
    for r in R:
        for a in vals(r, d1):
            tot[a] += 1
            for c in vals(r, d2): t[a][c] += 1
    cols = order2 or sorted(set(c for a in t for c in t[a]), key=lambda c: -sum(t[a][c] for a in t))
    rws = order1 or sorted(t, key=lambda a: -tot[a])
    p('Cross-tab: %s (rows) by %s (columns). Base: %s, N=%d cards. Cell: n cards, then share of the row.' % (d1, d2, LAB[base], len(R)))
    p('| %s | n | ' % d1 + ' | '.join(cols) + ' |')
    p('|---|---|' + '---|' * len(cols))
    for a in rws:
        if not tot[a]: continue
        p('| %s | %d | ' % (a, tot[a]) + ' | '.join(('%d (%d%%)' % (t[a][c], round(100 * t[a][c] / tot[a]))) if rowpct else str(t[a][c]) for c in cols) + ' |')
    p()
DARK = ['none', 'hint', 'threat', 'death_or_gore']
FW = ['cold_open', 'first_third', 'middle', 'last_third', 'final_minute', 'none']
END = ['cliffhanger', 'ominous_hint', 'new_normal', 'gag_button', 'quiet_image', 'vow_or_setting_out', 'other']
if __name__ == '__main__':
    count_table('comedy_engine')
    count_table('dark_level', order=DARK)
    count_table('first_wrongness', order=FW)
    count_table('first_wrongness', bases=('ep1', 'sub1', 'comp1', 'noncomp1'), order=FW)
    count_table('shift')
    count_table('payoff_style')
    count_table('ending_kind', bases=('all', 'ep1', 'comp1'), order=END)
    xtab('shift', 'dark_level', 'all', order2=DARK)
    xtab('shift', 'ending_kind', 'all', order2=END)
    xtab('dark_level', 'ending_kind', 'all', order1=DARK, order2=END)
    xtab('dark_level', 'ending_kind', 'ep1', order1=DARK, order2=END)
    xtab('first_wrongness', 'dark_level', 'ep1', order1=FW, order2=DARK)
    xtab('first_wrongness', 'dark_level', 'comp1', order1=FW, order2=DARK)
    xtab('comedy_engine', 'dark_level', 'all', order2=DARK)
    xtab('avant_job', 'first_wrongness', 'ep1', order2=FW)
    xtab('shift', 'first_wrongness', 'ep1', order2=FW)
    xtab('payoff_style', 'comedy_engine', 'all')
    xtab('shift', 'comedy_engine', 'comp')
    open('tables.md', 'w').write(out.getvalue())
    print(len(out.getvalue()), 'chars written to tables.md')
