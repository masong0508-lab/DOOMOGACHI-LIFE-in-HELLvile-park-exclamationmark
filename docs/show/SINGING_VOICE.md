# The singing voice of "Huggle Up!"

Owner, 2026-12-02: "singing quality could use a lot of more improvement, especially with how abrupt and
jarring the robotic still sounds".

This file says what was wrong, what was tried, what is in the song now, what it may use, how to render it
again, and what is still weak. Nobody on the team can listen, so every claim rests on measurements and on
pictures (spectrogram, pitch on the score, level) that were looked at. Made on 2026-12-02.

## In short

* The voice is still synthetic: Kokoro-82M speaks the words, WORLD puts them on the notes. What changed is
  how it sings. A performance model now makes the pitch move like a singer's, and a new renderer holds the
  notes, keeps the hiss under the vowels and stops notes from dying.
* Every vocal part of the song uses it: lead, double, gang, choir and the low voices of the other side.
* On the ten test phrases: notes that are mostly missing fell from 10 of 60 to 0, notes more than 50 cents
  off from 0 to 0 (the first versions had 2), Whisper medium's word error rate fell from 0.56 to
  {{LEAD_WER}}, and the hiss went from 1.8 dB over the vowels to {{LEAD_CONS}} dB under them. Note changes now
  overshoot and dip like a singer's (0.08 and 0.17 of them before, {{LEAD_OV}} and {{LEAD_PREP}} now; human
  0.60 and 0.67).
* Abruptness is only partly fixed. The dropouts are gone, but stops ("p", "t", "k") still close the sound by
  30-45 dB within 10-20 ms, and "s" is still a band of hiss up to 12 kHz.
* The learned "naturalness" predictors barely move. Read this as: clearer and steadier, not yet a person.
* Five voices of the first cast are named like commercial TTS voices. They are held for the owner and their
  parts are sung by other Kokoro voices (see "The cast").

## What was wrong (measured on the old singer)

The yardstick (below) measured the old chain on ten phrases of the song:

* **Notes died.** 10 of 60 notes were mostly not there. Kokoro's own energy curve let a forced vowel fade
  after 50-100 ms: the "u" of "up" came out at -58 to -64 dB against -21 to -29 dB for the other vowels.
* **The lead sat in a breathy range.** Kokoro rendered it at 170-300 Hz, where af_heart measures 9-12 dB of
  harmonics-to-noise; it is clean only from about 247 Hz up.
* **The hiss was sung.** WORLD's pitch tracker called many "s", "st" and "ks" voiced, so the hiss was put on
  the note and came out louder than the vowels (+1.8 dB; human singers: -8.8 dB).
* **Long notes looped.** A held note read 105 ms of the vowel back and forth every 0.8 s.
* **The pitch was a staircase.** Notes were flat lines joined by a fixed 70 ms slide: 8 % of note changes
  overshot the new note and 17 % dipped the other way first (human singers: 60 % and 67 %).
* **Words were lost.** Whisper medium got 56 % of the words wrong.

## How it was measured (the yardstick)

The voice lab (`show/build/voxlab/`, git-ignored) holds the yardstick: `eval/vox_eval.py` on ten phrases of
the song (60 notes, 41 words), rendered alone, no band. It measures words (Whisper small and medium, no
prompt), pitch against the score, how the pitch moves, abruptness (level jumps per 10 ms at phrase edges, at
note changes and anywhere), consonants against vowels, voice quality on held notes, and three learned
predictors (SingMOS, DNSMOS, UTMOS). Each phrase also gets a picture. `eval/README.md` explains every number.

The human column is nine clips of professional singers from VocalSet 1.1 (Wilkins, Seetharaman, Wahl, Pardo;
CC BY 4.0), "Row, row, row your boat". It is used for CALIBRATION ONLY and never reaches the product. It is a
slow song with few stops, so its abruptness numbers cannot be reached with this lyric.

Limits: one listener (Whisper), 41 words, ten phrases. Whisper small moves by 0.1 WER between two near-identical
renders. SingMOS-Pro moved by 0.09 when only the phrase edges changed. Treat changes under about 0.1 as noise.

## What was tried

Four approaches were built and measured by four colleagues, then checked by a fifth (the sceptic).

