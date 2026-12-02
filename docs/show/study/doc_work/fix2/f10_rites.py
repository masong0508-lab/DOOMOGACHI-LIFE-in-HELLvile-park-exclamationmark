from base import *
import re
def show(s, ep, pats):
    c = find(s, ep)
    txt = json.dumps({k: v for k, v in c.items() if k not in ("sources", "_codes")}, ensure_ascii=False)
    print(f"== {c['series']} ep{ep}: longest silence {T(c).get('longest_silence_s')}")
    for m in re.finditer(pats, txt, re.I):
        print("   ...", txt[max(0, m.start()-200):m.start()+160].replace("\\n", " "))
show("Princess Tutu", 1, r"\b3[0-9] s|without (a line|lines|speech|dialogue)|no (lines|dialogue)")
show("Princess Tutu", 2, r"\b[34][0-9] s|without (a line|lines|speech|dialogue)|no (lines|dialogue)|wordless")
show("Mushishi", 2, r"51|silence")
show("Hell Girl", 1, r"53|silence")
