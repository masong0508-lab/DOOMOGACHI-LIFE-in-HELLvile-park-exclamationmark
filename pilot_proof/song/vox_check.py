#!/usr/bin/env python3
"""Measure the sung lead of a finished "Huggle Up!" render with the singing yardstick.

    show/build/venv/bin/python pilot_proof/song/vox_check.py [OUT_DIR] [--stem FILE] [--label NAME]
        [--no-mos] [--no-eval] [--no-asr]

OUT_DIR is the song's output folder (default show/build/huggle_up). It needs vox_lead.wav, the dry lead
stem that every full render (and --vox-only) writes.

1. Cuts the yardstick's ten test phrases out of the lead stem, from the first note - 0.4 s to the last
   note + 0.3 s (the window the singer's own renders have), into OUT_DIR/vox_check/<id>.wav (mono 48 kHz,
   peak 0.5) with offsets.json. In the song several of them share a breath with their neighbours, so a
   cut can start or end inside singing; that is the song as sung.
2. Runs the yardstick (vox_eval.py) on them -> vox_check/metrics.json and vox_check/plots/<id>.png.
3. Prints the yardstick table: baseline (the old singer), this render, human.
4. Runs Whisper medium over the whole lead stem (word times) and lists every sung line of the lead whose
   words it hears wrong -> vox_check/whisper_lines.json.

The yardstick lives in the git-ignored voice lab: show/build/voxlab/eval (on a fresh machine: its
setup_eval.sh). It uses GPL tools (Praat, eSpeak NG) for MEASURING ONLY; nothing of it reaches the audio.
"""
import argparse
import importlib.util
import json
import os
import subprocess
import sys

import numpy as np
import soundfile as sf

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
EVAL = os.path.join(REPO, "show", "build", "voxlab", "eval")
SR = 48000


