#!/usr/bin/env python3
"""lipsync.py - mouth shapes for the main title, from the song's own note list.

    python3 pilot_proof/song/lipsync.py [OUT.h]        (default: pilot_proof/scenes/title_lip.h)
    python3 pilot_proof/song/lipsync.py --check        exit 1 when the header is out of date

Reads PHRASES and SYL from huggle_up.py (never edits it; needs only the standard library) and
writes one mouth shape and one openness value per frame for each group of singers:
    LEAD   the lead voice (also sings the "all" and "both sides" lines)
    GANG   the townsfolk answers (hee hee, hello, who's there, hey) and the group lines
    CHOIR  the solemn choir of the intro, and the group lines
    SHADE  the other side of the Wall (only the "both sides" lines)
    ANY    anyone at all
The song runs at 180 bpm, so one beat is 10 frames at 30 fps and frame = beat * 10.

A sung syllable is onset | nucleus | coda. The vowel (nucleus) lands ON the note, as singers
do it: the onset consonant takes the frame or two before the note, the coda the last frame or
two of it. A diphthong (I = aɪ, A = eɪ, O = oʊ, W = aʊ) opens on its first vowel and closes to
its second in the last third of the note.
"""
import ast
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "huggle_up.py")
DEFAULT_OUT = os.path.join(HERE, "..", "scenes", "title_lip.h")
FPB = 10

REST, MBP, FV, EE, AH, OH, OO, ER, CONS = range(9)
NAMES = ["LV_REST", "LV_MBP", "LV_FV", "LV_EE", "LV_AH", "LV_OH", "LV_OO", "LV_ER", "LV_CONS"]
# vowel -> (shape, openness 0..1, glide shape or None)
VOWEL = {
    "i": (EE, 0.55, None), "ɪ": (EE, 0.45, None), "ɛ": (EE, 0.70, None), "e": (EE, 0.65, None),
    "æ": (AH, 0.90, None), "ɑ": (AH, 1.00, None), "a": (AH, 1.00, None), "ʌ": (AH, 0.75, None),
    "ɔ": (OH, 0.85, None), "o": (OH, 0.80, None), "u": (OO, 0.45, None), "ʊ": (OO, 0.50, None),
    "ə": (ER, 0.45, None), "ɚ": (ER, 0.45, None), "ɜ": (ER, 0.50, None),
    "I": (AH, 0.95, EE), "A": (EE, 0.75, EE), "O": (OH, 0.85, OO), "W": (AH, 0.95, OO), "Y": (OH, 0.85, EE),
}
TWO = {"aɪ": "I", "eɪ": "A", "oʊ": "O", "aʊ": "W", "ɔɪ": "Y"}
LIPS = set("mbp")
TEETH = set("fv")
ROUND = set("wɹʃʧʤ")


def load():
    """PHRASES, SYL and the voice-group names, read from huggle_up.py without importing it
    (importing would pull in the audio kit)."""
    src = open(SRC, encoding="utf-8").read()
    tree = ast.parse(src)
    env = {}
    want = {"SYL", "LEAD", "DBL", "GANG", "CHOIR", "ALLV", "BOTH", "HOOKV", "PHRASES", "BEATS", "HUG2", "TURN0", "BR0", "END0", "BPM"}
    for node in tree.body:
        if isinstance(node, ast.Assign):
            names = []
            for t in node.targets:
                if isinstance(t, ast.Name):
                    names.append(t.id)
                elif isinstance(t, ast.Tuple):
                    names += [e.id for e in t.elts if isinstance(e, ast.Name)]
            if names and any(n in want for n in names):
                code = compile(ast.Module(body=[node], type_ignores=[]), SRC, "exec")
                try:
                    exec(code, env)
                except Exception:      # an assignment that needs something we do not have
                    pass
    missing = [k for k in ("SYL", "PHRASES", "BEATS") if k not in env]
    if missing:
        raise SystemExit(f"lipsync: could not read {missing} from {SRC}")
    return env


def parse_phrase(start, text):
    out, t = [], float(start)
    for tok in text.split():
        parts = tok.split(":")
        if parts[0] == "r":
            t += float(parts[1])
            continue
        d, syl = float(parts[1]), parts[2]
        out.append((t, d, syl.rstrip("-"), syl == "~"))
        t += d
    return out


def cons_shape(c):
    if not c:
        return None
    ch = c[-1] if c[-1] not in "ˈˌ" else (c[-2] if len(c) > 1 else "")
    if ch in LIPS:
        return MBP
    if ch in TEETH:
        return FV
    if ch in ROUND:
        return OO
    return CONS


def nucleus(n):
    stress = "ˈ" in n
    n = n.replace("ˈ", "").replace("ˌ", "")
    n = TWO.get(n, n)
    key = n[0] if n else "ə"
    shape, op, glide = VOWEL.get(key, (ER, 0.5, None))
    if len(n) > 1 and glide is None:       # a written-out diphthong we do not know: glide to its last vowel
        glide = VOWEL.get(n[-1], (None,))[0]
    return shape, min(1.0, op * (1.12 if stress else 0.92)), glide


