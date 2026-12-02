import sys,re,json
sys.path.insert(0,'/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound')
from load import *
from collections import Counter, defaultdict
exec(open('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound/a5_grep.py').read().split("RX=re.compile")[0])
GROUPS={
 'silence': r"\b(silen(?:ce|ces|t|tly)|hush(?:ed)?|mute[sd]?|wordless(?:ly)?|soundless(?:ly)?|no sound|without sound|goes quiet|falls quiet|dead quiet|stops dead|music stops|score stops|music cuts|score cuts|cuts out|drops out|music drops)\b",
 'hum_sing': r"\b(hum|hums|hummed|humming|sing|sings|sang|sung|singing|singer|whistl\w*|lullab\w*|melod\w*|tune|tunes|music box|nursery rhyme|rhyme|ditty|karaoke|choir|chorus|duet)\b",
 'chant': r"\b(chant\w*|incantation\w*|recit\w*|spell words|prayer\w*|sutra\w*)\b",
 'music': r"\b(music\w*|score[ds]?\b(?! a| the goal)|soundtrack|insert song|theme song|theme tune|leitmotif\w*|motif\w*|sting|stings|stinger\w*|jingle\w*|fanfare\w*|piano\w*|violin\w*|guitar\w*|drum\w*|flute\w*|trumpet\w*|orchestra\w*|ballet|waltz|jazz|rock song|pop song|idol song|concert\w*|band)\b",
 'sfx': r"\b(sound effect\w*|sfx|onomatop\w*|chime\w*|bell|bells|siren\w*|alarm\w*|cicada\w*|footstep\w*|knock\w*|firework\w*|buzzer\w*|ringtone\w*|phone rings|dial tone|static|creak\w*|heartbeat\w*|ticking|tick|clock)\b",
 'eyecatch': r"\b(eyecatch\w*|eye-catch\w*|bumper\w*|commercial break|intermission)\b",
 'cut': r"\b(hard cut\w*|smash cut\w*|cut to black|cuts to black|cut to white|abrupt cut|jump cut|match cut|freeze frame|freeze-frame|held shot|long hold|holds on)\b",
}
RXS={k:re.compile(v,re.I) for k,v in GROUPS.items()}
files={k:open('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound/grep_%s.txt'%k,'w') for k in GROUPS}
cnt={k:Counter() for k in GROUPS}; ncards={k:0 for k in GROUPS}; nlines={k:0 for k in GROUPS}
cardsets={k:set() for k in GROUPS}
for r in codes:
    c=cards[r['id']]
    tx=[(k,t) for k,t in texts(c) if k!='sound']
    for g,rx in RXS.items():
        lines=[]
        for k,t in tx:
            m=rx.findall(t)
            if m:
                lines.append('   [%s] %s'%(k,t)); nlines[g]+=1
                for w in set((x if isinstance(x,str) else x[0]).lower() for x in m): cnt[g][w]+=1
        if lines:
            ncards[g]+=1; cardsets[g].add(r['id'])
            files[g].write('### %s | %s ep%d (%s) %s comp=%d msu=%s dark=%s climax=%s end=%s\n'%(r['id'],r['series'],r['episode'],r['year'],r['confidence'][:1].upper(),r['comp'],r['music_story_use'],r['dark_level'],r['climax_kind'],r['ending_kind']))
            files[g].write('\n'.join(lines)+'\n')
for f in files.values(): f.close()
import os
for g in GROUPS:
    print(g,'cards',ncards[g],'lines',nlines[g],'bytes',os.path.getsize('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound/grep_%s.txt'%g))
    print('    ',cnt[g].most_common(25))
json.dump({k:sorted(v) for k,v in cardsets.items()},open('/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/lens/work_sound/grep_cardsets.json','w'))
