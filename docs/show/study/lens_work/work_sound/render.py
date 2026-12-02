import sys,re,json
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
codes=load_codes(); cards=load_cards()
byname={}
for r in codes: byname[(r['series'],r['episode'])]=r
def find(name,ep):
    m=[r for r in codes if name.lower()==r['series'].lower() and r['episode']==ep]
    if not m: m=[r for r in codes if name.lower() in r['series'].lower() and r['episode']==ep]
    if len(m)!=1: raise SystemExit('ambiguous or missing: %s %s -> %s'%(name,ep,[x['series'] for x in m]))
    return m[0]
def render(r):
    c=cards[r['id']]; S=c.get('structure') or {}; T=c.get('timing') or {}; P=c.get('protagonist') or {}; tone=c.get('tone') or {}
    L=[]
    L.append('=== %s | %s ep%d (%s) | %s | conf=%s comp=%d | tags=%s'%(r['id'],r['series'],r['episode'],r['year'],c.get('title'),r['confidence'],r['comp'],', '.join((c.get('genre_tags') or [])[1:5])))
    L.append('codes: avant=%s shape=%s mid=%s climax=%s agency=%s end=%s cpart=%s dark=%s shift=%s wrong=%s payoff=%s music=%s'%(r['avant_job'],r['ep_shape'],r['midpoint_kind'],r['climax_kind'],r['lead_agency'],r['ending_kind'],r['c_part_job'],r['dark_level'],r['shift'],r['first_wrongness'],r['payoff_style'],r['music_story_use']))
    av=S.get('avant') or {}
    L.append('timing: first=%s last=%s lines=%s lpm=%s sil=%s scenes=%s gaps=%s | avant present=%s len=%s | op=%s'%(T.get('first_dialogue_s'),T.get('last_dialogue_s'),T.get('n_lines'),T.get('lines_per_min'),T.get('longest_silence_s'),T.get('scene_count_est'),[(g.get('start_s'),g.get('length_s')) for g in (T.get('song_gaps') or [])],av.get('present'),av.get('length_s'),S.get('op_position')))
    L.append('AVANT: %s'%av.get('what_it_does'))
    for i,b in enumerate(S.get('a_part') or []): L.append('A%d: %s'%(i+1,b))
    L.append('MID: %s'%S.get('midpoint_turn'))
    for i,b in enumerate(S.get('b_part') or []): L.append('B%d: %s'%(i+1,b))
    L.append('CLIMAX: %s'%S.get('climax'))
    L.append('ENDING: %s'%S.get('ending'))
    L.append('C-PART: %s'%S.get('c_part'))
    L.append('HOOK: %s'%S.get('next_hook'))
    L.append('WANT: %s | SHOWN: %s'%(P.get('want'),P.get('how_the_want_is_shown')))
    L.append('EXPO: %s'%c.get('world_rule_exposition'))
    L.append('COMEDY: %s'%'; '.join(tone.get('comedy_devices') or []))
    L.append('DARK: %s'%'; '.join(tone.get('dark_or_horror_devices') or []))
    L.append('SHIFT: %s'%tone.get('shift_technique'))
    for sp in c.get('setups_payoffs') or []: L.append('S/P: %s -> %s'%(sp.get('setup'),sp.get('payoff')))
    L.append('SOUND: %s'%c.get('sound_and_music_notes'))
    for b in c.get('borrowable') or []: L.append('BORROW: %s'%b)
    return '\n'.join(L)
if __name__=='__main__':
    out=sys.argv[1]; items=sys.argv[2:]
    f=open(out,'w')
    for it in items:
        name,ep=it.rsplit(':',1)
        f.write(render(find(name,int(ep)))+'\n\n')
    f.close()
    import os; print(out,os.path.getsize(out))
