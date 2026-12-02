from load import *
names=list(ser.keys())
N={}
for fn in ('notes_a.tsv','notes_b.tsv'):
    for l in open(BASE+'lens/work_engine/'+fn):
        p=l.rstrip('\n').split('\t')
        i=int(p[0])
        N[i]=dict(idx=i,short=p[1],series=names[i],engine=p[2],family=p[3],unit=p[4].split('=',1)[1],ep1only=p[5].split('=',1)[1],thread=p[6].split('=',1)[1],end=p[7].split('=',1)[1])
        N[i]['comp']=ser[names[i]][1]['comp']
        N[i]['conf1']=ser[names[i]][1]['conf']
def thread_kind(t):
    t=t.strip()
    if t.startswith('none'): return 'none'
    if t.startswith('piece_per_ep'): return 'piece_per_ep'
    if t.startswith('big_piece'): return 'big_piece'
    if t.startswith('goal_progress') or t.startswith('todo') or t.startswith('meter'): return 'goal_or_meter'
    if t.startswith('open'): return 'open_no_answer'
    if t.startswith('present cause'): return 'piece_per_ep'
    if t.startswith('one mystery image'): return 'open_no_answer'
    return 'other:'+t[:20]
for n in N.values():
    n['tk']=thread_kind(n['thread'])
    e=n['end']
    n['end1']=e.split('+')[0]
    n['end_all']=e.split('+')
