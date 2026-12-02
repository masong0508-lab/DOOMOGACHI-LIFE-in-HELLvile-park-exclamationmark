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

## Contents (line numbers in this file)

* line 64: 0. The short version
* line 116: 1. The data model
  * line 118: 1.1 Where it is defined
  * line 137: 1.2 One character = these fields
  * line 228: 1.3 The 26 species
  * line 280: 1.4 Every list and every value
  * line 455: 1.5 The eleven build sliders
  * line 476: 1.6 Colour
  * line 554: 1.7 Life stages
  * line 583: 1.8 Body types
  * line 612: 1.9 The pictures the game can make of one look
  * line 644: 1.10 The good side and the Hellvile side
  * line 695: 1.11 The pet's forms
  * line 728: 1.12 The game's own protagonists
  * line 749: 1.13 Where the model lives on each port and game
* line 791: 2. The 1000 citizens
  * line 803: 2.1 Species by district
  * line 844: 2.2 Life stage by district
  * line 905: 2.3 Bodies and heights
  * line 942: 2.4 Fur and skin
  * line 973: 2.5 Hair
  * line 1000: 2.6 Faces
  * line 1012: 2.7 Outfits
  * line 1070: 2.8 Hats and accessories
  * line 1126: 2.9 Horns, tails, wings, halos, auras
  * line 1134: 2.10 Pronouns, traits, flags, ties
  * line 1148: 2.11 Jobs worth showing in a crowd
* line 1195: 3. The show's cast data
  * line 1250: 3.1 The lead and the pet
  * line 1279: 3.2 The speaking roles
  * line 1448: 3.3 The silent, the background and the inserts
  * line 1581: 3.4 Every character tagged as a child
  * line 1626: 3.4b The rest of the Season 1 cast
  * line 1678: 3.5 How a crowd is cast
* line 1947: 4. Design intent in the show's prose
* line 2053: 5. Where sources disagree
* line 2084: 6. What was written, and how it was checked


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
     (14 layers, 101 members in `show/series/sets/*.shw`). The shots' own crowd statements mostly ask for random looks:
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

| slot (creator row) | stored in | bits | live | hidden | test | catalog file |
|---|---|--:|--:|--:|--:|---|
| Species (`species`) | the hot `species` byte | - | 26 | 0 | 0 | `core/data/parts/catalog/species.txt` |
| Body type (`body`) | gene `body` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/body.txt` |
| Fur patterns (`fur_pattern`) | gene `fur_pattern` | 5 | 25 | 0 | 0 | `core/data/parts/catalog/fur_pattern.txt` |
| Head shape (`head`) | gene `head_shape` | 5 | 24 | 0 | 1 | `core/data/parts/catalog/head.txt` |
| Eyes (`eyes`) | gene `eye_style` | 6 | 48 | 0 | 1 | `core/data/parts/catalog/eyes.txt` |
| Pupils (`pupil`) | gene `pupil` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/pupil.txt` |
| Eye whites (`sclera`) | gene `sclera` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/sclera.txt` |
| Lashes (`lash`) | look pool `DF_LASH` | - | 4 | 0 | 0 | `core/data/parts/catalog/lash.txt` |
| Eyelids (`lid`) | look pool `DF_LID` | - | 4 | 0 | 0 | `core/data/parts/catalog/lid.txt` |
| Eyeliner (`liner`) | look pool `DF_LINER` | - | 4 | 0 | 0 | `core/data/parts/catalog/liner.txt` |
| Eye bags (`bags`) | look pool `DF_BAGS` | - | 1 | 3 | 0 | `core/data/parts/catalog/bags.txt` |
| Brows (`brows`) | gene `brow_style` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/brows.txt` |
| Nose (`nose`) | gene `nose_style` | 5 | 24 | 0 | 0 | `core/data/parts/catalog/nose.txt` |
| Mouth (`mouth`) | gene `mouth_style` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/mouth.txt` |
| Ears (`ears`) | gene `ears` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/ears.txt` |
| Ear fold (`ear_fold`) | gene `ear_fold` | 3 | 8 | 0 | 0 | `core/data/parts/catalog/ear_fold.txt` |
| Blush (`blush`) | gene `blush_style` | 4 | 16 | 0 | 1 | `core/data/parts/catalog/blush.txt` |
| Freckles (`freckle`) | look pool `DF_FRECKLE` | - | 1 | 3 | 0 | `core/data/parts/catalog/freckle.txt` |
| Moles (`mole`) | look pool `DF_MOLE` | - | 1 | 3 | 0 | `core/data/parts/catalog/mole.txt` |
| Scars (`scar`) | look pool `DF_SCAR2` | - | 1 | 3 | 0 | `core/data/parts/catalog/scar.txt` |
| Hair (`hair`) | gene `hair_style` | 6 | 64 | 0 | 0 | `core/data/parts/catalog/hair.txt` |
| Facial hair (`beard`) | gene `facial_hair` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/beard.txt` |
| Horns (`horns`) | gene `horns` | 5 | 26 | 0 | 0 | `core/data/parts/catalog/horns.txt` |
| Tail (`tail`) | gene `tail` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/tail.txt` |
| Wings (`wings`) | gene `wings` | 5 | 24 | 0 | 0 | `core/data/parts/catalog/wings.txt` |
| Halo (`halo`) | gene `halo` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/halo.txt` |
| Markings (`marking`) | gene `marking` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/marking.txt` |
| Aura (`aura`) | gene `aura` | 5 | 24 | 0 | 0 | `core/data/parts/catalog/aura.txt` |
| Top (`top`) | gene `top` | 6 | 49 | 0 | 0 | `core/data/parts/catalog/top.txt` |
| Outer layer (`outer`) | gene `outer` | 5 | 32 | 0 | 0 | `core/data/parts/catalog/outer.txt` |
| Print (`print`) | gene `pattern` | 5 | 8 | 0 | 0 | `core/data/parts/catalog/print.txt` |
| Bottom (`bottom`) | gene `bottom` | 5 | 12 | 0 | 0 | `core/data/parts/catalog/bottom.txt` |
| Legwear (`legwear`) | gene `legwear` | 4 | 16 | 0 | 0 | `core/data/parts/catalog/legwear.txt` |
| Shoes (`shoes`) | gene `shoes` | 5 | 12 | 0 | 0 | `core/data/parts/catalog/shoes.txt` |
| Hat (`hat`) | gene `hat` | 6 | 36 | 0 | 0 | `core/data/parts/catalog/hat.txt` |
| Hood (`hood`) | look pool `DF_HOOD_HEAD` | - | 1 | 3 | 0 | `core/data/parts/catalog/hood.txt` |
| Glasses (`glasses`) | gene `glasses` | 5 | 5 | 0 | 0 | `core/data/parts/catalog/glasses.txt` |
| Accessory (`accessory`) | gene `accessory` | 5 | 22 | 0 | 0 | `core/data/parts/catalog/accessory.txt` |
| **total: 38 slots** | | | **774** | **15** | **3** | |

`docs/CREATOR.md:258` still says "35 slots, 433 parts (364 live, 66 hidden, 3 VM demos)". The catalog files hold
more now. The numbers above are the files' own.

The values. A `*` marks a value that is painted but hidden. `(test)` is a demo value.

**Species** (`core/data/parts/catalog/species.txt`):
0 Human, 1 Imp, 2 Cherub, 3 Ghoul, 4 Skeleton, 5 Slime, 6 Hellhound, 7 Cacoblob, 8 Batling, 9 Robot, 10 Plushie, 11 Ghost, 12 Mummy, 13 Mothkin, 14 Frogling, 15 Bunnykin, 16 Catfolk, 17 Foxkin, 18 Bearkin, 19 Pupkin, 20 Mousekin, 21 Sheepkin, 22 Raccoonkin, 23 Owlkin, 24 Turkey, 25 Animatronic.

**Body type** (`core/data/parts/catalog/body.txt`):
0 Average, 1 Round, 2 Lanky, 3 Stocky, 4 Tiny, 5 Hunched, 6 Buff, 7 Noodle, 8 Pear, 9 Top-Heavy, 10 Athletic, 11 Gangly, 12 Bean, 13 Brick, 14 Willowy, 15 Bobble.

**Fur patterns** (`core/data/parts/catalog/fur_pattern.txt`):
0 None, 1 Tabby Stripes, 2 Leopard Spots, 3 Cow Patches, 4 Dalmatian Dots, 5 Tiger Bands, 6 Bandit Mask, 7 Blaze, 8 Half and Half, 9 Freckle Dust, 10 Brindle, 11 Temple Patches, 12 Brow Star, 13 Heart Patch, 14 Speckles, 15 Zebra Bars, 16 Giraffe Tiles, 17 Eyebrow Dots, 18 Paw Print, 19 Harlequin, 20 Skunk Stripe, 21 Temple Swoops, 22 Camo Blobs, 23 Patch Eye, 24 Checkerboard.

**Head shape** (`core/data/parts/catalog/head.txt`):
0 Round, 1 Oval, 2 Square, 3 Heart, 4 Triangle, 5 Pear, 6 Bean, 7 Skull, 8 Star, 9 Blob, 10 Diamond, 11 Mochi, 12 Lemon, 13 Hexagon, 14 Cloud Head, 15 Acorn, 16 Bell Head, 17 Brick, 18 Teardrop, 19 Shield, 20 Whiskerface, 21 Pumpkin Head, 22 Capsule, 23 Ghost Sheet, 31 M1 Demo Tuft (test).

**Eyes** (`core/data/parts/catalog/eyes.txt`):
0 Dot, 1 Round, 2 Anime, 3 Sleepy, 4 Angry, 5 Happy Arc, 6 Cat, 7 Goat, 8 Spiral, 9 Star, 10 Heart, 11 X, 12 Button, 13 Void, 14 Lashes, 15 Droopy, 16 Wide, 17 Squint, 18 Sparkle, 19 Demon Slit, 20 Cross, 21 Hollow, 22 Glow, 23 Compound, 24 Bean, 25 Wide Oval, 26 Teardrop Eyes, 27 Half Moon, 28 Gem Eyes, 29 Dash, 30 Plus Eyes, 31 Smile Cups, 32 Ring Eyes, 33 Starburst, 34 Square Eyes, 35 Peak Eyes, 36 Dagger Eyes, 37 Crescent Eyes, 38 Comma Eyes, 39 Slot Eyes, 40 Chomp, 41 Twin Dots, 42 Lens Flare, 43 Sleepy Slit, 44 Heart Iris, 45 Flame Eyes, 46 Clover Eyes, 47 Bolt Eyes, 63 M1 Demo Eyes (test).

**Pupils** (`core/data/parts/catalog/pupil.txt`):
0 Normal, 1 Slit, 2 Pinpoint, 3 Wide, 4 Bar, 5 Heart Pupil, 6 Star Pupil, 7 Diamond Pupil, 8 Cross Pupil, 9 Ring Pupil, 10 Double Dot, 11 Crescent Pupil, 12 Keyhole, 13 Square Pupil, 14 Peak Pupil, 15 Drop Pupil, 16 Flower Pupil, 17 Hourglass, 18 Bow Tie Pupil, 19 Fat Slit, 20 Rect Bar, 21 Needle, 22 Stack, 23 Swirl Pupil, 24 Trio, 25 Teardrop Pupil, 26 X Pupil, 27 Slash, 28 Sparkle Pupil, 29 Wave Pupil, 30 Note Pupil, 31 Eclipse.

**Eye whites** (`core/data/parts/catalog/sclera.txt`):
0 Plain, 1 White, 2 Shaded, 3 Big Round, 4 Almond Whites, 5 Tall Oval, 6 Square Whites, 7 Diamond Whites, 8 Top Rim, 9 Lower Rim, 10 Double Ring, 11 Heart Whites, 12 Star Whites, 13 Dark Whites, 14 Bloom Whites, 15 Cat Whites.

**Lashes** (`core/data/parts/catalog/lash.txt`):
0 None, 1 Flicks, 2 Wing Lashes, 3 Lower Lashes.

**Eyelids** (`core/data/parts/catalog/lid.txt`):
0 None, 1 Heavy Droop, 2 Half-Lidded, 3 Double Crease.

**Eyeliner** (`core/data/parts/catalog/liner.txt`):
0 None, 1 Thin Liner, 2 Winged Liner, 3 Waterline.

**Eye bags** (`core/data/parts/catalog/bags.txt`):
0 None, 1 One Line*, 2 Two Lines*, 3 Smudged*.

**Brows** (`core/data/parts/catalog/brows.txt`):
0 None, 1 Thin, 2 Thick, 3 Angry, 4 Worried, 5 Unibrow, 6 Arched, 7 Bushy, 8 Dots, 9 Scarred, 10 Flat, 11 Raised, 12 Soft Arc, 13 Rise, 14 Fall, 15 Stub, 16 Long Line, 17 Double, 18 Wedge, 19 Zigzag, 20 Dashes, 21 Broken, 22 Block, 23 Swoop, 24 Curl, 25 Question, 26 Comb, 27 High Float, 28 Sprout, 29 Pips, 30 Crown Brows, 31 Bar and Dot.

**Nose** (`core/data/parts/catalog/nose.txt`):
0 None, 1 Dot, 2 Button, 3 Pointy, 4 Round, 5 Piggy, 6 Skull, 7 Hook, 8 Wide, 9 Long, 10 Kitty, 11 Clown, 12 Snub, 13 Beak, 14 Triangle Nose, 15 Heart Nose, 16 Two Dots, 17 Bulb, 18 Cone Nose, 19 Snout, 20 Cat Y, 21 Plaster Nose, 22 Wet Nose, 23 L Nose.

**Mouth** (`core/data/parts/catalog/mouth.txt`):
0 Smile, 1 Grin, 2 Flat, 3 Frown, 4 Open, 5 Kitty, 6 Teeth, 7 Shark, 8 Tongue, 9 Smirk, 10 Pout, 11 O, 12 Wavy, 13 Stitched, 14 Beak, 15 Fangy, 16 Drool, 17 Lipstick, 18 Big Grin, 19 Void, 20 Cat Mouth, 21 Zigzag, 22 Slash, 23 Dot Mouth, 24 Toothy Block, 25 Crooked, 26 Wail, 27 Gap Tooth, 28 Grille, 29 Fang Pair, 30 Wobble, 31 Zipper.

**Ears** (`core/data/parts/catalog/ears.txt`):
0 Normal, 1 None, 2 Pointy, 3 Elf, 4 Cat, 5 Dog, 6 Bat, 7 Fin, 8 Bunny, 9 Fox, 10 Bear, 11 Mouse, 12 Sheep, 13 Floppy Pup, 14 Owl Tufts, 15 Raccoon, 16 Disc Ears, 17 Hound Flaps, 18 Studs, 19 Dishes, 20 Leaf Ears, 21 Fin Pair, 22 Bolt Ears, 23 Heart Ears, 24 Cable Ears, 25 Fan Ears, 26 Jug Ears, 27 Goblin Droop, 28 Tuft Cat, 29 Ripples, 30 Clouds, 31 Horns Up.

**Ear fold** (`core/data/parts/catalog/ear_fold.txt`):
0 Upright, 1 Tip Fold, 2 Half Lop, 3 Full Lop, 4 Left Down, 5 Right Down, 6 Both Down, 7 Crumpled.

**Blush** (`core/data/parts/catalog/blush.txt`):
0 Round, 1 Slashes, 2 Wide Round, 3 Dots, 4 Low Bar, 5 Soft Oval, 6 Tall Oval, 7 Twin Bars, 8 Heart Cheek, 9 Twinkle Cheek, 10 Ring Cheek, 11 Trio Dots, 12 Smear, 13 Diamond Cheek, 14 Plus Cheek, 15 Flush, 31 M1 Demo Blush (test).

**Freckles** (`core/data/parts/catalog/freckle.txt`):
0 None, 1 Sparse Cheeks*, 2 Nose Band*, 3 Heavy*.

**Moles** (`core/data/parts/catalog/mole.txt`):
0 None, 1 By the Mouth*, 2 Under the Eye*, 3 Cheek*.

**Scars** (`core/data/parts/catalog/scar.txt`):
0 None, 1 Cheek Slash*, 2 Eye Scar*, 3 Nose Scar*.

**Hair** (`core/data/parts/catalog/hair.txt`):
0 Bald, 1 Buzz, 2 Short, 3 Spiky, 4 Mohawk, 5 Bob, 6 Long, 7 Ponytail, 8 Twintails, 9 Bun, 10 Afro, 11 Curly, 12 Mullet, 13 Emo Fringe, 14 Pompadour, 15 Braids, 16 Side Shave, 17 Wild, 18 Locs, 19 Pigtails, 20 Hime, 21 Wavy, 22 Bowl, 23 Liberty Spikes, 24 Slicked, 25 Messy, 26 Odango, 27 Drills, 28 Flame, 29 Tentacles, 30 Slime Drip, 31 Crown Braid, 32 Pixie, 33 Shag, 34 Space Buns, 35 Top Knot, 36 Braid Pair, 37 Curtains, 38 Beehive, 39 Bouffant, 40 Rattail, 41 Fauxhawk, 42 Undercut, 43 Bubble Pony, 44 Side Pony, 45 Half Up, 46 Victory Rolls, 47 Pageboy, 48 Flip, 49 Mop Top, 50 Cloud Puff, 51 Cat Tufts, 52 Icicle Spikes, 53 Waterfall, 54 Pom Tufts, 55 Bedhead, 56 Lampshade, 57 Spiral Curls, 58 Crescent Sweep, 59 Mini Mohawk Row, 60 Fringe Curtain, 61 Wisp Ponytail, 62 Long Droop, 63 Star Spikes.

**Facial hair** (`core/data/parts/catalog/beard.txt`):
0 None, 1 Stubble, 2 Mustache, 3 Goatee, 4 Full Beard, 5 Handlebar, 6 Mutton Chops, 7 Wizard, 8 Chin Puff, 9 Chinstrap, 10 Van Dyke, 11 Horseshoe, 12 Braided Beard, 13 Pencil Stache, 14 Sea Captain, 15 Cloud Beard.

**Horns** (`core/data/parts/catalog/horns.txt`):
0 None, 1 Nubs, 2 Ram, 3 Bull, 4 Devil, 5 Unicorn, 6 Antlers, 7 Goat, 8 Oni, 9 Spiral, 10 Broken, 11 Crown Spikes, 12 Antennae, 13 Tall Devil, 14 Many, 15 Halo Horns, 16 Candy Cane Hooks, 17 Stair Horns, 18 Trident Prongs, 19 Rhino Nub, 20 Bone Fork, 21 Flame Tips, 22 Leaf Sprouts, 23 Lollipop Swirls, 24 Crescent Moons, 25 Imp Tips.

**Tail** (`core/data/parts/catalog/tail.txt`):
0 None, 1 Devil, 2 Cat, 3 Fox, 4 Lizard, 5 Bunny, 6 Spiked, 7 Tentacle, 8 Skeletal, 9 Flame, 10 Bear Nub, 11 Waggy Pup, 12 Mouse, 13 Sheep Puff, 14 Ringed Raccoon, 15 Feather Fan, 16 Squirrel Plume, 17 Pig Curl, 18 Scorpion, 19 Spade Tail, 20 Zigzag Tail, 21 Pompom Rope, 22 Fish Fin, 23 Dino Plates, 24 Ghost Wisp, 25 Bow Tail, 26 Looped Tail, 27 Chain Tail, 28 Skunk Plume, 29 Candy Cane Tail, 30 Beaver Paddle, 31 Twin Tails.

**Wings** (`core/data/parts/catalog/wings.txt`):
0 None, 1 Bat, 2 Angel, 3 Butterfly, 4 Bone, 5 Fly, 6 Dragon, 7 Tiny Bat, 8 Mech, 9 Flame, 10 Cherub Mini, 11 Moth, 12 Raven, 13 Dragonfly, 14 Paper Wings, 15 Balloon Wings, 16 Leaf Wings, 17 Jet Fins, 18 Cloud Puffs, 19 Heart Wings, 20 Stained Glass, 21 Crystal Shards, 22 Ribbon Streamers, 23 Parasol Wings.

**Halo** (`core/data/parts/catalog/halo.txt`):
0 None, 1 Halo, 2 Broken Halo, 3 Flame Ring, 4 Stars, 5 Thorns, 6 Double Ring, 7 Heart Halo, 8 Square Halo, 9 Neon Glitch, 10 Flower Ring, 11 Saturn Ring, 12 Vinyl Record, 13 Candle Crown, 14 Cloud Wisp, 15 Orbit Ring.

**Markings** (`core/data/parts/catalog/marking.txt`):
0 None, 1 Stripes, 2 Spots, 3 Tribal, 4 Skull Paint, 5 Cheek Hearts, 6 Stitches, 7 Cracks, 8 Star Freckles, 9 Clown, 10 Eyeliner, 11 Third Eye, 12 Pentagram, 13 Tears, 14 Patches, 15 Scales, 16 Fur Muzzle, 17 Fur Belly, 18 Fur Socks, 19 Fur Mask, 20 Tabby, 21 Calico, 22 Tipped Ears, 23 Moon Mark, 24 Temple Rings, 25 Diamond Brow, 26 Whisker Marks, 27 Sprinkles, 28 Plaster, 29 Tally Marks, 30 Flame Brow, 31 Rune Row.

**Aura** (`core/data/parts/catalog/aura.txt`):
0 None, 1 Sparkles, 2 Flames, 3 Flies, 4 Hearts, 5 Smoke, 6 Bubbles, 7 Glitch, 8 Orbit Dots, 9 Rain Cloud, 10 Music Notes, 11 Snowflakes, 12 Star Ring, 13 Sleepy Zzz, 14 Spirit Wisps, 15 Petals, 16 Fireflies, 17 Circling Bats, 18 Falling Leaves, 19 Question Marks, 20 Sweat Drops, 21 Floating Eyes, 22 Confetti, 23 Embers.

**Top** (`core/data/parts/catalog/top.txt`):
0 None, 1 T-Shirt, 2 Hoodie, 3 Tank Top, 4 Sweater, 5 Suit, 6 Dress, 7 Robe, 8 Armor, 9 Leather Jacket, 10 Overalls, 11 Kimono, 12 Lab Coat, 13 Crop Top, 14 Sweater Vest, 15 Cloak, 16 Band Tee, 17 Priest, 18 Nurse, 19 Maid, 20 Spacesuit, 21 Plate Armor, 22 Hazmat, 23 Pajamas, 24 Pageant Sash, 25 Breton Stripes, 26 Turtleneck, 27 Polo, 28 Henley, 29 V-Neck Tee, 30 Sailor Top, 31 Peter Pan Blouse, 32 Ruffle Blouse, 33 Tracksuit Top, 34 Jersey, 35 Star Tee, 36 Heart Tee, 37 Pocket Tee, 38 Tunic, 39 Waistcoat Shirt, 40 Fisherman Knit, 41 Rugby Shirt, 42 Bib Shirt, 43 Raglan Tee, 44 Lace-Up Top, 45 Sequin Top, 46 Hawaiian Shirt, 47 Scrubs, 48 Cheer Top.

**Outer layer** (`core/data/parts/catalog/outer.txt`):
0 None, 1 Open Cardigan, 2 Poncho, 3 Apron, 4 Puffer Vest, 5 Denim Jacket, 6 Raincoat, 7 Trench Coat, 8 Varsity Jacket, 9 Bomber, 10 Shawl, 11 Short Cape, 12 Lab Smock, 13 Overall Bib, 14 Bolero, 15 Suspenders, 16 Cross Harness, 17 Tabard, 18 Fur Stole, 19 Ruff Cape, 20 Blanket Wrap, 21 Tool Vest, 22 Life Vest, 23 Haori, 24 Long Cape, 25 Chef Jacket, 26 Letter Vest, 27 Fringe Vest, 28 Shrug, 29 Pauldrons, 30 Tinsel Boa, 31 Starry Mantle.

**Print** (`core/data/parts/catalog/print.txt`):
0 Solid, 1 Stripes, 2 Polka Dots, 3 Plaid, 4 Flames, 5 Skulls, 6 Hearts, 7 Camo.

**Bottom** (`core/data/parts/catalog/bottom.txt`):
0 None, 1 Pants, 2 Shorts, 3 Skirt, 4 Long Skirt, 5 Ripped Jeans, 6 Cargo, 7 Leggings, 8 Kilt, 9 Tutu, 10 Sweats, 11 Robe.

**Legwear** (`core/data/parts/catalog/legwear.txt`):
0 None, 1 Knee Socks, 2 Thigh Highs, 3 Striped Socks, 4 Leg Warmers, 5 Tights, 6 Argyle Tights, 7 Ankle Socks, 8 Shin Wraps, 9 Polka Tights, 10 Striped Tights, 11 Ruffle Socks, 12 Shin Guards, 13 Spats, 14 Pom Socks, 15 Ankle Bows.

**Shoes** (`core/data/parts/catalog/shoes.txt`):
0 Barefoot, 1 Sneakers, 2 Boots, 3 Sandals, 4 Heels, 5 Clogs, 6 Combat Boots, 7 Slippers, 8 Hooves, 9 Rollerskates, 10 Platforms, 11 Claws.

**Hat** (`core/data/parts/catalog/hat.txt`):
0 None, 1 Cap, 2 Beanie, 3 Top Hat, 4 Witch Hat, 5 Crown, 6 Propeller, 7 Cowboy, 8 Beret, 9 Marine Helmet, 10 Horned Helmet, 11 Bunny Ears, 12 Cat Ears, 13 Headphones, 14 Bandana, 15 Chef Hat, 16 Party Hat, 17 Nun Veil, 18 Fez, 19 Flower Crown, 20 Tiara, 21 Skull Cap, 22 Traffic Cone, 23 Bucket, 24 Gumdrop Hat, 25 Stovepipe, 26 Sun Bonnet, 27 Pillbox, 28 Starry Wizard, 29 Captain's Cap, 30 Bow Beret, 31 Garden Sun Hat, 32 Bell Crown, 33 Tricorn, 34 Lantern Helmet, 35 Lure Bucket.

**Hood** (`core/data/parts/catalog/hood.txt`):
0 None, 1 Pushed Back*, 2 Hood Up*, 3 Drawstrings*.

**Glasses** (`core/data/parts/catalog/glasses.txt`):
0 None, 1 Round Frames, 2 Square Frames, 3 Half-Rim, 4 Cat-Eye.

**Accessory** (`core/data/parts/catalog/accessory.txt`):
0 None, 1 Glasses, 2 Sunglasses, 3 Monocle, 4 Eyepatch, 5 Mask, 6 Bowtie, 7 Cross Necklace, 8 Skull Necklace, 9 Scarf, 10 Bandages, 11 Earrings, 12 Nose Ring, 13 Pacifier, 14 Gas Mask, 15 Cape, 16 Backpack, 17 Rosary, 18 Chains, 19 Teddy, 20 Explorer Satchel, 21 Pearl Necklace.

