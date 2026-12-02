import load, sys
rows = load.codes(); ext = load.tone_extract()
E = {(e['series'], e['ep']): e for e in ext}
R = {r['id']: r for r in rows}
def show(cid, w=170):
    r = R[cid]; e = E[(r['series'], r['episode'])]; t = e['tone']
    print('== %s %s e%d %s %s | dark=%s shift=%s first=%s end=%s payoff=%s' % (cid, r['series'][:30], r['episode'], r['year'], e['conf'], r['dark_level'], '+'.join(r['shift']), r['first_wrongness'], r['ending_kind'], '+'.join(r['payoff_style'])))
    print(' C:', ' ; '.join(t.get('comedy_devices', []))[:2*w])
    print(' D:', ' ; '.join(t.get('dark_or_horror_devices', []))[:2*w])
    print(' S:', (t.get('shift_technique') or '')[:3*w])
    for sp in e['setups_payoffs']:
        print('  -', (sp.get('setup') or '')[:w], '=>', (sp.get('payoff') or '')[:w])
if __name__ == '__main__':
    for cid in sys.argv[1:]: show(cid)
