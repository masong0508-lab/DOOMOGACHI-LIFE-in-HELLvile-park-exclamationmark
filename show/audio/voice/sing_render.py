"""The singing renderer: Kokoro phonemes -> held, pitched notes, driven by the performance model.

    from sing_render import sing, SNote
    y48, t_start, info = sing(notes, voice="af_heart", bpm=180.0, seed=1, take=0,
                              prev_end=None, next_start=None)
    # notes carry their WRITTEN lengths; the performance (perform.py) decides where each syllable
    # ends, the pitch curve, the breath and the edge fades. info["perf"] is the Performance.

    from sing_render import render_phrase                     # the renderer alone
    y48, t_start, info = render_phrase(notes, voice="af_heart", f0_curve=(t_sec, hz))

Same job as singer.py (kept unchanged next to this file): Kokoro-82M speaks the phrase on the
song's 25 ms grid, then WORLD puts it on the melody. What is different (each item measured with the
singing yardstick, see docs/show/SINGING_VOICE.md):

  1. Kokoro's energy curve is held up through every vowel. Its own curve let "up", "us", "the",
     "long" die after 50-100 ms (-58 dB against -27 dB).
  2. Kokoro renders inside the band where the voice follows a forced pitch cleanly, measured per
     voice (singing_voices.json), minus 4 semitones: af_heart at 196-349 Hz. WORLD then shifts
     3-10 semitones, not 7-15.
  3. The plan's voiceless sounds are marked voiceless before WORLD analyses. Its pitch tracker
     called many "s", "st", "ks" voiced and the hiss was sung on the note, louder than the vowels.
  4. Every vowel is mapped by what is IN the audio: the loud, voiced "live" part of the rendered
     vowel is found, the way in and the way out are kept, and the live part is stretched once,
     slowly, over the note (no back-and-forth loop).
  5. The spectral envelope and the aperiodicity are smoothed over 35 ms inside a held vowel.
  6. Vowel level is evened out (inside a note and from note to note), weak voiced consonants are
     lifted, voiceless consonants are capped 7 dB under the vowels.
  7. Voiceless consonants are not vocoded: the Kokoro waveform is copied in with 3 ms crossfades.
     WORLD only makes the pitched parts.
  8. Where Kokoro's audio sits against its own frames (about 65 ms early) is measured per voice
     (calibrate_voice.py) instead of assumed.

Voices: only voices marked "ok" in singing_voices.json may sing (a guard refuses the others):
measured band, measured voiceless offset, and cleared under the house rules (no real person's
voice, no voice named after a commercial TTS voice until the owner decides).

Times are seconds on the song clock, the same clock as SNote.t0. Audio is mono 48 kHz float.
Deterministic (seeded) and capped at 2 threads (Kokoro's ONNX sessions).
Licences: Kokoro-82M v1.0 and its voices (Apache-2.0), WORLD via pyworld (modified BSD / MIT),
numpy / scipy (BSD-3). Written for the project (2026-12-02) from the voice lab's renderer
(show/build/voxlab/renderer/render.py); its PSOLA (Praat, GPL) and Rubber Band (GPL) comparison
engines are NOT carried over and must not be added: they are GPL tools and measured worse.
Self-test: show/build/venv/bin/python show/audio/voice/sing_render.py [out.wav]
"""
from __future__ import annotations

import dataclasses as dc
import hashlib
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import pyworld as pw  # noqa: E402
from scipy.signal import resample_poly  # noqa: E402

from kokoro_voice import HOP, SR_K, UNVOICED, KokoroVoice  # noqa: E402
from perform import breath_noise, edge_fades, perform  # noqa: E402
from singer import DIPH, FP, OUT_OFFSET, SNote, Singer, _midi_hz  # noqa: E402,F401

FR = HOP / SR_K                     # one Kokoro frame, 25 ms
FPS = FP / 1000.0                   # one WORLD frame, 5 ms
HOPW = int(round(SR_K * FPS))       # 120 samples
VOICE_TABLE = os.path.join(HERE, "singing_voices.json")
PLOSIVE = set("ptkbdɡgʧʤ")


# ---------------------------------------------------------------------------- the voices
class VoiceRefused(ValueError):
    """A voice that may not sing in the show (see singing_voices.json)."""


_table = None


def voice_table():
    global _table
    if _table is None:
        with open(VOICE_TABLE, encoding="utf-8") as fh:
            _table = json.load(fh)["voices"]
    return _table


def _names(voice):
    return [voice] if isinstance(voice, str) else list(voice)


def check_voice(voice, allow_uncalibrated=False):
    """Refuse a voice (or a blend) unless every part is marked "ok" in singing_voices.json.
    allow_uncalibrated=True lets a cleared voice without a measured offset through (for the
    calibration tool only)."""
    tab = voice_table()
    for name in _names(voice):
        row = tab.get(name)
        if row is None:
            raise VoiceRefused(f"{name}: not in singing_voices.json (unmeasured, uncleared)")
        if row.get("status") != "ok":
            raise VoiceRefused(f"{name}: status {row.get('status')!r}: {row.get('why', '')}")
        if row.get("offset_s") is None and not allow_uncalibrated:
            raise VoiceRefused(f"{name}: no measured offset yet (run calibrate_voice.py {name})")


