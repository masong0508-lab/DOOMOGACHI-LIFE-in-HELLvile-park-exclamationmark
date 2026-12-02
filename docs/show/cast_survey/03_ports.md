# Cast models survey, part 3: what each port and each game draws

Survey date: 2026-12-02. Branch `claude/nice-allen-gr6czm`.
The head moved while this part ran: it started at `f20dd9e6` and ended at `a4809eeb`. The merge `5092896f`
(20:21, "Merge Claude's pilot reanimation and Studio archive with the tested game ports") brought real console
captures in `docs/media/endgame/`. No change in that merge touches the character painters' output (the
`core/src/portrait.c` change is a GBA-only cache of the resolved look). Line numbers below are for `a4809eeb`.

This part changes no source file. It reads the repo and writes only this file, `ref/ports/` and `build/ports/`.

STATUS: done. Sections 0 to 11 are complete. The table is section 10.

## Contents

0. What this part reused and what it made
1. The short version
2. The shared model (core painters)
3. GBA
4. PS1
5. Dreamcast
6. PS2 Deluxe
7. The sequel, Hoof (all four consoles)
8. Outside the game: the trailer, the show engine, the pilot proof
9. Pictures in `ref/ports/` (39 files, one line each)
10. The table
11. The fullest statement of a character's design

---

## 0. What this part reused and what it made

Reused from the first attempt (checked before use):

* `01_look_model.md` section 1.13 (where the model lives per port). Checked against the source: it is right.
  This file goes deeper per port and adds sizes, colours, animation and pictures.
* `build/ps1_cm/shots/` (229 PCSX-Redux frames of the PS1's 3D player model wearing 32 looks, made with a copy
  of the PS1 engine test; perf line `faces=152 culled=81`; `run.py: PASS`). Six are copied to `ref/ports/ps1/`.
