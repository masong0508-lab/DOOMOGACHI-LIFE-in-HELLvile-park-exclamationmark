import json, sys, collections
sys.path.insert(0,'.')
from notes import R
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
EX=[json.loads(l) for l in open(B+'digest/lens_comps.jsonl')]
ep1={}
for c in EX:
    if str(c['episode'])=='1':
        for r in R:
            if c['series'].startswith(r['series']): ep1[r['series']]=c
# want first visible (my reading): beat where the lead's want is first visible
WANT={'Squid Girl':'AV','Puella Magi Madoka Magica':'A1','School-Live!':'AV','Higurashi: When They Cry':'A1','Made in Abyss':'AV','Zombie Land Saga':'A3','Dorohedoro':'A3','Wonder Egg Priority':'A1','Toilet-Bound Hanako-kun':'A1','Kemono Friends':'A2','Shadows House':'A1','Tamagotchi!':'A4','Kirby: Right Back at Ya!':'none','From the New World':'A4','Dropkick on My Devil!':'AV','Mieruko-chan':'AV','Princess Tutu':'A1','Humanity Has Declined':'A1','Shiki':'A5','Another':'A5','Hell Teacher Nube':'A3','The Promised Neverland':'A1','Summer Time Rendering':'AV'}
def mmss(s): return '%d:%02d'%(int(s)//60,int(s)%60)
def est(c,beat):
    if beat in ('-','none'): return '-'
    t=c.get('timing') or {}; s=c['structure']
    if c['confidence']!='subtitles' or not t: return beat+' (synopsis, no timing)'
    gaps=t.get('song_gaps') or []
    op=[g for g in gaps if g.get('start_s') is not None and g['start_s']<420]
    ed=[g for g in gaps if g.get('start_s') and g['start_s']>1000]
    av=(s.get('avant') or {})
    if beat=='AV':
        end=op[0]['start_s'] if op else (av.get('length_s') or 0)
        return 'cold open (0:00-%s)'%mmss(end) if end else 'cold open'
    op_end=(op[0]['start_s']+op[0]['length_s']) if op else (av.get('length_s') or t.get('first_dialogue_s') or 0)
    ed_start=ed[-1]['start_s'] if ed else (t.get('last_dialogue_s') or 1324)
    seq=['A%d'%(i+1) for i in range(len(s.get('a_part',[])))]+['MID']+['B%d'%(i+1) for i in range(len(s.get('b_part',[])))]
    b='B%d'%len(s.get('b_part',[])) if beat=='CLX' else beat
    i=seq.index(b)+1; N=len(seq)
    f=(i-0.5)/N
    return '%s (%s third, by beat order)'%(beat,'first' if f<1/3 else 'middle' if f<2/3 else 'last')
rows=[]
for r in R:
    c=ep1[r['series']]
    rows.append('| %s (%s, ep 1, %s) | %s | %s | %s | %s | %s | %s | %s | %s | %s |'%(r['series'],c['year'],{'subtitles':'S','synopsis':'Y'}[c['confidence']],r['surface'],r['truth'],est(c,r['fw']),est(c,r['hz']),r['who'],r['want'],r['shape'],r['ends'],r['fam']))
hdr='| Comp | Surface | Truth | First wrong signal (beat; cold open measured) | First real horror | Who knows the secret | What the lead wants | Episode 1 in one line | How it ends | Family |\n|---|---|---|---|---|---|---|---|---|---|'
open('comp_table.md','w').write(hdr+'\n'+'\n'.join(rows)+'\n')
print(hdr); print('\n'.join(rows[:4])); print('...')
for r in rows[4:]: print(r.split('|')[1][:30],'|',r.split('|')[4],'|',r.split('|')[5])
w=collections.Counter(WANT.values()); print('want first visible:',dict(w))
print('want visible by A2 (AV,A1,A2): %d of %d'%(sum(WANT[k] in ('AV','A1','A2') for k in WANT),len(WANT)))
