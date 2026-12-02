# Cast models survey, part 2: reference pictures from the game's own painters

Survey date: 2026-12-02. Branch `claude/nice-allen-gr6czm`, head `648f1505`.
This part changes no source file. It reads the repo and writes only under `show/build/cast_models/`.
All paths below are relative to `show/build/cast_models/` unless they start with a repo folder.

## 0. The short version

* Every picture of a game character on these sheets comes from the game's own painter functions, run on the
  host. Nothing re-draws a character. The tool is `build/tools/cm_host` (section 2).
* The show's cast: 24 sheets, one per character of `show/series/cast.shw` that has a look
  (`ref/cast/<id>.png`), in every image kind the game has for it. Plus a line-up, close-ups and a new
  lip-sync sheet.
* The crowd: 128 citizens from the roster of 1000. 64 from each side of the Wall. 24 species, each at least
  3 times. All four life stages the roster holds. 121 different jobs. Bust, figure and chibi in 4 directions.
* The pet: all 16 forms with 8 frames each, the egg, the ghost, the 3D-view sprites, and the show's stand-ins.
* The rig against the game: rebuilt from `pilot_proof` at `648f1505` (the clean tree), read-only.
  Eleven named characters and six rig citizens stand beside the game's pictures.
* The rig and the game differ most in four ways. The rig has one plush body in nine kinds; the game has
  26 species, 16 body types and 6 life stages. The rig's eyes are black ovals; the game's are big coloured
  eyes with two highlights. The rig outlines in near-black ink; the game outlines each part in its own dark
  shade. The rig's crowd is four animals in eight colours; the game's catalogue holds 36 hats,
  22 accessories, 49 tops and 64 hair styles.
* Of the eleven named rig characters, only the Mayor matches the game closely. Kevin is another species (a cat;
  the game says human). Sunny, Hattie and Mascotty wear other colours. Pip, Nana, Steamy, Bloom and Fuzz miss
  their strongest shape (Pip's cap, Nana's chef hat, Steamy's bucket hat, Bloom's horns and glasses, Fuzz's
  button eyes and seams). Bonejangles wears a top hat the game does not give him. Details in section 5.
* 8 of the 15 children in the spread fail the show's own kid-look check. They need a fix before a crowd
  casts them (section 6).

## 1. The sheets

Status of each sheet: R = reused from the first attempt after a check; U = updated in this run; N = new in
this run.

| want | sheet | | what is on it |
|---|---|---|---|
| a | `ref/cast/<id>.png` (24) | R, `pip.png` U | one character: bust x11 expressions, figure x11, blink + 4 status looks, chibi 4 directions x 4 walk frames, fighter 5 views + run, the game's own record of that citizen, the PS1 3D model, the art sprite when there is one, the cast.shw notes |
| a | `ref/cast_lineup.png` | R | the whole cast at once: bust, figure, chibi |
| a | `ref/cast_closeups_1..3.png` | R | bust neutral and happy, figure, all x4 |
| a | `ref/cast_visemes.png` | N | the 11 speakers: the show's 8 visemes (X M C E A O U F) and the game's talk flap |
| a | `ref/ps1_3d_models_1.png`, `_2.png` | U | the PS1's low-poly 3D model at 6 angles: 15 cast characters (Pip captured, not shown), the game's Sunny and Marvin, Vex, Lord Vapula, and 12 more species |
| a | `ref/game_sprites_demons.png` | R | the eleven demon sprites (4 frames each) and Gatekeeper Grumbleguts' own painter |
| a | `ref/game_hero_presets.png` | R | the game's five hero presets (Sunny, Marvin, Ember, Rook, Wick) |
| b | `ref/citizens_hillvile_1..2.png`, `ref/citizens_hellvile_1..2.png` | R | 128 citizens, bust x2, figure x2, chibi x2 in 4 directions; name, species, stage, body, job, outfit |
| b | `ref/citizens_index.tsv` | R | the 128 citizens as a table, with the show's kid-look check for each child |
| b | `ref/life_stages.png` | R | 8 citizens drawn at all 6 life stages |
| b | `ref/species_defaults.png` | R | the 26 species with their default parts, and their flat silhouettes |
| b | `ref/show_ksets_today.png` | R | the crowds the show casts today (`show/series/looks/crowds.shw`, `storybook.shw`) |
| c | `ref/pet_forms.png` | R | the pet: 16 forms x 8 frames, the egg, the ghost, the 3D-view sprites, look:pet and look:fluffy |
| d | `ref/rig_vs_game.png` | U | the pilot rig beside the game: 11 named characters, 6 rig citizens, the rig pet, cast.c's older drawings, two shades |
| d | `ref/rig_model_pages.png` | N | the rig's own model-sheet pages (rigsheet, rigsheet2, castsheet) |
| all | `ref/other_games.png` | N | the sequel slice's two residents, the teaser trailer's own chibis and crowd, and what the PS2 draws |
| all | `ref/in_game_screens.png` | R | where each picture kind shows up in the game, at 240x160 and 320x240 |
| all | `ref/palette_used.png` | R | the master palette, and how much the 128 citizens use each entry |
| all | `ref/game_tool/*.png` (34) | R | the game's own contact sheets (`core/tools/portrait_sheet.c`): every option of every list, sliders, expressions, statuses, walk, fighter, weapons |

