import sys, collections, csv
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C = collections.Counter
rows=list(codes.values())
def xtab(rs, a, b, title):
    print(f"\n### {title} (N={len(rs)})")
    av=[k for k,_ in C(r[a] for r in rs).most_common()]
    bv=[k for k,_ in C(r[b] for r in rs).most_common()]
    print(f"{a} \\ {b}".ljust(26)+" ".join(x[:12].rjust(12) for x in bv)+"   total")
    for x in av:
        line=[sum(1 for r in rs if r[a]==x and r[b]==y) for y in bv]
        print(x.ljust(26)+" ".join(str(v).rjust(12) for v in line)+f"   {sum(line)}")
    print("total".ljust(26)+" ".join(str(sum(1 for r in rs if r[b]==y)).rjust(12) for y in bv))
ep1=[r for r in rows if r['episode']==1]
ep23=[r for r in rows if r['episode']>1]
comp1=[r for r in ep1 if r['comp']==1]
xtab(rows,'ep_shape','midpoint_kind','midpoint by ep_shape, all cards')
xtab(ep1,'ep_shape','midpoint_kind','midpoint by ep_shape, episode 1')
xtab(ep23,'ep_shape','midpoint_kind','midpoint by ep_shape, episodes 2-3')
single1=[r for r in ep1 if r['ep_shape']=='single_story']
print("\nmidpoint, ep1 single_story:", C(r['midpoint_kind'] for r in single1).most_common(), len(single1))
single23=[r for r in ep23 if r['ep_shape']=='single_story']
print("midpoint, ep2-3 single_story:", C(r['midpoint_kind'] for r in single23).most_common(), len(single23))
print("midpoint, comps ep1:", C(r['midpoint_kind'] for r in comp1).most_common(), len(comp1))
xtab(ep1,'climax_kind','ending_kind','climax x ending, episode 1')
xtab(ep23,'climax_kind','ending_kind','climax x ending, episodes 2-3')
xtab(comp1,'climax_kind','ending_kind','climax x ending, comps episode 1')
xtab(ep1,'ending_kind','dark_level','ending by dark level, episode 1')
xtab(ep1,'ending_kind','c_part_job','ending x c_part, episode 1')
xtab(rows,'ending_kind','c_part_job','ending x c_part, all')
xtab(ep1,'avant_job','lead_type','avant job x lead type, episode 1')
xtab(ep1,'avant_job','dark_level','avant job x dark level, episode 1')
xtab(ep1,'avant_job','first_wrongness','avant job x first_wrongness, episode 1')
xtab(ep1,'climax_kind','lead_agency','climax x lead agency, episode 1')
xtab(ep1,'midpoint_kind','climax_kind','midpoint x climax, episode 1')
xtab(ep1,'midpoint_kind','dark_level','midpoint x dark level, episode 1')
