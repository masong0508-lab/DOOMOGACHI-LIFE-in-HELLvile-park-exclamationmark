#!/usr/bin/env python3
"""Huggle Up! - the main title song of BOREagotchi TIME! in HELLVILE PARK... (ep101).

180 BPM, E flat major, 70 bars + a 3.5-bar end pose = 294 beats = 2,940 frames = 1:38.0.
One beat is 10 frames at 30 fps, so the picture (pilot_proof/scenes/title.c) counts in
bars and beats and needs no bar map.

    intro 1-8 | verse 9-24 | pre-chorus 25-32 | chorus 33-48 |
    post-chorus 49-62 = the HUGGLE motif (the owner's pad1.mid, C minor, as a waltz), TWICE
    (owner, 2026-12-02: "extend that moment with a repeat of the motif once more"): the
    first time the town sings it, the second time the other side of the Wall joins in |
    ending bridge 63-70 | end pose 71-73.5

Built with the show's audio kit (show/audio/kit) and the singing voice (show/audio/voice:
perform.py, the performance model, drives sing_render.py, Kokoro-82M + WORLD; see
docs/show/SINGING_VOICE.md). Binaries: sh show/tools/fetch_audio_assets.sh

    show/build/venv/bin/python pilot_proof/song/huggle_up.py [OUT_DIR] [--vox-only] [--no-vox] [--remix]
        [--vox-gain=0.5] [--levels]

Writes OUT_DIR/huggle_up.wav (master, 48 kHz), bus_*.wav, vox_*.wav (the dry vocal stems),
vox_plan.json (every breath group the voices sing), vox_levels.json (the vocal against the band per
section), lyrics.json (every sung syllable with its time), midi/, qa.txt. --remix reuses the band
(raw_stems.npz); the vocals are cached by content in vox_cache/. --vox-gain=0.5 adds half of the
performance's level curve (the A/B option; off by default). Measure the lead: pilot_proof/song/vox_check.py.
"""
import hashlib
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SHOW = os.path.join(REPO, "show")
BUILD = os.environ.get("SHOW_BUILD") or os.path.join(SHOW, "build")
KOK = os.path.join(BUILD, "models", "kokoro")
os.environ.setdefault("KIT_ASSETS", os.path.join(BUILD, "kit_assets"))
os.environ.setdefault("KIT_CACHE", os.path.join(BUILD, "cache", "kit"))
os.environ.setdefault("KOKORO_MODELS", KOK)
os.environ.setdefault("KOKORO_VOICES", os.path.join(KOK, "voices"))
os.environ.setdefault("KOKORO_SRC", os.path.join(KOK, "kokoro-fp32.onnx"))
sys.path.insert(0, os.path.join(SHOW, "audio"))
sys.path.insert(0, os.path.join(SHOW, "audio", "voice"))

import numpy as np  # noqa: E402

import kit  # noqa: E402
from kit import qa, theory  # noqa: E402
from kit.core import note as N, stereo  # noqa: E402

BPM = 180.0
SPB = 60.0 / BPM
SR = 48000
BEATS = 294.0
HUG2, TURN0, BR0, END0 = 216.0, 240.0, 248.0, 280.0     # the motif again; the turnaround; the bridge; the end pose


def prog(start, seq):
    out, t = [], float(start)
    for d, sym in seq:
        out.append((t, float(d), sym))
        t += d
    return out


VERSE8 = [(4, "Eb"), (4, "Bb/D"), (4, "Cm"), (4, "Gm/Bb"), (4, "Ab"), (4, "Eb/G"), (4, "Fm7"), (4, "Bb")]
CHO_A = [(4, "Eb"), (2, "Ab"), (2, "Bb"), (4, "Cm7"), (2, "Ab"), (2, "Bb")]
INTRO = prog(0, [(8, "Cm"), (4, "Ab"), (4, "Bb"), (8, "Cm"), (4, "Ab"), (4, "Bb")])
VERSE = prog(32, VERSE8 + VERSE8)
PRE = prog(96, [(4, "Ab"), (4, "Bb"), (4, "Gm7"), (4, "Cm"), (4, "Fm7"), (4, "Gm7"), (4, "Ab"), (4, "Bb")])
CHORUS = prog(128, CHO_A + [(4, "Ab"), (4, "Bb"), (4, "Gm7"), (4, "Cm")]
              + CHO_A + [(4, "Ab"), (4, "Bb"), (4, "G"), (4, "G7")])
HUG8 = [(3, "Cm"), (3, "Cm"), (3, "Fm7"), (3, "Bb7"), (3, "Abmaj7"), (3, "Ab"), (3, "Bb7sus4"), (3, "Eb")]
HUG = prog(192, HUG8 + HUG8)
TURN = prog(TURN0, [(4, "Eb"), (4, "Eb7")])
BRIDGE = prog(BR0, [(4, "Ab"), (4, "Bb"), (4, "Gm7"), (4, "Cm7"), (4, "Ab"), (4, "Bb"), (4, "Cb"), (4, "Db")])
END = prog(END0, [(4, "Eb"), (10, "Eb")])
ALL_CHORDS = INTRO + VERSE + PRE + CHORUS + HUG + TURN + BRIDGE + END

# the owner's motif (pad1.mid; core/music/common/motifs.dms MOTIF_HUGGLE), at pitch
HUGGLE = "C5:1 Bb4:1 G4:1 C5:1 Bb4:1 G4:1 Bb4:1 Ab4:1 F4:1 Bb4:1 Ab4:1 F4:1 Ab4:1 G4:1 Eb4:1 C4:3 " \
         "C5:1 Bb4:1 Ab4:1 Eb4:2.25"
HOOK = "G4:.5 G4:.5 Bb4:.5 G4:.5 Eb5:1"          # BORE-a-got-chi LIFE
RIFF = "C3:.5 C3:.5 Eb3:.5 C3:.5 C3:1 Gb3:1"     # the HOOK turned dark (intro guitar)

# ------------------------------------------------------------------ the lyric
# syllable -> onset|nucleus|coda in Kokoro (misaki) symbols
SYL = {
    "Hee": "h|ˈi|", "hee": "h|ˈi|", "HA": "h|ˈɑ|", "LAND": "l|ˈæ|nd",
    "Good": "ɡ|ˈʊ|d", "morn": "m|ˈɔ|ɹ", "ing": "n|ɪ|ŋ", "Ha": "h|ˈɑ|", "ha": "h|ɑ|", "land": "l|ˈæ|nd",
    "The": "ð|ə|", "the": "ð|ə|", "sky": "sk|ˈaɪ|", "is": "|ɪ|z", "made": "m|ˈeɪ|d",
    "can": "k|ˈæ|n", "dy": "d|i|",
    "five": "f|ˈI|v", "hun": "h|ˈʌ|n", "dred": "dɹ|ə|d", "friend": "fɹ|ˈɛ|nd", "ly": "l|i|",
    "neigh": "n|ˈeɪ|", "bors": "b|ɚ|z",
    "and": "|ə|nd", "paint": "p|ˈA|nt", "al": "|ˈɔ|l", "ways": "w|A|z", "han": "h|ˈæ|n",
    "Some": "s|ˈʌ|m", "some": "s|ˈʌ|m", "bo": "b|ˌɑ|", "new": "n|ˈu|", "in": "|ɪ|n", "town": "t|ˈaʊ|n",
    "hel": "h|ə|", "lo": "l|ˈO|",
    "Here's": "h|ˈɪ|ɹz", "here's": "h|ˈɪ|ɹz", "your": "j|ʊ|ɹ", "muf": "m|ˈʌ|", "fin": "f|ɪ|n", "key": "k|ˈi|",
    "We": "w|i|", "we": "w|i|", "saved": "s|ˈeɪ|vd", "a": "|ə|", "lit": "l|ˈɪ|", "tle": "d|ə|l",
    "egg": "|ˈɛ|ɡ", "for": "f|ɔ|ɹ", "you": "j|ˈu|",
    "what's": "w|ˈʌ|ts", "side": "s|ˈaɪ|d", "We'll": "w|ˈi|l", "see": "s|ˈi|",
    "Knock": "n|ˈɑ|k", "knock": "n|ˈɑ|k", "Who's": "h|ˈu|z", "there": "ð|ˈɛ|ɹ", "No": "n|ˈoʊ|",
    "Just": "ʤ|ˈʌ|st", "just": "ʤ|ʌ|st", "wea": "w|ˈɛ|", "ther": "ð|ɚ|", "Oh": "|ˈO|", "wait": "w|ˈA|t",
    "it's": "|ˈɪ|ts", "our": "|ˈW|ɹ",
    "Bore": "b|ˈɔ|ɹ", "got": "ɡ|ˈɑ|", "chi": "ʧ|i|", "time": "t|ˈI|m", "Life": "l|ˈI|f",
    "Feed": "f|ˈi|d", "it": "|ɪ|t", "hug": "h|ˈʌ|ɡ", "watch": "w|ˈɑ|ʧ", "run": "ɹ|ˈʌ|n",
    "Half": "h|ˈæ|f", "park": "p|ˈɑ|ɹk", "all": "|ˈɔ|l", "fun": "f|ˈʌ|n",
    "Smile": "sm|ˈI|l", "smile": "sm|ˈI|l", "There's": "ð|ɛ|ɹz", "no": "n|ˈʌ|", "thing": "θ|ɪ|ŋ",
    "to": "t|ə|", "here": "h|ˈɪ|ɹ",
    "Love": "l|ˈʌ|v", "love": "l|ˈʌ|v", "year": "j|ˈɪ|ɹ",
    "Clean": "kl|ˈi|n", "hold": "h|ˈO|ld", "tight": "t|ˈI|t",
    "It": "|ɪ|t", "won't": "w|ˈO|nt", "bite": "b|ˈI|t", "ya": "j|u|", "well": "w|ˈɛ|l", "might": "m|ˈI|t",
    "When": "w|ɛ|n", "lan": "l|ˈæ|n", "terns": "t|ɚ|nz", "go": "ɡ|oʊ|", "out": "|ˈaʊ|t",
    "what": "w|ʌ|t", "do": "d|ˈu|",
    "Hug": "h|ˈʌ|", "gle": "ɡ|ə|", "lup": "l|ˈʌ|p", "Snug": "sn|ˈʌ|", "All": "|ˈɔ|l", "of": "|ə|v",
    "us": "|ʌ|s", "IN": "|ˈɪ|n", "dy's": "d|i|z", "OUT": "|ˈaʊ|t",
    "where": "w|ɛ|ɹ", "past": "p|ˈæ|st", "pad": "p|ˈæ|d", "locks": "l|ɑ|ks", "hum": "h|ˈʌ|",
    "ming": "m|ɪ|ŋ", "uh": "|ə|", "long": "l|ˈɔ|ŋ",
    "So": "s|ˈoʊ|", "set": "s|ˈɛ|t", "one": "w|ˈʌ|n", "more": "m|ˈɔ|ɹ", "place": "pl|ˈeɪ|s", "at": "|æ|t",
    "ta": "t|ˈeɪ|", "ble": "b|ə|l", "who": "h|u|", "ev": "|ˈɛ|", "er": "v|ɚ|", "er's": "v|ɚ|z", "next": "n|ˈɛ|kst",
    "hey": "h|ˈA|",
}
# how a syllable is shown in the captions when it differs from its key
SHOW_AS = {"ya": "you", "uh": "a", "ha": "Ha", "HA": "HA!", "LAND": "LAND!", "lup": "up"}

