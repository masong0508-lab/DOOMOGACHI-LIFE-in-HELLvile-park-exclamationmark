import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C=collections.Counter
rows=list(codes.values())
e1=[r for r in rows if r['episode']==1]
def dist(rs, f): 
    return C(r[f] for r in rs).most_common()
print("ritual_or_cure, all eps:", len([r for r in rows if r['climax_kind']=='ritual_or_cure']))
rc=[r for r in rows if r['climax_kind']=='ritual_or_cure']
print("  endings:", dist(rc,'ending_kind'))
print("  c_part:", dist(rc,'c_part_job'))
print("  lead agency:", dist(rc,'lead_agency'))
print("  dark:", dist(rc,'dark_level'))
print("  midpoint:", dist(rc,'midpoint_kind'))
print("  comp:", C(r['comp'] for r in rc))
for r in rc: print("    ", r['series'][:40], r['episode'], r['ending_kind'], r['c_part_job'], r['lead_agency'], r['midpoint_kind'])
# comedy-horror first episodes: dark threat or death and a comedy engine
ch=[r for r in e1 if r['dark_level'] in ('threat','death_or_gore') and 'none' not in r['comedy_engine']]
print("\nep1 dark (threat/death) with a comedy engine:", len(ch))
print("  endings:", dist(ch,'ending_kind'))
print("  climax:", dist(ch,'climax_kind'))
print("  midpoint:", dist(ch,'midpoint_kind'))
print("  c_part:", dist(ch,'c_part_job'))
print("  avant:", dist(ch,'avant_job'))
print("  lead agency:", dist(ch,'lead_agency'))
print("  shape:", dist(ch,'ep_shape'))
chc=[r for r in ch if r['comp']==1]
print(" comps subset:", len(chc), dist(chc,'ending_kind'), dist(chc,'midpoint_kind'))
# newcomer leads ep1
nw=[r for r in e1 if r['lead_type']=='newcomer']
print("\nep1 newcomer leads:", len(nw))
print("  endings:", dist(nw,'ending_kind'))
print("  midpoint:", dist(nw,'midpoint_kind'))
print("  climax:", dist(nw,'climax_kind'))
print("  agency:", dist(nw,'lead_agency'))
print("  avant:", dist(nw,'avant_job'))
print("  want:", dist(nw,'want_kind'))
nwd=[r for r in nw if r['dark_level'] in ('threat','death_or_gore')]
print("  newcomer + dark:", len(nwd), dist(nwd,'midpoint_kind'), dist(nwd,'ending_kind'))
# ending kind ep1 vs ep2 vs ep3
for ep in (1,2,3):
    rs=[r for r in rows if r['episode']==ep]
    print(f"\nep{ep} N={len(rs)} ending:", dist(rs,'ending_kind'))
    print(f"   climax:", dist(rs,'climax_kind'))
    print(f"   midpoint:", dist(rs,'midpoint_kind'))
    print(f"   shape:", dist(rs,'ep_shape'))
    print(f"   avant:", dist(rs,'avant_job'))
    print(f"   agency:", dist(rs,'lead_agency'))
    print(f"   relation:", dist(rs,'relation_to_ep1'))
# open vs closed endings
openk=('cliffhanger','ominous_hint','vow_or_setting_out')
closed=('new_normal','gag_button','quiet_image')
for ep in (1,2,3):
    rs=[r for r in rows if r['episode']==ep]
    print(f"ep{ep}: open endings (cliffhanger, ominous hint, vow) {sum(r['ending_kind'] in openk for r in rs)} of {len(rs)}; settled (new normal, gag, quiet) {sum(r['ending_kind'] in closed for r in rs)}")
rs=[r for r in e1 if r['comp']==1]
print(f"comps ep1: open {sum(r['ending_kind'] in openk for r in rs)} of {len(rs)}; settled {sum(r['ending_kind'] in closed for r in rs)}")
# by relation: serial vs format
for rel in ('same_format_new_case','continues_serial','new_cast_member_focus','expands_world'):
    rs=[r for r in rows if r['relation_to_ep1']==rel]
    print(f"{rel:24s} N={len(rs)} avant {dist(rs,'avant_job')[:5]} ; ending {dist(rs,'ending_kind')[:4]}")