Every picture has a label under it. A child's name is printed in blue on every sheet.

## 2. How the pictures are made

The game draws people on a PC in four ways. This survey used all four.

1. **`cm_host`** (`build/tools/cm_host.c`, built by the first attempt). It links every core object and the
   native platform, as `core/tools/portrait_sheet.c` does. It calls the real painters:
   `portrait_render_deep` (bust), `figure_render_deep` (figure), `bodyspr_render_deep` (chibi),
   `fighter_render_d` (fighter) from `core/src/portrait*.c`; `pet_render` (`core/src/pet_gfx.c`);
   `sprite_image` (the art sprites in `core/gen/art_data.c`); `gg_draw` (`core/src/grumbleguts_gfx.c`).
   It takes a roster id, a raw 48-byte look, a hero preset or a generator seed. A look is drawn at a life stage
   with `look_for_stage`, as the game does. The core painters have not changed since it was built
   (last core commit `d9d609ea`, 2026-12-01).
2. **The game's own contact sheets** (`core/tools/portrait_sheet.c`). Copied to `ref/game_tool/`.
3. **The PS1 3D model** (`ps1/src/model.c`). A copy of `ps1/` under `build/ps1_cm/` with only its engine test
   changed to cycle the cast's looks. Built with the PS1 SDK and run in PCSX-Redux through
   `ps1/harness/run.py` (224 screenshots, the run ends PASS at 29 fps). The repo's `ps1/` is untouched.
4. **The native runner's screenshots** (`core/build/shots`, made by the game's own test run). Used for
   `ref/in_game_screens.png`.

The pilot rig was built read-only twice:

* `make -C pilot_proof BUILD=<abs>/build/pp3 <abs>/build/pp3/rigsheet <abs>/build/pp3/rigsheet2
  <abs>/build/pp3/castsheet`, then `--png PAGE FRAME out.png`. The tree was clean at `648f1505`.
* `git archive HEAD pilot_proof` into `build/pp_head3/`, plus one scene file that lives only there
  (`scenes/cmsheet.c`). It draws one rig character alone per shot, and the trailer's chibis. It only calls
  `rig.c`, `mayor.c`, `cast.c` and `trailer/tk_chibi.c`.

The show's own sheet tool, `show cast sheet` (`show/tools/showtk/art/cast/sheet.py`), does not run today.
Three things are broken, all outside this survey's write area:

* `lookdata` stops with "DoomoLook has 37 fields, expected 48". `resident.h` now declares the 11 build
  sliders as `int8_t`, and the loader's regex only knows `uint8_t`. The survey patches this in memory only
  (`build/tools/showbible.py`).
* `show/engine/patches/portrait.c.patch` no longer applies: "hunk 1 (@@ -12,6 +12,15 @@) - its context
  changed in the game".
* With the game's own `portrait.c` instead, the host still does not link: its source list
  (`host.py` `CORE_SRCS`) misses newer core files (`gene_get`, `gene_set` and others are undefined).

So `cm_host` stands in for the show's host. The one picture the show's tool adds, the 8 viseme mouths, is
made on `ref/cast_visemes.png` with the game's own mouth styles (section 4.4).