Every part belongs to one of 25 themed sets (`core/data/parts/catalog/sets.txt`): Citizens of the Park, Everyday Basics, Critter Kit, Spooky Classics, Monster Mash, Hellvile Pits Punk, HaHaland Candy Co., Bonejangles' Party Pals (reward), Indie Art Jokes (reward), Graveyard Shift, Bone Cathedral Choir (reward), Cloud Nine, Plushie Factory (reward), Sugar Rush Sewers, Mayor Giggs' Tea Party, Hell Breach Gear (reward), Concert & Studio, Fish & Cook, Fun Fair, Cozy Home, Little Ones, Elders, Seasons, Exorcist Kit (reward), Royal Court (reward).

Every part has an age class: all, teen or adult. Today **no part is tagged teen or adult**
(`docs/CREATOR.md:211-214`). The gate exists so a minor can never be drawn in a part above their stage
(`core/src/portrait_age.c:115-118`).

The 1000 citizens stay inside the classic lists. Distinct values they use: species 26, body 10, head 12, eyes 24, brows 12, nose 12, mouth 20, hair 32, facial_hair 8, ears 16, horns 16, tail 16, wings 10, halo 6, marking 23, top 24, bottom 12, shoes 12, hat 24, accessory 20, aura 8, pattern 8.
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

| # | PAINT_* | dark | base | light |
|--:|---|---|---|---|
| 0 | WHITE | #B8BCD4 | #EEF0FA | #FFFFFF |
| 1 | SILVER | #70748C | #A4A8BC | #D0D4E4 |
| 2 | CHARCOAL | #242434 | #404054 | #606078 |
| 3 | JET | #080810 | #181620 | #2C2838 |
| 4 | CHERRY | #901030 | #E02848 | #FF7080 |
| 5 | BLOOD | #480010 | #880818 | #C02028 |
| 6 | ROSE | #A83060 | #E8608C | #FF9CB8 |
| 7 | BUBBLEGUM | #D858A0 | #FF90C8 | #FFC8E8 |
| 8 | PEACH | #D87868 | #FFA890 | #FFD4C0 |
| 9 | TANGERINE | #C04818 | #F88028 | #FFB860 |
| 10 | RUST | #602418 | #984420 | #C86C38 |
| 11 | HONEY | #A86818 | #E8A028 | #FFD068 |
| 12 | LEMON | #C8A818 | #FFE040 | #FFF8A0 |
| 13 | CHARTREUSE | #78A018 | #B0D828 | #E0F878 |
| 14 | LIME | #289030 | #58D048 | #A0F080 |
| 15 | MINT | #38A890 | #78E0B8 | #C0F8E0 |
| 16 | FOREST | #104030 | #206840 | #409858 |
| 17 | TEAL | #086070 | #1898A0 | #58D0D0 |
| 18 | CYAN | #18A0D0 | #48D8F8 | #A8F0FF |
| 19 | SKY | #4080D8 | #78B8F8 | #B8E0FF |
| 20 | COBALT | #1838A8 | #3068E8 | #70A0FF |
| 21 | NAVY | #101448 | #202878 | #4050A8 |
| 22 | LAVENDER | #9070D0 | #C0A8F8 | #E8D8FF |
| 23 | GRAPE | #481878 | #7830B0 | #A868E0 |
| 24 | VAPE_PURPLE | #7820A8 | #B050E8 | #E098FF |
| 25 | MAGENTA | #A81088 | #F038C8 | #FF88E8 |
| 26 | CHOCOLATE | #381C14 | #603824 | #885838 |
| 27 | CARAMEL | #985828 | #C88848 | #F0B878 |
| 28 | BONE | #B0A078 | #E0D8B0 | #F8F4E0 |
| 29 | SLIME | #489010 | #90D828 | #D0F870 |
| 30 | HELLFIRE | #C02000 | #FF6800 | #FFC830 |
| 31 | ECTOPLASM | #20C090 | #68F8C8 | #C8FFE8 |

Natural skin tones (`skin` values 0..7). `skin` 8..39 is a paint, value minus 8.

| # | SKIN_* | dark | base | light |
|--:|---|---|---|---|
| 0 | PORCELAIN | #E8B8B8 | #FFE0D8 | #FFF4F0 |
| 1 | FAIR | #E0A088 | #F8CCB0 | #FFE4D0 |
| 2 | PEACH | #D08868 | #F0B490 | #FFD4B8 |
| 3 | TAN | #B06848 | #D89868 | #F0C090 |
| 4 | OLIVE | #906438 | #C09058 | #E0B880 |
| 5 | BROWN | #704028 | #A06840 | #C89068 |
| 6 | UMBER | #502C20 | #784830 | #A07050 |
| 7 | EBONY | #301818 | #503028 | #705040 |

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

* **Sunny** (`HERO_SUNNY`, seed 0x5A44, "female, PRONOUN_SHE (the show's lead)", `playas.h:48`). pronoun SHE; persona sliders [13, 9, 5, 5, 1] (type "Stern Captain"); voice [24, 14, 9, 2, 27]. Look: species BUNNYKIN; body PEAR, height 11, build 5; skin / fur SILVER; head HEART, size 9; eyes SLEEPY in ROSE (size 12, spacing 10, height 9, tilt 8, count 2); brows ARCHED (height 6); nose BUTTON (size 8); mouth SMILE (size 9), fangs 0; cheeks DIMPLES; hair CURLY in HONEY, highlight NONE; facial hair NONE; ears BUNNY; no horns (horn fields BONE, size 12); tail BUNNY, wings NONE, halo NONE; no marking (marking colour MINT); aura NONE; top DRESS in TANGERINE; print SOLID (print colour CHOCOLATE); no bottom (colour MINT); shoes SANDALS in CHOCOLATE; no hat (hat colour CHOCOLATE); no accessory (colour CHOCOLATE).
* **Marvin** (`HERO_MARVIN`, seed 0x4D41, "male, PRONOUN_HE, a fox", `playas.h:49`). pronoun HE; persona sliders [11, 0, 14, 5, 7] (type "Eager Go-Getter"); voice [3, 26, 8, 30, 3]. Look: species FOXKIN; body TINY, height 9, build 6; skin / fur MINT; head ROUND, size 14; eyes DROOPY in JET (size 10, spacing 10, height 9, tilt 7, count 2); brows THIN (height 8); nose BUTTON (size 9); mouth SMILE (size 7), fangs 0; cheeks BLUSH; hair BUZZ in RUST, highlight NONE; facial hair NONE; ears FOX; no horns (horn fields WHITE, size 7); tail FOX, wings NONE, halo NONE; marking FUR_SOCKS in WHITE; aura NONE; top DRESS in TEAL; print SOLID (print colour WHITE); bottom SKIRT in PEACH; shoes BARE in WHITE; no hat (hat colour WHITE); no accessory (colour PEACH).
* **Ember**, "The Hearth Imp" (co-op hero, `hero.c:43-65`). pronoun SHE; persona sliders [2, 6, 5, 5, 10] (type "Quiet Bookworm"); voice [21, 23, 27, 23, 0]. Look: species IMP; body AVERAGE, height 8, build 8; skin / fur LAVENDER; head MOCHI, size 13; eyes CAT in ROSE (size 8, spacing 10, height 8, tilt 8, count 2); brows DOTS (height 5); nose LONG (size 10); mouth GRIN (size 7), fangs 0; cheeks BLUSH; hair MESSY in SKY, highlight NONE; facial hair NONE; ears POINTY; horns DEVIL in HONEY, size 11; tail DEVIL, wings NONE, halo NONE; no marking (marking colour LAVENDER); aura NONE; top SWEATER in LIME; print SOLID (print colour PEACH); bottom TUTU in TANGERINE; shoes HOOVES in NAVY; no hat (hat colour PEACH); accessory TEDDY in PEACH.
* **Rook**, "The Night Watch". pronoun HE; persona sliders [2, 5, 9, 14, 4] (type "Sweet Sunbeam"); voice [14, 18, 10, 23, 3]. Look: species OWLKIN; body TINY, height 6, build 6; skin / fur WHITE; head ROUND, size 14; eyes HEART in CHOCOLATE (size 8, spacing 5, height 8, tilt 9, count 2); brows THIN (height 5); nose NONE (size 5); mouth BEAK (size 10), fangs 0; cheeks BLUSH,FRECKLES; hair BALD (hair colour field SILVER, highlight LEMON); facial hair NONE; ears OWL_TUFTS; no horns (horn fields BONE, size 5); tail FEATHER_FAN, wings ANGEL, halo NONE; marking FUR_TIPPED_EARS in SILVER; aura NONE; top SWEATER in BUBBLEGUM; print SOLID (print colour LEMON); bottom SHORTS in MINT; shoes SNEAKERS in MINT; no hat (hat colour LEMON); no accessory (colour MINT).
* **Wick**, "The Lantern Moth". pronoun THEY; persona sliders [8, 3, 7, 12, 0] (type "Chill Adventurer"); voice [21, 5, 20, 21, 14]. Look: species MOTHKIN; body ROUND, height 8, build 12; skin / fur BONE; head MOCHI, size 10; eyes COMPOUND in ROSE (size 10, spacing 10, height 6, tilt 7, count 2); brows DOTS (height 6); nose DOT (size 4); mouth TONGUE (size 9), fangs 0; cheeks BLUSH,FRECKLES; hair BALD (hair colour field RUST, highlight MINT); facial hair NONE; ears NONE; horns ANTENNAE in LEMON, size 9; tail NONE, wings BUTTERFLY, halo NONE; no marking (marking colour LAVENDER); aura NONE; top LAB_COAT in LIME; print SOLID (print colour PEACH); bottom PANTS in LAVENDER; shoes HEELS in CYAN; no hat (hat colour PEACH); no accessory (colour TANGERINE).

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

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| HUMAN | 102 | 14 | 116 |
| IMP | 1 | 115 | 116 |
| GHOUL | 2 | 65 | 67 |
| CATFOLK | 40 | 13 | 53 |
| BEARKIN | 36 | 12 | 48 |
| SKELETON | 0 | 46 | 46 |
| FOXKIN | 36 | 9 | 45 |
| HELLHOUND | 0 | 45 | 45 |
| BATLING | 3 | 41 | 44 |
| BUNNYKIN | 38 | 5 | 43 |
| RACCOONKIN | 19 | 20 | 39 |
| ROBOT | 27 | 12 | 39 |
| PUPKIN | 32 | 6 | 38 |
| MOUSEKIN | 24 | 12 | 36 |
| SHEEPKIN | 27 | 6 | 33 |
| GHOST | 15 | 13 | 28 |
| MOTHKIN | 13 | 14 | 27 |
| FROGLING | 15 | 10 | 25 |
| OWLKIN | 20 | 4 | 24 |
| SLIME | 9 | 14 | 23 |
| PLUSHIE | 20 | 0 | 20 |
| CHERUB | 17 | 1 | 18 |
| CACOBLOB | 0 | 14 | 14 |
| MUMMY | 2 | 9 | 11 |
| ANIMATRONIC | 1 | 0 | 1 |
| TURKEY | 1 | 0 | 1 |

