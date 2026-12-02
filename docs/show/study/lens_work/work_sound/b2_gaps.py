import json,csv
from collections import Counter
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/digest/'
codes={ (r['series'],int(r['episode'])):r for r in csv.DictReader(open(B+'codes.csv'))}
ext=[json.loads(l) for l in open(B+'lens_sound.jsonl')]
timed=[e for e in ext if isinstance(e['timing'].get('lines_per_min'),(int,float))]
print('song_gaps count per timed card:',sorted(Counter(len(e['timing']['song_gaps']) for e in timed).items()))
mid=[]
for e in timed:
    g=e['timing']['song_gaps']
    for x in g:
        if 200<x['start_s']<1150: mid.append((e,x))
print('gaps flagged as songs with start 200-1150 s:',len(mid),'in',len({id(e) for e,x in mid}),'cards')
for e,x in mid[:30]:
    r=codes[(e['series'],e['ep'])]
    print('  %s %s %d start %.0f len %.0f | music:%s | %s'%(r['id'],e['series'].split(' (')[0][:24],e['ep'],x['start_s'],x['length_s'],r['music_story_use'],e['sound'][:150].replace('\n',' ')))
ls=[e['timing']['longest_silence_s'] for e in timed]
print('silence 55-60.0:',sum(1 for v in ls if 55<=v<=60.0),'| 59-60:',sum(1 for v in ls if 59<=v<=60.0),'| >60:',sum(1 for v in ls if v>60))
