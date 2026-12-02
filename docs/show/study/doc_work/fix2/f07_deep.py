from base import *
d1 = [c for c in e1 if deep(c)]
print(len(d1))
for c in d1:
    op, ed = songs(c) if timed(c) else (None, None)
    print(f"{c['series'][:34]:34s} {c['confidence'][:3]} avant={avp(c)} len={avl(c)} op_gap_start={op['start_s'] if op else None} fw={C(c,'first_wrongness')} end={C(c,'ending_kind')}")
