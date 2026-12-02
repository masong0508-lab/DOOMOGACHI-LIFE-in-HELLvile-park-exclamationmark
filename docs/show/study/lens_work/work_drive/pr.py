import sys; sys.path.insert(0,'.')
from load import *
E={(r['series'],r['episode']):r for r in ep1()}
X=extract()
def card(x, full=False):
    r=E[(x['series'],str(x['ep']))]
    s=[]
    s.append('=== %s [%s] (%s) conf=%s comp=%s tags=%s'%(x['series'],r['id'],x['year'],x['conf'],r['comp'],','.join(x['tags'][1:4] if len(x['tags'])>3 else x['tags'])))
    s.append('  CODES lead=%s want=%s/%s expo=%s agency=%s climax=%s ending=%s mid=%s dark=%s avant=%s'%(r['lead_type'],r['want_kind'],r['want_shown_by'],r['exposition'],r['lead_agency'],r['climax_kind'],r['ending_kind'],r['midpoint_kind'],r['dark_level'],r['avant_job']))
    p=x['protagonist']
    s.append('  WHO: %s'%p.get('who'))
    s.append('  WANT: %s'%p.get('want'))
    s.append('  OBST: %s'%p.get('obstacle'))
    s.append('  SHOWN: %s'%p.get('how_the_want_is_shown'))
    s.append('  EXPO: %s'%x['exposition'])
    for i,b in enumerate(x['a_part']): s.append('  A%d: %s'%(i+1,b))
    s.append('  MID: %s'%x['midpoint'])
    for i,b in enumerate(x['b_part']): s.append('  B%d: %s'%(i+1,b))
    s.append('  CLIMAX: %s'%x['climax'])
    return '\n'.join(s)
if __name__=='__main__':
    import argparse
    sel=sys.argv[1]
    lo=int(sys.argv[2]) if len(sys.argv)>2 else 0
    hi=int(sys.argv[3]) if len(sys.argv)>3 else 999
    out=[]
    for x in X:
        r=E[(x['series'],str(x['ep']))]
        if eval(sel): out.append(x)
    print('matched',len(out), file=sys.stderr)
    for x in out[lo:hi]:
        print(card(x)); print()