By family (the roster builder's lists, `tools/roster_build.py:56-59`):

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| critter | 300 | 111 | 411 |
| demonic | 32 | 362 | 394 |
| other | 168 | 27 | 195 |

So Hillvile is 60% critter-folk, as `docs/ROSTER.md:7` says. Hellvile is 72% demonic and 22% critter-folk.

### 2.2 Life stage by district

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| adult | 437 | 458 | 895 |
| child | 29 | 21 | 50 |
| elder | 22 | 13 | 35 |
| teen | 12 | 8 | 20 |

Species by stage:

| species | Hill child | Hill teen | Hill adult | Hill elder | Hell child | Hell teen | Hell adult | Hell elder |
|---|--:|--:|--:|--:|--:|--:|--:|--:|
| HUMAN |  | 3 | 92 | 7 |  | 1 | 13 |  |
| IMP |  |  | 1 |  | 9 | 2 | 103 | 1 |
| GHOUL |  |  | 2 |  | 2 | 1 | 59 | 3 |
| CATFOLK | 3 | 2 | 34 | 1 |  | 1 | 12 |  |
| BEARKIN | 4 |  | 29 | 3 |  |  | 12 |  |
| SKELETON |  |  |  |  | 1 |  | 38 | 7 |
| FOXKIN | 3 | 3 | 28 | 2 |  |  | 9 |  |
| HELLHOUND |  |  |  |  | 4 |  | 41 |  |
| BATLING |  |  | 3 |  |  | 2 | 38 | 1 |
| BUNNYKIN | 8 | 1 | 29 |  |  |  | 5 |  |
| RACCOONKIN | 1 | 2 | 16 |  | 2 | 1 | 17 |  |
| ROBOT |  |  | 27 |  |  |  | 12 |  |
| PUPKIN | 3 | 1 | 25 | 3 | 3 |  | 3 |  |
| MOUSEKIN | 1 |  | 21 | 2 |  |  | 12 |  |
| SHEEPKIN | 1 |  | 23 | 3 |  |  | 6 |  |
| GHOST |  |  | 15 |  |  |  | 13 |  |
| MOTHKIN |  |  | 13 |  |  |  | 14 |  |
| FROGLING | 1 |  | 14 |  |  |  | 10 |  |
| OWLKIN |  |  | 19 | 1 |  |  | 4 |  |
| SLIME |  |  | 9 |  |  |  | 14 |  |
| PLUSHIE | 1 |  | 19 |  |  |  |  |  |
| CHERUB | 3 |  | 14 |  |  |  | 1 |  |
| CACOBLOB |  |  |  |  |  |  | 14 |  |
| MUMMY |  |  | 2 |  |  |  | 8 | 1 |
| ANIMATRONIC |  |  | 1 |  |  |  |  |  |
| TURKEY |  |  | 1 |  |  |  |  |  |

**The 50 children** (trait KID). The bracket is the show's kid-look check when it fails. The check is the show's
own and is stricter than the game (section 3.4).

* Hillvile (29): 18 Button Nose (PLUSHIE, Student, he); 42 Pip (BUNNYKIN, Student, they); 72 Twinkly (CHERUB, Student, she) [show check: mouth TONGUE; aura HEARTS]; 74 Kaboodle (FOXKIN, Student, she) [show check: mouth TONGUE]; 75 Kit Tumble (FOXKIN, Student, he); 122 Turnip Twin (BEARKIN, Farm Helper, they); 126 Bitty Boo (SHEEPKIN, Toddler, they); 127 Wobbles (PUPKIN, Toddler, he) [show check: mouth LIPSTICK]; 129 Snugglet (BEARKIN, Toddler, she); 159 Cherubino (CHERUB, Toddler, he); 166 Campfire (FOXKIN, Scout, she); 174 Ringlet (BUNNYKIN, Ring Bearer, they); 192 Cubby (BEARKIN, Student, he); 206 Puff Jr (BUNNYKIN, Student, they) [show check: mouth LIPSTICK]; 207 Puffling (BUNNYKIN, Toddler, she); 217 Peanut (BUNNYKIN, Toddler, she); 247 Badgeworth (RACCOONKIN, Badge Collector, he); 293 Smores (BEARKIN, Scout, he); 301 Trail Mix (BUNNYKIN, Scout, she); 326 Scamper (PUPKIN, Student, he); 343 Peanutella (CATFOLK, Student, she) [show check: body PEAR; mouth LIPSTICK]; 364 Pippa Pop (CATFOLK, Student, she); 385 Wafer (CHERUB, Altar Server, they) [show check: top PRIEST]; 400 Dandy Lion (CATFOLK, Student, he); 406 Tadpole (FROGLING, Student, they); 433 Mimsy (MOUSEKIN, Student, she); 439 Bunbury Jr (BUNNYKIN, Bread Apprentice, they); 453 Knotty (PUPKIN, Scout, they); 473 Puddlejump (BUNNYKIN, Student, they).
* Hellvile (21): 530 Tantrum (IMP, Imp Brat, xe) [show check: mouth SHARK; cheeks BANDAGE,TEAR_TATTOO]; 540 Pokefork (IMP, Imp Brat, she) [show check: cheeks BLUSH,SCAR; aura FLAMES]; 563 Wisp (IMP, Student, they) [show check: body HUNCHED]; 582 Morguelet (GHOUL, Student, they) [show check: body HUNCHED; mouth SHARK; eyes VOID]; 597 Bolt (IMP, Imp Student, they) [show check: cheeks SCAR]; 682 Spitwad (GHOUL, Spitball Ace, they) [show check: body STOCKY; marking EYELINER]; 694 Cindy Chew (HELLHOUND, Fetch Champion, they) [show check: cheeks BLUSH,TEAR_TATTOO]; 699 Wanda Wedge (HELLHOUND, Schoolyard Bully, she) [show check: body STOCKY]; 702 Knucklehead (RACCOONKIN, Schoolyard Bully, he); 722 Little Ulna (SKELETON, Student, she) [show check: eyes HOLLOW]; 765 Snitchet (IMP, Imp Brat, they); 780 Firecracker (IMP, Imp Brat, he) [show check: mouth TONGUE; cheeks SCAR]; 795 Lunchbox (IMP, Lunch Money Imp, he) [show check: mouth LIPSTICK]; 820 Biscuitfang (PUPKIN, Hellpup, he) [show check: mouth LIPSTICK; marking TEARS]; 886 Noogie Noel (RACCOONKIN, Schoolyard Bully, they) [show check: body STOCKY; marking EYELINER]; 927 Nibbler (HELLHOUND, Hellpup, he) [show check: aura FLAMES]; 928 Sparky Jr (HELLHOUND, Hellpup, he); 945 Grrrtrude (PUPKIN, Hellpup, she); 951 Puplet (PUPKIN, Hellpup, she) [show check: mouth DROOL; marking SKULL_PAINT; cheeks SCAR,TEAR_TATTOO; aura FLAMES]; 982 Impy (IMP, Imp Brat, he) [show check: mouth SHARK; cheeks SCAR]; 983 Gremlina (IMP, Imp Brat, she) [show check: cheeks SCAR; aura SMOKE].

Children that pass the show's check: Hillvile 23 of 29, Hellvile 4 of 21. They are: 18 Button Nose, 42 Pip, 75 Kit Tumble, 122 Turnip Twin, 126 Bitty Boo, 129 Snugglet, 159 Cherubino, 166 Campfire, 174 Ringlet, 192 Cubby, 207 Puffling, 217 Peanut, 247 Badgeworth, 293 Smores, 301 Trail Mix, 326 Scamper, 364 Pippa Pop, 400 Dandy Lion, 406 Tadpole, 433 Mimsy, 439 Bunbury Jr, 453 Knotty, 473 Puddlejump, 702 Knucklehead, 765 Snitchet, 928 Sparky Jr, 945 Grrrtrude.

**The 20 teens** (trait TEEN).

* Hillvile (12): 11 Freckles (BUNNYKIN, High Schooler, she); 25 Skipper (PUPKIN, Paper Delivery, he); 40 Homework (HUMAN, High Schooler, they); 65 Zinester (HUMAN, Zine Maker, she); 93 Scrunchie (FOXKIN, High Schooler, she); 231 Sulky Sol (RACCOONKIN, Emo Teen, he); 232 Mopey Mae (CATFOLK, Emo Teen, she); 262 Juniper Jay (FOXKIN, High Schooler, he); 289 Rimshot (FOXKIN, Garage Drummer, they); 349 Angstrom (RACCOONKIN, Emo Teen, he); 367 Teacup Tia (CATFOLK, Part-timer, she); 417 Grindpaw (HUMAN, High Schooler, he).
* Hellvile (8): 577 Moodring (IMP, Edgy Teen, she); 586 Spikeback (RACCOONKIN, Skate Rat, he); 732 Grimbert (IMP, Edgy Teen, he); 741 Mallgoth (HUMAN, Mall Goth, they); 752 Scowlie (BATLING, Edgy Teen, he); 958 Sulkie (BATLING, Edgy Teen, she); 990 Edgelord (GHOUL, Edgy Teen, they); 994 Kitty Hex (CATFOLK, Edgy Teen, she).

**The 35 elders** (trait ELDER). The game draws them with silver hair, a white highlight and a bigger nose.

* Hillvile (22): 1 Nana Puddin (SHEEPKIN, Head Baker, she); 27 Oma Fluff (SHEEPKIN, Grandma, she); 88 Grampy Bean (HUMAN, Grandpa, he); 104 Tock (HUMAN, Clockmaker, he); 133 Mabel Quilt (MOUSEKIN, Quilt Master, she); 134 Gramps Moss (PUPKIN, Retired Sailor, he); 152 Gran Tabby (CATFOLK, Grandma, she); 154 Pops Wiggle (BEARKIN, Chess Champion, he); 215 Beardolf (OWLKIN, Wizard, he); 228 Auntie Ammo (HUMAN, Retired Marine, she); 240 Elixa (HUMAN, Alchemist, she); 257 Biscuit Bo (PUPKIN, Retiree, he); 269 Old Hazel (FOXKIN, Duck Whittler, they); 310 Glimmer (SHEEPKIN, Unicorn Groomer, they); 336 Sarge Snoot (PUPKIN, Retired Marine, he); 388 Captain Paw (FOXKIN, Monster Hunter, he); 419 Merlinnie (HUMAN, Wizard, he); 461 Old Valour (BEARKIN, Retired Hero, they); 477 Grizzle Gil (HUMAN, Retired Hero, he); 480 Gran Toffee (MOUSEKIN, Grandma, she); 483 Granny Purl (BEARKIN, Retired Knitter, she); 486 Nana Jam (HUMAN, Jam Maker, she).
* Hellvile (13): 598 Nana Clank (IMP, Retired Riveter, she); 600 Grimgramps (SKELETON, Retired Reaper, he); 627 Rickets (SKELETON, Fossil Elder, he); 664 Ossia (SKELETON, Bone Historian, she); 674 Grandmummy (MUMMY, Crypt Granny, she); 721 Bonesworth (SKELETON, Retiree, he); 723 Gristlegran (SKELETON, Homemaker, she); 776 Mother Rot (GHOUL, Bone Soup Cook, she); 804 Granny Grit (GHOUL, Curse Knitter, she); 817 Marrowmere (SKELETON, Fossil Elder, they); 872 Old Bones (SKELETON, Fossil Elder, he); 911 Nana Necro (GHOUL, Crypt Granny, she); 920 Batty Betty (BATLING, Crypt Granny, she).

Children who have a household (useful when a crowd should show a family): 18 Button Nose with 19 Tuck-In (adult), 20 Hugsley (adult); 42 Pip with 53 Pirouette (adult), 54 Pomelina (adult); 72 Twinkly with 73 Crumbelina (adult); 74 Kaboodle with 75 Kit Tumble (child); 75 Kit Tumble with 74 Kaboodle (child); 122 Turnip Twin with 120 Farmer Bram (adult), 121 Honeysuckle (adult); 126 Bitty Boo with 127 Wobbles (child); 127 Wobbles with 126 Bitty Boo (child); 129 Snugglet with 130 Wormsby (adult); 159 Cherubino with 160 Cherie Bomb (adult); 166 Campfire with 164 Headline (adult), 165 Fluffles (adult); 174 Ringlet with 172 Taffeta (adult), 173 Nurse Fluff (adult); 192 Cubby with 193 Hammerbelle (adult), 194 Kneady Paws (adult); 206 Puff Jr with 204 Pa Puff (adult), 205 Ma Puff (adult), 207 Puffling (child); 207 Puffling with 204 Pa Puff (adult), 205 Ma Puff (adult), 206 Puff Jr (child); 247 Badgeworth with 246 Mackerel (adult); 293 Smores with 291 Yoyolanda (adult), 292 Buckaroo (adult); 301 Trail Mix with 299 Brushella (adult), 300 Kibble (adult); 326 Scamper with 327 Lookout Lou (adult), 328 Choo Choo (adult); 343 Peanutella with 341 Hazel Nut (adult), 342 Walnut (adult); 364 Pippa Pop with 363 Frappella (adult), 365 Matcha Mimi (adult); 385 Wafer with 386 Amorette (adult); 400 Dandy Lion with 401 Mortimew (adult), 402 Salty (adult); 406 Tadpole with 407 Coral Reef (adult), 408 Croaksworth (adult); 433 Mimsy with 434 Twopence (adult), 435 Gingham (adult); 439 Bunbury Jr with 437 Muffin (adult), 438 Crumpet (adult); 453 Knotty with 451 Neapolitan (adult), 452 Leashley (adult); 473 Puddlejump with 474 Snaxson (adult), 475 Bubbletub (adult); 530 Tantrum with 529 Tastebud (adult); 540 Pokefork with 539 Ledgerella (adult), 541 Marquis (adult); 563 Wisp with 561 Ma Gloom (adult), 562 Pa Gloom (adult), 564 Auntie Ash (adult); 582 Morguelet with 580 Mama Morgue (adult), 581 Papa Morgue (adult); 597 Bolt with 13 Rivet (adult), 595 Anvil (adult), 596 Sprocket (adult), 598 Nana Clank (elder); 682 Spitwad with 680 Fiscalo (adult), 681 Highscore (adult); 694 Cindy Chew with 692 Gearfang (adult), 693 Proteina (adult); 699 Wanda Wedge with 697 Smogette (adult), 698 Plotsworth (adult); 702 Knucklehead with 701 Ploddy (adult), 703 Tagalong (adult); 722 Little Ulna with 721 Bonesworth (elder), 723 Gristlegran (elder); 765 Snitchet with 764 Hookah Hex (adult), 766 Dirgelet (adult); 780 Firecracker with 779 Prongs (adult), 781 Feedbacka (adult); 795 Lunchbox with 794 Ticklebone (adult); 886 Noogie Noel with 884 Binbin (adult), 885 Swipey (adult); 927 Nibbler with 928 Sparky Jr (child); 928 Sparky Jr with 927 Nibbler (child); 945 Grrrtrude with 946 Yardley (adult), 947 Fencepost (adult); 951 Puplet with 952 Fido Fiend (adult); 982 Impy with 983 Gremlina (child); 983 Gremlina with 982 Impy (child).
In all 311 citizens have at least one FAMILY edge.

### 2.3 Bodies and heights

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| AVERAGE | 108 | 76 | 184 |
| ROUND | 131 | 35 | 166 |
| TINY | 102 | 54 | 156 |
| LANKY | 33 | 83 | 116 |
| STOCKY | 40 | 54 | 94 |
| PEAR | 66 | 27 | 93 |
| BUFF | 9 | 61 | 70 |
| HUNCHED | 3 | 49 | 52 |
| TOP_HEAVY | 8 | 37 | 45 |
| NOODLE | 0 | 24 | 24 |

| height | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| Hillvile | 2 | 7 | 12 | 37 | 48 | 40 | 45 | 59 | 49 | 41 | 53 | 46 | 53 | 3 | 4 | 1 |
| Hellvile | 4 | 1 | 7 | 41 | 47 | 45 | 40 | 38 | 41 | 46 | 43 | 37 | 45 | 39 | 12 | 14 |

| build | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| Hillvile | 6 | 4 | 4 | 8 | 3 | 35 | 41 | 43 | 48 | 53 | 62 | 57 | 59 | 34 | 21 | 22 |
| Hellvile | 31 | 21 | 22 | 37 | 47 | 55 | 32 | 31 | 32 | 40 | 42 | 37 | 29 | 9 | 7 | 28 |

| head_size | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|--:|--:|--:|--:|--:|--:|--:|--:|
| Hillvile | 71 | 64 | 68 | 71 | 71 | 67 | 78 | 10 |
| Hellvile | 72 | 61 | 64 | 74 | 81 | 68 | 73 | 7 |

Saved heights by life stage: children 0..4, teens 3..9, adults 1..15, elders 2..13. The children's bodies: TINY 26, ROUND 16, STOCKY 3, AVERAGE 2, HUNCHED 2, PEAR 1. So every child is height 0..4, but 151 adults and elders are height 0..4 too: a small citizen is not a child. Cast children by `life_stage` (the KID trait), never by height.

Hellvile leans tall and thin or broad: lanky, buff, hunched, top-heavy and noodle are mostly
there. Hillvile leans round, tiny and pear.

Head shapes: ROUND 253 (167 + 86), MOCHI 165 (115 + 50), OVAL 135 (59 + 76), BEAN 84 (46 + 38), SQUARE 76 (18 + 58), TRIANGLE 63 (0 + 63), SKULL 47 (1 + 46), DIAMOND 46 (9 + 37), PEAR 46 (23 + 23), HEART 41 (41 + 0), BLOB 26 (3 + 23), STAR 18 (18 + 0).

### 2.4 Fur and skin

865 citizens wear a paint as skin or fur and 135 a natural tone (paint 865 (380 + 485), natural 135 (120 + 15)). The twenty most common:

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| LAVENDER | 54 | 30 | 84 |
| SILVER | 30 | 43 | 73 |
| CHARCOAL | 17 | 52 | 69 |
| WHITE | 35 | 27 | 62 |
| JET | 18 | 36 | 54 |
| CHOCOLATE | 23 | 20 | 43 |
| MINT | 20 | 19 | 39 |
| CARAMEL | 31 | 6 | 37 |
| BUBBLEGUM | 19 | 15 | 34 |
| BONE | 10 | 23 | 33 |
| PEACH | 26 | 1 | 27 |
| TANGERINE | 9 | 18 | 27 |
| BLOOD | 0 | 26 | 26 |
| GRAPE | 1 | 25 | 26 |
| SKIN_BROWN | 25 | 1 | 26 |
| HONEY | 24 | 0 | 24 |
| LEMON | 22 | 2 | 24 |
| RUST | 8 | 15 | 23 |
| SKIN_TAN | 21 | 1 | 22 |
| TEAL | 4 | 17 | 21 |

All of them: LAVENDER 84 (54 + 30), SILVER 73 (30 + 43), CHARCOAL 69 (17 + 52), WHITE 62 (35 + 27), JET 54 (18 + 36), CHOCOLATE 43 (23 + 20), MINT 39 (20 + 19), CARAMEL 37 (31 + 6), BUBBLEGUM 34 (19 + 15), BONE 33 (10 + 23), PEACH 27 (26 + 1), TANGERINE 27 (9 + 18), BLOOD 26 (0 + 26), GRAPE 26 (1 + 25), SKIN_BROWN 26 (25 + 1), HONEY 24 (24 + 0), LEMON 24 (22 + 2), RUST 23 (8 + 15), SKIN_TAN 22 (21 + 1), TEAL 21 (4 + 17), ECTOPLASM 19 (2 + 17), SKIN_FAIR 19 (15 + 4), SKIN_OLIVE 19 (17 + 2), CHERRY 15 (0 + 15), HELLFIRE 15 (0 + 15), SKIN_PEACH 15 (14 + 1), SKY 15 (12 + 3), MAGENTA 14 (0 + 14), ROSE 14 (0 + 14), SKIN_UMBER 14 (12 + 2), SKIN_PORCELAIN 12 (8 + 4), LIME 11 (3 + 8), VAPE_PURPLE 9 (1 + 8), CHARTREUSE 8 (1 + 7), SKIN_EBONY 8 (8 + 0), COBALT 6 (4 + 2), FOREST 6 (3 + 3), CYAN 4 (2 + 2), SLIME 3 (1 + 2).

Markings: NONE 500 (198 + 302), FUR_MUZZLE 60 (49 + 11), FUR_SOCKS 58 (49 + 9), FUR_BELLY 47 (41 + 6), FUR_TIPPED_EARS 47 (40 + 7), EYELINER 35 (3 + 32), SKULL_PAINT 31 (0 + 31), CHEEK_HEARTS 30 (30 + 0), STAR_FRECKLES 29 (29 + 0), STITCHES 22 (7 + 15), FUR_MASK 20 (10 + 10), SPOTS 19 (16 + 3), TRIBAL 15 (0 + 15), CRACKS 13 (0 + 13), SCALES 13 (0 + 13), CLOWN 12 (3 + 9), TEARS 11 (0 + 11), STRIPES 9 (9 + 0), FUR_CALICO 8 (6 + 2), THIRD_EYE 7 (2 + 5), PENTAGRAM 6 (0 + 6), FUR_TABBY 4 (4 + 0), PATCHES 4 (4 + 0).

### 2.5 Hair

Hair colours, counted only on citizens who have hair:

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| (bald) | 159 | 236 | 395 |
| JET | 25 | 42 | 67 |
| WHITE | 30 | 23 | 53 |
| CARAMEL | 47 | 5 | 52 |
| CHARCOAL | 8 | 36 | 44 |
| CHOCOLATE | 29 | 1 | 30 |
| BLOOD | 0 | 27 | 27 |
| HONEY | 24 | 0 | 24 |
| VAPE_PURPLE | 0 | 24 | 24 |
| BUBBLEGUM | 22 | 1 | 23 |
| LAVENDER | 18 | 5 | 23 |
| MINT | 22 | 1 | 23 |
| MAGENTA | 1 | 20 | 21 |
| GRAPE | 1 | 19 | 20 |

All hair colours: (bald) 395 (159 + 236), JET 67 (25 + 42), WHITE 53 (30 + 23), CARAMEL 52 (47 + 5), CHARCOAL 44 (8 + 36), CHOCOLATE 30 (29 + 1), BLOOD 27 (0 + 27), HONEY 24 (24 + 0), VAPE_PURPLE 24 (0 + 24), BUBBLEGUM 23 (22 + 1), LAVENDER 23 (18 + 5), MINT 23 (22 + 1), MAGENTA 21 (1 + 20), GRAPE 20 (1 + 19), HELLFIRE 19 (0 + 19), LEMON 18 (18 + 0), CHERRY 17 (0 + 17), PEACH 17 (17 + 0), ROSE 15 (14 + 1), SILVER 15 (9 + 6), SKY 15 (15 + 0), RUST 12 (11 + 1), TEAL 10 (9 + 1), COBALT 9 (9 + 0), NAVY 7 (7 + 0), SLIME 6 (0 + 6), CYAN 5 (4 + 1), BONE 4 (1 + 3), LIME 3 (0 + 3), FOREST 1 (0 + 1), TANGERINE 1 (0 + 1).

Hair styles: BALD 395 (159 + 236), MESSY 44 (29 + 15), SHORT 40 (40 + 0), EMO_FRINGE 37 (3 + 34), LONG 34 (14 + 20), BOB 33 (33 + 0), CURLY 33 (29 + 4), SIDE_SHAVE 32 (4 + 28), TWINTAILS 30 (22 + 8), SPIKY 27 (0 + 27), PONYTAIL 21 (21 + 0), WILD 21 (1 + 20), BUN 20 (15 + 5), PIGTAILS 19 (19 + 0), SLICKED 19 (0 + 19), AFRO 18 (16 + 2), LOCS 18 (12 + 6), MOHAWK 18 (0 + 18), ODANGO 17 (17 + 0), BRAIDS 16 (16 + 0), LIBERTY_SPIKES 16 (0 + 16), BUZZ 14 (6 + 8), WAVY 12 (12 + 0), HIME 11 (7 + 4), POMPADOUR 11 (11 + 0), FLAME 10 (0 + 10), MULLET 10 (0 + 10), CROWN_BRAID 6 (6 + 0), DRILLS 5 (2 + 3), SLIME_DRIP 5 (2 + 3), BOWL 4 (4 + 0), TENTACLES 4 (0 + 4).

Highlights: NONE 790 (388 + 402), SLIME 21 (0 + 21), HELLFIRE 18 (1 + 17), MINT 17 (17 + 0), SKY 17 (17 + 0), BUBBLEGUM 16 (16 + 0), MAGENTA 16 (0 + 16), ROSE 16 (16 + 0), VAPE_PURPLE 16 (0 + 16), PEACH 15 (15 + 0), CHERRY 14 (0 + 14), WHITE 13 (7 + 6), LEMON 12 (12 + 0), LAVENDER 11 (11 + 0), ECTOPLASM 8 (0 + 8). Facial hair: NONE 932 (477 + 455), FULL_BEARD 15 (7 + 8), MUSTACHE 14 (5 + 9), GOATEE 12 (3 + 9), CHOPS 8 (3 + 5), WIZARD 7 (4 + 3), HANDLEBAR 6 (0 + 6), STUBBLE 6 (1 + 5).

### 2.6 Faces

* Eyes: ROUND 110 (84 + 26), ANIME 79 (57 + 22), SLEEPY 74 (30 + 44), LASHES 60 (37 + 23), GLOW 55 (3 + 52), CAT 53 (21 + 32), DEMON_SLIT 53 (0 + 53), DOT 51 (51 + 0), SPARKLE 50 (48 + 2), SQUINT 48 (0 + 48), HOLLOW 45 (1 + 44), ANGRY 44 (0 + 44), GOAT 41 (0 + 41), WIDE 39 (31 + 8), HAPPY_ARC 38 (38 + 0), DROOPY 36 (24 + 12), STAR 28 (28 + 0), VOID 23 (7 + 16), COMPOUND 19 (7 + 12), HEART 19 (19 + 0), BUTTON 13 (13 + 0), SPIRAL 12 (1 + 11), CROSS 5 (0 + 5), X 5 (0 + 5).
* Eye colours: LEMON 95 (36 + 59), HELLFIRE 61 (0 + 61), CHERRY 60 (0 + 60), JET 59 (32 + 27), SKY 55 (55 + 0), MAGENTA 46 (0 + 46), CHOCOLATE 42 (42 + 0), VAPE_PURPLE 41 (0 + 41), GRAPE 38 (22 + 16), HONEY 37 (37 + 0), SLIME 37 (0 + 37), BLOOD 34 (0 + 34), TEAL 34 (34 + 0), COBALT 30 (30 + 0), TANGERINE 30 (17 + 13), ROSE 28 (28 + 0), ECTOPLASM 24 (0 + 24), LAVENDER 23 (23 + 0), MINT 22 (22 + 0), CARAMEL 21 (21 + 0), CHARCOAL 20 (0 + 20), FOREST 20 (20 + 0), BUBBLEGUM 19 (19 + 0), WHITE 18 (0 + 18), LIME 17 (17 + 0), SILVER 17 (0 + 17), NAVY 16 (16 + 0), RUST 16 (0 + 16), CHARTREUSE 13 (13 + 0), BONE 10 (0 + 10), CYAN 9 (8 + 1), PEACH 8 (8 + 0).
* Eye count: 2 936 (484 + 452), 1 34 (13 + 21), 3 30 (3 + 27).
* Brows: NONE 189 (127 + 62), THIN 139 (139 + 0), ANGRY 138 (0 + 138), ARCHED 107 (39 + 68), THICK 96 (32 + 64), DOTS 83 (83 + 0), RAISED 51 (51 + 0), SCARRED 51 (0 + 51), UNIBROW 45 (0 + 45), FLAT 41 (0 + 41), BUSHY 31 (0 + 31), WORRIED 29 (29 + 0).
* Noses: BUTTON 319 (200 + 119), NONE 202 (99 + 103), CAT 134 (100 + 34), DOT 80 (36 + 44), POINTY 67 (13 + 54), ROUND 57 (33 + 24), SKULL 48 (1 + 47), HOOK 34 (0 + 34), WIDE 23 (11 + 12), LONG 19 (0 + 19), PIG 11 (3 + 8), CLOWN 6 (4 + 2).
* Mouths: SMILE 119 (97 + 22), GRIN 102 (52 + 50), CAT 81 (72 + 9), SMIRK 79 (0 + 79), OPEN 72 (71 + 1), FANGY 65 (0 + 65), TONGUE 56 (28 + 28), LIPSTICK 54 (24 + 30), TEETH 48 (0 + 48), BIG_GRIN 45 (40 + 5), O 45 (39 + 6), SHARK 44 (0 + 44), FLAT 36 (1 + 35), FROWN 32 (0 + 32), WAVY 31 (24 + 7), BEAK 25 (21 + 4), STITCHED 25 (7 + 18), POUT 24 (24 + 0), DROOL 11 (0 + 11), VOID 6 (0 + 6).
* Fangs: 0 585 (468 + 117), 1 172 (32 + 140), 2 148 (0 + 148), 3 95 (0 + 95).
* Cheek flags: BLUSH 552 (377 + 175), (none) 310 (93 + 217), DIMPLES 77 (77 + 0), BANDAGE 67 (4 + 63), FRECKLES 61 (58 + 3), SCAR 59 (3 + 56), BEAUTY_MARK 52 (20 + 32), TEAR_TATTOO 44 (0 + 44), SPARKLES 38 (38 + 0).
* Ears: NONE 196 (77 + 119), POINTY 149 (1 + 148), NORMAL 134 (112 + 22), BEAR 57 (45 + 12), DOG 57 (10 + 47), CAT 56 (43 + 13), BUNNY 45 (40 + 5), ELF 45 (11 + 34), FOX 45 (36 + 9), BAT 44 (3 + 41), MOUSE 42 (30 + 12), RACCOON 39 (19 + 20), SHEEP 33 (27 + 6), FLOPPY_PUP 26 (22 + 4), OWL_TUFTS 24 (20 + 4), FIN 8 (4 + 4).

### 2.7 Outfits

Tops:

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| TSHIRT | 73 | 58 | 131 |
| OVERALLS | 68 | 50 | 118 |
| HOODIE | 27 | 60 | 87 |
| SUIT | 33 | 54 | 87 |
| SWEATER | 59 | 18 | 77 |
| DRESS | 51 | 20 | 71 |
| SWEATER_VEST | 42 | 24 | 66 |
| LEATHER_JACKET | 7 | 43 | 50 |
| TANK | 17 | 32 | 49 |
| ROBE | 18 | 20 | 38 |
| CLOAK | 7 | 29 | 36 |
| CROP_TOP | 19 | 13 | 32 |
| LAB_COAT | 12 | 15 | 27 |
| BAND_TEE | 3 | 22 | 25 |
| NONE | 10 | 14 | 24 |
| PAJAMAS | 16 | 2 | 18 |
| KIMONO | 12 | 4 | 16 |
| ARMOR | 10 | 4 | 14 |
| NURSE | 5 | 5 | 10 |
| PLATE_ARMOR | 2 | 6 | 8 |
| HAZMAT | 1 | 5 | 6 |
| MAID | 2 | 2 | 4 |
| PRIEST | 4 | 0 | 4 |
| SPACESUIT | 2 | 0 | 2 |

Top colours, counted on citizens who wear a top:

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| CHARCOAL | 11 | 116 | 127 |
| JET | 11 | 113 | 124 |
| NAVY | 41 | 36 | 77 |
| GRAPE | 25 | 37 | 62 |
| FOREST | 22 | 29 | 51 |
| WHITE | 30 | 21 | 51 |
| BLOOD | 0 | 43 | 43 |
| TEAL | 34 | 7 | 41 |
| LAVENDER | 35 | 0 | 35 |
| SKY | 35 | 0 | 35 |
| LEMON | 25 | 6 | 31 |
| PEACH | 29 | 0 | 29 |
| RUST | 7 | 22 | 29 |
| LIME | 21 | 6 | 27 |

All top colours: CHARCOAL 127 (11 + 116), JET 124 (11 + 113), NAVY 77 (41 + 36), GRAPE 62 (25 + 37), FOREST 51 (22 + 29), WHITE 51 (30 + 21), BLOOD 43 (0 + 43), TEAL 41 (34 + 7), LAVENDER 35 (35 + 0), SKY 35 (35 + 0), LEMON 31 (25 + 6), PEACH 29 (29 + 0), RUST 29 (7 + 22), LIME 27 (21 + 6), MAGENTA 27 (12 + 15), (no top) 24 (10 + 14), ROSE 24 (22 + 2), TANGERINE 23 (18 + 5), CHERRY 20 (15 + 5), BUBBLEGUM 19 (19 + 0), MINT 19 (19 + 0), CYAN 17 (17 + 0), CHOCOLATE 15 (13 + 2), COBALT 11 (11 + 0), CARAMEL 8 (8 + 0), VAPE_PURPLE 7 (0 + 7), SILVER 6 (4 + 2), HONEY 5 (4 + 1), BONE 4 (0 + 4), HELLFIRE 4 (0 + 4), SLIME 3 (0 + 3), CHARTREUSE 2 (2 + 0).

* Prints: SOLID 586 (264 + 322), STRIPES 152 (76 + 76), PLAID 85 (55 + 30), POLKA 67 (58 + 9), HEARTS 36 (36 + 0), SKULLS 31 (4 + 27), FLAMES 24 (2 + 22), CAMO 19 (5 + 14).
* Bottoms: PANTS 308 (153 + 155), NONE 142 (64 + 78), SHORTS 131 (87 + 44), SKIRT 110 (71 + 39), CARGO 80 (28 + 52), RIPPED_JEANS 66 (9 + 57), LONG_SKIRT 55 (31 + 24), SWEATS 39 (22 + 17), ROBE 32 (11 + 21), LEGGINGS 14 (7 + 7), KILT 13 (7 + 6), TUTU 10 (10 + 0).
* Bottom colours (the twelve most common): (no bottom) 142 (64 + 78), LEMON 90 (56 + 34), WHITE 72 (50 + 22), LIME 55 (19 + 36), JET 46 (1 + 45), BONE 39 (7 + 32), SKY 39 (39 + 0), BLOOD 36 (0 + 36), CHERRY 36 (20 + 16), MAGENTA 34 (10 + 24), NAVY 32 (25 + 7), ROSE 32 (23 + 9).
* Shoes: BOOTS 308 (147 + 161), SNEAKERS 189 (103 + 86), BARE 101 (38 + 63), SLIPPERS 89 (72 + 17), SANDALS 65 (46 + 19), COMBAT 62 (6 + 56), HEELS 57 (28 + 29), PLATFORM 51 (14 + 37), CLOGS 48 (31 + 17), ROLLERSKATES 14 (14 + 0), HOOVES 9 (0 + 9), CLAWS 7 (1 + 6).
* Shoe colours (the ten most common): WHITE 225 (149 + 76), LEMON 161 (102 + 59), BONE 68 (12 + 56), JET 65 (1 + 64), LIME 38 (6 + 32), BLOOD 34 (0 + 34), SKY 34 (34 + 0), NAVY 28 (22 + 6), ROSE 28 (24 + 4), SILVER 27 (5 + 22).

### 2.8 Hats and accessories

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| NONE | 237 | 267 | 504 |
| CAP | 50 | 51 | 101 |
| BANDANA | 20 | 41 | 61 |
| BEANIE | 28 | 23 | 51 |
| TOP_HAT | 16 | 27 | 43 |
| HEADPHONES | 13 | 16 | 29 |
| BUCKET | 24 | 4 | 28 |
| WITCH | 8 | 16 | 24 |
| BERET | 21 | 0 | 21 |
| PARTY | 10 | 9 | 19 |
| CHEF | 8 | 8 | 16 |
| FLOWER_CROWN | 16 | 0 | 16 |
| CROWN | 2 | 11 | 13 |
| HORNED_HELMET | 2 | 10 | 12 |
| FEZ | 6 | 2 | 8 |
| MARINE_HELMET | 6 | 2 | 8 |
| SKULL_CAP | 0 | 8 | 8 |
| TRAFFIC_CONE | 6 | 2 | 8 |
| COWBOY | 7 | 0 | 7 |
| PROPELLER | 5 | 1 | 6 |
| NUN_VEIL | 4 | 1 | 5 |
| BUNNY_EARS | 4 | 0 | 4 |
| CAT_EARS | 4 | 0 | 4 |
| TIARA | 3 | 1 | 4 |

Hat colours on those who wear one (the twelve most common): (no hat) 504 (237 + 267), WHITE 115 (68 + 47), LEMON 57 (43 + 14), JET 40 (4 + 36), CHARCOAL 29 (4 + 25), NAVY 27 (16 + 11), BONE 23 (3 + 20), RUST 20 (8 + 12), LIME 17 (10 + 7), SILVER 16 (3 + 13), MAGENTA 14 (3 + 11), GRAPE 13 (6 + 7).

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| NONE | 220 | 174 | 394 |
| GLASSES | 70 | 37 | 107 |
| CHAINS | 3 | 59 | 62 |
| BOWTIE | 40 | 20 | 60 |
| EARRINGS | 29 | 25 | 54 |
| BACKPACK | 36 | 16 | 52 |
| SCARF | 42 | 7 | 49 |
| SUNGLASSES | 8 | 29 | 37 |
| MONOCLE | 10 | 23 | 33 |
| CAPE | 13 | 17 | 30 |
| SKULL_NECKLACE | 3 | 17 | 20 |
| GAS_MASK | 1 | 17 | 18 |
| MASK | 0 | 18 | 18 |
| NOSE_RING | 0 | 17 | 17 |
| TEDDY | 10 | 3 | 13 |
| BANDAGES | 3 | 8 | 11 |
| ROSARY | 4 | 6 | 10 |
| EYEPATCH | 2 | 6 | 8 |
| CROSS_NECKLACE | 4 | 0 | 4 |
| PACIFIER | 2 | 1 | 3 |

Accessory colours on those who wear one (the twelve most common): (none) 394 (220 + 174), WHITE 102 (70 + 32), LEMON 100 (61 + 39), BONE 53 (10 + 43), JET 40 (1 + 39), LIME 29 (9 + 20), MAGENTA 23 (4 + 19), SILVER 23 (0 + 23), SKY 22 (22 + 0), CHARCOAL 20 (5 + 15), BLOOD 18 (0 + 18), ROSE 17 (15 + 2).

### 2.9 Horns, tails, wings, halos, auras

* Horns: NONE 776 (459 + 317), ANTENNAE 42 (27 + 15), DEVIL 38 (0 + 38), NUBS 38 (3 + 35), RAM 24 (0 + 24), GOAT 21 (0 + 21), DEVIL_TALL 19 (0 + 19), BROKEN 8 (0 + 8), ANTLERS 5 (5 + 0), BULL 5 (0 + 5), HALO_HORNS 5 (0 + 5), ONI 5 (0 + 5), CROWN_SPIKES 4 (0 + 4), MANY 4 (0 + 4), SPIRAL 4 (4 + 0), UNICORN 2 (2 + 0).
* Tails: NONE 452 (206 + 246), DEVIL 110 (4 + 106), CAT 60 (42 + 18), BEAR_NUB 50 (38 + 12), BUNNY 47 (42 + 5), FOX 45 (36 + 9), RACCOON_RINGED 39 (19 + 20), PUP_WAGGY 38 (32 + 6), MOUSE 36 (24 + 12), SHEEP_PUFF 33 (27 + 6), FLAME 26 (0 + 26), FEATHER_FAN 25 (21 + 4), SPIKED 17 (0 + 17), TENTACLE 11 (4 + 7), LIZARD 9 (5 + 4), SKELETAL 2 (0 + 2).
* Wings: NONE 818 (436 + 382), TINY_BAT 55 (7 + 48), ANGEL 37 (35 + 2), BAT 34 (0 + 34), BUTTERFLY 27 (18 + 9), MECH 10 (4 + 6), FLY 6 (0 + 6), BONE 5 (0 + 5), DRAGON 4 (0 + 4), FLAME 4 (0 + 4).
* Halos: NONE 957 (480 + 477), HALO 15 (15 + 0), BROKEN 9 (0 + 9), THORNS 9 (0 + 9), FLAME_RING 5 (0 + 5), STARS 5 (5 + 0).
* Auras: NONE 815 (428 + 387), SMOKE 50 (0 + 50), SPARKLES 31 (31 + 0), FLAMES 25 (0 + 25), HEARTS 23 (22 + 1), BUBBLES 21 (18 + 3), FLIES 18 (0 + 18), GLITCH 17 (1 + 16).

### 2.10 Pronouns, traits, flags, ties

| value | Hillvile | Hellvile | all 1000 |
|---|--:|--:|--:|
| SHE | 200 | 172 | 372 |
| HE | 174 | 183 | 357 |
| THEY | 106 | 119 | 225 |
| IT | 15 | 11 | 26 |
| XE | 5 | 15 | 20 |

* Traits: (none) 673 (379 + 294), NIGHT_OWL 121 (46 + 75), SOFTIE 78 (1 + 77), KID 50 (29 + 21), ELDER 35 (22 + 13), TEEN 20 (12 + 8), VAPER 19 (0 + 19), LOYALIST 18 (0 + 18), HOLY 12 (12 + 0), INFILTRATOR 6 (0 + 6).
* Flags: hellvile HELLBORN 500, hellvile STORY_NPC 2, hillvile HAS_PET 17, hillvile HELLBORN 1, hillvile STORY_NPC 6. The one Hellborn citizen in Hillvile is Rivet (13).
* Pre-seeded relationships: FAMILY 193, MARRIED 37, DATING 36, EX 46, BEST_FRIEND 116, FRIEND 653, ACQUAINTANCE 349, RIVAL 92, NEMESIS 21.

### 2.11 Jobs worth showing in a crowd

There are 629 different job titles. The most repeated: Student x17, Gate Laborer x9, Toddler x6, Imp Brat x6, Edgy Teen x6, High Schooler x5, Hellhound Bouncer x5, Skeleton Clerk x5, Hellpup x5, Florist x4, Crossing Guard x4, Scout x4, Goth Poet x4, Stay-home Parent x4, Barista x4, Cheer Captain x4, Ghost Librarian x4, Ghoul Landlord x4, Cacoblob Bookie x4, Tattoo Artist x4, Vape Lord x4, Cultist x4, Gym Brute x4, Imp Accountant x4, Sin Bin Janitor x4, Contract Devil x4, Petty Villain x4, Bad Luck Charmer x4, DMV Clerk x4, Con Fox x4, Vapor Knight x4, Hell Biker x4, Brimstone Cook x4, Goth Gremlin x4, Sewer Merchant x4, Hug Therapist x3.

The lists below pick citizens by job title (word matches, `tools/roster_parse.py` `JOB_GROUPS`). A citizen can be in
two lists. KID and TEEN are marked, because an adult crowd must not hold them.

* **bakers and sweet makers** (Hillvile 16, Hellvile 6): 1 Nana Puddin (Head Baker, sheepkin elder); 38 Gumball (Candy Maker, slime); 45 Jellybean (Candy Maker, plushie); 73 Crumbelina (Royal Baker, cherub); 81 Sprinklepop (Lollipop Artist, bunnykin); 132 Rocky Road (Candy Maker, slime); 171 Bordercake (Border Baker, pupkin); 181 Fondant (Cake Decorator, human); 287 Tiers (Cake Architect, sheepkin); 323 Pie Justice (Pie Judge, bearkin); 335 Sourdoe (Bread Whisperer, pupkin); 437 Muffin (Muffin Artist, bunnykin); 438 Crumpet (Baker, bearkin); 439 Bunbury Jr (Bread Apprentice, bunnykin KID); 454 Sprinkla (Sundae Artist, bunnykin); 479 Scone (Baker, mousekin); 566 Charlotte (Charcoal Pastry Chef, imp); 669 Scorchmello (Burnt Toast Baker, sheepkin); 754 Fizzbitter (Sour Candy Maker, slime); 838 Crispin (Burnt Toast Baker, hellhound); 900 Sourpuss (Sour Candy Maker, imp); 914 Ashcake (Burnt Toast Baker, bearkin).
* **cooks, cafes, food stalls** (Hillvile 32, Hellvile 17): 4 Sandwichy (Sandwich Artist, bearkin); 61 Slushie (Smoothie Mixer, slime); 70 Mocha Latte (Latte Artist, catfolk); 101 Omelette (Line Cook, human); 128 Taco Yaki (Takoyaki Cook, human); 131 Ramenda (Ramen Chef, pupkin); 141 Mango Tango (Smoothie Vendor, foxkin); 143 Tipsy Toes (Waiter, catfolk); 144 Bao Bao (Dumpling Chef, raccoonkin); 158 Wobblina (Jelly Chef, slime); 170 Earl Grey (Tea Sommelier, catfolk); 185 Cardamom (Cafe Manager, foxkin); 203 Slurpington (Ramen Chef, bearkin); 210 Cortado (Barista, human); 236 Gilly (Fishmonger, catfolk); 241 Udon Ollie (Noodle Puller, human); 252 Teapot T4 (Tea Bot, robot); 256 Saucy (Line Cook, pupkin); 266 Taro Tim (Boba Barista, bunnykin); 268 Sencha Sue (Tea Master, sheepkin); 273 Espresso (Barista, robot); 298 Gerty Grape (Grocer, human); 363 Frappella (Barista, catfolk); 365 Matcha Mimi (Tea Master, catfolk); 382 Oolong (Tea Sommelier, human); 448 Lychee Lu (Boba Barista, mousekin); 451 Neapolitan (Ice Cream Seller, pupkin); 463 Biscotto (Barista, raccoonkin); 472 Chef Sizzle (Head Chef, raccoonkin); 488 Scoops (Ice Cream Seller, sheepkin); 490 Tapioca (Boba Barista, catfolk); 498 Coconutty (Smoothie Vendor, pupkin); 513 Scaldie (Cafe Inferno Cook, imp); 538 Grimbrew (Grim Barista, imp); 566 Charlotte (Charcoal Pastry Chef, imp); 616 Wormwood (Worm Gummy Chef, imp); 633 Greasy Gail (Chip Shop Ghoul, ghoul); 659 Chef Scorch (Brimstone Cook, hellhound); 689 Smokehouse (Brimstone Cook, imp); 706 Lavalina (Brimstone Cook, hellhound); 767 Ghostpepper (Hot Sauce Chef, ghoul); 776 Mother Rot (Bone Soup Cook, ghoul elder); 852 Slabsworth (Meat Slab Butcher, imp); 858 Brisket (Meat Slab Butcher, ghoul); 904 Wafflewight (Cafe Inferno Cook, imp); 905 Espressoul (Cafe Inferno Cook, ghoul); 939 Gruel Grace (Chain Gang Cook, imp); 969 Brimbrew (Flavor Barista, imp); 971 Charbroil (Brimstone Cook, hellhound).
* **mail and delivery** (Hillvile 11, Hellvile 4): 25 Skipper (Paper Delivery, pupkin TEEN); 97 Lilypad Lou (Mail Carrier, frogling); 117 Smoochy (Cupid Courier, cherub); 225 Hopscotch (Mail Carrier, frogling); 238 Stampton (Parcel Sorter, frogling); 286 Bleep (Delivery Bot, robot); 316 Cupidoo (Cupid Courier, cherub); 325 Lovebird (Cupid Courier, owlkin); 357 Envelopa (Mail Carrier, human); 379 Zippy-9 (Delivery Bot, robot); 444 Ribbitson (Postmaster, frogling); 642 Sonar (Bat Courier, batling); 686 Wingnut (Bat Courier, batling); 808 Flapjack (Night Mail, batling); 973 Swoopsy (Bat Courier, batling).
* **crossing guards, rescue, wardens** (Hillvile 17, Hellvile 2): 26 Hootenanny (Night Watch, owlkin); 63 Splash (Rescue Swimmer, pupkin); 98 Crosswalk (Crossing Guard, robot); 99 Chief Spark (Fire Chief, pupkin); 108 Bolt Buddy (Crossing Guard, robot); 124 Hosey (Firefighter, robot); 169 Sunny Dunes (Lifeguard, human); 235 Splashley (Lifeguard, pupkin); 295 Batsy (Bat Rescuer, batling); 296 Lantern Lyn (Night Watch, mothkin); 303 Rusty (Park Ranger, foxkin); 329 Stopsign (Crossing Guard, robot); 362 Sooty Bun (Firefighter, bearkin); 396 Beacon (Crossing Guard, robot); 407 Coral Reef (Lifeguard, frogling); 430 Ladder Lou (Firefighter, foxkin); 484 Acorn Annie (Park Ranger, bearkin); 508 Meterman (Parking Warden, imp); 672 Conehat (Parking Warden, ghoul).
* **gate and guard work** (Hillvile 4, Hellvile 21): 9 Dame Fluff (Knight, pupkin); 86 Valkyrie (Royal Guard, bearkin); 345 Sir Cuddle (Royal Guard, bearkin); 404 Gatekeep (Gatekeeper, robot); 525 Sootkin (Gate Laborer, mousekin); 550 Halt (Gate Guard, imp); 591 Spearmint (Gate Guard, ghoul); 610 Gatebone (Gate Guard, skeleton); 635 Blazeguard (Vapor Knight, hellhound); 656 Ashknight (Vapor Knight, skeleton); 684 Brimhelm (Vapor Knight, imp); 712 Tallyworn (Gate Laborer, mousekin); 729 Grumbleguts (Gatekeeper, imp); 739 Grindle (Gate Laborer, hellhound); 753 Clinker (Gate Laborer, skeleton); 771 Grrrnest (Guard Dog, hellhound); 787 Drudge (Gate Laborer, ghoul); 801 Bindle (Gate Laborer, raccoonkin); 875 Wrenchley (Gate Laborer, ghoul); 902 Nightshift (Night Shift Guard, owlkin); 947 Fencepost (Fence Patroller, pupkin); 949 Fumebottom (Gate Laborer, batling); 952 Fido Fiend (Guard Dog, pupkin); 961 Smogsalot (Vapor Knight, hellhound); 962 Weary Wil (Gate Laborer, skeleton).
* **town hall and law** (Hillvile 13, Hellvile 14): 0 Mayor Giggs (Mayor of Hillvile, turkey); 6 Umbrellina (Lost and Found Clerk, mousekin); 20 Hugsley (Town Mascot, plushie); 30 Judge Hoo (Judge, owlkin); 51 Finders (Lost and Found Clerk, raccoonkin); 58 Gavella (Judge, owlkin); 106 Mascotty (Mascot, bunnykin); 150 Bixby Maple (Deputy Mayor, human); 218 Objection (Lawyer, sheepkin); 323 Pie Justice (Pie Judge, bearkin); 346 Jumbo (Town Mascot, bearkin); 421 Shelfie (Stock Clerk, robot); 481 Sandy Paws (Sandcastle Judge, catfolk); 528 Mandible (Skeleton Clerk, skeleton); 579 Puffina (Vape Clerk, batling); 615 Shutterly (DMV Clerk, skeleton); 624 Formalda (DMV Clerk, mummy); 670 Snailpace (DMV Clerk, mummy); 678 Ribsley (Skeleton Clerk, skeleton); 709 Haze (Vape Clerk, foxkin); 713 Vertebrian (Skeleton Clerk, skeleton); 814 Cursula (Curse Notary, mummy); 832 Mistral (Vape Clerk, catfolk); 839 Clavicle (Skeleton Clerk, skeleton); 871 Patella Pat (Skeleton Clerk, skeleton); 930 Clausewitz (Soul Lawyer, imp); 989 Lunchbreak (DMV Clerk, skeleton).
* **bouncers and muscle** (Hillvile 0, Hellvile 21): 519 Fangela (Hellhound Bouncer, hellhound); 520 Swoleguard (Gym Brute, human); 602 Brutus (Hellhound Bouncer, hellhound); 636 Gravelrash (Hell Biker, bearkin); 640 Burly Bea (Gym Brute, bearkin); 645 Oozo (Goo Enforcer, slime); 699 Wanda Wedge (Schoolyard Bully, hellhound KID); 702 Knucklehead (Schoolyard Bully, raccoonkin KID); 757 Talonsworth (Owl Bouncer, owlkin); 819 Grizzlebolt (Hell Biker, bearkin); 849 Kodiak (Grizzly Enforcer, bearkin); 855 Big Snarl (Hellhound Bouncer, hellhound); 868 Chomper (Hellhound Bouncer, hellhound); 886 Noogie Noel (Schoolyard Bully, raccoonkin KID); 901 Growlston (Grizzly Enforcer, bearkin); 907 Flexo (Gym Brute, bearkin); 922 Gainz (Gym Brute, human); 932 Throttle (Hell Biker, bearkin); 964 Mauler (Grizzly Enforcer, bearkin); 970 Exhaustia (Hell Biker, skeleton); 974 Cerbie (Hellhound Bouncer, hellhound).
* **accountants, money, paperwork** (Hillvile 4, Hellvile 26): 56 Mintworth (Piggy Banker, human); 239 Penny Oink (Piggy Banker, human); 244 Dimes (Piggy Banker, human); 306 Ledger Lee (Tax Helper, human); 505 Gutterworth (Ghoul Landlord, ghoul); 506 Wagerine (Cacoblob Bookie, cacoblob); 522 Oddsball (Cacoblob Bookie, cacoblob); 531 Spreadsheet (Imp Accountant, imp); 533 Ringaling (Telemarketer, batling); 537 Gamblob (Cacoblob Bookie, cacoblob); 539 Ledgerella (Imp Accountant, imp); 551 Taxfang (Tax Imp, imp); 567 Signhere (Contract Devil, imp); 609 Dotted Line (Contract Devil, imp); 619 Callbacky (Telemarketer Imp, imp); 646 Comma Krak (Imp Accountant, imp); 648 Auditrix (Auditor, imp); 658 Pennyworm (Bookkeeper, ghoul); 680 Fiscalo (Ghoul Accountant, ghoul); 730 Graveley (Ghoul Landlord, ghoul); 742 Eyeballer (Cacoblob Bookie, cacoblob); 749 Queuella (Queue Manager, mummy); 807 Loophole (Contract Devil, imp); 810 Lease Liz (Rent Agent, ghoul); 822 Dialtone (Telemarketer Imp, imp); 887 Loanie (Loan Shark, cacoblob); 897 Mr. Moldry (Ghoul Landlord, ghoul); 938 Evicta (Ghoul Landlord, ghoul); 986 Notary Nick (Contract Devil, imp); 997 Debitt (Imp Accountant, imp).
* **doctors, nurses, care** (Hillvile 22, Hellvile 6): 19 Tuck-In (Daycare Worker, plushie); 23 Pillowpuff (Hug Therapist, plushie); 36 Miss Lulla (Daycare Worker, sheepkin); 60 Snugglesby (Hug Therapist, bearkin); 107 Boo-Boo Bea (Nurse, plushie); 111 Dr. Bloom (Doctor, ghoul); 140 Cogwheel (Robot Doctor, robot); 165 Fluffles (Pet Sitter, foxkin); 168 Midnight (Night Nurse, catfolk); 173 Nurse Fluff (Head Nurse, bunnykin); 194 Kneady Paws (Massage Therapist, bearkin); 224 Patch Plum (Nurse, pupkin); 248 Patchwork (Hug Therapist, plushie); 265 Tender Tuft (Nurse, bunnykin); 278 Dr. Whisker (Vet, catfolk); 300 Kibble (Pet Sitter, bunnykin); 305 Wisp Willow (Night Nanny, ghost); 315 Boolulu (Night Nanny, ghost); 374 Dr. Hollow (Doctor, ghoul); 376 Dr. Molar (Dentist, mousekin); 443 Peekaboo (Night Nanny, ghost); 460 Teddy Ted (Babysitter, bearkin); 517 Flossie (Fang Dentist, ghoul); 542 Sutura (Night Nurse, batling); 625 Drillsby (Fang Dentist, imp); 687 Nurse Leech (Leech Doctor, batling); 910 Midnyx (Night Nurse, ghoul); 941 Plaguey (Plague Doctor, human).
* **teachers, librarians, school** (Hillvile 38, Hellvile 4): 5 Bonejangles (Xylophone Teacher, animatronic); 11 Freckles (High Schooler, bunnykin TEEN); 15 Scoutmaster (Scout Leader, human); 18 Button Nose (Student, plushie KID); 40 Homework (High Schooler, human TEEN); 42 Pip (Student, bunnykin KID); 72 Twinkly (Student, cherub KID); 74 Kaboodle (Student, foxkin KID); 75 Kit Tumble (Student, foxkin KID); 84 Prof. Hoot (Headteacher, owlkin); 93 Scrunchie (High Schooler, foxkin TEEN); 161 Sonata (Music Teacher, owlkin); 166 Campfire (Scout, foxkin KID); 177 Namaste Nya (Yoga Teacher, catfolk); 192 Cubby (Student, bearkin KID); 200 Crayon Fern (Art Teacher, human); 206 Puff Jr (Student, bunnykin KID); 262 Juniper Jay (High Schooler, foxkin TEEN); 281 Mr. Plie (Dance Teacher, human); 283 Owlbert (Teacher, owlkin); 293 Smores (Scout, bearkin KID); 297 Miss Tuttle (Teacher, sheepkin); 301 Trail Mix (Scout, bunnykin KID); 326 Scamper (Student, pupkin KID); 343 Peanutella (Student, catfolk KID); 355 Zen Lily (Yoga Teacher, frogling); 364 Pippa Pop (Student, catfolk KID); 369 Shushana (Ghost Librarian, ghost); 384 Wispy Pages (Ghost Librarian, ghost); 400 Dandy Lion (Student, catfolk KID); 406 Tadpole (Student, frogling KID); 417 Grindpaw (High Schooler, human TEEN); 424 Dewey (Ghost Librarian, ghost); 433 Mimsy (Student, mousekin KID); 441 Boo Radish (Ghost Librarian, ghost); 453 Knotty (Scout, pupkin KID); 455 Mr. Thistle (Teacher, bearkin); 473 Puddlejump (Student, bunnykin KID); 563 Wisp (Student, imp KID); 582 Morguelet (Student, ghoul KID); 597 Bolt (Imp Student, imp KID); 722 Little Ulna (Student, skeleton KID).
* **church folk** (Hillvile 11, Hellvile 5): 77 Father Fuzz (Priest, plushie); 91 Bellwether (Bell Ringer, sheepkin); 142 Hallelujah (Choir Singer, cherub); 195 Brother Bun (Altar Server, human); 261 Seraphina (Choir Director, cherub); 330 Sr. Snugs (Nun, sheepkin); 354 Sr. Lumen (Exorcist, human); 385 Wafer (Altar Server, cherub KID); 394 Sr. Mercy (Nun, bunnykin); 426 Cantor Coo (Organist, owlkin); 458 Angelo (Choir Singer, cherub); 696 Requiem (Doom Choir Singer, batling); 766 Dirgelet (Doom Choir Singer, imp); 778 Mother Nox (High Priestess, imp); 899 Sr. Sorrow (Doom Choir Singer, ghoul); 967 Bellbane (Bell Toller, imp).
* **musicians and performers** (Hillvile 39, Hellvile 14): 3 Maestro Mew (Conductor, catfolk); 5 Bonejangles (Xylophone Teacher, animatronic); 33 DJ Purrple (Radio DJ, catfolk); 53 Pirouette (Ballet Dancer, bunnykin); 64 Squeaker (Clown, plushie); 66 Tippy Toes (Ballet Dancer, mousekin); 71 Hattie Haha (Comedian, plushie); 113 Timpani Tim (Drummer, owlkin); 118 Knock Knock (Comedian, raccoonkin); 125 Fezworth (Stage Magician, foxkin); 142 Hallelujah (Choir Singer, cherub); 146 Shadowpaw (Shadow Puppeteer, bearkin); 160 Cherie Bomb (Pop Idol, cherub); 162 Starla (Pop Idol, human); 180 Harmonica (Busker, human); 183 Bagpipe Bo (Bagpiper, bearkin); 187 Bozzlebee (Clown, human); 211 Strummy (Busker, catfolk); 220 Caboose (Train Conductor, robot); 226 Arabesque (Ballet Dancer, sheepkin); 255 Drama Llama (Actor, catfolk); 259 Clickety (Tap Dancer, cherub); 263 Lullabelle (Lullaby Singer, sheepkin); 267 Mochi Mochi (Pop Idol, bunnykin); 289 Rimshot (Garage Drummer, foxkin TEEN); 292 Buckaroo (Rodeo Clown, bearkin); 319 Juggles (Juggler, human); 328 Choo Choo (Train Conductor, pupkin); 340 Marionetta (Puppeteer, human); 373 Mitts (Puppeteer, plushie); 383 Abraca (Stage Magician, raccoonkin); 393 Silent Sid (Mime, human); 429 Prestochi (Stage Magician, foxkin); 436 Fox Trotter (Backup Dancer, foxkin); 447 Glitterbun (Backup Dancer, bunnykin); 449 Chuckles (Comedian, foxkin); 458 Angelo (Choir Singer, cherub); 462 Giggles (Clown, human); 465 Encore (Actor, foxkin); 501 Honkers (Creepy Clown, imp); 587 Shriekra (Shriek Vocalist, imp); 599 Rattleby (Haunted House Actor, skeleton); 605 DJ Echo (Nightclub DJ, batling); 612 Squeakbeat (Nightclub DJ, batling); 622 Mr. Jinglez (Creepy Clown, skeleton); 696 Requiem (Doom Choir Singer, batling); 766 Dirgelet (Doom Choir Singer, imp); 812 Flutterby (Dancer, batling); 818 Blastbeat (Doom Drummer, skeleton); 841 Giggleguts (Creepy Clown, ghoul); 845 Torchlight (Torch Singer, catfolk); 899 Sr. Sorrow (Doom Choir Singer, ghoul); 919 Wingding (Nightclub DJ, batling).
* **artists and makers** (Hillvile 34, Hellvile 10): 13 Rivet (Head Welder, imp); 28 Rainbow Ewe (Rainbow Painter, sheepkin); 29 Bluebell (Florist, bunnykin); 46 Shutterbug (Photographer, foxkin); 69 Prof. Fizz (Inventor, mousekin); 79 Sweetpea (Florist, mothkin); 85 Paintpaw (Painter, foxkin); 105 Chisel (Sculptor, human); 133 Mabel Quilt (Quilt Master, mousekin elder); 135 Torchy (Welding Apprentice, pupkin); 153 Mme. Velvet (Tailor, catfolk); 155 Hemsley (Tailor, human); 175 Cryptkin (Cemetery Gardener, human); 191 Loomie (Weaver, mousekin); 193 Hammerbelle (Carpenter, bearkin); 219 Anvilla (Blacksmith, human); 221 Marigold (Florist, sheepkin); 233 Clayton (Potter, human); 245 Sunset Sam (Painter, human); 271 Sparkplug (Welding Apprentice, raccoonkin); 285 Snapshot (Photographer, catfolk); 291 Yoyolanda (Toymaker, bearkin); 311 Tinker Toby (Toymaker, human); 312 Plank (Carpenter, bearkin); 313 Shingle (Carpenter, bearkin); 353 Topiary (Hedge Sculptor, frogling); 358 Tweedle (Tailor, catfolk); 359 Sprouty (Gardener, bearkin); 360 Clover Moss (Gardener, mousekin); 366 Shakeshot (Photographer, bunnykin); 371 Petunia (Florist, bunnykin); 415 Mulch (Gardener, frogling); 468 Gouache (Painter, foxkin); 483 Granny Purl (Retired Knitter, bearkin elder); 509 Inkfang (Tattoo Artist, ghoul); 595 Anvil (Blacksmith, imp); 677 Hoopla (Piercer, batling); 740 Mama Ink (Tattoo Artist, ghoul); 777 Needlepoint (Tattoo Artist, ghoul); 804 Granny Grit (Curse Knitter, ghoul elder); 825 Spikeworth (Spike Tailor, batling); 846 Pokey (Piercer, imp); 863 Flashfire (Flash Painter, hellhound); 968 Tribalina (Tattoo Artist, hellhound).
* **farmers, fishers, outdoors** (Hillvile 16, Hellvile 3): 35 Haybale (Farmer, plushie); 48 Capt. Whisk (Fisher, catfolk); 82 Lily Lou (Lily Farmer, frogling); 120 Farmer Bram (Farmer, bearkin); 121 Honeysuckle (Beekeeper, bearkin); 122 Turnip Twin (Farm Helper, bearkin KID); 148 Trekkie (Hiker, foxkin); 176 Nimbus (Cloud Shepherd, sheepkin); 182 Appleby (Orchard Keeper, human); 213 Wanderlust (Hiker, human); 246 Mackerel (Fisher, raccoonkin); 309 Cumulus (Cloud Shepherd, sheepkin); 324 Moo Lissa (Dairy Farmer, pupkin); 380 Fluffington (Cloud Shepherd, sheepkin); 405 Chanterelle (Forager, foxkin); 492 Switchback (Hiker, foxkin); 802 Thornton (Thorn Farmer, frogling); 908 Mossmouth (Thorn Farmer, frogling); 985 Bramblefang (Thorn Farmer, hellhound).
* **shopkeepers and sellers** (Hillvile 14, Hellvile 9): 22 Seashelly (Shell Seller, catfolk); 130 Wormsby (Bait Seller, bearkin); 141 Mango Tango (Smoothie Vendor, foxkin); 308 Larkspur (Seed Seller, foxkin); 377 Bargain Bun (Shopkeeper, bunnykin); 381 Coupon Kay (Shopkeeper, human); 390 Scanna (Cashier, robot); 421 Shelfie (Stock Clerk, robot); 427 Velvetine (Candle Shop Owner, batling); 434 Twopence (Shopkeeper, mousekin); 451 Neapolitan (Ice Cream Seller, pupkin); 466 Breezy (Kite Seller, human); 488 Scoops (Ice Cream Seller, sheepkin); 498 Coconutty (Smoothie Vendor, pupkin); 590 Tonic Todd (Snake Oil Seller, foxkin); 700 Haloh No (Halo Pawnbroker, mothkin); 747 Planchette (Spirit Board Seller, imp); 782 Gnawbert (Sewer Merchant, mousekin); 833 Wrappy (Bandage Merchant, mummy); 842 Whiskerton (Sewer Merchant, mousekin); 882 Ratatat (Sewer Merchant, mousekin); 895 Sewerella (Sewer Merchant, mousekin); 903 Dreadie (Gloom Merchant, mothkin).
* **cleaners, diggers, drivers** (Hillvile 9, Hellvile 16): 186 Floaty (Parade Float Driver, plushie); 220 Caboose (Train Conductor, robot); 277 Skipjack (Ferry Captain, bearkin); 279 Goober (Janitor, slime); 328 Choo Choo (Train Conductor, pupkin); 347 Scoop Scoot (Reporter, owlkin); 467 Dustin (Cleaning Bot, robot); 476 Breaking (Reporter, human); 496 Gloop (Janitor, slime); 547 Mopsworth (Sin Bin Janitor, slime); 574 Pickaxe Pam (Sulfur Digger, skeleton); 638 Brushfire (Brimstone Sweeper, ghoul); 650 Gunkle (Sin Bin Janitor, slime); 653 Diggsby (Grave Digger, skeleton); 688 Slagbear (Lava Miner, bearkin); 698 Plotsworth (Grave Digger, hellhound); 744 Binny (Sin Bin Janitor, skeleton); 793 Dustpan Dot (Sin Bin Janitor, hellhound); 836 Bog Bert (Sludge Plumber, frogling); 896 Cindersmith (Lava Miner, hellhound); 906 Plungerella (Sludge Plumber, slime); 913 Sludgy (Sludge Plumber, slime); 934 Sweepy (Crypt Sweeper, hellhound); 940 Shovelle (Grave Digger, hellhound); 978 Obsidia (Lava Miner, skeleton).
* **vape and smoke trade** (Hillvile 0, Hellvile 28): 502 Lady Smog (Cloud Courtier, cacoblob); 510 Cloudzilla (Vape Lord, imp); 523 Condenser (Cloud Engineer, robot); 532 Capt. Cumul (Cloud Captain, skeleton); 536 Cherubim (Cloud Dropout, cherub); 579 Puffina (Vape Clerk, batling); 589 Vapor Vinny (Vape Lord, ghoul); 604 Shackles (Vapor Pumper, hellhound); 635 Blazeguard (Vapor Knight, hellhound); 639 Smokevelvet (Smoke Siren, batling); 656 Ashknight (Vapor Knight, skeleton); 666 Vex (Cloud Nine Owner, foxkin); 675 Hypebat (Cloud Promoter, batling); 684 Brimhelm (Vapor Knight, imp); 697 Smogette (Cloud Chaser, hellhound); 701 Ploddy (Cloud Hauler, raccoonkin); 704 Coughlotte (Cloud Courtier, batling); 707 Wheezle (Smoke Trickster, batling); 709 Haze (Vape Clerk, foxkin); 764 Hookah Hex (Vape Lord, imp); 788 Hazey (Smoke Herald, imp); 790 Chancellor (Vapor Chancellor, ghoul); 832 Mistral (Vape Clerk, catfolk); 859 Smokeblind (Smoke Bomber, batling); 888 Dame Scorch (Smoke Lancer, imp); 921 Lullabane (Smoke Siren, ghost); 948 Puffcake (Vape Lord, batling); 961 Smogsalot (Vapor Knight, hellhound).
* **pirates, cultists, petty crime** (Hillvile 0, Hellvile 28): 500 Scallywag (Sulfur Pirate, imp); 512 Vesper (Cultist, ghoul); 549 Ninjette (Night Thief, batling); 576 Lady Litter (Petty Villain, raccoonkin); 623 Swindlefox (Con Fox, foxkin); 626 Hoodsworth (Cultist, imp); 647 Gelatina (Slime Gangster, slime); 662 Snatchworth (Petty Villain, ghoul); 690 Moonchild (Cultist, mothkin); 714 Splatz (Slime Gangster, slime); 716 Cheddarlock (Cheese Smuggler, mousekin); 735 Dr. Meanie (Petty Villain, human); 745 Bro. Ashe (Cultist, mothkin); 759 Foxglove (Con Fox, foxkin); 768 Barnaby (Sulfur Pirate, raccoonkin); 783 Bonebeard (Sulfur Pirate, skeleton); 800 Honeygrab (Honey Smuggler, bearkin); 803 Sandwichula (Sandwich Thief, ghoul); 821 Squeakthief (Petty Villain, imp); 857 Glorp (Slime Gangster, slime); 883 Candlenab (Candle Thief, mothkin); 915 Bandito (Trash Bandit, raccoonkin); 916 Rummage (Raccoon Burglar, raccoonkin); 917 Masky (Trash Bandit, raccoonkin); 918 Scraps (Trash Bandit, raccoonkin); 925 Slickpaw (Con Fox, foxkin); 981 Carrotslash (Carrot Bandit, bunnykin); 991 Chameleo (Con Fox, foxkin).
* **retired and grandparents** (Hillvile 11, Hellvile 9): 27 Oma Fluff (Grandma, sheepkin elder); 88 Grampy Bean (Grandpa, human elder); 134 Gramps Moss (Retired Sailor, pupkin elder); 152 Gran Tabby (Grandma, catfolk elder); 228 Auntie Ammo (Retired Marine, human elder); 257 Biscuit Bo (Retiree, pupkin elder); 336 Sarge Snoot (Retired Marine, pupkin elder); 461 Old Valour (Retired Hero, bearkin elder); 477 Grizzle Gil (Retired Hero, human elder); 480 Gran Toffee (Grandma, mousekin elder); 483 Granny Purl (Retired Knitter, bearkin elder); 598 Nana Clank (Retired Riveter, imp elder); 600 Grimgramps (Retired Reaper, skeleton elder); 627 Rickets (Fossil Elder, skeleton elder); 674 Grandmummy (Crypt Granny, mummy elder); 721 Bonesworth (Retiree, skeleton elder); 817 Marrowmere (Fossil Elder, skeleton elder); 872 Old Bones (Fossil Elder, skeleton elder); 911 Nana Necro (Crypt Granny, ghoul elder); 920 Batty Betty (Crypt Granny, batling elder).
* **ghost and graveyard jobs** (Hillvile 10, Hellvile 20): 109 Hauntessa (Haunted Housekeeper, ghost); 138 Fortunabot (Fortune Machine, robot); 201 Madame Moth (Fortune Teller, mothkin); 369 Shushana (Ghost Librarian, ghost); 378 Crystalla (Fortune Teller, human); 384 Wispy Pages (Ghost Librarian, ghost); 411 Omenia (Fortune Teller, ghost); 424 Dewey (Ghost Librarian, ghost); 441 Boo Radish (Ghost Librarian, ghost); 478 Spookums (Ghost Tour Guide, ghost); 543 Hexagonia (Hex Witch, imp); 548 Creakster (Jump Scarer, ghoul); 555 Mr. Solemn (Undertaker, human); 562 Pa Gloom (Crypt Keeper, imp); 575 Shriekie (Jump Scarer, ghost); 593 Newtlie (Hex Witch, human); 599 Rattleby (Haunted House Actor, skeleton); 600 Grimgramps (Retired Reaper, skeleton elder); 632 Boolander (Jump Scarer, ghoul); 641 Static (Static Ghost, ghost); 653 Diggsby (Grave Digger, skeleton); 674 Grandmummy (Crypt Granny, mummy elder); 676 Coffinella (Coffin Maker, ghoul); 698 Plotsworth (Grave Digger, hellhound); 736 Grizelda (Hex Witch, human); 828 Mortimer (Undertaker, human); 911 Nana Necro (Crypt Granny, ghoul elder); 920 Batty Betty (Crypt Granny, batling elder); 934 Sweepy (Crypt Sweeper, hellhound); 940 Shovelle (Grave Digger, hellhound).

A job is text only. The outfit is what shows. Adults and elders who wear a work outfit:

* Chef hat: 1 Nana Puddin, 101 Omelette, 143 Tipsy Toes, 181 Fondant, 256 Saucy, 335 Sourdoe, 438 Crumpet, 479 Scone, 566 Charlotte, 669 Scorchmello, 706 Lavalina, 767 Ghostpepper, 775 Toastie, 838 Crispin, 914 Ashcake, 971 Charbroil.
* Nurse top: 107 Boo-Boo Bea, 168 Midnight, 173 Nurse Fluff, 224 Patch Plum, 265 Tender Tuft, 542 Sutura, 687 Nurse Leech, 726 Stitchella, 910 Midnyx, 941 Plaguey.
* Maid top (the dress with a white apron): 210 Cortado, 273 Espresso, 905 Espressoul, 966 Fizzlebone.
* Priest top: 77 Father Fuzz, 195 Brother Bun, 394 Sr. Mercy.
* Lab coat: 24 Dr. Quark, 68 Zoey Zoo, 96 Barkley, 103 Cosmo Hoot, 111 Dr. Bloom, 165 Fluffles, 179 Lunette, 243 Pillsby, 270 Dr. Fennec, 344 Eureka, 374 Dr. Hollow, 459 Flaskia, 503 Igorina, 517 Flossie, 523 Condenser, 556 Dr. Frankly, 625 Drillsby, 644 Weldra, 668 Splicey, 831 Toothina, 834 Mousetrap, 848 Bloodbank, 853 Dr. Gurney, 926 Prof. Ick, 936 Molarbane, 950 Zappo, 955 Scalpelia.
* Armour: 9 Dame Fluff, 86 Valkyrie, 116 Mecha Mo, 171 Bordercake, 327 Lookout Lou, 336 Sarge Snoot, 339 Peekster, 345 Sir Cuddle, 388 Captain Paw, 487 Con Queen, 610 Gatebone, 805 Watchtower, 876 Ruin-3000, 881 Sentrina.
* Spacesuit: 50 Nebula Nell, 397 Comet Tail.
* Hazmat suit: 69 Prof. Fizz, 521 Squeakvent, 719 Dr. Fumes, 738 Beakerella, 779 Prongs, 806 Ventra.
* Suit (the first fourteen): 0 Mayor Giggs, 3 Maestro Mew, 7 Fiddlestick, 56 Mintworth, 57 Drizzle, 71 Hattie Haha, 73 Crumbelina, 102 Parfait, 110 Millie Moo, 118 Knock Knock, 125 Fezworth, 137 Couture Kit, 156 Steam Stan, 184 Houdina ....

The roster was seeded from 193 archetypes, which are ready-made crowd groups (the `archetype` field).

* Hillvile archetypes and their sizes: town_hall 6, bakery 7, bathhouse 4, orchestra 6, picnic 4, museum 5, lostfound 4, gamers 6, knights 5, royalty 5, teens 7, lamplighters 5, workshop 5, scouts 6, bedtime 4, balloonists 4, kids 12, daycare 4, mascots 4, beachvendors 4, hugtherapy 5, scientists 6, grannies 6, cloudshepherds 5, florist 6, judges 4, bookshop 5, library 6, lofi 5, wellness 4, farmers 6, skaters 5, candy 5, slimes 5, groomers 4, photographers 4, influencers 5, fishers 4, astronomers 5, cupids 5, ballet 5, theatre 5, bankers 5, news 5, circus 6, boba 4, weddings 4, firefighters 5, emoteens 5, bots 5, vets 6, cafe 6, comedians 5, church 6, crafters 5, divers 4, teachers 6, painters 6, grandpas 5, halorepair 4, choir 5, kites 4, nappers 5, mail 5, crossing 5, brimstonebites 5, cheer 5, nurses 5, goodghosts 5, tailors 5, hospital 5, lifeguards 5, hikers 5, cosplayers 5, magicians 5, toddlers 5, noodles 4, carnival 4, teahouse 5, puppeteers 4, foragers 5, trains 5, idols 6, wallwatch 4, sweetgoths 7, buskers 5, builders 5, fortune 4, homebodies 10, rangers 5, wizards 4, heroes 5, sailors 5, toyshop 4, ranch 5, shopkeepers 6, gardeners 6, icecream 4.
* Hellvile archetypes and their sizes: sulfur_pirates 6, creepy_clowns 5, vapula_court 6, mad_science 6, bone_ball 4, ghoul_landlords 6, caco_bookies 6, poltergeists 5, parking 4, tattoo_imps 5, vape_lords 6, doom_band 6, cultists 7, cafe_inferno 5, dmv 6, goth_stylists 4, killer_bunnies 5, hell_dentists 4, butchers 4, hellhound_bouncers 7, hell_gym 6, vape_lab 5, fake_psychics 4, gate_laborers 12, telemarketers 5, hex_witches 6, skeleton_clerks 8, imp_brats 6, imp_accountants 8, vapor_knights 6, sludge_plumbers 5, bone_jesters 5, fallen_angels 5, hell_nobles 5, night_nurses 4, soul_brokers 4, sin_bin 6, scare_actors 5, shadow_ninjas 4, gate_guards 6, junkyard 5, undertakers 4, doom_bots 4, hell_parents 10, graffiti 5, burnt_bakers 5, contract_devils 6, lava_miners 6, mummies 5, punk_band 5, petty_villains 7, tickle_fiends 4, edgy_teens 8, cloud_nine 6, batwing_fryers 4, moth_goths 5, black_cats 6, con_foxes 6, shock_radio 4, rivet_family 4, fossil_elders 5, bat_club 6, bat_couriers 5, skate_punks 5, horn_polishers 4, fly_demons 4, rent_collect 4, sour_candy 4, black_sheep 5, hell_hospital 5, dice_fiends 5, sewer_mice 6, doom_influencers 4, hell_bikers 6, smoke_sirens 4, toads 4, torment_eng 5, slime_gang 5, arcade_goblins 5, piercers 3, grave_diggers 5, owl_insomniacs 4, hell_chefs 6, grizzlies 5, crypt_grannies 5, bullies 5, hellpups 6, doom_choir 5, goth_gremlins 6, lava_spa 4, glitch_hackers 5, eldritch 4, thorn_farmers 5, guard_dogs 4, raccoon_bandits 6.

---

## 3. The show's cast data

Files: `show/series/cast.shw` (who appears), `show/series/looks/cast.shw` (named looks),
`show/series/looks/crowds.shw` (crowd sets), `show/series/looks/storybook.shw` (the crayon flashback).
The format is documented in `show/tools/showtk/art/cast/lookdata.py:1-54`.

They hold 26 characters, 34 looks and 8 crowd sets. This part decoded them with the
show's own resolver into `show/build/cast_models/cast_looks.json`.

**The show's validator does not run today.** `python3 -m showtk.art.cast.lookdata` stops with
"resident.h: DoomoLook has 37 fields, expected 48". The cause: `show/tools/showtk/art/cast/catalog.py:127` reads the look's field order with a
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

| id | show age, tags | game citizen | show look (species fur; eyes; hair; outfit; extras) | pilot rig today |
|---|---|---|---|---|
| `sunny` | adult SILENT,LEAD | none | bunnykin HONEY; ROUND TEAL eyes; hair MESSY HONEY; HOODIE MINT, PANTS NAVY | bunny, BONE fur, SKY jacket, ROSE accent, a tuft, SKY iris (`pilot_proof/rig.c:1184`) |
| `pet` | adult PET | none | slime BUBBLEGUM; DOT HONEY eyes; bald; no top | `rig_pet_draw`: a MINT hatchling wearing its BONE shell cap (`pilot_proof/rig.c:1225-1237`) |
| `mayor` | adult | 0 Mayor Giggs, adult turkey; 6 fields changed | owlkin PEACH; ROUND SKY eyes; beard WIZARD; SUIT TEAL, PANTS CHARCOAL, hat TOP_HAT LAVENDER, BOWTIE MAGENTA | its own turkey: TEAL coat, LAVENDER hat, MAGENTA band and bow (`pilot_proof/mayor.c:68-91`) |
| `nana` | adult | 1 Nana Puddin, elder sheepkin; 3 fields changed | sheepkin WHITE; HAPPY_ARC CHOCOLATE eyes; hair CURLY WHITE; MAID PEACH, LONG_SKIRT CARAMEL, hat CHEF WHITE, GLASSES CHOCOLATE | sheep, BONE wool, LAVENDER knit, ROSE accent, apron, glasses, horns (`pilot_proof/rig.c:1188`) |
| `pip` | child KID | 42 Pip, child bunnykin; 6 fields changed | bunnykin WHITE; ANIME SKY eyes; hair MESSY WHITE; OVERALLS TANGERINE, hat CAP TANGERINE | bunny (scale 0.55, head +7%), WHITE fur, SKY outfit, LEMON accent, sash, Mr. Flops (`pilot_proof/rig.c:1185`) |
| `fuzz` | adult | 77 Father Fuzz, adult plushie; 1 field changed | plushie CARAMEL; BUTTON JET eyes; bald; PRIEST JET, ROBE JET, ROSARY LEMON; aura SPARKLES | bear, CARAMEL fur, CHARCOAL outfit, collar, satchel, robe (`pilot_proof/rig.c:1186`) |
| `bonejangles` | adult | 5 Bonejangles, adult animatronic; 1 field changed | animatronic SILVER; HOLLOW CHARTREUSE eyes; bald; no top, PANTS HONEY, BOWTIE ROSE | its own skeleton figure in BONE (`pilot_proof/cast.c:107`) |
| `clinker` | adult VOICE_ONLY | 753 Clinker, adult skeleton; same 48 bytes | skeleton SILVER; LASHES LEMON eyes; bald; OVERALLS JET, CARGO GRAPE, hat CAP BONE, GAS_MASK BONE |  |
| `bloom` | adult | 111 Dr. Bloom, adult ghoul; 7 fields changed | ghoul MINT; DROOPY ROSE eyes; hair BOB ROSE; NURSE LAVENDER, PANTS LAVENDER, GLASSES TEAL; horns SPIRAL | ghoul, MINT, BUBBLEGUM scrubs, GRAPE accent, stethoscope, bun, one fang (`pilot_proof/rig.c:1187`) |
| `steamy` | adult | 2 Steamy, adult frogling; 2 fields changed | frogling TEAL; ANIME JET eyes; bald; MAID SKY, hat BUCKET LEMON; aura BUBBLES | frog, LIME, CYAN outfit, LEMON accent, scarf, towel, spots (`pilot_proof/rig.c:1189`) |
| `kevin` | adult | none | human SKIN_TAN; ROUND FOREST eyes x3; beard STUBBLE; OVERALLS SKY, PANTS NAVY | cat, HONEY, TEAL outfit, CHERRY accent, third eye, scarf, whiskers, spots (`pilot_proof/rig.c:1191`) |
| `hattie` | adult | 71 Hattie Haha, adult plushie; 1 field changed | plushie SKY; BUTTON TEAL eyes; bald; SUIT SKY, PANTS CHERRY, hat BERET CHERRY | plush, ROSE, GRAPE outfit, LEMON accent, bow, patch, one button eye (`pilot_proof/rig.c:1190`) |
| `lulla` | adult | 36 Miss Lulla, adult sheepkin; 5 fields changed | sheepkin WHITE; SLEEPY GRAPE eyes; hair CURLY HONEY; SWEATER LEMON, PANTS SKY, TEDDY SKY |  |
| `mascotty` | adult SILENT | 106 Mascotty, adult bunnykin; 12 fields changed | bunnykin PEACH; WIDE COBALT eyes; bald; OVERALLS ROSE | mascot, WHITE, SKY outfit, BUBBLEGUM accent (`pilot_proof/rig.c:1192`) |
| `grampy` | adult | 88 Grampy Bean, elder human; same 48 bytes | human SKIN_UMBER; DROOPY CARAMEL eyes x1; beard FULL_BEARD; SWEATER_VEST FOREST, PANTS BONE, BOWTIE BONE |  |
| `rivet` | adult SILENT | 13 Rivet, adult imp; 3 fields changed | imp TANGERINE; ROUND LEMON eyes; hair SIDE_SHAVE JET; OVERALLS NAVY, hat MARINE_HELMET CHARCOAL, GAS_MASK CHARCOAL; horns NUBS |  |
| `hellvile_hand` | adult SILENT,HELLVILE | none | imp CHARCOAL; ROUND HONEY eyes; hair MESSY CARAMEL; SWEATER RUST, SHORTS SKY |  |
| `young_giggs` | child KID,SILENT | none | turkey SKIN_PEACH; ROUND SKY eyes; hair WILD WHITE; TSHIRT SKY, SHORTS NAVY |  |
| `young_imp` | child KID,SILENT | none | imp CHERRY; ROUND LEMON eyes; hair MESSY CHARCOAL; TSHIRT LEMON, SHORTS RUST; horns NUBS |  |
| `fluffy` | adult SILENT,PET | none | slime WHITE; DOT HONEY eyes; bald; no top |  |
| `cloud_lady` | adult SILENT,SILHOUETTE | none | ghost LAVENDER; GLOW VAPE_PURPLE eyes; hair WAVY LAVENDER; no top |  |
| `crowned_shadow` | adult SILENT,SILHOUETTE | none | cacoblob GRAPE; GLOW HONEY eyes; hair MESSY CARAMEL; CLOAK GRAPE, SHORTS SKY, hat CROWN LEMON |  |
| `puff_demon` | adult DEMON | none | cacoblob CHERRY; ROUND LIME eyes x1; hair MESSY CARAMEL; no top |  |
| `grumbleguts` | adult SILENT_IN_101 | 729 Grumbleguts, adult imp; same 48 bytes | imp CHERRY; LASHES LEMON eyes; bald; CROP_TOP JET, SHORTS JET, CHAINS SILVER; horns DEVIL_TALL, wings BAT, aura HEARTS |  |

### 3.1 The lead and the pet

#### Sunny (`sunny`)

* **Cast line** (`show/series/cast.shw:27`): look `look:sunny`; age `adult`; tags `SILENT,LEAD`; kinds `bust,figure,chibi,fighter,model3d`; voice `none`; squash `plush:34`; phase 12.
* **Cast note:** "silent; ears lag the head 2 f; the only character who stands still on purpose"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:22`): `base=SPECIES_BUNNYKIN`, `age=adult`. Note in the file: "the lead; acts with ears, eyes, posture"
* **The show look in words:** species BUNNYKIN; body AVERAGE, height 8, build 7; skin / fur HONEY; head MOCHI, size 13; eyes ROUND in TEAL (size 10, spacing 8, height 8, tilt 8, count 2); brows THIN (height 8); nose BUTTON (size 6); mouth FLAT (size 6), fangs 0; cheeks BLUSH; hair MESSY in HONEY, highlight NONE; facial hair NONE; ears BUNNY; no horns (horn fields BONE, size 7); tail BUNNY, wings NONE, halo NONE; marking FUR_MUZZLE in BONE; aura NONE; top HOODIE in MINT; print SOLID (print colour WHITE); bottom PANTS in NAVY; shoes SNEAKERS in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `0f000807130b0d01110a0808080201080206020600190bff0008001c07050000101c01020f01150100000c000f000000`
* **Design notes in the file** (`show/series/looks/cast.shw:17-21`): "SUNNY (they), a young adult bunnykin, silent;
  'ears that notice everything'. Not in the roster (the game's protagonist is the player's own resident), so built
  from the species. Honey fur, mint travel hoodie: warm, readable next to Pip (white, sky) and Mascotty (pink). Rest
  mouth is MOUTH_FLAT: a closed, quiet mouth (Sunny never speaks; expressions still override it)."
* **The game's Sunny** is a different record: section 1.12. Picture: `sheets_01_named_cast/heroes.png`.

#### The pet (`pet`)

* **Cast line** (`show/series/cast.shw:30`): look `look:pet`; age `adult`; tags `PET`; kinds `sprite,figure,bust,chibi`; voice `pet`; squash `plush:34`.
* **Cast note:** "pet_render form 0 (Mochiblob) from the hatch; egg = pet:-1; horn nubs by morning (T-2) = pet:12 Impkin; never harmed; says only beep."
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:191`): `base=SPECIES_SLIME`, `age=adult`, tags `PET`. Note in the file: "Mochiblob as a slime figure; says only beep"
* **The show look in words:** species SLIME; body AVERAGE, height 3, build 12; skin / fur BUBBLEGUM; head ROUND, size 14; eyes DOT in HONEY (size 10, spacing 7, height 8, tilt 8, count 2); brows NONE (height 7); nose NONE (size 6); mouth CAT (size 6), fangs 0; cheeks BLUSH; hair BALD (hair colour field CARAMEL, highlight NONE); facial hair NONE; ears NONE; no horns (horn fields BONE, size 7); tail NONE, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; no top (top colour BUBBLEGUM); print SOLID (print colour WHITE); no bottom (colour SKY); shoes BARE in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `0500030c0f000e000b0a0708080200070006050600001bff0001001c07000000000001000700130000000c000f000000`
* **Design notes in the file** (`show/series/looks/cast.shw:187-190`): "THE PET (Mochiblob, pet_render form 0): a
  round pink mochi slime, dot eyes, cat mouth. The game's pet engine isn't linked into show.exe, so the pet is a
  DoomoLook figure built from the slime body ... Small: height 3 so it reads as a pet beside Sunny."
