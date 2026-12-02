from base import *
# C1-F1: long opening songs in episode 1 (full-length timed cards, digest's song rule)
ops = []
for c in e1:
    if timed(c) and full(c):
        op, ed = songs(c)
        if op:
            ops.append((c, op))
print("ep1 full timed with an OP gap:", len(ops))
lng = [(c, o) for c, o in ops if o["length_s"] >= 95]
print("long (>=95 s):", len(lng))
allst = q([o["start_s"] for c, o in lng]); print(" all long start:", allst, [mmss(allst[k]) for k in ("q1","median","q3")])
aft = [(c, o) for c, o in lng if avp(c) is True]
st_ = q([o["start_s"] for c, o in aft]); print(" after a cold open:", len(aft), st_, [mmss(st_[k]) for k in ("q1","median","q3")])
print(" op_position after_avant among long:", sum(1 for c,o in lng if S(c).get("op_position")=="after_avant"))
sh = q([o["start_s"] for c, o in ops if o["length_s"] < 95]); print(" shorter:", sh, mmss(sh["median"]))
# the 6 long songs not after a cold open
print(" not after cold open:", [(c["series"][:30], avp(c), o["start_s"]) for c, o in lng if avp(c) is not True])
