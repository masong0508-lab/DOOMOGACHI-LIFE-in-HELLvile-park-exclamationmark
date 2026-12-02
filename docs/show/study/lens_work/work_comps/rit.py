import json, glob, csv
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
C={}
for f in sorted(glob.glob(B+'shards/shard_*.json')):
    for c in json.load(open(f)): C[c['id']]=c
ids=['g13-02','g13-05','g13-06','g15-07','g15-08','h04-10','h06-01','h06-02','r04-04','r04-05','r04-06']
for i in ids:
    c=C[i]; s=c['structure']; t=c.get('timing') or {}; p=c.get('protagonist') or {}; tn=c.get('tone') or {}
    print('=== %s %s ep%s conf=%s lpm=%s sil=%s'%(i,c['series'].split(' (')[0],c['episode'],c.get('confidence'),t.get('lines_per_min'),t.get('longest_silence_s')))
    for k,b in enumerate(s.get('b_part',[])[-3:]): print(' B..%s'%b)
    print('CLX:',s.get('climax')); print('END:',s.get('ending')); print('WANT:',p.get('want'),'| WHO:',p.get('who'))
    print('SHIFT:',tn.get('shift_technique')); print('SOUND:',(c.get('sound_and_music_notes') or '')[:300]); print()
