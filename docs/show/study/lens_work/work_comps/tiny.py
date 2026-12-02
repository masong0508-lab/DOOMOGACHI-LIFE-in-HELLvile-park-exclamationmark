import sys; sys.path.insert(0,'.')
from load import *
from fmt import fmt
C=cards(); K={r['id']:r for r in codes()}
drop=(' BORROW','SOUND','TIMING','  how',' S>P')
for i in sys.argv[1:]:
    c=C[i]; k=K.get(i,{})
    s='\n'.join(l for l in fmt(c).split('\n') if not l.startswith(drop))
    print('[%s] codes: climax=%s agency=%s ending=%s dark=%s fw=%s shift=%s expo=%s lead=%s want=%s avant=%s'%(i,k.get('climax_kind'),k.get('lead_agency'),k.get('ending_kind'),k.get('dark_level'),k.get('first_wrongness'),k.get('shift'),k.get('exposition'),k.get('lead_type'),k.get('want_kind'),k.get('avant_job')))
    print(s); print()