LEAD, DBL, GANG, CHOIR, ALLV, BOTH = "lead", "lead+dbl", "gang", "choir", "all", "both sides"
HOOKV = "G4:.5:Bore- G4:.5:a- Bb4:.5:got- G4:.5:chi Eb5:1:Life"

# (start beat, who sings, "PITCH:BEATS:syllable ..."), a trailing - = the word goes on, ~ = same syllable
PHRASES = [
    # ---- intro: the solemn choir
    (0, CHOIR, "C4:2:Hee C4:2:Hee Eb4:2:Hee D4:2:Hee"),
    (8, CHOIR, "C4:1:hee Eb4:1:hee F4:1:hee G4:1:hee Ab4:2:HA Bb4:2:HA C5:5:LAND"),
    # ---- verse
    (32, LEAD, "G4:1:Good Bb4:1:morn- G4:1:ing F4:.5:Ha- G4:.5:ha- Bb4:2:land"),
    (38, GANG, "Bb4:.5:hee r:.5 D5:.5:hee"),
    (39.5, LEAD, "G4:.5:The C5:1:sky Bb4:.5:is G4:1:made G4:.5:of Bb4:1:can- G4:2:dy"),
    (48, LEAD, "Ab4:1:five Ab4:.5:hun- Ab4:.5:dred C5:1:friend- Bb4:1:ly G4:1:neigh- G4:1:bors"),
    (55, LEAD, "F4:.5:and F4:.5:the Ab4:1:paint F4:.5:is Ab4:1:al- Ab4:.5:ways C5:1:han- Bb4:2:dy"),
    (64, LEAD, "G4:1:Some- Bb4:1:bo- G4:1:dy F4:.5:new G4:.5:in Bb4:2:town"),
    (70, GANG, "Bb4:.5:hel- D5:1:lo"),
    (72, LEAD, "C5:1:Here's Bb4:.5:your G4:1:muf- G4:.5:fin Bb4:1:here's G4:.5:your Bb4:1.5:key"),
    (79.5, LEAD, "G4:.5:We Ab4:1.5:saved Ab4:.5:a C5:1:lit- Bb4:1:tle G4:1:egg F4:1:for G4:2:you"),
    (88, LEAD, "Ab4:1:what's F4:1:in- Ab4:2:side Bb4:1:We'll D5:3:see"),
    # ---- pre-chorus: the knock-knock joke, three times
    (96, LEAD, "C5:1:Knock C5:1:knock"),
    (98, GANG, "Bb4:1:Who's C5:1:there"),
    (100, LEAD, "D5:1:No- Bb4:1:bo- F4:1:dy"),
    (104, LEAD, "D5:1:Knock D5:1:knock"),
    (106, GANG, "Bb4:1:Who's D5:1:there"),
    (108, LEAD, "C5:.5:Just C5:.5:the C5:1:wea- G4:1:ther"),
    (112, LEAD, "Eb5:1:Knock Eb5:1:knock Eb5:1:knock Eb5:1:knock"),
    (116, GANG, "Bb4:1:Who's D5:1:there Bb4:1:Who's D5:1:there"),
    (120, LEAD, "C5:1:Oh C5:1:wait Eb5:1:it's Eb5:1:just D5:2.5:our"),
    # ---- chorus: owner 2026-12-02, sing BOREagotchi Life on all four hooks.
    (128, DBL, HOOKV),
    (132, DBL, "C5:.5:Feed C5:.5:it Bb4:.5:hug G4:.5:it F4:.5:watch F4:.5:it G4:1:run"),
    (136, DBL, HOOKV),
    (140, DBL, "C5:.5:Half C5:.5:the Bb4:.5:park G4:.5:and F4:.5:all G4:.5:the Bb4:1:fun"),
    (144, DBL, "C5:1:Smile C5:1:smile C5:1.5:smile"),
    (147.5, DBL, "Bb4:.5:There's D5:1:no- D5:.5:thing C5:.5:to D5:1:see Bb4:1:here"),
    (152, DBL, "D5:1:Love- Bb4:1:ly D5:1:love- Bb4:1:ly Eb5:1:wea- D5:.5:ther C5:.5:all C5:2:year"),
    (160, DBL, HOOKV),
    (164, DBL, "C5:.5:Clean C5:.5:it Bb4:.5:love G4:.5:it F4:.5:hold F4:.5:it G4:1:tight"),
    (168, DBL, HOOKV),
    (172, DBL, "C5:.5:It C5:.5:won't Bb4:.5:bite G4:.5:ya F4:.5:well G4:.5:it Bb4:1:might"),
    (176, DBL, "C5:.5:When C5:.5:the C5:1:lan- C5:1:terns Bb4:.5:all Ab4:.5:go Bb4:3:out"),
    (185, DBL, "G4:1:here's B4:1:what D5:1:we D5:2.5:do"),
    # ---- post-chorus: THE HUGGLE (the owner's motif, at pitch, in his rhythm), everybody
    (192, ALLV, "C5:1:Hug- Bb4:1:gle- G4:1:lup C5:1:Hug- Bb4:1:gle- G4:1:lup"),
    (198, ALLV, "Bb4:1:Snug- Ab4:1:gle- F4:1:lup Bb4:1:Snug- Ab4:1:gle- F4:1:lup"),
    (204, ALLV, "Ab4:1:All G4:1:of Eb4:1:us C4:3:IN"),
    (210, ALLV, "C5:1:No- Bb4:1:bo- Ab4:1:dy's Eb4:2.25:OUT"),
    # ---- and again: this time the other side of the Wall sings it too
    (216, BOTH, "C5:1:Hug- Bb4:1:gle- G4:1:lup C5:1:Hug- Bb4:1:gle- G4:1:lup"),
    (222, BOTH, "Bb4:1:Snug- Ab4:1:gle- F4:1:lup Bb4:1:Snug- Ab4:1:gle- F4:1:lup"),
    (228, BOTH, "Ab4:1:All G4:1:of Eb4:1:us C4:3:IN"),
    (234, BOTH, "C5:1:No- Bb4:1:bo- Ab4:1:dy's Eb4:2.25:OUT"),
    # ---- ending bridge
    (248, LEAD, "C5:1:Some- C5:1:where Eb5:1:past D5:1:the D5:1:paint C5:.5:and Bb4:.5:the D5:1:pad- Bb4:1:locks"),
    (256, LEAD, "Bb4:1:some- Bb4:.5:bo- Bb4:.5:dy's D5:1:hum- C5:1:ming Bb4:.5:uh- C5:2.5:long"),
    (263.5, LEAD, "Ab4:.5:So C5:1:set C5:.5:one C5:.5:more Eb5:1:place D5:.5:at C5:.5:the D5:1:ta- Bb4:1:ble"),
    (271, DBL, "Bb4:1:for Eb5:1:who- Eb5:1.5:ev- Eb5:1.5:er Db5:1:who- Db5:1:ev- Db5:2:er's"),
    (280, ALLV, "Eb5:2:next G4:.5:Bore- G4:.5:a- Bb4:.5:got- G4:.5:chi Eb5:6:time"),
]

