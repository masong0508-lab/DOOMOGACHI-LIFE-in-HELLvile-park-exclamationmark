import sys
from load import *
names=list(ser.keys())
def show(i):
    s=names[i]; e=extby[s]; v=ser[s]
    print(f"=== [{i}] {s} ({e['year']}) {'COMP' if v[1]['comp'] else ''} tags={','.join(e['tags'])}")
    for ep in e['eps']:
        r=v.get(ep['ep'])
        code=f"rel={r['relation_to_ep1']} av={r['avant_job']} end={r['ending_kind']} c={r['c_part_job']} want={r['want_kind']} lead={r['lead_type']}/{r['lead_agency']} dark={r['dark_level']} shape={r['ep_shape']}" if r else ''
        print(f" -- EP{ep['ep']} [{ep['conf']}] {code}")
        for k in ('want','obstacle','first_beat','midpoint','climax','ending','next_hook'):
            print(f"    {k}: {ep.get(k)}")
if __name__=='__main__':
    idx=[int(x) for x in sys.argv[1:]]
    for i in idx: show(i)