* `build/core/` (the core's native objects). Copied to `build/ports/core/` and brought up to date with
  `make -C core lib BUILD=...` (29 files rebuilt, at 20:38, after the merge above), then used for the runs below.

Made by this part:

* `build/ports/dc/host/dc2d_runner`: the Dreamcast's 2D and 3D layer (`dc/src`) on the host with its software
  PVR (`dc/tests/gfx2d`, built with `BUILD=` and `CORE_BUILD=` in this folder). It plays the game's native
  scripts and writes every shot twice: the native 320x240 frame and the Dreamcast's 640x480 frame. Scripts run:
  `story_newgame_hero`, `fp_title`, `creator`, `concert_lineup`, `home_visit`, `story_cutscenes` (under a second
  in all). Results in section 5.
* `build/ports/count/count_colours.c`: colours and opaque pixels per image kind over 100 roster looks (section 2).
* `build/ports/copy_refs.py` and `ref/ports/`: 39 pictures (section 9).

Not run: Flycast, PCSX2, Play!, mGBA, PCSX-Redux. The GBA ROM on disk (`gba/build/doomogachi.gba`) is from
2026-11-12, and `make -C gba` writes into `gba/build/`, which this survey may not touch. Fresh captures from all
four consoles are now committed (`docs/media/endgame/`, 2026-12-02), so no emulator run was needed. `/opt` has
`psn00bsdk`, `ps1emu/pcsx-redux`, `toolchains/dc` (KOS, sh-elf, `flycast_libretro.so`) and `arm-none-eabi-gcc`;
there is no PS2 SDK or PS2 emulator here, and no `dc/build/`, `ps1/build/` or `ps2/build/`.

---

## 1. The short version

* **One model, every port.** Every resident, the hero and every one of the 1000 citizens is one `DoomoLook`
  record. The core's painters turn it into four 2D pictures: a bust (48x56), a figure (48x80), a chibi (16x24)
  and a fighter (32x48). GBA, PS1, Dreamcast, PS2, the sequel slice and the show engine all call the same
  painters. "A look made on the GBA shows the same on the PS1, and the other way round" (`docs/CREATOR.md:866`).
* **The pixels are the same.** GBA and native renders are bit-identical (`docs/PORTRAIT.md:303`). The Dreamcast
  doubles the native 320x240 frame; this part's host run was 100.000 % exact on every character screen. The PS2
  draws the native reference renderers into a 320x240 buffer and doubles it. The PS1 uploads the same 8-bit
  pictures as textures.
* **What changes per port is size and placement, not design.** The GBA screen is 240x160. The others draw a
  320x240 screen, where the creator shows the bust and the figure at x2 and its turntable at x3.
* **One real 3D model exists, on the PS1 only.** In third-person combat the PS1 replaces the hero's fighter sprite
  with a low-poly chibi built from the look (`ps1/src/model.c`). It is the hero only, never a crowd. It reads
  colours, hair cap, ear family, horns, halo, tail and wings. It draws no hat, accessory, marking, pattern,
  facial hair, species head (no muzzle, beak or skull) and no expression. The same hero on the PS2 and the GBA is
  the fighter sprite (compare `ref/ports/ps1/08` with `ref/ports/ps2/01` and `ref/ports/gba/08`).
* **The pet has two pictures.** On its own screen it is 32x32 LCD art in 4 dot values, one of 16 forms. In the
  world it is one fixed pink fluffy sprite, 4 frames, whatever its form (`core/art/spr_items.c:508`).
* **Hand-made characters outside the look engine:** 11 demons (8 frames each), mini-bosses as tinted demon
  sprites, Lord Vapula's boss sprite, Grumbleguts' own painter, Granny Hopscotch in the kitchen, Kevin's 10x10
  house icon, story props. They are core code, so they are the same on every port.
* **The sequel (Hoof)** runs one 240x160 program on GBA, PS1, Dreamcast and PS2. It draws two fixed residents as
  core chibis only. Its visual style is "open" (`docs/sequel/PREPRODUCTION.md:384`).
* **Outside the game:** the teaser trailer has its own chibi painter and an older cast; the show engine is the PS1
  engine with the game's painters (4 kinds built; `model3d` is in the spec but not built); the pilot proof has its
  own float rig with nine kinds.

---

## 2. The shared model (core painters)

Source: `core/include/doomo/portrait.h`, `core/src/portrait*.c` (portrait, portrait_gfx, portrait_head,
portrait_hair, portrait_body, portrait_fx, portrait_gun, portrait_turkey, portrait_age, portrait_script), the part
VM (`core/src/part_*.c`, `docs/CREATOR.md` "CR10"), the look (`resident.h`, `look_fields.h`, `gene.h`,
`part_meta.h`). The art direction is in the header (`portrait.h:3-12`): "Huge heads, tiny round plush bodies,
fluffy fur tufts, expressive animal ears and tails, little muzzles and button noses, paw hands, big glossy
two-highlight eyes, blush, soft 3-4 tone hue-shifted shading with coloured selective outlines."

### 2.1 The four pictures of one look

| kind | size (px) | views and frames | animation | colours used (measured) | entry points |
|---|---|---|---|---|---|
| bust | 48x56 | front | blink 4 of 110 ticks, breathing (32-tick halves), ear twitch 8 of 270, aura and effect frames (4), talk flaps every 4 ticks; 11 expressions; 5 statuses | mean 38.7, min 20, max 57 | `portrait_render`, `portrait_image` |
| figure | 48x80 | front | the bust's, plus tail wag and wing flap | mean 42.1, min 21, max 73 | `figure_render`, `figure_image` |
| chibi | 16x24 | down, left, right, up | 4-frame walk cycle | mean 31.7, min 14, max 44 | `bodyspr_render`, `bodyspr_image` |
| fighter | 32x48 | back, back-left, left, front-left, front (the right side is mirrored) | run x4, fire, roll, hurt; holds one of 39 weapons (`portrait_gun.c`) | mean 43.9, min 24, max 73 (front, run 0) | `fighter_render`, `fighter_image` |

Sources: `docs/PORTRAIT.md:8-13`, `105-118`; `portrait.h:27-49`, `160-166`. The colour counts are this part's
measure over roster ids 0, 10, 20 ... 990 (100 looks), neutral, alive, frame 0 (`build/ports/count/count_colours.c`).
Opaque pixels per picture: bust 1861, figure 1906, chibi 315, fighter 814.

* **Colour.** Every picture is 8-bit indices into one 256-colour master palette (BGR555), the same on every port
  (`core/include/doomo/palette.h:1-17`): 32 paints x 3 shades, 8 skin tones x 3 shades, 15 ramps x 8 shades, 15 UI
  colours, index 0 transparent. The painter builds five tones per material (deep, dark, base, light, highlight)
  plus an outline colour by chaining darker palette entries (`docs/PORTRAIT.md:59-66`).
* **Life stages.** `look_for_stage()` (`portrait_age.c`) reshapes the same look for baby, toddler, child, teen,
  adult and elder. Every port draws it.
* **Cache.** Pictures live in one 18 KB pool (bust 7 blocks, figure 10, fighter 4, chibi 1 block of 384 B): at
  least 6 busts, 12 fighters or 48 chibis at once. New pictures are drawn in slices; on the GBA and the PS1 a
  stand-in shows for up to 4 ticks meanwhile (`portrait.h`, `portrait_cache_standin`).

### 2.2 Characters drawn outside the look engine (core code, every port)

| who | picture | source |
|---|---|---|
| the pet on its own screen | 32x32 "LCD dots" in 4 values (empty, ink, mid, lit), 16 forms + the egg + a little ghost; 8 moods (idle x2, happy, eat, sad, sleep, sick, angry); on a 64x44 dot LCD | `core/src/pet_gfx.c:1-11`, `core/include/doomo/pet.h:13`, `86-96` |
| the pet in the world | one fixed pink fluffy cat-eared plush, 4 frames, the same for every form (the story adds horns or a halo as props) | `core/art/spr_items.c:508-580` (`SPR_PET`), `core/src/overworld.c:1113`, `core/src/story_sprites.c:1-10` |
| 11 demons | 8 frames each: walk x2, attack, pain, death x4 | `core/art/spr_demons.c`, `core/include/doomo/sprites.h:12-17`, `43-49` |
| mini-bosses | tinted demon sprites (the Gutterking is a slime belcher, Foreman Fluffnuts a cyber piggy, the Widow a vape wraith, and so on) | `core/src/levels.c:15-30`, `core/src/levels_draw.c:125-137` |
| Grumbleguts | his own painter ("drawn as himself, the concept-sheet figure"): four views, thirteen expressions, nine poses; also roster 729 | `core/src/grumbleguts_gfx.c`, `grumbleguts_gfx.h:1-9`, `levels_draw.c:125-137` |
| Lord Vapula (boss) | demon sprite `SPR_LORD_VAPULA`; also roster 999 with an ordinary look | `sprites.h:17`, `docs/ART.md:244` |
| Granny Hopscotch | the kitchen's "plush bunny granny chef", drawn from spans | `core/src/cook_gfx.c:1-6` |
| Kevin in the house defence | a 10x10 icon | `core/src/home_draw.c:196-229` |
| Vapula in a jar, Wisp | story props at any integer scale | `core/src/story_sprites.c:1-10` |

---

## 3. GBA

Docs: `docs/GBA.md` (sections 3, 4, 5, 6, 6c, "500 residents"), `docs/GBA_3D_FIDELITY_RECOVERY.md`,
`gba/README.md`, `docs/media/endgame/README.md`.

* **Screen and colour.** Mode 4, 240x160, 8 bits a pixel, two pages; BG and OBJ palettes are `doomo_palette`
  (`docs/GBA.md:501-525`). A tile frame may show Mode 0 instead (a world BG and a canvas BG, section 6b).
* **How a picture is drawn.** `plat_image`: 8bpp, index 0 transparent, integer scale 1..4, flip, silhouette, drop
  shadow (`docs/GBA.md:1118-1120`). The painters' hot loops run as ARM code in IWRAM (about 3.9 KB). The pixels are
  bit-identical to the native build (`docs/PORTRAIT.md:288-303`).
* **Picture kinds on screen.**
  * Chibi 16x24 at x1: the top-down overworld (one cell = 16x16 px; feet-anchored billboards, y-sorted, drop
    shadows, night dither; `docs/GBA.md` section 6, line 3840), cut-scene crowds and the credits parade, the dream
    house (`gba/src/room.c:2719`, `2900`), the Music Studio choir (up to 25 chibis as hardware OBJs, `gba/src/obj.c`
    "Option C"). In a tile frame every billboard becomes 8bpp OBJ pieces of 8..64 px with the same pixels
    (`gba/src/ow_obj.c`, `docs/GBA.md:4208-4222`).
  * Bust 48x56: dialogue, lists, the HUD face in combat (`core/src/combat_hud.c:223`). A squashing dialogue bust is
    one affine OBJ (`gba/src/obj.c:1-25`).
  * Figure 48x80: the title (two figures as five 8bpp OBJs each, `gba/src/obj.c:274-310`), the creator, cut scenes,
    the concert's lead singer. The creator shows the figure at x1 at 240x160 and its turntable at x2
    (`core/src/creator_draw.c:46-48`).
  * Fighter 32x48: third-person combat, as a billboard in the 3D view (`core/src/combat.c:2166`).
* **The 3D view.** A height raycaster (`gba/src/r3d.c`, `r3d.iwram.c`, `r3d_loops.s`). Full-screen views run at
  240x160, 160x108 or 120x80 and are scaled to the screen (`gba/src/r3d_quality.h`,
  `docs/GBA_3D_FIDELITY_RECOVERY.md`). Demons, the fighter and props are scaled sprites inside it, so at the
  cheaper tiers a character is drawn at half resolution (`ref/ports/gba/03`, `08`). The 3D view owns OBJ VRAM
  while it runs.
* **What the GBA leaves out or changes.**
  * 500 live residents (250 a side) instead of 1,000; ids stay 0..999 (`docs/GBA.md:909-923`).
  * Effect frames of busts and figures are held 16 ticks, against 8 elsewhere (`docs/PORTRAIT.md:115`).
  * The creator's preview stands still (no blink or breathing; `CR_CALM`, GBA only, `docs/CREATOR.md:335-337`).
  * Granny's kitchen poses are baked at build time from her own painter into ROM (`gba/src/cookpose.c:1-12`); the
    same pixels, stored instead of drawn. (The new `gba/src/weapon_pose_blob.s` does the same for weapon poses.)
  * Nothing of the design is removed: every catalog part and the part VM draw on the GBA.
* **Pictures that exist.** Committed: `docs/media/gba_engine.png`, `docs/media/title.png`,
  `docs/design/combat3d/baseline_gba_*.png` (6), and `docs/media/endgame/` (`g01`..`g14`, `s01`..`s03`, `h01`,
  `island-first.png`, sheets `gba-overview.png`, `gba-wings.png`, `revisions.png`, `story-and-sequel.png`,
  `fps-pass/`, `fps-followup/`; mGBA, ROM hashes in its README). Local: the four concert shots in the repo root
  (2026-11-15, kept out of git by `.git/info/exclude`) and `gba/build/shots/et/` (16 engine-test shots,
  2026-11-12). Other branch: `origin/downloads-082fd4e1` (`plaza-before.png`, `plaza-after.png`). The engine
  test's third-person "plush hero" is the engine test's own stand-in, not the game's fighter. Harness and CI:
  `gba/harness` (headless mGBA; `shot NAME`, `vhash`), `make -C gba test` (smoke shots), `test-et`, `test-speed`,
  `test-hoof`; `docs/benchmarks/hoof-field-collection-studio-gba.json` keeps screenshot hashes.

---

## 4. PS1

Docs: `docs/PS1.md` (sections 4, 5, 6, 7, "CR10"), `docs/PS1_LIFESIM.md` (status only, nothing on pictures),
`ps1/README.md`. Code: `ps1/src/gfx2d.c`, `vram.c`, `view3d.c`, `r3d.c`, `overworld.c`, `room.c`, `model.c`,
`prims.c`, `etest.c`.

* **Screen and colour.** 320x240. Every core picture is uploaded as an 8bpp texture with the master palette as its
  CLUT, shelf-packed into six 8bpp VRAM pages (`ps1/src/vram.c:1-12`). Scale 1 is a `SPRT`, scale 2..4 a
  `POLY_FT4`, nearest neighbour (`docs/PS1.md:736-740`). Shading boxes are semi-transparent quads, an
  approximation of the colormap (`docs/PS1.md:726-733`); text is exact.
* **Picture kinds on screen.** All four 2D kinds, in the core's 320x240 layout: the creator shows the bust and the
  figure at x2 and the turntable at x3 (`core/src/creator_draw.c:46-48`).
* **The 3D world.** Real polygons through the GTE (`docs/PS1.md:834-886`). The overworld is 3D terrain seen by a
  tilted camera; residents, the pet, props and the player are camera-facing billboards with blob shadows, lit by
  their cell's vertex colour (`docs/PS1.md:939-949`). Combat billboards are depth-sorted textured quads; the
  player's sprite turns see-through closer than 40 units.
* **The 3D player model (PS1 only).** `ps1/src/model.c:1-15`, `prims.c`; `docs/PS1.md:951-975`.
  * Who: the hero only, in third-person combat. Inside houses nobody is a 3D model (owner, 2026-11-12). It is part
    of the combat overlay; without it the fighter billboard is drawn (`ps1/src/view3d.c:553-556`). Seen in the game
    in `docs/media/endgame/p01-bone-cathedral.png` (PCSX-Redux): a brown-headed hero with pyramid ears, pink top,
    blue pants, from behind.
  * Build: boxes, plush blobs and pyramids, Gouraud-lit by a fixed sun and the cell light, back-face culled, in the
    level's ordering table. About 150 faces drawn in a measured frame (81 culled). About 50 model units tall (head
    centre at 39, radius 11..13). Closer than 24 units to the camera it is not drawn.
  * Reads from the look (`model.c:212-290`): skin (base and dark), top, bottom, shoe, hair and eye colours; blush on
    or off; a hair cap unless bald, two bunches for twintails and pigtails; ears by family (cat, fox, pointy, bat as
    pyramids; bunny as two tall skin boxes; bear, mouse, raccoon, sheep as round boxes; floppy pup and dog; elf);
    horns in three heights; a gold halo box; a long tail (cat, fox, devil, lizard, mouse, ringed raccoon) or a white
    puff; angel, butterfly or dark wings as two panels.
  * Leaves out: hats, accessories, glasses, markings, patterns, facial hair, makeup, the eye and mouth styles and
    every expression (two eye boxes, two glints, one mouth box), the species' own head (no muzzle, beak or skull
    face; the turkey Mayor gets a round head), the body type, the height, build and head sliders, the life stage and
    the statuses (possessed, ghost). Grumbleguts and Lord Vapula become the same small chibi in their colours.
  * Adds: a real side and back view, a procedural run cycle (leg and arm swing, body bob, head bounce), a turn to
    the aim angle, and a chunky toy gun in the right hand that kicks back with the recoil.
  * Fallback with no town (engine test): roster Pip's look, else a built-in bunnykin (`model.c:31-70`). The engine
    test shows eight premade looks in turn: Pip, Nana, Rivet, Vex, Father Fuzz, Dr. Bloom, Lord Vapula, the Mayor
    (`ps1/src/etest.c:523-568`). The show never arms a child, so part 2 left Pip's 3D row out.
