import sys; sys.path.insert(0,'.')
from xtab import *
import statistics
C=cards()
def fam(r):
    sh=set(r['shift'].split('|')); ex=set(r['exposition'].split('|')); ce=set(r['comedy_engine'].split('|'))
    if r['dark_level']=='none': return 'no_dark'
    comic = bool(sh & {'gag_undercuts_dark','calm_reaction'}) and ce!={'none'}
    early = r['first_wrongness'] in ('cold_open','first_third')
    if early and comic and 'withheld' not in ex: return 'table_comic'
    return 'hidden_or_dread'
def med(xs):
    xs=[x for x in xs if x is not None]
    return (len(xs), round(statistics.median(xs),1) if xs else None)
def timing(rows):
    T=[C[r['id']].get('timing') or {} for r in rows if r['confidence']=='subtitles']
    av=[ (C[r['id']]['structure'].get('avant') or {}).get('length_s') for r in rows if r['confidence']=='subtitles']
    return {'n_subs':len(T),'lpm':med([t.get('lines_per_min') for t in T]),'silence':med([t.get('longest_silence_s') for t in T]),'first_dialogue':med([t.get('first_dialogue_s') for t in T]),'avant_len':med(av),'scenes':med([t.get('scene_count_est') for t in T])}
if __name__=='__main__':
    for g in ['comp1','deep1','rest1']:
        rows=grp(g)
        c=collections.Counter(fam(r) for r in rows)
        print(g, len(rows), dict(c))
    rows=grp('comp1')
    for f in ['table_comic','hidden_or_dread']:
        sub=[r for r in rows if fam(r)==f]
        print('\n==',f,len(sub))
        for d in ['first_wrongness','dark_level','ending_kind','lead_agency','climax_kind','exposition','avant_job','lead_type','c_part_job','want_kind','midpoint_kind']:
            c=collections.Counter()
            for r in sub:
                for v in r[d].split('|'): c[v]+=1
            print('  ',d, dict(c.most_common()))
        print('  timing', timing(sub))
        print('  series:', '; '.join(r['series'].split(' (')[0] for r in sub))
    print('\ncomp1 timing',timing(grp('comp1')))
    print('rest1 timing',timing(grp('rest1')))
    print('deep1 timing',timing(grp('deep1')))
    print('comp all timing',timing(grp('comp')))
    print('rest all timing',timing(grp('rest')))
    print()
    for r in grp('deep1'):
        print(r['series'][:30].ljust(30), fam(r), r['first_wrongness'], r['dark_level'], r['shift'])
