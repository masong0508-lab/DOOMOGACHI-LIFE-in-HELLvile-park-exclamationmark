# Cast models survey, part 1: the look model and the named cast

Survey date: 2026-12-02. Branch `claude/nice-allen-gr6czm`. First written at head `62307067`, checked again at
head `648f1505`: between the two only `pilot_proof/` (the rig) and the anime study's cards changed, so the game's
data and the show's cast data quoted here are the same at both heads.
This part changes no source file. It only reads the repo and writes under `show/build/cast_models/`.

The owner asked for this: "also improve and diversify all of the crowd castings and improve the design of the
protagonists (also try if you can to represent what model there is for all ports and games whenever may that be)".

This report answers four questions.

1. What defines a character model in the game (section 1).
2. Who the 1000 citizens are, counted (section 2).
3. What the show's cast data says about every character of episode 101 (section 3).
4. What the show's prose says each character must look and move like (section 4).

Section 5 lists where two sources disagree. Section 6 lists what was written.

Every table that holds a count is made by a script from the data files. The scripts are in
`show/build/cast_models/tools/`. Their checks are in section 6.

## 0. The short version

* A character in this game is **one record of 48 look bytes** (`DoomoLook`, `core/include/doomo/resident.h:20-69`)
  plus a life stage, plus eleven newer look fields that live only in the 384-bit gene
  (`core/data/look/fields.txt:78-88`), plus a few "deep" face fields in a small pool.
* **One renderer** draws every picture from that record: bust 48x56, figure 48x80, chibi 16x24 in four directions
  with a four-frame walk, fighter 32x48 in five views (`docs/PORTRAIT.md:8-13`). It is integer-only and the GBA and
  native renders are bit-identical (`docs/PORTRAIT.md:303`). The PS1 and the Dreamcast link the same core.
  So the model is the same on every port (GBA, PS1, Dreamcast, the PS2 Deluxe in progress, and the sequel "Hoof").
  The PS1 also builds a low-poly 3D model of the player from the same look (`ps1/src/model.c:1-14`); no other port
  has one. Outside the game, the teaser trailer and the pilot proof each have their own character model, and the
  trailer's cast is an older design (the Mayor a cherub sheep, Nana a bunny, Pip a mouse). Section 1.13.
* There are **26 species**, **16 body types**, **6 life stages**, **32 paint colours and 8 natural skin tones**,
  and today **774 live parts in 38 lists** (section 1.4). The 1000 premade citizens use only the older "classic" lists.
* The **1000 citizens** are real data: 500 in Hillvile, 500 in Hellvile, 26 species, 50 children, 20 teens,
  35 elders, 629 different jobs (section 2). The parsed table is `show/build/cast_models/roster.json`.
* The **show already names its cast as game looks** (`show/series/cast.shw`, `show/series/looks/*.shw`): 26 characters,
  34 looks, 8 crowd sets. 14 of the characters are roster citizens. Sunny, Kevin, the pet, the demons and the storybook
  children are built from parts (section 3). "The cast at a glance" (section 3) puts the game record, the show look
  and the pilot rig's skin side by side; section 3.4b lists the rest of the Season 1 cast from the series bible.
* **Children.** In the show: Pip, the young cherub, the young imp and the twelve storybook children (section 3.4).
  In the game: 50 citizens with the KID trait and 20 with TEEN. Every child is height 0..4, but so are 151 adults:
  cast a child by life stage, never by size.
