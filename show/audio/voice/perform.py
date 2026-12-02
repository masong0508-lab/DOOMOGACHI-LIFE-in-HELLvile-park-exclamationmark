"""The performance of a sung phrase: score in, the curves a singer would make out.

    from perform import perform, plan_breaths, breath_noise, edge_fades
    perf = perform(notes, bpm=180, seed=1, take=0)   # notes: SNote-like objects or dicts
    f0   = perf.f0_at(T)          # Hz, the target pitch at times T (song seconds), defined everywhere
    gdb  = perf.gain_at(T)        # dB, target level against the phrase's loud vowel (0 dB)
    zone = perf.zone_at(T)        # 0 silence, 1 voiceless consonant, 2 voiced consonant, 3 vowel
    perf.syls[k]["end"]           # where syllable k ends (score seconds): the note gates
    perf.breath                   # dict(t0, t1, level_db, kind) or None: where a breath is heard
    y = edge_fades(y, 48000, t_of_sample_0, perf)   # the phrase's start and end fades

It only needs numpy. It never listens to audio to decide what to sing, so it works with any
renderer; the singing renderer (sing_render.py) takes perf.f0_at as its pitch curve.

A note needs t0, t1 (seconds; "start"/"end" also work), midi, onset, nucleus, coda (Kokoro /
misaki symbols; only their classes matter), word_end, melisma. Notes carry their WRITTEN
lengths: the model decides where each syllable ends (perf.syls[k]["end"]).

Deterministic: the same (notes, bpm, seed, take) always gives the same curves. `take` 1, 2, ...
is "the same singer, sung again": the same decisions (which notes carry vibrato, which note
changes overshoot), other sizes, phases and timing. The song uses take 0 for the lead and
take 1 for its double.

What it models and where each number comes from is in the Style class. "human" in the
comments = measured on nine clips of professional singers (VocalSet 1.1 by Wilkins,
Seetharaman, Wahl and Pardo, CC BY 4.0) with the singing yardstick's own pitch tracker.
VocalSet was used for CALIBRATION ONLY: medians measured on the clips set some sizes; no audio,
voice or timbre from it is in this code or in any render. Credit: "Calibrated on VocalSet
(Wilkins, Seetharaman, Wahl, Pardo, 2018), CC BY 4.0". Literature values (Saitou et al. 2005,
2007; Xu and Sun 2002; Prame 1994, 1997; Sundberg 1987, 2007; Hombert, Ohala and Ewan 1979;
Ternstrom 1989, 1993) set the starting points. Written for the project (2026-12-02), from the
voice lab's contour model (show/build/voxlab/contour/perform.py). Changes against the lab copy:
excursions are capped on short notes (Style.short_note_cap_cents), the audio level riders are
gone (they measured worse), edge_fades() is the fade part on its own.
Docs: docs/show/SINGING_VOICE.md.
"""
from __future__ import annotations

import dataclasses as dc
import zlib

import numpy as np

DT = 0.001                                   # internal grid: 1 ms
UNV_STOP, UNV_FRIC, UNV_AFFR = set("ptk"), set("fθsʃ"), set("ʧ")
V_STOP, V_FRIC, V_AFFR = set("bdɡg"), set("vzðʒ"), set("ʤ")
NASAL, GLIDE = set("mnŋ"), set("lɹwjr")
UNVOICED = UNV_STOP | UNV_FRIC | UNV_AFFR | {"h"}
V_OBSTR = V_STOP | V_FRIC | V_AFFR


def cons_class(ch):
    for name, s in (("unv_stop", UNV_STOP), ("unv_fric", UNV_FRIC), ("unv_affr", UNV_AFFR), ("h", {"h"}),
                    ("v_stop", V_STOP), ("v_fric", V_FRIC), ("v_affr", V_AFFR), ("nasal", NASAL), ("glide", GLIDE)):
        if ch in s:
            return name
    return "glide"