# voice name, octave shift, pan, (f0 range: the old singer only; the singing renderer reads each voice's
# measured band from show/audio/voice/singing_voices.json), seed. Only voices marked "ok" there may sing.
# The first cast's af_nova, af_sky, am_puck, am_fenrir and am_onyx are named like commercial TTS voices
# and wait for the owner's decision; their parts are recast (docs/show/SINGING_VOICE.md).
V_LEAD = [("af_heart", 0, 0.0, None, 1)]
V_DBL = [("af_river", 0, 0.0, None, 1)]          # a second singer on the lead's performance (seed 1), take 1:
# same decisions, other sizes and timing. Measured against af_heart singing it again: no copied hiss
# (hiss correlation 0.0 against 0.56), hiss 7.8 dB under the vowels (2.2), 13.9 cents from the lead (median)
V_GANG = [("bf_isabella", 0, -0.55, None, 3), ("bf_emma", 0, 0.55, None, 4), ("af_jessica", 0, -0.25, None, 5),
          ("am_eric", -12, 0.3, None, 6), ("am_michael", -12, -0.4, None, 7), ("am_liam", -12, 0.45, None, 8)]
# the other side: three low voices, an octave under the tune, from screen right (where Hellvile is)
V_SHADE = [("bm_lewis", -12, 0.75, None, 9), ("am_adam", -12, 0.55, None, 10), ("bm_daniel", -12, 0.9, None, 11)]
WHO = {LEAD: [("lead", V_LEAD)], DBL: [("lead", V_LEAD), ("dbl", V_DBL)], GANG: [("gang", V_GANG)],
       CHOIR: [("choir", V_GANG + V_DBL)],
       ALLV: [("lead", V_LEAD), ("dbl", V_DBL), ("gang", V_GANG)],
       BOTH: [("lead", V_LEAD), ("dbl", V_DBL), ("gang", V_GANG), ("gang", V_SHADE)]}


def parse_phrase(start, text):
    """-> [(t0 beat, dur beats, midi, syllable key, word_end, melisma)]"""
    out, t = [], float(start)
    for tok in text.split():
        parts = tok.split(":")
        if parts[0] == "r":
            t += float(parts[1])
            continue
        p, d, syl = N(parts[0]), float(parts[1]), parts[2]
        mel = syl == "~"
        cont = syl.endswith("-")
        out.append((t, d, p, syl.rstrip("-"), not cont, mel))
        t += d
    return out


def lyric_events():
    ev = []
    for start, who, text in PHRASES:
        for (t, d, p, syl, wend, mel) in parse_phrase(start, text):
            if not mel:
                ev.append(dict(beat=t, dur=d, t=round(t * SPB, 4), frame=int(round(t * 10)), midi=p,
                               syl=SHOW_AS.get(syl, syl), word_end=wend, who=who))
    return ev


def lyric_lines():
    """One caption per sung phrase: (start s, end s, text); gang answers in brackets."""
    out = []
    for start, who, text in PHRASES:
        ph = [x for x in parse_phrase(start, text) if not x[5]]
        words, cur = [], ""
        for (t, d, p, syl, wend, mel) in ph:
            cur += SHOW_AS.get(syl, syl)
            if wend:
                words.append(cur); cur = ""
        if cur:
            words.append(cur)
        line = " ".join(words)
        if who == GANG:
            line = "(" + line + ")"
        if who == BOTH:
            line = line + "  (both sides)"
        t0, t1 = ph[0][0] * SPB, (ph[-1][0] + ph[-1][1]) * SPB
        out.append((t0, max(t1, t0 + 0.6), line))
    return out


def write_srt(path):
    def ts(x):
        ms = int(round(x * 1000)); return f"{ms // 3600000:02d}:{ms // 60000 % 60:02d}:{ms // 1000 % 60:02d},{ms % 1000:03d}"
    L = lyric_lines()
    with open(path, "w") as fh:
        for i, (t0, t1, line) in enumerate(L):
            if i + 1 < len(L):
                t1 = min(t1, L[i + 1][0] - 0.02) if L[i + 1][0] > t0 + 0.3 else t1
            fh.write(f"{i + 1}\n{ts(t0)} --> {ts(t1)}\n{line}\n\n")


# ------------------------------------------------------------------ the vocal
# How the voice sings a syllable where that differs from SYL (captions and lip sync read SYL). Singers
# keep a full vowel where speech reduces it. Measured: the reduced "to" (p147) came out whispered, no
# pitch at all, and the second "the" in "and the padlocks" (p248) faded 58 cents flat; sung as "too" and
# "thuh" both are within 35 cents of the note (docs/show/SINGING_VOICE.md).
SUNG = {"to": "t|u|", "the": "ð|ʌ|", "The": "ð|ʌ|"}
TAKE = {"dbl": 1}                 # the double sings take 1 of the lead's performance: same decisions, other sizes
VOX_KEY = "sing1"                 # bump to re-render every vocal


def vocal_parts():
    """{(stem, voice tuple): [(phrase index, start, who, text), ...]} in song order: one singer per part."""
    parts = {}
    for pi, (start, who, text) in enumerate(PHRASES):
        for stem, voices in WHO[who]:
            for vt in voices:
                parts.setdefault((stem, vt), []).append((pi, start, who, text))
    return parts


def sung_notes(start, text, octv, SNote):
    """The singer's notes for one phrase: WRITTEN lengths (the performance model sets the note ends)."""
    notes = []
    for (t, d, p, syl, wend, mel) in parse_phrase(start, text):
        if mel:
            notes.append(SNote(t * SPB, (t + d) * SPB, p + octv, "", "", "", "", melisma=True))
            continue
        on, nu, co = SUNG.get(syl, SYL[syl]).split("|")
        notes.append(SNote(t * SPB, (t + d) * SPB, p + octv, syl, on, nu, co, word_end=wend, vib=1.0))
    return notes


