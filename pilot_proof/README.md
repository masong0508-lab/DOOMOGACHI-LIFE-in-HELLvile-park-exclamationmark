# Pilot cold open: crayon storybook (s01-s07) + live-action proof (p01-p13)

A 70-second proof that the pilot can look and move like the teaser trailer.
It is built on the teaser's own toolkit in `../trailer` (`tk.c`, `tk_chibi.c`,
`main.c`, the game's real palette and the chiptune synth), which it reuses
without changing anything there. Every frame is drawn procedurally at 240x160.

Pacing: shots last 4-8 s, with a few longer comic holds. The energy comes from
inside each shot: constant squash, stretch and overshoot, camera push-ins and
drifts, sfx hits, pop-in sound words, and small shakes on impacts. Extreme
close-ups are used only for the big beats (the M and the egg).

## Build

```sh
make BUILD=/some/dir                       # /some/dir/pilot
/some/dir/pilot --list | --png SHOT F out.png | --sheet SHOT out.png | --raw | --wav out.wav
./assemble.sh /some/dir/pilot TAKES_DIR out.mp4   # 1080p, AAC, with the Mayor takes
```

`TAKES_DIR` is the show's locked Mayor take store (`show_lib/takes/mayor/ep101`).
The takes are looked up by the line ids in `show/ep101/voice.lock`:

- `co12_hum`: the creator's recorded hum of the melody
- `co13_heehee`: "...Hee. Hee."
- `co15_perfect`: "Perfect."
- `co18_stay`: "Stay."

Each take runs through a dialogue chain (rumble cut, denoise, de-mud,
presence, de-ess, 3:1 compression, light slap, loudness match) before it is
placed in the mix. The new short lines are dialogue boxes with synth babble.

## Files

| file | what it holds |
|---|---|
| `wd.c/h` | World-space camera drawing: shaded blobs, tris, lines, world-scaled font, crayon post |
| `mayor.c/h` | Mayor Giggs as a turkey with Mad Hatter energy, posable, drawn natively at any zoom |
| `sets.c/h` | Bandstand at dawn, GIGGLE banner with an old mystery M underneath, fountain, Wall, plaza, bakery, egg, crayon inserts |
| `shots.c` | The 13 shots and their sfx |
| `music.c` | The melody (from the creator's pad1.mid, 150 bpm, 3/4) as a music box and as a waltz |
| `timeline.c` | Shot order and durations |

## The acting rig, the main title and its song (2026-12-02)

| file | what it holds |
|---|---|
| `rig.c/h` | The acting rig: one jointed plush puppet for the critter cast (skins: Sunny, Pip, Father Fuzz, Dr. Bloom, Nana, Steamy, Hattie, Kevin, Mascotty, citizens, Hellvile silhouettes) and the pet. A shot writes a pose function of time; `rig_play` replays the last 26 frames through springs, so ears, tails, bellies and heads follow through and overshoot by themselves. Helpers: `k_antic` (anticipation), `act_jump` (squat, launch, hang, land, settle), `act_run`, `act_walk`, `act_bob`, `act_hug` |
| `scenes/rigsheet.c` | A model sheet of the rig: the cast, one jump at eight moments, a run |
| `scenes/title.c`, `scenes/title_kit.h` | The main title "Huggle Up!": 77 shots in 2,700 frames, cut on the song's grid (180 BPM: a beat is 10 frames, a bar is 40). The board and the reasons are in `docs/show/INTRO_REDO.md` |
| `song/huggle_up.py` | The song: score, lyric with a phoneme spelling per syllable, arrangement, mix and master, built on `show/audio/kit` and the Kokoro + WORLD singer in `show/audio/voice` |
| `assemble_title.sh` | Title frames + the song master + the picture's own sound effects, as a 1080p mp4 with the lyric as a soft subtitle track |

```sh
sh ../show/tools/fetch_audio_assets.sh                               # once per machine: samples and voice models (about 1 GB)
../show/build/venv/bin/python song/huggle_up.py ../show/build/huggle_up   # the song: about 10 minutes the first time, then --remix
make BUILD=/some/dir /some/dir/title
./assemble_title.sh /some/dir/title ../show/build/huggle_up out.mp4
```

Motion rules every new shot follows: an anticipation before a move, a squash on a landing, an overshoot and a
settle after it; feet stay planted unless a step is drawn; a shadow stays on the ground under a jump; the
camera moves for a reason. No pose pops in from nothing, and nobody slides.