@dc.dataclass
class Style:
    """Every number of the performance. "human" = measured on the VocalSet reference clips (see the
    module docstring). Literature values are quoted from memory; they set the starting point, the
    clips set the size."""
    # ---- note-to-note transitions
    trans_base_ms: float = 26.0      # 10-90 % time of a note change = base + per_st * interval
    trans_per_st_ms: float = 7.5     # human fit: 31 + 7.6 ms per semitone; Xu & Sun 2002: 5.8-8.7 ms per semitone
    trans_up: float = 0.93           # human: rising changes 42 ms, falling 51 ms (median)
    trans_down: float = 1.10
    trans_sigma: float = 0.46        # log-normal spread from change to change (human quartiles 27 / 58 ms)
    trans_max_share: float = 0.32    # never longer than this share of the shorter neighbour note (tempo)
    trans_min_ms: float = 16.0
    trans_lead: float = 0.40         # the half-way point sits this share of the change BEFORE the vowel onset
    overshoot_p: float = 0.72        # share of note changes that overshoot (human, measured: 0.60)
    overshoot_frac: tuple = (0.10, 0.19)   # size as a share of the interval (2nd-order model: about 13 %)
    overshoot_st: tuple = (0.24, 0.52)     # ... limited to this range in semitones (human median 0.41)
    overshoot_decay_ms: tuple = (30.0, 48.0)
    prep_p: float = 0.76             # share that first dips the other way (human, measured: 0.67)
    prep_frac: tuple = (0.10, 0.21)
    prep_st: tuple = (0.24, 0.55)    # human median 0.46 (falling) - 0.66; the big human ones are consonant dips
    prep_rise_ms: tuple = (38.0, 58.0)
    short_note_s: float = 0.20       # a note shorter than this halves the preparation before / overshoot after it
    short_note_cap_cents: float = 30.0   # ... and everything that bends its pitch (overshoot, preparation,
    #                                      scoops, consonant dips) adds up to at most this inside it. Without
    #                                      the cap they stacked: "the" in "and the padlocks" sat 75-81 cents flat
    # ---- onsets
    scoop_st: tuple = (0.45, 0.85)   # phrase start / after a rest: start this far below, stressed or long notes
    scoop_small_st: tuple = (0.25, 0.45)   # ... other notes
    scoop_tau_ms: tuple = (32.0, 50.0)
    reattack_st: tuple = (0.10, 0.24)      # a new word inside the breath: a lighter re-attack
    reattack_tau_ms: float = 28.0
    # ---- consonant micro-prosody (Hombert, Ohala & Ewan 1979: F0 dips at voiced obstruents, is raised after voiceless)
    dip_obstr_cents: tuple = (28.0, 52.0)
    dip_sonor_cents: tuple = (7.0, 18.0)
    rise_unv_cents: tuple = (14.0, 32.0)
    rise_unv_tau_ms: float = 40.0
    # ---- inside held notes
    intonation_cents: float = 5.0    # each note sits a little off the score (std)
    drift_cents: float = 10.0        # slow wander below 3 Hz (human 13, with the tracker's own noise)
    drift_sigma_ms: float = 70.0
    wobble_cents: float = 5.0        # unsteady 2-10 Hz movement of a "straight" note; more reads as vibrato
    wobble_in_vibrato: float = 0.35  # ... this much of it is left while a vibrato runs
    flutter_cents: float = 4.2       # fast flutter 8-25 Hz (human 6.0; the renderer adds about 4 by itself)
    flutter_sigma_ms: float = 11.0
    # ---- vibrato (none on short notes)
    vib_min_s: float = 0.55          # shortest held vowel that may carry vibrato
    vib_p_short: float = 0.42        # chance at vib_min_s ... (human: 0.52 of the long notes have it)
    vib_p_long: float = 0.95         # ... chance from 1.2 s on
    vib_rate_hz: tuple = (5.15, 0.42)      # mean, std from note to note (human 4.99 +- 0.74; Prame 1994: about 6.0)
    vib_rate_lim: tuple = (4.5, 6.2)
    vib_accel: tuple = (0.0, 0.10)   # the rate rises towards the end of the note (Prame 1994)
    vib_extent_cents: tuple = (34.0, 50.0)  # +- cents once developed (human median 48, quartiles 24 / 85)
    vib_grow: float = 0.30           # the extent keeps growing by this share to the end (human: 29 -> 42 cents)
    vib_delay: tuple = (0.06, 0.20, 0.45)   # onset delay = a + b * note length, at most c seconds ("starts late")
    vib_ramp: tuple = (0.25, 0.14, 0.32)    # ramp-in = a * note length, between b and c seconds
    vib_am: float = 0.10             # cycle-to-cycle change of the extent (purity 0.65, not 1.0)
    vib_fm: float = 0.025            # cycle-to-cycle change of the rate
    # ---- phrase end
    fall_st: tuple = (0.35, 0.75)    # the pitch sinks this far in the release
    fall_ms: tuple = (70.0, 110.0)
    # ---- loudness (dB against the phrase's loud vowel); used by gain_at(), which the song does not
    #      apply by default (see sing_render.sing)
    unstressed_db: float = -2.6      # an unstressed syllable
    secondary_db: float = -1.2
    pitch_db_per_st: float = 0.22    # higher = louder (Sundberg: about 8-10 dB per octave at equal effort; a part of it)
    pitch_db_lim: float = 2.0
    arch_db: float = 1.5             # the phrase swells towards 55 % of its length and eases off
    arch_peak: float = 0.55
    pickup_db: float = -1.0          # an unstressed note of half a beat or less
    note_rise_db: tuple = (1.0, 2.0)       # inside a note: up from the start ... (human thirds: -1.5, 0, -3.4 dB)
    note_fall_db: tuple = (2.2, 3.6)       # ... and down to the end
    note_peak_x: tuple = (0.28, 0.48)      # where the note peaks (human median 0.49)
    long_swell_p: float = 0.35       # a long note that is not the last one swells late instead
    first_rise_db: float = 3.5       # phrase start: a slow swell after the fast attack (human: -15 -> -10 dB in 150 ms)
    attack_ms: float = 28.0          # the fast part of an attack (human: 20-30 ms from silence to -22 dB)
    reattack_db: float = 1.5         # a new word starts this much softer for a moment
    dip_sonor_db: float = 5.0        # level dip on m n l r w
    dip_obstr_db: float = 9.0        # ... on b d g v z (human: dips of 10-15 dB at consonants, not 30-50)
    word_dip_db: float = 2.0         # deeper between two words
    level_noise_db: float = 0.45     # slow random level movement (human: 1.4 dB inside a held note, shape included)
    release_ms: tuple = (0.10, 0.06, 0.14)  # release length = a * last note, between b and c seconds
    release_db: float = 36.0
    # ---- consonant lengths (ms at a beat of 0.5 s; scaled by sqrt(beat / 0.5)); set by hand, not measured
    cons_ms: dict = dc.field(default_factory=lambda: dict(unv_stop=60, unv_fric=80, unv_affr=90, h=60, v_stop=50,
                                                           v_fric=60, v_affr=75, nasal=60, glide=55))
    cons_tempo: tuple = (0.75, 1.10)
    cons_share: float = 0.42         # coda + next onset take at most this share of the time between two vowels
    cons_min_ms: float = 25.0
    final_nasal: float = 1.5         # a nasal that ends the phrase is this much longer
    rest_min_s: float = 0.06         # a written gap shorter than this is sung through
    # ---- micro timing and takes
    timing_ms: float = 5.0           # vowel onsets wander around the beat (std)
    take_timing_ms: float = 9.0      # ... and a second take wanders this much on its own
    take_detune_cents: float = 4.0   # a second take sits this far off as a whole (std)
    take_level_db: float = 0.7
    take_corr: float = 0.7           # how much of the slow drift a second take shares with the first (same singer)
    take_vib_phase: float = 0.5      # a second take's vibrato runs up to this share of half a cycle off
    # ---- breath
    breath_gap_s: float = 0.30       # a breath is heard when the phrase before ended at least this long ago
    breath_len: tuple = (0.45, 0.12, 0.18, 0.40)   # a * beat + b seconds, between c and d
    breath_before_s: float = 0.045   # it stops this long before the first sound
    breath_db: float = -30.0         # against the loud vowel
    catch_len: tuple = (0.30, 0.10, 0.16, 0.26)    # a catch breath between two back-to-back groups