| approach | what it is | what it did | verdict |
|---|---|---|---|
| Performance model (`voxlab/contour/perform.py`) | numpy only: from the score it makes a target pitch curve, note ends, consonant lengths, micro timing, breaths and edge fades; the sizes were set on the human clips | note changes like a singer's (overshoot 0.43, preparation 0.43-0.50); on the old renderer the abruptness stayed (jumps 12.6 / 11.5 / 10.2 dB) and 8 notes were still missed | **used** (pitch and timing; not its level riders) |
| New renderer (`voxlab/renderer/render.py`) | Kokoro + WORLD with the energy held up, a clean pitch band per voice, the hiss marked voiceless and copied from Kokoro, vowels stretched once, levels evened | missed notes 10 -> 2, WER 0.56 -> 0.17, hiss -2.3 dB under the vowels, shimmer 4.4 -> 2.0 % | **used** (WORLD engine only) |
| Both together (the sceptic's `sceptic/combo.py`) | the model's pitch curve and note ends on the new renderer | missed notes 1, WER 0.22, overshoot 0.65, preparation 0.71; one short note 75-81 cents flat ("the" in "and the padlocks") | **used**, with the fixes below |
| Re-voicing with Seed-VC (`voxlab/svc/`) | a voice-conversion model redraws the timbre of the old singer's output | SingMOS-Pro 4.54, but WER 0.17 -> 0.54, level jumps 8.6 -> 13.2 dB, holes of 35-60 dB | **rejected**: worse where it matters, GPL-3.0 code, weights trained on NON-COMMERCIAL data |
| SoulX-Singer (`voxlab/svs/`) | a singing synthesiser that takes the score | WER 0.15, SingMOS-Pro 4.50, but two notes a whole tone off, "s" louder than the vowels, 10-16 x real time | **rejected for the product**: trained on about 42,000 h of vocals cut out of songs, sources undisclosed, singers not asked. Kept only as a benchmark |
| Level riders (`apply_dynamics`, full gain curve) | put the model's level curve onto the audio | smoother phrase edges, but SingMOS-Pro 3.74-4.11, HNR 19.5-23.2 dB, level movement 2.14 dB (human 1.4) | **not used**; half strength is an A/B option |
| PSOLA (Praat) and Rubber Band engines | other ways to move the pitch | lost notes, worse shimmer | **not used**; both are GPL tools |

Added in this step, each measured on the ten phrases:

* **The renderer and the model as product modules**, copied unchanged and checked: with the new parts switched
  off, the ten renders are bit-identical to the sceptic's.
* **Each voice's timing, measured.** The renderer must know how far Kokoro's audio runs ahead of its own frames
  (af_heart: 65 ms early). `calibrate_voice.py` measures it per voice from where the hiss of "s", "sh" and "ch"
  starts and ends. All 16 voices measured sit within 10 ms of af_heart (-55 to -71 ms), inside the renderer's
  tolerance of about 15 ms. WORLD's pitch tracker could not be used for this: it finds a pitch straight through
  the consonants.
* **Short notes cannot stack bends.** On a note under 0.2 s, overshoot, preparation, scoop and consonant dips
  together may bend the pitch by 30 cents at most. It fired where the sceptic predicted ("and" and "the" in
  p248 had 75 and 64 cents of stacked bends).
* **Sung vowels for two small words.** The two notes still more than 50 cents off were not pitch faults. In
  "nothing to see" Kokoro whispered the reduced "to" between "t" and "s" (no pitch at all), and in "and the
  padlocks" the schwa of "the" faded after 50 ms. Singers keep full vowels there. Sung as "too" and "thuh"
  they land within 35 cents (+112 -> -35 and -58 -> -34). This lives in `SUNG` in `huggle_up.py`; captions
  and lip sync still read `SYL`. Three spellings of "gle" were tried for "huggle" ("guh" with ʊ, ʌ, and "gel");
  Whisper heard them worse ("Head ghoul lab", "DIGGLE LARP", "Head go up"), so "gle" is unchanged.
* **The model's edge fades and breaths.** The phrase starts and ends now use the model's fades instead of the
  renderer's soft ramps: one click fewer, the end 6 ms quicker (more like the human ends), edge jumps
  +0.5 dB (noise). With the planned in-breath (synthetic noise, 30 dB under the loud vowel) before a phrase,
  edge jumps fell 12.6 -> 11.6 dB and no phrase starts with a hard cut. The lead breathes; the other parts do
  not.
* **A real double.** The old song doubled the lead with another voice. Singing it again with af_heart (take 1
  of the same performance) shares Kokoro's audio, so the hiss was half a copy of the lead's (correlation 0.56,
  1 = a copy) and would comb against it. af_river on the same performance measured best of six candidates:
  no missed note, hiss 7.8 dB under its vowels, hiss correlation 0.0, 13.9 cents from the lead on median
  (Ternstrom 1993: about 14 cents of scatter is accepted in unison). af_bella, the old double, still measured
  worse with its timing calibrated (2 missed notes, hiss as loud as its vowels).
* **The other parts on the new chain.** Every candidate voice sang the four huggle phrases (women at pitch,
  men an octave down). All passed: at most 2 missed notes of 20, no note 50 cents off, at most one click. The
  men measure 20-24 dB of harmonics-to-noise, because the renderer sings them inside their clean band and WORLD
  moves them down (rendered at 85-175 Hz directly they measured 0-10 dB).

## The numbers

Ten test phrases. "final, alone": the lead as the song renders it, each phrase alone. "final, in the song": the
same ten phrases cut out of the finished song's lead stem (with breaths, and with neighbours sung in the same
breath). Down / up / "to human" say which way is better.

