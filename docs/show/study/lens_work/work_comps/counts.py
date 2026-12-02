import sys; sys.path.insert(0,'.')
from load import *
import collections
K=codes()
def grp(name):
    if name=='comp': return [r for r in K if r['comp']=='1']
    if name=='rest': return [r for r in K if r['comp']=='0']
    if name=='comp1': return [r for r in K if r['comp']=='1' and r['episode']=='1']
    if name=='rest1': return [r for r in K if r['comp']=='0' and r['episode']=='1']
    if name=='deep': return [r for r in K if r['series'] in INNER]
    if name=='deep1': return [r for r in K if r['series'] in INNER and r['episode']=='1']
    if name=='all': return K
    if name=='all1': return [r for r in K if r['episode']=='1']
    if name=='wide1': return [r for r in K if r['comp']=='1' and r['series'] not in INNER and r['episode']=='1']
    if name=='wide': return [r for r in K if r['comp']=='1' and r['series'] not in INNER]
def tab(dim, groups=('comp','rest','comp1','rest1','deep','deep1')):
    G={g:grp(g) for g in groups}
    vals=collections.Counter()
    cnt={g:collections.Counter() for g in groups}
    for g,rows in G.items():
        for r in rows:
            for v in r[dim].split('|'):
                cnt[g][v]+=1; vals[v]+=1
    print('## '+dim)
    print('| code | '+' | '.join('%s (N=%d)'%(g,len(G[g])) for g in groups)+' |')
    print('|---|'+'---|'*len(groups))
    for v,_ in vals.most_common():
        print('| %s | '%v+' | '.join('%d (%d%%)'%(cnt[g][v], round(100*cnt[g][v]/len(G[g]))) for g in groups)+' |')
    print()
if __name__=='__main__':
    for d in sys.argv[1:]:
        tab(d)
