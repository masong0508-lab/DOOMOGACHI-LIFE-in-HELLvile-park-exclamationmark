import sys, collections
sys.path.insert(0,'.')
from load import *
from reading_codes import R
cards, codes = load()
C=collections.Counter
byid={c['code']['id']:c for c in cards}
miss=[k for k in R if k not in byid]
print("coded:", len(R), "missing ids:", miss)
rows=[]
for k,(u,j,h,l) in R.items():
    c=byid[k]
    assert c['ep']==1 and c['avant'].get('present') is True, k
    rows.append(dict(id=k, c=c, units=u, jobs=j, handoff=h, lead=l, length=num(c['avant'].get('length_s')), comp=c['code']['comp'], job=c['code']['avant_job']))
N=len(rows)
print("N coded:", N, " of ep1 cold opens present:", sum(1 for c in cards if c['ep']==1 and c['avant'].get('present') is True))
print("with length:", sum(1 for r in rows if r['length'] is not None))
print("\nunits:", sorted(C(r['units'] for r in rows).items()))
print("jobs:", sorted(C(r['jobs'] for r in rows).items()))
print("handoff:", C(r['handoff'] for r in rows).most_common())
print("lead:", C(r['lead'] for r in rows).most_common())
print("\n-- by length band (cards with a length)")
def band(x): return '<=60' if x<=60 else '61-120' if x<=120 else '121-180' if x<=180 else '>180'
for b in ('<=60','61-120','121-180','>180'):
    rs=[r for r in rows if r['length'] is not None and band(r['length'])==b]
    print(f"  {b:8s} n={len(rs):2d} units {sorted(C(r['units'] for r in rs).items())} jobs {sorted(C(r['jobs'] for r in rs).items())} handoff {C(r['handoff'] for r in rs).most_common()}")
rs=[r for r in rows if r['length'] is not None and r['length']<=120]
print("  <=120 s: n=%d; one job: %d; two: %d; three+: %d; one unit: %d; two: %d; three+: %d" % (len(rs), sum(r['jobs']==1 for r in rs), sum(r['jobs']==2 for r in rs), sum(r['jobs']>=3 for r in rs), sum(r['units']==1 for r in rs), sum(r['units']==2 for r in rs), sum(r['units']>=3 for r in rs)))
rs=[r for r in rows if r['length'] is not None and 80<=r['length']<=120]
print("  80..120 s: n=%d; one job: %d; two: %d; three+: %d; units1 %d units2 %d units3 %d" % (len(rs), sum(r['jobs']==1 for r in rs), sum(r['jobs']==2 for r in rs), sum(r['jobs']>=3 for r in rs), sum(r['units']==1 for r in rs), sum(r['units']==2 for r in rs), sum(r['units']>=3 for r in rs)))
print("\n-- length by jobs")
for j in (1,2,3):
    print("  jobs",j, q([r['length'] for r in rows if r['jobs']==j]), [byid[r['id']]['series'][:18] for r in rows if r['jobs']==j][:0])
print("  three-job cold opens:", [(byid[r['id']]['series'][:22], r['length']) for r in rows if r['jobs']>=3])
print("  three-unit cold opens:", [(byid[r['id']]['series'][:22], r['length']) for r in rows if r['units']>=3])
print("\n-- length by lead present")
for l in ('Y','N','u'):
    rs=[r for r in rows if r['lead']==l]
    print("  lead",l, len(rs), q([r['length'] for r in rs]), C(r['handoff'] for r in rs).most_common())
print("  lead-absent list:", [(byid[r['id']]['series'][:22], r['length'], r['handoff']) for r in rows if r['lead']=='N'])
print("\n-- handoff: comps vs others")
for cp in (1,0):
    rs=[r for r in rows if r['comp']==cp]
    print("  comp",cp, len(rs), C(r['handoff'] for r in rs).most_common())
print("\n-- handoff by length (median)")
for h,_ in C(r['handoff'] for r in rows).most_common():
    print(f"  {h:10s}", q([r['length'] for r in rows if r['handoff']==h]))
print("\n-- handoff x study avant_job")
x=C((r['handoff'], r['job']) for r in rows)
for k,v in sorted(x.items()): print("  ",k,v)
# handoff by dark level
print("\n-- handoff by dark level (ep1)")
x=collections.defaultdict(C)
for r in rows: x[r['c']['code']['dark_level']][r['handoff']]+=1
for k,v in x.items(): print("  ",k, sum(v.values()), v.most_common())