def load_song():
    spec = importlib.util.spec_from_file_location("huggle_up", os.path.join(HERE, "huggle_up.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def cut_phrases(hu, x, out, ts):
    os.makedirs(out, exist_ok=True)
    offsets = {}
    for p in ts["phrases"]:
        t_first = p["start_beat"] * hu.SPB
        a = int(round((t_first - 0.4) * SR))
        b = int(round((t_first + p["notes"][-1]["end"] + 0.3) * SR))
        y = np.zeros(b - a)
        lo, hi = max(a, 0), min(b, len(x))
        y[lo - a:hi - a] = x[lo:hi]
        pk = np.abs(y).max()
        if pk > 0:
            y = y / pk * 0.5
        sf.write(os.path.join(out, p["id"] + ".wav"), y, SR, subtype="PCM_24")
        offsets[p["id"]] = 0.4
    with open(os.path.join(out, "offsets.json"), "w") as fh:
        json.dump(offsets, fh, indent=1)


def lead_lines(hu):
    """(t0, t1, words) for every phrase the lead sings, in song order."""
    out = []
    for start, who, text in hu.PHRASES:
        if not any(stem == "lead" for stem, _ in hu.WHO[who]):
            continue
        ph = [x for x in hu.parse_phrase(start, text) if not x[5]]
        words, cur = [], ""
        for (t, d, p, syl, wend, mel) in ph:
            if syl == "lup" and cur:                 # "Hug-gle-lup" is sung "huggle up": two words
                words.append(cur); cur = ""
            cur += hu.SHOW_AS.get(syl, syl)
            if wend:
                words.append(cur); cur = ""
        if cur:
            words.append(cur)
        out.append((ph[0][0] * hu.SPB, (ph[-1][0] + ph[-1][1]) * hu.SPB, " ".join(words)))
    return out


def whisper_lines(hu, x, out, model="medium"):
    sys.path.insert(0, EVAL)
    import vox_eval as V
    from faster_whisper import WhisperModel
    from scipy.signal import resample_poly
    m = WhisperModel(model, device="cpu", compute_type="int8", cpu_threads=2)
    lines = lead_lines(hu)
    # the stem from 1 s before the first sung line to 1.5 s after the last (Whisper tends to drop the first
    # line after the 10 s of silence the song starts with)
    a0 = max(0.0, lines[0][0] - 1.0)
    seg = x[int(a0 * SR):int((lines[-1][1] + 1.5) * SR)]
    x16 = resample_poly(seg / max(1e-9, np.abs(seg).max()) * 0.5, 1, 3).astype(np.float32)
    segs, _ = m.transcribe(x16, language="en", beam_size=5, temperature=0.0, condition_on_previous_text=False,
                           vad_filter=False, word_timestamps=True)
    words = [(w.start + a0, w.end + a0, w.word) for s in segs for w in (s.words or [])]
    # every heard word goes to ONE line: the one sung at its middle, else the nearest (within 1 s)
    owner = []
    for (a, b, w) in words:
        c = 0.5 * (a + b)
        dist = [0.0 if t0 - 0.1 <= c < t1 + 0.1 else min(abs(c - t0), abs(c - t1)) for (t0, t1, _) in lines]
        k = int(np.argmin(dist))
        owner.append(k if dist[k] <= 1.0 else -1)
    rows, errs, n_ref = [], 0, 0
    for li, (t0, t1, lyric) in enumerate(lines):
        heard = " ".join(w.strip() for (a, b, w), o in zip(words, owner) if o == li).strip()
        ref = V.norm_words(lyric)
        hyp = V.align_compounds(ref, V.norm_words(heard))
        e = V.lev(ref, hyp)
        errs += e
        n_ref += len(ref)
        rows.append(dict(t=round(t0, 2), beat=round(t0 / hu.SPB, 1), lyric=lyric, heard=heard, word_errors=int(e),
                         words=len(ref)))
    res = dict(model=model, wer=round(errs / max(1, n_ref), 3), word_errors=int(errs), words=int(n_ref),
               words_heard_outside_lines=int(sum(o < 0 for o in owner)),
               lines=len(rows), lines_wrong=sum(r["word_errors"] > 0 for r in rows), rows=rows,
               full_text=" ".join(w for (_, _, w) in words).strip())
    with open(os.path.join(out, "whisper_lines.json"), "w") as fh:
        json.dump(res, fh, indent=1, ensure_ascii=False)
    print(f"Whisper {model} over the whole lead stem: {res['word_errors']} of {res['words']} words wrong "
          f"(WER {res['wer']}), {res['lines_wrong']} of {res['lines']} lines misread:")
    for r in rows:
        if r["word_errors"]:
            print(f"  beat {r['beat']:6.1f}  sung: {r['lyric']!r:44s} heard: {r['heard']!r}")
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", nargs="?", default=os.path.join(REPO, "show", "build", "huggle_up"))
    ap.add_argument("--stem", default=None, help="the lead stem (default OUT/vox_lead.wav)")
    ap.add_argument("--label", default="song_lead")
    ap.add_argument("--dir", default=None, help="where to put the cuts (default OUT/vox_check)")
    ap.add_argument("--no-mos", action="store_true")
    ap.add_argument("--no-eval", action="store_true")
    ap.add_argument("--no-asr", action="store_true", help="skip the whole-stem Whisper pass")
    a = ap.parse_args()
    if not os.path.exists(os.path.join(EVAL, "vox_eval.py")):
        raise SystemExit(f"the yardstick is not here: {EVAL} (see docs/show/SINGING_VOICE.md)")
    os.environ.setdefault("OMP_NUM_THREADS", "2")
    hu = load_song()
    stem = a.stem or os.path.join(a.out, "vox_lead.wav")
    x, sr = sf.read(stem, always_2d=True)
    assert sr == SR, sr
    x = x[:, 0].astype(np.float64)
    out = a.dir or os.path.join(a.out, "vox_check")
    ts = json.load(open(os.path.join(EVAL, "testset.json")))
    cut_phrases(hu, x, out, ts)
    py = sys.executable
    if not a.no_eval:
        cmd = [py, os.path.join(EVAL, "vox_eval.py"), "--testset", os.path.join(EVAL, "testset.json"),
               "--wavdir", out, "--out", os.path.join(out, "metrics.json"), "--label", a.label]
        if a.no_mos:
            cmd.append("--no-mos")
        subprocess.run(cmd, check=True)
        subprocess.run([py, os.path.join(EVAL, "compare.py"), os.path.join(EVAL, "baseline", "metrics.json"),
                        os.path.join(out, "metrics.json"), os.path.join(EVAL, "human", "metrics.json")], check=True)
    if not a.no_asr:
        whisper_lines(hu, x, out)


if __name__ == "__main__":
    main()
