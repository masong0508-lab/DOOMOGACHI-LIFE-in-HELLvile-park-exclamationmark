import sys
sys.path.insert(0,'.')
from load import *
cards, codes = load()
def brief(c):
    k=c['code']; t=c.get('timing') or {}; a=c['avant']
    op,ed=songs(c)
    print(f"## {c['series'][:38]} | ep{c['ep']} | {c['conf']} | comp={k['comp']} | rel={k['relation_to_ep1']} | shape={k['ep_shape']}")
    print(f"   AVANT len={a.get('length_s')} job={k['avant_job']} OP={c['op']} gap={(op or {}).get('start_s')}: {a.get('what_it_does')}")
    print(f"   MID[{k['midpoint_kind']}] CLIMAX[{k['climax_kind']}/{k['lead_agency']}] END[{k['ending_kind']}]: {c.get('ending')}")
    print(f"   C-PART[{k['c_part_job']}]: {c.get('c_part')}")
    print()
sel=sys.argv[1]; lo=int(sys.argv[2]); hi=int(sys.argv[3])
if sel=='comp23': cs=[c for c in cards if c['ep']>1 and c['code']['comp']==1]
elif sel=='non23': cs=[c for c in cards if c['ep']>1 and c['code']['comp']==0]
print(len(cs))
for c in cs[lo:hi]: brief(c)
