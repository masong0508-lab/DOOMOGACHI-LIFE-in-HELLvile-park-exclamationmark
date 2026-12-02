import sys; sys.path.insert(0,'.')
from load import *
from fmt import fmt
C=cards(); K={r['id']:r for r in codes()}
def show(ids, brief=False):
    for i in ids:
        c=C[i]; k=K.get(i,{})
        s=fmt(c)
        if brief:
            s='\n'.join(l for l in s.split('\n') if not l.startswith('  how:') and not l.startswith('TIMING') )
        print('[%s] codes: climax=%s agency=%s ending=%s dark=%s fw=%s shift=%s expo=%s lead=%s want=%s avant=%s'%(i,k.get('climax_kind'),k.get('lead_agency'),k.get('ending_kind'),k.get('dark_level'),k.get('first_wrongness'),k.get('shift'),k.get('exposition'),k.get('lead_type'),k.get('want_kind'),k.get('avant_job')))
        print(s); print()
if __name__=='__main__':
    brief = '--brief' in sys.argv
    ids=[a for a in sys.argv[1:] if not a.startswith('--')]
    show(ids, brief)
