import sys, collections, json
sys.path.insert(0,'.')
from load import *
cards, codes = load()
def show(c, full=True):
    k=c['code']; t=c.get('timing') or {}
    op,ed=songs(c)
    print(f"## {c['series']} | ep {c['ep']} | {c['year']} | {c['conf']} | comp={k['comp']} | id={k['id']} | tags={', '.join(c['tags'] or [])}")
    print(f"   title: {c.get('title')} | runtime {c.get('runtime_min')}")
    a=c['avant']
    print(f"   AVANT present={a.get('present')} len={a.get('length_s')} | job={k['avant_job']} | OP={c['op']} | op gap={(op or {}).get('start_s')}+{(op or {}).get('length_s')} | ed gap={(ed or {}).get('start_s')}+{(ed or {}).get('length_s')}")
    print(f"   avant: {a.get('what_it_does')}")
    if full:
        print(f"   MID [{k['midpoint_kind']}] ({k['ep_shape']}): {c.get('midpoint')}")
        print(f"   CLIMAX [{k['climax_kind']}; lead {k['lead_agency']}]: {c.get('climax')}")
        print(f"   END [{k['ending_kind']}]: {c.get('ending')}")
        print(f"   C-PART [{k['c_part_job']}]: {c.get('c_part')}")
        print(f"   HOOK: {c.get('next_hook')}")
        print(f"   timing: first line {t.get('first_dialogue_s')}, last {t.get('last_dialogue_s')}, lines {t.get('n_lines')}, lpm {t.get('lines_per_min')}, silence {t.get('longest_silence_s')}, scenes {t.get('scene_count_est')}, gaps {[(g.get('start_s'), g.get('length_s')) for g in (t.get('song_gaps') or [])]}")
        print(f"   codes: lead={k['lead_type']} want={k['want_kind']} dark={k['dark_level']} wrong={k['first_wrongness']} music={k['music_story_use']}")
    print()
if __name__=='__main__':
    sel=sys.argv[1]
    lo=int(sys.argv[2]); hi=int(sys.argv[3])
    if sel=='comp1':
        cs=[c for c in cards if c['ep']==1 and c['code']['comp']==1]
    elif sel=='non1':
        cs=[c for c in cards if c['ep']==1 and c['code']['comp']==0]
    elif sel=='comp23':
        cs=[c for c in cards if c['ep']>1 and c['code']['comp']==1]
    elif sel=='non23':
        cs=[c for c in cards if c['ep']>1 and c['code']['comp']==0]
    print(len(cs))
    for c in cs[lo:hi]: show(c)