* The game's own pet forms are in section 1.11. The game's Mochiblob has a smile, not a cat mouth, and no colour.

### 3.2 The speaking roles

#### Mayor Giggs (`mayor`)

* **Cast line** (`show/series/cast.shw:34`): look `look:mayor`; age `adult`; tags `none`; kinds `bust,figure,chibi,model3d`; voice `mayor`; squash `plush:22`; phase 39.
* **Cast note:** "v2 TURKEY (show part set): wattle, snood, tufts and tail fan wobble on the fx clock (secondary motion), hat lags 2 f on takes; FREEZE stops them; no halo, no wings"
* **Game citizen:** `roster=0`, "Mayor Giggs", Mayor of Hillvile, pronoun HE, life stage adult, traits HOLY, flags STORY_NPC. Bio: "Laughs at his own speeches. So does everyone else." (`core/data/roster/hillvile_000.txt:19`).
* **Look block** (`show/series/looks/cast.shw:56`): `base=SPECIES_OWLKIN`, `age=adult`. Note in the file: "turkey Mad-Hatter mayor (show part set: show/art/parts/show_parts.c)"
* **The show look in words:** species OWLKIN; body LANKY, height 10, build 5; skin / fur PEACH; head ROUND, size 8; eyes ROUND in SKY (size 6, spacing 10, height 0, tilt 8, count 2); brows THICK (height 8); nose NONE (size 8); mouth BEAK (size 10), fangs 0; cheeks none; hair BALD (hair colour field SILVER, highlight NONE); facial hair WIZARD; ears NONE; no horns (horn fields BONE, size 10); tail FEATHER_FAN, wings NONE, halo NONE; no marking (marking colour CHERRY); aura NONE; top SUIT in TEAL; print SOLID (print colour GRAPE); bottom PANTS in CHARCOAL; shoes CLAWS in TANGERINE; hat TOP_HAT in LAVENDER; accessory BOWTIE in MAGENTA.
* **Differences from the game's roster record 0** (game value -> show value), 6 of 48 fields: `species` TURKEY -> OWLKIN, `skin` SKIN_PEACH -> PEACH, `hair` WILD -> BALD, `hair_color` WHITE -> SILVER, `facial_hair` NONE -> WIZARD, `pattern_color` MAGENTA -> GRAPE. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `17020a051000080113060a000802020800080e0a000001ff0701001c0a0f0000000400051101020b0903160619000017`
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

