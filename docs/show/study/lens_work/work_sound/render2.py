import sys
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
import render as R
out=sys.argv[1]; items=sys.argv[2:]
f=open(out,'w')
for it in items:
    name,ep=it.rsplit(':',1)
    txt=R.render(R.find(name,int(ep)))
    keep=[l for l in txt.split('\n') if not l.startswith(('WANT:','EXPO:','HOOK:'))]
    f.write('\n'.join(keep)+'\n\n')
f.close()
import os; print(out,os.path.getsize(out))
