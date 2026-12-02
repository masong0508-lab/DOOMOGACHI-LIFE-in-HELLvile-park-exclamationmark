import sys; sys.path.insert(0,'.')
from load import *
E={(r['series'],r['episode']):r for r in ep1()}
X=extract()
C=cards()
def t(s,n): 
    s=str(s).replace('\n',' ')
    return s if len(s)<=n else s[:n-1]+'~'
lo=int(sys.argv[1]); hi=int(sys.argv[2])
rows=[]
for x in X:
    r=E[(x['series'],str(x['ep']))]
    rows.append((r['id'],x,r))
rows.sort(key=lambda z:z[0])
for id_,x,r in rows[lo:hi]:
    c=C[id_]
    av=c['structure'].get('avant',{})
    p=x['protagonist']
    print('## %s %s | %s %s %s/%s'%(id_,t(x['series'],28),r['lead_type'],r['lead_agency'],r['want_kind'],r['want_shown_by']))
    print('  W:',t(p.get('want'),95),'| O:',t(p.get('obstacle'),95))
    if av.get('present'): print('  AV(%s):'%av.get('length_s'),t(av.get('what_it_does'),150))
    for i,b in enumerate(x['a_part'][:5]): print('  A%d:'%(i+1),t(b,125))
