import csv, collections, json, glob, statistics, sys, re
sys.path.insert(0,'.')
from notes import R
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
K=list(csv.DictReader(open(B+'digest/codes.csv')))
C={}
for f in sorted(glob.glob(B+'shards/shard_*.json')):
    for c in json.load(open(f)): C[c['id']]=c
EX=[json.loads(l) for l in open(B+'digest/lens_comps.jsonl')]
def g(comp,ep=None): return [r for r in K if r['comp']==comp and (ep is None or r['episode']==ep)]
def cnt(rows,dim): return dict(collections.Counter(v for r in rows for v in set(r[dim].split('|'))).most_common())
print('(a) want_shown_by comps ep1',cnt(g('1','1'),'want_shown_by'),'| rest ep1',cnt(g('0','1'),'want_shown_by'))
nc=[r for r in g('1','1') if r['lead_type']=='newcomer']
print('    newcomer comps ep1 N=%d agency'%len(nc),cnt(nc,'lead_agency'),'want_by',cnt(nc,'want_shown_by'))
ncr=[r for r in g('0','1') if r['lead_type']=='newcomer']
print('    newcomer rest ep1 N=%d agency'%len(ncr),cnt(ncr,'lead_agency'))
# (b) lpm
L=[(C[r['id']]['timing'] or {}).get('lines_per_min') for r in K if r['confidence']=='subtitles' and C[r['id']].get('timing')]
L=[x for x in L if isinstance(x,(int,float))]
print('(b) lpm all subtitle cards n=%d min %.1f; <=10: %d; <=12: %d'%(len(L),min(L),sum(x<=10 for x in L),sum(x<=12 for x in L)))
cl=sorted([((C[r['id']]['timing'] or {}).get('lines_per_min'),r['series'].split(' (')[0],r['episode']) for r in g('1','1') if r['confidence']=='subtitles' and (C[r['id']].get('timing') or {}).get('lines_per_min')])
print('    lowest comps ep1:',cl[:6],' n=%d'%len(cl))
# (c) by my families: avant length, lpm, silence (ep1 subtitle cards of the 23)
fam={r['series']:r['fam'] for r in R}
byf=collections.defaultdict(list)
for c in EX:
    if str(c['episode'])!='1' or c['confidence']!='subtitles': continue
    s=c['series'].split(' (')[0]
    f=fam.get(s) or fam.get(c['series']) or [r['fam'] for r in R if c['series'].startswith(r['series'])][0]
    a=c['structure'].get('avant') or {}; t=c.get('timing') or {}
    byf[f].append((a.get('length_s') if a.get('present') else 0, t.get('lines_per_min'), t.get('longest_silence_s'), t.get('first_dialogue_s')))
for f,v in byf.items():
    def m(i): 
        xs=[x[i] for x in v if isinstance(x[i],(int,float))]; return (len(xs), statistics.median(xs) if xs else None)
    print('(c) fam',f,'n=%d avant(len,median)'%len(v),m(0),'lpm',m(1),'silence',m(2),'first line',m(3))
# (d) ritual comps vs other comps: silence and lpm (subtitle)
def tm(rows):
    S=[(C[r['id']].get('timing') or {}) for r in rows if r['confidence']=='subtitles']
    sil=[t.get('longest_silence_s') for t in S if t.get('longest_silence_s')]; lp=[t.get('lines_per_min') for t in S if t.get('lines_per_min')]
    return 'n=%d silence med %.1f, lpm med %.1f'%(len(sil),statistics.median(sil),statistics.median(lp))
rit=[r for r in g('1') if r['climax_kind']=='ritual_or_cure']; oth=[r for r in g('1') if r['climax_kind']!='ritual_or_cure']
print('(d) ritual comps',tm(rit),'| other comps',tm(oth))
print('    ritual comps ending',cnt(rit,'ending_kind'),'dark',cnt(rit,'dark_level'))
# (e) code proxy family on 68 comps ep1, checked against my reading of 23
def proxy(r):
    sh=set(r['shift'].split('|')); ex=set(r['exposition'].split('|'))
    if r['dark_level']=='none': return 'N'
    if r['first_wrongness'] in ('cold_open','first_third') and sh&{'gag_undercuts_dark','calm_reaction'} and 'withheld' not in ex: return 'B'
    if 'withheld' in ex or r['first_wrongness'] in ('middle','last_third','final_minute') or sh&{'slow_dread_build','wrong_detail_in_cute_frame','mask_slip'}: return 'A'
    return 'S'
mine={}
for r in R: mine[r['series']]=r['fam']
agree=0; tot=0; mis=[]
for r in g('1','1'):
    s=r['series'].split(' (')[0]
    m=[v for k,v in mine.items() if r['series'].startswith(k) or s==k]
    if m:
        tot+=1; mf=m[0][0] if m[0] in ('Aw','Ab') else m[0]
        if proxy(r)==mf: agree+=1
        else: mis.append((s[:20],m[0],proxy(r)))
print('(e) proxy on 68 comps ep1',collections.Counter(proxy(r) for r in g('1','1')),'| rest ep1',collections.Counter(proxy(r) for r in g('0','1')))
print('    agreement with my reading: %d of %d; misses'%(agree,tot),mis)
# (g) ending by my family (deep ep1 codes)
KK={(r['series'],r['episode']):r for r in K}
for f in ['B','Aw','Ab','S']:
    rows=[KK[(c['series'],'1')] for c in EX if str(c['episode'])=='1' and fam.get([r['series'] for r in R if c['series'].startswith(r['series'])][0])==f]
    print('(g) fam',f,'N=%d end'%len(rows),cnt(rows,'ending_kind'),'agency',cnt(rows,'lead_agency'),'expo',cnt(rows,'exposition'))
# (h) names as plot objects: cards in extract whose climax/ending/hook/mid text mentions a name being said, given, erased, called
pat=re.compile(r'\b(name[sd]?|naming|calls? (out )?(her|his) name|shouts? the name)\b',re.I)
hit=[]
for c in EX:
    s=c['structure']; txt=' '.join([str(s.get('climax')),str(s.get('ending')),str(s.get('next_hook')),str(s.get('midpoint_turn')),str((s.get('avant') or {}).get('what_it_does'))])
    if pat.search(txt): hit.append('%s %s'%(c['series'].split(' (')[0][:18],c['episode']))
print('(h) name in avant/mid/climax/ending/hook: %d of %d deep cards:'%(len(hit),len(EX)),hit)
