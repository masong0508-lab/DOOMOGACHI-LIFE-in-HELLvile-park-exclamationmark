import load, sys, json, os
rows = load.codes()
cards = load.cards()
R = {r['id']: r for r in rows}
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'close_read_ids.txt')

def full(cid, tone=True):
    c = cards[cid]; r = R[cid]
    s = c['structure']
    print('=' * 110)
    print('%s | ep %d | %s | %s | comp=%d | id=%s | "%s"' % (c['series'], c['episode'], c['year'], c['confidence'], r['comp'], cid, c.get('title', '')))
    print('CODES engine=%s dark=%s shift=%s first=%s payoff=%s end=%s cpart=%s climax=%s agency=%s avant=%s music=%s' % (
        '+'.join(r['comedy_engine']), r['dark_level'], '+'.join(r['shift']), r['first_wrongness'],
        '+'.join(r['payoff_style']), r['ending_kind'], r['c_part_job'], r['climax_kind'], r['lead_agency'], r['avant_job'], '+'.join(r['music_story_use'])))
    av = s.get('avant', {})
    print('AVANT (%s s): %s' % (av.get('length_s'), av.get('what_it_does')))
    print('OP:', s.get('op_position'))
    for i, b in enumerate(s.get('a_part', [])):
        print(' A%d: %s' % (i + 1, b))
    print(' MID: %s' % s.get('midpoint_turn'))
    for i, b in enumerate(s.get('b_part', [])):
        print(' B%d: %s' % (i + 1, b))
    print(' CLIMAX: %s' % s.get('climax'))
    print(' ENDING: %s' % s.get('ending'))
    print(' C-PART: %s' % s.get('c_part'))
    print(' HOOK: %s' % s.get('next_hook'))
    if tone:
        t = c['tone']
        print('COMEDY:', ' ; '.join(t.get('comedy_devices', []) or []))
        print('DARK  :', ' ; '.join(t.get('dark_or_horror_devices', []) or []))
        print('SHIFT :', t.get('shift_technique'))
        for sp in c['setups_payoffs']:
            print('  S:', sp.get('setup'), '=> P:', sp.get('payoff'))
    print('SOUND:', c.get('sound_and_music_notes'))
    tm = c.get('timing') or {}
    print('TIMING: lpm=%s longest_silence=%s scenes=%s first_dialogue=%s songs=%s' % (tm.get('lines_per_min'), tm.get('longest_silence_s'), tm.get('scene_count_est'), tm.get('first_dialogue_s'), tm.get('song_gaps')))
    print('BORROW:', ' | '.join(c.get('borrowable', []) or []))

if __name__ == '__main__':
    ids = sys.argv[1:]
    tone = True
    if ids and ids[0] == '-notone':
        tone = False; ids = ids[1:]
    with open(LOG, 'a') as f:
        for cid in ids:
            full(cid, tone)
            f.write(cid + '\n')
