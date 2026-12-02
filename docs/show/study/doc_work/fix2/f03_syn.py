from base import *
syn = [c for c in cards if c["confidence"] == "synopsis"]
print("synopsis cards:", len(syn), "ep1:", sum(c["episode"]==1 for c in syn), "comps:", sum(comp(c) for c in syn))
print("synopsis with avant length:", [(c["series"], c["episode"], avl(c)) for c in syn if avl(c) is not None])
print("synopsis with any timing number:", [(c["series"], c["episode"], {k: v for k, v in T(c).items() if num(v) is not None}) for c in syn if any(num(v) is not None for v in T(c).values())])
def L(cs):
    return q(avl(c) for c in cs if avp(c) is True)
st = lambda c: c["confidence"] in ("subtitles", "transcript")
for ep in (1, 2, 3):
    cs = [c for c in cards if c["episode"] == ep]
    print("ep", ep, "all:", L(cs), "| sub/transcript:", L([c for c in cs if st(c)]))
print("eps 2-3 all:", L(e23), "| sub:", L([c for c in e23 if st(c)]))
print("comps ep1 all:", L(c1), "| sub:", L([c for c in c1 if st(c)]))
bins = [(0,30),(31,60),(61,100),(101,150),(151,200),(201,10**9)]
for nm, cs in (("all", e1), ("sub", [c for c in e1 if st(c)])):
    v = [avl(c) for c in cs if avp(c) is True and avl(c) is not None]
    print(nm, "bins", [sum(1 for x in v if a <= x <= b) for a, b in bins], len(v))
for job in ("world_narration", "everyday_intro", "inciting_incident", "gag_sketch", "mystery_image", "mood_or_scenery", "flashforward"):
    for nm, cs in (("all", e1), ("sub", [c for c in e1 if st(c)])):
        v = [avl(c) for c in cs if C(c, "avant_job") == job and avp(c) is True]
        print(f"  {job:18s} {nm}: {q(v)}")
yy = [c for c in cards if "yuki yuna" in c["series"].lower()]
for c in yy:
    print(c["episode"], c["confidence"], avl(c), C(c, "avant_job"), [s.get("url", "")[:90] for s in c.get("sources", [])])
