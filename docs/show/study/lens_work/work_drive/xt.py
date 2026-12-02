import sys; sys.path.insert(0,'.')
from load import *
from collections import Counter, defaultdict
def xtab(rows, a, b, multi_b=False, multi_a=False):
    t=defaultdict(Counter); ta=Counter()
    for r in rows:
        As = multi(r,a) if multi_a else [r[a]]
        Bs = multi(r,b) if multi_b else [r[b]]
        for x in As:
            ta[x]+=1
            for y in Bs:
                t[x][y]+=1
    return t, ta
def show(rows,a,b,multi_b=False,multi_a=False,title=''):
    t,ta=xtab(rows,a,b,multi_b,multi_a)
    cols=Counter()
    for x in t:
        for y in t[x]: cols[y]+=t[x][y]
    cols=[c for c,_ in cols.most_common()]
    print('\n##',title or f'{a} x {b}', 'N=',len(rows))
    print('|'+a+'|n|'+'|'.join(cols)+'|')
    for x,n in ta.most_common():
        print('|'+x+'|'+str(n)+'|'+'|'.join(str(t[x][c]) for c in cols)+'|')
    print('|TOTAL|'+str(len(rows))+'|'+'|'.join(str(sum(t[x][c] for x in t)) for c in cols)+'|')
if __name__=='__main__':
    E=ep1()
    show(E,'lead_type','want_kind')
    show(E,'lead_type','want_shown_by')
    show(E,'lead_type','exposition',multi_b=True)
    show(E,'lead_type','lead_agency')
    show(E,'ending_kind','lead_agency')
    show(E,'climax_kind','lead_agency')
    show(E,'want_kind','lead_agency')
    show(E,'want_kind','want_shown_by')
    show(E,'lead_type','ending_kind')
    show(E,'lead_type','climax_kind')
    show(E,'lead_type','dark_level')
    show(E,'lead_type','avant_job')