To make the sheets again (from `build/tools/`, with the show venv's python and `-B`):
`sheets_cast.py` (cast sheets, line-up), `sheets_close.py` (close-ups), `sheets_more.py` (citizens, stages,
pets, demons, rig, ps1, gametool, heroes, ksets, species), `measure.py` (numbers, palette, in-game screens),
`sheets_ports.py` (other games), `sheets_visemes.py`, `sheets_rigpages.py`, `readability.py`.

## 3. What is on the sheets, checked

### 3.1 The show's cast (want a)

`show/series/cast.shw` names 26 characters. 24 have a sheet. The two without one: `gurgle` is a voice with no
look, and `big_puff` uses the same look as `puff_demon` (its sheet covers both).

Each sheet shows every image kind the game has for that character:

* bust 48x56: the 11 expressions (neutral, happy, sad, angry, love, shock, sleepy, sick, possessed, dead,
  talk), a blink, and the status looks (possessed, soul lost, dead, ghost);
* figure 48x80: the 11 expressions;
* chibi 16x24: 4 directions x 4 walk frames;
* fighter 32x48: 5 views from back to front, and run frames;
* the 3D model (PS1) when the look is in the PS1 run (16 cast characters; 15 shown);
* the art sprite when the game has one (the Puff Demon; Grumbleguts' own painter);
* the game's own roster record when cast.shw names one, with the fields the show changed.

Children get fewer panels on purpose. Pip, the young cherub and the young imp have no love, sick,
possessed or dead panel, no status panel and no fighter panel. The pet is treated the same way.
In this run, the PS1 3D row was taken off Pip's sheet and off `ps1_3d_models_1.png`. The PS1 engine test puts
the toy blaster of the action mode in every hand, and the show never arms a child. `cast.shw` lists no
`model3d` kind for Pip.

The Mayor's main pictures are the game's roster 0, a turkey. The show's `look:mayor` is stale: it is an
owlkin with a part-set signature that only the show's broken patch turned into a turkey. Its picture through
today's painters is on the Mayor's sheet, marked stale.

### 3.2 The 128 citizens (want b)

* 64 from Hillvile (ids 0-499) and 64 from Hellvile (500-999).
* 24 species. The fewest are Cacoblob, Hellhound and Plushie, 3 each. Humans 12, Robots 7, Froglings 7.
* Turkey and Animatronic have one citizen each in the whole roster (roster 0, Mayor Giggs; roster 5,
  Bonejangles). They are not in the spread. They are on their cast sheets and on `species_defaults.png`.
* Life stages: 94 adults, 15 children, 11 elders, 8 teens. The roster holds only these four. Babies and
  toddlers are born in play, so `life_stages.png` draws all six stages on eight adults instead.
* 121 different jobs among the 128.
* Picked by a fixed seed (`sheets_more.py pick_citizens`). The table is `ref/citizens_index.tsv`.

The show's data already casts its crowds from the roster (`ref/show_ksets_today.png`): eight crowd sets with
119 places. `giggle_adults` (40 Hillvile adults, 20 species), `plaza_dawn` (12), `tent_crowd` (12),
`bakeoff_crowd` (16), `lulla_kids` (11 children, background only), `hellvile_silhouettes` (16 Hellvile
citizens, one each of 16 species), and the storybook's `storybook_bunnies` and `storybook_imps`
(6 children each, crayon register). The pilot rig does not draw any of them yet: its crowds come from `sk_citizen` and `sk_shade`.

### 3.3 The pet (want c)

The game's pet is not a citizen look. It is a 32x32 LCD picture in four tones. 16 forms = 4 lines (cute,
angel, feral, demon) x 4 ages (baby, child, teen, adult), each with 8 frames (idle 0, idle 1, happy, eat, sad,
sleep, sick, angry). Also the egg (4 frames), the departed ghost (form -2, game only, not for the pilot), and
the 3D views' sprites SPR_EGG and SPR_PET (a pink cat-eared puff with big violet eyes). The show's cast line
uses form 0 (Mochiblob), the egg, and form 12 (Impkin, "horn nubs by morning").

### 3.4 The rig beside the game (want d)

`ref/rig_vs_game.png`: Sunny (twice: the show's look and the game's hero preset), Pip, Nana, Fuzz, Bloom,
Steamy, Hattie, Kevin, Mascotty, the Mayor and Bonejangles. Then six rig citizens (`sk_citizen(0..5)`)
beside six citizens of the show's own crowd `giggle_adults` of the same animal. Then the rig pet, cast.c's
older drawings, two rig shades, and the game's pet. The rig side: rest pose at about the game figure's
pixel height (x3), and a happy pose drawn big (x1). The game side: figure x3, bust x2, chibi x3 in two
directions.

The rig changed after the first attempt drew this sheet (the appeal stage added tufts, whiskers, stripes,
berets, flowers, spots, a cracked shell on the pet). This run redrew it at `648f1505`.
`ref/rig_model_pages.png` adds the rig's own model pages: faces, tears, the six spoken shapes, three sizes
and three materials, paws, the pet's moods, the night rim light, the Mayor's ten faces, Bonejangles' rib
cycle.

### 3.5 Other games and ports

* **GBA, PS1, Dreamcast, PS2** draw people with the same core painters, from the same 1000 records. A look
  made on one shows the same on another. So every 2D sheet here is the model on every port.
  `ref/in_game_screens.png` shows the same screens at 240x160 (GBA) and 320x240 (PS1, Dreamcast).
* **PS1 only**: the low-poly 3D player model. It reads the look's skin, eye colour, blush, hair cap, ears by
  family, horns, halo, top, bottom, shoes, tail and wings. It draws no hat, no accessory, no glasses, no
  marking, no pattern, and none of the species' own marks (no muzzle, no turkey head, no crank, no ribs).
  The GBA and the Dreamcast show the fighter sprite in third person instead.
* **PS2** (`ps2/`) boots the same core and shows the same busts, figures and chibis through its GS path.
  The PS2 deluxe roadmap's posed 3D characters and richer expressions are plans, not built.
* **The sequel slice** (`sequel/slice/game.c`) draws two fixed residents with `bodyspr_render`: Riley, a
  foxkin (SKIN_TAN, short rust hair, teal hoodie, navy pants), and Jules, a bunnykin (SKIN_BROWN, charcoal bob,
  tangerine hoodie). On `ref/other_games.png`. The rest of `sequel/` draws no people.
* **The teaser trailer** (`trailer/tk_chibi.c`) has its own plush chibi painter, which the pilot began from.
  Its nine named chibis cast the town differently: the Mayor is a winged, haloed sheep, Nana a bunny, Pip a
  mouse. On `ref/other_games.png`, with its random crowd.

## 4. What the game's models look like (for a character designer)

Numbers come from the game's own pictures (`build/work/measure.txt`, `build/work/readability.txt`).

### 4.1 Head and body

Heads tall (total height / head height) for a plain bald human with every slider at 8:

| kind | baby | toddler | child | teen | adult | elder |
|---|--:|--:|--:|--:|--:|--:|
| figure 48x80 (about 54 px tall) | 1.9 | 2.0 | 2.1 | 2.25 | 2.3 | 2.25 |
| fighter 32x48 (33 px) | 1.8 | 1.8 | 1.9 | 1.9 | 2.1 | 1.9 |
| chibi 16x24 (20 px) | 1.7 | 1.7 | 1.8 | 1.8 | 1.8 | 1.8 |

* The head is 38-60% of the height: 44% of an adult figure, 53% of a baby figure, 55-60% of a chibi.
  Adults are only 2.3 heads tall. A baby is under 2.
* The head is wider than the body: 38 px head on a 30 px body in the figure; 16 on 14 in the chibi.
* The bust is head first: the head fills 27-30 of the 43-44 visible rows.
* Legs are short: 21 px of a 55 px adult figure, 4-5 px of a 20 px chibi.
* Stages change proportion fields, not the saved look. A child gets a bigger head (size 11+), bigger eyes
  (10+), a small nose and mouth, blush, no beard and at most one fang. A baby gets head 15, eyes 13+, a round
  build and height 0. An elder is one step shorter, with silver hair and a bigger nose
  (`docs/PORTRAIT.md`, life stage table; `ref/life_stages.png`).
* Body types move the figure from 46 px tall (tiny) to 64 px (noodle), and the body from 24 px wide
  (noodle) to 42 px (buff). Heads tall: tiny 1.8, average 2.3, lanky 2.5, buff 2.6, noodle 2.6.
* Sliders: height 0..15 moves an adult from 2.1 to 2.5 heads; head size 0..15 from 2.7 to 2.1.
* Ears add height above the head: bunny ears make the bunnykin the tallest silhouette on most sheets.

### 4.2 Eyes

* The eyes carry the face. They are big and glossy with two white highlights, set low and wide on the head.
  At eye size 8 the iris is 6 rows tall in the bust; at 15 it is 10 rows tall (83 px).
* 24 eye styles in the look's own list (`ref/game_tool/opt_eyes.png`; the catalogue holds 48 with the
  gene-only ones, part 1 section 1.4): dot, round, anime, sleepy, angry, happy arc, cat, goat,
  spiral, star, heart, X, button, void, lashes, droopy, wide, squint, sparkle, demon slit, cross, hollow, glow,
  compound. The random generator gives Hillvile round, anime, dot, happy arc, sparkle, lashes and wide eyes,
  and Hellvile angry, sleepy, demon slit, goat, squint, glow and round (`core/src/resident.c`; part 1,
  section 1.10).
