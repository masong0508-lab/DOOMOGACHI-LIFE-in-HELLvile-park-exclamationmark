import load, sys, re, json
rows = load.codes(); cards = load.cards()
R = {r['id']: r for r in rows}
def text_of(c):
    s = c['structure']
    parts = []
    av = s.get('avant') or {}
    parts.append(('avant', str(av.get('what_it_does') or '')))
    for i, b in enumerate(s.get('a_part') or []): parts.append(('A%d' % (i+1), b))
    parts.append(('mid', str(s.get('midpoint_turn') or '')))
    for i, b in enumerate(s.get('b_part') or []): parts.append(('B%d' % (i+1), b))
    for k in ['climax', 'ending', 'c_part', 'next_hook']:
        parts.append((k, str(s.get(k) or '')))
    t = c.get('tone') or {}
    parts.append(('comedy', ' ; '.join(t.get('comedy_devices') or [])))
    parts.append(('dark', ' ; '.join(t.get('dark_or_horror_devices') or [])))
    parts.append(('shift', str(t.get('shift_technique') or '')))
    for sp in c.get('setups_payoffs') or []:
        parts.append(('setup', str(sp.get('setup'))))
        parts.append(('payoff', str(sp.get('payoff'))))
    parts.append(('sound', str(c.get('sound_and_music_notes') or '')))
    parts.append(('borrow', ' | '.join(c.get('borrowable') or [])))
    parts.append(('rule', str(c.get('world_rule_exposition') or '')))
    return parts

def search(pat, fields=None, maxshow=400):
    rx = re.compile(pat, re.I)
    hits = {}
    for cid, r in R.items():
        c = cards[cid]
        for name, txt in text_of(c):
            if fields and not any(name.startswith(f) for f in fields): continue
            if rx.search(txt):
                hits.setdefault(cid, []).append((name, txt))
    return hits

if __name__ == '__main__':
    pat = sys.argv[1]
    fields = sys.argv[2].split(',') if len(sys.argv) > 2 and sys.argv[2] != '-' else None
    brief = len(sys.argv) > 3 and sys.argv[3] == 'brief'
    hits = search(pat, fields)
    print('PATTERN %r: %d cards of %d' % (pat, len(hits), len(R)))
    for cid in sorted(hits):
        r = R[cid]
        print('- %s %s e%d (%s, comp=%d, %s) dark=%s shift=%s' % (cid, r['series'][:45], r['episode'], r['year'], r['comp'], r['confidence'][:3], r['dark_level'], '+'.join(r['shift'])))
        if not brief:
            for name, txt in hits[cid][:4]:
                print('     [%s] %s' % (name, txt[:330]))
