import sys, re, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C=collections.Counter
rx_mmss=re.compile(r'(?<![\d:])(\d{1,2}):(\d{2})(?!\d)')
rx_min=re.compile(r'(?:about|around|at|near|roughly|by)\s+(?:the\s+)?(\d{1,2})(?:\s*(?:-|to)\s*(\d{1,2}))?[\s-]*(?:min\b|minutes?\b|minute mark)')
rx_s=re.compile(r'(?:about|around|at|near|roughly)\s+(\d{3,4})\s*s\b')
def midtime(c):
    t=c.get('midpoint') or ''
    m=rx_mmss.search(t)
    if m:
        v=int(m.group(1))*60+int(m.group(2))
        return v,'mmss'
    m=rx_s.search(t)
    if m: return int(m.group(1)),'s'
    m=rx_min.search(t)
    if m:
        a=int(m.group(1)); b=int(m.group(2)) if m.group(2) else a
        return (a+b)/2*60,'min'
    return None,None
rows=[]
for c in cards:
    if c['conf'] not in ('S','T'): continue
    if (c.get('runtime_min') or 0)<21: continue
    v,how=midtime(c)
    if v is None: continue
    rows.append((c,v,how))
print("cards with a time in the midpoint text:", len(rows), "of", sum(1 for c in cards if c['conf'] in ('S','T') and (c.get('runtime_min') or 0)>=21))
print(C(h for _,_,h in rows))
vals=[v for _,v,_ in rows]
print("all:", q(vals))
# the time may refer to something else (title card etc.). keep 360..1080 s as plausible midpoint
ok=[(c,v,h) for c,v,h in rows if 300<=v<=1100]
print("plausible (5:00..18:20):", len(ok), q([v for _,v,_ in ok]))
for ep in (1,2,3):
    e=[v for c,v,_ in ok if c['ep']==ep]
    print(' ep',ep, q(e))
single=[v for c,v,_ in ok if c['code']['ep_shape']=='single_story']
print(' single_story', q(single))
e1s=[v for c,v,_ in ok if c['code']['ep_shape']=='single_story' and c['ep']==1]
print(' single_story ep1', q(e1s))
b=C()
for c,v,_ in ok:
    b[int(v//60)]+=1
print(sorted(b.items()))
print()
for c,v,h in sorted(rows,key=lambda r:r[1]):
    if c['ep']==1:
        print(f"{v:7.0f} {h:5s} {c['series'][:30]:30s} | {c['code']['midpoint_kind']:15s} | {(c.get('midpoint') or '')[:150]}")
