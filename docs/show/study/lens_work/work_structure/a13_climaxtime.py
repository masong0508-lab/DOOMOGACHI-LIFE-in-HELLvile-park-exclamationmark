import sys, re, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
rx_mmss=re.compile(r'(?<![\d:])(\d{1,2}):(\d{2})(?!\d)')
rx_s=re.compile(r'(?:about|around|at|near|roughly|from)\s+(\d{3,4})\s*s\b')
rx_min=re.compile(r'(?:about|around|at|near|roughly|by)\s+(?:the\s+)?(\d{1,2})[\s-]*(?:min\b|minutes?\b|minute mark)')
def t(text):
    m=rx_mmss.search(text or '')
    if m: return int(m.group(1))*60+int(m.group(2))
    m=rx_s.search(text or '')
    if m: return int(m.group(1))
    m=rx_min.search(text or '')
    if m: return int(m.group(1))*60
    return None
for field in ('climax','ending'):
    rows=[]
    for c in cards:
        if c['conf'] not in ('S','T') or (c.get('runtime_min') or 0)<21: continue
        v=t(c.get(field))
        if v is None or v<600: continue
        op,ed=songs(c)
        rows.append((v,c, ed['start_s'] if ed else None))
    print(field, "cards with a time:", len(rows), q([v for v,_,_ in rows]))
    for v,c,e in sorted(rows, key=lambda r:r[0]):
        print(f"   {v:5.0f} (ED at {e}) {c['series'][:30]:30s} ep{c['ep']} [{c['code']['climax_kind']}] {(c.get(field) or '')[:120]}")
