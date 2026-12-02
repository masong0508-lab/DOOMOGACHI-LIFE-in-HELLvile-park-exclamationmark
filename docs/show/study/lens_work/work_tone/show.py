import load, sys, json
rows = load.codes()
ext = load.tone_extract()
E = {(e['series'], e['ep']): e for e in ext}
R = {(r['series'], r['episode']): r for r in rows}

def show(r, full=False):
    e = E[(r['series'], r['episode'])]
    print('=' * 100)
    print('%s | ep %d | %s | %s | comp=%d | id=%s' % (r['series'], r['episode'], r['year'], r['confidence'], r['comp'], r['id']))
    print('tags:', ', '.join(e['tags']))
    print('CODES engine=%s dark=%s shift=%s first=%s payoff=%s end=%s cpart=%s climax=%s avant=%s music=%s' % (
        '+'.join(r['comedy_engine']), r['dark_level'], '+'.join(r['shift']), r['first_wrongness'],
        '+'.join(r['payoff_style']), r['ending_kind'], r['c_part_job'], r['climax_kind'], r['avant_job'], '+'.join(r['music_story_use'])))
    t = e['tone']
    print('COMEDY:', ' ; '.join(t.get('comedy_devices', [])))
    print('DARK  :', ' ; '.join(t.get('dark_or_horror_devices', [])))
    print('SHIFT :', t.get('shift_technique'))
    for sp in e['setups_payoffs']:
        print('  S:', sp.get('setup'))
        print('  P:', sp.get('payoff'))

if __name__ == '__main__':
    sel = sys.argv[1]
    lo, hi = int(sys.argv[2]), int(sys.argv[3])
    if sel == 'comp1':
        S = [r for r in rows if r['comp'] == 1 and r['episode'] == 1]
    elif sel == 'comp23':
        S = [r for r in rows if r['comp'] == 1 and r['episode'] != 1]
    elif sel == 'noncomp1':
        S = [r for r in rows if r['comp'] == 0 and r['episode'] == 1]
    elif sel == 'noncomp23':
        S = [r for r in rows if r['comp'] == 0 and r['episode'] != 1]
    for r in S[lo:hi]:
        show(r)