* **What the PS1 changes in the 2D model.** Since CR10 the part VM is on and every scripted part draws
  (`docs/CREATOR.md:860-866`); scripts and icons stream from `PARTS.BIN` through SPU RAM. Its deep-look pool is
  384 B, so a look with more than about 40 deep runs loads there with an empty pool: the Eye makeup rows are lost on
  that console only (`docs/CREATOR.md:1083-1084`). Demon sprite pixels are LZ-packed in RAM (`sprites.h:35-37`).
* **Pictures that exist.** Committed: `docs/media/ps1_engine.png` (engine test) and `docs/media/endgame/p01`..`p03`
  plus the sheet `console-overview.png` (PCSX-Redux). This survey: `build/ps1_cm/shots/` (229 frames) and part 2's
  `ref/ps1_3d_models_1.png`, `_2.png`. Harness: `ps1/harness/run.py` (PCSX-Redux, `shot NAME`), scripts in
  `ps1/harness/scripts/` (`creator_parts.txt`, `game_smoke.txt`, `perf_combat.txt`, `model.txt`).

---

## 5. Dreamcast

Docs: `docs/DREAMCAST.md` (sections 4, 7, 8, 9, DC6B, DC10B). Code: `dc/src/gfx2d.c`, `texcache.c`, `pal.c`,
`pvr2d.c`, `dc3d.c`, `overworld.c`, `view3d.c`, `room.c`.

