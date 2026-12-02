from base import *
import glob, re
idmap = {}
for f in glob.glob("/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/doc_work/shards/shard_*.json"):
    for c in json.load(open(f)):
        idmap[c["id"]] = c
for i, pats in (("g02-01", r"11:30|690|11\.5"), ("g02-10", r"12:00|720|12 min"), ("h04-11", r"13:00|780|13 min"), ("r02-04", r"12:07|727"), ("r02-07", r"10:55|655")):
    c = idmap[i]
    txt = json.dumps(c, ensure_ascii=False)
    print(i, c["series"][:30], c["episode"])
    for m in re.finditer(pats, txt):
        print("    ...", txt[max(0, m.start()-150):m.start()+80])
