import sys; sys.path.insert(0,'.')
from counts import *
def xt(rows, a, b, title=''):
    A=collections.Counter(); B=collections.Counter(); X=collections.Counter()
    for r in rows:
        for va in r[a].split('|'):
            A[va]+=1
            for vb in r[b].split('|'):
                X[(va,vb)]+=1
        for vb in r[b].split('|'): B[vb]+=1
    bs=[v for v,_ in B.most_common()]
    print('### %s: %s x %s (N=%d)'%(title,a,b,len(rows)))
    print('| %s \\ %s | '%(a,b)+' | '.join(bs)+' | row total |')
    print('|---|'+'---|'*(len(bs)+1))
    for va,n in A.most_common():
        print('| %s | '%va+' | '.join(str(X[(va,vb)]) for vb in bs)+' | %d |'%n)
    print('| col total | '+' | '.join(str(B[vb]) for vb in bs)+' | |')
    print()
if __name__=='__main__':
    xt(grp('comp1'),'first_wrongness','dark_level','comps ep1')
    xt(grp('rest1'),'first_wrongness','dark_level','rest ep1')
    xt(grp('comp1'),'first_wrongness','ending_kind','comps ep1')
    xt(grp('comp1'),'first_wrongness','shift','comps ep1')
    xt(grp('comp'),'dark_level','ending_kind','comps all')
    xt(grp('rest'),'dark_level','ending_kind','rest all')
    xt(grp('comp1'),'dark_level','ending_kind','comps ep1')
