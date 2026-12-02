# START HERE

## The prompt to paste (the owner pastes this with the zip)

> This zip is my TV pilot "BOREagotchi TIME! in HELLVILE PARK..." and the engine that draws every frame
> of it. Unzip it, read START_HERE.md and HANDOFF_GPT.md, and keep working on it in the same engine and
> the same look. Build the code and render frames to check your work. Do not redraw the show in another
> style and do not ask me for files: everything you need is in the zip, and START_HERE.md lists the
> decisions I have already made. Follow its "what to do next" list in order, and send me a short video or
> contact sheet after each step.

## What is in the zip

| folder | what |
|---|---|
| `src/` | The source. `src/pilot_proof/` is the pilot (C). `src/trailer/` is its drawing toolkit. `src/core/` holds the game's palette, portrait painter and the 1000 citizens. `src/show/audio/` is the audio kit and singer (Python). `src/docs/show/` is every story and design document. |
| `baseline/` | The look, drawn by this source: contact sheets of every section (`sheets/`), title key frames every 2 seconds at 960x640 (`frames/`), the palette (`pal.h`), the title preview (`title_preview_v4.mp4`). New work must look like it belongs here. |
| `audio/` | The title song as rendered: the master (`huggle_up.flac`), the stems (`bus_*.flac`), the lyric with timings (`lyrics.json`, `lyrics.srt`), the MIDI of every part (`midi/`), and its loudness numbers (`qa.txt`). |
| `HANDOFF_GPT.md` | How the engine works and the rules. |

## Everything needed is here. Nothing must be downloaded.

* The pilot builds with gcc, make and python3 only:
  `cd src/pilot_proof && make BUILD=/tmp/b /tmp/b/title && /tmp/b/title --list` (it must print `total 98.00s`).
  The zip was checked this way, in an empty folder, before it was sent.
* Frames: `/tmp/b/title --png main 1920 out.png` (shot name, frame), sheets: `--sheet main out.png 40` (one cell a bar),
  video: `/tmp/b/title --raw | ffmpeg -f rawvideo -pix_fmt rgb24 -s 240x160 -r 30 -i - -vf scale=960:640:flags=neighbor out.mp4`,
  then add the song with `-i audio/huggle_up.flac`.
* Every other scene builds the same way: `make BUILD=/tmp/b /tmp/b/sc49` (scene files are `src/pilot_proof/scenes/*.c`).
* The singing voice models (about 1 GB) are NOT in the zip and are NOT needed. The song is already rendered
  in `audio/`. Work on the picture against that audio. If the music must change, change the MIDI or the
  score (`src/pilot_proof/song/huggle_up.py`) and say what you changed; leave the vocal as it is.
* The band's sample libraries are not in the zip either. The stems in `audio/` replace them.

## Decisions already made (do not ask the owner about these)

* **Look:** the engine's own look, as in `baseline/`. 240x160, 30 fps, the game's palette, shapes and
  dithering, no bitmaps. Scale up only with nearest-neighbour.
* **Animation:** on twos (12 drawings a second) by default, ones for fast action and smears. Anticipation,
  squash, overshoot and settle on every move. Feet planted, nobody slides. No slideshow stills, no needless zooms.
* **The title song:** 180 BPM, one beat = 10 frames, one bar = 40 frames, 2,940 frames. Every cut on a
  beat. One clean form: no stop, no record scratch, no tempo change. The huggle motif twice, back to back,
  as a post-chorus before the ending bridge. The pet's "beep." is last.
* **The huggle sequence (frames 1920-2399):** the second pass shows the Wall dividing the good side
  (HaHaland, left) from the bad side (Hellvile, right) in real perspective and big scope. Hellvile's side is
  only silhouettes, hands and lights. The Wall stays shut.
* **The story:** the pilot outline v3 is not chosen yet. Four candidates are in
  `src/docs/show/ep101/outlines_v3/`. Choose one yourself using `src/docs/show/ANIME_STRUCTURE_STUDY.md`
  (prefer the one with the fewest weak places that still keeps every rule), take the best ideas of the
  others, and say which you chose and why.
* **Voices:** the temporary voices stay temporary. The Mayor's recorded hum (`co12_hum`) is not in the
  zip; keep the synth hum where it is used.
* **Content:** PG-21 adult comedy. No sexual content. Children are never in anything suggestive, never
  harmed, never touched by the fog. Gore only on adults and demons. No real-world hate. Self-harm is never
  a joke. A hug toward a child is a plain hug the child may decline.
* **Canon:** Sunny never speaks or sings (pronoun: they). The pet only says "beep.". The Mayor never
  finishes the Mingle. Mascotty never moves. HaHaland left, the Wall in the middle, Hellvile right. Before
  episode 108, Hellvile's people are only hands, voices and silhouettes. No wide establishing shot of
  Hellvile until Season 3. The Wall never opens until the Season 3 finale.

## What to do next, in order

1. Build the title and render `baseline/`-style sheets of it. Compare them with `baseline/sheets/`: they
   must match. This proves your setup.
2. The song's ending (after frame 2400) and the title's sections 6 and 7: make the ending climb to one
   high point and land on one clean final hit and the pet's "beep.".
3. The huggle sequence (`scenes/title_5_huggle.h`, frames 1920-2399): its second pass, the Wall in real
   perspective, as above.
4. A polish pass on title sections 1 to 4 against the motion rules.
5. The cold open (`src/pilot_proof/story.c`, `shots.c`, `timeline.c`, `music.c`): put each sound effect on
   the music box's bar grid, so nothing sounds out of place or late.
6. Choose and lock outline v3, then write the script v3, then animate Act One scene by scene
   (`scenes/sc15.c` onward), keeping the rig and the look.

After each step: the build is clean, the title still lists `total 98.00s`, and a short video or contact
sheet goes to the owner.
