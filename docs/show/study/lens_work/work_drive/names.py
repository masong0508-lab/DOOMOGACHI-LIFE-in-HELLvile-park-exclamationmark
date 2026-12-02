import sys,re; sys.path.insert(0,'.')
from load import *
E={(r['series'],r['episode']):r for r in ep1()}
X=extract()
H={}
for l in open('handcodes.txt'):
    if l.startswith('#') or not l.strip(): continue
    p=l.rstrip('\n').split('|'); H[p[0]]=p
STOP=set('''A An The In At On After Around Later Next Back He She They It His Her Their But So Therefore When While Inside Outside Each Every Two Three Four Five Six Seven Some One Both No Not Late Home Night Morning Over By As To From With Years Day Days Narration Narrator Cut Jump Rules Friends Classmates Running Class That This There Then Once Safe Fire Around Mid Midway Meanwhile Alone Only Dialogue Short Another Aftermath Stage Life Light Death Hell Earth Tokyo Kyoto Saga Japanese English Hunter Hunters Pirate King Demon Lord God Gods Friend Friends Titan Titans Scouts Scout OP ED Part B TV News Mom Dad Boss President Master Chief Princess Prince Bride Sword Dios Dollars Cerulean Ceruleans Library Fuji Mount House Club Academy School High Team Star Warrior Christmas New Year Eve US Antarctica America American Europe European Cantus Group I V Sage Devil Zombie Watch Book Egg Relics Relic Abyss Orth Red Whistle Whistles Revival Dish Hope Desire Field Kappa Penguin Drum Hat Windy Fly Tea Amusement Angel Angels Heaven Coins Ghost Ghosts Ghost-hunters Hair Hole Gunmen Gurren Agency Lunarian Lunarians Colors Pops Libra Amanto Shinsengumi Dragon Ball Balls Balls. Digimon Pokemon Yo-kai Mushi Banquet Form Truth Regret Shadow Sickness Living Doll Dolls Shadows Explosion Colossal Scouts. Survey Corps Central Prison Fuhrer Japan Saitama City Babyls Akihabara Radio Building Death Scythe Note Shinigami Realm Giri Guru Bado Friday Fellows Mirror Capital Buddha High Priest Starry Sky War Host Flower Waltz Tutu Devil King Peek Boo Pastimers Occult Research Detective Baron Goro Heaven Angels' Dandy's QT's Hokkaido Sunflower Sunflowers Musashino Animation Mechazawa's Wall Walls Bat Shonen Lucky Channel Channel Sailor V Legend Legends Kenta Windy. Octacon's Copy Fire Explorers Mingle Shiny Rod Chariot Spring April June July August Monday Sunday Friday Yen Million For Youth'''.split())
def names(x):
    txt=' '.join(x['a_part']+x['b_part']+[x['climax'],x['midpoint']])
    out={}
    for m in re.finditer(r"(?<![.!?:;] )(?<!^)\b([A-Z][a-z]+(?:-[a-z]+)?(?:'s)?)\b", txt):
        w=m.group(1).replace("'s",'')
        if w in STOP: continue
        out[w]=out.get(w,0)+1
    # also sentence-initial names: tokens that also appear elsewhere
    for m in re.finditer(r"\b([A-Z][a-z]+)\b", txt):
        w=m.group(1)
        if w in out: out[w]+=0
    return out
if __name__=='__main__':
    rows=[]
    for x in X:
        r=E[(x['series'],str(x['ep']))]
        rows.append((r['id'],x,r))
    rows.sort()
    for id_,x,r in rows:
        nm=names(x)
        print('%s %-22s mine=%-2s auto=%-2d %s'%(id_,x['series'][:22],H[id_][4],len(nm),' '.join(sorted(nm))))
