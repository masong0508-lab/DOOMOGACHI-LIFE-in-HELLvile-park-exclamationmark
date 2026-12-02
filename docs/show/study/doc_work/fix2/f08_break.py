from base import *
import glob, re, statistics
idmap = {}
for f in glob.glob("/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/doc_work/shards/shard_*.json"):
    for c in json.load(open(f)):
        idmap[c["id"]] = c
BREAK_AT = {'g19-01': 615, 'g19-02': 615, 'g19-03': 615, 'g19-10': 694, 'g11-10': 698, 'g11-11': 712, 'g11-12': 709, 'h01-07': 748,
            'h01-08': 758, 'h04-04': 720, 'r02-04': 727, 'r02-07': 655, 'r02-09': 664, 'g16-05': 556, 'g16-06': 816, 'g02-04': 695,
            'g02-07': 787, 'g02-08': 681, 'g02-09': 717, 'r04-10': 629, 'r04-11': 870, 'r04-12': 700, 'g02-01': 690, 'g02-10': 720, 'h04-11': 780}
kw = re.compile(r'eye-?catch|commercial|ad break|\bbreak\b|intermission|bumper|half-?time|part b|b-part|act break', re.I)
for i, t in BREAK_AT.items():
    c = idmap[i]
    txt = json.dumps(c, ensure_ascii=False)
    hits = [m.start() for m in kw.finditer(txt)]
    snip = [txt[max(0, h-70):h+60].replace("\n", " ") for h in hits[:2]]
    print(f"{i} {c['series'][:28]:28s} ep{c['episode']} {mmss(t)} hits={len(hits)}")
    for s in snip: print("      ", s)