{{BIG_TABLE}}

## What is in the product now

| file | what it is |
|---|---|
| `show/audio/voice/perform.py` | the performance model: pitch curve, note ends, consonant lengths, micro timing, vibrato, breaths, edge fades, breath groups. numpy only, deterministic, 14 ms per phrase |
| `show/audio/voice/sing_render.py` | the renderer (Kokoro + WORLD) and `sing()`, which wires the two together. WORLD engine only. A guard refuses any voice that is not cleared |
| `show/audio/voice/singing_voices.json` | every Kokoro voice: may it sing (ok / deny / hold / unfit / unmeasured) and why, its clean pitch band, its measured timing |
| `show/audio/voice/calibrate_voice.py` | measures a voice's timing and writes it into the table |
| `show/audio/voice/singer.py` | the old singer, unchanged (the renderer reuses its frame plan) |
| `pilot_proof/song/huggle_up.py` | `render_vocals()` sings every part through `sing()`, one render per breath group; `SUNG`, `TAKE`, the cast; `vox_levels()` measures the vocal against the band |
| `pilot_proof/song/vox_check.py` | cuts the test phrases out of the finished lead stem, runs the yardstick, and runs Whisper over the whole lead |

How a part is sung:

1. The phrases of one voice in one stem are grouped into breaths (`plan_breaths`): phrases less than half a
   beat apart are one breath, unless the first ends on a note of 0.6 s or more; a breath over 6.5 s is cut after
   its longest note. One breath group is one render. The lead has 30 groups for its 40 phrases.
2. `perform()` gets the group's notes at their written lengths, when the singer's previous group ended and when
   the next starts. It decides the pitch curve, where each syllable ends, a catch breath taken from a long last
   note, and whether a breath is heard before the group (after 0.3 s of rest or more).
3. The renderer sings the notes with those ends and that pitch curve. The phrase gets the model's edge fades.
   The lead gets its breaths.
4. The paste into the stem is unchanged: peak 0.5, 6 ms fades, the part's pan, a few ms of scatter for the gang.
   Each group is cached by its content (notes, voice, timing, code) in `vox_cache/`.

### The cast

| part | voices | notes |
|---|---|---|
| lead | af_heart | unchanged |
| double (chorus, huggle, ending) | af_river, take 1 of the lead's performance | was af_bella |
| gang | bf_isabella, bf_emma, af_jessica; am_eric, am_michael, am_liam (an octave down) | was af_nova, bf_emma, af_sky, am_puck, am_michael, am_fenrir |
| choir (intro) | the gang and the double | |
| the other side (second huggle) | bm_lewis, am_adam, bm_daniel (an octave down) | was am_onyx, am_adam, bm_daniel |

