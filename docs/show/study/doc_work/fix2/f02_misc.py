from base import *
import re
# C1-F15: shift notes
notes = [(c, ((c.get("tone") or {}).get("shift_technique") or "")) for c in cards]
has_note = [x for x in notes if x[1]]
named = [x for x in has_note if x[1].strip() and not re.match(r'^(none|not known|n/?a)', x[1].strip(), re.I)]
print("shift note present:", len(has_note), "names a move:", len(named), "none/not known:", len(has_note) - len(named))
print("  the 11:", [t[:30] for c, t in has_note if not (t.strip() and not re.match(r'^(none|not known|n/?a)', t.strip(), re.I))])
# C1-F3: EN5 paired cold opens ep1 vs ep2
by = collections.defaultdict(dict)
for c in cards:
    by[c["series"]][c["episode"]] = c
pairs = [(s, d[1], d[2]) for s, d in by.items() if 1 in d and 2 in d and avl(d[1]) is not None and avl(d[2]) is not None and avp(d[1]) is True and avp(d[2]) is True]
lo = sum(1 for s, a, b in pairs if avl(a) > avl(b)); sh = sum(1 for s, a, b in pairs if avl(a) < avl(b)); eq = sum(1 for s, a, b in pairs if avl(a) == avl(b))
print("EN5 paired (both measured):", len(pairs), "ep1 longer", lo, "shorter", sh, "equal", eq)
pairs2 = [(s, a, b) for s, a, b in pairs if a["confidence"] != "synopsis" and b["confidence"] != "synopsis"]
print("  without synopsis cards:", len(pairs2), sum(1 for s,a,b in pairs2 if avl(a) > avl(b)))
# C1-F6: lines
tl = [c for c in cards if timed(c)]
print("timed:", len(tl), "lines:", sum(T(c)["n_lines"] for c in tl), "by confidence:",
      {k: sum(T(c)["n_lines"] for c in tl if c["confidence"] == k) for k in ("subtitles", "transcript", "synopsis")},
      collections.Counter(c["confidence"] for c in tl))
