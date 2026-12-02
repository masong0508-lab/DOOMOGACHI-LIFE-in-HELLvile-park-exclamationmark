from base import *
by = collections.defaultdict(dict)
for c in cards: by[c["series"]][c["episode"]] = c
full3 = {s: d for s, d in by.items() if set(d) == {1, 2, 3}}
print("series with all three:", len(full3))
for end in ("cliffhanger", "gag_button", "new_normal", "ominous_hint"):
    ss = [d for d in full3.values() if C(d[1], "ending_kind") == end]
    rel = [(C(d[2], "relation_to_ep1"), C(d[3], "relation_to_ep1")) for d in ss]
    twice = sum(1 for a, b in rel if a == b == "same_format_new_case")
    once = [(a, b) for a, b in rel if (a == "same_format_new_case") != (b == "same_format_new_case")]
    other_of_once = collections.Counter(b if a == "same_format_new_case" else a for a, b in once)
    serial2 = sum(1 for a, b in rel if a == b == "continues_serial")
    print(f"{end:14s} n={len(ss)} twice={twice} once={len(once)} {dict(other_of_once)} serial both={serial2} none={sum(1 for a,b in rel if 'same_format_new_case' not in (a,b))}")
# EN4
nl = [s for s, d in by.items() if 1 in d and C(d[1], "lead_type") == "newcomer"]
print("newcomer ep1 series:", len(nl), "with all three:", sum(1 for s in nl if s in full3), "missing:", [s for s in nl if s not in full3])
r2_full = sum(1 for s in nl if s in full3 and C(by[s][2], "lead_type") == "resident")
with2 = [s for s in nl if 2 in by[s]]
r2_any = sum(1 for s in with2 if C(by[s][2], "lead_type") == "resident")
print("resident by ep2 (all three):", r2_full, "of", sum(1 for s in nl if s in full3), "| any with ep2:", r2_any, "of", len(with2))