def _rng(*key):
    return np.random.default_rng(zlib.crc32("|".join(str(k) for k in key).encode()))


def _get(n, *names, default=None):
    for k in names:
        v = n.get(k) if isinstance(n, dict) else getattr(n, k, None)
        if v is not None:
            return v
    return default


def _norm(n):
    return dict(t0=float(_get(n, "t0", "start")), t1=float(_get(n, "t1", "end")), midi=float(_get(n, "midi")),
                syl=_get(n, "syl", "syllable", default=""), onset=_get(n, "onset", default=""),
                nucleus=_get(n, "nucleus", default=""), coda=_get(n, "coda", default=""),
                word_end=bool(_get(n, "word_end", default=True)), melisma=bool(_get(n, "melisma", default=False)),
                vib=float(_get(n, "vib", default=1.0)))


def _smooth(x, sigma_ms):
    k = max(1, int(round(3 * sigma_ms)))
    w = np.exp(-0.5 * (np.arange(-k, k + 1) / max(sigma_ms, 1e-6)) ** 2)
    return np.convolve(np.pad(x, k, mode="edge"), w / w.sum(), "valid")


def _noise(rng, n, sigma_ms, rms, hp_sigma_ms=None):
    """Smooth random curve with the given rms; hp_sigma_ms removes everything slower than that."""
    x = _smooth(rng.standard_normal(n + 8), sigma_ms)[:n]
    if hp_sigma_ms:
        x = x - _smooth(x, hp_sigma_ms)
    return x * (rms / (x.std() + 1e-12))


def _release(x):
    """0 at x <= 0, 1 at x = 1, a soft knee and then a straight line in dB (never steeper than 1.25)."""
    x = np.clip(x, 0, 1.7)
    return 1.25 * x * x / (x + 0.25)


def _abump(t, peak, s_before, s_after):
    """A bump of height 1 at `peak`: Gaussian with one width before and another after."""
    s = np.where(t < peak, s_before, s_after)
    return np.exp(-0.5 * ((t - peak) / s) ** 2)


@dc.dataclass
class Performance:
    t: np.ndarray                 # 1 ms grid, song seconds (performed time)
    midi: np.ndarray              # target pitch, MIDI (float), defined everywhere
    gain_db: np.ndarray           # target level, dB against the phrase's loud vowel (attack and release included)
    sustain_db: np.ndarray        # the same without the attack / release envelopes
    edges: list                   # the attacks and releases: dict(kind, t, len, db), planned times
    zone: np.ndarray              # 0 silence, 1 unvoiced consonant, 2 voiced consonant, 3 vowel
    notes: list                   # per note: score t0/t1, pt0 (performed vowel onset), midi, legato, vib, ...
    syls: list                    # per syllable: notes, on_d, co_d (s), end (score s), v0, v1 (performed s), stress
    segs: list                    # (t0, t1, kind, symbol, syllable): performed time; kind V / C / U
    sound0: float                 # first and last sound of the phrase (performed s)
    sound1: float
    fade_in: float                # edge fades (s) for the first and the last sound
    fade_out: float
    breath: dict | None           # dict(t0, t1, level_db, kind) or None
    warp_t: np.ndarray            # score time knots ...
    warp_d: np.ndarray            # ... and the timing offset there (performed = score + offset)
    meta: dict

    def midi_at(self, T):
        return np.interp(T, self.t, self.midi)

    def f0_at(self, T):
        return 440.0 * 2 ** ((self.midi_at(T) - 69.0) / 12.0)

    def gain_at(self, T):
        return np.interp(T, self.t, self.gain_db)

    def sustain_at(self, T):
        return np.interp(T, self.t, self.sustain_db)

    def zone_at(self, T):
        i = np.clip(np.round((np.asarray(T, dtype=float) - self.t[0]) / DT).astype(int), 0, len(self.t) - 1)
        z = self.zone[i].copy()
        z[(np.asarray(T) < self.t[0]) | (np.asarray(T) > self.t[-1])] = 0
        return z

    def perf_time(self, ts):
        return np.asarray(ts, dtype=float) + np.interp(ts, self.warp_t, self.warp_d)

    def score_time(self, T):
        g = np.arange(self.warp_t[0] - 2.0, self.warp_t[-1] + 2.0, 0.002)
        return np.interp(T, self.perf_time(g), g)

    def f0_curve(self):
        """(times, Hz) on the song clock."""
        return self.t, self.f0_at(self.t)

    def gain_curve(self, strength=1.0):
        """(times, dB) on the song clock: the level shape, scaled by `strength` (the song's A/B option
        uses 0.5; full strength measured as too much on the WORLD renderer)."""
        return self.t, strength * np.clip(self.gain_db, -40.0, 3.0)