* **Screen and colour.** The core draws a 320x240 logical screen; the PVR draws it at 2x into 640x480, so a logical
  pixel is a 2x2 block (`docs/DREAMCAST.md:735-737`). Pictures are twiddled PAL8 textures in video RAM with four
  palette banks (`dc/src/texcache.c`, `pal.c`).
* **Picture kinds on screen.** All four 2D kinds, in the same 320x240 layout as the PS1. The overworld is the PS1's
  3D design on the PVR with billboards (DC7). The combat views are PVR polygons whose billboards follow the
  reference raycaster's integer rectangles, doubled (DC6B, `docs/DREAMCAST.md:2213-2232`); the player's body close
  to the camera is drawn at 50 % alpha. There is **no 3D player model**: in third person the hero is the fighter
  billboard (`dc/src/view3d.c:856`, `1009-1011`).
* **Measured here (host, software PVR).** Every character screen matched the native 320x240 frame on 100.000 % of
  logical pixels: `hero_cards`, `hero_marvin`, all 36 `creator` shots, all 12 `concert_lineup` shots,
  `credits_parade`, `visit_hellborn_mix`, `visit_possessed`, all 8 `fp_title` shots. Under 100 % were 3D or effect
  frames: `eruption_demons` 11.8 %, `visit_ghost` 99.60 %, `freeplay` 99.66 %, `arrival_you` 99.67 %
  (`build/ports/dc/shots/*/report.txt`). Flycast runs in CI are gated at 98 % (`docs/DREAMCAST.md:2491`).
