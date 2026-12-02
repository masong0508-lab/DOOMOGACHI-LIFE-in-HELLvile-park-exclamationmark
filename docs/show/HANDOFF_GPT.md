# Handoff: the pilot's engine and art base, for another assistant

Written 2026-12-02 so another assistant (for example ChatGPT) can keep building the TV pilot
"BOREagotchi TIME! in HELLVILE PARK..." (episode 101, "Mingle Night") on the same engine and the same
look. Please do not redraw the show from scratch. Every frame is drawn by the C code in this package.
Build it, render the sheets, and change the code.

The older handover (`docs/show/HANDOVER.md`) covers the first rough cut, which was made with the PS1
show engine. This file covers the current pilot work, which lives in `pilot_proof/`.

## 1. The two zip files

| file | what is in it |
|---|---|
| `boreagotchi_engine_src.zip` | The source, exactly as committed: the renderer, the acting rig, every scene, the main title, the song's score, the audio kit, the game's palette and portrait painter, the 1000 citizens, and the show's docs. |
| `boreagotchi_baseline.zip` | The look, rendered by that source: a contact sheet of every shot (title, cast sheet, rig sheets, the climax scenes SC49 and SC50, the cold open), a key frame of every title shot at 960x640, the palette (`pal.h`), the title preview video, and the commit it came from. |

Use the baseline images as the reference. A new frame should look like it belongs on those sheets.

## 2. How the engine works

* **Plain C, drawn in code.** The screen is 240x160 pixels, 30 frames a second, indexed colour from the
  game's own palette (`core/src/palette.c`, turned into `pal.h` by `trailer/pal_gen.py`). There are no
  bitmaps for characters or sets. Everything is shapes, gradients and dithering.
* **The toolkit** is `trailer/tk.c` and `trailer/tk.h`: `tk_rect`, `tk_circle`, `tk_ellipse`, `tk_tri`,
  `tk_line`, `tk_vgrad` (dithered gradient), `tk_dither_rect`, text, dialogue boxes, and post effects
  (`tk_post_shake`, `tk_post_flash`, `tk_post_fade`, `tk_post_iris`, ...). `trailer/main.c` is the
  command line shared by every program.
* **The world camera** is `pilot_proof/wd.c` (`wd.h`): world-space shapes, a camera with zoom, and a
  crayon finish.
* **The acting rig** is `pilot_proof/rig.c` (`rig.h`). Each character is one jointed puppet (`Pose`)
  with a `Skin` (colours, ears, tail, face). A shot writes a pose function of time. `rig_play` replays it
  through springs, so ears, tails, bellies and heads follow through by themselves. Timing helpers:
  `k_antic` (anticipation), `k_back` (overshoot), `k_snap`, `k_pop`, `k_drift`, `k_hold`, `k_spring`.
  Actions: `act_walk_to` (planted feet), `act_jump`, `act_hop`, `act_land_heavy`, `act_run`, `act_bob`,
  `act_hug`, `act_cheer`, `act_idle`, `act_say` and `act_lip` (mouth shapes), `act_cry`.
  Animation is on twos by default (12 drawings a second, the anime way). Build with `-DRIG_AUTO_STEP=1`
  for ones.
* **The Mayor and Bonejangles** have their own rigs (`mayor.c`, inside `cast.c`).
* **Sets** are in `sets.c` (bandstand, GIGGLE banner, fountain, the Wall, plaza, bakery, egg).
* **Scenes.** Each scene is one program: `pilot_proof/scenes/<name>.c` holds its shots and timeline.
  The main title is `scenes/title.c` with seven section files `title_1_intro.h` to `title_7_end.h`, the
  frame map `F_*` in `title_kit.h`, and the lip-sync track `title_lip.h`.

### Build and look

Needs gcc, make, python3 (Linux or macOS).

