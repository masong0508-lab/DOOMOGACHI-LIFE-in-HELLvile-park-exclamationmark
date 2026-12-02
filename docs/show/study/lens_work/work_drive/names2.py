import sys,re,json; sys.path.insert(0,'.')
from load import *
from collections import Counter
E={(r['series'],r['episode']):r for r in ep1()}
X=extract()
C=cards()
H={}
for l in open('handcodes.txt'):
    if l.startswith('#') or not l.strip(): continue
    p=l.rstrip('\n').split('|'); H[p[0]]=p
# lowercase vocabulary over all cards (all episodes)
low=Counter()
for c in C.values():
    s=json.dumps(c,ensure_ascii=False)
    for w in re.findall(r"\b[a-z][a-z'-]+\b", s): low[w]+=1
ROLES='mother father sister brother teacher boss chief priest doctor policeman cop officer manager captain guide witch stranger grandfather grandmother aunt uncle rival producer director principal client passenger detective writer hunter mascot sage narrator host maid butler landlady coach curator editor nurse driver king queen mayor assistant aide innkeeper assassin bully leader president commander handler professor scientist collector monk medium shopkeeper waiter robot cat dog bird wolf baby child kid girl boy woman man friend classmate coworker colleague neighbour neighbor ghost spirit demon monster creature yokai'.split()
def names(x):
    txt=' '.join(x['a_part']+x['b_part']+[x['climax']])
    nm=Counter()
    for w in re.findall(r"\b[A-Z][A-Za-z]+(?:-[A-Za-z]+)?\b", txt):
        if low[w.lower()]>=3: continue
        nm[w]+=1
    roles=Counter()
    for m in re.finditer(r"\b(?:the|a|an|his|her|their|its|one|another|that|this)\s+(?:[a-z-]+\s+){0,3}?(%s)\b(?!s)"%'|'.join(ROLES), txt.lower()):
        roles[m.group(1)]+=1
    return nm,roles
rows=[]
for x in X:
    r=E[(x['series'],str(x['ep']))]
    rows.append((r['id'],x,r))
rows.sort()
lo=int(sys.argv[1]); hi=int(sys.argv[2])
for id_,x,r in rows[lo:hi]:
    nm,ro=names(x)
    print('%s %-18s m=%-2s | %s || %s'%(id_,x['series'][:18],H[id_][4],' '.join(sorted(nm)),' '.join(sorted(ro))))