* The iris is coloured (teal, sky, rose, lemon, cobalt...). The colour is part of who the character is.
* Expressions change the eyes and brows: happy closes them into arcs, love makes red hearts, shock makes
  small pupils in white, sleepy half-lids, sad adds tears, angry slants the brows, sick adds a green tint,
  dead makes X's. Talk keeps the eyes and opens the mouth.
* One, two or three eyes. Kevin has a third eye in the forehead; Grampy and the Puff Demon have one.

### 4.3 Mouths and noses

* The mouth is small: 5-35% of the head radius, often 3-6 px wide in the bust. A muzzle, a button nose and
  blush sit round it, and those read before the mouth does.
* 20 mouth styles in the look's own list (`ref/game_tool/opt_mouth.png`; 32 in the catalogue): smile,
  grin, flat, frown, open, kitty, teeth, shark, tongue, smirk, pout, O, wavy, stitched, beak, fangy, drool,
  lipstick, big grin, void.
* Species bring their own: buck teeth (bunny, mouse), a frog grin line, a beak (owl, turkey), a skull's row of
  teeth, piano-key teeth (animatronic), a stitched seam (plushie).
* Noses: a big black button for most animals, a cat nose, a pig nose, a dot for humans, a skull cavity.

### 4.4 Lip sync (`ref/cast_visemes.png`)

* The show's 8 visemes map to game mouths: X = the look's own, M = flat, C = teeth, E = grin, A = open,
  O = O, U = pout, F = teeth (`show/series/visemes.shw`). Beaked species keep the beak and only flap.
* At bust size the 8 shapes differ by a few pixels. Open, O and grin read best; flat and pout are close.
* Masks hide the mouth completely: Clinker (gas mask) and Rivet masked cannot show a viseme.
  Bonejangles' piano teeth and Fuzz's and Hattie's stitched mouths change very little.