def perform(notes, bpm=120.0, seed=0, take=0, style=None, prev_end=None, next_start=None,
            pad=(0.55, 0.45)):
    """Score -> Performance. prev_end / next_start: when the neighbouring phrases of the same
    singer end and start (song seconds); they decide the breath and the last note's release."""
    st = style or Style()
    N = [_norm(n) for n in notes]
    beat = 60.0 / bpm
    dec = lambda *k: _rng("dec", seed, *k)            # decisions: the same in every take  # noqa: E731
    siz = lambda *k: _rng("siz", seed, take, *k)      # sizes, phases, timing: per take     # noqa: E731
    # ------------------------------------------------------------ syllables
    syls = []
    for i, n in enumerate(N):
        if n["melisma"] and syls:
            syls[-1]["notes"].append(i)
        else:
            syls.append(dict(notes=[i], onset=n["onset"], nucleus=n["nucleus"], coda=n["coda"]))
    for s in syls:
        last = N[s["notes"][-1]]
        if last["melisma"] and last["coda"]:
            s["coda"] = last["coda"]
        s["word_end"] = last["word_end"]
        s["stress"] = 2 if "ˈ" in s["nucleus"] else (1 if "ˌ" in s["nucleus"] else 0)
    for k, s in enumerate(syls):
        for i in s["notes"]:
            N[i]["syl_i"] = k
    # ------------------------------------------------------------ consonant lengths, gates (score time)
    tf = float(np.clip((beat / 0.5) ** 0.5, *st.cons_tempo))

    def clen(seq, final=False):
        out = []
        for j, ch in enumerate(seq):
            c = cons_class(ch)
            d = st.cons_ms[c] * tf * (0.8 if (len(seq) > 1 and c == "glide") else 1.0)
            if final and j == len(seq) - 1 and c == "nasal":
                d *= st.final_nasal
            out.append(d / 1000.0)
        return out

    for k, s in enumerate(syls):
        s["on_d"] = clen(s["onset"])
        s["co_d"] = clen(s["coda"], final=(k == len(syls) - 1))
    for k, s in enumerate(syls):
        n_first, n_last = N[s["notes"][0]], N[s["notes"][-1]]
        if k + 1 < len(syls):
            nx = syls[k + 1]
            t_next = N[nx["notes"][0]]["t0"]
            rest = t_next - sum(nx["on_d"]) - n_last["t1"]
            s["rest_after"] = rest > st.rest_min_s
            if not s["rest_after"]:                     # sung through: coda + next onset share the room
                room = t_next - n_last["t0"]
                tot = sum(s["co_d"]) + sum(nx["on_d"])
                lim = st.cons_share * room
                if tot > lim:
                    f = lim / tot
                    s["co_d"] = [max(st.cons_min_ms / 1000, d * f) for d in s["co_d"]]
                    nx["on_d"] = [max(st.cons_min_ms / 1000, d * f) for d in nx["on_d"]]
                s["end"] = t_next - sum(nx["on_d"])
            else:
                s["end"] = n_last["t1"]
        else:
            s["rest_after"] = True
            s["end"] = n_last["t1"]
            if next_start is not None:                  # leave room to breathe before the next phrase
                need = float(np.clip(st.catch_len[0] * beat + st.catch_len[1], st.catch_len[2], st.catch_len[3])) + 0.06
                if next_start - s["end"] < need:
                    s["end"] = max(n_last["t0"] + 0.5 * (n_last["t1"] - n_last["t0"]), next_start - need)
        s["v_end"] = max(n_first["t0"] + 0.03, s["end"] - sum(s["co_d"]))
    # ------------------------------------------------------------ micro timing (the warp)
    r = siz("timing")
    wt, wd, d_prev = [], [], 0.0
    sd = st.timing_ms * 1e-3
    td = (st.take_timing_ms * 1e-3) if take else 0.0
    take_shift = float(siz("takeshift").normal(0, 0.5 * td)) if take else 0.0
    for k, s in enumerate(syls):
        d = 0.5 * d_prev + r.normal(0, sd)
        d_prev = d
        if k == 0 and not take:
            d = d_prev = 0.0                             # take 0 starts on the beat
        d = float(np.clip(d + (r.normal(0, td) if take else 0.0) + take_shift, -0.028, 0.028))
        s["delta"] = d
        wt.append(N[s["notes"][0]]["t0"]); wd.append(d)
    wt, wd = np.array(wt), np.array(wd)
    warp = lambda x: np.asarray(x, dtype=float) + np.interp(x, wt, wd)       # noqa: E731
    # ------------------------------------------------------------ segments (performed time)
    segs = []
    for k, s in enumerate(syls):
        t0 = N[s["notes"][0]]["t0"]
        a = t0 - sum(s["on_d"])
        for ch, d in zip(s["onset"], s["on_d"]):
            segs.append([float(warp(a)), float(warp(a + d)), "U" if ch in UNVOICED else "C", ch, k])
            a += d
        s["v0"], s["v1"] = float(warp(t0)), float(warp(s["v_end"]))
        segs.append([s["v0"], s["v1"], "V", s["nucleus"], k])
        a = s["v_end"]
        for ch, d in zip(s["coda"], s["co_d"]):
            segs.append([float(warp(a)), float(warp(a + d)), "U" if ch in UNVOICED else "C", ch, k])
            a += d
    for i, n in enumerate(N):
        n["pt0"] = float(warp(n["t0"]))
    sound0, sound1 = segs[0][0], segs[-1][1]
    t = np.arange(sound0 - pad[0], sound1 + pad[1], DT)
    zone = np.zeros(len(t), dtype=np.int8)
    for (a, b, kind, ch, k) in segs:
        zone[(t >= a) & (t < b)] = {"U": 1, "C": 2, "V": 3}[kind]
    # which notes start a new attack
    for i, n in enumerate(N):
        s = syls[n["syl_i"]]
        first_of_syl = s["notes"][0] == i
        prev_s = syls[n["syl_i"] - 1] if n["syl_i"] > 0 else None
        n["after_rest"] = i == 0 or (first_of_syl and prev_s["rest_after"])
        n["new_word"] = first_of_syl and prev_s is not None and prev_s["word_end"] and not n["after_rest"]
        n["legato"] = not n["after_rest"] and not n["new_word"]
        n["len"] = (N[i + 1]["t0"] - n["t0"]) if i + 1 < len(N) else (s["end"] - n["t0"])
        n["unv_before"] = first_of_syl and (any(c in UNVOICED for c in s["onset"])
                                            or (prev_s is not None and any(c in UNVOICED for c in prev_s["coda"])))
    # ------------------------------------------------------------ pitch
    # m: the notes and the glides between them. x: the excursions around them (overshoot,
    # preparation, scoops, re-attacks, consonant pulls), kept apart so that they can be capped on
    # short notes before they are added.
    eps = (st.take_corr * dec("intonation").normal(0, 1, len(N))
           + (1 - st.take_corr ** 2) ** 0.5 * siz("intonation").normal(0, 1, len(N))) * st.intonation_cents / 100.0
    if take:
        eps = eps + siz("detune").normal(0, st.take_detune_cents / 100.0)
    tgt = np.array([n["midi"] for n in N]) + eps
    m = np.full(len(t), tgt[0])
    x = np.zeros(len(t))
    trans = []
    for i in range(1, len(N)):
        d = tgt[i] - tgt[i - 1]
        if abs(d) < 0.5:
            m += d * (t >= N[i]["pt0"] - 0.02)           # same pitch again: no change to shape
            continue
        rs, rd = siz("trans", i), dec("trans", i)
        ms = (st.trans_base_ms + st.trans_per_st_ms * abs(d)) * (st.trans_up if d > 0 else st.trans_down)
        ms *= float(np.exp(rs.normal(0, st.trans_sigma)))
        ms = float(np.clip(ms, st.trans_min_ms, 1000 * st.trans_max_share * min(N[i - 1]["len"], N[i]["len"])))
        first_of_syl = syls[N[i]["syl_i"]]["notes"][0] == i
        has_on = first_of_syl and len(syls[N[i]["syl_i"]]["onset"]) > 0
        c = N[i]["pt0"] - (st.trans_lead if has_on else 0.12) * ms / 1000.0
        kk = 4.394 / (ms / 1000.0)
        m += d / (1.0 + np.exp(-np.clip(kk * (t - c), -50, 50)))
        ov = pr = 0.0
        if rd.random() < st.overshoot_p:
            ov = float(np.clip(rs.uniform(*st.overshoot_frac) * abs(d), *st.overshoot_st))
        else:
            ov = float(rs.uniform(0.02, 0.10))
        if rd.random() < st.prep_p:
            pr = float(np.clip(rs.uniform(*st.prep_frac) * abs(d), *st.prep_st))
        else:
            pr = float(rs.uniform(0.02, 0.10))
        if N[i]["len"] < st.short_note_s:
            ov *= 0.6
        if N[i - 1]["len"] < st.short_note_s:
            pr *= 0.6
        sg = np.sign(d)
        t_ov = c + 0.5 * ms / 1000.0 + 0.022
        x += sg * ov * _abump(t, t_ov, 0.40 * ms / 1000.0 + 0.006, rs.uniform(*st.overshoot_decay_ms) / 1000.0)
        t_pr = c - 0.5 * ms / 1000.0 - 0.024
        x -= sg * pr * _abump(t, t_pr, rs.uniform(*st.prep_rise_ms) / 1000.0, 0.32 * ms / 1000.0 + 0.006)
        trans.append(dict(note=i, interval=float(d), ms=ms, centre=float(c), overshoot_st=ov, prep_st=pr))
    # onsets: scoop after silence, lighter re-attack on a new word
    for i, n in enumerate(N):
        s = syls[n["syl_i"]]
        if s["notes"][0] != i:
            continue
        rs = siz("onset", i)
        on_v = n["pt0"]
        acc = n["pt0"]
        for ch, d in zip(reversed(s["onset"]), reversed(s["on_d"])):   # voicing starts with the voiced onset
            if ch in UNVOICED:
                break
            on_v -= d
        if n["after_rest"]:
            big = s["stress"] == 2 or n["len"] >= 1.5 * beat
            dep = rs.uniform(*(st.scoop_st if big else st.scoop_small_st))
            tau = rs.uniform(*st.scoop_tau_ms) / 1000.0
            x -= dep * np.exp(-np.maximum(t - on_v, 0) / tau) * (t >= on_v - 0.25)
        elif n["new_word"]:
            dep = rs.uniform(*st.reattack_st)
            x -= dep * np.exp(-np.maximum(t - acc, 0) / (st.reattack_tau_ms / 1000.0)) * (t >= acc - 0.03) \
                * np.clip((t - (acc - 0.03)) / 0.03, 0, 1)
        if s["onset"] and s["onset"][-1] in UNVOICED:    # raised after a voiceless consonant
            x += rs.uniform(*st.rise_unv_cents) / 100.0 * np.exp(-np.maximum(t - acc, 0) / (st.rise_unv_tau_ms / 1000.0)) \
                * (t >= acc)
    # consonant dips
    for j, (a, b, kind, ch, k) in enumerate(segs):
        if kind != "C":
            continue
        rs = siz("dip", j)
        dep = rs.uniform(*(st.dip_obstr_cents if ch in V_OBSTR else st.dip_sonor_cents)) / 100.0
        x -= dep * np.exp(-0.5 * ((t - 0.5 * (a + b)) / max(0.014, 0.42 * (b - a))) ** 2)
    # short notes: the excursions inside one may add up to at most short_note_cap_cents
    capped = []
    cap = st.short_note_cap_cents / 100.0
    if cap > 0:
        scale = np.ones(len(t))
        for i, n in enumerate(N):
            if n["len"] >= st.short_note_s:
                continue
            a = n["pt0"]
            b = N[i + 1]["pt0"] if i + 1 < len(N) else a + n["len"]
            sel = (t >= a) & (t < b)
            if not sel.any():
                continue
            pk = float(np.max(np.abs(x[sel])))
            if pk > cap:
                ramp = 0.012                             # the cap fades in and out over 12 ms
                w = np.clip(np.minimum(t - (a - ramp), (b + ramp) - t) / ramp, 0, 1)
                w = 0.5 - 0.5 * np.cos(np.pi * w)
                scale = np.minimum(scale, 1.0 - (1.0 - cap / pk) * w)
                capped.append(dict(note=i, before_cents=round(100 * pk, 1)))
        x = x * scale
    m = m + x
    # vibrato on long notes only
    vib_env = np.zeros(len(t))
    for i, n in enumerate(N):
        s = syls[n["syl_i"]]
        a = n["pt0"]
        b = N[i + 1]["pt0"] if (i + 1 < len(N) and N[i + 1]["syl_i"] == n["syl_i"]) else s["v1"]
        L = b - a
        amt, n["vib"] = n["vib"], False                  # the score's own amount (0 = never), then: did it get one
        if L < st.vib_min_s or amt <= 0:
            continue
        p = st.vib_p_short + (st.vib_p_long - st.vib_p_short) * np.clip((L - st.vib_min_s) / (1.2 - st.vib_min_s), 0, 1)
        if dec("vib", i).random() >= p:
            continue
        rb, rs = dec("vibbase", i), siz("vib", i)
        rate0 = float(np.clip(rb.normal(*st.vib_rate_hz), *st.vib_rate_lim))
        ext = rb.uniform(*st.vib_extent_cents) / 100.0 * float(np.clip(amt, 0.3, 1.5))
        delay = min(st.vib_delay[2], st.vib_delay[0] + st.vib_delay[1] * L) + rb.uniform(-0.02, 0.03)
        ph0 = rb.uniform(0, 2 * np.pi)
        if take:                                         # the same singer again: near, never equal
            rate0 *= 1 + rs.normal(0, 0.02)
            ext *= rs.uniform(0.85, 1.15)
            delay += rs.uniform(-0.03, 0.03)
            ph0 += rs.uniform(-1, 1) * np.pi * st.take_vib_phase
        ramp_len = float(np.clip(st.vib_ramp[0] * L, st.vib_ramp[1], st.vib_ramp[2]))
        sel = (t >= a) & (t < b + 0.05)
        tt = t[sel] - a
        xx = np.clip(tt / L, 0, 1)
        nn = len(tt)
        rate = rate0 * (1 + rs.uniform(*st.vib_accel) * xx ** 2) * (1 + _noise(rs, nn, 60.0, st.vib_fm))
        ph = 2 * np.pi * np.cumsum(rate) * DT + ph0
        env = 0.5 - 0.5 * np.cos(np.pi * np.clip((tt - delay) / ramp_len, 0, 1))
        env = env * (1 + st.vib_grow * xx) * (1 + _noise(rs, nn, 70.0, st.vib_am)) * np.clip((L - tt) / 0.07, 0, 1)
        m[sel] += ext * env * np.sin(ph)
        vib_env[sel] = np.clip(env, 0, 1)
        n["vib"] = True
        n["vib_rate"], n["vib_extent_cents"], n["vib_delay"] = rate0, ext * 100, float(delay)
    # drift and flutter
    r = siz("drift")
    own = _noise(r, len(t), st.drift_sigma_ms, 1.0, hp_sigma_ms=900.0)
    com = _noise(dec("drift"), len(t), st.drift_sigma_ms, 1.0, hp_sigma_ms=900.0)
    m += st.drift_cents / 100.0 * (st.take_corr * com + (1 - st.take_corr ** 2) ** 0.5 * own)
    m += _noise(r, len(t), 19.0, st.wobble_cents / 100.0, hp_sigma_ms=130.0) * (1 - (1 - st.wobble_in_vibrato) * vib_env)
    m += _noise(r, len(t), st.flutter_sigma_ms, st.flutter_cents / 100.0, hp_sigma_ms=45.0)
    # the release: the pitch sinks with the air
    last_v = [sg for sg in segs if sg[2] in "VC"][-1][1]
    rs = siz("fall")
    fall, fms = rs.uniform(*st.fall_st), rs.uniform(*st.fall_ms) / 1000.0
    m -= fall * np.clip((t - (last_v - fms)) / fms, 0, 1.6) ** 2
    # ------------------------------------------------------------ loudness
    G = np.full(len(t), np.nan)
    med_p = float(np.median([n["midi"] for n in N]))
    span = max(sound1 - sound0, 1e-3)
    rl = siz("level")
    long_final = len(syls) - 1
    for k, s in enumerate(syls):
        ns = [N[i] for i in s["notes"]]
        v0, v1 = s["v0"], s["v1"]
        L = max(v1 - v0, 0.02)
        base = {2: 0.0, 1: st.secondary_db, 0: st.unstressed_db}[s["stress"]]
        base += float(np.clip(st.pitch_db_per_st * (max(n["midi"] for n in ns) - med_p), -st.pitch_db_lim, st.pitch_db_lim))
        xph = (v0 - sound0) / span
        base -= st.arch_db * min(1.0, abs(xph - st.arch_peak) / max(st.arch_peak, 1 - st.arch_peak)) ** 1.5
        if s["stress"] == 0 and L <= 0.5 * beat + 0.01:
            base += st.pickup_db
        base += float(rl.normal(0, st.take_level_db if take else 0.35))
        rk = siz("shape", k)
        a0, a1, xp = rk.uniform(*st.note_rise_db), rk.uniform(*st.note_fall_db), rk.uniform(*st.note_peak_x)
        if ns[0]["after_rest"]:
            a0 += st.first_rise_db
        elif ns[0]["new_word"]:
            a0 += st.reattack_db
        if L >= st.vib_min_s:
            if k != long_final and dec("swell", k).random() < st.long_swell_p:
                xp, a0, a1 = rk.uniform(0.55, 0.68), a0 + 1.5, 2.0          # a late swell
            else:
                xp, a1 = rk.uniform(0.22, 0.34), a1 + 1.2                    # sing out, then ease off
        sel = (t >= v0) & (t < v1)
        xx = np.clip((t[sel] - v0) / L, 0, 1)
        up = -a0 * 0.5 * (1 + np.cos(np.pi * np.clip(xx / xp, 0, 1)))
        dn = -a1 * 0.5 * (1 - np.cos(np.pi * np.clip((xx - xp) / (1 - xp), 0, 1)))
        G[sel] = base + up + dn
        s["level_db"], s["x_peak"] = float(base), float(xp)
    known = np.flatnonzero(~np.isnan(G))
    Gi = np.interp(np.arange(len(t)), known, G[known])
    for j, (a, b, kind, ch, k) in enumerate(segs):       # voiced consonants: a dip, not a hole
        if kind != "C":
            continue
        dip = st.dip_obstr_db if ch in V_OBSTR else st.dip_sonor_db
        nxt = segs[j + 1] if j + 1 < len(segs) else None
        if nxt is not None and nxt[4] != k and syls[k]["word_end"]:
            dip += st.word_dip_db
        if nxt is not None and nxt[4] == k and nxt[2] == "V" and syls[k]["notes"][0] > 0 and N[syls[k]["notes"][0]]["new_word"]:
            dip += st.word_dip_db
        sel = (t >= a) & (t < b)
        Gi[sel] = Gi[sel] - dip
    G = _smooth(Gi, 9.0)
    G = G + _noise(rl, len(t), 120.0, st.level_noise_db)
    # attacks after silence and the final release: their own curve E and a list
    E = np.zeros(len(t))
    edges = []
    for i, n in enumerate(N):
        if not n["after_rest"]:
            continue
        s = syls[n["syl_i"]]
        on_v = n["pt0"]
        for ch, d in zip(reversed(s["onset"]), reversed(s["on_d"])):
            if ch in UNVOICED:
                break
            on_v -= d
        if any(ch in UNVOICED for ch in s["onset"]):
            continue                                     # the consonant shapes this start; no fade over it
        atk = st.attack_ms / 1000.0 + 0.012               # a straight line in dB, 30 dB: about 7.5 dB per 10 ms
        E -= 30.0 * (1 - np.clip((t - (on_v - 0.03)) / atk, 0, 1)) * (t < on_v - 0.03 + atk) * (t > on_v - 0.2)
        edges.append(dict(kind="attack", t=float(on_v), len=atk, db=30.0))
    for k, s in enumerate(syls):
        if not s["rest_after"]:
            continue
        lv = [sg for sg in segs if sg[4] == k and sg[2] in "VC"][-1][1]
        nlen = s["v1"] - s["v0"]
        rel = float(np.clip(st.release_ms[0] * nlen, st.release_ms[1], st.release_ms[2]))
        if s["coda"] and (s["coda"][-1] in UNVOICED or s["coda"][-1] in V_STOP or s["coda"][-1] in V_AFFR):
            rel = 0.04                                   # a stop or a hiss closes the note: only ease into it
            G -= 4.0 * np.clip((t - (lv - rel)) / rel, 0, 1) * (t < lv) * (t > lv - rel)
        else:
            E -= st.release_db * _release((t - (lv - rel)) / rel) * (t < lv + 0.25) * (t > lv - rel)
            edges.append(dict(kind="release", t=float(lv), len=rel, db=st.release_db))
        s["release_s"] = rel
    # ------------------------------------------------------------ edges and breath
    first, last = segs[0], segs[-1]
    fc, lc = cons_class(first[3]) if first[2] != "V" else "vowel", cons_class(last[3]) if last[2] != "V" else "vowel"
    # edge fades, 40 dB in this time: a stop keeps its bang, air and voice come and go at about 10 dB per 10 ms
    # (human clips: 23 ms from -30 to -6 dB at a start, 16 ms at an end, where half the ends are stops)
    fade_in = {"unv_stop": 0.012, "unv_affr": 0.018, "v_stop": 0.016, "v_affr": 0.020, "unv_fric": 0.055, "h": 0.055,
               "v_fric": 0.050}.get(fc, 0.048)
    fade_out = {"unv_stop": 0.028, "unv_affr": 0.040, "v_stop": 0.030, "unv_fric": 0.055, "v_fric": 0.055,
                "h": 0.050}.get(lc, 0.050)
    breath = None
    gap = None if prev_end is None else sound0 - prev_end
    if gap is None or gap >= st.breath_gap_s:
        bl = float(np.clip(st.breath_len[0] * beat + st.breath_len[1], st.breath_len[2], st.breath_len[3]))
        if gap is not None:
            bl = min(bl, gap - 0.08)
        if bl >= 0.12:
            b1 = sound0 - st.breath_before_s
            breath = dict(t0=b1 - bl, t1=b1, level_db=st.breath_db, kind="breath" if (gap is None or gap > 0.6) else "catch")
    meta = dict(bpm=bpm, seed=seed, take=take, transitions=trans, target_midi=tgt.tolist(), capped=capped,
                vibrato_notes=[i for i, n in enumerate(N) if n["vib"]])
    return Performance(t=t, midi=m, gain_db=G + E, sustain_db=G, edges=edges, zone=zone, notes=N, syls=syls,
                       segs=[tuple(s) for s in segs],
                       sound0=sound0, sound1=sound1, fade_in=fade_in, fade_out=fade_out, breath=breath,
                       warp_t=wt, warp_d=wd, meta=meta)


