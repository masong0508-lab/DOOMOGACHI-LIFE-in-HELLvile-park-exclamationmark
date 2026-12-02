import sys,re,json
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
from collections import Counter, defaultdict
codes=load_codes(); cards=load_cards()
N=len(codes)
def has(r,dim,code): return code in r[dim].split('|')
MSU=['none_noted','diegetic_song_or_tune','music_stops_for_gag_or_scare','insert_song_at_climax','ed_over_final_scene','op_withheld_or_moved','leitmotif_noted']
bases={'all':codes,'ep1':[r for r in codes if r['episode']==1],'ep2-3':[r for r in codes if r['episode']>1],
       'subs':[r for r in codes if r['confidence']!='synopsis'],'comps':[r for r in codes if r['comp']],'comps ep1':[r for r in codes if r['comp'] and r['episode']==1]}
print('music_story_use:')
print('  %-30s'%'code'+''.join('%12s'%k for k in bases))
for m in MSU:
    print('  %-30s'%m+''.join('%12s'%('%d/%d'%(sum(1 for r in b if has(r,'music_story_use',m)),len(b))) for b in bases.values()))
anyuse=[r for r in codes if r['music_story_use']!='none_noted']
print('any music use noted:',len(anyuse),'of',N,'| ep1',sum(1 for r in anyuse if r['episode']==1),'of 162 | comps',sum(1 for r in anyuse if r['comp']),'of 203')
inside=[r for r in codes if any(has(r,'music_story_use',m) for m in ['diegetic_song_or_tune','music_stops_for_gag_or_scare','insert_song_at_climax','ed_over_final_scene','leitmotif_noted'])]
print('music inside the story (excluding only-OP-moved):',len(inside),'of',N,'| ep1',sum(1 for r in inside if r['episode']==1),'| comps',sum(1 for r in inside if r['comp']),'| series',len(set(r['series'] for r in inside)))
print('series with any inside use:',len(set(r['series'] for r in inside)),'of',len(set(r['series'] for r in codes)))
for m in MSU[1:]:
    rs=[r for r in codes if has(r,'music_story_use',m)]
    print('\n##',m,len(rs),'cards,',len(set(r['series'] for r in rs)),'series')
    for dim in ('climax_kind','dark_level','ending_kind','ep_shape','lead_agency'):
        print('   ',dim,dict(Counter(r[dim] for r in rs).most_common()))
    print('    list:',', '.join('%s %d'%(r['series'].split(' (')[0],r['episode']) for r in rs))
# cross: diegetic by climax kind share
print('\ncross-tab: share of cards with diegetic/leitmotif/insert by climax_kind')
for ck in ['fight_or_chase','choice_or_confession','performance_or_event','reveal_or_twist','gag_topper','quiet_gesture','ritual_or_cure','other']:
    rs=[r for r in codes if r['climax_kind']==ck]
    print('  %-22s n=%3d diegetic %2d insert %2d leitmotif %2d stops %2d ed_over %2d'%(ck,len(rs),sum(1 for r in rs if has(r,'music_story_use','diegetic_song_or_tune')),sum(1 for r in rs if has(r,'music_story_use','insert_song_at_climax')),sum(1 for r in rs if has(r,'music_story_use','leitmotif_noted')),sum(1 for r in rs if has(r,'music_story_use','music_stops_for_gag_or_scare')),sum(1 for r in rs if has(r,'music_story_use','ed_over_final_scene'))))
# shift codes relevant to sound
print('\nshift codes about sound:')
for s in ['hard_cut_silence','music_change']:
    rs=[r for r in codes if has(r,'shift',s)]
    print(' ',s,len(rs),'of',N,'| ep1',sum(1 for r in rs if r['episode']==1),'| comps',sum(1 for r in rs if r['comp']),'| subs',sum(1 for r in rs if r['confidence']!='synopsis'))
    print('    dark:',dict(Counter(r['dark_level'] for r in rs)))
    print('    list:',', '.join('%s %d'%(r['series'].split(' (')[0],r['episode']) for r in rs))
both=[r for r in codes if has(r,'shift','hard_cut_silence') or has(r,'shift','music_change') or has(r,'music_story_use','music_stops_for_gag_or_scare')]
print('any of hard_cut_silence / music_change / music_stops:',len(both),'of',N,'series',len(set(r['series'] for r in both)))
# op_withheld by ep and by lead_type/avant_job
rs=[r for r in codes if has(r,'music_story_use','op_withheld_or_moved')]
print('\nop_withheld_or_moved: ep1',sum(1 for r in rs if r['episode']==1),'of 162; ep1 by avant_job',dict(Counter(r['avant_job'] for r in rs if r['episode']==1)),'dark',dict(Counter(r['dark_level'] for r in rs if r['episode']==1)))
# op position from cards for ep1
opp=Counter(); oppc=Counter()
for r in codes:
    if r['episode']==1:
        p=(cards[r['id']].get('structure') or {}).get('op_position') or 'unknown'
        opp[p]+=1
        if r['comp']: oppc[p]+=1
print('op_position ep1:',dict(opp),'| comps ep1:',dict(oppc))
