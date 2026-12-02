#!/usr/bin/env python3
"""Measure where Kokoro's audio sits against its own frames, per voice (the singing renderer needs it).

    show/build/venv/bin/python show/audio/voice/calibrate_voice.py af_heart [am_eric ...] [--write]

The renderer marks voiceless sounds ("s", "h", "t" ...) by the frame plan and maps every vowel
through it, so it must know how far the voice's audio runs ahead of its frames. For af_heart this
was measured as about 65 ms early; another voice can differ, and then the hiss of an "h" lands inside
the vowel or the start of a vowel is played as noise.

Method: the voice sings a fixed line of 22 syllables (every voiceless consonant of the song before
an "ɑ" and after an "æ", 75 ms consonants, 250 ms vowels, one forced pitch inside its band, the
renderer's energy hold). A 2 ms frame counts as hiss when its 3-11 kHz level is above its 80-1500 Hz
level (vowels sit 30-40 dB below that, "s" and "sh" 20-40 dB above). For every "s", "sh" and "ch"
the run of hiss around its token gives two numbers: how early the hiss starts against the token's
start and how early it ends against the token's end (their mean is the voice's lead). The renderer
was tuned and measured with af_heart at -65 ms (singer.OUT_OFFSET), so a voice's offset_s is
-65 ms + (its lead - af_heart's lead): the method only has to see the DIFFERENCE between voices.
(WORLD's pitch tracker cannot be used for this: it finds a pitch straight through the consonants,
because Kokoro is given one there.)

--write stores offset_s (and the details) in singing_voices.json. Only numpy and scipy are used.
"""
from __future__ import annotations

import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_KOK = os.path.join(HERE, "..", "..", "build", "models", "kokoro")
os.environ.setdefault("KOKORO_MODELS", _KOK)
os.environ.setdefault("KOKORO_VOICES", os.path.join(_KOK, "voices"))

import numpy as np  # noqa: E402
from scipy.signal import butter, lfilter  # noqa: E402

from kokoro_voice import SR_K, KokoroVoice  # noqa: E402
import sing_render as R  # noqa: E402
from singer import OUT_OFFSET  # noqa: E402

REF_VOICE = "af_heart"          # the voice the renderer was tuned on, at OUT_OFFSET

FRIC = set("sʃfθh")
STOPS = set("ptkʧ")
CONS = "s ʃ f θ h t k p ʧ s h".split()      # onsets before "ɑ"
CODAS = "s t k f ʃ θ p ʧ s t k".split()     # codas after "æ"
C_FR, V_FR, SP_FR, LEAD, TAIL = 3, 10, 1, 8, 10


def line():
    """tokens and frame durations; kinds: V vowel, F fricative, S stop, M stress mark, P pause."""
    toks, kinds, durs = [], [], []
    for c in CONS:
        for tk, kd, d in ((c, "F" if c in FRIC else "S", C_FR), ("ˈ", "M", 1), ("ɑ", "V", V_FR), (" ", "P", SP_FR)):
            toks.append(tk); kinds.append(kd); durs.append(d)
    for c in CODAS:
        for tk, kd, d in (("ˈ", "M", 1), ("æ", "V", V_FR), (c, "F" if c in FRIC else "S", C_FR), (" ", "P", SP_FR)):
            toks.append(tk); kinds.append(kd); durs.append(d)
    return toks[:-1], kinds[:-1], durs[:-1]