def render_vocals(n_samples, cache_dir, log=print, gain=0.0, plan_out=None):
    """Every vocal part, sung by show/audio/voice/sing_render.py (Kokoro + WORLD, driven by the performance
    model perform.py). Per part (one voice in one stem) the phrases are grouped into breaths
    (perform.plan_breaths: phrases less than half a beat apart are one breath, one render); each group
    knows when the singer's previous group ended and the next starts, which decides the breath noise
    before it (lead only) and a catch breath taken from a long last note. Paste as before: peak 0.5,
    6 ms fades, sample 0 at the group's first note - 0.4 s, the part's pan. gain = strength of the
    performance's level curve (0 = off; 0.5 is the A/B option, --vox-gain=0.5)."""
    import sing_render as vox
    from perform import perform, plan_breaths
    os.makedirs(cache_dir, exist_ok=True)
    vdir = os.path.join(SHOW, "audio", "voice")
    code = hashlib.sha1(b"".join(open(os.path.join(vdir, f), "rb").read() for f in (
        "perform.py", "sing_render.py", "singer.py", "kokoro_voice.py"))).hexdigest()[:12]
    kv = None
    stems = {k: np.zeros((n_samples, 2)) for k in ("lead", "dbl", "gang", "choir")}
    plan, t_all, n_new, sung_new = [], time.time(), 0, 0.0
    for (stem, vt), plist in vocal_parts().items():
        voice, octv, pan, _rng, seed = vt
        take = TAKE.get(stem, 0)
        vox.check_voice(voice)
        rows, by_pi = [], {}
        for pi, start, who, text in plist:
            ph = parse_phrase(start, text)
            by_pi[pi] = (start, text)
            rows.append(dict(id=pi, who=stem, t0=ph[0][0] * SPB, t1=(ph[-1][0] + ph[-1][1]) * SPB,
                             last_note_s=ph[-1][1] * SPB))
        groups = plan_breaths(rows, BPM)
        prev_end = None
        for gi, g in enumerate(groups):
            notes = []
            for pi in g["ids"]:
                notes += sung_notes(*by_pi[pi], octv, vox.SNote)
            next_start = groups[gi + 1]["t0"] if gi + 1 < len(groups) else None
            perf = perform(notes, bpm=BPM, seed=seed, take=take, prev_end=prev_end, next_start=next_start)
            breath = stem == "lead"
            key = hashlib.sha1(json.dumps([VOX_KEY, code, vox.voice_table()[voice], stem, voice, octv, seed, take,
                                           breath, gain,
                                           [by_pi[pi] for pi in g["ids"]],
                                           [n.onset + "|" + n.nucleus + "|" + n.coda for n in notes],
                                           None if prev_end is None else round(prev_end, 4),
                                           None if next_start is None else round(next_start, 4)],
                                          ensure_ascii=False).encode()).hexdigest()[:16]
            fn = os.path.join(cache_dir, f"{key}.npz")
            if os.path.exists(fn):
                z = np.load(fn)
                y, t0, meta = z["y"], float(z["t0"]), json.loads(str(z["meta"]))
            else:
                if kv is None:
                    from kokoro_voice import KokoroVoice
                    kv = KokoroVoice()
                t1 = time.time()
                y, t0, info = vox.sing(notes, voice=voice, bpm=BPM, seed=seed, take=take, prev_end=prev_end,
                                       next_start=next_start, breath=breath, gain=gain, kv=kv,
                                       cache_dir=os.path.join(cache_dir, "kokoro"))
                y = np.asarray(y, dtype=np.float32)
                meta = dict(shift=info["shift"], offset=info["offset"], breath=info["breath"],
                            capped=info["perf"].meta["capped"], vibrato_notes=info["perf"].meta["vibrato_notes"],
                            seconds=round(time.time() - t1, 1))
                np.savez(fn, y=y, t0=t0, meta=json.dumps(meta))
                n_new += 1
                sung_new += notes[-1].t1 - notes[0].t0
                beats = "+".join(f"{by_pi[pi][0]:g}" for pi in g["ids"])
                log(f"  vox {stem:5s} {voice:11s} {beats:14s} {meta['seconds']:5.1f}s")
            plan.append(dict(stem=stem, voice=voice, octave=octv, seed=seed, take=take,
                             beats=[by_pi[pi][0] for pi in g["ids"]], t0=round(notes[0].t0, 3),
                             t1=round(notes[-1].t1, 3), breath_kind=g["breath"], **meta))
            prev_end = perf.sound1
            # a gang is never perfectly together: a few ms of scatter, fixed per voice
            jit = 0.0 if stem in ("lead", "dbl") else ((seed * 37) % 23 - 11) * 0.0012
            i0 = int(round((t0 + jit) * SR))
            y = np.asarray(y, dtype=np.float64)
            pk = np.abs(y).max()
            if pk > 0:
                y = y / pk * 0.5
            fl = min(len(y) // 2, int(0.006 * SR))          # no click where a phrase starts or stops
            if fl > 0:
                y[:fl] *= np.linspace(0, 1, fl); y[-fl:] *= np.linspace(1, 0, fl)
            if i0 < 0:
                y, i0 = y[-i0:], 0
            y = y[:max(0, n_samples - i0)]
            th = (pan + 1) * np.pi / 4
            stems[stem][i0:i0 + len(y), 0] += y * np.cos(th) * np.sqrt(2)
            stems[stem][i0:i0 + len(y), 1] += y * np.sin(th) * np.sqrt(2)
    if plan_out:
        with open(plan_out, "w") as fh:
            json.dump(dict(version=VOX_KEY, code=code, gain=gain, groups=plan), fh, indent=1, ensure_ascii=False)
    log(f"vocals: {len(plan)} breath groups, {n_new} rendered ({sung_new:.0f} s of score) in {time.time() - t_all:.0f}s")
    return stems


# ------------------------------------------------------------------ the band
def root(sym, octave):
    return theory.bass_note(sym, octave)


def build():
    s = kit.Score(bpm=BPM, key="Eb", mode="major", bars=74, title="Huggle Up!", tail_beats=6)
    for name, bar, bars in (("intro", 0, 8), ("verse", 8, 16), ("pre-chorus", 24, 8), ("chorus", 32, 16),
                            ("huggle", 48, 14), ("bridge", 62, 8), ("end", 70, 4)):
        s.section(name, bar, bars)
    for c in ALL_CHORDS:
        s.chord_at(*c)

    # ---------------- drums ---------------------------------------------------
    dk = kit.make("drums_pop", kick_tune=58.27,
                  pans={42: 0.25, 44: 0.25, 46: 0.3, 41: -0.5, 43: -0.35, 45: -0.15, 47: 0.1, 48: 0.3,
                        50: 0.45, 49: -0.45, 57: 0.5, 51: 0.4, 54: 0.35, 70: -0.35})
    kick, snare, clap, hats, toms, cym, perc = (s.track(n, inst=dk, role="drums", drum=True)
                                               for n in ("kick", "snare", "clap", "hats", "toms", "cymbals", "perc"))

    def roll(t0, t1, v0, v1, step=0.25, p=38, tr=None):
        n = int(round((t1 - t0) / step))
        for i in range(n):
            (tr or snare).add(t0 + i * step, step, p, v0 + (v1 - v0) * i / max(1, n - 1))

    def tomfill(t0, keys=(48, 47, 45, 43), step=0.25, v=0.85):
        for i, k in enumerate(keys):
            toms.add(t0 + i * step, step, k, v + 0.03 * i)

    # intro 1-4: half-time, heavy and bare; 5-8: the band
    for t in (0, 8):
        kick.add(t, 1, 36, 0.9)
    cym.add(0, 4, 49, 0.6)
    roll(14, 16, 0.3, 0.8)
    tomfill(15, (45, 45, 43, 41))
    kick.pattern("x...x...x...x...", 36, start=16, bars=4, v=0.95)
    snare.pattern("....x.......x...", 38, start=16, bars=2, v=0.95)
    hats.pattern("o.x.o.x.o.x.o.x.", 42, start=16, bars=3, v=0.6)
    snare.pattern("x...x...x...x...", 38, start=24, bars=1, v=0.85)
    roll(28, 30, 0.6, 0.8, step=0.5)
    roll(30, 31, 0.7, 0.9)
    tomfill(31)
    cym.add(16, 4, 49, 0.95); cym.add(16, 4, 57, 0.7); cym.add(24, 4, 57, 0.8)
    # verse: the bounce
    kick.pattern("x.....x.x.......", 36, start=32, bars=16, v=0.9)
    snare.pattern("....x.......x...", 38, start=32, bars=16, v=0.85)
    hats.pattern("X.x.X.x.X.x.X.x.X.x.X.x.X.x.X.o.", 42, start=32, bars=16, v=0.48, accent_v=0.66)
    perc.pattern("....x.......x...", 54, start=64, bars=8, v=0.45)
    perc.pattern("x.x.x.x.x.x.x.x.", 70, start=64, bars=8, v=0.3)
    for t in (63, 63.5, 63.75):
        snare.add(t, 0.25, 38, 0.7)
    roll(94, 95, 0.6, 0.85)
    tomfill(95)
    cym.add(32, 4, 49, 0.9); cym.add(64, 4, 57, 0.75)
    # pre-chorus: the build, with the knocks in the kit
    kick.pattern("x...x...x...x...", 36, start=96, bars=8, v=0.93)
    snare.pattern("....x.......x...", 38, start=96, bars=4, v=0.88)
    snare.pattern("x...x...x...x...", 38, start=112, bars=2, v=0.85)
    roll(120, 124, 0.7, 0.85, step=0.5)
    roll(124, 127, 0.45, 0.95)
    tomfill(127)
    hats.pattern("x.x.x.x.x.x.x.x.", 42, start=96, bars=4, v=0.5)
    hats.pattern("o.o.o.o.o.o.o.o.", 46, start=112, bars=3, v=0.5)
    for t in (96, 97, 104, 105, 112, 113, 114, 115):
        toms.add(t, 0.5, 45, 0.95); clap.add(t, 0.5, 39, 0.8)
    cym.add(96, 4, 49, 0.9); cym.add(112, 4, 57, 0.8)
    # chorus: four on the floor
    kick.pattern("x...x...x...x...", 36, start=128, bars=16, v=0.97)
    snare.pattern("....x.......x...", 38, start=128, bars=14, v=0.95)
    clap.pattern("....x.......x...", 39, start=128, bars=14, v=0.9)
    hats.pattern("..o...o...o...o.", 46, start=128, bars=15, v=0.6)
    hats.pattern("x.xgx.xgx.xgx.xg", 42, start=128, bars=15, v=0.42, ghost_v=0.25)
    perc.pattern("xxxxxxxxxxxxxxxx", 70, start=128, bars=15, v=0.36)
    tomfill(159)
    snare.pattern("x...x...x...x...", 38, start=184, bars=1, v=0.9)
    for t in (188, 189, 190):
        snare.add(t, 0.5, 38, 0.92)
    tomfill(190.5, (48, 48, 47, 47, 45, 43))
    for t, k, v in ((128, 49, 1.0), (128, 57, 0.8), (136, 57, 0.6), (144, 49, 0.9), (150, 57, 0.75),
                    (160, 49, 0.95), (168, 57, 0.6), (176, 49, 0.9), (184, 57, 0.8)):
        cym.add(t, 4, k, v)
    # the huggle: a fast fairground waltz, eight cells of three beats
    for k in range(16):
        c = 192 + 3 * k
        again = k >= 8                                     # the second time round: bigger
        kick.add(c, 1, 36, 1.0)
        if again:
            kick.add(c + 2.5, 0.5, 36, 0.7)
        for b in (1, 2):
            snare.add(c + b, 0.5, 38, 0.78 if again else 0.7); clap.add(c + b, 0.5, 39, 0.85 if again else 0.78)
        for e in range(12 if again else 6):
            st = 0.25 if again else 0.5
            perc.add(c + e * st, st, 54, 0.5 if (e * st) in (1.0, 2.0) else (0.26 if again else 0.32))
        if again:
            cym.add(c, 3, 57 if k % 2 else 49, 0.7)
    tomfill(209, (48, 47, 45, 43)); tomfill(233, (48, 47, 45, 43))
    tomfill(214.5, (45, 45, 43, 43, 41, 41), v=0.8)       # into the second time
    cym.add(192, 4, 49, 1.0); cym.add(192, 4, 57, 0.8); cym.add(204, 4, 57, 0.85); cym.add(213, 4, 49, 0.9)
    cym.add(HUG2, 4, 49, 1.0); cym.add(HUG2, 4, 57, 0.9)
    # turnaround
    kick.pattern("x...x...x...x...", 36, start=TURN0, bars=2, v=0.95)
    snare.pattern("....x.......x...", 38, start=TURN0, bars=1, v=0.92)
    roll(TURN0 + 4, TURN0 + 6, 0.7, 0.85, step=0.5)
    tomfill(TURN0 + 6, (50, 48, 48, 47, 47, 45, 43, 41))
    cym.add(TURN0, 4, 49, 0.9)
    # ending bridge: half-time, then the build
    kick.pattern("x.........x.....", 36, start=BR0, bars=4, v=0.85)
    snare.pattern("........x.......", 38, start=BR0, bars=4, v=0.8)
    hats.pattern("x...x...x...x...", 42, start=BR0, bars=4, v=0.4)
    kick.pattern("x...x...x...x...", 36, start=BR0 + 16, bars=4, v=0.95)
    snare.pattern("....x.......x...", 38, start=BR0 + 16, bars=2, v=0.9)
    hats.pattern("x.x.x.x.x.x.x.x.", 42, start=BR0 + 16, bars=2, v=0.5)
    snare.pattern("x...x...x...x...", 38, start=BR0 + 24, bars=1, v=0.88)
    roll(BR0 + 28, BR0 + 30, 0.7, 0.85, step=0.5)
    roll(BR0 + 30, BR0 + 31, 0.6, 0.95)
    tomfill(BR0 + 31)
    cym.add(BR0, 4, 57, 0.6); cym.add(BR0 + 16, 4, 49, 0.85); cym.add(BR0 + 24, 4, 57, 0.9)
    # end pose
    for t, v in ((END0, 0.52), (END0 + 2, 0.48), (END0 + 2.5, 0.57), (END0 + 3, 0.66), (END0 + 3.5, 0.78), (END0 + 4, 1.0)):
        kick.add(t, 0.5, 36, v); snare.add(t, 0.5, 38, v * 0.95)
    cym.add(END0, 2, 49, 0.35); cym.add(END0 + 4, 5, 49, 1.0); cym.add(END0 + 4, 5, 57, 0.9)

    # ---------------- timpani, bell (the solemn intro; the last chord) -----------
    timp = s.track("timpani", inst=kit.make("timpani"), role="bass", program=47)
    for t, p in ((0, "C2"), (2, "C2"), (4, "C2"), (6, "C2"), (8, "Ab2"), (10, "Ab2"), (12, "Bb2")):
        timp.add(t, 1.9, p, 0.85)
    for i in range(6):
        timp.add(13 + i * 0.5, 0.5, "Bb2", 0.5 + 0.08 * i)
    timp.add(16, 2, "C2", 1.0); timp.add(END0 + 4, 4, "Eb2", 1.0); timp.add(END0, 2, "Eb2", 0.48)
    for k in range(8):                                     # the second time: a drum under every cell
        timp.add(HUG2 + 3 * k, 2.6, root(HUG8[k][1], 2), 0.8)
    bell = s.track("bell", inst=kit.make("tubular"), role="lead", program=14)
    for t, p in ((0, "C4"), (8, "Ab3")):
        bell.add(t, 6, p, 0.8)
    bell.add(END0 + 4, 6, "Eb4", 0.7)
    for k in (0, 2, 4, 6, 7):                              # and bells
        bell.add(HUG2 + 3 * k, 3, root(HUG8[k][1], 3) + 12, 0.6)

    # ---------------- bass --------------------------------------------------------
    bass = s.track("bass", inst=kit.make("pick_bass", t60=2.0, bright=0.5), role="bass", program=33)
    slap = s.track("slap", inst=kit.make("slap_bass", gain=0.55), role="bass", program=36)
    for b0 in (16, 20):
        bass.seq(RIFF, start=b0, v=0.92, transpose=-12, gate=0.9)
    for t, p in ((24, "Ab1"), (28, "Bb1")):
        for k in range(8):
            bass.add(t + k * 0.5, 0.45, p, 0.8 + 0.02 * k)
    for (t, d, c) in VERSE:
        R = root(c, 2)
        pat = [(0, 0, .9), (.5, 0, .7), (1, 12, .8), (1.5, 0, .7), (2, 0, .88), (2.5, 7, .72), (3, 12, .8), (3.5, 7, .72)]
        for (a, iv, v) in pat:
            bass.add(t + a, 0.44, R + iv, v, "pop" if iv == 12 else "")
    for (t, d, c) in PRE:
        R = root(c, 2)
        for k in range(8):
            bass.add(t + k * 0.5, 0.45, R, 0.78 + 0.02 * k + 0.1 * (t - 96) / 32)
    for (t, d, c) in CHORUS:
        R = root(c, 2)
        for k in range(int(d * 2)):
            slap.add(t + k * 0.5, 0.45, R + (12 if k % 2 else 0), 0.92 if k % 2 == 0 else 0.8,
                     "pop" if k % 2 else "slap")
    for (t, d, c) in HUG:
        R = root(c, 2)
        bass.add(t, 1.3, R, 0.95)
        bass.add(t + 2, 0.9, R + 7, 0.78)
    for k in range(8):
        bass.add(TURN0 + k * 0.5, 0.45, N("Eb2"), 0.85)
    for k, p in enumerate(("Eb2", "Eb2", "F2", "F2", "G2", "G2", "G2", "Ab2")):
        bass.add(TURN0 + 4 + k * 0.5, 0.45, p, 0.85)
    for (t, d, c) in BRIDGE[:4]:
        bass.add(t, 3.7, root(c, 2), 0.8)
    for (t, d, c) in BRIDGE[4:]:
        R = root(c, 2)
        for k in range(8):
            bass.add(t + k * 0.5, 0.45, R, 0.85 + 0.01 * k)
    bass.add(END0, 1.8, "Eb2", 1.0)
    bass.seq("G2:.5 G2:.5 Bb2:.5 G2:.5", start=END0 + 2, v=0.95, gate=0.9)
    bass.add(END0 + 4, 6, "Eb2", 1.0); bass.add(END0 + 4, 6, "Eb1", 0.8)

    # ---------------- DOOM guitar (the Hellvile side of the band) -------------------
    gtr = s.track("guitar", inst=kit.make("doom_guitar", level=0.2), role="harmony", program=30)
    gtr.chromatic_ok = True
    GR = {"Eb": N("Eb2"), "F": N("F2"), "G": N("G2"), "Ab": N("Ab2"), "Bb": N("Bb2"), "C": N("C3"),
          "Cb": N("B2"), "Db": N("Db3")}

    def gr(sym):
        r = sym[:2] if len(sym) > 1 and sym[1] == "b" else sym[:1]
        return GR[r]

    for b0 in (16, 20):
        for (a, d, p, art) in ((0, .5, "C3", "mute"), (.5, .5, "C3", "mute"), (1, .5, "Eb3", "mute"),
                               (1.5, .5, "C3", "mute"), (2, 1, "C3", "open"), (3, 1, "Gb3", "open")):
            gtr.add(b0 + a, d * 0.95, p, 0.92, art)
    for t, p in ((24, "Ab2"), (28, "Bb2")):
        for k in range(8):
            gtr.add(t + k * 0.5, 0.48, p, 0.8 + 0.02 * k, "open" if k == 0 else "mute")
    for (t, d, c) in PRE[4:]:
        for k in range(8):
            gtr.add(t + k * 0.5, 0.48, gr(c), 0.7 + 0.02 * k + 0.02 * (t - 112), "mute")
    for (t, d, c) in CHORUS:
        for k in range(int(d * 2)):
            art = "open" if k == 0 and d >= 4 else "mute"
            gtr.add(t + k * 0.5, 0.48 if art == "mute" else 0.95, gr(c), 0.85 if k % 2 == 0 else 0.72, art)
    for (t, d, c) in HUG:
        gtr.add(t, 2.7, gr(c), 0.92, "open")
    gtr.add(TURN0, 1.9, GR["Eb"], 0.95, "open"); gtr.add(TURN0 + 2, 1.9, GR["Eb"], 0.9, "open")
    for k in range(8):
        gtr.add(TURN0 + 4 + k * 0.5, 0.48, GR["Eb"], 0.8, "mute")
    for (t, d, c) in BRIDGE[4:6]:
        for k in range(8):
            gtr.add(t + k * 0.5, 0.48, gr(c), 0.78 + 0.015 * k, "mute")
    for (t, d, c) in BRIDGE[6:]:
        gtr.add(t, 3.9, gr(c), 1.0, "open")
    gtr.add(END0, 1.9, N("Eb3"), 1.0, "open")
    for k in range(4):
        gtr.add(END0 + 2 + k * 0.5, 0.48, N("Eb3"), 0.9, "mute")
    gtr.add(END0 + 4, 6, N("Eb3"), 1.0, "open")

    # ---------------- keys, pads, strings, brass ------------------------------------
    organ = s.track("organ", inst=kit.make("organ"), role="harmony", program=16)
    piano = s.track("piano", inst=kit.make("piano"), role="harmony", program=0)
    pad = s.track("pad", inst=kit.make("warm_pad", gain=0.12, cutoff=1300.0), role="harmony", program=89)
    sawc = s.track("saw_chords", inst=kit.make("supersaw_chords", gain=0.1), role="harmony", program=90)
    vln = s.track("strings", inst=kit.make("violins", gain=0.8), role="harmony", program=48)
    vla = s.track("violas", inst=kit.make("violas", gain=0.7), role="harmony", program=41)
    vcl = s.track("celli", inst=kit.make("celli", gain=0.7), role="harmony", program=42)
    brass = s.track("brass", inst=kit.make("brass", gain=0.13), role="harmony", program=61)
    brass.chromatic_ok = True

    def strings(t, d, c, vel, hi=70):
        v = theory.voice(c, center=hi, n=3)
        vln.chord(t, d, [p for p in v if p >= 58], vel)
        vla.add(t, d, theory.voice(c, center=60, n=1)[0], vel)
        vcl.add(t, d, root(c, 3), vel * 0.9)

    # intro: low strings swell, then stabs with the riff
    for (t, d, c) in INTRO[:3]:
        strings(t, d, c, 0.5 + 0.04 * t, hi=63)
    for t in (16, 20):                      # with the riff: off on beat 4, where its tritone sits
        strings(t, 2.9, "Cm", 0.8)
    for (t, d, c) in INTRO[4:]:
        strings(t, d, c, 0.8)
    for b0 in (16, 20):
        brass.seq(RIFF, start=b0, v=0.85, transpose=12, gate=0.85)
    brass.chord(24, 3.8, theory.voice("Ab", center=68, n=3), 0.85)
    brass.chord(28, 3.6, theory.voice("Bb", center=70, n=3), 0.92)
    # verse: off-beat organ stabs (the bounce); piano and strings join in the second half
    for (t, d, c) in VERSE:
        v = theory.voice(c, center=66, n=3)
        for k in range(int(d)):
            organ.chord(t + k + 0.5, 0.3, v, 0.62)
        if t >= 64:
            pv = theory.voice(c, center=62, n=4)
            for k in range(int(d)):
                piano.chord(t + k, 0.45, pv, 0.62 if k % 2 == 0 else 0.5)
            strings(t, d, c, 0.5)
    brass.chord(95.5, 0.4, theory.voice("Bb", center=70, n=3), 0.85)
    # pre-chorus: held organ and pad, strings climbing
    for i, (t, d, c) in enumerate(PRE):
        organ.chord(t, d * 0.97, theory.voice(c, center=64, n=3), 0.55)
        pad.chord(t, d, theory.voice(c, center=60, n=4), 0.6)
        strings(t, d, c, 0.55 + 0.04 * i, hi=68 + i)
    for t in (96, 97, 104, 105):
        piano.chord(t, 0.4, [N("C2"), N("C3")], 0.9)                  # the knock, low on the piano too
    brass.chord(127, 0.9, theory.voice("Bb7", center=70, n=4), 0.9)
    # chorus
    for (t, d, c) in CHORUS:
        v = theory.voice(c, center=67, n=4)
        for k in range(int(d * 2)):
            piano.chord(t + k * 0.5, 0.42, v, 0.78 if k % 2 == 0 else 0.6)
        piano.add(t, d * 0.9, root(c, 3), 0.7)
        sawc.chord(t, d * 0.98, theory.voice(c, center=72, n=4), 0.75)
        strings(t, d, c, 0.75, hi=72)
    for t, c in ((130, "Eb"), (138, "Cm7"), (162, "Eb"), (170, "Cm7")):     # TIME!
        brass.chord(t, 0.9, theory.voice(c, center=72, n=3), 0.95)
    for t, c in ((148, "Bb"), (150, "Bb")):                                   # NO- ... SEE (the sticker)
        brass.chord(t, 0.45, theory.voice(c, center=72, n=3), 0.9)
    brass.chord(184, 3.6, theory.voice("G", center=67, n=3), 0.8)
    brass.chord(188, 2.4, theory.voice("G7", center=67, n=4), 0.9)
    # the huggle: oom-pah-pah
    for (t, d, c) in HUG:
        v = theory.voice(c, center=65, n=3)
        for b in (1, 2):
            organ.chord(t + b, 0.4, v, 0.7)
            piano.chord(t + b, 0.4, theory.voice(c, center=70, n=3), 0.66)
        piano.add(t, 0.9, root(c, 2), 0.8); piano.add(t, 0.9, root(c, 3), 0.8)
        sawc.chord(t, d * 0.98, theory.voice(c, center=72, n=4), 0.7)
        strings(t, d, c, 0.72, hi=72)
        brass.chord(t, 0.8, theory.voice(c, center=70, n=3), 0.9)
    for (t, d, c) in TURN:
        sawc.chord(t, d * 0.98, theory.voice(c, center=72, n=4), 0.7)
        strings(t, d, c, 0.7, hi=72)
    brass.seq("C5:.5 Bb4:.5 G4:1", start=TURN0 + 1, v=0.9)                    # the head, once more
    brass.seq("C5:.5 Bb4:.5 G4:1", start=TURN0 + 3, v=0.8, transpose=12)
    # bridge: the calm (pad, piano arpeggio), then the build
    for i, (t, d, c) in enumerate(BRIDGE):
        pad.chord(t, d, theory.voice(c, center=62, n=4), 0.6)
        strings(t, d, c, 0.5 if i < 4 else 0.7 + 0.06 * (i - 4), hi=68 if i < 4 else 72)
        v = theory.voice(c, center=64, n=4)
        if i < 4:
            for k in range(8):
                piano.add(t + k * 0.5, 0.6, v[(0, 2, 1, 3, 2, 1, 3, 2)[k]], 0.55 if k else 0.68)
            piano.add(t, 3.5, root(c, 3), 0.6)
        else:
            for k in range(8):
                piano.chord(t + k * 0.5, 0.42, v, 0.7 + 0.02 * (i - 4) if k % 2 == 0 else 0.56)
            sawc.chord(t, d * 0.98, theory.voice(c, center=72, n=4), 0.6 + 0.07 * (i - 4))
    brass.chord(BR0 + 24, 3.8, theory.voice("Cb", center=70, n=3), 0.9)
    brass.chord(BR0 + 28, 3.6, theory.voice("Db", center=72, n=3), 0.95)
    # end pose
    for tr, ctr, n in ((piano, 67, 4), (sawc, 72, 4), (brass, 72, 3)):
        tr.chord(END0, 1.8, theory.voice("Eb", center=ctr, n=n), 0.95)
        tr.chord(END0 + 4, 5.5, theory.voice("Eb", center=ctr, n=n), 1.0)
    strings(END0, 1.8, "Eb", 0.85, hi=74); strings(END0 + 4, 6, "Eb", 0.9, hi=75)
    brass.seq("G4:.5 G4:.5 Bb4:.5 G4:.5", start=END0 + 2, v=0.95, gate=0.85)
    piano.seq("[G3,G4]:.5 [G3,G4]:.5 [Bb3,Bb4]:.5 [G3,G4]:.5", start=END0 + 2, v=0.9, gate=0.85)
    piano.chord(END0 + 4, 6, [N("Eb2"), N("Eb3")], 0.9)

    # ---------------- the tune, doubled (it must read even on a phone) ----------------
    glock = s.track("glock", inst=kit.make("glock_real", gain=0.55), role="lead", program=9)
    chip = s.track("chip_lead", inst=kit.make("chip_p25", gain=0.1), role="lead", program=80)
    calliope = s.track("calliope", inst=kit.make("organ"), role="lead", program=19)
    mbox = s.track("musicbox", inst=kit.make("musicbox"), role="lead", program=10)
    for tr in (glock, chip, calliope, mbox):
        tr.chromatic_ok = True
    for start, who, text in PHRASES:
        if who in (GANG, CHOIR):
            continue
        for (t, d, p, syl, wend, mel) in parse_phrase(start, text):
            if 128 <= t < 192 or t >= END0:
                glock.add(t, min(d, 1.0), p + 12, 0.6)
            elif 32 <= t < 96:
                glock.add(t, min(d, 1.0), p + 12, 0.42)
            if 192 <= t < TURN0:
                glock.add(t, min(d, 1.5), p + 12, 0.7)
                chip.add(t, d * 0.9, p + 12, 0.8)
                calliope.add(t, d * 0.92, p + 12, 0.75)
                calliope.add(t, d * 0.92, p, 0.6)
                if t >= HUG2:                                  # the other side's band: the tune, low, on their guitar
                    gtr.add(t, d * 0.95, p - 24, 0.9, "single open")
                    chip.add(t, d * 0.9, p + 24, 0.5)
    for b0 in (128, 136, 160, 168):
        chip.seq(HOOK, start=b0, v=0.7, transpose=12, gate=0.9)
    mbox.seq("C6:1 Bb5:1 G5:1.6", start=BR0 + 13, v=0.85)     # somebody hums along, far away
    mbox.seq("C6:.5 Bb5:.5 G5:.75", start=END0 + 7.5, v=0.35)  # resolve before the last beep
    beep = s.track("beep", inst=kit.make("chip_p12", gain=0.2), role="lead", program=80)
    beep.chromatic_ok = True
    beep.add(END0 + 10.0, 0.22, N("C7"), 0.9)                  # "beep."

    # ---------------- GBA arps ----------------------------------------------------------
    arp = s.track("chip_arp", inst=kit.make("chip_p25", gain=0.06, env=(12, -1, 4)), role="harmony", program=80)
    for (t, d, c) in VERSE[8:] + CHORUS[:-2] + BRIDGE[4:]:
        v = theory.voice(c, center=78, n=4)
        seqn = [v[0], v[1], v[2], v[3], v[2], v[1]]
        for k in range(int(d * 4)):
            arp.add(t + k * 0.25, 0.2, seqn[k % 6], 0.8 if k % 4 == 0 else 0.65)

    # ---------------- FX -------------------------------------------------------------------
    fx = s.track("fx", inst=kit.make("fx"), role="fx")
    fx.add(0, 2, N("C1"), 0.8, fx="impact")
    fx.add(8, 8, 56, 0.5, fx="riser", pitched=N("C3"))
    fx.add(14, 2, 60, 0.55, fx="revcymbal")
    fx.add(16, 1, N("C1"), 0.85, fx="impact", seed=2)
    fx.add(28, 4, 60, 0.5, fx="revcymbal")
    fx.add(112, 16, 56, 0.55, fx="riser", pitched=N("Bb3"))
    fx.add(124, 4, 60, 0.6, fx="revcymbal")
    fx.add(128, 1, N("Eb1"), 0.8, fx="impact", seed=3)
    fx.add(188, 4, 60, 0.5, fx="revcymbal")
    fx.add(192, 1, N("C1"), 0.7, fx="impact", seed=4)
    fx.add(213, 3, 60, 0.5, fx="revcymbal")
    fx.add(HUG2, 1, N("C1"), 0.85, fx="impact", seed=7)
    fx.add(TURN0 + 4, 4, 60, 0.5, fx="downlifter")
    fx.add(BR0 + 16, 16, 56, 0.6, fx="riser", pitched=N("Eb3"))
    fx.add(BR0 + 28, 4, 60, 0.65, fx="revcymbal")
    fx.add(END0, 0.5, N("Eb1"), 0.35, fx="impact", seed=5)
    fx.add(END0 + 4, 1, N("Eb1"), 0.9, fx="impact", seed=6)
    hey = s.track("hey", inst=kit.make("fx"), role="fx")
    for t0 in (19, 23, 131, 139, 163, 171, 215, TURN0, TURN0 + 2):
        hey.add(t0, 0.5, 60, 0.85, fx="hey", voices=12, seed=int(t0))
    return s


def mix(s, stems, vox=None):
    mx = kit.Mixer(s)
    kb = [n.t for n in s.tracks["kick"].notes]
    mx.triggers("kick", kb)
    mx.triggers("kick_big", [t for t in kb if 128 <= t < 192])
    mx.triggers("vox", sorted({x[0] for st, who, tx in PHRASES for x in parse_phrase(st, tx)}))     # the band leans back under every sung note
    sc_soft = dict(source="kick", depth=2.5, attack=3, hold=8, release=110)
    sc_pump = dict(source="kick_big", depth=5.0, attack=3, hold=10, release=150)
    sc_bass = dict(source="kick", depth=4.5, attack=2, hold=15, release=90)
    mx.reverb("plate", kind="plate", rt60=1.5, predelay_ms=18, hp=320, lp=9000, gain_db=-1.0,
              duck=dict(source="kick", depth=3, release=200))
    mx.reverb("hall", kind="hall", rt60=2.4, predelay_ms=28, hp=280, lp=8500, gain_db=-2.0)
    mx.reverb("room", kind="room", rt60=0.5, predelay_ms=2, hp=200, lp=11000, gain_db=-3.0)
    mx.delay("delay", beats=0.75, beats_r=0.5, feedback=0.28, hp=450, lp=5200, gain_db=-4.0,
             duck=dict(source="kick", depth=4, release=180))
    g = stems.get
    D = "drums"
    mx.channel("kick", g("kick"), bus=D, gain_db=1.5,
               eq=[("hp", 28, 2), ("peak", 58, 3.0, 1.1), ("peak", 330, -4.0, 1.2), ("peak", 3800, 2.5, 1.0)],
               comp=dict(thresh=-12, ratio=3, attack=6, release=70, detector="peak"))
    mx.channel("snare", g("snare"), bus=D, gain_db=-3.0,
               eq=[("hp", 110, 2), ("peak", 220, 2.0, 1.2), ("peak", 800, -2.0, 1.0), ("peak", 5500, 2.5, 0.8),
                   ("highshelf", 11000, 1.5)],
               comp=dict(thresh=-14, ratio=3.5, attack=8, release=90, detector="peak"),
               sends={"plate": -12, "room": -10})
    mx.channel("clap", g("clap"), bus=D, gain_db=-7.0, eq=[("hp", 300, 2), ("peak", 1300, 1.5, 1.0)],
               sends={"plate": -9}, width=1.2)
    mx.channel("hats", g("hats"), bus=D, gain_db=-5.0,
               eq=[("hp", 450, 2), ("peak", 2500, -1.5, 1.0), ("highshelf", 10000, 1.5)], sends={"room": -14})
    mx.channel("toms", g("toms"), bus=D, gain_db=-6.0, eq=[("hp", 60, 2), ("peak", 400, -3, 1.0)],
               sends={"room": -8, "plate": -16})
    mx.channel("cymbals", g("cymbals"), bus=D, gain_db=-9.0,
               eq=[("hp", 320, 2), ("peak", 4000, -1.5, 0.8), ("lp", 16000, 2)], sends={"room": -14}, width=1.2)
    mx.channel("perc", g("perc"), bus=D, gain_db=-11.0, eq=[("hp", 500, 2)], sends={"room": -10})
    mx.channel("timpani", g("timpani"), bus=D, gain_db=-3.0, eq=[("hp", 40, 2)], sends={"hall": -8})
    mx.bus(D, comp=dict(thresh=-16, ratio=2.2, attack=12, release=110, knee=6, detector="rms", sc_hp=80),
           parallel=dict(thresh=-32, ratio=8, mix_db=-10), sat=1.5)
    B = "bass"
    mx.channel("bass", g("bass"), bus=B, gain_db=-0.5,
               eq=[("hp", 32, 2), ("peak", 52, -2.0, 1.4), ("peak", 90, 1.5, 0.9), ("peak", 260, -3.0, 1.2),
                   ("peak", 900, 2.0, 1.0), ("lp", 6000, 2)],
               comp=dict(thresh=-18, ratio=4, attack=8, release=80), sat=3.0, sidechain=sc_bass, mono_below=150)
    mx.channel("slap", g("slap"), bus=B, gain_db=-1.0,
               eq=[("hp", 32, 2), ("peak", 52, -2.0, 1.4), ("peak", 85, 1.5, 0.9), ("peak", 280, -3.5, 1.1),
                   ("peak", 550, -2.5, 1.0), ("peak", 2200, 2.5, 1.0), ("lp", 8000, 2)],
               comp=dict(thresh=-18, ratio=4.5, attack=6, release=70, detector="peak"), sat=3.0,
               sidechain=sc_bass, mono_below=150)
    mx.bus(B, mono_below=120)
    M = "music"
    mx.channel("organ", g("organ"), bus=M, gain_db=-9.0,
               eq=[("hp", 180, 2), ("peak", 400, -2, 1.0), ("peak", 2500, 1.5, 0.9)], sends={"room": -10, "plate": -16},
               pan=-0.2, sidechain=sc_soft)
    mx.channel("piano", g("piano"), bus=M, gain_db=-10.0,
               eq=[("hp", 120, 2), ("peak", 280, -3, 1.0), ("peak", 3000, 1.5, 0.8), ("highshelf", 9000, 1.5)],
               comp=dict(thresh=-20, ratio=3, attack=12, release=120), sends={"plate": -16},
               sidechain=sc_soft, width=1.15)
    mx.channel("pad", g("pad"), bus=M, gain_db=-6.0, eq=[("hp", 220, 2), ("peak", 450, -2, 1.0)],
               sends={"hall": -10}, width=1.3, sidechain=sc_soft)
    mx.channel("saw_chords", g("saw_chords"), bus=M, gain_db=-6.0,
               eq=[("hp", 280, 2), ("peak", 600, -2.5, 1.0), ("peak", 3500, 1.0, 0.8)],
               sends={"hall": -12}, width=1.35, sidechain=sc_pump)
    for nm, gdb, pn in (("strings", -3.0, 0.15), ("violas", -6.0, -0.1), ("celli", -7.0, -0.25)):
        mx.channel(nm, g(nm), bus=M, gain_db=gdb, pan=pn,
                   eq=[("hp", 160 if nm != "celli" else 90, 2), ("peak", 400, -2.5, 1.0), ("highshelf", 8000, 2.0)],
                   sends={"hall": -8}, sidechain=sc_soft)
    mx.channel("brass", g("brass"), bus=M, gain_db=-5.0, eq=[("hp", 180, 2), ("peak", 1500, 1.5, 1)],
               sends={"plate": -10}, width=1.2)
    mx.channel("chip_arp", g("chip_arp"), bus=M, gain_db=-12.0, eq=[("hp", 350, 2), ("lp", 9000, 2)],
               sends={"delay": -10}, pan=-0.35)
    mx.channel("guitar", g("guitar"), bus=M, gain_db=-7.0,
               eq=[("hp", 95, 2), ("peak", 250, -2.0, 1.0), ("peak", 2600, -2.0, 1.2), ("lp", 9000, 2)],
               sidechain=dict(source="kick", depth=2.0, release=100))
    mx.bus(M, comp=dict(thresh=-20, ratio=1.8, attack=20, release=150, knee=8, sc_hp=120),
           sidechain=dict(source="vox", depth=2.5, attack=15, hold=140, release=220))
    L = "lead"
    mx.channel("glock", g("glock"), bus=L, gain_db=-9.0, eq=[("hp", 700, 2)], sends={"hall": -10, "delay": -16},
               pan=-0.2)
    mx.channel("chip_lead", g("chip_lead"), bus=L, gain_db=-11.0, eq=[("hp", 400, 2), ("lp", 9000, 2)],
               sends={"delay": -12, "plate": -14}, pan=0.3)
    mx.channel("calliope", g("calliope"), bus=L, gain_db=-13.0, eq=[("hp", 300, 2), ("peak", 3000, 2, 1)],
               sends={"room": -8, "plate": -14}, pan=0.15)
    mx.channel("musicbox", g("musicbox"), bus=L, gain_db=-3.0, eq=[("hp", 500, 2)], sends={"hall": -3, "delay": -8},
               pan=-0.6)
    mx.channel("bell", g("bell"), bus=L, gain_db=-6.0, eq=[("hp", 200, 2)], sends={"hall": -6})
    mx.channel("beep", g("beep"), bus=L, gain_db=-4.0, eq=[("hp", 600, 2)])
    mx.bus(L, comp=dict(thresh=-20, ratio=2, attack=15, release=120))
    F = "fx"
    mx.channel("fx", g("fx"), bus=F, gain_db=-5.0, eq=[("hp", 40, 2)], sends={"hall": -14})
    mx.channel("hey", g("hey"), bus=F, gain_db=-10.0,
               eq=[("hp", 160, 2), ("peak", 300, -2, 1), ("peak", 2800, 2.5, 1)],
               comp=dict(thresh=-16, ratio=4, attack=3, release=60), sends={"plate": -8, "room": -10}, width=1.3)
    if vox:
        V = "vox"
        veq = [("hp", 130, 2), ("peak", 280, -2.5, 1.0), ("peak", 3200, 3.0, 0.9), ("highshelf", 9000, 3.0)]
        mx.channel("vox_lead", vox["lead"], bus=V, gain_db=VOX_DB["lead"], eq=veq,
                   comp=dict(thresh=-22, ratio=4, attack=4, release=90), sends={"plate": -13, "delay": -20})
        mx.channel("vox_dbl", vox["dbl"], bus=V, gain_db=VOX_DB["dbl"], eq=veq,
                   comp=dict(thresh=-22, ratio=4, attack=4, release=90), sends={"plate": -11}, width=1.3)
        mx.channel("vox_gang", vox["gang"], bus=V, gain_db=VOX_DB["gang"],
                   eq=[("hp", 110, 2), ("peak", 300, -2.0, 1.0), ("peak", 2800, 2.5, 0.9), ("highshelf", 9000, 2.0)],
                   comp=dict(thresh=-20, ratio=4, attack=4, release=80), sends={"plate": -9, "room": -10}, width=1.3)
        mx.channel("vox_choir", vox["choir"], bus=V, gain_db=VOX_DB["choir"],
                   eq=[("hp", 90, 2), ("peak", 300, -1.5, 1.0), ("peak", 2500, 1.5, 0.9)],
                   comp=dict(thresh=-20, ratio=3, attack=8, release=120), sends={"hall": -3, "plate": -10}, width=1.4)
        mx.bus(V, comp=dict(thresh=-18, ratio=2.5, attack=6, release=100), gain_db=2.2)   # after the compressors: the level that counts
        # (4.0 with the old singer; the new voice holds its vowels, so it is 1.8 LU louder at the same peak)
    return mx


VOX_DB = {"lead": 8.5, "dbl": 0.0, "gang": -3.0, "choir": -1.7}     # measured (vox_levels.json): the vocal bus sits
# 3.5-4.5 LU under the band where the lead carries the line, 1-2 LU under in the huggle, where the whole town sings
CHAIN = dict(eq=[("hp", 26.0, 2), ("lowshelf", 75.0, 1.0), ("peak", 320.0, -0.8, 0.8),
                 ("peak", 3200.0, -0.3, 0.7), ("highshelf", 11000.0, -0.5)])
SECTIONS = [("intro", 0, 32), ("verse", 32, 96), ("pre-chorus", 96, 128), ("chorus", 128, 192),
            ("huggle", 192, HUG2), ("huggle again", HUG2, TURN0), ("turnaround", TURN0, BR0), ("bridge", BR0, END0),
            ("end", END0, BEATS)]


def vox_levels(mx, n_end):
    """Loudness (pyloudnorm, BS.1770) per section: the vocal bus, the lead vocal's channel and the band (every
    other bus but the reverb returns, which carry voice and band together). Returns rows and a text table."""
    import pyloudnorm as pyln
    meter = pyln.Meter(SR)
    band = sum(v[:n_end] for k, v in mx.bus_out.items() if k not in ("vox", "returns"))
    srcs = dict(vox_bus=mx.bus_out.get("vox"), lead=mx.stems.get("vox_lead"), band=band)
    rows = []
    for name, b0, b1 in SECTIONS:
        a, b = int(b0 * SPB * SR), min(int(b1 * SPB * SR), n_end)
        r = dict(section=name, beats=f"{b0:g}-{b1:g}")
        for k, x in srcs.items():
            if x is None:
                continue
            seg = x[a:b]
            L = meter.integrated_loudness(seg) if np.abs(seg).max() > 1e-6 else float("-inf")
            r[k] = round(float(L), 1) if np.isfinite(L) else None
        for k in ("vox_bus", "lead"):
            if r.get(k) is not None and r.get("band") is not None:
                r[k + "_under_band_lu"] = round(r["band"] - r[k], 1)
        rows.append(r)
    lines = [f"{'section':14s} {'beats':>8s} {'band':>7s} {'vox bus':>8s} {'under':>6s} {'lead':>7s} {'under':>6s}  (LUFS, LU)"]
    for r in rows:
        f = lambda v: "-" if v is None else f"{v:.1f}"  # noqa: E731
        lines.append(f"{r['section']:14s} {r['beats']:>8s} {f(r.get('band')):>7s} {f(r.get('vox_bus')):>8s} "
                     f"{f(r.get('vox_bus_under_band_lu')):>6s} {f(r.get('lead')):>7s} {f(r.get('lead_under_band_lu')):>6s}")
    return rows, "\n".join(lines)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    out = args[0] if args else os.path.join(BUILD, "huggle_up")
    gain = float(next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--vox-gain=")), "0"))
    os.makedirs(out, exist_ok=True)
    t0 = time.time()
    with open(os.path.join(out, "lyrics.json"), "w") as fh:
        json.dump(dict(bpm=BPM, frames_per_beat=10, beats=BEATS, syllables=lyric_events()), fh, indent=1,
                  ensure_ascii=False)
    write_srt(os.path.join(out, "lyrics.srt"))
    if "--lyrics-only" in sys.argv:
        return
    n_total = int(round((BEATS + 6) * SPB * SR))
    if "--vox-only" in sys.argv:
        vox = render_vocals(n_total, os.path.join(out, "vox_cache"), gain=gain,
                            plan_out=os.path.join(out, "vox_plan.json"))
        y = sum(vox.values())
        kit.write_wav(os.path.join(out, "vox_raw.wav"), y / max(1e-9, np.abs(y).max()) * 0.7)
        for k, v in vox.items():
            kit.write_wav(os.path.join(out, f"vox_{k}.wav"), v / max(1e-9, np.abs(v).max()) * 0.7)
        print(f"done in {time.time() - t0:.0f}s")
        return
    s = build()
    s.humanize(timing_ms=4.0, vel=0.05, seed=11,
               tracks=[n for n in s.tracks if n not in ("kick", "fx", "hey", "beep", "timpani")])
    midi = s.export_midi(os.path.join(out, "midi"))
    cache = os.path.join(out, "raw_stems.npz")
    if "--remix" in sys.argv and os.path.exists(cache):
        z = np.load(cache)
        stems = {k: z[k].astype(np.float64) for k in z.files}
    else:
        stems = kit.render_score(s)
        np.savez(cache, **{k: v.astype(np.float32) for k, v in stems.items()})
    n = max(len(v) for v in stems.values())
    vox = None if "--no-vox" in sys.argv else render_vocals(n, os.path.join(out, "vox_cache"), gain=gain,
                                                             plan_out=os.path.join(out, "vox_plan.json"))
    mx = mix(s, stems, vox)
    pre = mx.render()
    if "--levels" in sys.argv:
        print(qa.format_levels(qa.stem_levels(mx.stems)))
    y, mrep = kit.master(pre, target_lufs=-14.0, tp_max=-1.0, chain=CHAIN, verbose=True)
    end = int(round(BEATS * SPB * SR))
    y = y[:end]
    fade = int(0.25 * SR)
    y[-fade:] *= np.linspace(1, 0, fade)[:, None]
    kit.write_wav(os.path.join(out, "huggle_up.wav"), y)
    for k, v in mx.bus_out.items():
        kit.write_wav(os.path.join(out, f"bus_{k}.wav"), v[:end] * 0.5)
    if vox:
        for k, v in vox.items():           # the dry vocal stems (pilot_proof/song/vox_check.py measures the lead)
            kit.write_wav(os.path.join(out, f"vox_{k}.wav"), v[:end] / max(1e-9, np.abs(v).max()) * 0.7)
        lv_rows, lv_txt = vox_levels(mx, end)
        with open(os.path.join(out, "vox_levels.json"), "w") as fh:
            json.dump(dict(vox_db=VOX_DB, sections=lv_rows), fh, indent=1)
        print("vocal against the band, per section:\n" + lv_txt)
    rep = qa.report(y, stems={k: v for k, v in mx.stems.items()}, score=s,
                    path_wav=os.path.join(out, "huggle_up.wav"), png=os.path.join(out, "spectrogram.png"),
                    title="Huggle Up! - main title, 180 BPM, Eb major", ref="jpop")
    rep["master"] = mrep
    rep["midi"] = midi
    with open(os.path.join(out, "qa.txt"), "w") as fh:
        fh.write(qa.format_report(rep) + "\n")
    print(qa.format_report(rep))
    print(f"done in {time.time() - t0:.0f}s -> {out}")


if __name__ == "__main__":
    main()