# ====================================================================== audio side (any renderer)
def edge_fades(y, sr, t_wav0, perf, edge_db=40.0, fade_out=True, info=None):
    """The phrase's own start and end: straight lines in dB (edge_db over perf.fade_in / perf.fade_out),
    put on the first and last sound that is really in the audio (a renderer can be tens of ms early or
    late against the plan), never further than 0.2 s from the planned edge. Nothing sounds before the
    start or after the end. y: mono, sample 0 at song time t_wav0. This is the fade part of the lab's
    apply_dynamics(), without its level rider (the rider measured worse: SingMOS-Pro and HNR fell)."""
    y = np.asarray(y, dtype=np.float64)
    hop = max(1, int(round(sr * 0.005)))
    win = int(round(sr * 0.025)) | 1
    w = np.hanning(win + 2)[1:-1]
    L = 10 * np.log10(np.convolve(y ** 2, w / w.sum(), "same")[::hop] + 1e-12)
    tf = t_wav0 + np.arange(len(L)) * hop / sr
    vz = perf.zone_at(tf) == 3
    ref = float(np.percentile(L[vz] if vz.sum() >= 5 else L, 85))
    ts = t_wav0 + np.arange(len(y)) / sr
    act = np.flatnonzero(L > ref - 42.0)
    a0, b1 = perf.sound0 - 0.035, perf.sound1 + 0.045 + perf.fade_out
    if len(act):
        a0 = float(np.clip(tf[act[0]] - 0.010, perf.sound0 - 0.2, perf.sound0 + 0.2))
        b1 = float(np.clip(tf[act[-1]] + 0.010, perf.sound1 - 0.2, perf.sound1 + 0.3))
    fi = np.clip((ts - a0) / max(perf.fade_in, 1e-4), 0, 1)
    fo = np.clip((b1 - ts) / max(perf.fade_out, 1e-4), 0, 1) if fade_out else np.ones(len(ts))
    if not fade_out:
        b1 = max(b1, ts[-1])
    out = y * 10 ** (-edge_db * (1 - fi) / 20.0) * 10 ** (-edge_db * (1 - fo) / 20.0) * (ts >= a0) * (ts <= b1)
    if info is not None:
        info.update(fade_a0=a0, fade_b1=b1, fade_ref_db=ref)
    return out


