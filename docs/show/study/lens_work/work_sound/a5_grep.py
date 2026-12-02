import sys,re,json
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
from collections import Counter, defaultdict
codes=load_codes(); cards=load_cards()
def texts(c):
    S=c.get('structure') or {}; out=[]
    av=S.get('avant') or {}
    if av.get('what_it_does'): out.append(('avant',av['what_it_does']))
    for i,b in enumerate(S.get('a_part') or []): out.append(('a%d'%(i+1),b))
    if S.get('midpoint_turn'): out.append(('mid',S['midpoint_turn']))
    for i,b in enumerate(S.get('b_part') or []): out.append(('b%d'%(i+1),b))
    for k in ('climax','ending','c_part','next_hook'):
        if S.get(k): out.append((k,S[k]))
    P=c.get('protagonist') or {}
    for k in ('want','obstacle','how_the_want_is_shown'):
        if P.get(k): out.append(('prot.'+k,P[k]))
    if c.get('world_rule_exposition'): out.append(('expo',c['world_rule_exposition']))
    T=c.get('tone') or {}
    for x in T.get('comedy_devices') or []: out.append(('comedy',x))
    for x in T.get('dark_or_horror_devices') or []: out.append(('dark',x))
    if T.get('shift_technique'): out.append(('shift',T['shift_technique']))
    for sp in c.get('setups_payoffs') or []:
        out.append(('setup',str(sp.get('setup')))); out.append(('payoff',str(sp.get('payoff'))))
    if c.get('sound_and_music_notes'): out.append(('sound',c['sound_and_music_notes']))
    for x in c.get('borrowable') or []: out.append(('borrow',x))
    return out
RX=re.compile(r"\b(silen\w*|quiet\w*|hush\w*|mute\w*|music\w*|song\w*|sing\w*|sung|sang|hum\w*|whistl\w*|melod\w*|tune\w*|lullab\w*|chant\w*|choir\w*|score\w*|sting\w*|jingle\w*|chime\w*|bell\w*|siren\w*|eyecatch\w*|eye-catch\w*|title card\w*|sound\w*|audio\w*|noise\w*|voice-over|narrat\w*|radio\w*|broadcast\w*|announce\w*|piano\w*|violin\w*|guitar\w*|drum\w*|flute\w*|organ\w*|music box|record\w*|theme\w*|motif\w*|leitmotif\w*|rhythm\w*|beat drop|pause\w*|hard cut\w*|smash cut\w*|cut to black|fade\w*|echo\w*|scream\w*|laugh track|applause|firework\w*|cicada\w*|footstep\w*|knock\w*|dial tone|phone ring\w*|ringtone\w*|alarm\w*)\b",re.I)
out=open('lens/work_sound/grep_all.txt','w')
hits=Counter(); cardhits=Counter()
for r in codes:
    c=cards[r['id']]
    lines=[]
    for k,t in texts(c):
        m=RX.findall(t)
        if m:
            lines.append('   [%s] %s'%(k,t))
            for w in set(x.lower() for x in m): hits[w]+=1
    if lines:
        out.write('### %s | %s ep%d (%s) conf=%s comp=%d msu=%s shift=%s dark=%s climax=%s end=%s\n'%(r['id'],r['series'],r['episode'],r['year'],r['confidence'][:1].upper(),r['comp'],r['music_story_use'],r['shift'],r['dark_level'],r['climax_kind'],r['ending_kind']))
        out.write('\n'.join(lines)+'\n')
out.close()
import os
print(os.path.getsize('lens/work_sound/grep_all.txt'))
for w,n in hits.most_common(90): print(w,n,end=' | ')
