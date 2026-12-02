from load import *
import statistics as st
AV=['none','world_narration','inciting_incident','everyday_intro','mystery_image','flashforward','mood_or_scenery','gag_sketch','recap','continues_cliffhanger','other','unknown']
def line(label, rs, key='avant_job', order=AV):
    cc=C(r[key] for r in rs); n=len(rs)
    return f"{label.ljust(26)} N={n:3d} | "+" ".join(f"{k[:9]}={cc[k]:3d}({100*cc[k]/n:2.0f}%)" for k in order)
for e in (1,2,3): print(line(f'all ep {e}',[r for r in rows if r['episode']==e]))
print()
for e in (1,2,3): print(line(f'S ep {e}',[r for r in rows if r['episode']==e and r['conf']=='S']))
print()
for e in (1,2,3): print(line(f'comps ep {e}',[r for r in rows if r['episode']==e and r['comp']==1]))
print()
# among cards WITH an avant known (exclude none, unknown)
for e in (1,2,3):
    rs=[r for r in rows if r['episode']==e and r['avant_job'] not in ('none','unknown')]
    print(line(f'has avant, ep {e}',rs,order=AV[1:-1]))
print()
for e in (1,2,3):
    rs=[r for r in rows if r['episode']==e and r['comp']==1 and r['avant_job'] not in ('none','unknown')]
    print(line(f'comps has avant, ep {e}',rs,order=AV[1:-1]))
# series-level transitions ep1 -> ep2
print('\nep1 avant_job -> ep2 avant_job (series)')
tr=C()
for s,v in ser.items():
    if 2 in v: tr[(v[1]['avant_job'],v[2]['avant_job'])]+=1
for a in AV:
    row=[(b,tr[(a,b)]) for b in AV if tr[(a,b)]]
    if row: print('  ',a.ljust(20),sum(n for _,n in row),' -> ',', '.join(f"{b}:{n}" for b,n in sorted(row,key=lambda x:-x[1])))
print('\nep1 avant_job -> ep3 avant_job (series)')
tr=C()
for s,v in ser.items():
    if 3 in v: tr[(v[1]['avant_job'],v[3]['avant_job'])]+=1
for a in AV:
    row=[(b,tr[(a,b)]) for b in AV if tr[(a,b)]]
    if row: print('  ',a.ljust(20),sum(n for _,n in row),' -> ',', '.join(f"{b}:{n}" for b,n in sorted(row,key=lambda x:-x[1])))
# avant job in eps 2-3 by relation
print('\neps 2-3 avant job by relation')
for rel in ['same_format_new_case','continues_serial','new_cast_member_focus','expands_world']:
    print(line(rel[:24],[r for r in rows if r['relation_to_ep1']==rel]))
