from load import *
END=['cliffhanger','ominous_hint','vow_or_setting_out','new_normal','gag_button','quiet_image','other']
def line(label, rs):
    cc=C(r['ending_kind'] for r in rs); n=len(rs)
    hook=cc['cliffhanger']+cc['ominous_hint']
    fwd=hook+cc['vow_or_setting_out']
    return f"{label.ljust(34)} N={n:3d} | "+" ".join(f"{k[:8]}={cc[k]:3d}({100*cc[k]/n:2.0f}%)" for k in END)+f" | open(cliff+omin)={hook} ({100*hook/n:.0f}%) fwd(+vow)={fwd} ({100*fwd/n:.0f}%)"
for e in (1,2,3):
    print(line(f'all ep {e}', [r for r in rows if r['episode']==e]))
print()
for e in (1,2,3):
    print(line(f'S-grounded ep {e}', [r for r in rows if r['episode']==e and r['conf']=='S']))
print()
for e in (1,2,3):
    print(line(f'comps ep {e}', [r for r in rows if r['episode']==e and r['comp']==1]))
print()
for e in (1,2,3):
    print(line(f'non-comps ep {e}', [r for r in rows if r['episode']==e and r['comp']==0]))
print()
for f in FAM:
    for e in (1,2,3):
        print(line(f'{f[:22]} ep {e}', [r for r in rows if r['episode']==e and f in fams(r)]))
    print()
for d in DL:
    for e in (1,2,3):
        print(line(f'dark={d} ep {e}', [r for r in rows if r['episode']==e and r['dark_level']==d]))
    print()
# by relation for eps 2-3
for rel in ['same_format_new_case','continues_serial','new_cast_member_focus','expands_world']:
    print(line(f'eps2-3 rel={rel[:20]}', [r for r in rows if r['relation_to_ep1']==rel]))
print()
# ep1 ending by what the series does next (series-level: both same_format; both serial; other)
def skind(s):
    v=ser[s]
    rels=[v[e]['relation_to_ep1'] for e in (2,3) if e in v]
    if not rels: return 'no later ep'
    if all(x=='same_format_new_case' for x in rels): return 'episodic (both same_format)'
    if all(x=='continues_serial' for x in rels): return 'serial (both continues)'
    if 'continues_serial' in rels: return 'part serial'
    if 'same_format_new_case' in rels: return 'part episodic (format + cast/world)'
    return 'cast/world building only'
SK=['episodic (both same_format)','part episodic (format + cast/world)','cast/world building only','part serial','serial (both continues)','no later ep']
print(C(skind(s) for s in ser))
for k in SK:
    for e in (1,2,3):
        rs=[ser[s][e] for s in ser if skind(s)==k and e in ser[s]]
        if rs: print(line(f'{k[:26]} ep{e}', rs))
    print()