* **Cast line** (`show/series/cast.shw:37`): look `look:nana`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `nana`; squash `wool:30`; phase 92.
* **Cast note:** "recovers over 3 f (wool absorbs)"
* **Game citizen:** `roster=1`, "Nana Puddin", Head Baker, pronoun SHE, life stage elder, traits ELDER, flags STORY_NPC. Bio: "Bakes for the whole town. Hums while the dough rises." (`core/data/roster/hillvile_000.txt:44`).
* **Look block** (`show/series/looks/cast.shw:72`): `base=roster:1`, `age=adult`. Note in the file: "baker's apron = TOP_MAID (the engine's white apron)"
* **The show look in words:** species SHEEPKIN; body ROUND, height 4, build 12; skin / fur WHITE; head MOCHI, size 13; eyes HAPPY_ARC in CHOCOLATE (size 10, spacing 9, height 7, tilt 8, count 2); brows DOTS (height 9); nose BUTTON (size 6); mouth SMILE (size 14), fangs 0; cheeks BLUSH,DIMPLES; hair CURLY in WHITE, highlight NONE; facial hair NONE; ears SHEEP; no horns (horn fields WHITE, size 6); tail SHEEP_PUFF, wings NONE, halo NONE; marking FUR_MUZZLE in BONE; aura NONE; top MAID in PEACH; print POLKA (print colour WHITE); bottom LONG_SKIRT in CARAMEL; shoes SLIPPERS in ROSE; hat CHEF in WHITE; accessory GLASSES in CHOCOLATE.
* **Differences from the game's roster record 1** (game value -> show value), 3 of 48 fields: `mouth_size` 9 -> 14, `top` SWEATER -> MAID, `aura` HEARTS -> NONE. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `1501040c080b0d051a0a0907080208090206000e000b00ff000c0000060d0000101c411308041b07060f00011a000200`
* **Design notes in the file** (`show/series/looks/cast.shw:69-71`): "NANA PUDDIN, festival baker: 'all wool and
  flour, wipes her paws on her apron'. TOP_MAID is the catalogue's dress with a white apron and a waist bow; her own
  peach and polka dots carry over, chef hat and glasses kept."
* Her roster trait is ELDER. The game draws her with silver hair and a white highlight. The show draws the saved
  look: white hair.

#### Pip (`pip`), a child

* **Cast line** (`show/series/cast.shw:39`): look `look:pip`; age `child`; tags `KID`; kinds `bust,figure,chibi`; voice `pip`; squash `plush:34`; phase 145.
* **Cast note:** "hard limit 3: filter on, no innuendo, no gore, never in reach of the possessed; ears lag 2 f, Mr. Flops 3 f"
* **Game citizen:** `roster=42`, "Pip", Student, pronoun THEY, life stage child, traits KID, flags STORY_NPC. Bio: "Lost their bunny plush, Mr. Flops. Very brave about it." (`core/data/roster/hillvile_000.txt:909`).
* **Look block** (`show/series/looks/cast.shw:81`): `base=roster:42`, `age=child`, tags `KID`. Note in the file: "patrol cap + hi-vis bib; Mr. Flops = prop gen:mr_flops"
* **The show look in words:** species BUNNYKIN; body TINY, height 1, build 8; skin / fur WHITE; head MOCHI, size 15; eyes ANIME in SKY (size 14, spacing 9, height 8, tilt 7, count 2); brows WORRIED (height 8); nose BUTTON (size 5); mouth POUT (size 12), fangs 0; cheeks BLUSH,FRECKLES; hair MESSY in WHITE, highlight NONE; facial hair NONE; ears BUNNY; no horns (horn fields WHITE, size 9); tail BUNNY, wings NONE, halo NONE; marking FUR_TIPPED_EARS in BUBBLEGUM; aura NONE; top OVERALLS in TANGERINE; print SOLID (print colour WHITE); no bottom (colour SKY); shoes SNEAKERS in LEMON; hat CAP in TANGERINE; no accessory (colour WHITE).
* **Differences from the game's roster record 42** (game value -> show value), 6 of 48 fields: `mouth_size` 10 -> 12, `top_color` SKY -> TANGERINE, `hat` NONE -> CAP, `hat_color` WHITE -> TANGERINE, `accessory` BACKPACK -> NONE, `accessory_color` LEMON -> WHITE. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `0f040108080b0f02130e09080702040802050a0c001900ff00080000090500001607030a090013010c01090000000000`
* **Design notes in the file** (`show/series/looks/cast.shw:76-80`): "PIP (they, a child, KID): JUNIOR FESTIVAL
  PATROL. The patrol sash is the hi-vis tangerine overall bib and a matching patrol cap (the catalogue has no sash).
  ART review: Mr. Flops is a toy BUNNY with one floppy ear (script cast list), and ACC_TEDDY draws a bear, so Pip
  carries no accessory part; Mr. Flops is the prop gen:mr_flops in Pip's paws".
