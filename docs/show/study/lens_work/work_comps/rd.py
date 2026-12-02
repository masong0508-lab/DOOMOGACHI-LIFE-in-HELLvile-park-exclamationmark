import json, csv, sys
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
rows=[json.loads(l) for l in open(B+'digest/lens_comps.jsonl')]
K=list(csv.DictReader(open(B+'digest/codes.csv')))
KK={(r['series'],r['episode']):r for r in K}
def code(r):
    k=KK.get((r['series'],str(r['episode'])),{})
    return 'id=%s fw=%s dark=%s shift=%s climax=%s agency=%s end=%s expo=%s lead=%s want=%s avant=%s cpart=%s'%tuple(k.get(x) for x in ['id','first_wrongness','dark_level','shift','climax_kind','lead_agency','ending_kind','exposition','lead_type','want_kind','avant_job','c_part_job'])
def full(r):
    s=r['structure']; a=s.get('avant') or {}; p=r.get('protagonist') or {}; tn=r.get('tone') or {}; t=r.get('timing') or {}
    o=['=== %s | ep %s | %s | %s | conf=%s'%(r['series'].split(' (')[0],r['episode'],r.get('year'),','.join(r.get('genre_tags',[])),{'subtitles':'S','synopsis':'Y','transcript':'T'}.get(r.get('confidence'),'?')), code(r)]
    o.append('AV(%s,%ss): %s'%(a.get('present'),a.get('length_s'),a.get('what_it_does')))
    o.append('OP: %s'%s.get('op_position'))
    for i,b in enumerate(s.get('a_part',[])): o.append(' A%d %s'%(i+1,b))
    o.append('MID: %s'%s.get('midpoint_turn'))
    for i,b in enumerate(s.get('b_part',[])): o.append(' B%d %s'%(i+1,b))
    o.append('CLX: %s'%s.get('climax')); o.append('END: %s'%s.get('ending')); o.append('C: %s'%s.get('c_part')); o.append('HOOK: %s'%s.get('next_hook'))
    o.append('LEAD: %s | WANT: %s | OBST: %s | SHOWN: %s'%(p.get('who'),p.get('want'),p.get('obstacle'),p.get('how_the_want_is_shown')))
    o.append('RULE: %s'%r.get('world_rule_exposition'))
    o.append('DARK: %s'%' ; '.join(tn.get('dark_or_horror_devices') or []))
    o.append('SHIFT: %s'%tn.get('shift_technique'))
    if t: o.append('T: first=%s songs=%s lpm=%s sil=%s scenes=%s'%(t.get('first_dialogue_s'),[(x.get('start_s'),x.get('length_s')) for x in (t.get('song_gaps') or [])],t.get('lines_per_min'),t.get('longest_silence_s'),t.get('scene_count_est')))
    return '\n'.join(o)
def brief(r):
    s=r['structure']; a=s.get('avant') or {}; tn=r.get('tone') or {}; p=r.get('protagonist') or {}
    o=['=== %s | ep %s | conf=%s'%(r['series'].split(' (')[0],r['episode'],{'subtitles':'S','synopsis':'Y','transcript':'T'}.get(r.get('confidence'),'?')), code(r)]
    o.append('AV: %s'%(a.get('what_it_does')))
    o.append('MID: %s'%s.get('midpoint_turn'))
    o.append('CLX: %s'%s.get('climax')); o.append('END: %s'%s.get('ending')); o.append('C: %s | HOOK: %s'%(s.get('c_part'),s.get('next_hook')))
    o.append('WANT: %s'%p.get('want'))
    o.append('DARK: %s'%' ; '.join(tn.get('dark_or_horror_devices') or []))
    o.append('SHIFT: %s'%tn.get('shift_technique'))
    return '\n'.join(o)
mode=sys.argv[1]; a,b=int(sys.argv[2]),int(sys.argv[3])
if mode=='ep1':
    sel=[r for r in rows if str(r['episode'])=='1'][a:b]
    for r in sel: print(full(r)); print()
else:
    sel=[r for r in rows if str(r['episode'])!='1'][a:b]
    for r in sel: print(brief(r)); print()
