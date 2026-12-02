"""Loader for the second fix pass of ANIME_STRUCTURE_STUDY.md (scratch, not part of the study)."""
import collections, csv, json, os, sys, statistics as st

REPO = "/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark"
sys.path.insert(0, os.path.join(REPO, "docs/show/study"))
_argv = sys.argv
sys.argv = sys.argv[:1]
import digest as D  # noqa: E402
import codebook as B  # noqa: E402
sys.argv = _argv
os.chdir(REPO)
D.CARDS = os.path.join(REPO, "docs/show/study/cards")
cards, _ = D.load()
T, S, num, q, songs = D.T, D.S, D.num, D.q, D.songs
comp = lambda c: any(k in c["series"].lower() for k in D.COMPS)
deep = lambda c: any(k in c["series"].lower() for k in D.COMPS_DEEP)

rows = list(csv.DictReader(open(os.path.join(REPO, "show/build/anime_study/digest/codes.csv"))))
for r in rows:
    r["episode"] = int(r["episode"])
    for d, (_, multi, _c) in B.BOOK.items():
        if multi:
            r[d] = r[d].split("|")
codes = {(r["series"], r["episode"]): r for r in rows}
for c in cards:
    c["_codes"] = codes[(c["series"], c["episode"])]


def C(c, d):
    return c["_codes"][d]


def has(c, d, code):
    v = C(c, d)
    return code in v if isinstance(v, list) else v == code


def timed(c):
    return num(T(c).get("n_lines")) is not None


def full(c):
    rt = c.get("runtime_min")
    return rt is None or (num(rt) is not None and rt >= 21)


def mmss(s):
    s = round(s)
    return f"{s // 60}:{s % 60:02d}"


def avp(c):
    return (S(c).get("avant") or {}).get("present")


def avl(c):
    return num((S(c).get("avant") or {}).get("length_s"))


e1 = [c for c in cards if c["episode"] == 1]
e23 = [c for c in cards if c["episode"] in (2, 3)]
c1 = [c for c in e1 if comp(c)]
rest1 = [c for c in e1 if not comp(c)]


def find(name, ep):
    m = [c for c in cards if name.lower() in c["series"].lower() and c["episode"] == ep]
    if len(m) != 1:
        raise SystemExit(f"find {name!r} ep {ep}: {[c['series'] for c in m]}")
    return m[0]