```sh
cd pilot_proof
make BUILD=/tmp/b /tmp/b/title            # any scene: /tmp/b/sc49, /tmp/b/castsheet, /tmp/b/pilot ...
/tmp/b/title --list                       # every shot, start and length; the title is 98.00 s
/tmp/b/title --png SHOT FRAME out.png     # one frame at 4x
/tmp/b/title --sheet SHOT out.png [STEP]  # a contact sheet of one shot
/tmp/b/title --raw | ffmpeg -f rawvideo -pix_fmt rgb24 -s 240x160 -r 30 -i - out.mp4
```

The song is `pilot_proof/song/huggle_up.py` (Python, on the audio kit in `show/audio/kit`, with a
Kokoro + WORLD singer in `show/audio/voice`). The voice models are not in the zip. They are about 1 GB
and `show/tools/fetch_audio_assets.sh` downloads them. `pilot_proof/assemble_title.sh` puts the picture
and the song together into a 1080p video.

## 3. The song's grid (the title)

180 BPM, 4/4. One beat is 10 frames. One bar is 40 frames. The title is 2,940 frames (98.00 s).
Every cut lands on a beat. The huggle motif is sung twice, back to back (frames 1920 and 2160), as a
post-chorus before the ending bridge. The owner's rules for the song: one clean form, no stop, no record
scratch, no tempo change.

## 4. The rules for any new work

These come from the owner and are never relaxed.

* PG-21 adult comedy. No sexual content. Anything suggestive is adults only. Children are never in
  anything suggestive, never harmed on screen, never possessed or touched by the fog.
* Gore only on adults and demons. No real-world hate. Self-harm is never a joke.
* A hug toward a child stays a plain hug, and the child may decline it.
* Canon: Sunny never speaks or sings (pronoun: they). The pet only says "beep.". The Mayor never finishes
  the Mingle. Mascotty never moves. Geography: HaHaland on the left, the Wall in the middle, Hellvile on
  the right.
* Before episode 108, Hellvile's people are only hands, voices and silhouettes. No wide establishing shot
  of Hellvile until Season 3. The Wall never opens until the Season 3 finale.
* Motion: an anticipation before a move, a squash on a landing, an overshoot and a settle after it. Feet
  stay planted unless a step is drawn. Nobody slides. The camera moves for a reason. No slideshow
  stills, no needless zooms, no placeholder art.

## 5. Where the story and the look are written down

| file | what |
|---|---|
| `docs/show/SERIES_OVERVIEW.md` | The series, the cast, the seasons (Appendix B: pronouns). |
| `docs/show/PILOT_TREATMENT.md`, `PILOT_BEATSHEET.md`, `ep101/` | The pilot's story and script. |
| `docs/show/INTRO_REDO.md` | The main title: the song's form, the lyric, the board. |
| `docs/show/ANIME_STRUCTURE_STUDY.md` | 37 structure rules from a study of 482 anime episodes. |
| `docs/show/CAST_MODELS.md`, `cast_survey/` | The game's character models on every port, and how the show's cast should match them. |
| `docs/show/GAG_BIBLE.md` | The comedy. |
| `docs/sequel/TV_CONTINUITY.md` | Later seasons. |
| `docs/design/held/status/PILOT.md` | What was in progress on 2026-12-02. |

## 6. What was in progress when this was written

* The song's ending (after the second huggle) was being rewritten, and the huggle sequence re-boarded so
  its second pass shows the Wall dividing the two sides in real perspective.
* The title's sections 1 to 4 were in an animation polish pass.
* The cold open's sound was being rebuilt on the music box's bar grid.
* The singing voice was being made less robotic: a performance model (`show/audio/voice/perform.py`)
  plus a better renderer (`sing_render.py`).
* A locked outline and script v3 of the pilot, built on the anime study.
* A cast pass: the protagonists drawn from their game looks, and crowds cast from the 1000 citizens in
  `core/data/roster`.

If the repository is reachable, the newest state is on the branch `claude/nice-allen-gr6czm`.