def voice_band(voice):
    """(lo Hz, hi Hz) the voice follows cleanly in sing mode (measured on a held 'ma'), or None."""
    tab = voice_table()
    name = voice if isinstance(voice, str) else max(voice, key=voice.get)
    b = (tab.get(name) or {}).get("band_hz")
    return (float(b[0]), float(b[1])) if b else None


def voice_offset(voice):
    """Where Kokoro's audio sits against its own frames for this voice (s, negative = early).
    A blend uses the weighted mean of its parts."""
    tab = voice_table()
    if isinstance(voice, str):
        v = (tab.get(voice) or {}).get("offset_s")
        return OUT_OFFSET if v is None else float(v)
    tot = sum(voice.values())
    return sum(voice_offset(k) * w / tot for k, w in voice.items())


_kv = None


def _voice_engine():
    global _kv
    if _kv is None:
        _kv = KokoroVoice()
    return _kv


def _curve(c, T, default=None):
    """A curve argument -> values on the frame times T. c: None, callable(T), or (times, values)."""
    if c is None:
        return default
    if callable(c):
        return np.asarray(c(T), dtype=float)
    t, v = np.asarray(c[0], dtype=float), np.asarray(c[1], dtype=float)
    return np.interp(T, t, v)


def _hann_smooth(x, n):
    if n <= 1:
        return x
    w = np.hanning(n + 2)[1:-1]
    return np.convolve(x, w / w.sum(), "same")