def breath_noise(dur, sr=48000, seed=0):
    """A synthetic in-breath (no recording): shaped noise, slow rise, quick stop. RMS 1 over its middle
    third; scale it to perf.breath['level_db'] against the vowel level and add it at perf.breath['t0']."""
    n = int(dur * sr)
    r = _rng("breath", seed)
    x = r.standard_normal(n + 512)
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1 / sr)
    shape = (f / 600.0) / (1 + (f / 600.0) ** 2) ** 0.5 / (1 + (f / 5200.0) ** 4) ** 0.5
    shape *= 1 + 1.4 * np.exp(-0.5 * ((f - 1500) / 450) ** 2) + 0.9 * np.exp(-0.5 * ((f - 3600) / 800) ** 2)
    x = np.fft.irfft(X * shape, len(x))[256:256 + n]
    tt = np.arange(n) / max(n - 1, 1)
    env = np.sin(0.5 * np.pi * np.clip(tt / 0.68, 0, 1)) ** 1.6 * np.clip((1 - tt) / 0.22, 0, 1) ** 1.2
    x = x * env
    return x / (np.sqrt(np.mean(x[n // 3:2 * n // 3] ** 2)) + 1e-12)


# ====================================================================== phrasing: breath groups
def plan_breaths(phrases, bpm, style=None, max_breath_s=6.5, join_gap_beats=0.5, long_note_s=0.6):
    """Which neighbouring phrases are ONE breath (one render). phrases: [dict(id, who, t0, t1,
    last_note_s)] in song order (t0 = first note, t1 = written end of the last note, seconds).
    Returns a list of groups: dict(ids, who, t0, t1, breath, steal) where breath is "full" (a rest
    of 0.6 s or more before it), "quick" (0.3-0.6 s), "catch" (no rest: `steal` seconds are taken from
    the last note of the group before) or "none" (first group, or the rest is too short to hear one).
    Two phrases of one singer less than half a beat apart are one breath, unless the first ends on a
    note of 0.6 s or more (it can give up time for a breath). A run over max_breath_s is cut after its
    longest note."""
    st = style or Style()
    beat = 60.0 / bpm
    join = max(join_gap_beats * beat, 0.18)
    catch = float(np.clip(st.catch_len[0] * beat + st.catch_len[1], st.catch_len[2], st.catch_len[3]))
    runs, cur = [], []
    for p in phrases:
        if cur and p["who"] == cur[-1]["who"] and p["t0"] - cur[-1]["t1"] < join \
                and cur[-1]["last_note_s"] < long_note_s:
            cur.append(p)
        else:
            if cur:
                runs.append(cur)
            cur = [p]
    if cur:
        runs.append(cur)
    groups = []
    for run in runs:
        parts = [run]
        while True:                                      # split a run that is too long for one breath
            longest = max(parts, key=lambda g: g[-1]["t1"] - g[0]["t0"])
            if longest[-1]["t1"] - longest[0]["t0"] <= max_breath_s or len(longest) == 1:
                break
            best = max(range(1, len(longest)), key=lambda j: (longest[j - 1]["last_note_s"] >= 2 * catch,
                                                               longest[j - 1]["last_note_s"]))
            ix = parts.index(longest)
            parts[ix:ix + 1] = [longest[:best], longest[best:]]
        for j, g in enumerate(parts):
            groups.append(dict(ids=[p["id"] for p in g], who=g[0]["who"], t0=g[0]["t0"], t1=g[-1]["t1"],
                               split=j > 0, last_note_s=g[-1]["last_note_s"]))
    for i, g in enumerate(groups):
        prev = groups[i - 1] if i else None
        gap = None if prev is None else g["t0"] - prev["t1"]
        g["gap_before_s"] = None if gap is None else round(gap, 3)
        g["steal"] = 0.0
        if prev is None:
            g["breath"] = "none"
        elif gap >= 0.6:
            g["breath"] = "full"
        elif gap >= 0.2:
            g["breath"] = "quick"
        elif prev["who"] == g["who"]:
            g["breath"] = "catch"
            g["steal"] = round(min(max(0.0, catch + 0.06 - gap), 0.5 * prev["last_note_s"]), 3)
        else:
            g["breath"] = "none"
    return groups
