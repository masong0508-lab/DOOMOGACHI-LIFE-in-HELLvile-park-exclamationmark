import load, collections, sys
rows = load.codes()
MULTI = load.MULTI

def vals(r, dim):
    v = r[dim]
    return v if isinstance(v, list) else [v]

def base(name):
    if name == 'all': return rows
    if name == 'ep1': return [r for r in rows if r['episode'] == 1]
    if name == 'ep23': return [r for r in rows if r['episode'] != 1]
    if name == 'sub': return [r for r in rows if r['confidence'] != 'synopsis']
    if name == 'comp': return [r for r in rows if r['comp'] == 1]
    if name == 'comp1': return [r for r in rows if r['comp'] == 1 and r['episode'] == 1]
    if name == 'noncomp': return [r for r in rows if r['comp'] == 0]
    if name == 'noncomp1': return [r for r in rows if r['comp'] == 0 and r['episode'] == 1]
    raise KeyError(name)

def count(dim, b):
    c = collections.Counter()
    for r in b:
        for v in vals(r, dim):
            c[v] += 1
    return c

def show_count(dim, bases=('all', 'ep1', 'ep23', 'sub', 'comp', 'comp1')):
    cs = {b: count(dim, base(b)) for b in bases}
    keys = sorted(set(k for c in cs.values() for k in c), key=lambda k: -cs[bases[0]][k])
    print('##', dim)
    print('code'.ljust(32) + ''.join(b.rjust(14) for b in bases))
    for k in keys:
        line = k.ljust(32)
        for b in bases:
            n = cs[b][k]; N = len(base(b))
            line += ('%d/%d %2d%%' % (n, N, round(100 * n / N))).rjust(14)
        print(line)
    print()

def xtab(d1, d2, b, pct=True):
    B = base(b) if isinstance(b, str) else b
    t = collections.defaultdict(collections.Counter)
    tot1 = collections.Counter()
    for r in B:
        for a in vals(r, d1):
            tot1[a] += 1
            for c in vals(r, d2):
                t[a][c] += 1
    cols = sorted(set(c for a in t for c in t[a]), key=lambda c: -sum(t[a][c] for a in t))
    print('## %s (rows) x %s (cols), base=%s, N=%d cards' % (d1, d2, b if isinstance(b, str) else 'custom', len(B)))
    print(''.ljust(30) + 'n'.rjust(5) + ''.join(c[:13].rjust(15) for c in cols))
    for a in sorted(t, key=lambda a: -tot1[a]):
        line = a.ljust(30) + str(tot1[a]).rjust(5)
        for c in cols:
            n = t[a][c]
            line += (('%d (%d%%)' % (n, round(100 * n / tot1[a]))) if pct else str(n)).rjust(15)
        print(line)
    print()
    return t, tot1

if __name__ == '__main__':
    for d in ['comedy_engine', 'dark_level', 'first_wrongness', 'shift', 'payoff_style']:
        show_count(d)
