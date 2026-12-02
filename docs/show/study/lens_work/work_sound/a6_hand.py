import sys,re
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
from handcodes import *
from collections import Counter, defaultdict
codes=load_codes(); cards=load_cards()
ids={r['id']:r for r in codes}
def nm(k): return '%s %d'%(ids[k]['series'].split(' (')[0],ids[k]['episode'])
N=len(codes)
notes={r['id']:(cards[r['id']].get('sound_and_music_notes') or '').strip() for r in codes}
empty=[k for k,v in notes.items() if not v]
print('cards',N,'| empty sound note',len(empty),'| non-empty',N-len(empty))
print('usable (any tag):',len(USABLE),'of',N,'| of non-empty',N-len(empty))
tagc=Counter()
for k,v in USABLE.items():
    for t in set(v): tagc[t]+=1
for t,lab in (('S','places a long quiet stretch in a scene'),('M','music inside the story'),('Q','what the score does'),('H','song handover'),('A','world sound named'),('V','voice as a sound device'),('E','eyecatch / card / break'),('K','rests on memory')):
    print('  %s %-40s %3d'%(t,lab,tagc[t]))
core=[k for k,v in USABLE.items() if set(v)&set('MQ')]
print('notes that say something about music or score inside the story (M or Q):',len(core),'of',N)
qonly=[k for k,v in USABLE.items() if 'Q' in v]
print('  Q notes:',len(qonly),'| of which marked memory/knowledge:',sum(1 for k in qonly if 'K' in USABLE[k]))
print('  Q list:',', '.join(nm(k) for k in qonly))
print('usable by confidence:',Counter(ids[k]['confidence'] for k in USABLE))
print('usable ep1:',sum(1 for k in USABLE if ids[k]['episode']==1),'of 162 | comps:',sum(1 for k in USABLE if ids[k]['comp']),'of 203 | comps ep1:',sum(1 for k in USABLE if ids[k]['comp'] and ids[k]['episode']==1),'of 68')
print('series with at least one usable note:',len(set(ids[k]['series'] for k in USABLE)),'of',len(set(r['series'] for r in codes)))

print('\n=== placed long wordless stretches ===')
print('stretches',len(SILENCES),'in',len(set(s[0] for s in SILENCES)),'cards,',len(set(ids[s[0]]['series'] for s in SILENCES)),'series')
kc=Counter(s[3] for s in SILENCES); cc=defaultdict(set)
for s in SILENCES: cc[s[3]].add(s[0])
for k,v in kc.most_common():
    secs=[s[1] for s in SILENCES if s[3]==k]
    print('  %-10s stretches %2d cards %2d  length %s'%(k,v,len(cc[k]),fmt(q(secs))))
    print('       ',', '.join('%s (%ds)'%(nm(s[0]),s[1]) for s in SILENCES if s[3]==k))
# position
pos=Counter(); posk=defaultdict(Counter)
for sid,sec,start,kind,lab in SILENCES:
    if start is None: continue
    T=cards[sid].get('timing') or {}
    last=T.get('last_dialogue_s') or 1440
    # story end = ED start if exists
    gaps=[g for g in (T.get('song_gaps') or [])]
    ed=[g for g in gaps if g['start_s']>last*0.75 and 55<=g['length_s']<=200]
    end=ed[-1]['start_s'] if ed else last
    f=start/end if end else 0
    b='cold open / first 15%' if f<0.15 else 'first half (15-50%)' if f<0.5 else 'second half (50-80%)' if f<0.8 else 'last fifth (80%+)'
    pos[b]+=1; posk[b][kind]+=1
print('position of the',sum(pos.values()),'stretches with a known start:')
for b in ['cold open / first 15%','first half (15-50%)','second half (50-80%)','last fifth (80%+)']:
    print('  %-24s %2d  %s'%(b,pos[b],dict(posk[b])))
# cards coded comps in SILENCES
print('comps cards among placed:',len(set(s[0] for s in SILENCES if ids[s[0]]['comp'])))
# dark-level split of kinds
dk=defaultdict(Counter)
for s in SILENCES: dk[ids[s[0]]['dark_level']][s[3]]+=1
for d in ['none','hint','threat','death_or_gore']: print('  dark=%-14s %s'%(d,dict(dk[d])))

print('\n=== handover to the ending song ===')
hc=Counter(ED_HANDOVER.values())
print('cards with a described handover:',len(ED_HANDOVER))
for k,v in hc.most_common(): print('  %-20s %2d  %s'%(k,v,', '.join(nm(i) for i,x in ED_HANDOVER.items() if x==k)))
# by ending_kind
ek=defaultdict(Counter)
for i,x in ED_HANDOVER.items(): ek[x][ids[i]['ending_kind']]+=1
for k in ek: print('   ',k,dict(ek[k]))
dkk=defaultdict(Counter)
for i,x in ED_HANDOVER.items(): dkk[x][ids[i]['dark_level']]+=1
for k in dkk: print('   dark',k,dict(dkk[k]))

print('\n=== how the ep1 cold open ends ===')
ep1av=[r for r in codes if r['episode']==1 and ((cards[r['id']].get('structure') or {}).get('avant') or {}).get('present')]
print('ep1 cards with a cold open:',len(ep1av),'| last beat named:',len(AVANT_END))
ac=Counter(AVANT_END.values())
for k,v in ac.most_common(): print('  %-6s %2d'%(k,v))
print('  comps:',Counter(v for k,v in AVANT_END.items() if ids[k]['comp']))
for k in ('LINE','EVENT','CARD'):
    print('   ',k,':',', '.join(nm(i).rsplit(' ',1)[0] for i,x in AVANT_END.items() if x==k))

print('\n=== break position ===')
v=list(BREAK_AT.values())
print('cards with a break time:',len(v),fmt(q(v)),'| as min:sec median',divmod(int(q(v)['med']),60))
print('  in 9:00-13:59 :',sum(1 for x in v if 540<=x<840),'| in 10:00-12:59:',sum(1 for x in v if 600<=x<780))
# how many cards mention an eyecatch at all
def alltext(c):
    import json
    return json.dumps(c,ensure_ascii=False).lower()
ey=[r for r in codes if re.search(r'eyecatch|eye-catch',alltext(cards[r['id']]))]
print('cards whose text mentions an eyecatch:',len(ey),'of',N,'| series',len(set(r['series'] for r in ey)))
bump=[r for r in codes if re.search(r'bumper|commercial break|intermission',alltext(cards[r['id']]))]
print('cards mentioning a bumper, commercial break or intermission:',len(bump),[ '%s %d'%(r['series'].split(' (')[0],r['episode']) for r in bump])