def tracks(env):
    n = int(round(env["BEATS"] * FPB))
    who_tracks = {
        env["LEAD"]: ["LEAD"], env["DBL"]: ["LEAD"], env["GANG"]: ["GANG"], env["CHOIR"]: ["CHOIR"],
        env["ALLV"]: ["LEAD", "GANG", "CHOIR"], env["BOTH"]: ["LEAD", "GANG", "CHOIR", "SHADE"],
    }
    T = {k: ([REST] * n, [0] * n) for k in ("LEAD", "GANG", "CHOIR", "SHADE", "ANY")}

    kind = {k: [""] * n for k in T}       # what holds each frame: v vowel, c coda, o onset

    def put(names, f, shape, op, what="v"):
        """what: v (vowel) and c (coda) always write; o (onset) takes a free frame, the second
        frame of a two-frame coda, or - for a lip closure (m b p f v), which must be seen - any frame."""
        if not 0 <= f < n:
            return
        for k in names + ["ANY"]:
            v, o = T[k]
            if what == "o" and kind[k][f]:
                lips = shape in (MBP, FV)
                coda_pair = kind[k][f] == "c" and f > 0 and kind[k][f - 1] == "c"
                if not (lips or coda_pair):
                    continue
            v[f], o[f], kind[k][f] = shape, int(round(max(0.0, min(1.0, op)) * 255)), what

    last = {}
    for start, who, text in env["PHRASES"]:
        names = who_tracks[who]
        for (t, d, syl, mel) in parse_phrase(start, text):
            f0, f1 = int(round(t * FPB)), int(round((t + d) * FPB))
            if mel:                        # same syllable carried on: keep the vowel
                shape, op, glide = last.get(who, (AH, 0.7, None))
                for f in range(f0, f1):
                    put(names, f, shape, op * 0.9)
                continue
            ph = env["SYL"].get(syl)
            if ph is None:
                raise SystemExit(f"lipsync: syllable {syl!r} has no phonemes in SYL")
            on, nu, co = ph.split("|")
            shape, op, glide = nucleus(nu)
            last[who] = (shape, op, glide)
            length = f1 - f0
            cs = cons_shape(co)
            coda_f = 0 if cs is None else (2 if length >= 8 else 1)
            end_v = f1 - coda_f
            for f in range(f0, end_v):
                u = (f - f0) / max(1, end_v - f0)
                o = op * (1.0 if u < 0.15 else 1.0 - 0.22 * (u - 0.15) / 0.85)   # a held note relaxes a little
                if f == f0 and length >= 3:
                    o *= 0.7                                                    # the jaw opens over two frames
                sh = shape
                if glide is not None and u >= 0.67 and length >= 5:
                    sh, o = glide, o * 0.6
                put(names, f, sh, o)
            for f in range(end_v, f1):
                put(names, f, cs, 0.10 if cs == MBP else 0.25, "c")
            os_ = cons_shape(on)
            if os_ is not None:
                for f in range(f0 - (2 if len(on.replace("ˈ", "")) > 1 else 1), f0):
                    put(names, f, os_, 0.0 if os_ == MBP else 0.22, "o")
    return n, T


def render(env):
    n, T = tracks(env)
    L = ["/* title_lip.h - GENERATED by pilot_proof/song/lipsync.py from the song's note list. Do not edit:",
         " * change the song (song/huggle_up.py) and run  python3 pilot_proof/song/lipsync.py  again.",
         " * One mouth shape (LV_*) and one openness (0..255) per frame, per group of singers. */",
         "#ifndef TITLE_LIP_H", "#define TITLE_LIP_H",
         f"#define LIP_FRAMES {n}",
         "enum { " + ", ".join(NAMES) + " };"]
    for k in ("LEAD", "GANG", "CHOIR", "SHADE", "ANY"):
        v, o = T[k]
        for nm, arr in (("LIPV_" + k, v), ("LIPO_" + k, o)):
            L.append(f"static const unsigned char {nm}[LIP_FRAMES] = {{")
            for i in range(0, n, 30):
                L.append("    " + ",".join(str(x) for x in arr[i:i + 30]) + ",")
            L.append("};")
    L += ["/* shape and openness (0..1) of a group at a frame of the title; rest outside the song */",
          "static inline int lip_shape(const unsigned char *v, int f) { return (f < 0 || f >= LIP_FRAMES) ? LV_REST : v[f]; }",
          "static inline float lip_open(const unsigned char *o, int f) { return (f < 0 || f >= LIP_FRAMES) ? 0.0f : o[f] / 255.0f; }",
          "/* 1 while the group has a note within `pad` frames of f (for breathing in before a line, eyes to the listener) */",
          "static inline int lip_singing(const unsigned char *v, int f, int pad) {",
          "    for (int k = f - pad; k <= f + pad; k++) if (k >= 0 && k < LIP_FRAMES && v[k] != LV_REST) return 1;",
          "    return 0; }",
          "#endif", ""]
    return "\n".join(L), n, T


def main():
    env = load()
    text, n, T = render(env)
    args = sys.argv[1:]
    if args and args[0] == "--check":
        out = args[1] if len(args) > 1 else DEFAULT_OUT
        cur = open(out, encoding="utf-8").read() if os.path.exists(out) else ""
        if cur != text:
            print(f"lipsync: {out} is out of date; run python3 pilot_proof/song/lipsync.py")
            sys.exit(1)
        print("lipsync: up to date")
        return
    out = args[0] if args else DEFAULT_OUT
    open(out, "w", encoding="utf-8").write(text)
    sung = {k: sum(1 for x in T[k][0] if x != REST) for k in T}
    print(f"wrote {os.path.normpath(out)}: {n} frames; frames with a mouth shape: " + ", ".join(f"{k} {v}" for k, v in sung.items()))


if __name__ == "__main__":
    main()
