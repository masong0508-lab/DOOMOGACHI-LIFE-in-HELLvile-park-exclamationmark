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

## The scenes (SC14 to SC60)

One program for each scene: `scenes/sc14.c` to `scenes/sc56.c`, and `scenes/end.c` for the tag, the credits and the
button. What happens in them, and how it is drawn, is in `docs/show/ep101/PILOT_SCRIPT_v2.md` ("As drawn").

```sh
make BUILD=/some/dir                                          # every scene, the cold open and the title
/some/dir/sc22 --list                                         # its shots and their lengths; the other options are above
python3 tools/test_fair_seek.py /some/dir sc22                # a frame is the same alone and in the film; no name = every scene
python3 tools/assemble_episode.py /some/dir TITLE_MIX OUT     # the whole episode; "-" when there is no title mix
```

Three rules keep the film steady. A frame depends only on its time in the scene, never on the frame before it. A scene is
as long as its beat in `docs/show/PILOT_BEATSHEET.md`. SC52 plays before SC51.

### The places and the props

One drawing for each, so that a thing that comes back is the same thing. Change it here, and every scene that shows it
follows.

| file (`scenes/`) | what it holds |
|---|---|
| `story_props.h` | What carries the story: the Mayor's clipboard, the pink ticket, page one with its wet ink, Nana's tin and the key, the sparkler, the schedule, the grey sheet, and Mr. Flops when he has to act |
| `fair_set.h` | The Midsummer Giggle by day: tents, booths, neighbours, the boards, the Wall at the right |
| `stand_set.h` | The bandstand in the evening: lanterns on the north half and none on the south |
| `bake_set.h` | The bake tent and Nana's stall: cakes, pies, muffins, and her paw stamp |
| `night_set.h` | The fair after dark, and Sunny's pink "1" on its lantern |
| `giggle_night.h` | The whole town at the bandstand at 20:00 and 21:00 |
| `dark_set.h` | The same fair with every lamp out |
| `chalk.h` | The poem on the boards, as one hand writes it |
| `freeze_set.h` | The bandstand while the town stands still, and after |
| `gate_set.h` | The Wall and the sealed gate at night, and the small breath that goes home to it |
| `pocket.h` | The Mayor's waistcoat pocket, close: the sparkler, the grey page |
| `crate_acting.h`, `launch_props.h` | Pip on the crate; the smallest rocket, the sparkler's light, the torn boards |
| `fog_set.h` | The fog: banks, tongues, a thin sheet on the ground, the breath between the boards, and light that falls on it |
| `lantern_set.h` | The bandstand with one light left: Bonejangles' ribs. His red eyes and his gaze, the double voice, the cake table in front of the boards, and the sounds of all that |
| `held_set.h` | The town in front of him, stopped in the middle of a party |
| `hill_set.h` | Launch Hill, and what the light of a firework does to it |
| `home_set.h` | The Pink Door Cottage from the inside |
| `mingle.h` (one folder up) | The Mingle, the creator's own melody: the score plays it and the Mayor hums it |
| `dippinn_mark.h` | The studio's wordmark for the last card |
| `clergy_acting.h`, `panic_acting.h`, `fog_acting.h`, `fair_acting.h`, `act4b_common.h` | Staging that the scenes of Acts One to Four share |
