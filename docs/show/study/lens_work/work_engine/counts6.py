from load import *
W=['keep_things_as_they_are','join_or_belong','win_or_prove','protect_or_save','get_object_or_place','solve_or_find_out','do_a_job_or_mission','escape_or_survive','none_clear']
def line(label, rs, key, order):
    cc=C(r[key] for r in rs); n=len(rs)
    return f"{label.ljust(22)} N={n:3d} | "+" ".join(f"{k[:9]}={cc[k]:3d}({100*cc[k]/n:2.0f}%)" for k in order)
for e in (1,2,3): print(line(f'all ep {e}',[r for r in rows if r['episode']==e],'want_kind',W))
print()
for e in (1,2,3): print(line(f'comps ep {e}',[r for r in rows if r['episode']==e and r['comp']==1],'want_kind',W))
# series-level: same want_kind?
tri=[s for s,v in ser.items() if 2 in v and 3 in v]
def cnt(ss,label):
    same12=sum(1 for s in ss if ser[s][1]['want_kind']==ser[s][2]['want_kind'])
    same13=sum(1 for s in ss if ser[s][1]['want_kind']==ser[s][3]['want_kind'])
    same23=sum(1 for s in ss if ser[s][2]['want_kind']==ser[s][3]['want_kind'])
    all3=sum(1 for s in ss if ser[s][1]['want_kind']==ser[s][2]['want_kind']==ser[s][3]['want_kind'])
    alldiff=sum(1 for s in ss if len({ser[s][e]['want_kind'] for e in (1,2,3)})==3)
    print(f"{label}: N={len(ss)}  ep1=ep2 {same12}  ep1=ep3 {same13}  ep2=ep3 {same23}  all three same {all3}  all three differ {alldiff}  ep1 kind returns in ep2 or ep3 {sum(1 for s in ss if ser[s][1]['want_kind'] in (ser[s][2]['want_kind'],ser[s][3]['want_kind']))}")
print()
cnt(tri,'all series with 3 eps')
cnt([s for s in tri if ser[s][1]['comp']==1],'comps')
cnt([s for s in tri if all(ser[s][e]['conf']=='S' for e in (1,2,3))],'S-grounded all three')
for k in ['episodic (both same_format)','serial (both continues)']:
    def skind(s):
        rels=[ser[s][e]['relation_to_ep1'] for e in (2,3)]
        if all(x=='same_format_new_case' for x in rels): return 'episodic (both same_format)'
        if all(x=='continues_serial' for x in rels): return 'serial (both continues)'
        return 'mixed'
    cnt([s for s in tri if skind(s)==k],k)
cnt([s for s in tri if skind(s)=='mixed'],'mixed')
# which ep1 want kinds persist
print('\nby ep1 want kind: how many keep it in ep2 / in both')
for w in W:
    ss=[s for s in tri if ser[s][1]['want_kind']==w]
    if ss: print(f"  {w.ljust(26)} N={len(ss):3d} same in ep2: {sum(1 for s in ss if ser[s][2]['want_kind']==w):3d}  same in ep3: {sum(1 for s in ss if ser[s][3]['want_kind']==w):3d}  same in both: {sum(1 for s in ss if ser[s][2]['want_kind']==w and ser[s][3]['want_kind']==w):3d}")
# transitions from keep_things_as_they_are
print('\nwhere ep1 keep_things goes in ep2:',C(ser[s][2]['want_kind'] for s in tri if ser[s][1]['want_kind']=='keep_things_as_they_are').most_common())
print('where ep1 keep_things goes in ep3:',C(ser[s][3]['want_kind'] for s in tri if ser[s][1]['want_kind']=='keep_things_as_they_are').most_common())
print('where ep1 join_or_belong goes in ep2:',C(ser[s][2]['want_kind'] for s in tri if ser[s][1]['want_kind']=='join_or_belong').most_common())
# lead type
LT=['newcomer','resident_meets_newcomer','ordinary_to_chosen','expert','resident','ensemble','other']
print()
for e in (1,2,3): print(line(f'lead_type ep {e}',[r for r in rows if r['episode']==e],'lead_type',LT))
print('ep1 newcomer -> ep2 lead_type:',C(ser[s][2]['lead_type'] for s in tri if ser[s][1]['lead_type']=='newcomer').most_common())
print('ep1 newcomer -> ep3 lead_type:',C(ser[s][3]['lead_type'] for s in tri if ser[s][1]['lead_type']=='newcomer').most_common())
print('ep1 ordinary_to_chosen -> ep2:',C(ser[s][2]['lead_type'] for s in tri if ser[s][1]['lead_type']=='ordinary_to_chosen').most_common())
# want shown by, lead agency by ep
LA=['acts','helps','watches','fails','na']
print()
for e in (1,2,3): print(line(f'lead_agency ep {e}',[r for r in rows if r['episode']==e],'lead_agency',LA))
for e in (1,2,3): print(line(f'agency comps ep {e}',[r for r in rows if r['episode']==e and r['comp']==1],'lead_agency',LA))
for e in (1,2,3): print(line(f'agency newcomer ep {e}',[r for r in rows if r['episode']==e and r['lead_type']=='newcomer'],'lead_agency',LA))
# ep1 newcomers: agency x ending
print('\nep1 newcomer leads: agency x want')
nc=[r for r in rows if r['episode']==1 and r['lead_type']=='newcomer']
print(C((r['want_kind']) for r in nc).most_common())
print(C((r['ending_kind']) for r in nc).most_common())
print(C((r['lead_agency']) for r in nc).most_common())