* **What the Dreamcast changes.** Nothing in the design. Its only HD upgrade is text: a Scale2x glyph page (DC10B,
  `docs/DREAMCAST.md:2569-2600`). Characters stay doubled pixels. The creator preview animates (no `CR_CALM`).
  All 1,000 residents live.
* **Pictures that exist.** Committed: `docs/media/endgame/d01`..`d04`, `h02-park-lab.png` (Flycast), and the
  sheet `console-overview.png`. `docs/img/dc10a/` holds three VMU-card screens with no character. CI keeps more
  Flycast screenshots as artifacts (`docs/FIRST_GAME_INTEGRATION_20261128.md:23`: run 46195941360, artifact
  15283573869). This part's host frames (real `dc/src` code with the software PVR, not Flycast) are in
  `build/ports/dc/shots/` (every `*_dc.png`); five are in `ref/ports/dc/`.

---

## 6. PS2 Deluxe

Docs: `ps2/README.md`, `docs/design/PS2_DELUXE_ROADMAP.md`, `docs/FIRST_GAME_INTEGRATION_20261128.md`. Code:
`ps2/src/game_main.c`, `game2d.c`, `gs_texture.c`, `indexed_present.h`, `ref_overworld.c`, `ref_view3d.c`.

* **What it draws.** The shared core into one fixed 320x240 indexed surface: font, UI, the procedural busts, figures
  and chibis, the room renderer (`ps2/README.md:125-131`). The overworld and the combat view are the native
  reference renderers, kept byte-for-byte equal to the host source by `ps2/tests/check_reference_parity.py`
  (`ps2/README.md:152-157`). So the PS2's overworld is the native top-down picture, not the PS1's 3D terrain.
* **Size and colour.** A changed frame uploads as a 320x240 RGB5551 GS texture. The 480p disc doubles each pixel
  exactly; the 480i disc draws 640x448 fields (`ps2/README.md:75-80`). Picture shadows shade through palette level
  5 like native (`ps2/README.md:34-40`).
* **The hero in third person** is the fighter sprite (`docs/media/endgame/t02-bone-capital.png`, Play!: a
  fox-eared hero in a pink top and blue pants from behind), where the PS1 shows the 3D model.
* **What it leaves out or adds.** No 3D model and no GS polygons yet ("geometry is real but still CPU-rendered",
  `ps2/README.md:140`). "Do not allocate a new portrait pool for PS2" (`ps2/README.md:107`). The Deluxe plan wants
  "skeletal/pose animation where practical ... and clear portraits" and "richer character expressions, gestures"
  (`docs/design/PS2_DELUXE_ROADMAP.md:42-44`): plans, not built. 1,000 residents and 1,021 Talk identities
  (`PS2_DELUXE_ROADMAP.md:17-18`).
