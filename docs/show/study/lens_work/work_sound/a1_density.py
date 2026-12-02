import sys,re
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
from collections import Counter, defaultdict
codes=load_codes(); cards=load_cards(); ext=load_extract()
rows=[]
for r,e in zip(codes,ext):
    c=cards[r['id']]
    t=c.get('timing') or {}
    d=dict(r); d['t']=t; d['tags']=[x.lower() for x in (c.get('genre_tags') or [])]
    d['lpm']=t.get('lines_per_min'); d['sil']=t.get('longest_silence_s'); d['first']=t.get('first_dialogue_s')
    d['n_lines']=t.get('n_lines'); d['scenes']=t.get('scene_count_est'); d['last']=t.get('last_dialogue_s')
    d['card']=c
    rows.append(d)
timed=[d for d in rows if isinstance(d['lpm'],(int,float))]
print('cards',len(rows),'with lpm',len(timed),'with sil',sum(1 for d in rows if isinstance(d['sil'],(int,float))),'with n_lines',sum(1 for d in rows if isinstance(d['n_lines'],(int,float)) and d['n_lines']))
print('conf of timed:',Counter(d['confidence'] for d in timed))
def tab(title, keyf, base=timed, field='lpm', order=None, minn=1):
    g=defaultdict(list)
    for d in base:
        ks=keyf(d)
        if ks is None: continue
        if not isinstance(ks,(list,tuple,set)): ks=[ks]
        for k in ks:
            if isinstance(d[field],(int,float)): g[k].append(d[field])
    print('\n##',title,'| field',field,'| base n=%d'%len(base))
    keys=order or sorted(g,key=lambda k:-len(g[k]))
    for k in keys:
        if k in g and len(g[k])>=minn:
            print('  %-32s %s'%(k,fmt(q(g[k]))))
FAM=[('comedy / slice of life', r"slice|comedy|gag|school|daily|iyashikei|parody"),
     ('horror / dark / thriller', r"horror|dark|thriller|psycholog|mystery|gore|suspense"),
     ('action / adventure', r"action|adventure|shonen|battle|mecha|fantasy")]
def fams(d):
    s=' '.join(d['tags'])
    return [n for n,rx in FAM if re.search(rx,s)]
def fam_excl(d):
    f=fams(d)
    c='comedy / slice of life' in f; h='horror / dark / thriller' in f; a='action / adventure' in f
    if c and h: return 'comedy+dark (both tags)'
    if c and not h and not a: return 'comedy only'
    if c and a and not h: return 'comedy+action'
    if h and not c: return 'dark, no comedy tag'
    if a and not c and not h: return 'action only'
    return 'no family'
for field in ('lpm','sil'):
    tab('ALL',lambda d:'all',field=field)
    tab('by episode',lambda d:d['episode'],field=field,order=[1,2,3])
    tab('by family (overlapping, digest regex)',fams,field=field)
    tab('by family (exclusive split)',fam_excl,field=field)
    tab('by ep_shape',lambda d:d['ep_shape'],field=field)
    tab('by comp',lambda d:'comp' if d['comp'] else 'not comp',field=field)
    tab('comp ep1',lambda d:('comp ep1' if d['comp'] else 'other ep1') if d['episode']==1 else None,field=field)
    tab('by dark_level',lambda d:d['dark_level'],field=field,order=['none','hint','threat','death_or_gore'])
    tab('by decade',lambda d:str((int(d['year'])//10)*10)+'s' if d['year'] else None,field=field,order=['1980s','1990s','2000s','2010s','2020s'])
    tab('by climax_kind',lambda d:d['climax_kind'],field=field)
    tab('by lead_type (ep1 only)',lambda d:d['lead_type'] if d['episode']==1 else None,field=field)
    tab('by comedy engine',lambda d:d['comedy_engine'].split('|'),field=field)
    tab('by music_story_use',lambda d:d['music_story_use'].split('|'),field=field)
    tab('by ending_kind',lambda d:d['ending_kind'],field=field)
    tab('by avant_job (ep1)',lambda d:d['avant_job'] if d['episode']==1 else None,field=field)
