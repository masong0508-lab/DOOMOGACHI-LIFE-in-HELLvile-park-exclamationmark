import json,csv,re,sys
from collections import Counter
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
codes={(r['series'],int(r['episode'])):r for r in csv.DictReader(open(B+'digest/codes.csv'))}
ext=[json.loads(l) for l in open(B+'digest/lens_sound.jsonl')]
K={'quiet':r'silen|quiet|wordless|no music|without music|music (stops|drops|cuts|falls|dies)|(score|music|sound) (stops|drops|cuts|falls|dies)|dead air|hush|mute',
   'tune':r'\bhum|\bsings?\b|sung|singing|insert song|whistl|chant|lullaby|music[- ]box|piano|guitar|radio|jingle|karaoke|\bband\b|choir|anthem|melody|\btune|theme',
   'sfx':r'sting|sound effect|sfx|thud|\bbang|\bbell|chime|knock|footstep|cicada|\brain\b|clock|tick|siren|gunshot|scream|crash|ambient|ambience',
   'hand':r'(cut|cuts|smash|hard cut|straight) (in)?to (the )?(opening|op\b|ending|ed\b|title|credits)|over the (ending|last|final|closing)|into the (opening|ending|title)|pre-?lap|first beat|bleeds|lands on the',
   'eye':r'eye-?catch|bumper|intermission|title card|commercial|part [ab]\b|\bchapter|card'}
rows=[]
for e in ext:
    r=codes[(e['series'],e['ep'])]; s=e['sound'] or ''
    hit={k for k,rx in K.items() if re.search(rx,s,re.I)}
    rows.append((r,e,s,hit))
use=[x for x in rows if x[3]-{'eye'} or ('eye' in x[3] and re.search(r'eye-?catch|bumper|intermission',x[2],re.I))]
print('notes:',len(rows),'| empty:',sum(1 for x in rows if not x[2].strip()),'| keyword-usable:',len(use))
print(' usable by conf',Counter(x[0]['confidence'] for x in use),'| ep1',sum(1 for x in use if x[1]['ep']==1),'| comps',sum(1 for x in use if x[0]['comp']=='1'),'| comps ep1',sum(1 for x in use if x[0]['comp']=='1' and x[1]['ep']==1))
print(' per key:',{k:sum(1 for x in rows if k in x[3]) for k in K})
cant=[x for x in rows if re.search(r'cannot|can\'t|no audio|only have text|not audible|do not (know|have)|unknown|not (stated|described|confirm)',x[2],re.I)]
print(' notes that say the source cannot show audio:',len(cant),'of',len(rows))
sys.path.insert(0,'.')
try:
    import handcodes; print(' previous attempt USABLE size:',len(handcodes.USABLE))
except Exception as ex: print('handcodes err',ex)
json.dump({x[0]['id']:sorted(x[3]) for x in use},open('b3_usable.json','w'))
mode=sys.argv[1] if len(sys.argv)>1 else ''
if mode:
    ids=set(sys.argv[2].split(','))
    for r,e,s,h in rows:
        if r['id'] in ids:
            print('\n[%s] %s %d (%s, %s) lpm %s sil %s first %s | %s'%(r['id'],e['series'].split(' (')[0],e['ep'],e['year'],r['confidence'][0],e['timing'].get('lines_per_min'),e['timing'].get('longest_silence_s'),e['timing'].get('first_dialogue_s'),r['music_story_use']))
            print('  SOUND:',s)
            if mode=='full': print('  SHIFT:',e['shift'][:300]); print('  END:',e['ending'][:250])