* Three things a designer must know before drawing:
  1. **Sunny has three different designs in the repo** (the game's hero preset, the show's look, the pilot rig's skin).
     They share only "bunnykin". Section 5, rows D1 to D3.
  2. **The Mayor's show look is out of date.** It is an owlkin with a "turkey signature" that only the show's patched
     engine understands. The game now has a real `SPECIES_TURKEY`, and roster citizen 0 uses it. Section 5, row D4.
  3. **Crowds are cast two ways, and the bigger way is random.** The sets' background layers use roster citizens
     (<<amb_counts>> in `show/series/sets/*.shw`). The shots' own crowd statements mostly ask for random looks:
     of 44 statements in `show/ep101/shots/`, 7 cast roster citizens (30 members) and 28 say `gen=randomize`
     (865 members). The eleven daycare children of shot a1_07a are one of the random ones. Section 3.5.
  4. **The pilot rig draws most of the named cast in its own colours.** Pip is sky (the show: hi-vis tangerine),
     Bloom bubblegum (the show: lavender scrubs), Steamy lime (the game: teal), Hattie rose (the game: sky),
     Mascotty white (the show: peach and rose), Kevin a cat (the show: a human). Section 5, row D22, and "The cast at
     a glance" in section 3.

Pictures made for this part (the game's own renderer, compiled on the host):

| file | what it shows |
|---|---|
| `show/build/cast_models/sheets_01_named_cast/game_vs_show_1.png`, `game_vs_show_2.png` | each named character twice: the game's roster record at its roster life stage (left), the show's look (right) |
| `show/build/cast_models/sheets_01_named_cast/heroes.png` | the game's hero presets Sunny and Marvin, the show's Sunny, the co-op heroes Ember, Rook, Wick |
| `show/build/cast_models/sheets_01_named_cast/show_only_looks.png` | looks with no roster citizen: the pet, Kevin, the Hellvile hand, young Giggs, the young imp, Fluffy, the two sepia silhouettes, the Puff Demon, possessed Bonejangles |
| `show/build/cast_models/sheets_01_named_cast/storybook_kids.png` | the twelve storybook crowd children |
| `show/build/cast_models/sheets_01_named_cast/pet_forms.png` | the pet engine's egg, 16 forms and ghost |

Each cell shows, left to right: bust, figure, fighter from behind, from the side and from the front, two walk
frames, and below them the chibi facing down, left, right and up.

---

## 1. The data model

### 1.1 Where it is defined

| what | file |
|---|---|
| the look record, life stages, districts | `core/include/doomo/resident.h` |
| every classic option list (species, body, head, eyes ... patterns) | `core/include/doomo/catalog.h` |
| names and per-species defaults | `core/src/catalog.c` |
| the 384-bit gene (what is stored), field by field | `core/include/doomo/gene.h`, `core/data/look/fields.txt` |
| accessors for the packed record | `core/include/doomo/resident_acc.h` |
| the deep (pool) face fields | `core/include/doomo/look_fields.h` |
| the part catalog: every value's name, set, tags, age class, state | `core/include/doomo/part_meta.h`, `core/data/parts/catalog/*.txt` |
| palette: 32 paints, 8 skin tones, 15 ramps | `core/include/doomo/palette.h`, `core/src/palette.c` |
| the renderer | `core/src/portrait.c`, `portrait_head.c`, `portrait_hair.c`, `portrait_body.c`, `portrait_fx.c`, `portrait_gun.c`, `portrait_turkey.c`, `portrait_age.c`, `portrait_script.c` |
| the random generator (Hillvile and Hellvile styles) | `core/src/resident.c` |
| the creator (presets per species, outfit sets, slider table) | `core/src/creator*.c`, `docs/CREATOR.md` |
| the 1000 citizens | `core/data/roster/*.txt`, `core/include/doomo/roster.h`, `docs/ROSTER.md` |
| the hero presets | `core/src/hero.c`, `core/include/doomo/playas.h` |
| the pet | `core/include/doomo/pet.h`, `core/src/pet.c`, `core/src/pet_gfx.c` |

### 1.2 One character = these fields

`DoomoLook` is 48 bytes (`resident.h:20-69`). The stored record keeps the species as one "hot" byte and packs the
other 47 look fields into the gene (`resident.h:137-149`, `fields.txt:7-53`). "Classic" is the count in `catalog.h`,
which the roster and the random generator use. "Live" is what the creator offers today
(`part_live_count()`, read from the built game by `tools/castdump.c live`).

| # | field (`DoomoLook`) | roster key | bits | values | what it draws |
|--:|---|---|--:|---|---|
| 0 | `species` | `species` | hot byte | 26 | the kind of creature. It sets the head and face marks, the muzzle, the body rule (section 1.3) |
| 1 | `body` | `body` | 4 | 16 live, 10 classic | body type: shoulder, hip, torso, leg and arm proportions (section 1.8) |
| 2 | `height` | `height` | 4 | 0..15 | Short to Tall. Leg and torso length |
| 3 | `build` | `build` | 4 | 0..15 | Skinny to Chonky. Shoulder and hip width, limb thickness |
| 4 | `skin` | `skin` | 6 | 0..7 natural tone, 8..39 paint | skin, fur, goo or plating colour |
| 5 | `head_shape` | `head` | 5 | 24 live, 12 classic | the head silhouette |
| 6 | `head_size` | `head_size` | 4 | 0..15 | Small to Big |
| 7 | `eye_style` | `eyes` | 6 | 48 live, 24 classic | the eye drawing |
| 8 | `eye_color` | `eye_color` | 5 | 32 paints | iris colour |
| 9 | `eye_size` | `eye_size` | 4 | 0..15 | Tiny to Huge |
| 10 | `eye_spacing` | `eye_spacing` | 4 | 0..15 | Close to Wide |
| 11 | `eye_height` | `eye_height` | 4 | 0..15 | Low to High |
| 12 | `eye_tilt` | `eye_tilt` | 4 | 0..15, 8 = level | Droopy to Sharp |
| 13 | `eye_count` | `eye_count` | 3 | 1..3 | one, two or three eyes |
| 14 | `brow_style` | `brows` | 5 | 32 live, 12 classic | eyebrows |
| 15 | `brow_height` | `brow_height` | 4 | 0..15 | Low to High |
| 16 | `nose_style` | `nose` | 5 | 24 live, 12 classic | nose |
| 17 | `nose_size` | `nose_size` | 4 | 0..15 | Small to Big |
| 18 | `mouth_style` | `mouth` | 5 | 32 live, 20 classic | the rest mouth. Expressions and talking override it |
| 19 | `mouth_size` | `mouth_size` | 4 | 0..15 | Small to Big |
| 20 | `fangs` | `fangs` | 2 | 0..3 | number and size of fangs |
| 21 | `hair_style` | `hair` | 6 | 64 live, 32 classic | hair (a back layer and a front layer) |
| 22 | `hair_color` | `hair_color` | 5 | 32 paints | hair colour |
| 23 | `hair_highlight` | `highlight` | 6 | a paint or none | dyed strands. None is `LOOK_NO_COLOR` 0xFF (`resident.h:16`) |
| 24 | `facial_hair` | `facial_hair` | 4 | 16 live, 8 classic | beard or moustache. Never drawn on a minor |
| 25 | `ears` | `ears` | 5 | 32 live, 16 classic | ears |
| 26 | `horns` | `horns` | 5 | 26 live, 16 classic | horns or antennae |
| 27 | `horn_color` | `horn_color` | 5 | 32 paints | horn colour |
| 28 | `horn_size` | `horn_size` | 4 | 0..15 | Nubbly to Mighty. On a turkey it is the height of the top hat's crown |
| 29 | `tail` | `tail` | 5 | 32 live, 16 classic | tail |
| 30 | `wings` | `wings` | 5 | 24 live, 10 classic | wings |
| 31 | `halo` | `halo` | 4 | 16 live, 6 classic | halo |
| 32 | `marking` | `marking` | 5 | 32 live, 23 classic | face marks and the classic fur patterns |
| 33 | `marking_color` | `marking_color` | 5 | 32 paints | the mark's colour. For fur patterns it is the second fur colour |
| 34 | `cheeks` | `cheeks` | 8 | 8 flags | BLUSH, FRECKLES, SCAR, BANDAGE, BEAUTY_MARK, TEAR_TATTOO, DIMPLES, SPARKLES (`catalog.h:69-71`) |
| 35 | `top` | `top` | 6 | 49 live, 24 classic | the top |
| 36 | `top_color` | `top_color` | 5 | 32 paints | top colour |
| 37 | `bottom` | `bottom` | 5 | 12 | the bottom |
| 38 | `bottom_color` | `bottom_color` | 5 | 32 paints | bottom colour |
| 39 | `shoes` | `shoes` | 5 | 12 | shoes |
| 40 | `shoes_color` | `shoes_color` | 5 | 32 paints | shoe colour |
| 41 | `hat` | `hat` | 6 | 36 live, 24 classic | hat |
| 42 | `hat_color` | `hat_color` | 5 | 32 paints | hat colour |
| 43 | `accessory` | `accessory` | 5 | 22 live, 20 classic | one accessory: face, neck or back |
| 44 | `accessory_color` | `accessory_color` | 5 | 32 paints | accessory colour |
| 45 | `aura` | `aura` | 5 | 24 live, 8 classic | particles round the character |
| 46 | `pattern` | `pattern` | 5 | 8 | the print on the top |
| 47 | `pattern_color` | `pattern_color` | 5 | 32 paints | print colour. On a turkey it is the hat band |

The gene holds eleven newer look fields that have no `DoomoLook` byte (`gene.h:41-43`, `look_fields.h:59-64`).
The renderer reads them through a resolved set (`look_gene_deep`). Every premade citizen and every generated
citizen has 0 in all of them.

| gene field | bits | live values | what it draws |
|---|--:|--:|---|
| `pupil` | 5 | 32 | pupil shape (slit, pinpoint, heart, star ...) |
| `sclera` | 4 | 16 | eye whites |
| `fur_pattern` | 5 | 25 | a fur pattern on the head (tabby stripes, cow patches ...) |
| `fur_color3` | 6 | auto or a paint | the pattern's colour. Auto is the marking colour |
| `glasses` | 5 | 5 | glasses that do not use the accessory slot |
| `outer` | 5 | 32 | an outer layer over the top (cardigan, apron, raincoat, cape ...) |
| `legwear` | 4 | 16 | socks and tights |
| `blush_style` | 4 | 16 | the blush shape |
| `ear_fold` | 3 | 8 | how the ear tips fold (upright, lop, one down ...) |
| `hood_up` | 1 | not offered yet | hood up on a hoodie or cloak |
| `handedness` | 1 | not offered yet | which hand |

The gene has two more fields next to these: `look_seed` (11 bits) and `auto_style` (2 bits: `AUTO_CLASSIC`,
`AUTO_VARIED`, `AUTO_AUTHORED`, `gene.h:41`, `54`; `fields.txt:75-76`). No painter reads them today; the only reader
of `look_seed` is the talk code (`core/src/talk_traits.c:273`).

Three deep fields are saved in the look pool and offered in the creator: Lashes, Eyelids, Eyeliner (4 values each,
`docs/CREATOR.md:571-586`). Eye bags, freckles, moles, scars and the hood are painted but hidden.

The record also stores, outside the look: name (11 characters), pronoun (they, she, he, it, xe), romance
preference, **life stage** (`age`, 3 bits), birthday, five voice sliders 0..31 (pitch, speed, quality, intonation,
accent), five personality sliders 0..15 (movement, speech, expression, attitude, quirk), likes, a fear and a
catchphrase (`resident.h:105-129`, `fields.txt:54-77`).

A premade citizen also has a job, a one-line bio and traits that are not in the record
(`roster.h:84-95`): SOFTIE, KID, ELDER, VAPER, HOLY, LOYALIST, INFILTRATOR, NIGHT_OWL, TEEN.

### 1.3 The 26 species

"Default skin" and the chances are `doomo_species_info[]` (`core/src/catalog.c:330-364`). "Coherent parts" are what
the roster builder gives a new record of that species (`tools/roster_build.py:402-459`) and what the creator's first
preset of the species sets (`core/src/creator_data.c:365-685`). "Built-in marks" are drawn by the species code
itself, whatever the look fields say (`core/src/portrait_head.c:272-343`, `373-543`, `546-665`, `668-722`;
`core/src/portrait_body.c:56-59`, `647-682`, `1108-1175`).

| id | species | default skin | coherent parts (ears, tail, nose, mouth, head) | built-in marks | body rule |
|--:|---|---|---|---|---|
| 0 | HUMAN | SKIN_FAIR (any of 8 natural tones) | NORMAL ears, no tail, DOT nose, SMILE | none | legs |
| 1 | IMP | CHERRY | POINTY ears, DEVIL tail, DOT nose, FANGY mouth; horns 95% of the time | one thin pointed cheek tuft each side, a small chin point, cheek lines | legs |
| 2 | CHERUB | SKIN_PEACH | ANGEL wings, HALO | a hair curl on the crown; blush is always on and wider | legs (flag FLOATS) |
| 3 | GHOUL | MINT | ELF ears, DOT nose, TEETH mouth | dark rings under the eyes, a stitch on one cheek, hollow cheek lines | legs |
| 4 | SKELETON | BONE | no ears, SKULL nose, TEETH mouth, SKULL head, bald | dark eye sockets, a nasal cavity, a row of teeth, cheekbone lines; bone ribs on a bare torso; bone limbs | legs |
| 5 | SLIME | SLIME green | no ears, no nose, SMILE, BLOB or MOCHI head, barefoot | glossy shading, bubbles and a highlight, drips off the chin | **no legs**: a goo body with a puddle |
| 6 | HELLHOUND | CHARCOAL | DOG ears, FLAME tail, BUTTON nose, FANGY mouth | two upswept cheek tufts, a dark muzzle, two ember dots on the forehead, fur dither | legs |
| 7 | CACOBLOB | CHERRY | no ears, no nose, SHARK mouth, BLOB head, **one eye** | three head spikes, a big pale lower lip | **no legs**: a tiny floating body under a big ball of a head, a floor shadow |
| 8 | BATLING | GRAPE | BAT ears, DOT nose, FANGY mouth; wings 95% | cat-like cheek tufts, a pug snout pad with a nose-leaf, fur dither | legs (flag FLOATS) |
| 9 | ROBOT | SILVER | no ears, no nose, FLAT mouth, SQUARE or DIAMOND head | glossy plating, panel lines, an antenna with a cherry bulb, steel ear bolts, a chest panel with a lime light | legs |
| 10 | PLUSHIE | BUBBLEGUM | BEAR ears, BEAR_NUB tail, BUTTON nose, STITCHED mouth, BUTTON eyes | soft shading, a seam down the face, an X stitch on a cheek, a white tag with a red line, a seam down the body | legs |
| 11 | GHOST | WHITE | no ears, no nose, O mouth, barefoot | soft shading, a wispy curl on top | **no legs**: a wisp tail, a floor shadow |
| 12 | MUMMY | BONE | NORMAL ears, DOT nose, FLAT mouth, BANDAGES accessory | bandage wraps over the forehead and under the eyes, a loose end, wrapped legs | legs |
| 13 | MOTHKIN | LAVENDER | no ears, no nose, SMILE; antennae 90%, butterfly wings 95% | three cheek tufts, two feathery antennae, a white neck ruff, a fuzzy head | legs (flag FLOATS) |
| 14 | FROGLING | LIME | no ears, no nose, WAVY mouth | a wide frog grin line, pink cheek circles, a pale throat and belly, two eye bumps on top of the head | legs |
| 15 | BUNNYKIN | WHITE | BUNNY ears, BUNNY tail, BUTTON nose, CAT mouth | two round cheek puffs, a small muzzle, buck teeth | legs |
| 16 | CATFOLK | CARAMEL | CAT ears, CAT tail, CAT nose, CAT mouth | two or three pointed cheek tufts, a small muzzle, whiskers | legs |
| 17 | FOXKIN | TANGERINE | FOX ears, FOX tail, CAT nose, CAT mouth | a snout, big fluffy white cheek ruffs (or the marking colour), white inner ears with dark tips | legs |
| 18 | BEARKIN | CHOCOLATE | BEAR ears, BEAR_NUB tail, BUTTON nose, SMILE | round cheeks, a round muzzle | legs |
| 19 | PUPKIN | HONEY | FLOPPY_PUP ears, PUP_WAGGY tail, BUTTON nose, SMILE | a round low cheek and a small tuft, a round muzzle, a darker patch over one eye, a tongue blep | legs |
| 20 | MOUSEKIN | SILVER | MOUSE ears, MOUSE tail, CAT nose, CAT mouth | round cheeks, a small muzzle, two long whiskers, buck teeth | legs |
| 21 | SHEEPKIN | WHITE | SHEEP ears, SHEEP_PUFF tail, BUTTON nose, SMILE | soft shading, a round muzzle, a wool cap of nine puffs round the top of the head (in the hair colour when there is hair) | legs |
| 22 | RACCOONKIN | SILVER | RACCOON ears, RACCOON_RINGED tail, BUTTON nose, SMILE | a charcoal eye mask, a snout, fluffy cheek ruffs, two short whiskers | legs |
| 23 | OWLKIN | CARAMEL | OWL_TUFTS ears, FEATHER_FAN tail, no nose, BEAK mouth | a facial disc round both eyes, a brow V, two cheek tufts, feather ticks on the chest | legs |
| 24 | TURKEY | SKIN_PEACH (the bare head) | no ears, FEATHER_FAN tail, no nose, BEAK; `marking_color` CHERRY is the snood and wattle | its own head (`portrait_turkey.c`): a long neck, a bare head, bulging eyes, an orange beak, a snood and a wattle that wobble, feather tufts for `HAIR_WILD`, a tall crooked top hat for `HAT_TOP_HAT`, lapels and coat tails for `TOP_SUIT`, a floppy bow for `ACC_BOWTIE`, a turkey fan; bronze plumage on a bare torso and on the arms | legs with clawed bird feet in the roster record |
| 25 | ANIMATRONIC | BONE | no ears, SKULL nose, TEETH mouth, SKULL head, bald | dark sockets for eye-lights, a nasal cavity, piano-key teeth, a hinged jaw with seams and steel bolts, a riveted forehead plate, a brass wind-up crank on the side of the skull, steel limbs with servo joints, a ribcage that is a toy xylophone when the torso is bare | legs |

Notes.

* The painter treats eleven species as "critters": cat, fox, bear, pup, mouse, sheep, raccoon, owl, bunny,
  **hellhound and batling** (`portrait_head.c:76-87`). They get the fur dither, chest fluff, paw pads, and a small
  crown tuft when the hair does not cover the top of the head.
  The roster builder's "critter-folk" family is a different list: the nine cuddly ones plus **frogling and
  mothkin** (`tools/roster_build.py:56-59`). Section 2 uses the roster builder's list.
* The torso marks (ribs, the xylophone, the chest panel, the pale belly, the body seam, feather ticks) show only on a
  bare torso: top NONE, TANK or CROP_TOP (`portrait_body.c:1116-1175`).
* Turkey and Animatronic are "show canon" species. The random generators never roll them
  (`catalog.h:22-25`). Only roster 0 (Mayor Giggs) and roster 5 (Bonejangles) use them.
* Possession is never a look. It is the status `RES_POSSESSED`: hollow red eyes, veins, black tears, a glitch
  and smoke aura. `RES_SOUL_LOST` also drains the colour. `RES_GHOST` is pale cyan with a wisp tail. `RES_DEAD`
  gets X eyes (`resident.h:72-77`, `docs/PORTRAIT.md:17-26`).

### 1.4 Every list and every value

Source: `core/data/parts/catalog/*.txt`, read by `tools/catalog_dump.py`. The live counts match the built game.

<<catalog_slots>>

`docs/CREATOR.md:258` still says "35 slots, 433 parts (364 live, 66 hidden, 3 VM demos)". The catalog files hold
more now. The numbers above are the files' own.

The values. A `*` marks a value that is painted but hidden. `(test)` is a demo value.

<<catalog_lists>>

Every part belongs to one of 25 themed sets (`core/data/parts/catalog/sets.txt`): <<catalog_sets>>.

Every part has an age class: all, teen or adult. Today **no part is tagged teen or adult**
(`docs/CREATOR.md:211-214`). The gate exists so a minor can never be drawn in a part above their stage
(`core/src/portrait_age.c:115-118`).

The 1000 citizens stay inside the classic lists. Distinct values they use: <<roster_values_used>>.
The roster builder's audit demands that every classic option of every list is worn by somebody
(`docs/ROSTER.md:262-266`).

### 1.5 The eleven build sliders

One table drives every slider (`docs/CREATOR.md:795-815`, `core/src/portrait_age.c:34-38`). A saved look holds 0..15.

| slider | default | ends | what the renderer does with it |
|---|--:|---|---|
| Height | 7 | Short / Tall | figure: legs = (13 px + 0.375 px a step) x the body's leg %, torso = (12 px + 0.25 px a step) x torso % (`portrait_body.c:93-94`). Chibi: one sixteenth of a pixel a step, so height hardly shows in a crowd of chibis (`portrait_body.c:117-118`) |
| Build | 8 | Skinny / Chonky | shoulder and hip half width = (8 px + 0.25 px a step) x the body's %, thicker legs and arms (`portrait_body.c:96-100`) |
| Head size | 11 | Small / Big | bust head radius = 14.25 px + 0.25 px a step (`portrait.c:380`). Figure: 12.5 px + 0.31 px a step, made smaller when tall ears or a hat would leave the picture (`portrait.c:434-440`) |
| Eye size | 10 | Tiny / Huge | eye height = 20% to 44% of the head radius (`portrait_head.c:132`) |
| Eye gap | 7 | Close / Wide | eye centre at 24% to 59% of the head radius from the middle (`portrait_head.c:130`) |
| Eye height | 8 | Low / High | eye line from 5% above to 30% below the head centre (`portrait_head.c:131`) |
| Eye tilt | 8 | Droopy / Sharp | 8 is level |
| Brow height | 7 | Low / High | 4/256 of the radius a step above the eye (`portrait_head.c:140`) |
| Nose size | 6 | Small / Big | nose radius. On a turkey: the size of the wattle and snood |
| Mouth size | 6 | Small / Big | mouth half width = 5% to 35% of the head radius (`portrait_head.c:143`) |
| Horn size | 7 | Nubbly / Mighty | horn length. Hidden in the creator when no horns are worn |

The cheat "Slider range x1..x4" scales these for adults only, on the look that is drawn. The saved look does not
change. A minor is never scaled (`docs/CREATOR.md:993-1011`).

### 1.6 Colour

The whole game uses one 256-colour palette (`core/include/doomo/palette.h:1-16`): 15 UI colours, **32 paints x 3 shades**
(indices 16..111), **8 natural skin tones x 3 shades** (112..135), 15 environment ramps x 8 shades (136..255).
Values below are the 8-bit numbers written in `core/src/palette.c:46-87`. The palette itself is 15-bit, so the
last three bits of each channel are dropped on screen.

<<paints>>

Natural skin tones (`skin` values 0..7). `skin` 8..39 is a paint, value minus 8.

<<skins>>

Ramps, dark to light, eight shades each (`palette.c:89-134`): STONE (cool lavender grey), WOOD (warm red-brown),
GRASS (teal to butter), PASTEL_PINK (raspberry to strawberry milk: blush, inner ears), SKY, VAPE (violet vapour),
CANDY (butterscotch to lemon cream), MINT, PEACH, BLOOD, LAVA, FLESH, BONE, SICK (bile green), STEEL (gunmetal).

How a part gets its colours (`core/src/portrait.c:102-154`, `core/src/portrait_gfx.c:65-124`).

* Every part is a **material of five tones plus an outline**: one step darker than dark, dark, base, light, one
  step lighter than light. The outline is the dark tone walked darker until it reads as a line. Pure black is never
  used unless the colour is black.
* Darker and lighter steps stay inside the colour's own family and then continue into a related ramp
  (BUBBLEGUM into PASTEL_PINK, LAVENDER into VAPE, CHOCOLATE into WOOD), so shadows lean cool and highlights lean
  warm (`docs/ART.md:97-118`).
* Skin, hair, hair highlight, eyes, horns, marking, top, bottom, shoes, hat, accessory and print each get their own
  material from their colour field.
* Hair the same colour as the fur is pushed one shade deeper so the tuft still reads (`portrait.c:121-126`).
* Fox ruffs, the sheep's wool, the muzzle and chest fluff use the lighter half of the fur ramp, or the marking colour
  when a fur marking is set.
* Inner ears and blush come from the PASTEL_PINK ramp.
* Shading modes: BALL (sphere), GLOSS (slime, robot, steel), SOFT (plush, wool, ghost), FLAT, and a fur dither on
  the critters (`docs/PORTRAIT.md:98-103`).
* The outline is drawn per part in that part's own line colour, lighter on the lit top-left, darker under the
  feet. Where a front part overlaps a back part, the back part is darkened (`docs/PORTRAIT.md:92-96`).

### 1.7 Life stages

Six stages: ADULT 0, BABY 1, TODDLER 2, CHILD 3, TEEN 4, ELDER 5 (`resident.h:180-181`). The stage is saved in the
gene's `age` field. `LIFE_IS_MINOR` is baby, toddler, child and teen (`resident.h:186-187`).

The saved look never changes with age. `look_for_stage()` makes the look to **draw** (`core/src/portrait_age.c:73-119`).

| stage | height | build | head size | eyes | nose, mouth | else |
|---|---|---|---|---|---|---|
| BABY | 0 | (build + 13) / 2 | 15 | at least 13 | nose at most 1, mouth at most 3 | blush on, scar off, no fangs, no facial hair |
| TODDLER | height / 4 + 1, at most 3 | (build + 11) / 2 | at least 14 | at least 12 | nose at most 2, mouth at most 5 | blush on, scar off, no fangs, no facial hair |
| CHILD | height / 4 + 3 (3..6) | (build + 8) / 2 | at least 11 | at least 10 | nose at most 4, mouth at most 8 | blush on, fangs at most 1, no facial hair |
| TEEN | height - height / 4 + 1 (1..12) | as saved | at least 8 | at least 8 | as saved | fangs at most 2, no facial hair |
| ADULT | as saved | as saved | as saved | as saved | as saved | |
| ELDER | one shorter | as saved | as saved | as saved | nose + 2 | hair colour becomes SILVER with a WHITE highlight |

Rules that bind the cast.

* Premade citizens get their stage from their traits: KID is CHILD, TEEN is TEEN, ELDER is ELDER, else ADULT
  (`tools/roster_build.py:46-53`, `docs/ROSTER.md:167-170`). No premade is a baby or a toddler by stage.
  Six premades have the job "Toddler" and are stage CHILD.
* A premade who keeps their roster name can never be made older than the roster says: "a canon kid stays a kid"
  (`docs/ROSTER.md:171-173`).
* Children never have romance. Teens only with teens. Nothing suggestive or mature for any minor
  (`resident.h:168-173`).
* The show's engine does **not** apply stages. It writes each look into a blank resident, so every show character is
  drawn at stage ADULT, as saved (`show/engine/show_cast.c:47-59`). The show's children are therefore authored as
  small looks (height 0..4, a kid's body) and checked by `kid_problems()` (section 3.4).

### 1.8 Body types

Sixteen types (`core/src/portrait_body.c:31-52`, `core/data/parts/catalog/body.txt`). The body type sets the base and
the Height, Build and Head size sliders adjust it. Numbers are percentages of the average body. "Belly" is a
bulge as a percentage of the shoulder width. "Head step" is added to the head size slider.

| id | type | shoulder | hip | torso | legs | arm | belly | head step |
|--:|---|--:|--:|--:|--:|--:|--:|--:|
| 0 | Average | 100 | 100 | 100 | 100 | 100 | 0 | 0 |
| 1 | Round | 112 | 124 | 96 | 80 | 100 | 40 | 0 |
| 2 | Lanky | 84 | 82 | 118 | 135 | 86 | 0 | 0 |
| 3 | Stocky | 124 | 118 | 88 | 74 | 118 | 10 | 0 |
| 4 | Tiny | 80 | 80 | 74 | 70 | 84 | 10 | 0 |
| 5 | Hunched | 104 | 96 | 90 | 92 | 100 | 0 | 0 |
| 6 | Buff | 140 | 98 | 106 | 96 | 150 | 0 | 0 |
| 7 | Noodle | 70 | 70 | 120 | 140 | 66 | 0 | 0 |
| 8 | Pear | 84 | 136 | 100 | 90 | 92 | 20 | 0 |
| 9 | Top-Heavy | 142 | 78 | 104 | 92 | 120 | 0 | 0 |
| 10 | Athletic | 120 | 96 | 106 | 112 | 118 | 0 | 0 |
| 11 | Gangly | 76 | 76 | 94 | 130 | 112 | 0 | 1 |
| 12 | Bean | 106 | 112 | 82 | 58 | 90 | 30 | 1 |
| 13 | Brick | 130 | 126 | 96 | 84 | 126 | 0 | 0 |
| 14 | Willowy | 88 | 84 | 112 | 118 | 74 | 0 | 0 |
| 15 | Bobble | 80 | 82 | 78 | 76 | 80 | 8 | 4 |

Hunched also lowers the head and the hands. The roster and the random generators use only types 0..9. Types
10..15 are creator-only (`catalog.h:33-36`). A body type is "a plain physique, never a shape"
(`core/data/parts/catalog/body.txt:17`).

### 1.9 The pictures the game can make of one look

| kind | size | views | used for | source |
|---|---|---|---|---|
| bust | 48x56 | front | dialogue, lists | `portrait_render` |
| figure | 48x80 | front | the creator, the title, cut scenes | `figure_render` |
| chibi | 16x24 | down, left, right, up x 4 walk frames | the overworld, crowds | `bodyspr_render` |
| fighter | 32x48 | back, back-left, left, front-left, front (mirrored for the right), run x4, fire, roll, hurt | third-person combat | `fighter_render` |
| 3D chibi | low-poly | any angle | the PS1's third-person player model | `ps1/src/model.c` |

* Eleven expressions: NEUTRAL, HAPPY, SAD, ANGRY, LOVE, SHOCK, SLEEPY, SICK, POSSESSED, DEAD, TALK
  (`core/include/doomo/portrait.h:32-34`).
* Five statuses that change the picture: ALIVE, POSSESSED, SOUL_LOST, DEAD, GHOST.
* Built-in animation: blink, breathing, ear twitch, tail wag, wing flap, aura and expression frames, talk flaps
  (`docs/PORTRAIT.md:105-118`).
* The art direction, in the renderer's own words: "premium, lively, vaguely furry plush critter-folk ... Huge heads,
  tiny round plush bodies, fluffy fur tufts, expressive animal ears and tails, little muzzles and button noses, paw
  hands, big glossy two-highlight eyes, blush, soft 3-4 tone hue-shifted shading with coloured selective outlines.
  Demonic parts (horns, wings, fangs) are drawn *adorable*" (`core/include/doomo/portrait.h:3-12`).
* The PS1 3D model reads the same look: a round head in the skin colour with eyes, glints, blush and mouth; a hair
  cap and back hair; ears by family (cat, fox, pointy, bat as triangles; bunny; bear, mouse, raccoon, sheep as round;
  floppy pup and dog; elf); horns; a halo; top, bottom and shoes in their paints; a tail and wings when the look has
  them (`ps1/src/model.c:1-14`, `212-286`).
* Two characters also have a hand-built model outside the look engine. **Grumbleguts** has his own figure
  (`core/src/grumbleguts_gfx.h:1-9`: "a pot-bellied cartoon devil with buff gym-demon muscle, bat wings, a spiked
  tail, bone horns, a leather X harness with brass studs, a studded belt, a spiked collar and the gate key"; four
  views, thirteen expressions, nine poses). **Lord Vapula** has a boss sprite (`docs/ART.md:244`: "towering vapour
  body, ram horns, gold crown, giant vape mod, magenta flame"). Both are also roster citizens (729 and 999) with an
  ordinary look.
* The **Puff Demon** of the pilot is a combat sprite (`docs/ART.md:236`: "floating bubblegum caco: one half-lidded
  lime eye, toothy grin, horns, fluttering wings; deflates flat", 46x39, eight frames).

### 1.10 The good side and the Hellvile side

Ids 0..499 are Hillvile, 500..999 are Hellvile (`roster.h:3-4`). A Hellvile citizen carries the flag `RF_HELLBORN`
(`resident.h:87-88`). There is no separate model for the bad side. The difference is in what is chosen.
The random generator states the two styles exactly (`core/src/resident.c:38-303`, `311-641`).

| | Hillvile ("cute") | Hellvile ("hell") |
|---|---|---|
| species weights | cat 12, bunny 10, pup 10, fox 9, bear 9, mouse 8, sheep 7, raccoon 6, owl 6, plushie 6, human 5, cherub 4, frog 4, moth 3, robot 3, ghost 2, slime 2, batling 1, imp 1, ghoul 1 | imp 12, ghoul 9, skeleton 9, hellhound 9, batling 7, cacoblob 6, raccoon 6, slime 5, mummy 5, ghost 5, cat 5, fox 5, moth 3, robot 3, human 3, pup 2, mouse 2, owl 2, bear 1, plushie 1 |
| body | average 8, round 8, tiny 7, pear 4, stocky 2, lanky 2, top-heavy 1 | average 6, lanky 6, hunched 4, stocky 4, buff 3, noodle 3, top-heavy 3, round 3, tiny 3, pear 2 |
| head | round 12, mochi 8, oval 5, bean 4, heart 3, pear 2, star 1 | round 6, oval 6, triangle 4, square 3, diamond 3, bean 3, mochi 3, pear 2 |
| outfit colour schemes (main, accent, extra) | 16 pastel schemes, such as BUBBLEGUM MINT LEMON, LAVENDER PEACH SKY, SKY LEMON WHITE, MINT ROSE WHITE | 12 dark schemes, such as JET CHERRY SILVER, CHARCOAL VAPE_PURPLE BONE, BLOOD JET HELLFIRE, GRAPE SLIME JET |
| hair colours | natural (CHOCOLATE, CARAMEL, HONEY, JET, LEMON, RUST, SILVER, WHITE, CHARCOAL) or pastel (BUBBLEGUM, LAVENDER, SKY, MINT, PEACH, LEMON, ROSE) | JET, CHARCOAL, BLOOD, GRAPE, VAPE_PURPLE, MAGENTA, HELLFIRE, SLIME, WHITE, CHERRY |
| eye colours | HONEY, LEMON, SKY, MINT, CHOCOLATE, JET, COBALT, FOREST, LAVENDER, ROSE, TEAL, CARAMEL | CHERRY, HELLFIRE, LEMON, SLIME, VAPE_PURPLE, MAGENTA, ECTOPLASM, BLOOD, JET |
| eyes | round, anime, dot, happy arc, sparkle, lashes, wide | angry, sleepy, demon slit, goat, squint, glow, round |
| brows | none, thin, dots, raised | angry, thick, arched, none, scarred |
| mouths | smile, open, grin, O, big grin | smirk, fangy, teeth, shark, grin, flat |
| fangs | 0, or 1 for one in twelve | 0..3 at random |
| eye tilt | 7..9 | 5..11 |
| hair | short, messy, bob, curly, ponytail, long | emo fringe, spiky, mohawk, side shave, wild, slicked, long |
| tops | T-shirt, hoodie, sweater, dress, overalls | leather jacket, band tee, hoodie, cloak, suit, robe |
| bottoms | shorts, skirt, pants | ripped jeans, cargo, pants, leggings, skirt |
| shoes | sneakers, barefoot, slippers, boots | combat boots, boots, platforms |
| hats (30% / 25% wear one) | beret, beanie, flower crown, cap, bucket | skull cap, beanie, witch hat, top hat, bandana, headphones |
| accessories (30% / 35%) | bow tie, scarf, glasses, backpack, earrings, teddy | chains, skull necklace, sunglasses, nose ring, eyepatch, earrings |
| prints (30%) | polka, stripes, hearts, plaid | skulls, flames, stripes, camo, plaid |
| marks | cheek hearts, star freckles, spots | eyeliner, skull paint, tribal, stitches, cracks |
| cheeks | blush 75%, freckles 15%, dimples 15%, sparkles 10% | blush 30%, scar 15%, bandage 10%, tear tattoo 10% |
| halo | stars 2% | broken, flame ring or thorns 4% |
| auras (8% / 10%) | sparkles, hearts, bubbles | flames, smoke, flies, glitch |
| horns when a species has them | unicorn, antlers, nubs, spiral | devil, ram, oni, goat, broken |
| wings when a species has them | angel, butterfly, tiny bat | bat, bone, dragon, fly, tiny bat |

Fur comes in pairs of a fur colour and a second colour, per species (`resident.c:65-114`). For example bunny:
WHITE with BUBBLEGUM, CARAMEL, CHOCOLATE, SILVER, PEACH, BUBBLEGUM, LAVENDER or HONEY with WHITE. Cat: CARAMEL,
CHOCOLATE, CHARCOAL, SILVER, HONEY, TANGERINE, JET, PEACH, LAVENDER, BUBBLEGUM. Fox: TANGERINE, HONEY, RUST, SILVER,
WHITE, BUBBLEGUM, LAVENDER, SKY. The non-critter species have their own skin lists (`resident.c:116-140`): imp
CHERRY, ROSE, MAGENTA, TANGERINE, LAVENDER, BUBBLEGUM, BLOOD, HELLFIRE, GRAPE; ghoul MINT, ECTOPLASM, LIME, TEAL,
SILVER, LAVENDER; frog LIME, MINT, CHARTREUSE, TEAL, FOREST, SKY; and so on.

Three out of four critters get a fur marking: muzzle, belly, socks or tipped ears; cats also tabby or calico;
raccoons always the mask (`resident.c:562-577`).

The hand-made roster follows the same species rules and adds its own targets (`docs/ROSTER.md:269-273`): Hillvile
55-70% critter-folk; Hellvile "mostly demonic with a good share of edgy critter-folk"; 12-18% of Hellvile are
`SOFTIE` ("secretly lovely"); at least 10% of citizens are they/them; "They're demonic and edgy but still drawn
cute" (`docs/ROSTER.md:8`).

The creator shows the two sides in different rooms: Hellvile citizens get "the cute-goth look ... a dusky violet
room with embers" (`docs/CREATOR.md:505-506`).

### 1.11 The pet's forms

The pet is not a `DoomoLook`. It is a 32x32 LCD sprite generated in code, in three tones plus empty
(`core/include/doomo/pet.h:86-95`, `core/src/pet_gfx.c:1-11`). Stages: egg, baby, child, teen, adult, departed.
Four lines, decided again at each evolution: ANGEL (holiness 75 or more and few mistakes), DEMON (holiness 25 or
less), FERAL (four or more care mistakes), CUTE otherwise (`core/src/pet.c:122-129`). Form = line x 4 + stage.

| form | name | line, stage | body | ears or horns | eyes | mouth | extras (`pet_gfx.c:33-54`) |
|--:|---|---|---|---|---|---|---|
| -1 | the egg | | an egg | | | | wobble, cracked, hatching frames |
| 0 | **Mochiblob** | cute baby | drop | none | dot | smile | blush |
| 1 | Puffling | cute child | blob | cat ears | big | cat | blush, feet |
| 2 | Sprinkle | cute teen | bean | bunny ears | big | smile | sprinkles, arms, feet, blush |
| 3 | Cupcakeling | cute adult | cupcake | none | big | cat | a cherry, arms, blush |
| 4 | Halopup | angel baby | drop | none | serene | smile | halo, blush |
| 5 | Seraphuff | angel child | cloud | none | serene | cat | halo, small wings, blush |
| 6 | Choirbun | angel teen | bean | bunny ears | serene | O | halo, collar, feet |
| 7 | Archangelo | angel adult | blob | tuft | serene | smile | halo, large wings, feet, blush |
| 8 | Scruffle | feral baby | drop | tuft | grumpy | fang | |
| 9 | Grumblin | feral child | blob | pointy | grumpy | fang | mane, feet, arms |
| 10 | Feralfloof | feral teen | blob | pointy | grumpy | fang | mane, fluffy tail, feet |
| 11 | Wildbeastie | feral adult | beast (four legs) | pointy | grumpy | fang | mane, fluffy tail |
| 12 | **Impkin** | demon baby | drop | small horns | mischief | grin | devil tail |
| 13 | Hornlet | demon child | blob | large horns | mischief | grin | devil tail, feet, blush |
| 14 | Hellmuffin | demon teen | muffin | large horns | mischief | fang | flame, devil tail |
| 15 | Demogorgoo | demon adult | blob | curled horns | cyclops | grin | bat wings, drip, devil tail |
| -2 | the ghost | departed | a little ghost with a halo | | | | floats |

Eight animation frames per form: idle 0, idle 1, happy, eat, sad, sleep, sick, angry (`pet.h:61-63`).

The show's cast line names two of these: "pet_render form 0 (Mochiblob) from the hatch; egg = pet:-1; horn nubs by
morning (T-2) = pet:12 Impkin" (`show/series/cast.shw:31`). Picture: `sheets_01_named_cast/pet_forms.png`.

### 1.12 The game's own protagonists

The story's hero is resident 1000. A new story copies a preset into it (`core/src/story.c:156-170`).
The presets are built from fixed seeds with the random generator, then forced to a species, ears and tail
(`core/src/hero.c:14-37`, `74-93`). They are identical on every platform. `tools/castdump.c heroes` reads them out
of the built game.

* **Sunny** (`HERO_SUNNY`, seed 0x5A44, "female, PRONOUN_SHE (the show's lead)", `playas.h:48`). <<hero_sunny>>
* **Marvin** (`HERO_MARVIN`, seed 0x4D41, "male, PRONOUN_HE, a fox", `playas.h:49`). <<hero_marvin>>
* **Ember**, "The Hearth Imp" (co-op hero, `hero.c:43-65`). <<hero_ember>>
* **Rook**, "The Night Watch". <<hero_rook>>
* **Wick**, "The Lantern Moth". <<hero_wick>>

The third kind is "make your own" (`HERO_CUSTOM`): the player builds the hero in the creator.
The owner's decisions: "PROTAGONISTS FINAL (user): female hero = SUNNY, male hero = MARVIN"
(`docs/design/held/OWNER_DECISIONS.md:42`) and "MARVIN is a FOX. (Sunny: female; show stays as is.)"
(`docs/design/held/OWNER_DECISIONS.md:60`).

The presets are whatever the seed rolled. Nobody designed Sunny's silver fur or Marvin's mint fur by hand.
Picture: `sheets_01_named_cast/heroes.png`.

### 1.13 Where the model lives on each port and game

One look record feeds every picture on every port. What changes per port is the screen size, which picture kinds a
screen uses, and one extra 3D model on the PS1. Outside the game there are three more character models: the
trailer's, the show engine's turkey part set, and the pilot proof's rig.

| where | what draws a character | picture kinds | notes |
|---|---|---|---|
| core (every port) | `portrait.c` and friends, integer only | bust 48x56, figure 48x80, chibi 16x24, fighter 32x48 | the GBA and native pictures are bit-identical (`docs/PORTRAIT.md:303`) |
| GBA (240x160) | the core renderer | all four 2D kinds; the 3D view shows citizens as billboards | the overworld billboards are hardware sprites in a tile frame (`docs/GBA.md:450`, `gba/src/ow_obj.c`) |
| PS1 (320x240) | the core renderer **and** `ps1/src/model.c` | all four 2D kinds, plus a low-poly 3D chibi of the player | in third person the player's billboard is replaced by the 3D model (`ps1/src/view3d.c:553-555`); everyone else stays a billboard. Since CR10 the PS1 draws every scripted part and saves the Eye makeup rows; its deep-look pool is 384 B, so a look with more than about 40 deep runs loses them there (`docs/CREATOR.md:1078-1084`, `862-866`) |
| Dreamcast (640x480) | the core renderer | all four 2D kinds; billboards in 3D | the same 320x240 logical picture, doubled (`dc/src/view3d.c:802-803`); test shots are at least 98.25% exact against the native picture (`docs/DREAMCAST.md:2491`) |
| PS2 Deluxe (in progress) | the core renderer | the same 320x240 picture, each pixel doubled (`ps2/README.md:73-77`) | "Convert ... procedural bust portraits ... to GS sprites ... Do not allocate a new portrait pool for PS2" (`ps2/README.md:103-105`). The Deluxe roadmap plans "skeletal/pose animation where practical ... and clear portraits" (`docs/design/PS2_DELUXE_ROADMAP.md:42`): not built yet |
| combat, every port | `fighter_image()` | the player is a fighter billboard (`core/src/combat.c:2113`); demons are sprites (`core/art/spr_demons.c`) | Grumbleguts has his own figure (`core/src/grumbleguts_gfx.h`), Lord Vapula a boss sprite (`docs/ART.md:244`) |
| the sequel "Hoof" (`sequel/`) | the first game's `DoomoLook` and `bodyspr_render` | chibis | developed on `origin/design/boreagotchi-time-universe-hoof-20261128`, which is now merged into this branch (`git merge-base --is-ancestor` says so), although `docs/FIRST_GAME_INTEGRATION_20261128.md:16-17` still says "The sequel remains on its own development branch". Its slice has two fixed looks (`sequel/slice/game.c:36`, `145-166`): Riley, a foxkin (SKIN_TAN, short RUST hair, TEAL hoodie, NAVY pants), and Jules, a bunnykin (SKIN_BROWN, CHARCOAL bob, TANGERINE hoodie). It also has a PS1 disc (`sequel/ports/ps1/README.md:1-3`) and a PS2 build (`ps2/README.md:13-20`). The plan wants a successor list "with portrait, name, age/life stage" (`docs/sequel/PREPRODUCTION.md:158`) and "any supported first-game import" (`:258`) |
| the teaser trailer (`trailer/`) | its own chibi renderer `trailer/tk_chibi.c`, in the game's palette | one chibi at sizes 1..3 | "the staging, characters and jokes are made for the trailer" (`trailer/README.md:10`). A trailer character is 14 fields: skin, hair, outfit, eye colour, 9 hair styles, horns, wings, halo, 9 tails, blush, 4 hats, 10 ear kinds, a second fur colour, fluff (`trailer/tk.h:75-99`). Its cast is older than the game's: see below |
| the show engine (`show/engine`) | a patched copy of `core/src/portrait.c` | bust, figure, chibi, fighter, `model3d` (`docs/show/SHOW_ENGINE_SPEC.md:900-903`) | the patch adds the show's own turkey part set for the Mayor, switched on by a "turkey signature" (`show/art/parts/show_parts.c:1-30`, `show/engine/patches/portrait.c.patch`). Every look is drawn at stage ADULT (section 1.7) |
| the pilot proof (`pilot_proof/`) | its own vector rig | any size | nine kinds, four colours, about 30 accessory bits (`pilot_proof/rig.h:85-114`); no species list, no life stage, no body type (section 3.5) |

The trailer's ready-made cast (`trailer/tk_chibi.c:552-568`), for comparison with the game:

| trailer | its comment | the game today |
|---|---|---|
| `TK_HERO` | "a fluffy fox kid in a mint hoodie" (TANGERINE fur, COBALT eyes) | the hero presets are Sunny (bunnykin) and Marvin (foxkin, MINT fur) (section 1.12) |
| `TK_MAYOR` | "a cherub sheep with a halo and tiny angel wings" (WHITE wool, LEMON outfit, afro) | roster 0 is a TURKEY |
| `TK_FUZZ` | "a teddy-bear priest" (CARAMEL, JET outfit) | roster 77: a CARAMEL plushie bear priest. They agree |
| `TK_RIVET` | "a scrappy red imp-raccoon welder" (CHERRY, raccoon tail, cat ears) | roster 13: a TANGERINE imp, no raccoon parts |
| `TK_NANA` | "a bunny granny baker" (WHITE, SILVER bun) | roster 1: a WHITE sheepkin |
| `TK_PIP` | "a tiny mouse kid" (SILVER, mouse ears) | roster 42: a WHITE bunnykin |
| `TK_VEX` | "a sly lavender cat with little devil horns" | roster 666 Vex is a RUST foxkin, job "Cloud Nine Owner" (`core/data/roster/hellvile_600.txt:1405`) |
| `TK_GOTH`, `TK_IMP` | a goth black cat with bat wings; a red imp | crowd types |

The trailer's crowd (`tk_random_citizen`, `trailer/tk_chibi.c:570-600`) picks 9 ear kinds on the good side and 7 on
the bad side, 11 furs and 11 outfit colours per side, horns and wings mostly on the bad side.

Pictures made by part 2 of this survey (`show/build/cast_models/02_reference_renders.md`; the files are under
`show/build/cast_models/ref/`, drawn by the game's own painters; part 2 owns them and may redraw them): `ref/ps1_3d_models_1.png` and
`_2.png` (the PS1's 3D model of every named character, from PCSX-Redux), `ref/life_stages.png`,
`ref/species_defaults.png`, `ref/cast/<id>.png` (every image kind of every cast character), `ref/rig_vs_game.png`.

---

## 2. The 1000 citizens

Source: `core/data/roster/hillvile_000.txt` .. `hellvile_900.txt` and `edges.txt`, format in `docs/ROSTER.md:48-127`.
Parsed by `tools/roster_parse.py` into `show/build/cast_models/roster.json` (one row per citizen) and
`roster_census.json`. The parser was checked against the game's own loader: 1000 citizens, 0 mismatches.

A row of `roster.json` holds: `id`, `name`, `district`, `species`, `family` (critter, demonic or other, as the
roster builder defines them), `life_stage`, `job`, `bio`, `archetype`, `traits`, `flags`, `story`, `pronoun`,
`romance`, `birthday`, the 48 look fields by name under `look`, `persona`, `voice`, `likes`, `stats`, `mood`,
`activity`, `household` (ids of family members), `partner`, the source file and line, and for children
`kid_look_problems` (the show's kid-look check; an empty list passes).

### 2.1 Species by district

<<c_species>>

By family (the roster builder's lists, `tools/roster_build.py:56-59`):

<<c_family>>

So Hillvile is 60% critter-folk, as `docs/ROSTER.md:7` says. Hellvile is 72% demonic and 22% critter-folk.

### 2.2 Life stage by district

<<c_stage>>

Species by stage:

<<c_species_stage>>

**The 50 children** (trait KID). The bracket is the show's kid-look check when it fails. The check is the show's
own and is stricter than the game (section 3.4).

* Hillvile (29): <<kids_hillvile>>.
* Hellvile (21): <<kids_hellvile>>.

Children that pass the show's check: <<kids_pass>>. They are: <<kids_pass_ids>>.

**The 20 teens** (trait TEEN).

* Hillvile (12): <<teens_hillvile>>.
* Hellvile (8): <<teens_hellvile>>.

**The 35 elders** (trait ELDER). The game draws them with silver hair, a white highlight and a bigger nose.

* Hillvile (22): <<elders_hillvile>>.
* Hellvile (13): <<elders_hellvile>>.

Children who have a household (useful when a crowd should show a family): <<families>>.
In all <<households>> citizens have at least one FAMILY edge.

### 2.3 Bodies and heights

<<c_body>>

<<c_height>>

<<c_build>>

<<c_head_size>>

<<kid_heights>>

Hellvile leans tall and thin or broad: lanky, buff, hunched, top-heavy and noodle are mostly
there. Hillvile leans round, tiny and pear.

Head shapes: <<c_head>>.

### 2.4 Fur and skin

865 citizens wear a paint as skin or fur and 135 a natural tone (<<c_skin_kind>>). The twenty most common:

<<c_skin_top>>

All of them: <<c_skin_rest>>.

Markings: <<c_marking>>.

### 2.5 Hair

Hair colours, counted only on citizens who have hair:

<<c_hair_color>>

All hair colours: <<c_hair_color_all>>.

Hair styles: <<c_hair>>.

Highlights: <<c_highlight>>. Facial hair: <<c_fhair>>.

### 2.6 Faces

* Eyes: <<c_eyes>>.
* Eye colours: <<c_eye_color>>.
* Eye count: <<c_eye_count>>.
* Brows: <<c_brows>>.
* Noses: <<c_nose>>.
* Mouths: <<c_mouth>>.
* Fangs: <<c_fangs>>.
* Cheek flags: <<c_cheeks>>.
* Ears: <<c_ears>>.

### 2.7 Outfits

Tops:

<<c_top>>

Top colours, counted on citizens who wear a top:

<<c_top_color>>

All top colours: <<c_top_color_all>>.

* Prints: <<c_pattern>>.
* Bottoms: <<c_bottom>>.
* Bottom colours (the twelve most common): <<c_bottom_color>>.
* Shoes: <<c_shoes>>.
* Shoe colours (the ten most common): <<c_shoes_color>>.

### 2.8 Hats and accessories

<<c_hat>>

Hat colours on those who wear one (the twelve most common): <<c_hat_color>>.

<<c_acc>>

Accessory colours on those who wear one (the twelve most common): <<c_acc_color>>.

### 2.9 Horns, tails, wings, halos, auras

* Horns: <<c_horns>>.
* Tails: <<c_tail>>.
* Wings: <<c_wings>>.
* Halos: <<c_halo>>.
* Auras: <<c_aura>>.

### 2.10 Pronouns, traits, flags, ties

<<c_pronoun>>

* Traits: <<c_traits>>.
* Flags: <<c_flags>>. The one Hellborn citizen in Hillvile is Rivet (13).
* Pre-seeded relationships: <<c_edges>>.

### 2.11 Jobs worth showing in a crowd

There are <<c_jobs_n>> different job titles. The most repeated: <<c_jobs_repeat>>.

The lists below pick citizens by job title (word matches, `tools/roster_parse.py` `JOB_GROUPS`). A citizen can be in
two lists. KID and TEEN are marked, because an adult crowd must not hold them.

<<jobs>>

A job is text only. The outfit is what shows. Adults and elders who wear a work outfit:

* Chef hat: <<wear_chef>>.
* Nurse top: <<wear_nurse>>.
* Maid top (the dress with a white apron): <<wear_maid>>.
* Priest top: <<wear_priest>>.
* Lab coat: <<wear_labcoat>>.
* Armour: <<wear_armor>>.
* Spacesuit: <<wear_spacesuit>>.
* Hazmat suit: <<wear_hazmat>>.
* Suit (the first fourteen): <<wear_suit>>.

The roster was seeded from <<arch_n>> archetypes, which are ready-made crowd groups (the `archetype` field).

* Hillvile archetypes and their sizes: <<arch_hill>>.
* Hellvile archetypes and their sizes: <<arch_hell>>.

---

## 3. The show's cast data

Files: `show/series/cast.shw` (who appears), `show/series/looks/cast.shw` (named looks),
`show/series/looks/crowds.shw` (crowd sets), `show/series/looks/storybook.shw` (the crayon flashback).
The format is documented in `show/tools/showtk/art/cast/lookdata.py:1-54`.

They hold <<n_chars>> characters, <<n_looks>> looks and <<n_ksets>> crowd sets. This part decoded them with the
show's own resolver into `show/build/cast_models/cast_looks.json`.

**The show's validator does not run today.** `python3 -m showtk.art.cast.lookdata` stops with
"<<validator_error>>". The cause: `show/tools/showtk/art/cast/catalog.py:127` reads the look's field order with a
pattern that only matches `uint8_t`, and `core/include/doomo/resident.h:23-49` now declares the eleven sliders
`int8_t`. The decoder here fixes the pattern in memory only. With that fix every look resolves with no error.

How a look is written (`show/series/looks/cast.shw:3-14`): "A look starts from a roster citizen (core/data/roster,
the game's own record) or a species, and lists only what the show changes." And the rule: "built from the engine's
own parts, never drawn outside it."

The fields of a `char` line (`show/series/cast.shw:4-18`): `look=`, `age=adult|teen|child` (required), `kinds=`,
`voice=`, `tags=` (KID, SILENT, VOICE_ONLY, LEAD, PET, DEMON, HELLVILE, SILHOUETTE), `squash=material:percent`,
`phase=` (idle clock offset), `idle=`, `first=` (first episode seen), `roster=N` (the game citizen), `name=`,
`register=pixel|crayon|sepia`.

**The cast at a glance.** One row per character that has a look. "Game citizen" is the roster record and its life
stage in the game. "Show look" is what `show/series/looks/*.shw` resolves to. "Pilot rig today" is the skin the
pilot proof draws now (`pilot_proof/rig.c`, read at head `648f1505` while others were editing it): it is not built
from the game's model.

<<glance>>

### 3.1 The lead and the pet

#### Sunny (`sunny`)

<<char_sunny>>
* **Design notes in the file** (`show/series/looks/cast.shw:17-21`): "SUNNY (they), a young adult bunnykin, silent;
  'ears that notice everything'. Not in the roster (the game's protagonist is the player's own resident), so built
  from the species. Honey fur, mint travel hoodie: warm, readable next to Pip (white, sky) and Mascotty (pink). Rest
  mouth is MOUTH_FLAT: a closed, quiet mouth (Sunny never speaks; expressions still override it)."
* **The game's Sunny** is a different record: section 1.12. Picture: `sheets_01_named_cast/heroes.png`.

#### The pet (`pet`)

<<char_pet>>
* **Design notes in the file** (`show/series/looks/cast.shw:187-190`): "THE PET (Mochiblob, pet_render form 0): a
  round pink mochi slime, dot eyes, cat mouth. The game's pet engine isn't linked into show.exe, so the pet is a
  DoomoLook figure built from the slime body ... Small: height 3 so it reads as a pet beside Sunny."
* The game's own pet forms are in section 1.11. The game's Mochiblob has a smile, not a cat mouth, and no colour.

### 3.2 The speaking roles

#### Mayor Giggs (`mayor`)

<<char_mayor>>
* **Design notes in the file** (`show/series/looks/cast.shw:35-55`): "MAYOR GIGGS v2 (the creator, Oct 25: 'change
  the mayor's appearance altogether ... and make him a turkey too'): an anthropomorphic TURKEY with a Mad-Hatter
  streak, inspired by (never copying) the Tenniel / 1951 Hatter and a turkey mayor. Long skinny neck, orange beak
  with a goofy grin, a red snood and a throat wattle that wobble, big bulging eyes with tiny pupils, silver feather
  tufts poking out sideways under a towering, crooked LAVENDER top hat with a grape band (no card: the creator, Oct
  25, locked variant 1), a giant floppy magenta bow tie, an oversized teal frock coat with huge lapels and long
  tails, the JUDGE rosette on his lapel, a turkey's tail fan behind the coat, bare clawed bird feet." And: "No wings,
  no halo".
* **How the show look works.** The show wrote it before the game had a turkey. It is `SPECIES_OWLKIN` plus a
  "TURKEY SIGNATURE" (`MOUTH_BEAK` + `HAT_TOP_HAT` + `TAIL_FEATHER_FAN` + `ACC_BOWTIE` + `FHAIR_WIZARD`) that
  switches on the show's own part set (`show/art/parts/show_parts.c:17-24`). **The game's renderer does not know
  that signature. It draws this look as an owl with a long wizard beard** (picture: `game_vs_show_1.png`, row 1,
  right).
* **The game's Mayor** is roster 0 with `species=TURKEY`, drawn by `core/src/portrait_turkey.c`. The roster file
  says (`core/data/roster/hillvile_000.txt:24-27`): "show canon (C1): a Mad-Hatter turkey. Lavender top hat with a
  magenta band and no card (pattern_color = the band, horn_size = the crown), wild white hair, peach head, red snood
  and wattle (marking_color), teal tail coat, magenta bow tie, tail fan". Picture: the same row, left.

#### Nana Puddin (`nana`)

<<char_nana>>
* **Design notes in the file** (`show/series/looks/cast.shw:69-71`): "NANA PUDDIN, festival baker: 'all wool and
  flour, wipes her paws on her apron'. TOP_MAID is the catalogue's dress with a white apron and a waist bow; her own
  peach and polka dots carry over, chef hat and glasses kept."
* Her roster trait is ELDER. The game draws her with silver hair and a white highlight. The show draws the saved
  look: white hair.

#### Pip (`pip`), a child

<<char_pip>>
* **Design notes in the file** (`show/series/looks/cast.shw:76-80`): "PIP (they, a child, KID): JUNIOR FESTIVAL
  PATROL. The patrol sash is the hi-vis tangerine overall bib and a matching patrol cap (the catalogue has no sash).
  ART review: Mr. Flops is a toy BUNNY with one floppy ear (script cast list), and ACC_TEDDY draws a bear, so Pip
  carries no accessory part; Mr. Flops is the prop gen:mr_flops in Pip's paws".
* **Mr. Flops** is a prop, not a look: `show/art/gen/props.py:401-420`, 12x16 pixels, white, one ear up and one
  folded down, bubblegum inner ear and nose, two jet dot eyes, a pink outline.
* In the game Pip is stage CHILD, so the game draws height 3 (from the saved 1), nose at most 4 and mouth at most 8.

#### Father Fuzz (`fuzz`)

<<char_fuzz>>
* **Design notes in the file** (`show/series/looks/cast.shw:86`): "FATHER FUZZ: the roster record (plushie bear
  priest, rosary)."

#### Bonejangles (`bonejangles`)

<<char_bonejangles>>
* **Design notes in the file** (`show/series/looks/cast.shw:91-94`): "BONEJANGLES, the bandleader who plays his own
  ribs: the sweater vest comes off so the ribcage shows (TOP_NONE on a skeleton draws the ribs), and a bandleader's
  bow tie replaces the glasses. Possessed = state=possessed in a shot (RES_POSSESSED: red sockets, glitch), never a
  different look."
* The roster record already has both changes, and its species is now ANIMATRONIC
  (`core/data/roster/hillvile_000.txt:134-137`: "a possessed animatronic skeleton built as a tribute to a
  death-obsessed artist. Silver skull casing on a steel frame, hinged jaw, eye-lights, a wind-up crank, and the
  ribcage is a six-bar xylophone").

#### Clinker (`clinker`), heard and never seen in 101

<<char_clinker>>

#### Dr. Bloom (`bloom`)

<<char_bloom>>
* **Design notes in the file** (`show/series/looks/cast.shw:99-103`): "DR. BLOOM, ghoul doctor 'in pastel scrubs':
  the roster lab coat becomes lavender scrubs (TOP_NURSE draws a scrub top; lavender so they part from her mint
  skin). Her roster EYE_SLEEPY at size 12 vanished into the ghoul's dark eye sockets at bust size; EYE_DROOPY at 10
  keeps the calm, tired look and lets every expression read."

#### Steamy (`steamy`)

<<char_steamy>>
* **Design notes in the file** (`show/series/looks/cast.shw:110`): "STEAMY, Hook-a-Duck: 'a frogling bath-house
  keeper in a steam-damp apron'."

#### Kevin (`kevin`)

<<char_kevin>>
* **Design notes in the file** (`show/series/looks/cast.shw:115-120`): "KEVIN (he), face painting: 'three eyes (two
  where you'd expect them, one in the middle)'. Not in the roster. A human reads the third eye cleanest at every
  size (critter ears and hats cover the forehead); nothing on the brow. The painter's smock is polka-spattered
  overalls. 'Only the third eye blinks' is a flipbook insert (the engine blinks all eyes together). Bald with
  stubble: any hair line crosses the third eye, and the stubble reads 30s."

#### Hattie Haha (`hattie`)

<<char_hattie>>
* **Design notes in the file** (`show/series/looks/cast.shw:133`): "HATTIE HAHA, the plushie comedian on a crate:
  the roster record (suit, beret)."

#### Miss Lulla (`lulla`)

<<char_lulla>>
* **Design notes in the file** (`show/series/looks/cast.shw:138-141`): "MISS LULLA, the craft tent: the roster
  record (sheepkin, teddy for the kids). Two look-dev fixes: her roster MOUTH_OPEN reads as mid-word at rest (now
  MOUTH_SMILE), and the thin happy arcs vanished into white wool at bust size (now heavy-lidded EYE_SLEEPY: the
  woman who can nap any baby in a minute)."

#### GURGLE (`gurgle`), a voice only

<<char_gurgle>>

### 3.3 The silent, the background and the inserts

#### Mascotty (`mascotty`)

<<char_mascotty>>
* **Design notes in the file** (`show/series/looks/cast.shw:146-149`): "MASCOTTY (she), 'bunnykin in a mascot head',
  the Starer: the costume head is built from the parts a mascot has: the biggest head, wide staring felt eyes, a
  stitched-on smile, no brows, no hair; a one-piece rose suit. She never squashes and has no idle clock".

#### Grampy Bean (`grampy`)

<<char_grampy>>
* The roster record has `eye_count=1`: Grampy has one eye. He is bald and umber-skinned with a full silver beard.

#### Rivet (`rivet`)

<<char_rivet>>
* **Design notes in the file** (`show/series/looks/cast.shw:160-162`): "RIVET (main-title pop-in): 'welding mask and
  sparks only'; she stays unseen until 108, so the face is always covered: gas-mask respirator under a charcoal
  welding helmet."

#### The Hellvile hand (`hellvile_hand`)

<<char_hellvile_hand>>
* **Design notes in the file** (`show/series/looks/cast.shw:168-169`): "'a sooty hand lights a fuse beside a table
  with two bowls (no faces)'. Unnamed on purpose: a sooty imp's arm, framed so only the hand shows."

#### The young cherub (`young_giggs`), a child

<<char_young_giggs>>
* **Design notes in the file** (`show/series/looks/storybook.shw:13-14`): "The young cherub (Giggs at nine), 'from
  behind, no face': staged as the chibi's up-facing frames (dir 3) or a figure cropped from behind."
* The look starts from roster 0. Roster 0 is now a turkey, so this "young cherub" resolves to a **young turkey**
  (picture: `show_only_looks.png`). Section 5, row D8.

#### The young imp (`young_imp`), a child

<<char_young_imp>>
* **Design notes in the file** (`show/series/looks/storybook.shw:22-23`): "The young imp, 'two small horned hands (no
  face)': the same age, the other side of the park; framed so only the hands and the bowls show."

#### Fluffy (`fluffy`)

<<char_fluffy>>
* **Design notes in the file** (`show/series/looks/storybook.shw:30-34`): "FLUFFY, the pet cloud on a string: 'a
  crayon cloud, two dot eyes', heart eyes when the fireworks go up (EXPR_LOVE draws the engine's heart eyes). The
  round, legless slime body is the catalogue's cloud; white so the crayon lerp turns it to chalk pastel."

#### The cloud lady and the crowned shadow (`cloud_lady`, `crowned_shadow`)

<<char_cloud_lady>>

<<char_crowned_shadow>>
* **Design notes in the file** (`show/series/looks/cast.shw:174-176`): "'a cloud-shaped lady with glowing eyes, a
  crowned silhouette behind her'. Drawn only as silhouettes ... under PAL_SEPIA: outline and eyes count."

#### The Puff Demon and the Big Puff (`puff_demon`, `big_puff`)

<<char_puff_demon>>

<<char_big_puff>>
* **Design notes in the file** (`show/series/looks/cast.shw:196-197`): "PUFF DEMON (actor.h THING_PUFF_DEMON): a
  floating cacoblob puff, one big eye, fangs, hellfire red. big_puff is the same look drawn at px=3."

#### Grumbleguts (`grumbleguts`), not seen in 101

<<char_grumbleguts>>
* The game also has his hand-built figure (section 1.9).

### 3.4 Every character tagged as a child

In `show/series/cast.shw`, age `child` with tag `KID`: <<kid_chars>>.

Looks with `age=child` in the look files: <<kid_looks>>.

In the roster, the trait KID marks 50 citizens (section 2.2). The show's series bible names these children and
teens for hard limit 3 (`docs/show/SERIES_OVERVIEW.md:64`): "Pip; the young cherub and the young imp in the
storybook flashbacks; Miss Lulla's daycare kids; Bolt, Pokefork, Wisp, Tantrum, Wobbles, Homework; every KID- or
TEEN-flagged citizen". In the roster these are Bolt 597 (KID), Pokefork 540 (KID), Wisp 563 (KID), Tantrum 530 (KID),
Wobbles 127 (KID) and Homework 40 (TEEN).

The storybook crowd children (`show/series/looks/storybook.shw:42-79`):

<<storybook_kids>>

What the cast data enforces for a child (`show/tools/showtk/art/cast/lookdata.py:544-550`, `640-673`):

* `age=child` needs `tags=KID`, and the tag needs the age.
* A child is never in state possessed, ghost or dead: "a child is never %s (canon; hard limit 3)".
* A child's look must pass `kid_problems()`: height at most 4; body TINY, ROUND or AVERAGE; no facial hair; no
  top from CROP_TOP, TANK, LEATHER_JACKET, NURSE, MAID, PRIEST, SUIT, LAB_COAT, ARMOR, PLATE_ARMOR, HAZMAT; no HEELS
  or PLATFORM shoes; no mouth LIPSTICK, TONGUE, DROOL, SHARK; no marking EYELINER, TEARS, SKULL_PAINT, PENTAGRAM,
  TRIBAL; no cheek BEAUTY_MARK, TEAR_TATTOO, SCAR; no accessory CHAINS, GAS_MASK, SKULL_NECKLACE, NOSE_RING,
  EARRINGS; no aura FLAMES, FLIES, HEARTS, SMOKE, GLITCH; no eyes LASHES, DEMON_SLIT, VOID, HOLLOW, X, GLOW.
  "It is an error, never a waiver."
* An adult crowd set holds no KID or TEEN citizen. A child crowd set holds only children who pass the check
  (`lookdata.py:579-600`).
* A KID's model sheet never draws the possessed, ghost or dead states (`show/DECISIONS.md:52-53`).
* Pip's cast note (`show/series/cast.shw:41`): "hard limit 3: filter on, no innuendo, no gore, never in reach of the
  possessed; ears lag 2 f, Mr. Flops 3 f".

### 3.4b The rest of the Season 1 cast

The series bible lists the Season 1 cast with pronouns and species (`docs/show/SERIES_OVERVIEW.md`, Appendix B).
Most of them are not in episode 101, but they are roster citizens, so a crowd must not double them when they are
on stage. Their roster records (species, stage, job, fur and outfit from `roster.json`):

<<season1>>

Where the bible and the roster disagree on a pronoun: <<season1_odd>>. Species disagree for the Mayor ("Cherub",
roster TURKEY) and Bonejangles ("Skeleton", roster ANIMATRONIC): section 5, rows D5 and D9. Lord Vapula, Kevin and
GURGLE have no roster number in the list (Lord Vapula is roster 999 in the game, section 1.9).

### 3.5 How a crowd is cast

`show/series/looks/crowds.shw:3-16` states the rules.

* A crowd draws K unique looks, K at most 48, many times at different positions and flips. A `kset` names those K looks.
* Members are roster citizens (`roster:N`), show looks (`look:id`), or seeds for the game's random generator
  (`gen=a..b`).
* "Every kset declares its age (STD-AGE); an adult kset holds no KID or TEEN citizen, a child kset only kids who
  pass the kid-look check (hard limit 3)."
* "The named cast (Mayor, Nana, Pip, Fuzz, Bonejangles, Bloom, Steamy, Kevin, Hattie, Lulla, Mascotty, Grampy, Rivet,
  Sunny) is never in a kset: a crowd never doubles a character who is also on stage."

Checked: the named cast's roster ids are <<named_ids>>. Named ids found in a kset: <<named_in_kset>>.
The six roster ksets use <<crowd_ids_n>> different citizens out of 1000.

<<ksets>>

**Where crowds are placed, 1: the sets.** A set can carry ambient crowd layers. All of them use a kset of roster
citizens: <<amb_counts>> (<<amb_by_kset>>).

<<amb_crowds>>

**Where crowds are placed, 2: the shots.** `show/ep101/shots/*.shw` holds 44 crowd statements: <<crowd_stmt_counts>>.

* `kset`: real roster citizens, as above.
* `randomize`: looks from the game's random generator, made at shot prep
  (`docs/show/SHOW_ENGINE_SPEC.md:271`, `1580`). Nobody chose them. Four of these also say `who=giggle_adults`,
  which is a kset name; the compiler only accepts a cast character there (`show/tools/showtk/emit.py:676-687`).
* `one_look`: one cast look drawn n times (the Puff Demons).
* `cast`: named characters standing as a group.

So the big festival crowds that the shots add in Acts One to Four are not the roster. Three ksets are used only by a
set layer and by no shot statement: <<ksets_shot_only_unused>>. Ksets used nowhere: <<ksets_unused>>.

The daycare is the case to look at. The set `lulla_tent` has a layer of five vetted roster children
(`show/series/sets/fair.shw:79`, `kset=lulla_kids n=5`). The shot then adds its own eleven with
`crowd kids gen=randomize seed=1701 n=11 age=child tags=KID` (`show/ep101/shots/a1.shw:268`), not with
`kset:lulla_kids`. The random generator makes adult-sized looks (height 3..12, any top,
`core/src/resident.c:378`, `602`), so those eleven are not vetted by the kid-look check the way `lulla_kids` is. The show host makes such a crowd with
`resident_default()` and `resident_randomize_look()` and applies no age rule (`show/engine/show_host.c:393-396`).

<<crowd_stmts>>

The series bible says the crowds should come from the roster: "The roster is the casting bench. Every one-beat
name pill in the show is a real roster citizen with a model sheet already rendered ... Players spot their favourite
resident in a crowd shot" (`docs/show/SERIES_OVERVIEW.md:733`). And the show never uses player-made citizens:
"the show casts only from the authored roster" (`docs/show/SERIES_OVERVIEW.md:737`).

The pilot proof's own crowd is simpler still (`pilot_proof/scenes/title_kit.h:233-239`, read on 2026-12-02 while
others were editing it): `crowd()` draws n copies of `sk_citizen(seed + i)` or, for the far side, `sk_shade(seed + i)`.
`sk_citizen()` (`pilot_proof/rig.c:1193-1212`) picks one of six kinds (bear, bunny, cat, bear, frog, bunny), one of eight furs
(HONEY, ROSE, BONE, MINT, PEACH, LAVENDER, CARAMEL, SKY), one of eight outfit colours and one of six extras (none,
bow, scarf, cap, none, jacket). A newer part of the same function adds six builds, four head sizes, a party hat, a
flower, a beret or a tuft, and spots, a mask or a bib. `sk_shade()` (`pilot_proof/rig.c:1213-1216`) is a jet silhouette, an imp three times in four,
else a bear. The rig's nine kinds are bunny, bear, ghoul, sheep, frog, plush, mascot, cat and imp
(`pilot_proof/rig.h:85`). It has no fox, pup, mouse, raccoon, owl, human, cherub, skeleton, slime, hellhound,
cacoblob, batling, robot, ghost, mummy or mothkin, no life stage, and no body type.

---

## 4. Design intent in the show's prose

Sources: `docs/show/SERIES_OVERVIEW.md` (Appendix B, lines 810-858, and section 2), `docs/show/PILOT_TREATMENT.md`
(section 5, lines 166-241), `docs/show/ep101/VOICE_BIBLE.md`, `docs/show/GAG_BIBLE.md` (squash by character, lines
236-250; Mascotty, lines 597-609), `docs/show/ep101/PILOT_SCRIPT_v2.md` (cast list, lines 23-52).

**Sunny.** They/them in every show document; an adult, "a young adult in their first home"
(`PILOT_TREATMENT.md:172-173`). Silent: "Sunny acts with ears, eyes, posture and timing, and is the only character
in town who can stand perfectly still on purpose. The animation reference is a physical comedian with a dancer's
control" (`PILOT_TREATMENT.md:175`). "No lines, no breaths, no efforts" (`PILOT_SCRIPT_v2.md:46`). Props: "one
suitcase" that stays packed. Signature beats: "stands perfectly still in front of Mascotty"; "opens their mouth over
8 f, nothing comes, closes it over 13 f" (`VOICE_BIBLE.md:175`). Motion: "Plush, up to 34%; the ears lag 2 frames
behind the head" (`GAG_BIBLE.md:239`). Must never change: Sunny is never seen hurt (`SERIES_OVERVIEW.md:73`); Sunny's
silence is never a yes (`PILOT_TREATMENT.md:176`).

**The pet.** It; "a Doomogachi, a Mingle egg that is half plush and half brimstone, and the only creature that
belongs to both sides" (`PILOT_TREATMENT.md:179`). It hatches in the episode and "has horn nubs by morning". Its
name is never said or shown. The voice is the raw GBA beep. Motion: "34% for the plush body; the horns stay rigid
(hell); the LCD face never squashes" (`GAG_BIBLE.md:240`). It "curls up in half an eggshell on the sill, facing
the Wall" (`PILOT_TREATMENT.md:160`). Must never change: "the pet is never harmed" (`SERIES_OVERVIEW.md:73`).

**Mayor Giggs.** He; forties; "The town's showman and its chief non-looker" (`PILOT_TREATMENT.md:184`). The prose
has two designs. The older one: "a round cherub in his forties with busy little wings, a top hat on a pompadour, a
handlebar moustache and a bow tie" (`PILOT_TREATMENT.md:184`, `VOICE_BIBLE.md:48`). The newer one: "a round, fussy
TURKEY with a fanned tail and flapping wings, a too-tall top hat on a pompadour, a handlebar moustache and a bow
tie, with Mad Hatter energy" (`PILOT_SCRIPT_v2.md:29`). The look data is a third: lanky, no wings, no pompadour
(section 3.2). Fixed points in every version: the top hat, the bow tie, "Hee. Hee.", theatrical panic, the JUDGE
rosette and the clipboard. Motion: the cast line says "wattle, snood, tufts and tail fan wobble ... hat lags 2 f on
takes; FREEZE stops them; no halo, no wings" (`show/series/cast.shw:36`); the gag bible still says "the wings flap on
their own cycle; the halo never squashes, it lags 2 frames" (`GAG_BIBLE.md:241`).

**Nana Puddin.** She; about 70, an elder (`VOICE_BIBLE.md:61`). "the sheepkin head baker. She calls everyone 'sweet
pea', bakes two of everything out of habit, and hides things in food" (`PILOT_TREATMENT.md:189`). "all wool and
flour, wipes her paws on her apron". Signature: one silent look at the Mayor for exactly eight frames. Motion:
"30%, recovering slowly over 3 frames (wool absorbs)" (`GAG_BIBLE.md:242`).

**Pip.** They; a child, voiced by an adult. "the tiniest bunnykin in town, on Junior Festival Patrol, with Mr. Flops
under one arm (one floppy ear, one not-floppy, a stitched smile)" (`PILOT_TREATMENT.md:194`). "Friendship and courage
only, always" (`PILOT_TREATMENT.md:195`). Motion: "The floppiest: 34%, ears lag 2 frames, Mr. Flops lags 3"
(`GAG_BIBLE.md:243`). Must never change: Pip is a child in every scene; "A kid's big moment is courage"
(`SERIES_OVERVIEW.md:76`); the safety staging at the firework: "The kid stands three steps back, then one more for
Mr. Flops" (`PILOT_TREATMENT.md:121`).

**Father Fuzz.** He; forties; "the plushie bear priest of St. Cuddles, 'stuffed with love and a little bit of
buckwheat', who believes nothing is unhuggable" (`PILOT_TREATMENT.md:199`). Signature pose: arms wide,
"THE POWER OF CUDDLES COMPELS YOU!", with no wink. Motion: "34%; a hug squashes the person being hugged, not Fuzz"
(`GAG_BIBLE.md:244`). Must never change: "Father Fuzz's rite is a hymn, holy water and a name, shown with affection
and never mocked" (`SERIES_OVERVIEW.md:80`).

**Bonejangles.** He; fifties; "Hillvile's skeleton xylophone teacher, who plays his own ribs and says 'Clack
clack!'" (`PILOT_TREATMENT.md:206`). Possessed: "stillness, red eye sockets, a doubled 'we' voice running 267 ms
late, and ears twitching too fast" (`SERIES_OVERVIEW.md:80`); "ribs glow purple" (`show/series/cast.shw:46`).
Motion: "Hardware, 18%; the ribs clack on impact" (`GAG_BIBLE.md:245`); a possessed host is 0% squash.
Must never change: "the host always comes home whole".

**Clinker.** She; forties or fifties; "a Hellvile gate labourer who writes poems in chalk and rates everyone
else's" (`PILOT_TREATMENT.md:212`). Heard, never seen in 101. On screen she is only "it" or "something".

**Dr. Bloom.** She; thirties or forties; "Ghoul doctor in pastel scrubs" (`PILOT_TREATMENT.md:225`); "with cold hands
and a dry wit"; "Hellvile-born and hiding it" (`VOICE_BIBLE.md:123`). Her roster record has no HELLBORN flag.

**Steamy.** She; thirties; "Frogling bath-house keeper", "in a steam-damp apron". "Knows every duck by name, except
one." Motion: "30% with `TW_JELLY`" (`GAG_BIBLE.md:246`).

**Kevin.** He; thirties; "A citizen with three eyes"; "Only the third blinks" (`PILOT_TREATMENT.md:227`). Runs face
painting. "Flat and friendly."

**Hattie Haha.** She; thirties or forties; "Plushie comedian" on a crate in a tent. "a stand-up's timing".

**Miss Lulla.** She; thirties; "Daycare sheepkin who can nap any baby in under a minute" (`PILOT_TREATMENT.md:229`).
Her kids are KID and stay in the background.

**Mascotty.** She; an adult whose identity is secret. "The town mascot in a giant bunny head, perfectly still in a
crowd that bobs" (`PILOT_TREATMENT.md:230`). Rules (`GAG_BIBLE.md:597-609`): "no breath, no blink, no clock, ever,
and no squash"; "lit by a cool light from nowhere"; "she waves, very slowly (6-frame phases), only to someone who
has stood still"; "she thumps 3-then-1 back at the Wall"; "she is never menacing to a kid: she is a mystery, not a
threat"; "at most one Mascotty beat per act"; "She never takes the head off".

**Grampy Bean.** He; a human elder (`SERIES_OVERVIEW.md:835`). Main title and crowd only, no lines. His tomatoes and
"Sunny... Sonny... Bunny... Toaster" belong to episode 103.

**Rivet.** She; an imp, adult. Felt, not seen: "a welding mask and a signature" (`PILOT_SCRIPT_v2.md:52`).
Unseen until episode 108.

**Grumbleguts and GURGLE.** He and it; an imp, adult; "the Keeper of the Sealed Gate on its Hellvile side"
(`PILOT_TREATMENT.md:217`). **Not seen in 101**: "a big round rear silhouette that presses against the gate's shut
grille and bounces once in the main title's chorus", then sounds after the credits (`PILOT_TREATMENT.md:218`).
"No innuendo in this episode." His design, for 102 and later: "The look is the game's: harness, spiked collar,
studs, chains, the riding crop, the gate key ... and a smooth front" (`SERIES_OVERVIEW.md:77`). Motion: "He bounces"
(`GAG_BIBLE.md:232`). With a child in the scene he "is only the grumpy uncle" (`SERIES_OVERVIEW.md:76`).

**The storybook children.** "from behind, no face" (the young cherub) and "two small horned hands (no face)" (the
young imp). "Every child here is age=child (hard limit 3): the filter stays on, no gore and no innuendo in any
scene they are in" (`show/series/looks/storybook.shw:9-11`).

**Crowds.** "Crowds ripple, never switch" with a 0 to 3 frame stagger by citizen id (`GAG_BIBLE.md:175`). Hillvile
critter-folk are plush, up to 34% squash. For Hellvile citizens: "Their hell parts never wobble; their soft parts
(cheeks, bellies, tails) squash like plush" (`GAG_BIBLE.md:248`). In 101 the far side is seen as silhouettes only.

**Standards that bind every design** (`docs/show/SERIES_OVERVIEW.md:60-65`): nothing explicit; adults and consent;
"Children are never in it" (never in sexual or suggestive scenes or dialogue, never the subject of graphic gore; the
filter stays on with a child in frame); no real-world hate content. "a cute citizen is never gored"
(`SERIES_OVERVIEW.md:73`). "No child is ever possessed or touched by the fog (canon)" (`SERIES_OVERVIEW.md:76`).

---

## 5. Where sources disagree

| # | subject | source A | source B | what is true in the data today |
|---|---|---|---|---|
| D1 | Sunny's pronoun | they: `show/series/looks/cast.shw:17`, `SERIES_OVERVIEW.md:816`, `PILOT_TREATMENT.md:172` | she: `core/include/doomo/playas.h:48`, `core/src/hero.c:78`, `OWNER_DECISIONS.md:42`, `:60` ("Sunny: female; show stays as is.") | the game's preset is `PRONOUN_SHE`; the show keeps they |
| D2 | Sunny's look | show look: HONEY fur, MOCHI head, ROUND TEAL eyes, MESSY hair, MINT hoodie, NAVY pants, WHITE sneakers (`looks/cast.shw:22-32`) | game preset: SILVER fur, PEAR body, HEART head, SLEEPY ROSE eyes, CURLY HONEY hair, TANGERINE dress, CHOCOLATE sandals (seed 0x5A44) | both exist; they share only the species, ears and tail |
| D3 | Sunny in the pilot proof | `sk_sunny()` (`pilot_proof/rig.c:1184`): bunny, BONE fur, SKY outfit, ROSE accent, a jacket, a head tuft, a SKY iris (read 2026-12-02 at head `648f1505`; others edit the file) | the two above | a third design |
| D4 | The Mayor's species in data | `look mayor base=SPECIES_OWLKIN` + turkey signature, `skin=PAINT_PEACH`, `hair=HAIR_BALD`, `hair_color=PAINT_SILVER`, `facial_hair=FHAIR_WIZARD`, hat band `pattern_color=PAINT_GRAPE` (`looks/cast.shw:56-67`) | roster 0: `species=TURKEY`, `skin=SKIN_PEACH` (the natural tone, a different colour), `hair=WILD`, `hair_color=WHITE`, `facial_hair=NONE`, band `pattern_color=MAGENTA` (`hillvile_000.txt:28-35`) | the game's renderer draws A as an owl with a beard and B as the turkey |
| D5 | The Mayor in prose | "a round cherub ... busy little wings ... pompadour ... handlebar moustache" (`PILOT_TREATMENT.md:184`, `VOICE_BIBLE.md:48`); "Cherub" (`SERIES_OVERVIEW.md:818`); "The Mayor is a cherub" (`SHOW_ENGINE_SPEC.md:892`) | "a round, fussy TURKEY with a fanned tail and flapping wings ... pompadour ... handlebar moustache" (`PILOT_SCRIPT_v2.md:29`) | the look and the roster: `body=LANKY`, no wings, no halo, no moustache |
| D6 | The Mayor's hat | band grape, "no card ... locked variant 1" (`looks/cast.shw:40-41`) | band magenta (`docs/PORTRAIT.md:128`, roster 0); "card '18'" (`show/DECISIONS.md:261`); the creator's turkey preset uses grape because "the Mayor's magenta band is a wedding unlock" (`creator_data.c:655-663`) | roster 0 has magenta; the pilot proof also draws magenta (`pilot_proof/mayor.c:74-76`) |
| D7 | The Mayor's motion | "the wings flap on their own cycle; the halo never squashes" (`GAG_BIBLE.md:241`) | "wattle, snood, tufts and tail fan wobble ... no halo, no wings" (`show/series/cast.shw:36`) | the turkey has no wings and no halo |
| D8 | Young Giggs | "the young cherub", "a nine-year-old cherub" (`show/series/cast.shw:74-75`, `storybook.shw:13`, `SERIES_OVERVIEW.md:41`) | `look young_giggs base=roster:0`, and roster 0 is a turkey | the look resolves to a turkey child |
| D9 | Bonejangles' species | "Skeleton" (`SERIES_OVERVIEW.md:821`), "skeleton xylophone teacher" (`PILOT_TREATMENT.md:206`), "TOP_NONE on a skeleton draws the ribs" (`looks/cast.shw:92`) | roster 5: `species=ANIMATRONIC` (`hillvile_000.txt:138`) | a skull-faced animatronic with xylophone ribs; his job text still says "Skeleton xylophone teacher" |
| D10 | Mr. Flops | "Mr. Flops = ACC_TEDDY in white" (`show/DECISIONS.md:22-24`) | a prop bunny, `accessory=ACC_NONE` (`show/DECISIONS.md:223`, `looks/cast.shw:78-83`) | the prop; the later entry wins |
| D11 | Nana's age | `age=adult` (`show/series/cast.shw:37`); the show draws white hair | trait ELDER (`hillvile_000.txt:48`); "about 70 (ELDER)" (`VOICE_BIBLE.md:61`) | the show format has no elder age; the game draws silver hair |
| D12 | The pet | a pink slime with a cat mouth (`looks/cast.shw:191-195`) | Mochiblob: an LCD drop with dot eyes and a smile (`pet_gfx.c:36`); "half plush and half brimstone", an "LCD face" (`PILOT_TREATMENT.md:179`, `GAG_BIBLE.md:240`) | the pilot proof draws a mint hatchling wearing its shell cap (`rig_pet_draw`, `pilot_proof/rig.c:1225-1237`) |
| D13 | The Puff Demon's colour | "hellfire red", `skin=PAINT_CHERRY` (`looks/cast.shw:196-201`) | "floating bubblegum caco" (`docs/ART.md:236`) | two colours |
| D14 | Kevin | a bald human, tan, three eyes (`looks/cast.shw:121-131`) | `sk_kevin()` (`pilot_proof/rig.c:1191`): a cat with honey fur, whiskers, tabby stripes and a third eye | the show look says why human: ears and hair hide a forehead eye |
| D15 | Nana's horns | roster 1: `horns=NONE` | `sk_nana()` (`pilot_proof/rig.c:1188`) has `RX_HORNS` | no horns in the game |
| D16 | Bolt's pronoun | xe (`SERIES_OVERVIEW.md:846`, `PILOT_TREATMENT.md:241`) | THEY (roster 597) | the roster |
| D17 | Dr. Bloom | "Hellvile-born and hiding it" (`VOICE_BIBLE.md:123`) | roster 111 has no HELLBORN flag | a story secret, not in the data |
| D18 | Catalog size | "35 slots, 433 parts (364 live ...)" (`docs/CREATOR.md:258`); "26 species, 10 bodies, 12 heads, 24 eyes ..." (`docs/PORTRAIT.md:29-32`) | 38 slots, 792 parts, 774 live (the catalog files and the built game) | the docs give the classic counts |
| D19 | Who is a "critter" | the painter: nine cuddly species plus hellhound and batling (`portrait_head.c:76-87`) | the roster builder: the nine plus frogling and mothkin (`roster_build.py:56-57`) | two lists for two uses |
| D20 | The daycare crowd | "the daycare kids are 11 roster kids who pass the kid-look check" (`show/DECISIONS.md:40-42`, `crowds.shw:44-50`) | `crowd kids gen=randomize seed=1701 n=11 age=child tags=KID` (`show/ep101/shots/a1.shw:268`) | the shot's eleven are random looks; `kset lulla_kids` is used only by the set's layer of five (`show/series/sets/fair.shw:79`) |
| D21 | Steamy's pronoun | she (`SERIES_OVERVIEW.md:820`, roster 2, `PILOT_TREATMENT.md:226`) | "Steamy    a folded towel on his head" (the cast comment in `pilot_proof/rig.c:1180`) | she |
| D22 | The pilot rig's colours | the show looks and the roster (section 3, "The cast at a glance") | `pilot_proof/rig.c:1184-1192`: Pip in SKY (show: hi-vis TANGERINE overalls and cap); Bloom in BUBBLEGUM scrubs with a bun (show: LAVENDER scrubs, a ROSE bob); Steamy LIME with a CYAN outfit and a towel (game: TEAL frogling, show: SKY apron, LEMON bucket hat); Hattie ROSE with a GRAPE outfit (game: a SKY plushie in a SKY suit and a CHERRY beret); Nana in a LAVENDER knit (show: PEACH apron dress); Mascotty WHITE and SKY (show: PEACH, ROSE overalls, COBALT eyes; the look file says "Mascotty (pink)", `looks/cast.shw:20`); Fuzz in CHARCOAL (game: JET cassock) | the rig is a third design for most of the named cast |
| D23 | The trailer's cast | `trailer/tk_chibi.c:554-562`: the Mayor "a cherub sheep with a halo and tiny angel wings", Nana "a bunny granny baker", Pip "a tiny mouse kid", Rivet "a scrappy red imp-raccoon welder" | the roster: a turkey, a sheepkin, a bunnykin, an imp | the trailer predates the canon; its README: "the staging, characters and jokes are made for the trailer" (`trailer/README.md:10`) |
| D24 | Where the sequel lives | "The sequel remains on its own development branch" (`docs/FIRST_GAME_INTEGRATION_20261128.md:16`) | `origin/design/boreagotchi-time-universe-hoof-20261128` is an ancestor of this branch's head; the sequel's code is in `sequel/` here | both: it was built on its branch and is now merged here |

---

## 6. What was written, and how it was checked

| file | what |
|---|---|
| `show/build/cast_models/01_look_model.md` | this report |
| `show/build/cast_models/roster.json` | the 1000 citizens, one row each |
| `show/build/cast_models/roster_census.json` | every count used in section 2, plus more lists |
| `show/build/cast_models/cast_looks.json` | every show character, look and crowd set, resolved field by field, with the 48 bytes as hex; the game's hero presets |
| `show/build/cast_models/look_catalog.json`, `look_catalog.md` | every part list and value |
| `show/build/cast_models/sheets_01_named_cast/*.png` | the six reference sheets |
| `show/build/cast_models/build/look_model/sheets/*.png`, `sheets2/*.png` | one sheet per character or look from `castdump render`, at 3x (58 files) and at 2x (57 files); the sheets above are made from the 2x set |
| `show/build/cast_models/tools/roster_parse.py` | the roster parser and census (ties now sorted by name, so two runs give the same file) |
| `show/build/cast_models/tools/check_game_bytes.py` | compares `roster.json` with the built game's own records (`castdump roster`) |
| `show/build/cast_models/tools/catalog_dump.py` | the part catalog reader |
| `show/build/cast_models/tools/cast_decode.py` | the show cast decoder |
| `show/build/cast_models/tools/castdump.c` | a host tool linked with the game's core: hero presets, live counts, pictures |
| `show/build/cast_models/tools/sheet_compose.py` | puts the pictures on labelled sheets |
| `show/build/cast_models/tools/report_build.py`, `look_model_01.tpl` | builds this report from the data |
| `show/build/cast_models/build/look_model/ep101_crowds.json`, `set_amb_crowds.json` | the 44 crowd statements of the staged shots; the 14 crowd layers of the sets |

Checks.

* `roster_parse.py --check`: every look value, name, job, bio and stage of all 1000 citizens equals what
  `tools/roster_build.py` loads. 0 mismatches.
* `castdump live`: the live count of every gene list equals the count in the catalog files.
* `castdump roster 0 .. 999`: the 48 look bytes, the name, the life stage, the job and the bio that the built game
  returns for every one of the 1000 citizens equal the parsed table. 0 mismatches. Run again on the second pass with
  `tools/check_game_bytes.py`: "1000 citizens, 0 with a difference". The `castdump` binary was built from the core at
  `62307067`; the core has not changed since.
* The kid-look check in `roster_parse.py` gives the same pass or fail as the show's `kid_problems()` for all 50
  children.
* `cast_decode.py`: 34 looks, 26 characters, 8 crowd sets, 0 resolver errors, once the field-order pattern is fixed
  in memory.
* The pictures were looked at. They show what the tables say.
* `roster_parse.py` run twice with different hash seeds: the same `roster.json` and `roster_census.json` byte for
  byte. `report_build.py` rebuilt the first pass's report byte for byte before anything was changed.

How this report was made. A first pass was stopped by a usage limit after it had written every file above. The
second pass (this one) checked that work and kept it: the parsed roster (identical when parsed again), the census
(the same counts; only the order of ties changed), the decoded cast, the catalog, the sheets and the report's
text. It re-read the sources it quotes, ran the checks again, and added: the life-stage height note (2.3), the
per-port table and the trailer's cast (1.13), "The cast at a glance" (section 3), the Season 1 cast (3.4b), rows
D22 to D24, and line numbers for the pilot rig.

Not done in this part.

* The ports were surveyed only for the character model (section 1.13): which painters each port uses and what it
  adds. Speed, memory and the screens themselves are other parts' work.
* The show's own patched engine was not built, so the Mayor's show part set (`show_parts.c`) was not rendered.
* `pilot_proof/` was read while other agents were editing it. Lines quoted from it are as of head `648f1505`
  (2026-12-02) and may move.
* The trailer (`trailer/`) was read, not rendered.