* **Mr. Flops** is a prop, not a look: `show/art/gen/props.py:401-420`, 12x16 pixels, white, one ear up and one
  folded down, bubblegum inner ear and nose, two jet dot eyes, a pink outline.
* In the game Pip is stage CHILD, so the game draws height 3 (from the saved 1), nose at most 4 and mouth at most 8.

#### Father Fuzz (`fuzz`)

* **Cast line** (`show/series/cast.shw:42`): look `look:fuzz`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `fuzz`; squash `plush:34`; phase 198.
* **Cast note:** "a hug squashes the one hugged, not Fuzz"
* **Game citizen:** `roster=77`, "Father Fuzz", Priest, pronoun HE, life stage adult, traits HOLY, flags STORY_NPC. Bio: "Plushie priest of St. Cuddles. Banishes demons with hugs." (`core/data/roster/hillvile_000.txt:1644`).
* **Look block** (`show/series/looks/cast.shw:87`): `base=roster:77`, `age=adult`. Note in the file: "St. Cuddles; the roster record"
* **The show look in words:** species PLUSHIE; body ROUND, height 6, build 13; skin / fur CARAMEL; head ROUND, size 13; eyes BUTTON in JET (size 8, spacing 8, height 6, tilt 8, count 2); brows THICK (height 6); nose BUTTON (size 5); mouth STITCHED (size 10), fangs 0; cheeks BLUSH; hair BALD (hair colour field CARAMEL, highlight NONE); facial hair NONE; ears BEAR; no horns (horn fields CARAMEL, size 6); tail BEAR_NUB, wings NONE, halo NONE; marking PATCHES in PEACH; aura SPARKLES; top PRIEST in JET; print SOLID (print colour WHITE); bottom ROBE in JET; shoes SANDALS in CHOCOLATE; no hat (hat colour LEMON); accessory ROSARY in LEMON.
* **Differences from the game's roster record 77** (game value -> show value), 1 of 48 fields: `mouth_size` 7 -> 10. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `0a01060d23000d0c030808060802020602050d0a00001bff000a001b060a00000e080111030b03031a000c110c010000`
* **Design notes in the file** (`show/series/looks/cast.shw:86`): "FATHER FUZZ: the roster record (plushie bear
  priest, rosary)."

#### Bonejangles (`bonejangles`)

* **Cast line** (`show/series/cast.shw:44`): look `look:bonejangles`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `bonejangles`; squash `hardware:18`; phase 251.
* **Cast note:** "possessed in Acts 2-4 = state=possessed (red sockets, 0% squash, ears twitch); ribs glow purple = the emissive layer"
* **Game citizen:** `roster=5`, "Bonejangles", Xylophone Teacher, pronoun HE, life stage adult, traits none, flags none. Bio: "Skeleton xylophone teacher. Plays his own ribs." (`core/data/roster/hillvile_000.txt:128`).
* **Look block** (`show/series/looks/cast.shw:95`): `base=roster:5`, `age=adult`. Note in the file: "ribs bared for the rib-xylophone; bow tie"
* **The show look in words:** species ANIMATRONIC; body AVERAGE, height 5, build 3; skin / fur SILVER; head SKULL, size 12; eyes HOLLOW in CHARTREUSE (size 12, spacing 9, height 7, tilt 7, count 2); brows DOTS (height 7); nose SKULL (size 7); mouth LIPSTICK (size 10), fangs 0; cheeks BLUSH,BEAUTY_MARK,SPARKLES; hair BALD (hair colour field CARAMEL, highlight NONE); facial hair NONE; ears NONE; no horns (horn fields CARAMEL, size 12); tail NONE, wings NONE, halo NONE; no marking (marking colour HONEY); aura NONE; no top (top colour NAVY); print SOLID (print colour WHITE); bottom PANTS in HONEY; shoes BOOTS in WHITE; no hat (hat colour WHITE); accessory BOWTIE in ROSE.
* **Differences from the game's roster record 5** (game value -> show value), 1 of 48 fields: `mouth_size` 7 -> 10. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `1900050309070c150d0c0907070208070607110a00001bff0001001b0c000000000b910015010b020000000606000000`
* **Design notes in the file** (`show/series/looks/cast.shw:91-94`): "BONEJANGLES, the bandleader who plays his own
  ribs: the sweater vest comes off so the ribcage shows (TOP_NONE on a skeleton draws the ribs), and a bandleader's
  bow tie replaces the glasses. Possessed = state=possessed in a shot (RES_POSSESSED: red sockets, glitch), never a
  different look."
* The roster record already has both changes, and its species is now ANIMATRONIC
  (`core/data/roster/hillvile_000.txt:134-137`: "a possessed animatronic skeleton built as a tribute to a
  death-obsessed artist. Silver skull casing on a steel frame, hinged jaw, eye-lights, a wind-up crank, and the
  ribcage is a six-bar xylophone").

#### Clinker (`clinker`), heard and never seen in 101

* **Cast line** (`show/series/cast.shw:47`): look `roster:753`; age `adult`; tags `VOICE_ONLY`; kinds `bust,figure`; voice `clinker`; phase 48; first seen `ep108`.
* **Cast note:** "heard, never seen in 101; on screen she is only 'it' or 'something'"
* **Game citizen:** `roster=753`, "Clinker", Gate Laborer, pronoun SHE, life stage adult, traits SOFTIE, flags HELLBORN. Bio: "Gate laborer. Writes poems on the gate in chalk." (`core/data/roster/hellvile_700.txt:1132`).
* **The show look in words:** species SKELETON; body TINY, height 13, build 4; skin / fur SILVER; head SKULL, size 9; eyes LASHES in LEMON (size 8, spacing 7, height 9, tilt 7, count 2); brows ANGRY (height 6); nose SKULL (size 9); mouth TONGUE (size 10), fangs 3; cheeks BLUSH,SCAR; hair BALD (hair colour field JET, highlight HELLFIRE); facial hair NONE; ears NONE; no horns (horn fields JET, size 10); tail NONE, wings NONE, halo NONE; marking EYELINER in GRAPE; aura NONE; top OVERALLS in JET; print SOLID (print colour BONE); bottom CARGO in GRAPE; shoes BOOTS in BONE; hat CAP in BONE; accessory GAS_MASK in BONE.
* The show look and the game's roster record 753 are the same 48 bytes.
* **Look bytes** (DoomoLook order, hex): `04040d040907090e0c080709070203060609080a0300031e000100030a0000000a17050a030617021c011c0e1c00001c`

#### Dr. Bloom (`bloom`)

* **Cast line** (`show/series/cast.shw:49`): look `look:bloom`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `bloom`; squash `plush:30`; phase 101.
* **Game citizen:** `roster=111`, "Dr. Bloom", Doctor, pronoun SHE, life stage adult, traits none, flags STORY_NPC. Bio: "Ghoul doctor. Calm, gentle and fond of cold hands." (`core/data/roster/hillvile_100.txt:250`).
* **Look block** (`show/series/looks/cast.shw:104`): `base=roster:111`, `age=adult`. Note in the file: "pastel scrubs; droopy eyes that read"
* **The show look in words:** species GHOUL; body LANKY, height 11, build 5; skin / fur MINT; head OVAL, size 12; eyes DROOPY in ROSE (size 10, spacing 8, height 8, tilt 7, count 2); brows THIN (height 10); nose DOT (size 4); mouth SMILE (size 11), fangs 1; cheeks BLUSH; hair BOB in ROSE, highlight WHITE; facial hair NONE; ears ELF; horns SPIRAL in WHITE, size 4; tail NONE, wings NONE, halo NONE; marking STITCHES in ROSE; aura NONE; top NURSE in LAVENDER; print SOLID (print colour ROSE); bottom PANTS in LAVENDER; shoes CLOGS in MINT; no hat (hat colour ROSE); accessory GLASSES in TEAL.
* **Differences from the game's roster record 111** (game value -> show value), 7 of 48 fields: `eyes` SLEEPY -> DROOPY, `eye_size` 13 -> 10, `mouth_size` 6 -> 11, `top` LAB_COAT -> NURSE, `top_color` WHITE -> LAVENDER, `bottom` LONG_SKIRT -> PANTS, `bottom_color` TEAL -> LAVENDER. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `03020b0517010c0f060a08080702010a0104000b01050600000309000400000006060112160116050f00060111000006`
* **Design notes in the file** (`show/series/looks/cast.shw:99-103`): "DR. BLOOM, ghoul doctor 'in pastel scrubs':
  the roster lab coat becomes lavender scrubs (TOP_NURSE draws a scrub top; lavender so they part from her mint
  skin). Her roster EYE_SLEEPY at size 12 vanished into the ghoul's dark eye sockets at bust size; EYE_DROOPY at 10
  keeps the calm, tired look and lets every expression read."

#### Steamy (`steamy`)

* **Cast line** (`show/series/cast.shw:51`): look `look:steamy`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `steamy`; squash `jelly:30`; phase 154.
* **Cast note:** "TW_JELLY on every squash"
* **Game citizen:** `roster=2`, "Steamy", Bath House Keeper, pronoun SHE, life stage adult, traits none, flags none. Bio: "Runs the bath house. Every tub has a rubber duck." (`core/data/roster/hillvile_000.txt:65`).
* **Look block** (`show/series/looks/cast.shw:111`): `base=roster:2`, `age=adult`. Note in the file: "Hook-a-Duck stall; bath-house apron"
* **The show look in words:** species FROGLING; body STOCKY, height 11, build 7; skin / fur TEAL; head BEAN, size 9; eyes ANIME in JET (size 7, spacing 10, height 7, tilt 8, count 2); brows ARCHED (height 5); nose NONE (size 8); mouth SMILE (size 10), fangs 0; cheeks BLUSH; hair BALD (hair colour field COBALT, highlight NONE); facial hair NONE; ears NONE; no horns (horn fields COBALT, size 12); tail LIZARD, wings NONE, halo NONE; marking SPOTS in TEAL; aura BUBBLES; top MAID in SKY; print SOLID (print colour LEMON); no bottom (colour WHITE); shoes SANDALS in SKY; hat BUCKET in LEMON; no accessory (colour SKY).
* **Differences from the game's roster record 2** (game value -> show value), 2 of 48 fields: `top` PAJAMAS -> MAID, `hat` NONE -> BUCKET. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `0e030b071906090203070a07080206050008000a000014ff000100140c040000021101131300000313170c001306000c`
* **Design notes in the file** (`show/series/looks/cast.shw:110`): "STEAMY, Hook-a-Duck: 'a frogling bath-house
  keeper in a steam-damp apron'."

#### Kevin (`kevin`)

* **Cast line** (`show/series/cast.shw:53`): look `look:kevin`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `kevin`; squash `plush:30`; phase 207.
* **Cast note:** "'only the third eye blinks' = a flipbook over the bust"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:121`): `base=SPECIES_HUMAN`, `age=adult`. Note in the file: "three eyes; forehead kept clear"
* **The show look in words:** species HUMAN; body AVERAGE, height 9, build 8; skin / fur SKIN_TAN; head ROUND, size 11; eyes ROUND in FOREST (size 8, spacing 7, height 8, tilt 8, count 3); brows FLAT (height 7); nose DOT (size 6); mouth FLAT (size 9), fangs 0; cheeks BLUSH; hair BALD (hair colour field CHOCOLATE, highlight NONE); facial hair STUBBLE; ears NORMAL; no horns (horn fields BONE, size 7); tail NONE, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; top OVERALLS in SKY; print POLKA (print colour ROSE); bottom PANTS in NAVY; shoes SNEAKERS in WHITE; no hat (hat colour ROSE); no accessory (colour ROSE).
* **Look bytes** (DoomoLook order, hex): `0000090803000b011008070808030a070106020900001aff0100001c070000000000010a130115010000060006000206`
* **Design notes in the file** (`show/series/looks/cast.shw:115-120`): "KEVIN (he), face painting: 'three eyes (two
  where you'd expect them, one in the middle)'. Not in the roster. A human reads the third eye cleanest at every
  size (critter ears and hats cover the forehead); nothing on the brow. The painter's smock is polka-spattered
  overalls. 'Only the third eye blinks' is a flipbook insert (the engine blinks all eyes together). Bald with
  stubble: any hair line crosses the third eye, and the stubble reads 30s."

#### Hattie Haha (`hattie`)

* **Cast line** (`show/series/cast.shw:55`): look `look:hattie`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `hattie`; squash `plush:34`; phase 4.
* **Game citizen:** `roster=71`, "Hattie Haha", Comedian, pronoun SHE, life stage adult, traits none, flags none. Bio: "Can make even Hellvile folk snort-laugh." (`core/data/roster/hillvile_000.txt:1518`).
* **Look block** (`show/series/looks/cast.shw:134`): `base=roster:71`, `age=adult`. Note in the file: "the roster record; a wider stitched mouth for the lip flap"
* **The show look in words:** species PLUSHIE; body AVERAGE, height 10, build 6; skin / fur SKY; head OVAL, size 10; eyes BUTTON in TEAL (size 7, spacing 7, height 8, tilt 9, count 2); brows THIN (height 9); nose BUTTON (size 9); mouth STITCHED (size 9), fangs 0; cheeks BLUSH,FRECKLES; hair BALD (hair colour field LAVENDER, highlight BUBBLEGUM); facial hair NONE; ears BEAR; no horns (horn fields LAVENDER, size 5); tail NONE, wings NONE, halo NONE; marking STITCHES in CHERRY; aura NONE; top SUIT in SKY; print STRIPES (print colour WHITE); bottom PANTS in CHERRY; shoes SNEAKERS in CHERRY; hat BERET in CHERRY; no accessory (colour SKY).
* **Differences from the game's roster record 71** (game value -> show value), 1 of 48 fields: `mouth_size` 5 -> 9. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `0a000a061b010a0c110707080902010902090d0900001607000a00160500000006040305130104010408040013000100`
* **Design notes in the file** (`show/series/looks/cast.shw:133`): "HATTIE HAHA, the plushie comedian on a crate:
  the roster record (suit, beret)."

#### Miss Lulla (`lulla`)

* **Cast line** (`show/series/cast.shw:57`): look `look:lulla`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `lulla`; squash `wool:30`; phase 57.
* **Game citizen:** `roster=36`, "Miss Lulla", Daycare Worker, pronoun SHE, life stage adult, traits none, flags none. Bio: "Can get any baby to nap in under a minute." (`core/data/roster/hillvile_000.txt:783`).
* **Look block** (`show/series/looks/cast.shw:142`): `base=roster:36`, `age=adult`. Note in the file: "the roster record; closed rest mouth, sleepy eyes that read on wool"
* **The show look in words:** species SHEEPKIN; body AVERAGE, height 6, build 11; skin / fur WHITE; head ROUND, size 11; eyes SLEEPY in GRAPE (size 9, spacing 8, height 8, tilt 7, count 2); brows RAISED (height 8); nose BUTTON (size 6); mouth SMILE (size 12), fangs 0; cheeks none; hair CURLY in HONEY, highlight NONE; facial hair NONE; ears SHEEP; no horns (horn fields HONEY, size 4); tail SHEEP_PUFF, wings NONE, halo NONE; marking FUR_SOCKS in BONE; aura NONE; top SWEATER in LEMON; print SOLID (print colour WHITE); bottom PANTS in SKY; shoes SNEAKERS in WHITE; no hat (hat colour LEMON); accessory TEDDY in SKY.
* **Differences from the game's roster record 36** (game value -> show value), 5 of 48 fields: `eyes` HAPPY_ARC -> SLEEPY, `eye_size` 7 -> 9, `eye_spacing` 5 -> 8, `mouth` OPEN -> SMILE, `mouth_size` 9 -> 12. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `1500060b08000b031709080807020b080206000c000b0bff000c000b040d0000121c00040c01130100000c1313000000`
* **Design notes in the file** (`show/series/looks/cast.shw:138-141`): "MISS LULLA, the craft tent: the roster
  record (sheepkin, teddy for the kids). Two look-dev fixes: her roster MOUTH_OPEN reads as mid-word at rest (now
  MOUTH_SMILE), and the thin happy arcs vanished into white wool at bust size (now heavy-lidded EYE_SLEEPY: the
  woman who can nap any baby in a minute)."

#### GURGLE (`gurgle`), a voice only

* **Cast line** (`show/series/cast.shw:59`): look `none`; age `adult`; tags `VOICE_ONLY`; kinds `none`; voice `gurgle`.
* **Cast note:** "Grumbleguts' belly, heard through the sealed gate (PC-1 caption box only)"
* **Game citizen:** none (no `roster=`).

### 3.3 The silent, the background and the inserts

#### Mascotty (`mascotty`)

* **Cast line** (`show/series/cast.shw:63`): look `look:mascotty`; age `adult`; tags `SILENT`; kinds `figure,chibi`; voice `none`; squash `none:0`; phase 0; idle `none`.
* **Cast note:** "the Starer: no idle clock, never squashes, a crowd member with clock none; waves at quarter speed"
* **Game citizen:** `roster=106`, "Mascotty", Mascot, pronoun SHE, life stage adult, traits none, flags none. Bio: "The town mascot in a giant head. Nobody knows who." (`core/data/roster/hillvile_100.txt:145`).
* **Look block** (`show/series/looks/cast.shw:150`): `base=roster:106`, `age=adult`. Note in the file: "mascot costume head: wide eyes, stitched smile"
* **The show look in words:** species BUNNYKIN; body ROUND, height 7, build 12; skin / fur PEACH; head OVAL, size 15; eyes WIDE in COBALT (size 14, spacing 6, height 8, tilt 7, count 2); brows NONE (height 8); nose BUTTON (size 6); mouth STITCHED (size 5), fangs 0; cheeks FRECKLES; hair BALD (hair colour field CHOCOLATE, highlight NONE); facial hair NONE; ears BUNNY; no horns (horn fields CHOCOLATE, size 4); tail BUNNY, wings NONE, halo NONE; marking CHEEK_HEARTS in LEMON; aura NONE; top OVERALLS in ROSE; print STRIPES (print colour WHITE); no bottom (colour LEMON); shoes CLOGS in WHITE; no hat (hat colour WHITE); no accessory (colour LEMON).
* **Differences from the game's roster record 106** (game value -> show value), 12 of 48 fields: `head_size` 8 -> 15, `eyes` ROUND -> WIDE, `eye_color` NAVY -> COBALT, `eye_size` 11 -> 14, `brows` THIN -> NONE, `mouth` TONGUE -> STITCHED, `hair` PONYTAIL -> BALD, `top` CROP_TOP -> OVERALLS, `top_color` COBALT -> ROSE, `bottom` SKIRT -> NONE, `shoes` SNEAKERS -> CLOGS, `hat` BUNNY_EARS -> NONE. Every other field is equal.
* **The game look in words** (roster 106): species BUNNYKIN; body ROUND, height 7, build 12; skin / fur PEACH; head OVAL, size 8; eyes ROUND in NAVY (size 11, spacing 6, height 8, tilt 7, count 2); brows THIN (height 8); nose BUTTON (size 6); mouth TONGUE (size 5), fangs 0; cheeks FRECKLES; hair PONYTAIL in CHOCOLATE, highlight NONE; facial hair NONE; ears BUNNY; no horns (horn fields CHOCOLATE, size 4); tail BUNNY, wings NONE, halo NONE; marking CHEEK_HEARTS in LEMON; aura NONE; top CROP_TOP in COBALT; print STRIPES (print colour WHITE); bottom SKIRT in LEMON; shoes SNEAKERS in WHITE; hat BUNNY_EARS in WHITE; no accessory (colour LEMON).
* **Look bytes** (DoomoLook order, hex): `0f01070c10010f10140e06080702000802060d0500001aff0008001a04050000050c020a06000c05000000000c000100`
* **Design notes in the file** (`show/series/looks/cast.shw:146-149`): "MASCOTTY (she), 'bunnykin in a mascot head',
  the Starer: the costume head is built from the parts a mascot has: the biggest head, wide staring felt eyes, a
  stitched-on smile, no brows, no hair; a one-piece rose suit. She never squashes and has no idle clock".

#### Grampy Bean (`grampy`)

* **Cast line** (`show/series/cast.shw:66`): look `look:grampy`; age `adult`; tags `none`; kinds `bust,figure,chibi`; voice `none`; squash `plush:30`; phase 110.
* **Cast note:** "main-title pop-in"
* **Game citizen:** `roster=88`, "Grampy Bean", Grandpa, pronoun HE, life stage elder, traits ELDER, flags none. Bio: "Grows the town's tomatoes and the town's beard." (`core/data/roster/hillvile_000.txt:1875`).
* **Look block** (`show/series/looks/cast.shw:157`): `base=roster:88`, `age=adult`. Note in the file: "the roster record"
* **The show look in words:** species HUMAN; body AVERAGE, height 6, build 12; skin / fur SKIN_UMBER; head ROUND, size 13; eyes DROOPY in CARAMEL (size 9, spacing 8, height 6, tilt 8, count 1); brows NONE (height 9); nose NONE (size 5); mouth GRIN (size 6), fangs 0; cheeks BLUSH; hair BALD (hair colour field SILVER, highlight SKY); facial hair FULL_BEARD; ears NORMAL; no horns (horn fields SILVER, size 5); tail NONE, wings NONE, halo NONE; no marking (marking colour BONE); aura NONE; top SWEATER_VEST in FOREST; print PLAID (print colour HONEY); bottom PANTS in BONE; shoes SLIPPERS in BONE; no hat (hat colour HONEY); accessory BOWTIE in BONE.
* The show look and the game's roster record 88 are the same 48 bytes.
* **Look bytes** (DoomoLook order, hex): `0000060c06000d0f1b0908060801000900050106000001130400000105000000001c010e10011c071c000b061c00030b`
* The roster record has `eye_count=1`: Grampy has one eye. He is bald and umber-skinned with a full silver beard.

#### Rivet (`rivet`)

* **Cast line** (`show/series/cast.shw:68`): look `look:rivet_masked`; age `adult`; tags `SILENT`; kinds `figure,chibi`; voice `none`; squash `hardware:18`; phase 163.
* **Cast note:** "welding mask and sparks only; unseen until 108"
* **Game citizen:** `roster=13`, "Rivet", Head Welder, pronoun SHE, life stage adult, traits SOFTIE, flags HELLBORN,STORY_NPC. Bio: "Imp welder who fled Hellvile. Hugs like a vice." (`core/data/roster/hillvile_000.txt:300`).
* **Look block** (`show/series/looks/cast.shw:163`): `base=roster:13`, `age=adult`. Note in the file: "face never shown in season 1 before 108"
* **The show look in words:** species IMP; body STOCKY, height 5, build 10; skin / fur TANGERINE; head ROUND, size 12; eyes ROUND in LEMON (size 11, spacing 9, height 6, tilt 9, count 2); brows THICK (height 9); nose DOT (size 10); mouth GRIN (size 7), fangs 1; cheeks BLUSH,FRECKLES,BANDAGE; hair SIDE_SHAVE in JET, highlight HELLFIRE; facial hair NONE; ears POINTY; horns NUBS in CHARCOAL, size 6; tail DEVIL, wings NONE, halo NONE; no marking (marking colour CHARCOAL); aura NONE; top OVERALLS in NAVY; print SOLID (print colour TANGERINE); no bottom (colour NAVY); shoes COMBAT in CHARCOAL; hat MARINE_HELMET in CHARCOAL; accessory GAS_MASK in CHARCOAL.
* **Differences from the game's roster record 13** (game value -> show value), 3 of 48 fields: `hat` BANDANA -> MARINE_HELMET, `hat_color` TANGERINE -> CHARCOAL, `accessory` GLASSES -> GAS_MASK. Every other field is equal.
* **Look bytes** (DoomoLook order, hex): `0103050a11000c010c0b090609020209010a01070110031e000201020601000000020b0a150015060209020e02000009`
* **Design notes in the file** (`show/series/looks/cast.shw:160-162`): "RIVET (main-title pop-in): 'welding mask and
  sparks only'; she stays unseen until 108, so the face is always covered: gas-mask respirator under a charcoal
  welding helmet."

#### The Hellvile hand (`hellvile_hand`)

* **Cast line** (`show/series/cast.shw:70`): look `look:hellvile_hand`; age `adult`; tags `SILENT,HELLVILE`; kinds `figure`; voice `none`; phase 216.
* **Cast note:** "4-08 split: a sooty hand lights a fuse; hand only, no face"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:170`): `base=SPECIES_IMP`, `age=adult`. Note in the file: "hand only; never a face in 101"
* **The show look in words:** species IMP; body AVERAGE, height 7, build 8; skin / fur CHARCOAL; head ROUND, size 11; eyes ROUND in HONEY (size 10, spacing 7, height 8, tilt 8, count 2); brows THIN (height 7); nose DOT (size 6); mouth FANGY (size 6), fangs 0; cheeks BLUSH; hair MESSY in CARAMEL, highlight NONE; facial hair NONE; ears POINTY; no horns (horn fields BONE, size 7); tail DEVIL, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; top SWEATER in RUST; print SOLID (print colour WHITE); bottom SHORTS in SKY; shoes SNEAKERS in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `010007080a000b010b0a07080802010701060f0600191bff0002001c07010000000001040a02130100000c000f000000`
* **Design notes in the file** (`show/series/looks/cast.shw:168-169`): "'a sooty hand lights a fuse beside a table
  with two bowls (no faces)'. Unnamed on purpose: a sooty imp's arm, framed so only the hand shows."

#### The young cherub (`young_giggs`), a child