* **Pictures that exist.** Committed: `docs/media/endgame/t01`..`t04`, `h03-united-park-field-study.png` (Play!,
  784x588 and 840x560 captures). CI: the Play! controller run linked at `ps2/README.md:11`, and the visual checks of
  PS2-10 and PS2-11 (`ps2/README.md:505-577`). Branch `origin/chatgpt/ps2-deluxe-bootstrap-20261121` is not merged
  into this branch.

---

## 7. The sequel, Hoof (all four consoles)

"BOREagotchi TIME! at the EDGE of the UNIVERSE'S HOOF..." (`sequel/slice/README.md:1`). It was developed on
`origin/design/boreagotchi-time-universe-hoof-20261128`, which is merged into this branch (`git merge-base
--is-ancestor`), though `docs/FIRST_GAME_INTEGRATION_20261128.md:16-17` still says it is on its own branch.

* **What it draws.** One 240x160 program on GBA (`make -C gba hoof`), PS1 (`sequel/ports/ps1`), Dreamcast
  (`make -C dc hoof`, `dc/hoof`) and PS2 (`make -C ps2 hoof-disc`). Its field is a 240x109 north-up chase view drawn
  in software (`sequel/slice/park_view.c:1-2`).
* **People.** Two fixed residents made with the first game's `DoomoLook` and `bodyspr_render`: 4 directions x 4
  frames each, 16x24, drawn at x1 at the feet (`sequel/slice/game.c:147-166`, `park_view.c:440-482`). Riley is a
  foxkin (SKIN_TAN, short RUST hair, TEAL hoodie, NAVY pants, JET eyes); Jules is a bunnykin (SKIN_BROWN, CHARCOAL
  bob, TANGERINE hoodie). The Household Studio shows the same two chibis as their "portraits" (`game.c:542`). No
  bust, figure, fighter or 3D model.
* **Per console.** The PS1 build blits into a software frame (`sequel/ports/ps1/main.c:118-146`). The Dreamcast
  scales the field by 341/256 (`dc/hoof/frame.c:10`) before the 2x video. The PS2 shows the field "at its original
  aspect ratio" (`ps2/README.md:26`). Captures: GBA `h01`, Dreamcast `h02` (Jules at Park Lab), PS2 `h03` (Riley at
  the sample site) in `docs/media/endgame/`.
* **Plans.** A successor roster "with portrait, name, age/life stage" (`docs/sequel/PREPRODUCTION.md:158`) and an
  optional import of the first game's avatar, family and pet (`:240`). The "visual style ... remain open", and "do
  not begin production art" (`:384`).
* Part 2 drew Riley and Jules in every kind with the game's painters: `ref/other_games.png`.

---

## 8. Outside the game: the trailer, the show engine, the pilot proof

* **Teaser trailer** (`trailer/`, 240x160, game palette, "It is not captured gameplay", `trailer/README.md:5-11`).
  Its own painter `trailer/tk_chibi.c`: soft shaded blobs in a 44x52 design space, rasterised natively at scale 1..4
  ("a 3x close-up has 3x the detail, not fat pixels"), with breathing, blinks, ear twitches, tail wags and hair
  bounce. A character is 14 fields (`trailer/tk.h:75-99`). Its named cast differs from the game's (the Mayor a sheep,
  Nana a bunny, Pip a mouse; part 1 section 1.13). Grumbleguts' concept sheets come from
  `trailer/concept/grumbleguts.c` (pictures on branch `fut-studio-30`, `docs/design/story/concept/gg_*.png`).
* **Show engine** (`show/engine`, the PS1 engine as `show.exe`, `docs/show/SHOW_ENGINE_SPEC.md:20`). It links the
  game's painters with two patches (`show/engine/patches/portrait.c.patch`, `portrait_head.c.patch`: per-fetch mouth
  and blink overrides, and the show's own part sets). Built kinds: bust, figure, chibi, fighter
  (`show/include/show/show_actor.h:51`). Sizes x1..x3: a bust close-up is 96x112, an extreme close-up 144x168, a full
  figure 96x160 (`SHOW_ENGINE_SPEC.md:897-903`). `model3d` is in the spec and in `cast.shw` but not built: an unknown
  kind falls back to the figure (`show/engine/show_actor.c:134`). Crowds: up to 256 chibis from at most 48 looks
  (`show/engine/show_crowd.c:1-30`). Eight visemes map onto the game's mouth styles (spec 9.3).
* **Pilot proof** (`pilot_proof/`, 240x160, 30 fps). Its own float rig (`pilot_proof/rig.h`): one jointed plush
  puppet with springs for follow-through, nine kinds, four colours, a few accessory bits, close-up detail by zoom.
  It reads no `DoomoLook`. Part 1 section 3.5 and part 2's `ref/rig_vs_game.png` compare it with the game.

