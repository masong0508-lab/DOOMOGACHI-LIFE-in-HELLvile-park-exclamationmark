# Count tables for the drive lens (episode 1 base). Prints markdown.
import sys; sys.path.insert(0,'.')
from load import *
from collections import Counter, defaultdict
E=ep1()
N=len(E)
def M(r,k): return multi(r,k)
def one(rows,k,title,multi_=False,cols=None):
    c=Counter()
    for r in rows:
        for v in (M(r,k) if multi_ else [r[k]]): c[v]+=1
    return c
def table(title, groups, k, multi_=False, order=None):
    # groups: list of (label, rows)
    cs=[(lab,rows,one(rows,k,'',multi_)) for lab,rows in groups]
    keys=order or [v for v,_ in Counter({v:n for _,_,c in cs for v,n in c.items()}).most_common()]
    allk=Counter()
    for _,_,c in cs: allk.update(c)
    keys=[v for v,_ in allk.most_common()] if not order else order
    out=['**%s**'%title,'','| code | '+' | '.join('%s (N=%d)'%(lab,len(rows)) for lab,rows,_ in cs)+' |','|---|'+'---|'*len(cs)]
    for v in keys:
        out.append('| %s | '%v+' | '.join('%d (%d%%)'%(c[v],round(100*c[v]/len(rows))) if len(rows) else '0' for lab,rows,c in cs)+' |')
    return '\n'.join(out)+'\n'
def xtab(title, rows, a, b, multi_b=False, rowkeys=None):
    t=defaultdict(Counter); ta=Counter()
    for r in rows:
        ta[r[a]]+=1
        for y in (M(r,b) if multi_b else [r[b]]): t[r[a]][y]+=1
    cols=Counter()
    for x in t: cols.update(t[x])
    cols=[c for c,_ in cols.most_common()]
    keys=rowkeys or [x for x,_ in ta.most_common()]
    out=['**%s**'%title,'','| %s \\ %s | n | '%(a,b)+' | '.join(cols)+' |','|---|---|'+'---|'*len(cols)]
    for x in keys:
        out.append('| %s | %d | '%(x,ta[x])+' | '.join(str(t[x][c]) for c in cols)+' |')
    out.append('| all | %d | '%len(rows)+' | '.join(str(sum(t[x][c] for x in t)) for c in cols)+' |')
    return '\n'.join(out)+'\n'
comps=[r for r in E if r['comp']=='1']
sub=[r for r in E if r['confidence']!='synopsis']
newc=[r for r in E if r['lead_type']=='newcomer']
rest=[r for r in E if r['lead_type']!='newcomer']
restsingle=[r for r in E if r['lead_type'] not in ('newcomer','ensemble')]
P=print
P('Bases: ep1 all N=%d; ep1 on subtitles N=%d; ep1 comps N=%d; ep1 newcomer N=%d\n'%(N,len(sub),len(comps),len(newc)))
P(table('want_kind, episode 1',[('ep1 all',E),('ep1 comps',comps),('ep1 subtitles',sub)],'want_kind'))
P(table('want_shown_by, episode 1',[('ep1 all',E),('ep1 comps',comps),('ep1 subtitles',sub)],'want_shown_by'))
P(table('lead_type, episode 1',[('ep1 all',E),('ep1 comps',comps),('ep1 subtitles',sub)],'lead_type'))
P(table('exposition (multi), episode 1',[('ep1 all',E),('ep1 comps',comps),('ep1 subtitles',sub)],'exposition',True))
P(table('lead_agency, episode 1',[('ep1 all',E),('ep1 comps',comps),('ep1 subtitles',sub)],'lead_agency'))
P(table('Newcomer leads vs the rest: want_kind',[('newcomer',newc),('all other leads',rest),('other single leads (no ensemble)',restsingle)],'want_kind'))
P(table('Newcomer leads vs the rest: want_shown_by',[('newcomer',newc),('all other leads',rest),('other single leads',restsingle)],'want_shown_by'))
P(table('Newcomer leads vs the rest: exposition (multi)',[('newcomer',newc),('all other leads',rest),('other single leads',restsingle)],'exposition',True))
P(table('Newcomer leads vs the rest: lead_agency',[('newcomer',newc),('all other leads',rest),('other single leads',restsingle)],'lead_agency'))
P(table('Newcomer leads vs the rest: ending_kind',[('newcomer',newc),('all other leads',rest),('other single leads',restsingle)],'ending_kind'))
P(xtab('want_kind x want_shown_by (ep1 all)',E,'want_kind','want_shown_by'))
P(xtab('lead_type x want_kind (ep1 all)',E,'lead_type','want_kind'))
P(xtab('lead_type x want_shown_by (ep1 all)',E,'lead_type','want_shown_by'))
P(xtab('lead_type x exposition (multi; ep1 all)',E,'lead_type','exposition',True))
P(xtab('lead_type x lead_agency (ep1 all)',E,'lead_type','lead_agency'))
P(xtab('ending_kind x lead_agency (ep1 all)',E,'ending_kind','lead_agency'))
P(xtab('climax_kind x lead_agency (ep1 all)',E,'climax_kind','lead_agency'))
P(xtab('want_kind x lead_agency (ep1 all)',E,'want_kind','lead_agency'))
P(xtab('want_shown_by x lead_agency (ep1 all)',E,'want_shown_by','lead_agency'))
P(xtab('lead_type x lead_agency (ep1 comps)',comps,'lead_type','lead_agency'))
P(xtab('lead_type x want_shown_by (ep1 comps)',comps,'lead_type','want_shown_by'))
