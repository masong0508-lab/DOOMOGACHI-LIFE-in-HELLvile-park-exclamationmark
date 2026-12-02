import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter

def base(name, cs):
    print(f"\n=== {name}: N={len(cs)}")

for ep in (1,2,3):
    cs=[c for c in cards if c['ep']==ep]
    known=[c for c in cs if isinstance(c['avant'].get('present'), bool)]
    pres=[c for c in known if c['avant']['present']]
    print(f"ep{ep}: cards {len(cs)}, avant known {len(known)}, present {len(pres)}, absent {len(known)-len(pres)}; present type counts:", C(type(c['avant'].get('present')).__name__ for c in cs))
    print("   length:", q(num(c['avant'].get('length_s')) for c in pres))
    # subtitle only
    sub=[c for c in cs if c['conf'] in ('S','T')]
    knownS=[c for c in sub if isinstance(c['avant'].get('present'), bool)]
    presS=[c for c in knownS if c['avant']['present']]
    print(f"   subtitle-grounded: cards {len(sub)}, known {len(knownS)}, present {len(presS)}")
    print("   length (S only):", q(num(c['avant'].get('length_s')) for c in presS))
    comp=[c for c in cs if c['code']['comp']==1]
    knownC=[c for c in comp if isinstance(c['avant'].get('present'), bool)]
    presC=[c for c in knownC if c['avant']['present']]
    print(f"   comps: cards {len(comp)}, known {len(knownC)}, present {len(presC)}")
    print("   length (comps):", q(num(c['avant'].get('length_s')) for c in presC))
    print("   op position:", C(c['op'] for c in cs))
    print("   op position (S only):", C(c['op'] for c in sub))
    print("   avant_job:", C(c['code']['avant_job'] for c in cs).most_common())

# consistency check: avant.present vs avant_job code
print("\nCross-check avant.present vs avant_job (ep1)")
cs=[c for c in cards if c['ep']==1]
x=C((str(c['avant'].get('present')), c['code']['avant_job']) for c in cs)
for k,v in sorted(x.items()): print("  ",k,v)
print("\nCross-check avant.present vs op (ep1)")
x=C((str(c['avant'].get('present')), c['op']) for c in cs)
for k,v in sorted(x.items()): print("  ",k,v)