---

## 9. Pictures in `ref/ports/` (39 files, one line each)

Copied unchanged (no re-encoding) by `build/ports/copy_refs.py`. "Native" means the core's host runner, the
reference every port is compared with. Children appear only in crowds and the hero picker, never in a suggestive
or harmful picture.

GBA (`ref/ports/gba/`, real GBA output from mGBA or libmgba):

1. `01_engine_test_4views.png` (committed `docs/media/gba_engine.png`, 480x320): courtyard, hall stairs, the engine
   test's third-person plush stand-in (a pink cat-eared billboard), the top-down overworld.
2. `02_title_pre_rename.png` (committed `docs/media/title.png`, 480x320): the archived title with two premade
   citizens as figures (a white bunny in heart glasses, an orange fox in goggles).
3. `03_combat_3d_third_person.png` (committed `docs/design/combat3d/baseline_gba_vape_tp.png`): the Vape Cellar at the
   coarse 3D tier; the HUD face is a crisp bust crop of a fox hero.
4. `04_concert_band.png` (local harness shot, 2026-11-15): the band as figures on stage, the crowd from behind.
5. `05_concert_setup_bust.png`: Nana Puddin's bust in the setup panel.
6. `06_concert_solo_figure.png`: Nana Puddin as a figure singing solo.
7. `07_plaza_overworld_chibis.png` (branch `origin/downloads-082fd4e1`, `plaza-after.png`): overworld chibis at x1, the
   hero and a citizen in a pointed hat.
8. `08_combat_third_person_fighter.png` (committed `endgame/g02`): the fighter from behind beside Bishop Bonebottom.
9. `09_grumbleguts_in_3d.png` (committed `endgame/g09`): Gatekeeper Grumbleguts, his own figure, in the 3D view.
10. `10_lord_vapula.png` (committed `endgame/s01`): Lord Vapula's boss sprite at the summit.
11. `11_overworld_mayor_summit.png` (committed `endgame/s02`): the overworld in Hellvile, chibis at x1.
12. `12_hoof_riley.png` (committed `endgame/h01`): the sequel on the GBA, Riley's chibi in the survey basin.

PS1 (`ref/ports/ps1/`):

13. `01_engine_test_4views.png` (committed `docs/media/ps1_engine.png`, 640x480): an imp sprite in first person, the 3D
    citizen model (a white bunny) in a hell corridor, a lava room, the 3D overworld.
