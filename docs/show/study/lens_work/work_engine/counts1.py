from load import *
REL=['same_format_new_case','continues_serial','new_cast_member_focus','expands_world']
def show(title, cnt, order, base):
    tot=sum(cnt.values())
    print(f"\n{title}  [base: {base}, N={tot}]")
    for k in order:
        n=cnt.get(k,0)
        print(f"  {k:26s} {n:4d} of {tot}  ({100*n/tot:.0f}%)" if tot else k)
later=[r for r in rows if r['episode']>1]
show('relation_to_ep1, eps 2-3', C(r['relation_to_ep1'] for r in later), REL, 'all ep 2-3 cards')
show('relation, ep 2', C(r['relation_to_ep1'] for r in later if r['episode']==2), REL, 'ep 2 cards')
show('relation, ep 3', C(r['relation_to_ep1'] for r in later if r['episode']==3), REL, 'ep 3 cards')
show('relation, subtitle-grounded eps 2-3', C(r['relation_to_ep1'] for r in later if r['conf']=='S'), REL, 'S cards ep 2-3')
show('relation, comps eps 2-3', C(r['relation_to_ep1'] for r in later if r['comp']==1), REL, 'comp ep 2-3')
show('relation, comps ep 2', C(r['relation_to_ep1'] for r in later if r['comp']==1 and r['episode']==2), REL, 'comp ep 2')
show('relation, comps ep 3', C(r['relation_to_ep1'] for r in later if r['comp']==1 and r['episode']==3), REL, 'comp ep 3')
show('relation, non-comps eps 2-3', C(r['relation_to_ep1'] for r in later if r['comp']==0), REL, 'non-comp ep 2-3')
# card-level families (digest definition; overlapping)
for f in FAM:
    show(f'relation, family {f} (overlapping, card tags)', C(r['relation_to_ep1'] for r in later if f in fams(r)), REL, f)
# series-level pair
pairs=C()
for s,v in ser.items():
    if 2 in v and 3 in v:
        pairs[(v[2]['relation_to_ep1'],v[3]['relation_to_ep1'])]+=1
print('\nseries-level (ep2, ep3) relation pairs, N=',sum(pairs.values()))
for k,n in pairs.most_common(): print('  ',k,n)
