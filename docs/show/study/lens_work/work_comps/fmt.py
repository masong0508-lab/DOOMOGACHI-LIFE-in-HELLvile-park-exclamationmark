import json, sys
D='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/digest/'
def fmt(r):
    o=[]
    s=r['structure']; a=s.get('avant',{}) or {}
    t=r.get('timing') or {}
    o.append('=== %s | ep %s | "%s" | %s | %s | conf=%s | run=%s'%(r['series'],r['episode'],r.get('title'),r.get('year'),', '.join(r.get('genre_tags',[])),r.get('confidence'),r.get('runtime_min')))
    o.append('AVANT present=%s len=%s: %s'%(a.get('present'),a.get('length_s'),a.get('what_it_does')))
    o.append('OP: %s'%s.get('op_position'))
    for i,b in enumerate(s.get('a_part',[])): o.append(' A%d %s'%(i+1,b))
    o.append('MID: %s'%s.get('midpoint_turn'))
    for i,b in enumerate(s.get('b_part',[])): o.append(' B%d %s'%(i+1,b))
    o.append('CLIMAX: %s'%s.get('climax'))
    o.append('ENDING: %s'%s.get('ending'))
    o.append('C-PART: %s'%s.get('c_part'))
    o.append('HOOK: %s'%s.get('next_hook'))
    p=r.get('protagonist',{})
    o.append('LEAD: %s | WANT: %s | OBSTACLE: %s | SHOWN: %s'%(p.get('who'),p.get('want'),p.get('obstacle'),p.get('how_the_want_is_shown')))
    o.append('RULE: %s'%r.get('world_rule_exposition'))
    tn=r.get('tone',{})
    o.append('COMEDY: %s'%' ; '.join(tn.get('comedy_devices',[]) or []))
    o.append('DARK: %s'%' ; '.join(tn.get('dark_or_horror_devices',[]) or []))
    o.append('SHIFT: %s'%tn.get('shift_technique'))
    for sp in r.get('setups_payoffs',[]) or []:
        o.append(' S>P: %s => %s'%(sp.get('setup'),sp.get('payoff')))
    o.append('SOUND: %s'%r.get('sound_and_music_notes'))
    if t:
        o.append('TIMING: first_dialogue=%s songs=%s last=%s lines=%s lpm=%s silence=%s scenes=%s'%(t.get('first_dialogue_s'),[(g.get('start_s'),g.get('length_s')) for g in (t.get('song_gaps') or [])],t.get('last_dialogue_s'),t.get('n_lines'),t.get('lines_per_min'),t.get('longest_silence_s'),t.get('scene_count_est')))
        o.append('  how: %s'%t.get('how_estimated'))
    for b in r.get('borrowable',[]) or []: o.append(' BORROW: %s'%b)
    return '\n'.join(o)
if __name__=='__main__':
    rows=[json.loads(l) for l in open(D+'lens_comps.jsonl')]
    a,b=int(sys.argv[1]),int(sys.argv[2])
    for r in rows[a:b]:
        print(fmt(r)); print()