af_nova, af_sky, am_puck, am_fenrir and am_onyx carry the names of commercial TTS voices (OpenAI's Nova, Sky,
Onyx; Google's Puck and Fenrir). Kokoro's card says its training data includes synthetic audio from closed TTS
providers, and "Sky" is the ChatGPT voice OpenAI paused after an actress objected that it sounded like her. This
is an inference from names, not proof, but the house rule forbids imitation, so they are held until the owner
decides. To bring one back: set its `status` to `ok` in `singing_voices.json`, run
`calibrate_voice.py <voice> --write`, and put it back in `V_GANG` / `V_SHADE`.

## Placing the voice in the mix

{{LEVELS}}

## Licences

On the product path (nothing non-commercial, nothing GPL):

| what | licence | note |
|---|---|---|
| Kokoro-82M v1.0 (ONNX) and its voices | Apache-2.0 | the patched sing and analysis graphs come from `kokoro_patch.py`; Apache-2.0 allows them and puts no condition on the audio. Kokoro's card says its training data includes synthetic audio from closed TTS providers; a residual risk for a sold show |
| WORLD, through pyworld | modified BSD (WORLD), MIT (pyworld) | signal processing, no data inside |
| numpy, scipy, soundfile, onnxruntime | BSD-3-Clause / MIT | |
| `perform.py`, `sing_render.py`, `calibrate_voice.py` | the project's own | VocalSet entered only as measured numbers; keep the credit line in `perform.py` |
| the breath | the project's own | filtered random numbers, no recording |

Voices: only Kokoro's synthetic voices. Denied for good (real people's recordings, per Kokoro's VOICES.md):
jf_gongitsune, jf_nezumi, jf_tebukuro, jm_kumo (a TV Nishi-Nippon reader, CC BY 3.0) and ff_siwis (SIWIS,
CC BY 4.0). Held for the owner (named like commercial TTS voices): af_sky, af_nova, af_alloy, am_echo,
am_onyx, bm_fable (OpenAI), af_kore, af_aoede, am_puck, am_fenrir (Google); also, by our own reading of the
names, the eight Chinese voices named like Microsoft Azure voices, and the three "santa" voices (a character).
Not checked: whether common first names (bella, adam, michael, emma, george, daniel, eric, river, jessica,
isabella, liam, lewis) match voices of providers whose lists we could not read (ElevenLabs answered HTTP 403).
For common names a match is weak evidence; the owner may still want to look.

Measuring only, never shipped: Praat through parselmouth (GPL-3.0), eSpeak NG through phonemizer (GPL-3.0),
SingMOS (ITS WAV2VEC 2.0 COPY ON HUGGING FACE STATES NO LICENCE), DNSMOS, UTMOS, faster-whisper / Whisper (MIT).
VocalSet (CC BY 4.0): calibration only, never in a mix, a prompt or a training set.

Not used, and why (the rights check, 2026-12-02; not a lawyer's opinion):

* Seed-VC: GPL-3.0 code; WEIGHTS TRAINED ON EMILIA-101K, CC BY-NC 4.0 (NON-COMMERCIAL); THE SINGING FINE-TUNE
  DATA IS UNKNOWN. Keep its renders (`voxlab/svc/out`) out of any delivery.
* SoulX-Singer: Apache-2.0 on paper, but TRAINED ON ABOUT 42,000 H OF VOCALS SEPARATED FROM SONGS, SOURCES
  UNDISCLOSED, SINGERS NOT ASKED. Needs an owner and legal decision before any use.
* The renderer's PSOLA (Praat, GPL-3.0+) and Rubber Band (GPL-2.0+ or paid) engines: removed from the product
  module.
* OpenVPI NSF-HiFiGAN, M4Singer, ACE-Opencpop, mame-singer-oss, GiantAILab/YingMusic-Singer (NON-COMMERCIAL);
  character and real-singer voice banks (OpenUtau, DiffSinger, NNSVS/ENUNU); BigVGAN v2 and the -Plus /
  TriStream singers (TRAINING DATA UNKNOWN); so-vits-svc (AGPL-3.0).

Credits the title song must print (the song is built outside the mix lint, `show/tools/showtk/mix.py`, so add
them by hand to the title's credits):

* Voices: Kokoro TTS (synthetic)
* Salamander Grand Piano V3 by Alexander Holm (CC BY 3.0)
* Drum samples: DWSD / freesound.org (CC BY)

StyleTTS2 (Kokoro's base) asks that listeners be told the voices are synthetic; the first line does that.

No new model was downloaded for this, so `fetch_audio_assets.sh` and `licences.toml` are unchanged. The
`tts:kokoro` row in `licences.toml` cannot refuse a single voice; `singing_voices.json` and the guard in
`sing_render.py` do that for the singer.

## How to render again

From the repo root, `V=show/build/venv/bin/python`. The binaries come from `sh show/tools/fetch_audio_assets.sh`.

```sh
$V pilot_proof/song/huggle_up.py show/build/huggle_up            # the song (band about 2-10 min, vocals 10-25 min the first time)
$V pilot_proof/song/huggle_up.py show/build/huggle_up --remix    # reuse the band; vocals come from vox_cache
$V pilot_proof/song/huggle_up.py show/build/huggle_up --vox-only # only the vocal stems
$V pilot_proof/song/huggle_up.py show/build/huggle_ab --vox-gain=0.5   # the A/B: half of the model's level curve
$V pilot_proof/song/vox_check.py show/build/huggle_up            # the yardstick on the lead, and Whisper over the lead
$V show/audio/voice/calibrate_voice.py af_river --write          # measure a voice's timing (before it may sing)
$V show/audio/voice/sing_render.py                               # a four-note self-test
```

The vocals are deterministic (seeded) and use 2 threads. They cost about 1.6-4 s of compute per sung second,
depending on the machine's load; the song has {{VOICE_SECONDS}} voice-seconds in {{GROUPS}} breath groups. The
yardstick needs the voice lab (`show/build/voxlab/eval`, set up by its `setup_eval.sh`); it is git-ignored.

## What is still weak (and what a human singer would fix)

{{WEAK}}