def _level(z, hop, win):
    p = np.concatenate([np.zeros(win // 2), z, np.zeros(win)])
    c = np.concatenate([[0.0], np.cumsum(p ** 2)])
    n = len(z) // hop
    i = np.arange(n) * hop
    return 10 * np.log10((c[i + win] - c[i]) / win + 1e-14)


def measure(voice, kv=None, hz=None):
    """-> dict(offset_s, onset_ms, end_ms, n, ...): the median lead of the frication of every strong
    fricative ("s", "ʃ", "ʧ") over its token, at its start and at its end, and their mean (offset_s)."""
    kv = kv or KokoroVoice()
    toks, kinds, durs = line()
    band = R.voice_band(voice) or (200.0, 330.0)
    k = 2 ** (4 / 12)
    hz = hz or float(np.sqrt(band[0] * band[1]) / k)        # the middle of the band the renderer uses
    allf = [LEAD] + durs + [TAIL]
    nfr = sum(allf)
    f0 = np.full(2 * nfr, hz, dtype=np.float32)
    f0[:2 * (LEAD - 2)] = 0.0
    f0[2 * (nfr - TAIL + 4):] = 0.0
    starts = np.cumsum([LEAD] + durs)[:-1]                   # frame where each token starts
    vow = [(int(s), int(s + d)) for s, d, kd in zip(starts, durs, kinds) if kd in "MV"]

    def n_fn(n):
        for a, b in vow:
            a2, b2 = 2 * a, 2 * b
            pk = max(float(n[max(a2 - 2, 0):a2 + 6].max()), 7.5)
            n[a2:b2] = np.maximum(n[a2:b2], pk - 0.5)
        return n

    y = kv.sing("".join(toks), allf, f0, voice, n_fn=n_fn).astype(np.float64)
    hop, win = int(0.002 * SR_K), int(0.010 * SR_K)          # 2 ms steps, 10 ms windows
    b, a = butter(4, [3000, 11000], btype="band", fs=SR_K)
    hf = _level(lfilter(b, a, y), hop, win)
    b, a = butter(4, [80, 1500], btype="band", fs=SR_K)
    lf = _level(lfilter(b, a, y), hop, win)
    tot = _level(y, hop, win)
    t = np.arange(len(tot)) * hop / SR_K
    loud = tot > np.percentile(tot, 90) - 45.0
    fric = loud & (hf - lf > 0.0)                            # the hiss is louder than the voice's low band
    on_d, end_d = [], []
    for s0, d, tk, kd in zip(starts, durs, toks, kinds):
        if tk not in "sʃʧ" or s0 == starts[0]:
            continue
        t0, t1 = s0 * R.FR, (s0 + d) * R.FR
        near = np.flatnonzero(fric & (t > t0 - 0.20) & (t < t1 + 0.08))
        if len(near) < 5:
            continue
        # the run of frication that overlaps the token best (gaps of up to 6 ms closed)
        runs, r0 = [], near[0]
        for p, q in zip(near[:-1], near[1:]):
            if q - p > 3:
                runs.append((r0, p)); r0 = q
        runs.append((r0, near[-1]))
        a_, b_ = max(runs, key=lambda r: r[1] - r[0])
        on_d.append(t[a_] - t0)
        end_d.append(t[b_] + hop / SR_K - t1)
    on_ms, end_ms = 1000 * float(np.median(on_d)), 1000 * float(np.median(end_d))
    return dict(voice=voice, lead_s=round(0.5 * (on_ms + end_ms) / 1000.0, 4), onset_ms=round(on_ms, 1),
                end_ms=round(end_ms, 1), onset_spread_ms=round(1000 * float(np.std(on_d)), 1),
                end_spread_ms=round(1000 * float(np.std(end_d)), 1), n=len(on_d), pitch_hz=round(hz, 1), audio=y)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("voices", nargs="+")
    ap.add_argument("--write", action="store_true", help="store offset_s in singing_voices.json")
    ap.add_argument("--wav", default=None, help="folder to save each test line as <voice>.wav")
    a = ap.parse_args()
    kv = KokoroVoice()
    tab = json.load(open(R.VOICE_TABLE, encoding="utf-8"))
    ref = measure(REF_VOICE, kv)
    ref_audio = ref.pop("audio")
    for v in a.voices:
        R.check_voice(v, allow_uncalibrated=True)
        res = dict(ref, audio=ref_audio) if v == REF_VOICE else measure(v, kv)
        y = res.pop("audio")
        res["offset_s"] = round(OUT_OFFSET + (res["lead_s"] - ref["lead_s"]), 3)
        if a.wav:
            import soundfile as sf
            os.makedirs(a.wav, exist_ok=True)
            sf.write(os.path.join(a.wav, v + ".wav"), y / max(1e-9, np.abs(y).max()) * 0.5, SR_K)
        print(json.dumps(res), flush=True)
        if a.write:
            row = tab["voices"][v]
            row["offset_s"] = res["offset_s"]
            row["offset_measured"] = {k: res[k] for k in ("lead_s", "onset_ms", "end_ms", "onset_spread_ms",
                                                          "end_spread_ms", "n", "pitch_hz")}
            row["offset_measured"]["reference"] = f"{REF_VOICE} lead {ref['lead_s']} s = {OUT_OFFSET} s"
    if a.write:
        with open(R.VOICE_TABLE, "w", encoding="utf-8") as fh:
            json.dump(tab, fh, indent=1, ensure_ascii=False)
        print("wrote", R.VOICE_TABLE)


if __name__ == "__main__":
    main()
