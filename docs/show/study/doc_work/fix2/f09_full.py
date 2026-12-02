from base import *
short1 = [c for c in e1 if not full(c)]
print("ep1 under 21 min:", [(c["series"][:25], c.get("runtime_min"), c["confidence"]) for c in short1])
print("ep1 timed:", sum(timed(c) for c in e1), "full timed:", sum(timed(c) and full(c) for c in e1))
F23 = [c for c in e23 if timed(c) and full(c)]
print("eps2-3 full timed:", len(F23), collections.Counter(c["confidence"] for c in F23))
print("eps2-3 timed:", sum(timed(c) for c in e23), "short:", [(c["series"][:25], c["episode"], c.get("runtime_min")) for c in e23 if timed(c) and not full(c)])
fd = lambda c: num(T(c).get("first_dialogue_s"))
for nm, cs in (("ep1 all", e1), ("ep1 cold open", [c for c in e1 if avp(c) is True]), ("ep1 no cold open", [c for c in e1 if avp(c) is not True]), ("eps2-3", e23)):
    v = [fd(c) for c in cs if fd(c) is not None]
    vf = [fd(c) for c in cs if fd(c) is not None and full(c)]
    print(f"{nm:18s} all timed n={len(v)} {q(v)['median']} | full only n={len(vf)} {q(vf)['median'] if vf else None}")
# who has first_dialogue but not timed?
print("first line but not timed:", [(c["series"], c["episode"]) for c in cards if fd(c) is not None and not timed(c)])
# cold-open length bins on full-length cards only
v = [avl(c) for c in e1 if avp(c) is True and avl(c) is not None]
vf = [avl(c) for c in e1 if avp(c) is True and avl(c) is not None and full(c) and timed(c)]
print("ep1 lengths all", len(v), "full timed", len(vf))
print("short cards with lengths:", [(c["series"][:25], avl(c)) for c in e1 if avp(c) is True and avl(c) is not None and not full(c)])