* **Cast line** (`show/series/cast.shw:74`): look `look:young_giggs`; age `child`; tags `KID,SILENT`; kinds `figure,chibi`; voice `none`; squash `plush:34`; phase 21; register `crayon`.
* **Cast note:** "from behind, no face"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/storybook.shw:15`): `base=roster:0`, `age=child`, tags `KID`. Note in the file: "Giggs at nine; seen from behind"
* **The show look in words:** species TURKEY; body TINY, height 1, build 8; skin / fur SKIN_PEACH; head ROUND, size 15; eyes ROUND in SKY (size 11, spacing 10, height 0, tilt 8, count 2); brows THICK (height 8); nose NONE (size 8); mouth SMILE (size 10), fangs 0; cheeks none; hair WILD in WHITE, highlight NONE; facial hair NONE; ears NONE; no horns (horn fields BONE, size 10); tail FEATHER_FAN, wings NONE, halo NONE; no marking (marking colour CHERRY); aura NONE; top TSHIRT in SKY; print SOLID (print colour MAGENTA); bottom SHORTS in NAVY; shoes CLAWS in TANGERINE; no hat (hat colour LAVENDER); no accessory (colour MAGENTA).
* **Look bytes** (DoomoLook order, hex): `1804010802000f01130b0a00080202080008000a001100ff0001001c0a0f0000000400011302150b0900160019000019`
* **Design notes in the file** (`show/series/looks/storybook.shw:13-14`): "The young cherub (Giggs at nine), 'from
  behind, no face': staged as the chibi's up-facing frames (dir 3) or a figure cropped from behind."
* The look starts from roster 0. Roster 0 is now a turkey, so this "young cherub" resolves to a **young turkey**
  (picture: `show_only_looks.png`). Section 5, row D8.

#### The young imp (`young_imp`), a child

* **Cast line** (`show/series/cast.shw:76`): look `look:young_imp`; age `child`; tags `KID,SILENT`; kinds `figure,chibi`; voice `none`; squash `plush:34`; phase 74; register `crayon`.
* **Cast note:** "two small horned hands, no face"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/storybook.shw:24`): `base=SPECIES_IMP`, `age=child`, tags `KID`. Note in the file: "two small hands set down two bowls; no face"
* **The show look in words:** species IMP; body TINY, height 1, build 8; skin / fur CHERRY; head ROUND, size 15; eyes ROUND in LEMON (size 10, spacing 7, height 8, tilt 8, count 2); brows THIN (height 7); nose DOT (size 6); mouth SMILE (size 6), fangs 1; cheeks BLUSH; hair MESSY in CHARCOAL, highlight NONE; facial hair NONE; ears POINTY; horns NUBS in BONE, size 4; tail DEVIL, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; top TSHIRT in LEMON; print SOLID (print colour WHITE); bottom SHORTS in RUST; shoes SNEAKERS in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `010401080c000f010c0a07080802010701060006011902ff0002011c04010000000001010c020a0100000c000f000000`
* **Design notes in the file** (`show/series/looks/storybook.shw:22-23`): "The young imp, 'two small horned hands (no
  face)': the same age, the other side of the park; framed so only the hands and the bowls show."

#### Fluffy (`fluffy`)

* **Cast line** (`show/series/cast.shw:78`): look `look:fluffy`; age `adult`; tags `SILENT,PET`; kinds `figure,chibi`; voice `none`; squash `cloud:34`; phase 127; register `crayon`.
* **Cast note:** "a crayon cloud on a string; heart eyes = EXPR_LOVE"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/storybook.shw:35`): `base=SPECIES_SLIME`, `age=adult`, tags `PET`. Note in the file: "the pet cloud; EXPR_LOVE = heart eyes"
* **The show look in words:** species SLIME; body AVERAGE, height 7, build 8; skin / fur WHITE; head ROUND, size 11; eyes DOT in HONEY (size 9, spacing 7, height 8, tilt 8, count 2); brows NONE (height 7); nose NONE (size 6); mouth CAT (size 5), fangs 0; cheeks BLUSH; hair BALD (hair colour field CARAMEL, highlight NONE); facial hair NONE; ears NONE; no horns (horn fields BONE, size 7); tail NONE, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; no top (top colour BUBBLEGUM); print SOLID (print colour WHITE); no bottom (colour SKY); shoes BARE in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `0500070808000b000b090708080200070006050500001bff0001001c07000000000001000700130000000c000f000000`
* **Design notes in the file** (`show/series/looks/storybook.shw:30-34`): "FLUFFY, the pet cloud on a string: 'a
  crayon cloud, two dot eyes', heart eyes when the fireworks go up (EXPR_LOVE draws the engine's heart eyes). The
  round, legless slime body is the catalogue's cloud; white so the crayon lerp turns it to chalk pastel."

#### The cloud lady and the crowned shadow (`cloud_lady`, `crowned_shadow`)

* **Cast line** (`show/series/cast.shw:82`): look `look:cloud_lady`; age `adult`; tags `SILENT,SILHOUETTE`; kinds `figure`; voice `none`; register `sepia`.
* **Cast note:** "1-14 Fuzz's sepia insert; silhouette with glowing eyes"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:177`): `base=SPECIES_GHOST`, `age=adult`. Note in the file: "sepia insert silhouette; glowing eyes"
* **The show look in words:** species GHOST; body AVERAGE, height 7, build 8; skin / fur LAVENDER; head ROUND, size 11; eyes GLOW in VAPE_PURPLE (size 10, spacing 7, height 8, tilt 8, count 2); brows THIN (height 7); nose NONE (size 6); mouth O (size 6), fangs 0; cheeks BLUSH; hair WAVY in LAVENDER, highlight NONE; facial hair NONE; ears NONE; no horns (horn fields BONE, size 7); tail NONE, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; no top (top colour BUBBLEGUM); print SOLID (print colour WHITE); no bottom (colour SKY); shoes BARE in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `0b0007081e000b16180a07080802010700060b06001516ff0001001c07000000000001000700130000000c000f000000`

* **Cast line** (`show/series/cast.shw:84`): look `look:crowned_shadow`; age `adult`; tags `SILENT,SILHOUETTE`; kinds `figure`; voice `none`; register `sepia`.
* **Cast note:** "1-14 sepia insert: the crowned silhouette behind her"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:181`): `base=SPECIES_CACOBLOB`, `age=adult`. Note in the file: "sepia insert silhouette; the crown is the read"
* **The show look in words:** species CACOBLOB; body AVERAGE, height 15, build 15; skin / fur GRAPE; head BLOB, size 15; eyes GLOW in HONEY (size 10, spacing 7, height 8, tilt 8, count 2); brows THIN (height 7); nose NONE (size 6); mouth SHARK (size 6), fangs 0; cheeks BLUSH; hair MESSY in CARAMEL, highlight NONE; facial hair NONE; ears NONE; no horns (horn fields BONE, size 7); tail NONE, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; top CLOAK in GRAPE; print SOLID (print colour WHITE); bottom SHORTS in SKY; shoes SNEAKERS in WHITE; hat CROWN in LEMON; no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `07000f0f1f090f160b0a0708080201070006070600191bff0001001c070000000000010f1702130100050c000f000000`
* **Design notes in the file** (`show/series/looks/cast.shw:174-176`): "'a cloud-shaped lady with glowing eyes, a
  crowned silhouette behind her'. Drawn only as silhouettes ... under PAL_SEPIA: outline and eyes count."

#### The Puff Demon and the Big Puff (`puff_demon`, `big_puff`)

* **Cast line** (`show/series/cast.shw:88`): look `look:puff_demon`; age `adult`; tags `DEMON`; kinds `sprite,figure`; voice `none`.
* **Cast note:** "actor.h THING_PUFF_DEMON; spill from the ribs, bubble into hearts (filter) or red mist (truth)"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:198`): `base=SPECIES_CACOBLOB`, `age=adult`, tags `DEMON`. Note in the file: "the Puff Demon as a cacoblob figure"
* **The show look in words:** species CACOBLOB; body AVERAGE, height 6, build 14; skin / fur CHERRY; head BLOB, size 15; eyes ROUND in LIME (size 12, spacing 7, height 8, tilt 8, count 1); brows THIN (height 7); nose NONE (size 6); mouth SHARK (size 6), fangs 1; cheeks BLUSH; hair MESSY in CARAMEL, highlight NONE; facial hair NONE; ears NONE; no horns (horn fields BONE, size 7); tail NONE, wings NONE, halo NONE; no marking (marking colour WHITE); aura NONE; no top (top colour BUBBLEGUM); print SOLID (print colour WHITE); no bottom (colour SKY); shoes BARE in WHITE; no hat (hat colour LEMON); no accessory (colour MINT).
* **Look bytes** (DoomoLook order, hex): `0700060e0c090f010e0c0708080101070006070601191bff0001001c07000000000001000700130000000c000f000000`

* **Cast line** (`show/series/cast.shw:90`): look `look:puff_demon`; age `adult`; tags `DEMON`; kinds `sprite,figure`; voice `none`.
* **Cast note:** "the demons stacked into one (3-02, 3-05): the Puff Demon sprite at px=3 or stacked"
* **Game citizen:** none (no `roster=`).
* **Look block** (`show/series/looks/cast.shw:198`): `base=SPECIES_CACOBLOB`, `age=adult`, tags `DEMON`. Note in the file: "the Puff Demon as a cacoblob figure"
* **The show look:** the same 48 bytes as `puff_demon`.
* **Look bytes** (DoomoLook order, hex): `0700060e0c090f010e0c0708080101070006070601191bff0001001c07000000000001000700130000000c000f000000`
* **Design notes in the file** (`show/series/looks/cast.shw:196-197`): "PUFF DEMON (actor.h THING_PUFF_DEMON): a
  floating cacoblob puff, one big eye, fangs, hellfire red. big_puff is the same look drawn at px=3."

#### Grumbleguts (`grumbleguts`), not seen in 101

* **Cast line** (`show/series/cast.shw:94`): look `roster:729`; age `adult`; tags `SILENT_IN_101`; kinds `bust,figure,chibi,fighter`; voice `grumbleguts`; squash `boing:40`; first seen `ep102`.
* **Cast note:** "NOT seen in 101 (only the purr in PC-1; the MT-5 rear shape behind the shut grille is a featureless set silhouette, no look); debuts in 102"
* **Game citizen:** `roster=729`, "Grumbleguts", Gatekeeper, pronoun HE, life stage adult, traits NIGHT_OWL, flags HELLBORN. Bio: "Keeps the gate and a little black book. Open late." (`core/data/roster/hellvile_700.txt:628`).
* **The show look in words:** species IMP; body ROUND, height 11, build 14; skin / fur CHERRY; head OVAL, size 11; eyes LASHES in LEMON (size 12, spacing 8, height 7, tilt 6, count 2); brows ARCHED (height 8); nose PIG (size 7); mouth BIG_GRIN (size 12), fangs 3; cheeks BLUSH,BEAUTY_MARK; hair BALD (hair colour field JET, highlight NONE); facial hair NONE; ears ELF; horns DEVIL_TALL in JET, size 11; tail SPIKED, wings BAT, halo NONE; no marking (marking colour JET); aura HEARTS; top CROP_TOP in JET; print SOLID (print colour BUBBLEGUM); bottom SHORTS in JET; shoes HOOVES in JET; no hat (hat colour JET); accessory CHAINS in SILVER.
* The show look and the game's roster record 729 are the same 48 bytes.
* **Look bytes** (DoomoLook order, hex): `01010b0e0c010b0e0c0c0807060206080507120c030003ff00030d030b0601000003110d030203080300031201040007`
* The game also has his hand-built figure (section 1.9).

### 3.4 Every character tagged as a child

In `show/series/cast.shw`, age `child` with tag `KID`: `pip` (Pip, `show/series/cast.shw:39`); `young_giggs` (the young cherub, `show/series/cast.shw:74`); `young_imp` (no name plate, `show/series/cast.shw:76`).

Looks with `age=child` in the look files: `pip` (`show/series/looks/cast.shw:81`), `young_giggs` (`show/series/looks/storybook.shw:15`), `young_imp` (`show/series/looks/storybook.shw:24`), `sb_bunny_1` (`show/series/looks/storybook.shw:42`), `sb_bunny_2` (`show/series/looks/storybook.shw:47`), `sb_bunny_3` (`show/series/looks/storybook.shw:50`), `sb_bunny_4` (`show/series/looks/storybook.shw:53`), `sb_bunny_5` (`show/series/looks/storybook.shw:56`), `sb_bunny_6` (`show/series/looks/storybook.shw:59`), `sb_imp_1` (`show/series/looks/storybook.shw:62`), `sb_imp_2` (`show/series/looks/storybook.shw:65`), `sb_imp_3` (`show/series/looks/storybook.shw:68`), `sb_imp_4` (`show/series/looks/storybook.shw:71`), `sb_imp_5` (`show/series/looks/storybook.shw:74`), `sb_imp_6` (`show/series/looks/storybook.shw:77`).

In the roster, the trait KID marks 50 citizens (section 2.2). The show's series bible names these children and
teens for hard limit 3 (`docs/show/SERIES_OVERVIEW.md:64`): "Pip; the young cherub and the young imp in the
storybook flashbacks; Miss Lulla's daycare kids; Bolt, Pokefork, Wisp, Tantrum, Wobbles, Homework; every KID- or
TEEN-flagged citizen". In the roster these are Bolt 597 (KID), Pokefork 540 (KID), Wisp 563 (KID), Tantrum 530 (KID),
Wobbles 127 (KID) and Homework 40 (TEEN).

The storybook crowd children (`show/series/looks/storybook.shw:42-79`):

| look | line | species | skin | hair | top | bottom | height | horns | cheeks |
|---|---|---|---|---|---|---|---|---|---|
| sb_bunny_1 | 42 | BUNNYKIN | WHITE | MESSY WHITE | TSHIRT BUBBLEGUM | SHORTS SKY | 1 |  | BLUSH |
| sb_bunny_2 | 47 | BUNNYKIN | HONEY | MESSY HONEY | OVERALLS MINT | SHORTS SKY | 2 |  | BLUSH |
| sb_bunny_3 | 50 | BUNNYKIN | CARAMEL | PIGTAILS CHOCOLATE | DRESS LEMON | NONE SKY | 1 |  | BLUSH |
| sb_bunny_4 | 53 | BUNNYKIN | SILVER | BOWL CHARCOAL | HOODIE SKY | SHORTS SKY | 0 |  | BLUSH |
| sb_bunny_5 | 56 | BUNNYKIN | PEACH | ODANGO ROSE | SWEATER LAVENDER | SHORTS SKY | 2 |  | BLUSH |
| sb_bunny_6 | 59 | BUNNYKIN | BONE | CURLY CARAMEL | PAJAMAS TEAL | SHORTS SKY | 1 |  | BLUSH,FRECKLES |
| sb_imp_1 | 62 | IMP | CHERRY | SPIKY CHARCOAL | TSHIRT MINT | SHORTS RUST | 1 | NUBS | BLUSH |
| sb_imp_2 | 65 | IMP | TANGERINE | BOWL JET | OVERALLS SKY | SHORTS RUST | 2 | NUBS | BLUSH |
| sb_imp_3 | 68 | IMP | GRAPE | BALD CHARCOAL | HOODIE LEMON | SHORTS RUST | 0 | DEVIL | BLUSH |
| sb_imp_4 | 71 | IMP | ROSE | PIGTAILS CHARCOAL | DRESS TEAL | NONE RUST | 1 | NUBS | BLUSH |
| sb_imp_5 | 74 | IMP | RUST | CURLY JET | SWEATER BUBBLEGUM | SHORTS RUST | 2 | RAM | BLUSH |
| sb_imp_6 | 77 | IMP | MAGENTA | MESSY CHARCOAL | PAJAMAS LAVENDER | SHORTS RUST | 1 | NUBS | BLUSH,FRECKLES |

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

| id | name | line | the bible's note | roster species | stage | job | fur / skin | outfit | in cast.shw |
|---|---|---|---|---|---|---|---|---|---|
| 0 | Mayor Giggs | `SERIES_OVERVIEW.md:818` | Cherub | TURKEY | adult | Mayor of Hillvile | SKIN_PEACH | SUIT TEAL, TOP_HAT, BOWTIE | yes |
| 1 | Nana Puddin | `SERIES_OVERVIEW.md:819` | Sheepkin | SHEEPKIN | elder | Head Baker | WHITE | SWEATER PEACH, CHEF, GLASSES | yes |
| 2 | Steamy | `SERIES_OVERVIEW.md:820` | Frogling | FROGLING | adult | Bath House Keeper | TEAL | PAJAMAS SKY | yes |
| 5 | Bonejangles | `SERIES_OVERVIEW.md:821` | Skeleton | ANIMATRONIC | adult | Xylophone Teacher | SILVER | no top, BOWTIE | yes |
| 8 | Zoomzoom | `SERIES_OVERVIEW.md:822` | Mousekin | MOUSEKIN | adult | Speedrunner | LAVENDER | HOODIE CYAN, HEADPHONES |  |
| 13 | Rivet | `SERIES_OVERVIEW.md:823` | Imp; adult (age never stated) | IMP | adult | Head Welder | TANGERINE | OVERALLS NAVY, BANDANA, GLASSES | yes |
| 16 | Story Owl | `SERIES_OVERVIEW.md:824` | Owlkin | OWLKIN | adult | Bedtime Reader | CARAMEL | PAJAMAS GRAPE, BEANIE |  |
| 27 | Oma Fluff | `SERIES_OVERVIEW.md:825` | Sheepkin | SHEEPKIN | elder | Grandma | BONE | SWEATER ROSE, FLOWER_CROWN, SCARF |  |
| 36 | Miss Lulla | `SERIES_OVERVIEW.md:826` | Sheepkin; her daycare kids are KID | SHEEPKIN | adult | Daycare Worker | WHITE | SWEATER LEMON, TEDDY | yes |
| 42 | Pip | `SERIES_OVERVIEW.md:827` | Bunnykin; **KID** (voiced by an adult) | BUNNYKIN | child KID | Student | WHITE | OVERALLS SKY, BACKPACK | yes |
| 43 | Twisty | `SERIES_OVERVIEW.md:828` | Plushie | PLUSHIE | adult | Balloon Twister | LAVENDER | OVERALLS LEMON, PARTY, BOWTIE |  |
| 46 | Shutterbug | `SERIES_OVERVIEW.md:829` | Foxkin | FOXKIN | adult | Photographer | LAVENDER | SWEATER_VEST CHARCOAL, CAP, BACKPACK |  |
| 69 | Prof. Fizz | `SERIES_OVERVIEW.md:830` | Mousekin | MOUSEKIN | adult | Inventor | PEACH | HAZMAT CYAN, GLASSES |  |
| 71 | Hattie Haha | `SERIES_OVERVIEW.md:831` | Plushie | PLUSHIE | adult | Comedian | SKY | SUIT SKY, BERET | yes |
| 77 | Father Fuzz | `SERIES_OVERVIEW.md:832` | Plushie bear | PLUSHIE | adult | Priest | CARAMEL | PRIEST JET, ROSARY | yes |
| 81 | Sprinklepop | `SERIES_OVERVIEW.md:833` | Bunnykin | BUNNYKIN | adult | Lollipop Artist | HONEY | TSHIRT MAGENTA, BOWTIE |  |
| 83 | Ribbonetta | `SERIES_OVERVIEW.md:834` | Owlkin | OWLKIN | adult | Ribbon Cutter | CHOCOLATE | SWEATER_VEST NAVY, GLASSES |  |
| 88 | Grampy Bean | `SERIES_OVERVIEW.md:835` | Human elder | HUMAN | elder | Grandpa | SKIN_UMBER | SWEATER_VEST FOREST, BOWTIE | yes |
| 106 | Mascotty | `SERIES_OVERVIEW.md:836` | Bunnykin in a mascot head | BUNNYKIN | adult | Mascot | PEACH | CROP_TOP COBALT, BUNNY_EARS | yes |
| 109 | Hauntessa | `SERIES_OVERVIEW.md:837` | Ghost housekeeper | GHOST | adult | Haunted Housekeeper | SKY | no top |  |
| 111 | Dr. Bloom | `SERIES_OVERVIEW.md:838` | Ghoul | GHOUL | adult | Doctor | MINT | LAB_COAT WHITE, GLASSES | yes |
| 120 | Farmer Bram | `SERIES_OVERVIEW.md:839` | Bearkin | BEARKIN | adult | Farmer | WHITE | TSHIRT CHERRY, BUCKET |  |
| 753 | Clinker | `SERIES_OVERVIEW.md:841` | Skeleton; voice only (101) | SKELETON | adult | Gate Laborer | SILVER | OVERALLS JET, CAP, GAS_MASK | yes |
| 566 | Charlotte | `SERIES_OVERVIEW.md:842` | Imp baker | IMP | adult | Charcoal Pastry Chef | BUBBLEGUM | OVERALLS JET, CHEF |  |
| 669 | Scorchmello | `SERIES_OVERVIEW.md:843` | Burnt-toast baker | SHEEPKIN | adult | Burnt Toast Baker | CHARCOAL | OVERALLS CHARCOAL, CHEF, SCARF |  |
| 595 | Anvil | `SERIES_OVERVIEW.md:844` | Imp smith | IMP | adult | Blacksmith | HELLFIRE | TANK CHARCOAL, BANDANA |  |
| 596 | Sprocket | `SERIES_OVERVIEW.md:845` | Imp | IMP | adult | Gear Cutter | TANGERINE | OVERALLS RUST, BANDANA |  |
| 597 | Bolt | `SERIES_OVERVIEW.md:846` | Imp; **KID** | IMP | child KID | Imp Student | TANGERINE | OVERALLS RUST, BANDANA |  |
| 787 | Drudge | `SERIES_OVERVIEW.md:847` | Ghoul gate labourer | GHOUL | adult | Gate Laborer | TEAL | TSHIRT RUST |  |
| 542 | Sutura | `SERIES_OVERVIEW.md:848` | Batling night nurse | BATLING | adult | Night Nurse | JET | NURSE WHITE |  |
| 540 | Pokefork | `SERIES_OVERVIEW.md:849` | Imp; **KID** | IMP | child KID | Imp Brat | GRAPE | OVERALLS MAGENTA |  |
| 701 | Ploddy | `SERIES_OVERVIEW.md:850` | Raccoonkin cloud hauler | RACCOONKIN | adult | Cloud Hauler | SILVER | OVERALLS CHARCOAL, CAP |  |
| 712 | Tallyworn | `SERIES_OVERVIEW.md:851` | Mousekin; back only in S1 | MOUSEKIN | adult | Gate Laborer | CHARCOAL | OVERALLS JET, BANDANA, CHAINS |  |
| 666 | Vex | `SERIES_OVERVIEW.md:852` | Foxkin | FOXKIN | adult | Cloud Nine Owner | RUST | SUIT VAPE_PURPLE, EARRINGS |  |
| 709 | Haze | `SERIES_OVERVIEW.md:853` | Foxkin | FOXKIN | adult | Vape Clerk | TANGERINE | CROP_TOP MAGENTA, SUNGLASSES |  |
| 729 | Grumbleguts | `SERIES_OVERVIEW.md:855` | Imp; adult. Heard in 101; debuts in 102; one performer with GURGLE | IMP | adult | Gatekeeper | CHERRY | CROP_TOP JET, CHAINS | yes |
| 404 | Gatekeep | `SERIES_OVERVIEW.md:857` | Robot; optional in 102 (`PILOT_ROADMAP.md` D18) | ROBOT | adult | Gatekeeper | WHITE | LEATHER_JACKET CHARCOAL, CAP, SCARF |  |
| 587 | Shriekra | `SERIES_OVERVIEW.md:858` | His exes; voices only until 108 | IMP | adult | Shriek Vocalist | CHERRY | BAND_TEE JET, SKULL_NECKLACE |  |
| 591 | Spearmint | `SERIES_OVERVIEW.md:858` | His exes; voices only until 108 | GHOUL | adult | Gate Guard | MINT | LEATHER_JACKET CHARCOAL, HORNED_HELMET |  |