* The game's own talk flap (EXPR_TALK) opens and closes the look's mouth over four ticks.

### 4.5 Outline and shading

* Shading is soft, 3-4 tones per part, and hue-shifted: a dark shade is not only darker, it moves in hue
  (honey goes orange-brown, mint goes teal, rose goes plum). Each material has five tones (deep, dark, base,
  light, highlight) plus an outline colour.
* The light comes from the top left. Heads and bodies shade as one ball each.
* Materials differ: armour, leather, spacesuits, metal, the animatronic's skin and slime get a glossy ball
  with a hard highlight; sweaters, hoodies, pyjamas, dresses and maid tops get soft shading
  (`core/src/portrait_body.c` `top_shade`). Eyes always get two white highlights.
* Fur parts get a checker dither of two tones. Plushies, ghosts and sheep get softer shading.
* The outline is selective and coloured. The silhouette is drawn in each part's own line colour, lighter
  on the lit top left and darker underneath. Where a front part overlaps a back part, the back part's pixel
  is darkened in its own tone (inner contours).
* Measured on 15 game figures (9 of the cast, 6 citizens): only 18% of silhouette edge pixels are dark and
  grey or black. Pure black (palette index 1) is 2.5-4.5% of edge pixels (`measure.txt`). Most edges are the
  part's own deep shade: honey edges are dark honey, mint edges dark mint.
