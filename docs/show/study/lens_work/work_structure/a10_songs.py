import sys, collections
sys.path.insert(0,'.')
from load import *
cards, codes = load()
C=collections.Counter
timed=[c for c in cards if num((c.get('timing') or {}).get('n_lines')) and (c.get('runtime_min') or 0)>=21]
print("full-length timed:", len(timed))
allops=[]
for ep in (1,2,3):
    cs=[c for c in timed if c['ep']==ep]
    ops=[(c,songs(c)[0]) for c in cs if songs(c)[0]]
    allops+= [o for _,o in ops]
    ends=[o['start_s']+o['length_s'] for _,o in ops]
    print(f"ep{ep}: OP measured {len(ops)}; start {q([o['start_s'] for _,o in ops])}; END of song {q(ends)}")
    aa=[(c,o) for c,o in ops if c['op']=='after_avant']
    print(f"   after_avant only n={len(aa)}: start {q([o['start_s'] for _,o in aa])}; end {q([o['start_s']+o['length_s'] for _,o in aa])}")
    print(f"   song over by 3:00: {sum(e<=180 for e in ends)}; by 3:30: {sum(e<=210 for e in ends)}; by 4:00: {sum(e<=240 for e in ends)}; later than 5:00: {sum(e>300 for e in ends)} of {len(ends)}")
L=[o['length_s'] for o in allops]
print("OP length all (full-length):", q(L), " >=98 s:", sum(x>=98 for x in L), "of", len(L), " 85..105:", sum(85<=x<=105 for x in L), " >=110:", sum(x>=110 for x in L))
# note gap is a dialogue gap: can be longer than the song. 
# c-part duration: last line - end of ED
print()
for job in ('gag_button','sting_or_reveal','epilogue','other','preview_only','none'):
    v=[]
    for c in timed:
        if c['code']['c_part_job']!=job: continue
        op,ed=songs(c)
        last=num(c['timing'].get('last_dialogue_s'))
        if ed and last and last>ed['start_s']+ed['length_s']:
            v.append(last-(ed['start_s']+ed['length_s']))
    print(f"after-ED material, c_part_job={job:16s} n={len(v)} length {q(v)}")
# ED start by ep; where the last story line falls before ED: ed start
for ep in (1,2,3):
    cs=[c for c in timed if c['ep']==ep]
    eds=[songs(c)[1] for c in cs if songs(c)[1]]
    print(f"ep{ep}: ED measured {len(eds)} start {q([e['start_s'] for e in eds])} length {q([e['length_s'] for e in eds])}")
# c_part by ep (codes)
rows=list(codes.values())
for ep in (1,2,3):
    rs=[r for r in rows if r['episode']==ep]
    x=C(r['c_part_job'] for r in rs)
    story=sum(x[k] for k in ('gag_button','sting_or_reveal','epilogue','other'))
    print(f"ep{ep}: N={len(rs)} c_part: {x.most_common()} ; story scene after credits: {story}")
for nm,rs in (('subtitle ep1',[r for r in rows if r['episode']==1 and r['confidence']!='synopsis']),('comps ep1',[r for r in rows if r['episode']==1 and r['comp']==1]),('subtitle all',[r for r in rows if r['confidence']!='synopsis'])):
    x=C(r['c_part_job'] for r in rs)
    story=sum(x[k] for k in ('gag_button','sting_or_reveal','epilogue','other'))
    print(f"{nm}: N={len(rs)} {x.most_common()} story scene after credits: {story}")
# c_part by ending kind grouped: dark endings
print()
e1=[r for r in rows if r['episode']==1]
for nm,rs in (('ep1',e1),('all',rows)):
    for end in ('cliffhanger','ominous_hint','new_normal','gag_button','quiet_image','vow_or_setting_out','other'):
        sub=[r for r in rs if r['ending_kind']==end]
        x=C(r['c_part_job'] for r in sub)
        story=sum(x[k] for k in ('gag_button','sting_or_reveal','epilogue','other'))
        print(f"  {nm} ending={end:20s} N={len(sub):3d} story c-part {story:3d} (gag {x['gag_button']}, sting {x['sting_or_reveal']}, epilogue {x['epilogue']}, other {x['other']})")
# c-part by dark level and comedy
print()
for dl in ('none','hint','threat','death_or_gore'):
    sub=[r for r in rows if r['dark_level']==dl]
    x=C(r['c_part_job'] for r in sub)
    print(f"  all cards dark={dl:14s} N={len(sub)} gag {x['gag_button']} sting {x['sting_or_reveal']} epilogue {x['epilogue']} other {x['other']} preview {x['preview_only']} none {x['none']}")
