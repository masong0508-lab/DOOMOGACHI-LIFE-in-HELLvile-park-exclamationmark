# Print compact cards for close reading: python3 rd.py id1 id2 ...
import sys; sys.path.insert(0,'.')
from load import *
E={r['id']:r for r in ep1()}; C=cards()
H={}
for l in open('handcodes.txt'):
    if l.startswith('#') or not l.strip(): continue
    p=l.rstrip('\n').split('|'); H[p[0]]=p
W=int(__import__('os').environ.get('W','150'))
def t(s,n):
    s=str(s or '').replace('\n',' ')
    return s if len(s)<=n else s[:n-1]+'~'
for id_ in sys.argv[1:]:
    r=E[id_]; c=C[id_]; s=c['structure']; p=c['protagonist']; av=s.get('avant',{})
    tm=c.get('timing') or {}
    print('## %s %s (%s,%s,comp%s) lpm=%s | %s %s/%s ex=%s ag=%s cl=%s end=%s'%(id_,t(c['series'],30),c['year'],r['confidence'][:3],r['comp'],tm.get('lines_per_min'),r['lead_type'],r['want_kind'],r['want_shown_by'],r['exposition'],r['lead_agency'],r['climax_kind'],r['ending_kind']))
    print(' HC:', '|'.join(H[id_][1:]))
    print(' WHO:',t(p.get('who'),110),'| WANT:',t(p.get('want'),130))
    print(' SHOWN:',t(p.get('how_the_want_is_shown'),180))
    print(' EXPO:',t(c.get('world_rule_exposition'),230))
    if av.get('present'): print(' AV(%ss):'%av.get('length_s'),t(av.get('what_it_does'),130))
    for i,b in enumerate(s.get('a_part',[])): print(' A%d:'%(i+1),t(b,W))
    print(' MID:',t(s.get('midpoint_turn'),120))
    for i,b in enumerate(s.get('b_part',[])): print(' B%d:'%(i+1),t(b,W-40))
    print(' CLX:',t(s.get('climax'),190))