* The rig, measured the same way on its 15 matching drawings: 68% of its edge pixels are one near-black ink
  colour (#181020). This is the single biggest style difference between the pilot and the game.

### 4.6 Species silhouettes (`ref/species_defaults.png`)

The species sets the face marks and body; ears, horns, tails, wings, hair and hats are separate fields that
any species may wear. With its default parts, each species reads by:

| group | species | silhouette key |
|---|---|---|
| tall ears | bunnykin | two upright ears as tall as the head |
| big pointed ears | foxkin, catfolk, batling | triangles; the fox adds a huge white-tipped tail, the bat wings |
| round ears | bearkin, plushie, mousekin, raccoonkin | circles; the mouse ears are the biggest, the raccoon has a mask and ringed tail |
| floppy ears | pupkin | two long ears hanging past the cheeks: the widest head |
| side ears and wool | sheepkin | a cap of nine puffs round the top, ears out to the sides |
| tufts and fan | owlkin, turkey | ear tufts and a feather fan; the turkey alone has a long neck and a beak |
| horns and tail | imp, hellhound | small horns, devil tail; the hound has dog ears and a flame tail |
| plain head | human, ghoul, skeleton, mummy, robot, animatronic | the head shape and hair do the work; ghoul elf ears, robot antenna, animatronic crank |
| no legs | slime, ghost, cacoblob | a goo puddle, a wisp tail, a floating body under a big ball head |
| wings | cherub, mothkin, batling | halo and angel wings; antennae and butterfly wings |
| frog | frogling | two eye bumps on top of a wide head |

Eleven species are "critters" to the painter (cat, fox, bear, pup, mouse, sheep, raccoon, owl, bunny,
hellhound, batling): they get fur dither, chest fluff, paw pads and a crown tuft.

### 4.7 What reads at small size (`build/work/readability.txt`)

Each part was added to a plain human and a plain bearkin, and the changed pixels were counted. A chibi has
about 230 opaque pixels. 15 or more changed pixels reads in a crowd; under 5 is lost. The test covers every
value of the look's own lists (not the gene-only catalogue entries). Hats, accessories and
shoes were drawn in cherry, markings in charcoal, patterns in white; other parts kept the plain colours.
So the counts include colour contrast, as a crowd would.

* **Always read in a chibi**: every hat (party hat 37 px up to helmets 130), every hair style (ponytail 47 up
  to long 131), every top shape (sweater 15 up to lab coat 101), every shoe, every ear and horn style, halos,
  big wings (dragon 28, butterfly 23, bat 23, angel 20), beards (wizard 93, full 81, stubble 18).
* **Read**: gas mask 143, sunglasses 75, mask 74, glasses 52, eyepatch 50, cape 37, monocle 31, scarf 22,
  earrings 20, chains 18. Markings: skull paint 68, clown 49, fur mask 46.
* **A hint only (5-14 px)**: most tails (a tail sits behind the body when it faces you), bowtie 10, teddy 14,
  backpack 12, necklaces 12, third eye 12, cheek hearts 12, eyeliner 9, stripes 6. Every clothing pattern
  (plaid 10, camo 7, stripes 6, polka 6).
* **Lost in a chibi**: nose ring 4, tear marks 4, star freckles 4, the heart pattern, a fur belly or tabby
  (hidden by the top), and trouser cuts: pants and ripped jeans look the same (0 px), leggings, cargo and
  sweats differ by 7-10 px. Long skirts and robes read (50 px).
* So in a crowd, people are told apart by: head-top shape (ears, hat, hair, horns), the top's colour and cut,
  the fur colour, and big face pieces (masks, glasses). Patterns, jewellery and small marks need a bust.

### 4.8 Palette (`ref/palette_used.png`)

* One master palette of 256 entries (`core/src/palette.c`): 32 paints x 3 shades (dark, base, light),
  8 skin tones x 3, 15 ramps x 8 shades, 15 UI colours.
* Every colour field of a look picks a paint; skins pick a skin tone or a paint.
* The ramps (stone, wood, grass, pastel pink, sky, vape, candy, mint, peach, blood, lava, flesh, bone, sick,
  steel) give the deep shadows, highlights and outlines.
* A citizen picture uses 13-58 entries (median 38 in a bust, 31 in a chibi).
* Hillvile's most used colours: white, lemon, pastel pink, stone, jet, mint, lavender, silver, bubblegum, sky.
* Hellvile's: jet, white, charcoal, stone, blood, bone, pastel pink, silver, grape, vape.
* Both sides share the pastel base. Hellvile adds black, charcoal, blood and grape; it is not a different
  palette.

### 4.9 Statuses, and what is allowed on screen

* Possessed: hollow red eyes, veins, black tears, glitch and smoke. Soul lost: drained grey-blue.
  Dead: X eyes. Ghost: pale cyan with a wisp tail. The game draws these on adults and demons.
* A child's sheet never shows them (section 3.1).
* Demon parts are drawn cute, in the renderer's own words "adorable": small horns, little bat wings, fangs
  as tiny white points (`core/include/doomo/portrait.h`). Only the possessed and soul-lost looks are creepy.

### 4.10 The rig against the game, in one list

| | the game | the pilot rig today |
|---|---|---|
| body | 26 species, 16 body types, height and build sliders, 6 life stages | one plush bean in 9 kinds (bunny, bear, ghoul, sheep, frog, plush, mascot, cat, imp), a scale, `fat` and `headsz` |
| head | 2.3 heads tall (figure), 1.8 (chibi) | about 2 heads tall by eye; close to the game |
| eyes | coloured irises, two highlights, 24 styles | black ovals with one highlight; colour only in close-up |
| outline | each part in its own dark shade | one near-black ink round everything |
| clothes | 49 tops, 12 bottoms, 12 shoes, 36 hats, 22 accessories in the catalogue; patterns and colours on each | one outfit colour and about 20 accessory bits (collar, satchel, stethoscope, bun, sash, plush, jacket, apron, glasses, bow, scarf, cap, patch, robe, towel, knit, scrubs, party hat, flower, beret) |
| crowd | 1000 hand-made citizens, both sides drawn in colour | `sk_citizen`: bunny 1/3, bear 1/3, cat 1/6, frog 1/6, 8 furs, 8 outfit colours, 7 clothing bits (bow, scarf, cap, jacket, party hat, flower, beret) and 5 marks; Hellvile is `sk_shade`, pure black imp or bear silhouettes with lit eyes |
| children | 50 children, 20 teens in the roster, kid-safe stage rules | no age in a Skin; size only |

## 5. The named cast: five things that make each one

From the game's pictures (`ref/cast/<id>.png`, `ref/cast_closeups_*.png`). "Rig" says what the pilot rig
draws today (`ref/rig_vs_game.png`).

**Sunny** (the show's `look:sunny`, bunnykin, adult, silent lead)
1. Honey-gold fur all over, with a pale bone muzzle patch.
2. Tall honey bunny ears with pink insides; a messy spiky honey fringe between them.
3. Big round teal eyes with two highlights, thin brows, a big black button nose, pink blush.
4. A mint hoodie, navy pants, white sneakers; a white bunny tail.
5. An average body and a mochi head: the plainest shape in the cast. She stands still on purpose.
* The game's own Sunny (`hero_preset(HERO_SUNNY)`) is different: silver fur, curly honey hair like a helmet,
  sleepy rose eyes, dimples, a tangerine dress, sandals, a pear body. Nobody designed it; a seed rolled it.
* Rig (`sk_sunny`): a bone-white bunny in a sky-blue jacket with a fur tuft; dark eyes, a sky iris only in
  close-up. It matches neither version: no honey fur, no mint hoodie, no silver, no tangerine.

**Pip** (`look:pip`, bunnykin, a child)
1. A tangerine cap with a wide brim: the strongest shape at any size.
2. White fur; bunny ears with bubblegum tips.
3. Huge sky-blue anime eyes (size 14), worried brows, a pout, freckles and blush.
4. Tangerine overalls, lemon sneakers.
5. A tiny body (height 1) under a head of the largest size (15).
* Rig (`sk_pip`): a small white bunny in sky blue with a lemon sash and the pink plush Mr. Flops; no cap,
  no tangerine.

**Nana Puddin** (`look:nana`, sheepkin)
1. A tall white chef hat: the top of her silhouette.
2. White wool and curly white hair; sheep ears out to the sides.
3. Round chocolate glasses over closed happy-arc eyes; dot brows, dimples, blush.
4. A peach maid top with polka dots, a caramel long skirt, rose slippers.
5. A round, short body (height 4).
* Rig (`sk_nana`): a sheep in a lavender knit cardigan and an apron, with glasses and small caramel horn
  curls; no chef hat, no polka maid top.

**Father Fuzz** (`look:fuzz`, plushie)
1. A caramel plush bear: round ears, a face seam, a peach patch, a white tag.
2. Black button eyes under thick brows.
3. A stitched mouth that reads as two white teeth.
4. A black priest top and a black robe to the floor, with a gold rosary and cross.
5. A sparkle aura round him.
* Rig (`sk_fuzz`): a caramel bear in a charcoal cassock with a collar and a satchel; plain eyes, no
  button eyes, no seams, no rosary.

**Dr. Bloom** (`look:bloom`, ghoul)
1. Mint skin and long elf ears pointing sideways.
2. A rose bob with two white spiral horns standing up through it.
3. Teal glasses over droopy rose eyes; dark rings under the eyes.
4. A lavender nurse top and lavender pants, mint clogs.
5. A lanky body (height 11), rose stitches, one small fang.
* Rig (`sk_bloom`): a round mint ghoul with a grape bun, bubblegum scrubs, a stethoscope and one fang; no
  long ears, no horns, no glasses, not lanky.

**Steamy** (`look:steamy`, frogling)
1. Teal skin with darker spots; two eye bumps on top of the head.
2. A lemon bucket hat.
3. Jet anime eyes with arched brows, a smile, blush.
4. A sky maid dress and sky sandals; a lizard tail.
5. A bubble aura (the steam) and a stocky body.
* Rig (`sk_steamy`): a lime frog in cyan with a folded towel on its head, a scarf and spots; no bucket hat,
  no lizard tail, no bubbles.

**Hattie Haha** (`look:hattie`, plushie)
1. A sky-blue plush bear with seams and a tag.
2. A cherry beret.
3. Teal button eyes, a stitched mouth, cherry stitches, freckles.
4. A sky striped suit, cherry pants, cherry sneakers.
5. A smaller oval head (size 10) on a taller body (height 10).
* Rig (`sk_hattie`): a rose-pink plush bear in grape with a bow, a patch and one button eye. The game's
  sky blue and cherry are gone, and so is the beret.

**Kevin** (`look:kevin`, a human)
1. A human: tan skin, a bald round head, normal ears.
2. A third eye in the middle of the forehead. All three are forest green.
3. Flat brows, stubble, a flat mouth.
4. Sky overalls with a polka print, navy pants, white sneakers.
5. An average body: the most ordinary shape, with the one odd thing.
* Rig (`sk_kevin`): a honey cat with whiskers and spots, a third eye, a teal outfit and a scarf. The game's
  Kevin is a human.

**Mascotty** (`look:mascotty`, bunnykin, silent)
1. A huge oval head (size 15) on a round body: mascot proportions.
2. Very tall peach bunny ears.
3. Wide cobalt eyes (size 14) and a big black button nose; a stitched mouth.
4. Lemon cheek hearts and freckles.
5. Rose striped overalls, white clogs.
* Rig (`sk_mascotty`): a white mascot head with big black eyes, in sky blue; no peach fur, no cheek hearts,
  no stripes.

**Mayor Giggs** (the game's roster 0, turkey)
1. A long bare peach neck with a red snood and wattle that wobble; an orange beak; bulging eyes.
2. A tall, crooked lavender top hat.
3. White wild feather tufts sticking out at both sides of the head.
4. A teal suit with lapels and coat tails, a big magenta bow, charcoal pants.
5. A bronze feather-fan tail and clawed orange feet; lanky.
* Rig (`mayor.c`): the same turkey, hat, tufts, suit, bow and fan. The best match in the pilot.
* The PS1 3D model shows him as a round head with white hair: no beak, no hat.

**Bonejangles** (`look:bonejangles`, animatronic)
1. A silver skull head with a hinged jaw, seams, bolts and a riveted forehead plate.
2. Hollow sockets with small chartreuse eye-lights.
3. A brass wind-up crank on the side of the skull.
4. A bare torso whose ribcage is a rainbow toy xylophone.
5. A rose bowtie, a lipstick mouth with blush and a beauty mark, honey pants, white boots.
* Rig (`cast.c`): a skeleton with a rainbow chest and a red top hat. No crank, no bolts; the hat is not in
  the game.

**Miss Lulla** (`look:lulla`, sheepkin): a big honey wool cap and curly honey hair; grape sleepy eyes with
raised brows; a lemon sweater and sky pants; a teddy in her arms; pale fur socks.

**Grampy Bean** (`look:grampy`, human): umber skin and a bald dome; one droopy caramel eye; a silver full
beard; a forest plaid sweater vest with a bone bowtie; bone slippers.

**Rivet** (`look:rivet_masked`, imp): a charcoal helmet and gas mask that hide the face; tangerine skin;
navy overalls and combat boots; a devil tail and nub horns. Unmasked (roster 13): round lemon eyes, a black
side-shave, a bandage and freckles.

**Clinker** (roster 753, skeleton, heard only in 101): a bone cap and a bone gas mask over the whole face;
jet overalls, grape cargo pants, bone boots; tiny but tall.

**Grumbleguts** (roster 729, imp, not in 101): cherry skin; huge black devil horns; bat wings; a pig nose
and a big fanged grin; a black crop top with chains, hooves, a spiked tail; a heart aura. He also has his
own painter: a pot-bellied devil with a harness and the gate key (`game_sprites_demons.png`).

**The pet**: in the game, a 32x32 LCD blob in four tones. Mochiblob (form 0) is a small drop with dot eyes,
a smile and blush; Impkin (form 12) adds small horns, a grin and a devil tail. In 3D views it is SPR_PET,
a pink cat-eared puff. The show's `look:pet` is a pink slime. Rig: a mint blob in a cracked egg-shell cap.

**The Puff Demon** (`look:puff_demon`, cacoblob; the game's SPR_PUFF_DEMON): a floating cherry ball with one
big lime eye, a shark mouth, three head spikes; the sprite adds bat wings and small horns.

**Storybook and inserts**: the young cherub (`young_giggs`, a turkey child, white tufts, sky t-shirt; seen
from behind) and the young imp (`young_imp`, a cherry imp child, nub horns, lemon t-shirt) are children in the
crayon register. Fluffy is a white slime. The cloud lady (a lavender ghost) and the crowned shadow (a grape
cacoblob with a crown and cloak) are sepia silhouettes. The Hellvile hand is a charcoal imp in a rust sweater.

**The game's own story cast**, for reference: Marvin (the male hero, a mint foxkin with buzz rust hair and a
teal dress), Vex (roster 666, a rust foxkin with black hair), Lord Vapula (roster 999, a purple cacoblob
with a gold spiked crown; also a boss sprite).

## 6. Children

* The child cast: Pip, the young cherub, the young imp. They stay children. Their sheets leave out every
  panel that could harm or mark them, and the PS1 model with its toy blaster.
* The trailer's Pip (`TK_PIP`) is also marked as a child on `ref/other_games.png`.
* 15 children are in the citizen spread. 7 pass the show's kid-look check (`lookdata.kid_problems`).
  8 fail it with the game's own looks:
  Wafer 385 (a priest top), Kaboodle 74 (a tongue mouth), Morguelet 582 (body, shark mouth, void eyes),
  Cindy Chew 694 (a scar or beauty mark), Bolt 597 (same), Gremlina 983 (same, and a smoke aura),
  Noogie Noel 886 (body, eyeliner), Little Ulna 722 (hollow eyes).
  A crowd that casts them must change those fields first, or leave them out. The check must not be relaxed.

## 7. What could not be rendered, and why

* **The show's own `show cast sheet`**: its host does not build (section 2). `cm_host` was used instead.
* **The PS2**: no PS2 emulator run was tried. It draws the same core pictures, so nothing is missing.
* **The Dreamcast and GBA builds** were not run for this part. They draw the same core pictures as
  `cm_host`; `ref/in_game_screens.png` shows the GBA and PS1/Dreamcast layouts from the native runner.
* **Pip's PS1 3D model** was captured but is not shown, because the engine test arms every model.
* **Turkey and Animatronic three times each**: the roster has one of each. They appear on the cast sheets,
  the species sheet and the rig sheet instead.
* **Visemes through the show's mouth override**: made with the game's mouth styles in the neutral face,
  which the override would also give; the override itself could not be built.
* **The rig's crowd at the same life stages as the game**: a rig Skin has no age, so there is nothing to
  compare.

## 8. Reused, updated, new

* **Reused after a check** (first attempt): `cm_host` and the sheet scripts in `build/tools/`; the PS1 copy
  and its 224 screenshots; `ref/cast/*.png` (23 of 24), the line-up, the close-ups, the four citizen sheets
  and their index, life stages, species, pets, demons, heroes, crowds, palette, in-game screens, the game's
  own contact sheets; `build/work/measure.txt`. They were checked against the cast list, the roster census
  and by eye.
* **Updated**: `ref/rig_vs_game.png` (redrawn from the rig at `648f1505`; the first one used an older rig);
  `ref/cast/pip.png` and `ref/ps1_3d_models_1.png` (no armed child).
* **New**: `ref/other_games.png`, `ref/cast_visemes.png`, `ref/rig_model_pages.png`;
  `build/work/readability.tsv` and `.txt`; the outline measurement (section 4.5); the show-tool build check.
* The scripts changed in place: `sheets_more.py` (rig source, no armed child), `sheets_cast.py` (no armed
  child). Backups: `build/work/*.bak1`. New scripts: `sheets_ports.py`, `sheets_visemes.py`,
  `sheets_rigpages.py`, `readability.py`, `show_tool_try.py`; `build/sequel/sequel_looks.c`.