14. `02_model3d_sunny_front.png` (PCSX-Redux, first attempt's `build/ps1_cm`): the 3D model wearing the game's Sunny.
15. `03_model3d_sunny_side.png`: the same, side.
16. `04_model3d_sunny_back.png`: the same, back (in 2D only the chibi's "up" frames and the fighter show the back).
17. `05_model3d_mayor_q_front.png`: roster 0, the turkey Mayor, as a round-headed chibi (no beak, no top hat).
18. `06_model3d_hattie_q_front.png`: Hattie Haha without her hat.
19. `07_model3d_grumbleguts_q_front.png`: roster 729 as the same small chibi, not his own figure.
20. `08_game_third_person_model3d.png` (committed `endgame/p01`): the 3D model in the game, Bone Cathedral.
21. `09_game_grumbleguts.png` (committed `endgame/p02`): Grumbleguts' own figure in the PS1's 3D view.

Dreamcast (`ref/ports/dc/`):

22. `01_hero_cards_sunny_dc.png` (this part's host run, 640x480): the hero picker, Sunny as a figure at x2.
23. `02_creator_open_dc.png` (host run): the creator, figure and controls.
24. `03_credits_parade_dc.png` (host run): the credits parade, a crowd of chibis.
25. `04_visit_hellborn_mix_dc.png` (host run): the house with chibis.
26. `05_choir_25_dc.png` (host run): the concert setup with Father Fuzz's bust.
27. `06_flycast_third_person_gary.png` (committed `endgame/d04`, Flycast): Gravy Train Gary and a jester demon as
    billboards on the Buffet stage, the HUD bust (the hero is not in frame).
28. `07_flycast_hoof_jules.png` (committed `endgame/h02`, Flycast): the sequel on the Dreamcast, Jules at Park Lab.

PS2 (`ref/ports/ps2/`, committed `docs/media/endgame/`, Play!):

29. `01_play_third_person_fighter.png` (`t02`): the fighter sprite from behind, where the PS1 has the 3D model.
30. `02_play_gary_bandstand.png` (`t04`): Gary and jester demons at the bandstand.
31. `03_play_hoof_riley.png` (`h03`): the sequel on the PS2, Riley collecting the specimen.

Native reference (`ref/ports/native/`, written by today's `make -C core test`):

32. `01_320_title_idle.png`: the title with two figures (320x240).
33. `02_320_towers_lobby_busts.png`: the apartment tower, small busts in windows.
34. `03_320_p0_everybody_crowd.png`: the prologue potluck, chibis gathered.
35. `04_320_doomodex_pet_forms.png`: the pet's LCD forms (baby, child, teen, adult).
36. `05_240_hero_cards.png`: the hero picker in the GBA layout (240x160), Sunny's figure at x1.

Other:

37. `trailer/01_trailer_scenes.png` (committed `docs/media/trailer_scenes.png`): eight trailer frames, its own chibis.
38. `concept/01_grumbleguts_turnaround.png` (branch `fut-studio-30`, 2026-10-11): Grumbleguts' concept sheet, front,
    side, back and taunt. An adult demon; comic, nothing sexual.
39. `consoles/01_console_overview.png` (committed `endgame/console-overview.png`): PS1, Dreamcast and PS2 late-game
    views side by side (`7122083d` build).

Made by other parts and worth using with these: `ref/ps1_3d_models_1.png`, `_2.png` (the PS1 3D model of the cast
at six angles), `ref/in_game_screens.png` (the same screens at 240x160 and 320x240), `ref/other_games.png` (Hoof's
residents, the trailer's chibis), `ref/game_tool/*.png` (the game's own contact sheets).

---

## 10. The table

Cells: present or absent; size in pixels; where it is defined. "core" = `core/src/portrait*.c` and the part VM: the
same pixels everywhere. Hoof is one program on all four consoles.

| model kind | GBA | PS1 | Dreamcast | PS2 Deluxe | Hoof (sequel) | trailer | show engine | pilot proof |
|---|---|---|---|---|---|---|---|---|
| chibi | present, 16x24 x1 (OBJs in tile frames and the choir); core | present, 16x24 (texture; 3D billboards); core | present, 16x24 doubled (PAL8; 3D billboards); core | present, 16x24 doubled; core | present, 16x24 x1, 2 residents; core `bodyspr_render` | present, own painter, 44x52 design units at x1..x4; `trailer/tk_chibi.c` | present, x1..x2, crowds of 256; core | present, any size; own rig, `pilot_proof/rig.c` |
| bust | present, 48x56 x1 (dialogue, HUD face); core | present, 48x56 x1, x2 in the creator; core | present, 48x56 doubled, x2 in the creator; core | present, 48x56 doubled; core | absent (the chibi stands in) | absent | present, 48x56 x1..x3 (96x112, 144x168); core + patch | absent (close-ups of the rig) |
| figure | present, 48x80 x1 (title as OBJs, creator, cut scenes); core | present, 48x80, x2 in the creator; core | present, 48x80 doubled; core | present, 48x80 doubled; core | absent | absent | present, 48x80 x1..x2 (96x160); core | present, the rig's normal view |
| fighter | present, 32x48 scaled in the 3D view (tiers 120x80 to 240x160); core | fallback only, when the model overlay is out; core | present, 32x48 billboard, doubled; core | present, 32x48 in the reference raycaster; core | absent | absent | present, 32x48; core | absent |
| 3D | absent (billboards) | present, the hero in third person only, low-poly, about 150 faces drawn; `ps1/src/model.c`, `prims.c` | absent (billboards) | absent (planned: posed 3D, roadmap step 1) | absent | absent | absent (`model3d` in the spec falls back to the figure) | absent (2D rig) |

Outside the table, on all four consoles and in core: the pet (32x32 LCD art on its screen, the fixed `SPR_PET` in
the world), the demons and mini-bosses (sprites), Lord Vapula's boss sprite and Grumbleguts' own figure.

---

## 11. The fullest statement of a character's design

The figure (48x80, `figure_render`) is the fullest single statement of a character's design. It is the only picture
that shows every field of a look at once: the species head, the whole face, the hair, ears, horns, halo and hat, the
whole outfit with its pattern and accessories, the tail, wings and aura, the build sliders and the life stage. It also
has the bust's animation, plus a tail wag and a wing flap. The game uses it as the creator's preview ("whole outfit,
tail, wings", `docs/PORTRAIT.md:11`). It draws the same pixels on GBA, PS1, Dreamcast, PS2 and in the show engine. The
bust shows the face larger, so read eyes and expressions there. The chibi and the fighter are reductions of the same
look; they add the side and back views. Details that exist on one platform only are few. The PS1 alone has the 3D
model: the only 3D turnaround and 3D run cycle, with a toy gun built into the body. It is also the poorest picture (no
hats, accessories, markings, patterns, species heads or expressions), so a design should not be taken from it. The PS1
alone also drops the Eye makeup rows of large looks (its 384 B deep-look pool). The GBA adds nothing to a design: it
keeps 500 residents instead of 1,000, holds effect frames twice as long, stills the creator preview and stores
Granny's kitchen poses instead of drawing them. The Dreamcast's only upgrade is HD text. The PS2 has nothing of its own
yet; posed 3D characters are a plan. Outside the game, only the show engine has per-frame visemes, x3 bust close-ups
and its own part sets (the Mayor's old turkey parts, now stale beside `core/src/portrait_turkey.c`). Only the trailer
has its older cast and a resolution-independent chibi. Only the pilot proof has a jointed rig with follow-through, and
it shares no data with the game.