Where the bible and the roster disagree on a pronoun: Bolt (597): the bible says xe, the roster THEY. Species disagree for the Mayor ("Cherub",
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

Checked: the named cast's roster ids are 0, 1, 2, 5, 13, 36, 42, 71, 77, 88, 106, 111, 729, 753. Named ids found in a kset: none.
The six roster ksets use 67 different citizens out of 1000.

**`kset giggle_adults`** (`show/series/looks/crowds.shw:20`): `age=adult`, register `pixel`, K = 40. Note: "the Midsummer Giggle: 40 Hillvile adults, every species"

| roster id | name | species | job | stage | pronoun | body | fur / skin | top | hat | accessory |
|---|---|---|---|---|---|---|---|---|---|---|
| 3 | Maestro Mew | CATFOLK | Conductor | adult | HE | STOCKY | PEACH | SUIT JET |  | MONOCLE |
| 4 | Sandwichy | BEARKIN | Sandwich Artist | adult | THEY | TINY | CHOCOLATE | DRESS SKY | BUCKET | BACKPACK |
| 6 | Umbrellina | MOUSEKIN | Lost and Found Clerk | adult | SHE | TOP_HEAVY | LAVENDER | OVERALLS TEAL | BERET | GLASSES |
| 7 | Fiddlestick | MOUSEKIN | Violinist | adult | SHE | ROUND | SILVER | SUIT WHITE |  | BOWTIE |
| 9 | Dame Fluff | PUPKIN | Knight | adult | SHE | BUFF | PEACH | ARMOR WHITE | HORNED_HELMET | CAPE |
| 10 | Lady Tiara | CATFOLK | Princess | adult | SHE | TINY | BUBBLEGUM | DRESS LAVENDER | TIARA | EARRINGS |
| 12 | Glowbug | MOTHKIN | Firefly Herder | adult | THEY | AVERAGE | PEACH | CLOAK GRAPE |  | SCARF |
| 14 | Lagspike | HUMAN | Streamer | adult | SHE | ROUND | SKIN_OLIVE | HOODIE LIME | HEADPHONES | GLASSES |
| 15 | Scoutmaster | HUMAN | Scout Leader | adult | HE | TINY | SKIN_BROWN | TSHIRT TEAL | CAP | SCARF |
| 17 | Updraft | OWLKIN | Balloonist | adult | THEY | PEAR | WHITE | SWEATER CARAMEL | CAP | SCARF |
| 19 | Tuck-In | PLUSHIE | Daycare Worker | adult | THEY | TINY | LEMON | SWEATER PEACH |  | TEDDY |
| 20 | Hugsley | PLUSHIE | Town Mascot | adult | IT | ROUND | MINT | OVERALLS SKY |  | BOWTIE |
| 21 | Keysie | RACCOONKIN | Key Keeper | adult | THEY | ROUND | CHARCOAL | OVERALLS TEAL | BERET | GLASSES |
| 24 | Dr. Quark | ROBOT | Scientist | adult | SHE | ROUND | MINT | LAB_COAT WHITE |  | GLASSES |
| 26 | Hootenanny | OWLKIN | Night Watch | adult | HE | TINY | CHOCOLATE | OVERALLS GRAPE |  |  |
| 28 | Rainbow Ewe | SHEEPKIN | Rainbow Painter | adult | THEY | PEAR | LEMON | SWEATER MINT | FLOWER_CROWN |  |
| 29 | Bluebell | BUNNYKIN | Florist | adult | SHE | ROUND | HONEY | DRESS WHITE | FLOWER_CROWN |  |
| 31 | Plot Twist | HUMAN | Novelist | adult | THEY | AVERAGE | SKIN_UMBER | SWEATER_VEST GRAPE |  | GLASSES |
| 32 | Inkwell | MOTHKIN | Book Mender | adult | SHE | AVERAGE | LAVENDER | SWEATER LAVENDER | BERET | GLASSES |
| 34 | Dozy Doe | SHEEPKIN | Nap Coach | adult | THEY | LANKY | LEMON | TANK LAVENDER |  |  |
| 37 | Grindella | RACCOONKIN | Skate Coach | adult | THEY | ROUND | CHARCOAL | CROP_TOP TANGERINE | CAP | BACKPACK |
| 38 | Gumball | SLIME | Candy Maker | adult | HE | TINY | LEMON | TSHIRT LIME | PARTY |  |
| 39 | Squishy | SLIME | Window Washer | adult | SHE | AVERAGE | BUBBLEGUM | OVERALLS CYAN |  |  |
| 52 | Valentina | CHERUB | Matchmaker | adult | SHE | ROUND | SKIN_TAN | DRESS PEACH |  |  |
| 53 | Pirouette | BUNNYKIN | Ballet Dancer | adult | SHE | AVERAGE | HONEY | DRESS LAVENDER |  |  |
| 60 | Snugglesby | BEARKIN | Hug Therapist | adult | HE | ROUND | MINT | PAJAMAS LAVENDER | BEANIE | SCARF |
| 63 | Splash | PUPKIN | Rescue Swimmer | adult | SHE | STOCKY | CHOCOLATE | OVERALLS WHITE | CAP |  |
| 67 | Sprinklr | ROBOT | Garden Bot | adult | THEY | STOCKY | MINT | NONE MINT |  |  |
| 73 | Crumbelina | CHERUB | Royal Baker | adult | SHE | TINY | SKIN_PEACH | SUIT ROSE | CROWN | CAPE |
| 82 | Lily Lou | FROGLING | Lily Farmer | adult | THEY | PEAR | MINT | TANK TEAL |  | GLASSES |
| 85 | Paintpaw | FOXKIN | Painter | adult | HE | ROUND | SILVER | OVERALLS TANGERINE | BERET |  |
| 97 | Lilypad Lou | FROGLING | Mail Carrier | adult | SHE | ROUND | FOREST | TSHIRT SKY | CAP | BACKPACK |
| 112 | Tidepool | FOXKIN | Surf Instructor | adult | HE | LANKY | WHITE | CROP_TOP TEAL | CAP |  |
| 196 | Soliloquy | GHOST | Playwright | adult | SHE | PEAR | ECTOPLASM | DRESS GRAPE |  |  |
| 198 | Midnyte | BATLING | Goth Poet | adult | HE | TINY | VAPE_PURPLE | DRESS JET |  |  |
| 295 | Batsy | BATLING | Bat Rescuer | adult | SHE | AVERAGE | JET | DRESS GRAPE |  |  |
| 304 | Cello Bello | GHOST | Cellist | adult | THEY | AVERAGE | MINT | DRESS JET |  | BOWTIE |
| 374 | Dr. Hollow | GHOUL | Doctor | adult | HE | LANKY | ECTOPLASM | LAB_COAT WHITE |  | GLASSES |
| 413 | Ramses Ray | MUMMY | Museum Guide | adult | HE | ROUND | CARAMEL | SUIT NAVY | FEZ | BANDAGES |
| 425 | Tutti | MUMMY | Museum Guide | adult | SHE | AVERAGE | CARAMEL | SWEATER_VEST CHOCOLATE | FEZ | BANDAGES |
Species in the set: HUMAN 3, CATFOLK 2, BEARKIN 2, MOUSEKIN 2, PUPKIN 2, MOTHKIN 2, OWLKIN 2, PLUSHIE 2, RACCOONKIN 2, ROBOT 2, SHEEPKIN 2, BUNNYKIN 2, SLIME 2, CHERUB 2, FROGLING 2, FOXKIN 2, GHOST 2, BATLING 2, MUMMY 2, GHOUL 1.

**`kset plaza_dawn`** (`show/series/looks/crowds.shw:29`): `age=adult`, register `pixel`, K = 12. Note: "CO-6 lantern stringers"

| roster id | name | species | job | stage | pronoun | body | fur / skin | top | hat | accessory |
|---|---|---|---|---|---|---|---|---|---|---|
| 4 | Sandwichy | BEARKIN | Sandwich Artist | adult | THEY | TINY | CHOCOLATE | DRESS SKY | BUCKET | BACKPACK |
| 6 | Umbrellina | MOUSEKIN | Lost and Found Clerk | adult | SHE | TOP_HEAVY | LAVENDER | OVERALLS TEAL | BERET | GLASSES |
| 19 | Tuck-In | PLUSHIE | Daycare Worker | adult | THEY | TINY | LEMON | SWEATER PEACH |  | TEDDY |
| 20 | Hugsley | PLUSHIE | Town Mascot | adult | IT | ROUND | MINT | OVERALLS SKY |  | BOWTIE |
| 28 | Rainbow Ewe | SHEEPKIN | Rainbow Painter | adult | THEY | PEAR | LEMON | SWEATER MINT | FLOWER_CROWN |  |
| 29 | Bluebell | BUNNYKIN | Florist | adult | SHE | ROUND | HONEY | DRESS WHITE | FLOWER_CROWN |  |
| 53 | Pirouette | BUNNYKIN | Ballet Dancer | adult | SHE | AVERAGE | HONEY | DRESS LAVENDER |  |  |
| 60 | Snugglesby | BEARKIN | Hug Therapist | adult | HE | ROUND | MINT | PAJAMAS LAVENDER | BEANIE | SCARF |
| 63 | Splash | PUPKIN | Rescue Swimmer | adult | SHE | STOCKY | CHOCOLATE | OVERALLS WHITE | CAP |  |
| 85 | Paintpaw | FOXKIN | Painter | adult | HE | ROUND | SILVER | OVERALLS TANGERINE | BERET |  |
| 97 | Lilypad Lou | FROGLING | Mail Carrier | adult | SHE | ROUND | FOREST | TSHIRT SKY | CAP | BACKPACK |
| 304 | Cello Bello | GHOST | Cellist | adult | THEY | AVERAGE | MINT | DRESS JET |  | BOWTIE |
Species in the set: BEARKIN 2, PLUSHIE 2, BUNNYKIN 2, MOUSEKIN 1, SHEEPKIN 1, PUPKIN 1, FOXKIN 1, FROGLING 1, GHOST 1.

**`kset tent_crowd`** (`show/series/looks/crowds.shw:34`): `age=adult`, register `pixel`, K = 12. Note: "1-06 Hattie's tent audience"

| roster id | name | species | job | stage | pronoun | body | fur / skin | top | hat | accessory |
|---|---|---|---|---|---|---|---|---|---|---|
| 3 | Maestro Mew | CATFOLK | Conductor | adult | HE | STOCKY | PEACH | SUIT JET |  | MONOCLE |
| 7 | Fiddlestick | MOUSEKIN | Violinist | adult | SHE | ROUND | SILVER | SUIT WHITE |  | BOWTIE |
| 10 | Lady Tiara | CATFOLK | Princess | adult | SHE | TINY | BUBBLEGUM | DRESS LAVENDER | TIARA | EARRINGS |
| 14 | Lagspike | HUMAN | Streamer | adult | SHE | ROUND | SKIN_OLIVE | HOODIE LIME | HEADPHONES | GLASSES |
| 15 | Scoutmaster | HUMAN | Scout Leader | adult | HE | TINY | SKIN_BROWN | TSHIRT TEAL | CAP | SCARF |
| 24 | Dr. Quark | ROBOT | Scientist | adult | SHE | ROUND | MINT | LAB_COAT WHITE |  | GLASSES |
| 31 | Plot Twist | HUMAN | Novelist | adult | THEY | AVERAGE | SKIN_UMBER | SWEATER_VEST GRAPE |  | GLASSES |
| 38 | Gumball | SLIME | Candy Maker | adult | HE | TINY | LEMON | TSHIRT LIME | PARTY |  |
| 39 | Squishy | SLIME | Window Washer | adult | SHE | AVERAGE | BUBBLEGUM | OVERALLS CYAN |  |  |
| 52 | Valentina | CHERUB | Matchmaker | adult | SHE | ROUND | SKIN_TAN | DRESS PEACH |  |  |
| 73 | Crumbelina | CHERUB | Royal Baker | adult | SHE | TINY | SKIN_PEACH | SUIT ROSE | CROWN | CAPE |
| 413 | Ramses Ray | MUMMY | Museum Guide | adult | HE | ROUND | CARAMEL | SUIT NAVY | FEZ | BANDAGES |
Species in the set: HUMAN 3, CATFOLK 2, SLIME 2, CHERUB 2, MOUSEKIN 1, ROBOT 1, MUMMY 1.

**`kset bakeoff_crowd`** (`show/series/looks/crowds.shw:39`): `age=adult`, register `pixel`, K = 16. Note: "1-09 bake-off onlookers"

| roster id | name | species | job | stage | pronoun | body | fur / skin | top | hat | accessory |
|---|---|---|---|---|---|---|---|---|---|---|
| 4 | Sandwichy | BEARKIN | Sandwich Artist | adult | THEY | TINY | CHOCOLATE | DRESS SKY | BUCKET | BACKPACK |
| 9 | Dame Fluff | PUPKIN | Knight | adult | SHE | BUFF | PEACH | ARMOR WHITE | HORNED_HELMET | CAPE |
| 12 | Glowbug | MOTHKIN | Firefly Herder | adult | THEY | AVERAGE | PEACH | CLOAK GRAPE |  | SCARF |
| 17 | Updraft | OWLKIN | Balloonist | adult | THEY | PEAR | WHITE | SWEATER CARAMEL | CAP | SCARF |
| 21 | Keysie | RACCOONKIN | Key Keeper | adult | THEY | ROUND | CHARCOAL | OVERALLS TEAL | BERET | GLASSES |
| 26 | Hootenanny | OWLKIN | Night Watch | adult | HE | TINY | CHOCOLATE | OVERALLS GRAPE |  |  |
| 28 | Rainbow Ewe | SHEEPKIN | Rainbow Painter | adult | THEY | PEAR | LEMON | SWEATER MINT | FLOWER_CROWN |  |
| 32 | Inkwell | MOTHKIN | Book Mender | adult | SHE | AVERAGE | LAVENDER | SWEATER LAVENDER | BERET | GLASSES |
| 34 | Dozy Doe | SHEEPKIN | Nap Coach | adult | THEY | LANKY | LEMON | TANK LAVENDER |  |  |
| 37 | Grindella | RACCOONKIN | Skate Coach | adult | THEY | ROUND | CHARCOAL | CROP_TOP TANGERINE | CAP | BACKPACK |
| 60 | Snugglesby | BEARKIN | Hug Therapist | adult | HE | ROUND | MINT | PAJAMAS LAVENDER | BEANIE | SCARF |
| 67 | Sprinklr | ROBOT | Garden Bot | adult | THEY | STOCKY | MINT | NONE MINT |  |  |
| 82 | Lily Lou | FROGLING | Lily Farmer | adult | THEY | PEAR | MINT | TANK TEAL |  | GLASSES |
| 112 | Tidepool | FOXKIN | Surf Instructor | adult | HE | LANKY | WHITE | CROP_TOP TEAL | CAP |  |
| 198 | Midnyte | BATLING | Goth Poet | adult | HE | TINY | VAPE_PURPLE | DRESS JET |  |  |
| 425 | Tutti | MUMMY | Museum Guide | adult | SHE | AVERAGE | CARAMEL | SWEATER_VEST CHOCOLATE | FEZ | BANDAGES |
Species in the set: BEARKIN 2, MOTHKIN 2, OWLKIN 2, RACCOONKIN 2, SHEEPKIN 2, PUPKIN 1, ROBOT 1, FROGLING 1, FOXKIN 1, BATLING 1, MUMMY 1.

**`kset lulla_kids`** (`show/series/looks/crowds.shw:48`): `age=child`, register `pixel`, K = 11. Note: "1-07 the daycare kids (KID, background only)"

| roster id | name | species | job | stage | pronoun | body | fur / skin | top | hat | accessory |
|---|---|---|---|---|---|---|---|---|---|---|
| 18 | Button Nose | PLUSHIE | Student | child | HE | ROUND | LEMON | HOODIE LIME |  | TEDDY |
| 75 | Kit Tumble | FOXKIN | Student | child | HE | TINY | SKY | HOODIE TANGERINE |  |  |
| 122 | Turnip Twin | BEARKIN | Farm Helper | child | THEY | ROUND | LAVENDER | OVERALLS SKY | BUCKET |  |
| 126 | Bitty Boo | SHEEPKIN | Toddler | child | THEY | TINY | BONE | OVERALLS BUBBLEGUM | BUNNY_EARS | TEDDY |
| 166 | Campfire | FOXKIN | Scout | child | SHE | TINY | BUBBLEGUM | TSHIRT FOREST | BANDANA | SCARF |
| 174 | Ringlet | BUNNYKIN | Ring Bearer | child | THEY | TINY | HONEY | DRESS WHITE | FLOWER_CROWN | BOWTIE |
| 192 | Cubby | BEARKIN | Student | child | HE | TINY | MINT | TSHIRT LIME | PROPELLER |  |
| 207 | Puffling | BUNNYKIN | Toddler | child | SHE | TINY | SILVER | HOODIE ROSE |  | PACIFIER |
| 326 | Scamper | PUPKIN | Student | child | HE | TINY | CHOCOLATE | SWEATER BUBBLEGUM | CAP |  |
| 364 | Pippa Pop | CATFOLK | Student | child | SHE | TINY | TANGERINE | SWEATER TANGERINE |  | BACKPACK |
| 433 | Mimsy | MOUSEKIN | Student | child | SHE | TINY | LAVENDER | OVERALLS BUBBLEGUM |  |  |
Species in the set: FOXKIN 2, BEARKIN 2, BUNNYKIN 2, PLUSHIE 1, SHEEPKIN 1, PUPKIN 1, CATFOLK 1, MOUSEKIN 1.

**`kset hellvile_silhouettes`** (`show/series/looks/crowds.shw:54`): `age=adult`, register `pixel`, K = 16. Note: "MT-3 far-side runners, silhouettes only in 101"

| roster id | name | species | job | stage | pronoun | body | fur / skin | top | hat | accessory |
|---|---|---|---|---|---|---|---|---|---|---|
| 500 | Scallywag | IMP | Sulfur Pirate | adult | SHE | LANKY | CHERRY | TSHIRT BLOOD | BANDANA | EYEPATCH |
| 502 | Lady Smog | CACOBLOB | Cloud Courtier | adult | SHE | LANKY | MAGENTA | CLOAK VAPE_PURPLE | CROWN | CAPE |
| 503 | Igorina | HUMAN | Lab Assistant | adult | THEY | HUNCHED | SKIN_PEACH | LAB_COAT WHITE |  | GAS_MASK |
| 504 | Femurfly | SKELETON | Bone Ball Player | adult | SHE | BUFF | BONE | TANK BLOOD | CAP |  |
| 505 | Gutterworth | GHOUL | Ghoul Landlord | adult | HE | LANKY | TEAL | CLOAK CHARCOAL |  | MONOCLE |
| 507 | Rattlecup | GHOST | Poltergeist | adult | SHE | TINY | GRAPE | NONE GRAPE |  | CHAINS |
| 516 | Hopkick | BUNNYKIN | Hop Fighter | adult | THEY | STOCKY | CHARCOAL | HOODIE JET |  | CHAINS |
| 518 | Sausagina | HELLHOUND | Sausage Maker | adult | SHE | BUFF | BLOOD | OVERALLS WHITE |  |  |
| 523 | Condenser | ROBOT | Cloud Engineer | adult | IT | STOCKY | COBALT | LAB_COAT LEMON |  | GLASSES |
| 527 | Cauldra | BATLING | Potion Brewer | adult | SHE | LANKY | JET | DRESS FOREST | WITCH |  |
| 534 | Gunkface | FROGLING | Pipe Fitter | adult | THEY | AVERAGE | FOREST | OVERALLS NAVY | CAP |  |
| 536 | Cherubim | CHERUB | Cloud Dropout | adult | THEY | STOCKY | SKIN_BROWN | LEATHER_JACKET JET |  |  |
| 547 | Mopsworth | SLIME | Sin Bin Janitor | adult | HE | NOODLE | CHARTREUSE | TSHIRT FOREST | CAP |  |
| 559 | Lucinda | MOTHKIN | Fallen Angel | adult | SHE | LANKY | BONE | LEATHER_JACKET CHARCOAL |  |  |
| 569 | Unwrapt | MUMMY | Tomb Realtor | adult | HE | TOP_HEAVY | CARAMEL | ROBE HONEY | CROWN | BANDAGES |
| 588 | Hexley Purr | CATFOLK | Bad Luck Charmer | adult | SHE | BUFF | JET | DRESS JET |  | CHAINS |
Species in the set: IMP 1, CACOBLOB 1, HUMAN 1, SKELETON 1, GHOUL 1, GHOST 1, BUNNYKIN 1, HELLHOUND 1, ROBOT 1, BATLING 1, FROGLING 1, CHERUB 1, SLIME 1, MOTHKIN 1, MUMMY 1, CATFOLK 1.

**`kset storybook_bunnies`** (`show/series/looks/storybook.shw:81`): `age=child`, register `crayon`, K = 6. Note: "CO-2/CO-3 bridge crossing, north side (crowd bunnies)"
Members: `look:sb_bunny_1`, `look:sb_bunny_2`, `look:sb_bunny_3`, `look:sb_bunny_4`, `look:sb_bunny_5`, `look:sb_bunny_6`.
Species in the set: BUNNYKIN 6.

**`kset storybook_imps`** (`show/series/looks/storybook.shw:84`): `age=child`, register `crayon`, K = 6. Note: "CO-2/CO-3 bridge crossing, south side (crowd imps)"
Members: `look:sb_imp_1`, `look:sb_imp_2`, `look:sb_imp_3`, `look:sb_imp_4`, `look:sb_imp_5`, `look:sb_imp_6`.
Species in the set: IMP 6.

**Where crowds are placed, 1: the sets.** A set can carry ambient crowd layers. All of them use a kset of roster
citizens: 14 layers, 101 members (`giggle_adults` 74, `tent_crowd` 9, `bakeoff_crowd` 7, `plaza_dawn` 6, `lulla_kids` 5).

| file:line | set | variant | layer | kset | n | form |
|---|---|---|---|---|--:|---|
| `show/series/sets/fair.shw:29` | hook_a_duck | night | walkers | giggle_adults | 5 | walk |
| `show/series/sets/fair.shw:47` | face_painting | dusk | idlers | giggle_adults | 4 | idle |
| `show/series/sets/fair.shw:48` | face_painting | dusk | walkers | giggle_adults | 4 | walk |
| `show/series/sets/fair.shw:61` | hattie_tent | dusk | audience | tent_crowd | 9 | idle |
| `show/series/sets/fair.shw:79` | lulla_tent | dusk | kids | lulla_kids | 5 | idle |
| `show/series/sets/fair.shw:115` | bake_tent | dark | onlook | bakeoff_crowd | 7 | idle |
| `show/series/sets/fair.shw:132` | fun_fair |  | walkers | giggle_adults | 10 | walk |
| `show/series/sets/fair.shw:176` | whack_an_imp | shut | walkers | giggle_adults | 3 | walk (hidden) |
| `show/series/sets/fair.shw:190` | giggle_wide | lean | crowdA | giggle_adults | 22 | idle |
| `show/series/sets/fair.shw:191` | giggle_wide | lean | crowdB | giggle_adults | 6 | walk |
| `show/series/sets/park.shw:83` | bandstand | rite | crowd | giggle_adults | 10 | idle |
| `show/series/sets/park.shw:84` | bandstand | rite | strollers | giggle_adults | 5 | walk |
| `show/series/sets/town.shw:68` | fountain_plaza | sunset | stringers | plaza_dawn | 6 | idle |
| `show/series/sets/town.shw:69` | fountain_plaza | sunset | walkers | giggle_adults | 5 | walk |

**Where crowds are placed, 2: the shots.** `show/ep101/shots/*.shw` holds 44 crowd statements: randomize 28 statements (865 members), one_look 8 statements (101 members), kset 7 statements (30 members), cast 1 statements (6 members).

* `kset`: real roster citizens, as above.
* `randomize`: looks from the game's random generator, made at shot prep
  (`docs/show/SHOW_ENGINE_SPEC.md:271`, `1580`). Nobody chose them. Four of these also say `who=giggle_adults`,
  which is a kset name; the compiler only accepts a cast character there (`show/tools/showtk/emit.py:676-687`).
* `one_look`: one cast look drawn n times (the Puff Demons).
* `cast`: named characters standing as a group.

So the big festival crowds that the shots add in Acts One to Four are not the roster. Three ksets are used only by a
set layer and by no shot statement: `tent_crowd`, `bakeoff_crowd`, `lulla_kids`. Ksets used nowhere: none.

The daycare is the case to look at. The set `lulla_tent` has a layer of five vetted roster children
(`show/series/sets/fair.shw:79`, `kset=lulla_kids n=5`). The shot then adds its own eleven with
`crowd kids gen=randomize seed=1701 n=11 age=child tags=KID` (`show/ep101/shots/a1.shw:268`), not with
`kset:lulla_kids`. The random generator makes adult-sized looks (height 3..12, any top,
`core/src/resident.c:378`, `602`), so those eleven are not vetted by the kid-look check the way `lulla_kids` is. The show host makes such a crowd with
`resident_default()` and `resident_randomize_look()` and applies no age rule (`show/engine/show_host.c:393-396`).

| file:line | shot | crowd | how it is cast | n | age | looks / who | seed |
|---|---|---|---|--:|---|---|---|
| `show/ep101/shots/a1.shw:233` | a1_06a | tent | randomize | 12 | adult | (the generator's own) | 1601 |
| `show/ep101/shots/a1.shw:268` | a1_07a | kids | randomize | 11 | child | (the generator's own) | 1701 |
| `show/ep101/shots/a1.shw:283` | a1_07b | giggle_bg | randomize | 14 | adult | (the generator's own) | 1702 |
| `show/ep101/shots/a1.shw:300` | a1_08a | giggle | randomize | 40 | adult | K24 | 1801 |
| `show/ep101/shots/a1.shw:316` | a1_08b | giggle | randomize | 40 | adult | K24 | 1801 |
| `show/ep101/shots/a1.shw:345` | a1_08d | giggle | randomize | 40 | adult | K24 | 1801 |
| `show/ep101/shots/a1.shw:364` | a1_08e | giggle | randomize | 40 | adult | K24 | 1801 |
| `show/ep101/shots/a1.shw:608` | a1_11a | giggle | randomize | 30 | adult | K16 | 1901 |
| `show/ep101/shots/a1.shw:633` | a1_11c | giggle | randomize | 30 | adult | K16 | 1901 |
| `show/ep101/shots/a1.shw:651` | a1_12a | giggle | randomize | 50 | adult | K24 | 2001 |
| `show/ep101/shots/a1.shw:704` | a1_12d | giggle | randomize | 50 | adult | K24 | 2001 |
| `show/ep101/shots/a1.shw:720` | a1_13a | giggle | randomize | 120 | adult | K32 | 2101 |
| `show/ep101/shots/a2.shw:32` | a2_02 | party | randomize | 40 | adult | (the generator's own) | 2002 |
| `show/ep101/shots/a2.shw:68` | a2_05 | party | randomize | 40 | adult | (the generator's own) | 2002 |
| `show/ep101/shots/a2.shw:146` | a2_11 | party | randomize | 40 | adult | (the generator's own) | 2002 |
| `show/ep101/shots/a2.shw:175` | a2_13 | demons | one_look | 24 | adult | puff_demon | 2012 |
| `show/ep101/shots/a2.shw:177` | a2_13 | fleeing | randomize | 30 | adult | (the generator's own) | 2013 |
| `show/ep101/shots/a2.shw:192` | a2_14 | demons | one_look | 6 | adult | puff_demon | 2014 |
| `show/ep101/shots/a2.shw:248` | a2_20 | run | randomize | 36 | adult | (the generator's own) | 2020 |
| `show/ep101/shots/a2.shw:265` | a2_21 | run | randomize | 36 | adult | (the generator's own) | 2020 |
| `show/ep101/shots/a2.shw:277` | a2_22 | blur | randomize | 12 | adult | (the generator's own) | 2022 |
| `show/ep101/shots/a2.shw:334` | a2_26 | swarm | one_look | 30 | adult | puff_demon | 2026 |
| `show/ep101/shots/a2.shw:364` | a2_28 | hugs | randomize | 10 | adult | (the generator's own) | 2028 |
| `show/ep101/shots/a2.shw:610` | a2_48 | group | cast | 6 | (from cast) | nana,pip,fuzz,bloom,sunny,random:2048 |  |
| `show/ep101/shots/a3.shw:35` | a3s02 | puffs | one_look | 8 | adult | puff_demon | 3021 |
| `show/ep101/shots/a3.shw:73` | a3s05 | cups | one_look | 6 | adult | puff_demon | 3051 |
| `show/ep101/shots/a3.shw:127` | a3s09 | swarm | one_look | 16 | adult | puff_demon | 3091 |
| `show/ep101/shots/a3.shw:141` | a3s10 | far | one_look | 6 | adult | puff_demon | 3101 |
| `show/ep101/shots/a3.shw:155` | a3s11 | stack | one_look | 5 | adult | puff_demon | 3111 |
| `show/ep101/shots/a3.shw:339` | a3s21 | giggle | randomize | 12 | adult | giggle_adults | 3211 |
| `show/ep101/shots/a3.shw:451` | a3s26 | giggle | randomize | 12 | adult | giggle_adults | 3261 |
| `show/ep101/shots/a3.shw:572` | a3s32 | giggle | randomize | 14 | adult | giggle_adults | 3321 |
| `show/ep101/shots/a3.shw:647` | a3s35 | giggle | randomize | 14 | adult | giggle_adults | 3321 |
| `show/ep101/shots/a4.shw:250` | a4s19 | giggle | randomize | 40 | adult | (the generator's own) | 4519 |
| `show/ep101/shots/a4.shw:312` | a4s25 | giggle | randomize | 40 | adult | (the generator's own) | 4519 |
| `show/ep101/shots/co.shw:42` | co03 | bunnies | randomize | 6 | child | sb_bunny_1..sb_bunny_6 | 301 |
| `show/ep101/shots/co.shw:45` | co03 | imps | randomize | 6 | child | sb_imp_1..sb_imp_6 | 302 |
| `show/ep101/shots/co.shw:242` | co19 | stringers | kset | 8 | adult | kset:plaza_dawn | 1901 |
| `show/ep101/shots/co.shw:245` | co19 | plaza | kset | 7 | adult | kset:giggle_adults | 1902 |
| `show/ep101/shots/co.shw:248` | co19 | plazab | kset | 5 | adult | kset:giggle_adults | 1903 |
| `show/ep101/shots/co_mt.shw:108` | mt05 | hhb | kset | 2 | adult | kset:giggle_adults | 501 |
| `show/ep101/shots/co_mt.shw:110` | mt05 | hh | kset | 3 | adult | kset:giggle_adults | 511 |
| `show/ep101/shots/co_mt.shw:112` | mt05 | hvb | kset | 2 | adult | kset:hellvile_silhouettes | 501 |
| `show/ep101/shots/co_mt.shw:114` | mt05 | hv | kset | 3 | adult | kset:hellvile_silhouettes | 511 |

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