# ---------------------------------------------------------------------------- the plan
def _layout(notes, kv, voice, leadf, vmax, cmax, mark_fr, sp_fr):
    """The frame plan of Singer.phrase (steps 1-2), unchanged: every vowel starts on its note."""
    syls = Singer.syllables(notes)
    T0 = notes[0].t0

    def fr_of(t):
        return leadf + int(round((t - T0) / FR))

    toks, role = [], []
    for si, s in enumerate(syls):
        for ch in s["onset"]:
            toks.append(ch); role.append((si, "on"))
        for ch in s["nucleus"]:
            toks.append(ch); role.append((si, "mark" if ch in "ˈˌ" else "nuc"))
        for ch in s["coda"]:
            toks.append(ch); role.append((si, "coda"))
        if si < len(syls) - 1:
            toks.append(" " if s["word_end"] else "")
            role.append((si, "sp"))
    phon = "".join(toks)
    _, info = kv.speak(phon, voice, speed=1.0)
    nat = info["dur"][1:-1]
    nat_full, j = [], 0
    for t in toks:
        if t == "":
            nat_full.append(0)
        else:
            nat_full.append(int(nat[j])); j += 1
    plan, hold, on_len = {}, {}, []
    for si, s in enumerate(syls):
        on = [k for k, (sj, kind) in enumerate(role) if sj == si and kind == "on"]
        d = [int(np.clip(nat_full[k], 1, cmax)) for k in on]
        if si > 0:
            room = fr_of(notes[s["notes"][0]].t0) - fr_of(notes[syls[si - 1]["notes"][0]].t0)
            while sum(d) > max(1, room // 2) and max(d, default=0) > 1:
                d[int(np.argmax(d))] -= 1
        on_len.append(d)
    for si, s in enumerate(syls):
        ks = [k for k, (sj, _) in enumerate(role) if sj == si]
        on = [k for k in ks if role[k][1] == "on"]
        mk = [k for k in ks if role[k][1] == "mark"]
        nu = [k for k in ks if role[k][1] == "nuc"]
        co = [k for k in ks if role[k][1] == "coda"]
        sp = [k for k in ks if role[k][1] == "sp"]
        n0, n1 = notes[s["notes"][0]], notes[s["notes"][-1]]
        vf, ef = fr_of(n0.t0), fr_of(n1.t1)
        if si + 1 < len(syls):
            lim = fr_of(notes[syls[si + 1]["notes"][0]].t0) - sum(on_len[si + 1])
        else:
            lim = ef + 2
        cend = min(ef, lim)
        co_d = [int(np.clip(nat_full[k], 1, cmax)) for k in co]
        while sum(co_d) > max(1, (cend - vf) // 2) and max(co_d, default=0) > 1:
            co_d[int(np.argmax(co_d))] -= 1
        vend = cend - sum(co_d)
        for k, d in zip(co, co_d):
            plan[k] = d
        nvow = max(1, vend - vf)
        for k in mk:
            plan[k] = min(mark_fr, max(0, nvow - 2))
            nvow -= plan[k]
        gap = max(0, lim - cend) if si + 1 < len(syls) else 0
        sp_extra = 0
        if sp and gap < sp_fr and toks[sp[0]] == " " and nvow >= 3 + sp_fr:
            sp_extra = sp_fr - gap
            nvow -= sp_extra
        if len(nu) == 1:
            plan[nu[0]] = nvow
        else:
            plan[nu[0]] = max(1, nvow - max(1, nvow // 4))
            for k in nu[1:]:
                plan[k] = max(1, nvow // 4) if k == nu[-1] else 1
        for k in sp:
            plan[k] = gap + sp_extra
        for k, d in zip(on, on_len[si]):
            plan[k] = d
        plan[("start", si)] = vf - sum(on_len[si])
    lead = max(4, plan[("start", 0)])
    tok_m = [plan[k] for k in range(len(toks))]
    tok_r = list(tok_m)
    for k, (si, kind) in enumerate(role):
        if kind == "nuc" and tok_m[k] > vmax:
            hold[k] = tok_m[k] - vmax
            tok_r[k] = vmax
    keep = [k for k in range(len(toks)) if toks[k] != ""]
    return dict(syls=syls, toks=toks, role=role, keep=keep, tok_m=tok_m, tok_r=tok_r, hold=hold,
                lead=lead, T0=T0, leadf=leadf,
                ids_phon="".join(toks[k] for k in keep),
                durs=[lead] + [tok_r[k] for k in keep] + [10],
                rb=np.cumsum([lead] + [tok_r[k] for k in keep]),
                mb=np.cumsum([lead] + [tok_m[k] for k in keep]))


def _kokoro_f0(L, notes, shift, unvoice):
    """The pitch Kokoro is asked for, per half frame: the melody, `shift` semitones down."""
    toks, keep, hold, rb, mb = L["toks"], L["keep"], L["hold"], L["rb"], L["mb"]
    nfr = int(sum(L["durs"]))
    seg = []
    for i, k in enumerate(keep):
        r0, r1, m0, m1 = rb[i], rb[i + 1], mb[i], mb[i + 1]
        if k in hold:
            h = (r1 - r0) // 2 if toks[k] not in DIPH else max(2, int(0.3 * (r1 - r0)))
            seg.append((r0, r0 + h, m0, m0 + h))
            seg.append((r0 + h, r1, m0 + h + hold[k], m1))
        else:
            seg.append((r0, r1, m0, m1))
    mel_m = np.array([n.midi for n in notes])
    mel_t = np.array([n.t0 for n in notes])
    f0k = np.zeros(2 * nfr)
    for hf in range(2 * nfr):
        rf = hf / 2.0
        mf = rf
        for (r0, r1, m0, m1) in seg:
            if r0 <= rf < r1:
                mf = m0 + (rf - r0) * (m1 - m0) / max(r1 - r0, 1e-9)
                break
        else:
            if rf >= rb[-1]:
                mf = mb[-1] + (rf - rb[-1])
        t = L["T0"] + (mf - L["leadf"]) * FR
        if L["lead"] - 2 <= rf < rb[-1] + 4:
            i = int(np.clip(np.searchsorted(mel_t, t, side="right") - 1, 0, len(notes) - 1))
            f0k[hf] = _midi_hz(mel_m[i] - shift)
    v = f0k > 0
    sm = np.convolve(np.where(v, np.log(np.maximum(f0k, 1)), 0), np.ones(7) / 7, "same")
    wt = np.convolve(v.astype(float), np.ones(7) / 7, "same")
    f0k = np.where(v, np.exp(sm / np.maximum(wt, 1e-6)), 0.0)
    if unvoice:
        # Kokoro's own F0 is 0 on voiceless sounds; the forced curve may say so too
        for i, k in enumerate(keep):
            if toks[k] in UNVOICED:
                f0k[2 * rb[i]:2 * rb[i + 1]] = 0.0
    return f0k


def _vowel_groups(L):
    """Per syllable: the run of stress mark + vowel tokens, in render and musical frames."""
    role, keep, toks, rb, mb = L["role"], L["keep"], L["toks"], L["rb"], L["mb"]
    groups = {}
    for i, k in enumerate(keep):
        si, kind = role[k]
        if kind in ("mark", "nuc"):
            g = groups.setdefault(si, dict(si=si, r0=int(rb[i]), m0=int(mb[i]), diph=False, sym=""))
            g["r1"], g["m1"] = int(rb[i + 1]), int(mb[i + 1])
            if kind == "nuc":
                g["sym"] += toks[k]
                g["diph"] = g["diph"] or toks[k] in DIPH
    out = [groups[si] for si in sorted(groups)]
    for g in out:                       # two-letter nuclei ("aɪ") glide too
        g["diph"] = g["diph"] or len(g["sym"]) > 1
    return out


def _live(lev, voiced, a, b, drop):
    """The loud voiced core of a rendered vowel: longest run within `drop` dB of its peak.
    a, b: analysis frame range of the vowel. -> (first frame, last frame + 1)."""
    a, b = int(max(a, 0)), int(min(b, len(lev)))
    if b - a < 2:
        return a, max(b, a + 1)
    L = lev[a:b]
    v = voiced[a:b]
    if not v.any():
        v = np.ones(b - a, bool)
    pk = np.percentile(L[v], 90)
    ok = v & (L >= pk - drop)
    idx = np.flatnonzero(ok)                # close gaps of up to 2 frames
    for p, q in zip(idx[:-1], idx[1:]):
        if 1 < q - p <= 3:
            ok[p:q] = True
    best, cur = (0, 0), None
    for i, o in enumerate(list(ok) + [False]):
        if o and cur is None:
            cur = i
        elif not o and cur is not None:
            if i - cur > best[1] - best[0]:
                best = (cur, i)
            cur = None
    if best[1] - best[0] < 4:           # under 20 ms: take what is around the loudest frame
        c = int(np.argmax(np.where(v, L, -1e9)))
        best = (max(0, c - 2), min(b - a, c + 3))
    return a + best[0], a + best[1]


# ------------------------------------------------------------------------- the renderer
def render_phrase(notes, voice="af_heart", f0_curve=None, gain_curve=None, *, seed=0,
                  shift=None, f0_lo=None, f0_hi=None, leadf=20, vmax=14, cmax=3,
                  mark_fr=1, sp_fr=1, offset=None,
                  energy_hold=True, n_min=7.5, unvoice_f0=False, high_render=True, band_margin_st=4.0,
                  live_drop=6.0, env_smooth_ms=35.0, ap_smooth_ms=35.0,
                  level_even=0.85, level_keep=0.3, max_boost_db=24.0, cons_max_db=-7.0,
                  voiced_floor_db=-10.0, max_lift_db=10.0,
                  copy_unvoiced=True, devoice=True,
                  soft_in_ms=50.0, soft_out_ms=80.0, soft_db=30.0,
                  kv=None, cache_dir=None, check=True):
    """Render one phrase. Returns (audio 48 kHz mono, time of sample 0 in song seconds, info).

    notes       [SNote] exactly as for Singer.phrase (song seconds, sung MIDI pitch).
    voice       a Kokoro voice name or a blend {name: weight}; refused unless cleared (check=True).
    f0_curve    None = the built-in curve of Singer._target_f0 (scoops, portamento, vibrato).
                Or (times_s, hz) or a callable(times_s) -> hz on the song clock. It must cover
                t_start .. t_end (first note - 0.4 s .. last note end + 0.3 s); values <= 0 or NaN
                mean "use the built-in curve here". The renderer decides where there is voice.
    gain_curve  None, or (times_s, gain_db) or callable -> dB, added on top of the renderer's own
                level evening (0 dB = leave it).
    offset      where Kokoro's audio sits against its frames (s); None = the voice's measured value.
    soft_in_ms / soft_out_ms: the renderer's own soft start / end on a phrase that does not start /
                end on a plosive (sing() turns them off and uses the performance's fades instead).
    info        T (frame times), f0_target, voiced, gain_db, vowels (per syllable: body start/end
                on the song clock, boost applied), shift, phon, offset.
    """
    if check:
        check_voice(voice)
    kv = kv or _voice_engine()
    off = voice_offset(voice) if offset is None else float(offset)
    r = np.random.default_rng(seed)
    midis = np.array([n.midi for n in notes], dtype=float)
    L = _layout(notes, kv, voice, leadf, vmax, cmax, mark_fr, sp_fr)
    T0 = L["T0"]
    # ---- how far below the melody Kokoro renders
    if shift is None:
        vr = voice_band(voice) if high_render else None
        if vr is not None:
            # the band was measured on long "ma" notes; short syllables break up near its top
            # (6 notes lost at 247-440 Hz, 1 at 196-349 Hz for af_heart), so sit a few semitones lower
            k = 2 ** (band_margin_st / 12.0)
            vr = (vr[0] / k, vr[1] / k)
        if f0_lo and f0_hi:
            vr = (float(f0_lo), float(f0_hi))
        if vr is None:
            from singer import RANGES
            name = voice if isinstance(voice, str) else max(voice, key=voice.get)
            lo_hz, hi_hz = RANGES.get(name, (170.0, 300.0))
            mid = math.sqrt(lo_hz * hi_hz)
            shift = max(0.0, round(0.5 * (midis.max() + midis.min()) - (69 + 12 * math.log2(mid / 440.0))))
            while _midi_hz(midis.max() - shift) > hi_hz * 1.12 and shift < 36:
                shift += 1
        else:
            # inside the band where the voice follows a forced pitch cleanly (measured): the top
            # note may not pass the ceiling; if there is room, the bottom note stays above the floor.
            # A negative shift renders ABOVE the melody (low parts): WORLD then shifts down.
            shift = 0
            while _midi_hz(midis.max() - shift) > vr[1] * 1.03 and shift < 36:
                shift += 1
            while (_midi_hz(midis.min() - shift) < vr[0] * 0.97 and _midi_hz(midis.max() - shift + 1) <= vr[1] * 1.03
                   and shift > -12):
                shift -= 1
    f0k = _kokoro_f0(L, notes, shift, unvoice_f0)
    groups = _vowel_groups(L)

    def n_fn(n):
        for g in groups:
            a, b = 2 * g["r0"], 2 * g["r1"]
            pk = max(float(n[max(a - 2, 0):a + 6].max()), n_min)
            n[a:b] = np.maximum(n[a:b], pk - 0.5)
        return n

    key = None
    if cache_dir:
        os.makedirs(cache_dir, exist_ok=True)
        h = hashlib.sha1(json.dumps([L["ids_phon"], [int(d) for d in L["durs"]], str(voice), bool(energy_hold),
                                     n_min]).encode() + np.round(f0k, 2).tobytes()).hexdigest()[:20]
        key = os.path.join(cache_dir, h + ".npy")
    if key and os.path.exists(key):
        y = np.load(key)
    else:
        y = kv.sing(L["ids_phon"], L["durs"], f0k, voice, n_fn=n_fn if energy_hold else None)
        if key:
            np.save(key, y)
    # ---- WORLD analysis with the known pitch
    x = np.concatenate([y.astype(np.float64), np.zeros(int(0.05 * SR_K))])
    f0_h, t_h = pw.harvest(x, SR_K, f0_floor=max(60.0, float(_midi_hz(midis.min() - shift - 7))),
                           f0_ceil=min(1000.0, float(_midi_hz(midis.max() - shift + 7))), frame_period=FP)
    nfr = int(sum(L["durs"]))
    f0_known = np.interp(t_h, (np.arange(2 * nfr) + 0.5) * FR / 2 + off, f0k, left=0, right=0)
    voiced = f0_h > 0
    ratio = np.where(voiced & (f0_known > 0), f0_h / np.maximum(f0_known, 1), 1)
    good = voiced & (np.abs(12 * np.log2(np.maximum(ratio, 1e-3))) < 1.5)
    f0_a = np.where(good, f0_h, np.where(voiced & (f0_known > 0), f0_known, 0.0))
    if devoice:
        # the frame plan knows where the voiceless sounds are. WORLD's pitch tracker calls many of
        # them voiced (Kokoro was given a pitch there) and would then sing the hiss on the note.
        for i, k in enumerate(L["keep"]):
            if L["toks"][k] in UNVOICED:
                ia = int(round((L["rb"][i] * FR + off + 0.010) / FPS))
                ib = int(round((L["rb"][i + 1] * FR + off - 0.005) / FPS))
                f0_a[max(ia, 0):max(ib, 0)] = 0.0
    f0_a = pw.stonemask(x, f0_a, t_h, SR_K)
    spx = pw.cheaptrick(x, f0_a, t_h, SR_K)
    apx = pw.d4c(x, f0_a, t_h, SR_K)
    lev = 10 * np.log10(spx.mean(axis=1) + 1e-16)        # level of each analysis frame (dB)
    va = f0_a > 0
    # ---- output frame grid and the map: song time -> source time (seconds of Kokoro audio)
    rb, mb, keep, role = L["rb"], L["mb"], L["keep"], L["role"]
    g0 = T0 - L["leadf"] * FR
    t_start, t_end = T0 - 0.4, notes[-1].t1 + 0.3
    T = np.arange(int((t_end - t_start) * 1000 / FP)) * FPS + t_start
    mfT = (T - g0) / FR
    src = np.full(len(T), np.nan)                          # seconds, before the offset
    in_group = set()
    for g in groups:
        for i, k in enumerate(keep):
            if role[k][0] == g["si"] and role[k][1] in ("mark", "nuc"):
                in_group.add(i)
    for i, k in enumerate(keep):
        if i in in_group:
            continue
        r0, r1, m0, m1 = rb[i], rb[i + 1], mb[i], mb[i + 1]
        sel = (mfT >= m0) & (mfT < m1)
        src[sel] = (r0 + (mfT[sel] - m0) * (r1 - r0) / max(m1 - m0, 1e-9)) * FR
    body = np.zeros(len(T), bool)                          # frames inside a vowel's live part
    sp_s, ap_s = spx, apx
    vinfo = []
    smooth_n = int(round(env_smooth_ms / FP)) | 1
    apn = int(round(ap_smooth_ms / FP)) | 1
    if smooth_n > 1 or apn > 1:
        sp_s, ap_s = spx.copy(), apx.copy()
    refs = []
    for g in groups:
        Sa, Sb = g["r0"] * FR, g["r1"] * FR               # source span (frame clock)
        Ma, Mb = g["m0"] * FR, g["m1"] * FR               # musical span (frame clock)
        a = int(round((Sa + off) / FPS)); b = int(round((Sb + off) / FPS))
        la, lb = _live(lev, va, a, b, live_drop)
        g["la"], g["lb"] = la, lb
        stretch = (Mb - Ma) / max((lb - la) * FPS, 1e-3)
        # smooth envelope and aperiodicity in time inside the live part of a held vowel
        if stretch > 1.5 and lb - la >= 3:
            for arr, src_arr, n, logd in ((sp_s, spx, smooth_n, True), (ap_s, apx, apn, False)):
                if n > 1:
                    w = np.hanning(n + 2)[1:-1]
                    seg = np.log(src_arr[la:lb] + 1e-16) if logd else src_arr[la:lb]
                    pad = np.pad(seg, ((n // 2, n // 2), (0, 0)), mode="edge")
                    sm = sum(w[j] * pad[j:j + lb - la] for j in range(n)) / w.sum()
                    arr[la:lb] = np.exp(sm) if logd else sm
        g["ref"] = float(np.median(lev[la:lb]))
        refs.append(g["ref"])
        # knots (song frame clock seconds -> source seconds on the frame clock)
        D = Mb - Ma
        l0, l1 = la * FPS - off, lb * FPS - off
        l0, l1 = float(np.clip(l0, Sa, Sb)), float(np.clip(l1, Sa, Sb))
        ta = min(max(l0 - Sa, 0.0), 0.06, 0.35 * D)
        tr = min(max(Sb - l1, 0.0), 0.06, 0.35 * D)
        xs, ys = [Ma, Ma + ta], [Sa, l0]
        Ls = l1 - l0
        if g["diph"] and Ls > 0.04:
            gs = l0 + 0.45 * Ls
            gd = min(1.3 * (l1 - gs), 0.5 * (D - ta - tr))
            xs.append(Mb - tr - gd); ys.append(gs)
        xs += [Mb - tr, Mb]; ys += [l1, Sb]
        tm = mfT * FR
        sel = (tm >= Ma) & (tm < Mb)
        src[sel] = np.interp(tm[sel], xs, ys)
        bsel = (tm >= Ma + ta) & (tm < Mb - tr)
        body |= bsel
        g["body"] = (float(g0 + Ma + ta), float(g0 + Mb - tr))
        g["sel"] = bsel
    pre = mfT < mb[0]
    src[pre] = (rb[0] + (mfT[pre] - mb[0])) * FR
    post = mfT >= mb[-1]
    src[post] = (rb[-1] + (mfT[post] - mb[-1])) * FR
    src = src + off
    fi = np.clip(src / FPS, 0, len(t_h) - 1)
    i0 = np.floor(fi).astype(int)
    i1 = np.minimum(i0 + 1, len(t_h) - 1)
    w = (fi - i0)[:, None]
    sp_o = np.exp((1 - w) * np.log(sp_s[i0] + 1e-16) + w * np.log(sp_s[i1] + 1e-16))
    ap_o = (1 - w) * ap_s[i0] + w * ap_s[i1]
    vsrc = (f0_a[i0] > 0) & (f0_a[i1] > 0)
    out_of = (src < 0) | (src > (len(x) / SR_K))
    # ---- level: even out the vowels, lift weak voiced sounds, cap spikes and consonants
    voiced_o = vsrc & ~out_of
    lev_o = 10 * np.log10(sp_o.mean(axis=1) + 1e-16)
    REF = float(np.percentile(refs, 75)) if refs else float(np.percentile(lev_o, 90))
    gain = np.zeros(len(T))
    for g in groups:
        tgt = REF + level_keep * (g["ref"] - REF)
        sel = g["sel"] & voiced_o
        if sel.any():
            gain[sel] = np.clip(level_even * (tgt - lev_o[sel]), -12.0, max_boost_db)
            vinfo.append(dict(si=g["si"], vowel=g["sym"], body=g["body"], ref_db=round(g["ref"] - REF, 1),
                              boost_db=round(float(np.median(gain[sel])), 1),
                              live_ms=round((g["lb"] - g["la"]) * FP), stretch=round(
                                  (g["body"][1] - g["body"][0]) / max((g["lb"] - g["la"]) * FPS, 1e-3), 2)))
    other = voiced_o & ~body                               # ways in and out, voiced consonants
    d = lev_o - REF
    lift = np.minimum(voiced_floor_db - d, max_lift_db) * 0.8
    gain[other] = np.where(d > 0, -d, np.where(d < voiced_floor_db, lift, 0.0))[other]
    gain = _hann_smooth(gain, 5)
    f0_t = Singer._target_f0(T, notes, r)
    user = _curve(f0_curve, T)
    if user is not None:
        okc = np.isfinite(user) & (user > 0)
        f0_t = np.where(okc, user, f0_t)
    extra = _curve(gain_curve, T)
    if extra is not None:
        gain = gain + np.where(np.isfinite(extra), extra, 0.0)
    f0_o = np.where(voiced_o, f0_t, 0.0)
    sp_o = sp_o * (10 ** (gain / 10))[:, None]
    sp_o[out_of] = 1e-16
    # ---- synthesis
    src_ok = np.where(out_of, np.nan, src)
    yo = pw.synthesize(np.ascontiguousarray(f0_o), np.ascontiguousarray(sp_o), np.ascontiguousarray(ap_o),
                       SR_K, FP)
    n_out = len(T) * HOPW
    yo = np.asarray(yo, dtype=np.float64)[:n_out]
    if len(yo) < n_out:
        yo = np.concatenate([yo, np.zeros(n_out - len(yo))])
    copied = 0
    if copy_unvoiced:
        yo, copied = _copy_unvoiced(yo, x, T, src_ok, voiced_o, gain)
    first_tok = L["toks"][L["keep"][0]]
    last_tok = L["toks"][L["keep"][-1]]
    yo, trim = _trim(yo, voiced_o, body, cons_max_db,
                     soft_in_ms if first_tok not in PLOSIVE else 0.0,
                     soft_out_ms if last_tok not in PLOSIVE else 0.0, soft_db)
    y48 = resample_poly(yo, 2, 1)
    info = dict(trim_db=trim, shift=shift, phon=L["ids_phon"], durs=L["durs"], T=T, f0_target=f0_t,
                voiced=voiced_o, gain_db=gain, vowels=vinfo, raw=y, src=src_ok, t_end=t_end,
                copied_frames=copied, level_ref_db=REF, offset=off)
    return y48, t_start, info


def _copy_unvoiced(yo, x, T, src, voiced_o, gain):
    """Voiceless stretches that run at natural speed are taken from the Kokoro waveform itself
    (same place, same gain), with 3 ms crossfades. WORLD keeps everything that has a pitch."""
    n = len(T)
    slope = np.gradient(np.where(np.isnan(src), 0.0, src), FPS)
    ok = ~voiced_o & ~np.isnan(src) & (np.abs(slope - 1.0) < 0.03)
    ok[0] = ok[-1] = False
    xf = int(0.003 * SR_K)
    out = yo.copy()
    g_s = np.interp(np.arange(len(yo)) / SR_K, np.arange(n) * FPS, gain)
    copied = 0
    i = 0
    while i < n:
        if not ok[i]:
            i += 1
            continue
        j = i
        while j < n and ok[j]:
            j += 1
        if j - i >= 4:                                   # 20 ms or more
            n0, n1 = i * HOPW, j * HOPW
            s0 = int(round(src[i] * SR_K))
            if s0 >= 0 and s0 + (n1 - n0) <= len(x):
                seg = x[s0:s0 + (n1 - n0)] * 10 ** (g_s[n0:n1] / 20)
                wgt = np.ones(n1 - n0)
                k = min(xf, (n1 - n0) // 2)
                ramp = 0.5 - 0.5 * np.cos(np.pi * (np.arange(k) + 0.5) / k)
                wgt[:k] = ramp
                wgt[-k:] = ramp[::-1]
                out[n0:n1] = wgt * seg + (1 - wgt) * yo[n0:n1]
                copied += j - i
        i = j
    return out, copied


def _trim(yo, voiced_o, body, cons_max_db, soft_in_ms, soft_out_ms, soft_db=30.0):
    """Measured on the audio itself, after synthesis: voiceless frames may not be louder than
    the sung vowels + cons_max_db; a phrase that does not start / end on a plosive gets a
    short soft start / end (a dB ramp), so it does not jump out of silence."""
    n = len(voiced_o)
    pad = np.concatenate([np.zeros(HOPW), yo, np.zeros(2 * HOPW)])
    e = np.array([np.mean(pad[i * HOPW:i * HOPW + 3 * HOPW] ** 2) for i in range(n)])   # 15 ms windows
    Ld = 10 * np.log10(e + 1e-14)
    ref = float(np.median(Ld[body & voiced_o])) if (body & voiced_o).any() else float(np.percentile(Ld, 90))
    red = np.zeros(n)
    if cons_max_db is not None:
        over = Ld - (ref + cons_max_db)
        red = np.where(~voiced_o & (over > 0), over, 0.0)
        red = np.maximum.reduce([red, np.roll(red, 1), np.roll(red, -1)]) * (~voiced_o)   # no pumping
        red = _hann_smooth(red, 5)
    g = -red
    act = np.flatnonzero(Ld > ref - 35.0)
    if len(act):
        if soft_in_ms > 0:
            k = int(round(soft_in_ms / FP))
            a = max(act[0] - 1, 0)
            ramp = -soft_db * (1 - np.clip((np.arange(n) - a) / max(k, 1), 0, 1))
            g = g + np.where(np.arange(n) >= a - 2 * k, ramp, 0.0)
        if soft_out_ms > 0:
            k = int(round(soft_out_ms / FP))
            b = min(act[-1] + 1, n - 1)
            ramp = -soft_db * (1 - np.clip((b - np.arange(n)) / max(k, 1), 0, 1))
            g = g + np.where(np.arange(n) <= b + 2 * k, ramp, 0.0)
    g_s = np.interp(np.arange(len(yo)) / SR_K, (np.arange(n) + 0.5) * FPS, g)
    return yo * 10 ** (g_s / 20), g


# ------------------------------------------------------------------ the performed phrase
SR = 48000


def sing(notes, voice="af_heart", bpm=180.0, seed=1, take=0, prev_end=None, next_start=None,
         style=None, fades=True, breath=False, gain=0.0, kv=None, cache_dir=None, **render_kw):
    """Sing one breath group: the performance model decides the curves, the renderer makes the sound.

    notes       [SNote] with WRITTEN lengths (no gates). SNote.vib scales the vibrato (0 = never);
                SNote.scoop and SNote.fall are not read (the performance shapes onsets and ends).
    take        0 = the lead; 1 = the same singer again (a double): same decisions, other sizes.
    prev_end, next_start: when this singer's previous group ends (performed seconds) and the next
                group starts (score seconds). They decide the breath before the group and whether the
                last note gives up time for the next breath (see perform.plan_breaths).
    fades       the performance's edge fades on the first / last sound (the renderer's own soft start
                and end are then off). Measured: see docs/show/SINGING_VOICE.md.
    breath      add a synthetic in-breath where the performance plans one (perf.breath), at its
                level against the loud vowel. The breath is filtered noise, no recording.
    gain        strength of the performance's level curve on the renderer (0 = off, the default;
                0.5 is the measured A/B option; 1.0 measured as too much).
    Returns (y48 mono float, time of sample 0 in song seconds, info). info["perf"] is the Performance.
    """
    check_voice(voice)
    perf = perform(notes, bpm=bpm, seed=seed, take=take, style=style, prev_end=prev_end, next_start=next_start)
    gated = [dc.replace(n) for n in notes]
    for s in perf.syls:                                  # the syllable ends where the performance says
        gated[s["notes"][-1]].t1 = s["end"]
    # the renderer lays the syllables out on a 25 ms grid from the first note, so the performance's
    # micro timing inside a phrase is below its resolution; the phrase as a whole moves with its first
    # syllable (0 for take 0, a few ms either way for a double)
    dt0 = float(perf.syls[0].get("delta", 0.0))
    if dt0:
        for n in gated:
            n.t0 += dt0
            n.t1 += dt0
    gc = perf.gain_curve(gain) if gain else None
    kw = dict(render_kw)
    if fades:
        kw.setdefault("soft_in_ms", 0.0)
        kw.setdefault("soft_out_ms", 0.0)
    y, t0, info = render_phrase(gated, voice=voice, f0_curve=perf.f0_at, gain_curve=gc, seed=seed, kv=kv,
                                cache_dir=cache_dir, **kw)
    if fades:
        rel = gain > 0 and any(e["kind"] == "release" and e["t"] > perf.sound1 - 0.6 for e in perf.edges)
        y = edge_fades(y, SR, t0, perf, fade_out=not rel)
    br = None
    if breath and perf.breath is not None:
        b = perf.breath
        i0 = int(round((b["t0"] - t0) * SR))
        n = int(round((b["t1"] - b["t0"]) * SR))
        if i0 >= 0 and n > 0 and i0 + n <= len(y):
            ref = _vowel_level(y, t0, perf)
            nz = breath_noise(n / SR, SR, seed=seed * 1000 + int(round(b["t0"] * 100)))
            y = np.array(y, dtype=np.float64)
            y[i0:i0 + n] += nz * 10 ** ((ref + b["level_db"]) / 20.0)
            br = dict(b, ref_db=round(ref, 1))
    info.update(perf=perf, gated=gated, breath=br)
    return y, t0, info


def _vowel_level(y, t0, perf):
    """The loud vowel level of a phrase (dB of the RMS in 25 ms windows, 85th percentile over vowels)."""
    hop = int(0.005 * SR)
    win = int(0.025 * SR) | 1
    w = np.hanning(win + 2)[1:-1]
    L = 10 * np.log10(np.convolve(np.asarray(y, float) ** 2, w / w.sum(), "same")[::hop] + 1e-12)
    tf = t0 + np.arange(len(L)) * hop / SR
    vz = perf.zone_at(tf) == 3
    return float(np.percentile(L[vz] if vz.sum() >= 5 else L, 85))


if __name__ == "__main__":
    import soundfile as sf
    beat = 0.5
    demo = [SNote(0.0 * beat, 1.0 * beat, 69, "Doom", "d", "ˈu", "m", word_end=False),
            SNote(1.0 * beat, 2.0 * beat, 72, "tas", "t", "ˈæ", "s", word_end=False),
            SNote(2.0 * beat, 3.0 * beat, 76, "tic", "t", "ɪ", "k", word_end=True),
            SNote(3.0 * beat, 6.0 * beat, 74, "times", "t", "ˈI", "mz", word_end=True)]
    y, t0, inf = sing(demo, voice="af_heart", bpm=120.0, seed=1, breath=True)
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "..", "build", "sing_check.wav")
    sf.write(out, y / max(1e-9, np.abs(y).max()) * 0.5, SR, subtype="PCM_24")
    p = inf["perf"]
    print(f"{out}: {len(y) / SR:.2f} s, starts at {t0:.3f} s, shift {inf['shift']} st, offset {inf['offset']:.3f} s, "
          f"{inf['copied_frames']} frames copied, vibrato on notes {p.meta['vibrato_notes']}, breath {inf['breath']}")
