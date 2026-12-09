# The citizen creator (`SCENE_CREATOR`)

The heart of the "immense customisation": every citizen of Hellvile Park,
the story protagonist included, is made or made over here. Owner: the
creator module.

| File | What |
|---|---|
| `core/src/creator.c` | the scene: state, input, rows, undo timeline, pickers, randomiser, presets, locks, nicknames, writing into the town |
| `core/src/creator_draw.c` | all drawing: tab strip, preview stage, option list, pickers, START menu, copy picker, turntable, the "moving in!" finale |
| `core/src/creator_data.c` | const tables: tabs and rows, 78 species presets (Turkey and Animatronic are the show canon's), 20 outfit sets, 12 voice types, personality texts, tab icons, the creator's unlockables |
| `core/src/creator_grid.c` | the picture grid for part rows (CR6): filters, search, try-on, locked parts |
| `core/src/creator_int.h` | private glue between them |
| `core/include/doomo/part_icons.h`, `core/src/part_icons.c`, `core/tools/part_icons.c`, `core/gen/part_icons_*.c` | the prerendered part icons (CR7), below |
| `core/tests/test_creator.c`, `test_creator_review.c`, `test_part_icons.c`, `test_panel.c` (creator case) | headless editor, review, story-lock, callback, shared-home and rendering tests |
| `core/data/parts/catalog/`, `core/src/part_meta.c`, `core/src/part_age.c` | the part catalog (CR1) and the age gate for parts (CR12), below |
| `core/tests/scripts/creator.txt`, `creator_hellvile.txt`, `creator_grid.txt` | runner walkthroughs (65 screenshots per resolution) |
| `core/tests/scripts/creator_gba_chords.txt` | physical GBA undo/redo release orders, fresh-button search, review and cancellation; shared by the native runner and the GBA harness |
| `gba/harness/scripts/creator_scroll.txt` (`make -C gba test-creator`), `creator_profile.txt` | GBA speed gates and profile (CR9) |

## Opening it

```c
scene_push(&SCENE_CREATOR, arg);
```

| `arg` | Meaning |
|---|---|
| `>= 0` | edit resident `arg` in place (a makeover). If the slot is empty, create a new citizen right into that slot |
| `-1` | new Hillvile (good side) citizen; the first free slot of the district |
| `-2` | new Hellvile (bad side) citizen, hellborn |
| `-3` | the story protagonist, `town_res(DOOMO_PLAYER_ID)` |

When the player finishes or cancels, the creator pops itself (or, if it is
the only scene, goes to `SCENE_TITLE`). Afterwards:

```c
int  creator_last_result(void);       /* id written, DOOMO_PLAYER_ID, or -1 = cancelled */
const char *creator_nickname(int id); /* "" if none */
```

(both declared in `scenes.h`).

### Household creation and story progress

Manual new residents and household creation become available after **Welcome
Home**, the Chapter 1 completion achievement (`UL_STORY_CH1_DONE`, existing save
bit 644). `family_creation_unlocked()` also recognizes an older save already in
Chapter 2 or later. The required story protagonist (`-3`) and makeovers of
existing residents remain available before this milestone.

A locked entry opens a full-screen explanation instead of an editable draft.
A, B or START returns to the caller with result `-1`. The creator checks the
gate again before finishing and at the write boundary, including when a name
keyboard callback returns after progress has changed. No new save field is
needed, and existing residents and households retain their identities.

The apartment screen explains the same milestone at empty homes. Before the
unlock, the new-island screen labels **Empty Island** as locked and directs the
player to Classic or Random, so it cannot replace their town with an island
they cannot populate. The delayed island-name callback also checks the gate.
Already earned progress carries into a new island; later legacy story progress
is recorded before the old chapter state is cleared.

Residents may still meet and form shared homes naturally. The selected
apartment card shows both residents' names, and visits resolve the shared home
without changing either resident's ID. Editing a shared-home resident shows
their actual home address and saves changes only to the selected person.

## The tabs

L / R switch tabs. The strip highlights the active icon, and the list header names the tab. Every
row edits exactly one byte of a draft `DoomoResident`, so *every* field of
`DoomoLook` and every identity field of `DoomoResident` is editable (the
test `creator_rows_cover_every_field` checks it). Section captions
("~ Eyes ~") group long tabs.

| Tab | Rows |
|---|---|
| Species & Body | species, species preset, body, height, build, skin / fur / goo / plating (8 natural tones + 32 paints) |
| Head & Face | head shape, head size; eye style, colour, size, spacing, height, tilt, count (1-3); brows, brow height; nose, nose size, mouth, mouth size, fangs; ears; the 8 cheek flags (blush, freckles, scar, bandage, beauty mark, tear tattoo, dimples, sparkles) |
| Hair | style, colour, highlight (or none), "match fur", facial hair |
| Supernatural | horns, horn colour, horn size; tail, wings, halo; marking, marking colour; aura |
| Outfit | outfit preset; top, top colour, print, print colour; bottom + colour; shoes + colour; hat + colour; accessory + colour |
| Voice | voice preset; pitch, speed, quality, intonation, accent (0-31); "Test it!" plays the catchphrase as voice babble in a speech bubble |
| Personality | movement, speech, expression, attitude, quirk (0-15) with a live panel: personality type name, description, quirk level and how they say hello; Age (Adult, Baby, Toddler, Child, Teen, Elder: the saved life stage, see ROSTER.md. Never randomised; the story hero is locked to Adult/Elder, and a premade citizen who keeps their roster name cannot be made older than canon) |
| Profile | name and nickname (on-screen keyboard), pronouns, who they crush on, birthday month and day, favourite food, hated food, hobby, music, favourite colour, fear, catchphrase |
| Home | moves to Hillvile / Hellvile (new citizens only, and in the story only once the wall is down), born in (heritage, `RF_HELLBORN`), favourite (`RF_FAVORITE`), plus a live preview of the apartment block with their window lit up (floor / room of the slot, free homes) - or the protagonist's HaHaland cottage |

The list header shows **Basics** or **Details**. When the selected row belongs to a section whose caption
has scrolled away, the header also names that section. SELECT + UP / DOWN jumps between sections. Every row has a help line saying what it is for and how to
change it (`cr_row_help`). On 240x160 the existing detail footer shows that help after four seconds
on an unchanged row; long help scrolls from its beginning. Changing a value or moving to another
row brings back its immediate detail, and browsing presets or locked parts keeps their apply/unlock
feedback. On 320x240 a second footer line shows the help. The START menu's **Rows** entry (LEFT / RIGHT or A) switches between *every
detail* (the default, every row) and *just the basics*, which hides the fine-tuning rows
(`cr_row_level` 1: the proportion sliders, the cheek extras but blush and freckles, the hair
highlight, Match fur, eye count, fangs, the voice's quality / intonation / accent, the marking and
print colours). Every part row stays in the basics.

The main button bar keeps the selected row's action and **START Menu** visible. Its action follows
the row (Pick, Edit, Toggle, Apply, Hear or directional Adjust); a locked preview offers Back.
Turn, section navigation and available undo/redo shortcuts share the remaining space. The tab
strip keeps its L/R labels, and all shortcuts work throughout the editor. English and Spanish,
including bold text, are checked for fitting on the GBA, PlayStation and Dreamcast button layouts.
Pick, Hear and Save changes currently use the normal English fallback in Spanish; the other
primary actions and Menu reuse existing translations. Name entry uses Edit, since the shared
Type translation describes a category rather than entering text.

Values show their catalog names (`doomo_*_names`); a part row's footer names its themed set too
("Top Hat 4/24 - Mayor Giggs' Tea Party"; on 240x160 only when it fits). Lists cycle with
LEFT/RIGHT; A on a **part row** opens the picture grid (below), A on any other list opens a picker
with every choice. Colour rows show a swatch
and A opens a swatch grid (8 columns; skin adds the 8 natural tones;
hair highlight has "None" in an 11-column grid). Sliders show their value
and their two ends in the detail line ("Short <-> Tall"). Long values
scroll as a marquee on the selected row.

Changing the species brings that species' parts along (skin, head shape,
ears, nose, mouth, fangs, horns, tail, wings, halo, fur marking, eye count -
`cr_species_base` in `creator_data.c`); eyes, hair and outfit stay.

## Controls

| Button | Main list | Picture grid | Pickers | Turntable |
|---|---|---|---|---|
| UP / DOWN | row | cursor (a row of pictures) | choice | walk on/off (UP), auto-spin (DOWN) |
| LEFT / RIGHT | change value | cursor (tries the part on) | page (list) / move (swatches) | turn (8 directions) |
| A | open grid / picker / type / toggle / apply preset | wear it (refused, with a shake, when locked) | choose | tumble |
| B | back; with changes: "Discard?" | back (puts the old part back) | cancel (restores the value) | back |
| L / R | tab | filter chip | page | - |
| START | creator menu | find by letters | - | back |
| SELECT (tap) | turntable | show all (clears the chip and the search) | - | back |
| SELECT + UP / DOWN | jump to the first row of the previous / next section of the tab | - | - | - |
| X / Y | undo / redo (GBA: SELECT+A / SELECT+B) | - | - | - |

The GBA undo/redo chords keep the player on the current editor row when either
button is released first, or both are released together. A later SELECT tap
still opens the turntable, and a new A/B press works normally. The periodic
section-jump tip uses the controller's mapped button name: SELECT on GBA and
PlayStation, **START+Y** on Dreamcast. Its compact section and tab labels use
the existing translations and fit both screen sizes.

The START menu lists only what applies, in five groups with a thin rule
between them: **Move in! / All done!** | Randomise (one entry: LEFT / RIGHT
switches *all* / *this tab*; the Home tab only has *all*) | Undo (n), Redo (n)
(each only while there is something to undo / redo) | Copy a look...,
Possessed peek | Start over / Reset changes (only once something changed),
Quit. Nothing is shown greyed out. `cr.menu_sel` holds a `CM_*` id, and
`cr_menu_list()` / `cr_menu_index()` give the visible order for tests.

### Resident review

Press **START**, then **SELECT**, to open the optional resident review. The
figure remains visible beside a summary of the draft's name, age, species,
personality and home. Six shortcuts open Appearance, Voice, Personality,
Name & profile, Home, or the normal finish action. This makes it possible to
move directly to the part of the editor the player wants to change.

UP / DOWN selects a shortcut and A opens it. On the finish row the A prompt
says **Move in!** for a new resident or **Save changes** for an existing resident
or protagonist. B or SELECT returns to the tools
menu; START returns directly to the editor. These transitions preserve the
draft, undo history and current tab rows. Finishing from the review uses the
same name requirement, unlock checks and save path as the normal menu.
The familiar **START, A** finish shortcut still works without opening review.

The review uses the existing retained preview and panel system at both
240×160 and 320×240. Native regression tests compare complete cached and
uncached frames through selection changes and review/menu transitions.

## The preview

* The citizen stands on a plain stage with a contrasting floor and platform. A change makes the
  figure hop. The camera switches to a plain portrait background for face and headwear work.
* The camera follows the row (`cr_camera`, CR6): on the Head & Face and Hair tabs and on the hat,
  horn and halo rows (and their colour / size rows) a close-up bust (`portrait_render`, re-rendered
  only when its animation phase changes, with the entire portrait fitted to the handheld pane); on the
  shoes and bottom rows the legs (the lower half of the figure at 2x, 3x on 320x240); on the tail
  and wings rows the citizen turns round ("Back view", the fighter's back view).
* SELECT turns the preview into a turntable (`fighter_render`, 8 views,
  walk cycle, a tumble).
* "Possessed peek" shows the citizen possessed (just for fun).
* A locked part is worn by the citizen in lavender: only the part itself (the pixels where the
  look wearing it differs from the draft without it; for a part that reshapes the head, only the
  colours the draft does not use). A compact lock marks the preview and the footer gives the unlock
  condition. Other locked options (paints, presets) still show as a lavender silhouette.
* The look on screen is throttled (a new figure costs about two GBA ticks; on the GBA it is drawn in
  slices while the last one stays up, "Speed" below),
  so holding a direction stays smooth.

## Locks

`unlock_option_ok()` / `unlock_paint_ok()` decide. A locked option can be
browsed (the part in lavender on the citizen, its name and the whole hint in the
footer: a marquee on 240x160, two lines on 320x240; a padlock in pickers and on
the grid's lavender icon) but never chosen: A is refused with a shake. A value the
citizen already had when the creator opened is grandfathered (a premade
citizen keeps their Goat Eyes). Presets containing a locked option show a
padlock and can't be applied. The randomiser and "copy a look" replace any
locked value with an allowed one.

The creator's own unlockables (ids 256..319, `doomo_unlocks_creator`):

| Unlock | How |
|---|---|
| Sparkle Eyes, Witch Hat, Star Freckles, Monocle, Unicorn Horn, Platform Shoes, Fez, Goat Eyes, Skull Cap, Lab Coat, Heart Head, Fly Wings, Pompadour | create 1, 3, 5, 8, 12, 15, 18, 22, 30, 40, 50, 75, 100 citizens |
| Spiral Horns | move a new citizen into Hellvile |
| Mutton Chops | give a citizen a makeover |
| Cowboy Hat | create yourself for the story |
| Bushy Brows | undo 30 times in one sitting |
| Nose Ring | test 10 voices in one sitting |
| Scales | randomise 25 times in one sitting |
| Bowl Cut | copy the look of a premade citizen |
| Lizard Tail | peek at a possessed preview |

## Tools

* **Undo / redo**: a 20-snapshot timeline (19 undo steps). Holding a
  direction on one row merges into one step.
* **Randomise all**: `resident_generate()` (cute by default), or
  `resident_generate_hellborn()` for Hellvile citizens; keeps a typed name,
  the heritage and the slot.
* **Randomise this tab**: only that tab's fields (the Body tab keeps the
  species coherent).
* **Copy a look** opens a preview of the town's residents or the 1,000 premades. START searches for
  letters anywhere in the displayed or original name. For example, enter `Giggs` to try the roster's turkey Mayor. SELECT,
  L or R switches sources and keeps the search. The counter shows the selected match and total.
  A copies the base appearance and extended look subject to the usual unlock and age rules.
  B returns to the editor. Undo restores the previous look.
* **Presets**: 3 per species (72), 20 outfit sets, 12 voice types; LEFT /
  RIGHT previews a preset on the figure, A applies it.
* **Name ideas**: LEFT/RIGHT on the name rolls a cute (or spooky) name;
  on the nickname it rolls "Mo-chan", "Lil Mochi", "MoMo"...
* **Reset / Start over**, **Quit** (asks before discarding).

## Finishing

1. The name must be non-empty. If the player never typed or picked one
   (or the protagonist is still the placeholder "You"), the keyboard opens
   first; cancelling it returns to the Profile tab.
2. `resident_sanitize()` on the record.
3. New citizen: `town_alloc(district)` (or the given empty slot), status
   ALIVE, `RF_CUSTOM`, `progress_add(PROG_CITIZENS_CREATED, 1)`. If the
   district is full, a toast says so and nothing is written.
   Edit / protagonist: only the identity fields are copied (look, name,
   voice, personality, profile, heritage and favourite flags) - stats,
   status, relationships, the slot and everything else stay. `RF_CUSTOM`
   (and `RF_PLAYER` for the protagonist).
4. `portrait_invalidate(id)`, the nickname is stored.
5. The finale: the citizen hops over to Hillvile Towers / Hellvile Pits
   (or their HaHaland cottage) with confetti, or takes a bow on a curtain
   stage after a makeover. A (or a few seconds) returns.

Cancelling leaves the town byte-for-byte unchanged
(`creator_cancel_leaves_the_town_unchanged`).

## The age gate for parts (CR12)

Every part has an age class in the catalog (below): **all**, **teen** (TEEN+) or **adult**. Built-in
content is non-explicit; "adult" is for things like a wine glass prop (owner default), never anything
sexual, no tobacco, vape or drug props, no gore. While the draft's Age row is a minor stage:

* a part above it is **not offered**: LEFT / RIGHT skip it, the picker neither lists nor counts it
  (`cr_value_hidden()`, `cr_visible_count()`). There is no "18+" badge: for adults such parts look
  like any other part;
* changing the Age row to a younger stage swaps every such part for its slot's default and says so in
  a toast ("Traffic Cone is for grown-ups - swapped for None"); randomise and copy-a-look sweep the
  same way quietly; `write_town()` filters the record once more before it is stored;
* the renderer enforces it too: `look_for_stage()` (portrait_age.c) drops the part, so a premade, a
  copied look, an inherited baby look or a hand-edited save never shows one on a minor;
  `resident_generate*()` and `sim_make_baby()` filter what they roll or inherit.

TEEN+ needs a teen, an adult or an elder; ADULT needs an adult or an elder. A slot's value 0 is always
**all** (the build refuses anything else), because the gate swaps to it. Today no part is tagged teen or
adult, so nothing changes for any citizen; the gate is in before the first such part goes live (the
art batches tag them in the catalog). Tests: `test_creator.c` (`creator_hides_parts_above_the_drafts_age`,
`creator_age_change_swaps_grown_up_parts_and_says_so`) and `test_part_meta.c` (4,000 random looks at
every minor stage never render an adult part), through the host-only override `part_age_test_set()`.

## The part catalog (CR1)

`core/data/parts/catalog/` names every part the creator can show, one text file per slot, compiled by
`tools/partcat_build.py` (a `make gen` generator, checked by `make check-gen`) into
`core/gen/part_meta_data.c` / `part_meta_ids.h` (names, sets, tags, age, method, state, cost weight,
shape chip, a sorted name index) and `core/gen/part_age_data.c` (only the parts that are not *all*:
resident on every platform). API: `core/include/doomo/part_meta.h` (`part_meta_find`, `part_name_of`,
`part_search` by letters in the name or the set name, `part_set_info`, `part_age_ok`, the filters).
On the PS1 `part_meta.c` and its data link into the creator overlay (`ps1/tools/ovl_plan.py`).

```
slot hat list=hat name="Hat" shapes=caps,soft,tall,wide,crowns,ears,helmets,hoods method=P target=40 new=F
0   "None"           set=basics tags=plain
3   "Top Hat"        set=teaparty tags=formal,showcanon shape=tall
24  "Gumdrop Hat"    set=candy tags=candy,cute shape=soft method=F state=hidden
```

* **A part** is one value of one list. The list is a gene field (`list=hat`: its `GF_*` id), the species
  (`PL_SPECIES`) or a deep field (`deep=DF_LASH`: `PL_DEEP0 + DF_x`, provisional shim ids until P0).
* **Keys:** `set=` (one of `sets.txt`: every part is in exactly one of 25 themed sets, e.g. Hellvile Pits
  Punk, HaHaland Candy Co., Bonejangles' Party Pals, Indie Art Jokes, Mayor Giggs' Tea Party; a third of
  the themed sets are `reward=yes`), `tags=` (`tags.txt`, 31 theme tags), `age=all|teen|adult`,
  `method=P|S|F|T|C` (painter code, script, family, tool data, code variant), `shape=` (the slot's shape
  chips), `hides=` (`hides.txt`: what it covers, for "Hidden by" chips), `state=live|hidden|planned|test`.
* **States:** *live* is selectable today; *hidden* is drawn but not selectable until its list is flipped
  live (the 6 B76 halos, the 45 wave-2 choices, the CR2 family batch); *planned* is named, not drawn;
  *test* is a VM demo value.
* **Ids are append-only.** `core/tests/golden/part_ids.txt` freezes every live part (364 today);
  `partcat_build.py --freeze` appends new ones after a sign-off. The build and `test_part_meta.c` refuse
  a removed, renamed or un-lived shipped id.
* **Targets:** `target=` / `new=` in a slot line and `planned.txt` hold the creator plan's 1,611 new
  parts (524 in the gene, 1,087 deep) per slot, for `tools/part_budget.py`.
* **Costs:** `costs.txt` is MEASURED by the unit test `part_costs_match_the_renderer` (units of 64 pixel
  visits over the slot's value 0, bust + figure + chibi); refresh with `build/tests --update-golden
  part_costs_match_the_renderer` then `python3 tools/partcat_build.py`. The creator's coming Busy meter
  (CR9) sums them.
* Rejected at build time: unknown set / tag / hide / shape / field, a value past the field's width, a
  repeated name in a slot, a part without a set or tag, `method=S` without a script, a script without a
  catalog line or on a list no painter draws scripts for, and a value 0 that is not `age=all`.

Today: 35 slots, 433 parts (364 live, 66 hidden, 3 VM demos), 25 sets. `python3 tools/part_budget.py`
prints the per-slot table.

## The picture grid (CR6)

A on a part row (every row whose list is in the part catalog: species, body, head, eyes, brows,
nose, mouth, ears, hair, facial hair, horns, tail, wings, halo, marking, aura, top, print, bottom,
shoes, hat, accessory) opens `creator_grid.c` over the list window:

* a grid of the row's choices as pictures (the part icons below): 6 x 3 cells of 21 px on 240x160,
  7 x 5 of 24 px on 320x240, scrolling by rows; the citizen's original part has a gold star, a
  locked one shows its picture as it is on a lavender cell with a padlock (you can see what it is);
* the cursor tries each part on at once (the preview's camera follows the slot); A keeps it (one
  undo step), B puts the old one back;
* **filter chips**, stepped with L / R: All, Unlocked (when the slot has locked parts), the slot's
  shape chips (hats: Caps, Soft, Tall, Wide, Crowns, Ears ...) and its themed sets (Mayor Giggs'
  Tea Party, Hellvile Pits Punk ...); the header counts "3/8 of 24";
* START searches both the displayed and English names of parts and themed sets. Matching ignores
  case, and Spanish accents can be typed as their plain letters on the controller keyboard. The letters
  show next to the chip. SELECT clears the search and filter and keeps the highlighted part when it is available;
* the footer names the part and its set, or for a locked one its name and how to unlock it (the
  whole hint: a marquee when it is longer than the line, on both screens);
* parts above the draft's age class are not listed at all (CR12);
* every choice's lock bit is worked out once when the grid opens (`cr.g_lock`);
* a chip is one byte (kind in the top 3 bits, shape or set index in the low 5) and the slot's sets
  are gathered in a 32-bit mask, so the catalog may have at most 32 themed sets: `creator_grid.c`
  stops the build past that (`PART_SET_COUNT <= 32`). CR4's ~120 sets need a wider chip first.

## Part icons (CR7)

Every live part of the grid's slots (351 today) has a 20x20 icon made at build time from the real
renderer by `core/tools/part_icons.c` (`make -C core gen`; `make check-gen` regenerates and
compares; `make -C core part-icons-sheet` writes the contact sheet `build/sheets/part_icons.png`):

* bust slots (head parts, hats, hair, horns, halo, accessory, species) are framed from the
  portrait, body slots (body, tops, prints, bottoms, shoes, tails, wings, markings, aura) from the
  full figure; each slot uses one window for all its icons (the pixels its choices change, squared),
  box-sampled to 20x20 keeping the most common part colour of each box (the darkest on a tie);
* in slots whose first choice is None / Bald / Barefoot / Solid the part is shown alone on a flat
  grey silhouette of the mannequin (moved with parts that move the citizen, e.g. platform soles;
  hats and horns keep only colours the mannequin does not use), and choice 0 gets a red slash; the
  other slots (species, eyes, head shapes, mouths, ears, body types) show the part in colour on a
  bald mannequin;
* at most 15 colours an icon. `core/gen/part_icons_data.c` holds the raw icons (140 KB of ROM,
  GBA and native blit them from ROM); `core/gen/part_icons_rle.c` the same packed at 4 bits a pixel
  (122 KB for all 769 icons, `part_icon_unpack`): the PS1 links only the tables of these in the creator
  overlay group (`DOOMO_ICONS_RLE`), keeps the packed bytes in SPU RAM (CR10, `PARTS.BIN`), and unpacks one
  icon into `cr.icon_buf` before `plat_image` uploads it to the VRAM image cache (each icon has its own uid). Tests (`test_part_icons.c`): one icon per live
  part, packed == raw, at most 15 colours, stable uids.

When CR3 flips more lists live and CR4 adds parts, `make -C core gen` draws their icons too (the
PS1's packed icons grow with them; since CR10 their bytes are in SPU RAM, not in the creator overlay).

## Speed (CR9)

### December 3 handheld and console measurements

The same mGBA controller script ran on the V20 baseline (`8e09e74c`) and the revised release.
Each row covers 120 or 130 logic ticks. The handheld now keeps the copy list on both display pages
and reads the premades' names and species directly from the roster.

| GBA interaction | Drawn FPS, before → after | Average work (ms) | Worst work (ms) |
| --- | ---: | ---: | ---: |
| Scroll the species grid | 26.9 → 29.7 | 24.8 → 18.5 | 51.7 → 39.6 |
| Change the Outfit value | 27.8 → 29.7 | 25.4 → 20.7 | 44.9 → 39.5 |
| Pause on Copy a look | 29.7 → 30.1 | 26.4 → 3.6 | 36.8 → 29.5 |
| Scroll the premade cast | 27.8 → 29.9 | 28.3 → 16.7 | 126.9 → 32.1 |

`make -C gba test-creator` gates grid scrolling, Outfit value edits, and cast browsing at 28 drawn
FPS. It also enters Free Play through the title, creates an empty island, spells Giggs on the
handheld keyboard, copies the look, and returns to the island with the first resident.
[First-resident screenshots](media/creator-first-resident.png)

On the PlayStation release in PCSX-Redux, the worst displayed-frame gap fell from 50.0 to 33.3 ms
while scrolling the grid and from 66.7 to 50.0 ms while changing an Outfit value. Flycast presented
120 frames in 239–240 video refreshes. Play! measured 29.91–30.09 logic ticks per emulated second
in the tested Creator windows. Its renderer skips identical uploads, so that logic rate also includes
ticks that reuse the previous picture.


Measured with `make -C gba profile-creator` (the CR0 script) on the GBA (libmgba, drawn fps /
average work of a drawn tick; a 30 Hz tick is 33.4 ms):

| | before (CRA) | first CR9 pass | now |
|---|---|---|---|
| idle (Species & Body tab) | 12.7 / 57.2 ms | 27.2 / 32.0 ms | **30.0 / 15.6 ms** |
| rows scrolled (Outfit) | 12.9 / 56.8 ms | 18.3 / 46.2 ms | **26.2 / 27.7 ms** |
| hat grid scrolled | 7.6 / 95.4 ms | 17.1 / 49.5 ms | **21.1 / 39.3 ms** |
| a value held (Outfit, Top) | 8.6 / 85.0 ms | 11.3 / 64.7 ms | **20.5 / 40.2 ms** |

`make -C gba test-creator` (`creator_scroll.txt`, expect-fps floors at about 85-90% of today) measures
idle 30.0, the species grid at rest 29.9, rows 26.8, a value held 19.8 and the species grid scrolled
16.5. The owner's target is a steady 30 everywhere: idle and the grid at rest reach it; the gap is a
held direction, where each step redraws the list window (~10 ms on the GBA) and each new look is a
whole figure or bust (~0.9M cycles) drawn in slices. Where each change applies:

* **every platform** (the same on native, the GBA, the PS1 and the Dreamcast): the list cursor, the
  selected row's arrows, the slider heart and the toggle hold still (no bob); the tab strip is drawn
  last; the bust comes from the portrait cache (`portrait_image_look`); the backdrop is not drawn
  under the list window, nor under the pane but on the PS1 (its one-hole backdrop code keeps its
  resident RAM at the 72 KB plan gate; the same pixels);
* **the GBA and the PS1** (`CR_SLICE`): a new look or camera is drawn in slices while the last one
  stays up and lands with its hop, and the camera waits for the cursor to rest;
* **the GBA only** (`CR_CALM`, a listed speed step): the still stage (no blink or breathing, still
  wallpaper, motes and backdrop), the retained preview pane and button bar, `ui_glint_hold`,
  `plat_panel_solid` and `portrait_pump`. Native and the Dreamcast animate the preview as before.

What landed:

* **a new look in slices** (`creator_draw.c` `pane_view`): the pane shows `cr.disp` (look, the look
  without a browsed locked part, camera) while the portrait cache draws the wanted one, `cr.pend`,
  in slices (`portrait_hold(2)`, one layer group a tick, more at the end of a frame with room:
  `portrait_pump`), then it lands with a hop and a sparkle; a look is started once it has rested two
  ticks, so a held direction streams the names past and the figure catches up when it rests; a view
  the cache cannot start is drawn at once after 24 ticks. The bust comes from the cache too
  (`portrait_image_look`), so a new expression is sliced as well (it was a whole ~45 ms render);
* **the camera waits** for the cursor to rest 6 ticks on a row before it zooms (scrolling through
  the Outfit rows draws no bust / legs view for every row passed);
* **retained panels everywhere**: the preview pane and the button bar are panels too (the tab strip,
  the list and the grid already were); the stage stands still (no drifting wallpaper hearts, no
  motes, a still backdrop), windows have no sliding glint (`ui_glint_hold`), and every creator panel
  is put back as its whole rect (`plat_panel_solid`, platform.h: one copy a row instead of one per
  rect of its body);
* **the backdrop is not drawn under the pane** (`ui_backdrop_holes`, two holes: the list window and
  the pane; the PS1 takes the first only; the same pixels);
* **the locked-part overlay** (`lock_compose`) skips the pixels that agree a word at a time and keeps
  the draft picture's colours per picture (~17 ms on the GBA before);
* the first pass (still there): the lock memo, the tab / list / grid panels, the still pose.

`core/tests/test_panel.c` plays the creator with the GBA's way switched on (`cr_calm`, a fake portrait
clock at one layer group a tick): every frame is pixel-identical with the panel cache on and off;
`test_creator.c` checks that a new look lands in slices with the old one up meanwhile, and that the
camera waits.

**PS1** (`ps1/harness/scripts/creator_speed.txt`, the same moves, run by the disc's harness target with
expect-fps floors; PCSX-Redux): idle 30.1, rows 30.0, a value held 29.9, the species grid scrolled
24.5 (22.0 before the PS1 took the sliced looks: `CR_SLICE`, the part of `CR_CALM` the PS1 uses; its
preview still animates and it has no panels; 24.7 while the PS1 still cut the pane out of the
backdrop too). The gap on the PS1 is the species grid held, where
every step is a whole new body. Memory: the packed icons (58 KB) and the part catalog
(`part_meta_data`, 14 KB) are generated files, which `ovl_plan.py` used to keep resident; they join
the creator overlay group, and the creator group now loads low over the borrowed `.bss` like the
house (`BORROW_GROUPS`; nothing of the creator draws a 3D view, syncs the world or touches the
card), so its 150 KB need about 100 KB of slot. On `696ffa6` the disc ends 79,568 B below the stack
top: 14,032 B above the 64 KB reserve and 5,840 B above the 72 KB plan gate (CRB's resident cost:
80 B; docs/PS1.md has how it was brought down from 832 B).

### S3-2: no whole portrait or chibi inside a frame (2026-11-15)

The speed audit 3's S3-2 (docs/GBA.md "Speed wave 3: S3-2" has the table, docs/PORTRAIT.md "UI previews"). Creator area:
`core/src/portrait.c`, `gba/src/pslice.c`, `ps1/src/pslice.c`, and one line in `creator_draw.c` (the move-in scene's figure
is a UI preview). **The creator's own preview is not changed**: it holds with `portrait_hold(1 / 2)` and a patient
job (CR9), and the creator windows measure the same as after S3-3 (entry, tab changes, swatch move 24.4 fps with a 100 ms
frame, hat try-on 23.4 with a 107 ms frame): what makes those frames was not profiled here
(left open: the swatch and try-on moves, the entry's 162 ms).

### S3-3: the held frame and panels drawn first (2026-11-13)

The speed audit 3's package S3-3 (the old G2-CR). Two GBA pieces and one PS1 piece, all in
`creator_draw.c`, `creator_grid.c` and `part_icons.c`.

* **The held frame** (the saved G2-CR work, GBA only: `CR_HOLD` = panels and `CR_CALM`). On the still
  stage nothing but four regions ever changes: the tab strip, the list window (or the part grid in its
  place), the preview pane and the button bar. After one full frame (`cr_still`: nothing is moving,
  `hd_strip`: the button bar's rows have a clean copy, `plat_strip`) the platform keeps the picture in
  both pages (`ui_modal_hold`), and a tick draws only the regions whose key changed, on two drawn ticks
  (one for each page); a tick with nothing new draws nothing. A skipped (catch-up) tick no longer
  drops the bar's clean copy (`cr_draw` set `hd_strip` to 0 on every skipped tick, so under any load the
  held frame never began).
* **Panels drawn first** (`cr_region_pre`, the recipe of S2-6). A region whose key the platform cannot
  keep (it was not begun with that key on the last drawn tick: `pk_key`, `pk_dn`) is drawn before its
  panel, on the fast path, and then taken as one solid panel (`cr_region_pre_end`: begin, solid, end with
  nothing between them). Drawn inside a panel every 2D call is routed and checked (`pn_route`,
  `plat_rect_slow`, `vid_route`: 10-30 ms more on a capture frame). The tab strip, the list, the grid and
  the pane do it; the button bar does not, because `ui_hint`'s own pill is a retained panel too and a
  top-level one is not put back from the page the creator's panel keeps (the bar vanished: the
  panel test caught it). `plat_ui_loops()` runs before the pane's frame, so the figure's 2x and 3x
  scaled images take the UI group's loop (S2-5).
* **PS1: the grid's unpacked icons stay** (`part_icon_image_kept`, `grid_icon`). `part_icon_unpack` was
  30% of the hat grid's try-on frames: every cell was unpacked again on every draw. Each cell's icon now
  stays in the tail of the overlay slot (`plat_scene_scratch`, 48 cells x 400 B; the creator group
  needs about 100 KB of the 131 KB slot; no resident RAM, no new `ovl_plan.py` entry: the call returns
  NULL when the room is not there and the old unpack runs).

Measured on the GBA (libmgba, `sync on`, seed 1; `make -C gba test-creator` and `make -C gba
test-speed2 SPEED2=creator`; drawn fps, frames of 50 ms or more in brackets):

| window | before (`4c0f369`) | after |
|---|---|---|
| idle | 30.0 | 30.0 |
| grid scrolled (species) | 17.2 | **26.8** |
| rows (Outfit, DOWN held) | 29.4 | **30.0** |
| a value held (Outfit, Top) | 22.2 | **29.4** |
| tab change to head, hair, supernatural, outfit: frames over 33 ms | one of 50 and one of 67 | two of 50 (none longer) |
| tab change to voice, home / personality, profile | 2 / 1-2 over 33 ms, one of 67 on voice | 1 / 0 over 33 ms, none over 50 |
| hat grid (bust camera) | 27.2 | **29.8** (none over 33 ms) |
| hat grid try-on move | 15.2 | **26.9** (7 frames of 50 ms, none longer) |
| hat grid filter chip | 21.7 | **30.5** |
| colour swatches / swatch move | 30.0 / 26.0 | 30.0 / 26.0 |

PS1 (PCSX-Redux, `creator_speed.txt` and `speed2_creator`): grid scrolled 29.39 -> **30.00**, hat grid
try-on 28.57 -> 29.03 (2:27 3:1 4:1 against 2:26 3:2 4:1: one frame less; the target 30 is not reached),
idle, rows and a value held unchanged (30.13, 30.13, 29.88). The disc ends at the same address as before
(0x801efe60, 64 KB below the stack top with the boot FMV): no resident byte.

**Re-measured on the landed tree (S3-3 on top of CR3, `0df7284`; the numbers to trust).** CR3's longer lists and
new rows moved the baseline, so the table above (measured on `4c0f369`) is the first build's. On `0df7284` itself
and with S3-3 (same commands; `make -C gba test-creator`, `test-speed2 SPEED2=creator`), drawn fps:

| window | `0df7284` | with S3-3 |
|---|---|---|
| grid scrolled (species) | 17.1 | **27.7** |
| rows (Outfit, DOWN held) | 27.3 | **29.9** |
| a value held (Outfit, Top) | 17.9 | **27.9** |
| idle (work per tick) | 30.0 (16.0 ms) | 30.0 (3.9 ms) |
| hat grid (bust camera) | 29.0 | 29.0 (no gain; target 30 not reached) |
| hat grid try-on move | 21.3 | **23.4** (target 22 met; 10 frames of 50 ms or more, was 14) |
| hat grid filter chip | 26.3 | 26.4 (no gain here; the 30.5 of the first table was before CR3) |

Tab changes: on `0df7284` every tab change had a frame of 50 to 84 ms and six had a frame of 67 ms or more (worst
84 ms); with S3-3 none has a frame over 50 ms. Frames of 50 ms per change: home 0, voice 1, profile 1, hair,
supernatural, outfit and personality 2, head and face 3. The audit's "at most one 50 ms frame" holds on three tabs of
eight. GBA sizes: EWRAM 15,444 B free (as CR3), IWRAM resident 11,256 B, main stack 6,308 B, all
unchanged. PS1 (PCSX-Redux, boot FMV disc): `_end` 0x801ef4e0, 68,368 B below the stack top, identical to CR3's
landing (+0 B); `creator_speed.txt`: idle 30.13, grid scrolled 29.39, rows 30.13, value 29.88; `speed2 creator`:
every window 30.0 or more, the hat grid try-on 30.00 (2:28 3:1) and the grid cursor move 30.00. The PS1 was not
re-measured on a `0df7284` disc, so the PS1 gain is the first build's (try-on 28.57 -> 29.03 on `4c0f369`).
The raised GBA floors that hold on this tree: hat grid 28, try-on 22, filter chip 25 (`speed2_creator.txt`).
One fix at landing: `part_icon_image_kept` took the raw icon index into the packed set; CR3 made the two sets
differ on the host, so the host test failed (it now uses the packed index; the PS1 has only that set).

**Same pixels** (`vhash-seq` over the tab tour and the scroll script, `HARNESS_VHASH_SHOTS` frames, against
`4c0f369`). 18 of the 20 settled shots (every tab, the grids at rest, the swatches, the START menu, the species grid
scrolled) are byte-identical. The other two (the try-on 30 ticks after a move, a value held mid-step) differ in 17 and
122 pixels of the preview pane: its landing sparkle is at another phase. Frames in between may land a tick or two
later than before (the held frame leaves the pane's pending picture to the idle time after the frame, `pane_view`, so
the preview's hop and sparkle begin later while a direction is held): 102 of 2,130 frames of the tab tour and 221 of
1,026 of the scroll script differ, every one inside the pane (x 7-84, y 37-138), plus the first three ticks of the
entry fade, which is timed by the clock. `core/tests/test_panel.c` plays the creator and the species grid with the
panel cache on and off (identical) and counts the captures that drew nothing inside (`nat_panel_stats.empty`: at
least half; without `cr_region_pre` none).

What is left: four tab changes (head, hair, supernatural, outfit) still have two frames of 50 ms, the first two
ticks after the press (the audit's target was one; a try that held the pane's new picture back for those two ticks
changed nothing, so it is the list's new page and its first-time text, not the picture), the hat grid's try-on moves
have seven 50 ms frames a window, and the species grid held is 26.8, not 30 (each step is a whole new figure:
S3-2's portrait work). The lock overlay (`lock_compose`) is composed once
per picture (it was already memoised by the picture's key since CR9); making it once per page would need
the pictures of a whole page, which the scratch does not hold.

## Nicknames

`DoomoResident` has no room for a nickname, so the creator keeps a small
table (64 entries, 1 KB) saved as the `NICK` save-extension chunk through
the `doomo_save_ext_extra` slot of `save_ext.h`. Each entry remembers a
hash of the citizen's name, so a slot that is freed and reused never
inherits a stale nickname.

## Layout

`cr_layout()` computes everything from `plat_screen_w()/h()`:

| | 240x160 (GBA) | 320x240 (PS1) |
|---|---|---|
| tab strip | 9 x 21 px cells + L/R caps | 9 x 29 px cells |
| preview pane | 86 x 122, figure 1x, full bust fitted to pane, turntable 2x | 120 x 195, figure 2x, bust 2x, turntable 3x |
| list | 145 x 122, 8 rows of 11 px | 189 x 195, 13 rows of 12 px |

The START menu (`cr_menu_rect`) lists up to 9 entries (Undo, Redo and Reset with the Rows entry). On
240x160 that is too tall with the usual 4 px between the groups, so then the gaps are 2 px and the
bottom margin 10 px: the "Creator menu" pill stays on the screen and the window stays above the
button bar (`creator_menu_fits_with_every_entry_listed`).

Hellvile citizens get the cute-goth look (`WIN_DARK` windows, a dusky
violet room with embers, the Hellvile Pits finale).

## Costs

**Baselines for the creator expansion (CR0, measured 2026-11-08):**

| | before (`4851147`) | after CR0-CR2 + CR12 |
|---|---|---|
| GBA ROM | 4,299,852 B (`b080562`: 4,301,668 B) | 4,312,888 B (on `b080562`: 4,314,712 B; +13,044: catalog names and meta, the VM macro ops and hooks, 15 family parts) |
| GBA EWRAM free | 3,556 B (`b080562`: 3,540 B) | the same (0 B: everything new is `const`; the tools-only shape mode has no variable on the GBA) |
| GBA IWRAM stack | 6,356 B | 6,356 B |
| `sizeof(CrState)` (GBA) | 5,992 B of the 12,288 B scene scratch | unchanged (the picker's age filter keeps no state) |
| slot 1 (free play) bound | joint worst 68,612 B of 90,112 B (2,048 B margin): 19,452 B left, so the planned `LOOK` 8,072 B + `CRPF` 256 B fit | unchanged |
| PS1 resident (game disc) | ends `0x801ec580`: 14,976 B above the 64 KB stack reserve | ends `0x801ecce0`: 13,088 B above (+1,888 B; the part-script VM is off on the PS1 until CR10, docs/PORTRAIT.md); on `b080562` + CRA ends `0x801ecd10` (13,040 B above) |
| creator speed, GBA (`make -C gba profile-creator`, new) | idle 12.7 fps / 57.2 ms; a value held 8.5 / 83.6 ms; rows scrolled 13.0 / 56.1 ms; picker scrolled 8.0 / 93.9 ms | 12.7 / 57.2; 8.5 / 84.0; 12.9 / 57.0; 8.0 / 93.7 (`unlock_find` is still 13 % of the picker: CR9) |
| creator speed, PS1 (`ps1/harness/scripts/perf_creator.txt`) | - | 30.0 fps |

`tools/part_budget.py` turns the catalog into per-slot costs: kind (gene: 0 B per citizen; deep: 2 B per
citizen wearing one), width and headroom, live / hidden / target counts, script bytes in the tree, and
the projected GBA ROM and PS1 bytes for the plan's target (about +480 KB GBA ROM and +146 KB PS1
scripts and meta for all 1,611, none of it resident on the PS1).

RAM: about 6.3 KB of `.bss` (the draft, the original, the undo timeline,
one 48x56 render buffer shared by the bust and the turntable, the nickname
table, 9 cached tab icons). Everything else is `const` (ROM). Per tick the
logic is tiny; drawing is a normal UI screen plus at most one figure,
bust or fighter render when the look, the expression or the animation
phase changes (the figure re-renders are throttled while a direction is
held; on the GBA the bust's effect frames change every 16 ticks).

## CR3: the gene lists live, the gene's new fields (2026-11-13)

* Every gene list now offers its live catalog count (`part_live_count`), not only the old `*_COUNT`
  enums; `resident_sanitize` keeps every live choice and the classic generators keep rolling the v1
  values, so Classic towns, premade fingerprints and old saves are unchanged.
* The gene's eleven new fields (pupils, eye whites, fur pattern, spot colour, glasses, outer layer,
  legwear, blush style, ear fold, hood up, handedness) have creator rows, help lines and reach every
  renderer path through the resolved set (`look_gene_deep`; the cache key hashes it, 0 for a Classic
  look). Rows of a list with no live value yet stay hidden (Outer layer, Legwear, Fur pattern until art
  batches A1-A3).
* Saves are still the v1 wire image: the NICK chunk carries the new bits after the nicknames
  (`look_gene_ext_*`, version 1 kept so an older build reads the nicknames).
* Speed work kept: the deep set is threaded through `job_begin` / `job_start` / stand-ins / the
  prefetch; the sliced and retained drawing is unchanged.
* Runner scripts `creator.txt` and `creator_grid.txt` step over the new rows (Hood, Pupils, Eye whites,
  Ear fold, Blush style); the eye picker step uses the Unlocked chip so both screen sizes reach the
  same row.
* PS1 (2026-11-13, measured on `ee686c7` + CR3): the new fields are live there too, as far as the PS1
  can draw them. It has no part VM yet (`DOOMO_PARTS_VM=0`, until CR10), so the painted values show  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
  (pupils, eye whites, blush styles, ear fold, hood, handedness) and the creator offers only those
  (`part_live_drawable`); the scripted ones (glasses, outer layer, legwear, fur pattern) wait for CR10
  and their rows stay hidden. `DOOMO_GENE_EXT=0` (a `-D`) still compiles the whole feature out
  (`look_fields.h`); no build uses it and no test covers it.
* PS1 memory: the first build grew the EXE and failed the 64 KB stack reserve. The cause was not the
  new code: `creator_data.c` held its whole merged string pool (about 6 KB of row labels, help lines
  and names) resident, because resident code reads two of its tables (`doomo_unlocks_creator`,
  `doomo_life_stage_names`, now in `unlocks_creator.c`) and its 8-byte `n_*` pointer tables sat in
  `.sdata` (always resident; `creator_data.c` is built `-G0` now). The pool now goes with the creator
  overlay group. EXE `_end` `0x801ef4e0` against `0x801efe60` on `ee686c7`: 68,368 B below the stack
  top against 65,936 B, so CR3 leaves the PS1 2,432 B better than it found it. Still below the 72 KB
  plan gate (SPEED PS1-RAM). Harness: `game_smoke`, `creator.txt`, `creator_grid.txt`,
  `creator_speed.txt` PASS; `speed2` creator equals the base table.
* The part live counts (`doomo_part_live`, `part_live_count`, `part_live_drawable`) moved to the
  catalog files (`part_meta_data.c` / `part_meta.c`, creator overlay on the PS1).

## CR5: deep parts are saved, the look pool (2026-11-15)

* **The pool** (`look_pool.c`, `look_pool.h`): records `[id u16][kind u8][len u8][data]` in `LOOK_POOL_CAP` bytes: 6,144 B on the
  GBA, PS1 (384 B, its resident RAM is full) and Dreamcast use the same code; the PS1 cap holds about 40 short runs. `put` keeps the old
  run when the new one does not fit (returns 0); length 0 removes a run; `drop` removes every run of one id (`town_free` calls it);
  `look_pool_raw` gives the records as they are and `look_pool_load` replaces the pool (a malformed block leaves it empty).
  With no run stored the renderer is bit for bit what it was.
* **The save** (`creator.c`, the `NICK` chunk, version 2): `[nicknames][gene trailer][u16 length][pool records]`. The pool part is written only
  when the pool holds something; the gene trailer then always comes first (an empty `[0 0]` when no record has gene bits). Old
  saves (no pool part) load with an empty pool and the same town; a chunk that would pass `DOOMO_SAVE_EXT_MAX` (8 KB) leaves the pool
  out, and the creator refuses a commit that would grow it that far. The slot registry stays at 14.
* **The creator** offers deep values through a new row kind `RK_DEEP` (the draft's pool-backed fields: undo ring, reset, copy and
  randomise work). The Face tab has an "Eye makeup" block: Lashes, Eyelids, Eyeliner. `write_town` stores the run before it touches the
  town and refuses a full pool (toast "Wardrobe full", the town and the pool stay as they were).
* **Content live:** the 9 painted values of A1a's lashes, eyelids and eyeliner (reviewed on the slot sheets, no minor-suggestive
  content; icons added). The 22 others of the 31 stay hidden.
* **Tests:** `test_cr5.c` (pool put / find / drop, full pool keeps the old run, raw / load round trip and malformed, the LOOK section
  survives `save_serialize` / `save_deserialize`, a save without it loads identical, the chunk never goes over its limit, the portrait
  cache sees a run), `test_creator.c` (the creator offers and saves a deep choice, undo / reset, a full pool refuses the commit and leaves
  the town and the pool unchanged), runner script `creator_deep.txt`. GBA `test-coresave` now fills the pool in its worst case and
  `town_crc` covers it; PS1: harness `game_smoke`, `creator` pass (the `creator_deep` script is for builds with `LOOK_POOL_SAVED`).
* **Memory (measured on the origin tip `5879aa3f` and that tree + CR5):** GBA `.bss` 249,084 -> 254,844 B (+5,760 B, the pool), EWRAM free
  12,164 -> 6,404 B (the room CR5a made); IWRAM unchanged (`.iwram` 11,272, `.iwram_bss` 4,088, `.data` 816); `.text` +2,400 B, `.rodata` +5,008 B.
  **PS1: +0 B resident.** The tip is under the 72 KB rule (70 KB left, `_end` 0x801ee550) and a first build of this package took it to
  0x801ee960 (+992 B of put / raw / load / save glue), so the PS1 does not get the pool code yet: `LOOK_POOL_SAVED` is 0 there
  (`look_pool.h`), the nickname chunk is written and read as before (version 2, no pool section), the Eye makeup rows are not offered,
  `town_free` and the new-town reset skip the pool, and the picker copies no deep values. `_end` is 0x801ee550 with the boot FMV, byte
  for byte the tip's size. **PS1 is therefore not done for CR5**: when PS1-RAM has put the margin back above 72 KB, set
  `LOOK_POOL_SAVED` to 1 there (about 1 KB resident: put 328 B, load 144 B, raw 24 B, save glue 232 B, the rest) and run the memcard
  round trip. The PS1 pool stays the old 384 B shim. Dreamcast: no change in RAM terms (`make -C dc` builds, `dc-host-test` ok;
  the Dreamcast harness and Flycast were not run).
* **Known limits (review):** the footer under an Eye makeup row can lose its first letter on the PS1 layout. Only 9 of
  A1a's 31 values are live.
* **CR5-FIX (2026-11-15):** the save chunk budget now counts what a commit can add besides the pool: 8 B of gene trailer for the citizen
  (over-counted: always) and 16 B for a nickname the citizen does not have yet. A commit that would push the pool out of the 8 KB
  chunk is refused ("Wardrobe full! Take a part off.", the town, the nickname table and the pool stay as they were); a commit that
  takes bytes out of the pool is never refused. A damaged pool section in a chunk now costs only the pool (it loads empty); the
  nicknames and gene bits of that chunk are kept (`nickext_read` no longer returns 0 for it, so `save.c` does not reset them). The
  `creator_deep.txt` header says what the script covers (no move in / reopen: that is in `test_creator.c` and `test_cr5.c`).
  Tests: `cr5_fix_a_new_nickname_that_would_overflow_the_chunk_is_refused`, `cr5_a_damaged_pool_keeps_nicknames_and_gene_bits`.
  PS1 resident bytes 0 (the code is under `LOOK_POOL_SAVED`); GBA: see ledger row 53.

## CR4 batch A2: hair (2026-11-13)

* **40 new parts live:** 32 hair styles (gene `hair_style` 32..63: Pixie, Shag, Space Buns, Top Knot, Braid Pair,
  Curtains, Beehive, Bouffant, Rattail, Fauxhawk, Undercut, Bubble Pony, Side Pony, Half Up, Victory Rolls, Pageboy,
  Flip, Mop Top, Cloud Puff, Cat Tufts, Icicle Spikes, Waterfall, Pom Tufts, Bedhead, Lampshade, Spiral Curls,
  Crescent Sweep, Mini Mohawk Row, Fringe Curtain, Wisp Ponytail, Long Droop, Star Spikes) and 8 beards (gene
  `facial_hair` 8..15: Chin Puff, Chinstrap, Van Dyke, Horseshoe, Braided Beard, Pencil Stache, Sea Captain, Cloud
  Beard). The lists are full (64 and 16 of their 6 and 4 bits). Saves, premades and Classic islands are untouched:
  the gene already had the bits, and the classic generators still roll the v1 values.
* **Authoring:** hand-written part scripts in `core/data/parts/hair/hair_b.txt` and `beard/beard_b.txt` (templates for
  the cap and the back-view nape, `scale 128`, coordinates in head radii, hair in `hair_color` on one ramp so the
  shape alone tells the styles apart). A hair style is a back block (group 0: what hangs behind the head) and a front
  block (group 4: cap, bangs, top pieces, and from behind the whole head); beards are group 3, drawn after the mouth
  so none covers it. Chibis get the same blocks. 108 more parts of the plan's hair rows (hair page 2 24, bangs 12,
  ahoge 12, hair accessories 52, facial hair page 2 8) are deep fields: they need new `DF_` ids and painter hooks
  in C and are only selectable after CR5 saves deep parts, so they are left for the next package (see
  `status/CREATOR.md`).
* **Age:** all 40 are age class ALL. Facial hair is dropped by `look_for_stage` for every minor, so no beard shows on a
  baby, toddler, child or teen (tested for all eight); no hair is suggestive.
* **Gates:** shape gate (>= 24 px of the bust against every other value of the slot, >= 6 px on a chibi), 600 px solid
  cap, cost weights measured (`costs.txt`, the dearest new part costs 31, the dearest classic one 89), names unique,
  one set each, ids frozen in `golden/part_ids.txt`, review line `A2` in `review.txt`.
* **Review sheets** (`portrait_sheet`): `--slot hair` and `--slot hair --shape`, `--slot beard` (a dark beard on a bald
  citizen) and `--shape`, and the new `--interplay` sheet: every hat of the catalog over Beehive, Bouffant, Pom Tufts,
  Waterfall, Space Buns and tall horns (`interplay_hats_N.png`).
* **Runner walk-through:** `core/tests/scripts/creator_parts_hair.txt` (both resolutions): the Hair tab, the Hair
  grid paged, a style found by letters and worn, the Facial hair grid, a beard worn.
* **Tests:** `test_cr4_a2.c` (lists full and every new part catalogued under the cost cap; hair seen from behind;
  no minor wears a new beard; every hat over every new style renders the same twice).
* **PS1:** the part VM is still off there (CR10), so the creator's Hair and Facial hair rows keep offering the painted  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
  values (`part_live_drawable`); the new parts are data in the creator overlay only (names, set, tags: no resident
  byte; the PS1 margin is unchanged, see `docs/PS1.md`).

## CR4 batch A3: spooky (2026-11-13)

* **60 new parts live** (the plan's 134 are these 60, the 6 painted halos live since CR3, and 68 deep ones left for CR5): 10 horns (gene `horns` 16..25: Candy Cane
  Hooks, Stair Horns, Trident Prongs, Rhino Nub, Bone Fork, Flame Tips, Leaf Sprouts, Lollipop Swirls, Crescent
  Moons, Imp Tips), 16 tails (`tail` 16..31: Squirrel Plume, Pig Curl, Scorpion, Spade Tail, Zigzag Tail, Pompom
  Rope, Fish Fin, Dino Plates, Ghost Wisp, Bow Tail, Looped Tail, Chain Tail, Skunk Plume, Candy Cane Tail, Beaver
  Paddle, Twin Tails), 14 wings (`wings` 10..23: Cherub Mini, Moth, Raven, Dragonfly, Paper Wings, Balloon Wings,
  Leaf Wings, Jet Fins, Cloud Puffs, Heart Wings, Stained Glass, Crystal Shards, Ribbon Streamers, Parasol Wings),
  4 halos (`halo` 12..15: Vinyl Record, Candle Crown, Cloud Wisp, Orbit Ring) and 16 auras (`aura` 8..23: Orbit
  Dots, Rain Cloud, Music Notes, Snowflakes, Star Ring, Sleepy Zzz, Spirit Wisps, Petals, Fireflies, Circling
  Bats, Falling Leaves, Question Marks, Sweat Drops, Floating Eyes, Confetti, Embers). The lists are now 26, 32,
  24, 16 and 24 long. No save change: the gene had the bits; aura values 16..23 use the fifth bit that the creator's
  NICK trailer carries (`look_gene.c`; the v1 stream stops at 15). The six painted B76 halos were live since CR3.
* **Left for the next spooky package (68 of the batch's 134):** horn page 2 (6) and horn / antenna bits (32), tail
  accessories (16), wing accessories (8), halo page 2 (6) are deep fields. They need new `DF_` ids with painter hooks
  in C and a creator row that takes a deep field, so they are only selectable after CR5 (saved deep parts).
* **Authoring:** hand-written part scripts in `core/data/parts/spooky/{horns,tail,wings,halo,aura}_b.txt` (one script
  set, 5.9 KB raw), no new painter code: the CR2 hooks already run a script for a tail, wings, halo and aura. Horns, halos
  and auras are head anchored (`scale 128`, half head radii). **Tails and wings are torso anchored and drawn at
  `scale 255`**: the figure's torso is only 10 x 6 px, so a tail has to be authored about four times its torso units, and
  each is a template drawn from the side of the hips for the front views (`ifyaw 0,1,2`) and from the middle of the hem
  for the back views (3, 4); a second block with its own scale and offset draws the bust. Auras draw two frames
  (`ifanim breath` against its absence) and never on a chibi (`view=portrait,figure,fighter`).
* **`parts_build.py`:** a torso block that never draws on the bust (`view=` without `portrait`) is now estimated against
  the figure's 10 x 6 px torso instead of the bust's 18 x 15 (`NOMINAL_TORSO_BODY`), so the 600 px guard measures a tail
  at the size it is drawn. Nothing else changed.
* **Age:** all 60 are age class ALL; none is gore, a body part or suggestive (a chain tail is rings, a candle crown is cartoon
  candles, the floating eyes are cartoon). The first draft's pair of lightning-bolt horns was replaced by stair steps so
  no pair of bolts can read as a real-world symbol.
* **Gates:** shape gate (>= 24 px of the bust against every other value of the slot, >= 6 px on a chibi where the part
  draws there), cost weights measured (`costs.txt`, the dearest new part costs 24 against 50 for the dearest classic
  one), names unique, one set each, frozen ids, review line `A3`, part icons regenerated.
* **Review sheets** (`portrait_sheet --slot KEY [--shape]` for each of the five slots, and the new
  `--slot tail|wings --views [--from N] [--shape]`: the figure at 3x and the fighter's five views from behind to the
  front, so a tail and a wing are seen from every side).
* **Runner walk-through:** `core/tests/scripts/creator_parts_spooky.txt` (both resolutions): the Supernatural tab, each
  of the five rows opened as a grid, a new part found by letters and worn (Stair Horns, Squirrel Plume, Moth, Vinyl
  Record, Confetti), the preview showing it.
* **Tests:** `test_cr4_a3.c` (the lists full and the 60 parts catalogued and inside the cost cap; tails and wings show on
  the figure and from behind; every aura has two frames; every stage keeps them and a child may wear all; they survive a
  save and sanitize; the old values still differ from the new). The PS1 reads none of the scripts yet (the part VM waits for  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
  CR10): its creator keeps offering the painted values.

## CR4 batch A4: fur patterns and face marks (2026-11-13)

* **33 new parts live** of the batch's 48 (plan A4: fur patterns 24 + body tattoos and marks 24): 24 fur patterns
  (gene `fur_pattern` 1..24: Tabby Stripes, Leopard Spots, Cow Patches, Dalmatian Dots, Tiger Bands, Bandit Mask, Blaze,
  Half and Half, Freckle Dust, Brindle, Temple Patches, Brow Star, Heart Patch, Speckles, Zebra Bars, Giraffe Tiles,
  Eyebrow Dots, Paw Print, Harlequin, Skunk Stripe, Temple Swoops, Camo Blobs, Patch Eye, Checkerboard) and 9 face marks
  (gene `marking` 23..31: Moon Mark, Temple Rings, Diamond Brow, Whisker Marks, Sprinkles, Plaster, Tally Marks, Flame
  Brow, Rune Row). The fur pattern list is live now (25 values, so its Species & Body row and the Spot colour row are
  shown); the marking list is full (32 = the five gene bits). No save change: both fields had the bits.
* **Left for CR5 (15 of the batch's 48):** the plan's body tattoos are deep fields (`DF_TATTOO1` / `DF_TATTOO2`) that
  do not exist yet and that the creator rows, the look pool and the save cannot take before CR5. The marking gene is
  five bits wide, so the nine marks above fill it; the other 15 tattoos and marks wait for the deep field. The plan's 6 body
  types belong to CR-BODY, not here.
* **Authoring:** hand-written part scripts in `core/data/parts/fur/{fur_a4,marks_a4}.txt` (one script set, 1.5 KB raw, no
  new painter code beyond one line: the painter of a mark past the painted ones, `markings()` in `portrait_head.c`, asks
  `PS_SLOT(c, GF_MARKING, mk, 3)` in its `default:` case, and `sanitize()` in `portrait.c` keeps a scripted mark with
  `FIXP` instead of clearing it; `parts_build.py` HOOKS knows `marking`). A fur pattern is a head decal of group 3 masked
  to the head part (the existing `fur_pattern()` hook), drawn before the eyes in `mat fur_color3` (Auto = the marking
  colour) and, for a second tone, `mat skin light` / `dark`. Patterns are big on purpose: the bust's head is only about
  36 x 32 px, so a freckle needs a 2 px dot to show at all.
* **Age:** all 33 are age class ALL; nothing is a body part, a nudity or suggestive. The first drafts of a dark chin
  patch and of a dark row on the lower face were dropped: on a human they read as a beard or a moustache, and
  beards are adults only.
* **Gates:** fur patterns keep the default shape gate (>= 24 px of the bust against every other value of the slot);
  the marking slot's gate is 4 px (`gate=4`: small marks, like pupils and brows; the nine new ones differ from each
  other and from every painted mark by at least that and each draws on the bench citizen; a hairstyle may cover a
  brow mark on one citizen). Names unique, one set each, frozen ids, review lines `A4`, part icons regenerated. The
  gene-only slot `fur_pattern` has no cost weight (the cost test measures look-byte fields only, as for pupils).
* **Review sheets:** `portrait_sheet --slot fur_pattern [--shape]` and `--slot marking [--shape]` (a bare citizen with
  the spot colour set, so a pattern reads: the sheet now stages `fur_pattern` and `marking` on a bald, hatless,
  earless bench cat).
* **Runner walk-through:** `core/tests/scripts/creator_parts_fur.txt` (both resolutions): the Species & Body tab's
  Fur pattern row opened as a grid, Zebra Bars found by letters and worn, the Spot colour row showing, then the
  Supernatural tab's Marking row with Rune Row worn.
* **Tests:** `test_cr4_a4.c` (both lists full and the 33 parts catalogued and inside the cost cap; every pattern shows
  on the bust and no two alike; the spot colour moves every pattern; the new marks are drawn and differ from the
  old ones; every stage keeps them; they survive a save and sanitize, 25 is not a choice; patterns stay on the head).
  `creator_rows_with_nothing_to_pick_are_not_shown` expects 4 hidden rows now (the fur pattern row and its colour row
  are shown). The PS1 reads none of the scripts yet (the part VM waits for CR10): its creator keeps offering the painted  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
  values, so the fur pattern row stays hidden there and the marking row keeps its 23.

## CR4 A1a: head shapes, eyes, pupils, eye whites, brows (2026-11-13)

The first art batch of the part plan (CREATOR_PLAN 3.1, "Head & face" rows), drawn as part scripts
(`core/data/parts/head/a1a.txt`, `core/data/parts/face/a1a_{eyes,pupil,brows}.txt`) and live:

| slot | values | new | live now | gate (shape, bust px) |
|---|---|--:|--:|--:|
| head shape | 12..23 | 12 | 24 | 24 |
| eye style | 24..47 | 24 | 48 | 20 |
| pupil | 5..31 | 27 | 32 | 2 |
| eye whites (sclera) | 3..15 | 13 | 16 | 4 |
| brows | 12..31 | 20 | 32 | 4 |

**96 new parts live** (plan A1a: about 145). Left for the next package, with the reason:
* lashes, lids and liner (31 new, deep fields `DF_LASH`, `DF_LID`, `DF_LINER`): a deep field is not saved
  or chosen yet (CR5); they cannot go live before it.
* extra eyes 4-6 (3): `eye_count` is 1..3 in the look, the creator, the generators and `resident_sanitize`; a
  gene change belongs with the save work, not an art batch.
* the pupil gate is weak: at the creator's default eye size a pupil is 1-3 px, so the 27 shapes differ by
  only 2-14 px at 1x (they read at the creator's 2x crop and with a big eye). Ideas for the next pass:
  a pupil-size slider tied to the eye, or a bigger default iris.

**What changed besides data.**
* `mat ink` and `mat white` (script materials, `PS_MAT_INK` / `PS_MAT_WHITE`): fixed jet black and white
  that follow no colour gene; the pupils, glints and eye whites need them (the dark tone of an eye
  colour is too close to its iris). They live in the render's 16-slot material memo: no RAM of their own.
* `tools/parts_build.py`: a `solid same` shape (a head silhouette drawn into the head's own part) is held
  to 2,200 px, not the 600 px of a new part (a nominal head is about 900 px); selftest covers it.
* The shape gate (`part_scripts_pass_the_shape_gate`, `part_scripts_are_drawn_by_their_slot_hooks_and_distinct`,
  `part_scripts_show_on_other_citizens_too`) now reads each slot's `gate=` from the catalog (it was a
  constant 24 px and a stale binary hid that), tests the gene-only lists pupil and sclera through the deep
  set, compares pupils and whites in colour on a big eye (the one-ramp shape mode erases an ink on an iris),
  and applies the 6 px chibi rule only to slots with a 24 px gate (an eye is 1-2 px on a chibi). A small
  face mark may vanish on one of the three test citizens (a covered or tiny face) but not on all three.
* `make -C core portrait-sheet` builds the contact-sheet tool; its slot sheets stage heads on a bald
  citizen and eyes / pupils / whites / brows on a cobalt-eyed one with the face band at 2x.
* `core/tests/scripts/creator_parts_face_a.txt` (both screen sizes): opens the Shape, Eyes, Pupils, Eye
  whites and Brows grids, walks onto the new parts, wears one of each. `creator.txt` kept its Brows step
  (a 32-part grid lands six rows down on a locked brow, so the grid now keeps None as before).
* Sets: new parts sit in the existing themed sets (no new set); reward sets (Royal Court, Plushie ...) keep
  their new parts behind the set unlock, so about a third of the new face parts show as locked.

Review: sheets in the stream's evidence (`slot_head`, `slot_eyes`, `slot_pupil`, `slot_sclera`,
`slot_brows`, each colour and `_shape`) were looked at; the sign-off is the `A1a` lines in
`core/data/parts/review.txt`. All 96 are age class ALL (plain shapes: no gore, no suggestive reading, no props).
PS1: scripted values draw as the slot's default until CR10 (no part VM yet), so the PS1 creator does not  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
offer them (`part_live_drawable`); the new parts add no resident byte there.

## CR-BODY: body types and better sliders (2026-11-13)

Owner request 2026-11-13 ("proper body type and better sliders, every single one of them works"). Part 1 of the
package (the cheat "Slider range x1..x4" is CR-SLIDERX, below; the slider table here is where it plugs in).

* **16 body types.** The gene's `body` field (4 bits, already 16 wide) now offers six more after the classic ten:
  Athletic (broad shoulders, long legs), Gangly (small torso, long legs, a head a size up), Bean (short legs,
  round middle, a head a size up), Brick (wide and square), Willowy (tall and slim, thin arms) and Bobble (a
  small body under a head four sizes up). Ids 10..15, append-only (`core/tests/golden/part_ids.txt`), age class ALL
  (a plain physique, never a shape), method P: no part script, no new painter, only table rows
  (`portrait_body.c` `body_mod`: shoulder %, hip %, torso height %, legs %, arm %, belly, one byte each, and
  `pb_body_head`: the head size step). The body type sets the base, then the Height, Build and Head size sliders
  adjust it (the head step is added to the Head size slider once, in `portrait.c` `sanitize`, and clamped to 15; the
  classic ten have step 0, so every old look draws exactly as before). `BODY_COUNT` stays 10 (the classic count the
  generators and premades use); `BODY_TYPES` is 16 and the live count is the catalog's.
  Sheets: `portrait_sheet --slot body` (looked at: the six read as what they are called at bust, figure, chibi and
  fighter size); review line `CR-BODY`; `costs.txt` rows measured.
* **One table for every slider's range** (`creator_data.c` `CR_SLIDERS`, an X-macro: gene field, ends, steps,
  default; the rows, the reset, the bar and the tests all read it, `cr_sliders[]` / `cr_slider_of`). The build
  sliders are 0..15 (4 bits), the voice sliders 0..31 (5 bits), the personality sliders 0..15. CR-SLIDERX will scale
  a slider around its `def` (lo = def - def * m, hi = def + (count - 1 - def) * m, clamped to the gene field) by reading
  this table; no row has its own range any more.

  | slider | steps | default | ends |
  |---|---|---|---|
  | Height | 16 | 7 | Short / Tall |
  | Build | 16 | 8 | Skinny / Chonky |
  | Head size | 16 | 11 | Small / Big |
  | Eye size | 16 | 10 | Tiny / Huge |
  | Eye gap (was "Spacing") | 16 | 7 | Close / Wide |
  | Eye height | 16 | 8 | Low / High |
  | Eye tilt (was "Tilt") | 16 | 8 | Droopy / Sharp |
  | Brow height | 16 | 7 | Low / High |
  | Nose size | 16 | 6 | Small / Big |
  | Mouth size | 16 | 6 | Small / Big |
  | Horn size | 16 | 7 | Nubbly / Mighty |
  | Pitch, Speed, Quality, Intonation, Accent | 32 | 16 | Deep-Squeaky, Slow-Fast, Thin-Round, Flat-Sing-song, Plain-Fancy |
  | Movement, Speech, Expression, Attitude, Quirk | 16 | 8 (Quirk 4) | Slow-Quick, Polite-Blunt, Flat-Expressive, Serious-Easygoing, Normal-Unhinged |

* **Better sliders.** A on a slider puts it back to its default (its own undo step: X brings the value back; nothing
  happens when it is already there). The bar shows the distance from the default ("+3", "-2", "0") instead of the
  raw step, with a notch at the default. The help line says "slide, A reset". Two labels are clearer ("Eye gap",
  "Eye tilt"). Each step is one press; a held direction repeats and stops at the ends (it never wraps). Pixel change:
  the slider value text, the notch and the help line (before / after shots: evidence `face_tab_*`; every other pixel of
  every creator shot is the same: the preview pane of 136 shots of the creator scripts was compared with the tree before).
* **Sliders that did nothing are not offered.** The test found two cases, and the creator now hides them: the **Horn
  size** with no horns worn (it shows as soon as a horn is worn; a turkey in its top hat reads it as the crown height) and the
  **turkey's** Head size, Eye gap, Eye height, Eye tilt, Brow height and Mouth size (its head is its own drawing,
  `portrait_turkey.c`, which has none of those). `cr_slider_dead` is the one function; the test checks that what is hidden
  is exactly what changes nothing. Nothing was removed from the data: a hidden slider's byte is still saved, and the
  rows come back when the horns or another species are chosen. `creator_grid.txt` lost one DOWN (the row it passed).
* **The test that moves every slider** (`core/tests/test_cr_body.c`, host, in `make -C core test`): each of the 11 build
  sliders (Body, Face and Supernatural tabs) is moved from its lowest to its highest step on the bench citizen: the bust
  or the figure must change, and every single step must change the picture (a table is printed: slider, steps, pixels,
  result); then on every species and six body types (0, 3, 6, 9, 12, 15) (the creator does not offer it where `cr_slider_dead`); the 16 body
  types are each a different figure; the new ones set the proportions they are named for; no render writes outside its
  picture (canary bytes around every buffer; the SAN=1 run adds the sanitizer's eyes); the voice and personality sliders
  (not build sliders: they change what is said and how a citizen acts, not the picture) reach both ends, keep them through
  `resident_sanitize` and clamp; A resets and undo brings it back; the Body row cycles all 16. Numbers on the bench
  (lowest to highest, bust + figure px): Height 2,969, Build 1,237, Head size 2,198, Eye size 463, Eye gap 530,
  Eye height 673, Eye tilt 193, Brow height 75, Nose size 101, Mouth size 39, Horn size 1,645 (the smallest is the mouth).
* **The same moves on every platform** (`core/tests/scripts/creator_sliders.txt`; GBA `gba/harness/scripts/creator_sliders.txt`):
  each slider is held to its lowest step (a shot, and again a few ticks later), held to its highest (two shots), then A
  (a shot), then the 16 body types are stepped through. `tools/slider_shots_check.py DIR` reads the shots of any platform
  (the preview pane only, the animation's own pixels left out) and fails, listing each slider, when a slider's lowest
  and highest preview do not differ or A did not bring it back. Where it runs: the native runner at both resolutions
  (`make -C core test`, `scripts`), the GBA ROM (`make -C gba test-creator-sliders`), the PS1 harness (`cmake --build
  --preset ps1 --target harness`, or `run.py --script core/tests/scripts/creator_sliders.txt` and the checker),
  the Dreamcast on Flycast (`make -C dc ui-compare`, the script is in the default list and the checker runs on its shots).
  The checker has a self-test (`parts-check`: a slider that moves nothing fails, an animation does not count).
* **Memory.** PS1: the resident table is 96 B + a 16 B step array (was 120 B) and `sanitize` gained one load and add:
  16 B less resident (`_end` 0x801ee550, 72,336 B below the stack top on the landed tree; the 72 KB plan gate is not met on the tip
  either, 1,392 B short, until SPEED PS1-RAM; docs/PS1.md "CR-BODY");
  the catalog rows, the six part icons and the slider table are overlay / disc data. GBA: `.bss`, `.iwram`, `.iwram_bss`,
  `.data` identical (free EWRAM 12,164 B), `.text` +336 B and `.rodata` +2,612 B in ROM (docs/GBA.md ledger row 49).
* **Head size on the stepped bodies.** A body with a head step (Bobble +4, Bean and Gangly +1) adds it to the slider before the 4-bit
  clamp, so the last few steps of Head size draw the same picture on those bodies (Bobble: 4 of 16, its default 11 already reads
  "Big"). Known and kept: it costs no resident byte on the PS1. `crbody_head_size_steps_repeat_only_at_the_big_end_by_the_body_step`
  pins that it happens only at the Big end and never more often than the step; every other slider step on every body differs.
* **Not done here / next.** The language packs do not carry the slider and body names yet: the labels are in English
  like every creator label (the part names reach the packs with CR14). A saved look made with a new body type loads on
  an older build as the average body (its `sanitize` puts a value past its list back): new saves only.
## CR10: the PS1 draws and offers the scripted parts (2026-11-15)

* **What changed on the PS1** (docs/PS1.md "CR10" has the memory layout and numbers): the part-script VM is built in
  (`DOOMO_PARTS_VM` 1), so every scripted part draws there: the creator offers every live part of every row
  (`part_live_drawable` is the live count), the picture grids show every part's icon, the preview and every scene wear
  them, and the deep look pool is on (`LOOK_POOL_SAVED` 1, 384 B: the Eye makeup rows, saved on the memory card).
  A look made on the GBA shows the same on the PS1, and the other way round (same gene, same scripts).
* **How:** the part scripts (19,639 B) and the packed icons (121,577 B) are not in the EXE: `ps1/tools/partsbin.py` writes
  them to `PARTS.BIN`, `ps1/src/partstore.c` uploads them to SPU RAM at boot, and a script entry is read back by SPU
  DMA into a 2 KB per-render arena (`core/src/part_lru.c` `part_store_ops`; an icon onto the stack in
  `part_icon_unpack`). The host tests draw through the same code (`DOOMO_PARTS_SPU_TEST`).
* **Generator:** `tools/parts_build.py` refuses a script entry over 256 B (`PART_ENTRY_WIN`), `core/tools/part_icons.c` a
  packed icon over 256 B (`PART_ICON_PACK_MAX`) and packs every icon (the PS1's set was the painted parts' only).
* **Tests:** `part_store_entries_of_the_real_sets_equal_the_raw_scripts`, `part_store_arena_keeps_each_entry_once_per_render_and_spills_when_full`,
  `part_store_missing_draws_nothing_...`, `part_store_arena_holds_the_longest_script_of_every_list_worn_at_once`,
  `part_icons_without_the_store_unpack_nothing` (core); PS1 harness `creator_parts.txt` (the cursor held on scripted parts
  of six grids with fps floors), `creator_parts_face_a|hair|spooky|fur|outfit`, `creator_deep`, `creator_deep_save`
  (Lashes through Move in / save / load / reopen on the card), `game_smoke` (`parts: loaded`), `creator_speed`.
* **Measured (PCSX-Redux):** `creator_speed` 30.13 / 30.00 / 30.13 / 29.88 (the base's: 30.13 / 29.39 / 30.13 / 29.88); scripted-part grids held 29.85 to
  30.00, the hair grid 27.52 (painted hair on the base: 21.9); the speed tour's creator group all the same fps; resident
  RAM **+21,024 B** (132,608 -> 111,584 B below the stack top (110,528 B on the landed tree); the creator group has 63,024 B of room now, was 600 B).
  That is 16,928 B over CREATOR's 4 KB PS1 share: the VM and the painters' hooks are 12.7 KB of it and cannot leave the
  resident image. GBA and Dreamcast: no RAM change (the packed icon set is bigger: +48 KB of ROM there).
* **Left:** a save with a bigger pool than the PS1's 384 B loads there with an empty pool; the hair try-on is 27.5 (S3-2);
  every later batch adds 4 B of resident `PartRef` per part and needs `PARTS.BIN` room: SPU RAM holds 184,320 B, 143,360 B used,
  so about 190 more parts fit; the next PS1 creator package puts the icons on the disc (`ICONS.BIN`, one section's page per entry).

## CR4 batch A5: outfit (2026-11-13)

* **70 new parts live, the gene-stored part of the plan's 224:** 24 tops (gene `top` 25..48: Breton Stripes, Turtleneck,
  Polo, Henley, V-Neck Tee, Sailor Top, Peter Pan Blouse, Ruffle Blouse, Tracksuit Top, Jersey, Star Tee, Heart Tee,
  Pocket Tee, Tunic, Waistcoat Shirt, Fisherman Knit, Rugby Shirt, Bib Shirt, Raglan Tee, Lace-Up Top, Sequin Top,
  Hawaiian Shirt, Scrubs, Cheer Top), 31 outer layers (gene `outer` 1..31, the list was empty: Open Cardigan, Poncho,
  Apron, Puffer Vest, Denim Jacket, Raincoat, Trench Coat, Varsity Jacket, Bomber, Shawl, Short Cape, Lab Smock, Overall
  Bib, Bolero, Suspenders, Cross Harness, Tabard, Fur Stole, Ruff Cape, Blanket Wrap, Tool Vest, Life Vest, Haori, Long
  Cape, Chef Jacket, Letter Vest, Fringe Vest, Shrug, Pauldrons, Tinsel Boa, Starry Mantle) and 15 legwear (gene `legwear`
  1..15, empty too: Knee Socks, Thigh Highs, Striped Socks, Leg Warmers, Tights, Argyle Tights, Ankle Socks, Shin Wraps,
  Polka Tights, Striped Tights, Ruffle Socks, Shin Guards, Spats, Pom Socks, Ankle Bows). The lists are now 49, 32 and 16
  long. The Outfit tab's Outer layer and Legwear rows (and their colour rows) appear for the first time: the lists were
  not live before. No save change (the gene had the bits). Old saves and Classic premades draw as before.
* **Left for the next outfit package (about 150 of the batch):** gene-stored: tops 49..63 (15), bottoms 12..31 (20), shoes
  12..31 (20), prints 8..31 (24). Deep fields (need CR5): tops page 2 (24), outer page 2 (17), bottoms page 2 (16), legwear
  page 2 (9), socks (16), shoes page 2 (16), fabric tiles (32). Bottoms and shoes have a script hook but only on the torso
  anchor (shoes would want a foot frame like legwear's leg frame: a small hook in `foot()`, compiled to nothing on the PS1), and
  the generic shape gate measures the bust, which shows neither; prints are tiles (`p_pattern_tiles`, a C table) and need a
  painter hook and tile data. Each of those is its own step.
* **Authoring:** hand-written part scripts, no new painter code. Tops in `core/data/parts/outfit/tops_b.txt` (a list lives in
  one set, so they sit with the Pageant Sash), outer layers and legwear in the new `core/data/parts/wardrobe/`. What the
  geometry taught (all in the files' headers): on the bust the torso anchor's centre is at the bottom of the picture, so
  only y -256 (collar line) to 0 shows, the paws cover the lower middle, and a furred species' chest fluff (drawn after
  group 1 and 4's top blocks) covers the upper middle: put details at the sides and low. A top or outer layer is drawn in
  group 1 (over the torso, under the arms) and group 4 (after the arms and the head: collars, **sleeves** over the arms,
  shoulder pieces): the sleeved jackets are a group 4 capsule pair, which is what makes them read. A cape is group 0
  (behind, from the front) plus a group 1 `ifyaw 3,4` block (over the back), and carries something on the front (clasp,
  collar, shoulder studs) so it is not invisible on the bust. Legwear is `anchor=frame` in the leg frame (x 256 the leg
  radius, y -256 the hip, 0 the foot); a dress or a robe hides it and so does a hoof over an ankle sock. No block draws on a
  chibi (the torso is 4 x 2 px; except the Pageant Sash's, which was already there), so the chibi shape gate stays out of it.
* **Age:** all 70 are age class ALL; plain garments, no body shapes, none suggestive (the lace-up top is a high-necked lacing, the
  Scrubs a V neck that stops at the collar bone line, the Sailor collar and Peter Pan frills are cartoon cloth).
* **Gates:** shape gate (outer layers >= 24 px of the bust against every other value, in shape mode; tops >= 24 px of the bust
  against every other top including the painted ones; legwear >= 8 px of the figure in colour: every legwear shares the leg's
  silhouette, so a tight and a sock differ by coverage and pattern), cost weights measured (`costs.txt`: the dearest new part
  costs 11 against 50 for the dearest classic one), names unique, one set each, frozen ids (72 with the two `None` values),
  review lines `A5`, part icons regenerated.
* **Test changes:** `test_part_render.c` measures the cost of the gene-only outfit lists (outer, legwear; the other gene-only
  lists keep a cost of 0) and puts a part under the chibi gate only if its script has a chibi block (`draws_on_chibi`: a scripted
  top without one still shows the painter's plain top, which differs from value 0 without drawing a pixel of its own);
  `test_creator.c` expects two rows with nothing to pick (the fur pattern and its colour) instead of six.
* **Review sheets:** `portrait_sheet --slot top|outer|legwear [--shape]`, `--slot outer --views` (the capes from behind),
  and the new `--interplay-outfit`: every outer layer over six tops (T-Shirt, Hoodie, Suit, Armour, Breton Stripes, Hawaiian
  Shirt) as busts and from behind with the backpack and the cape accessory (the plan's "outer layers x tops x backpieces";
  the real backpieces are deep fields that do not exist yet). `--views` and the sheets now stage a layer over a white top and
  legwear on bare legs (`sheet_stage`).
* **Measured** (base `ee4e053` against base + A5, clean builds): GBA `make -C gba sizes`: `.text` 1,486,744 B, `.iwram`
  11,272 B, `.iwram_bss` 4,088 B and `.bss` 249,084 B (EWRAM) on the landed tree (A5 adds no resident byte: A/B against the base was identical), `.rodata` 7,658,744 B (+35 KB for A5: scripts, icons,
  names); `make -C gba test` and `test-creator` pass (creator rows 29.9, value step 27.9 drawn fps). PS1 (`cmake --preset ps1
  -DDOOMO_INTRO_REQUIRED=ON`): `_end` 0x801ee550 on the landed tree (72,368 B below the stack top; the 72 KB gate is 1,360 B short, inherited from the tip, A5 adds 0 B), nothing resident added (the
  part scripts are creator-overlay data the PS1 does not read before CR10); harness (PCSX-Redux, xvfb) `game_smoke`,  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
  `creator_speed` (idle 30.13, grid scroll 29.39, rows 30.13, value 29.88: the S3-3 numbers), `creator`, `creator_grid` and the new
  `creator_parts_outfit` PASS. Core 1,289 tests pass (SAN=1 the same, the known UBSan reports only), `make -C core check-gen` clean, xcheck 420 files OK on all four compilers,
  `make dc-host-test` ok. Dreamcast `make -C dc` not run: no `dc/` or shared drawing / input / save code changed.
* **Runner walk-through:** `core/tests/scripts/creator_parts_outfit.txt` (both resolutions): the Outfit tab, the Top, Outer
  layer and Legwear rows opened as grids, a new part found by letters and worn (Breton Stripes, Poncho, Knee Socks), the
  preview showing it.
* **Tests:** `test_cr4_a5.c` (the lists full and the 46 outer / legwear parts catalogued and inside the cost cap; the shape gate
  the generic test cannot run for gene-only lists; every outer layer shows on the figure and a cape from behind; legwear shows
  on the legs; a child may wear all of it; they survive a save and sanitize; they draw on three other citizens). The PS1 reads
  none of the scripts yet (the part VM waits for CR10): its creator keeps offering the painted values (it offers no outer  *(Since CR10 the PS1 draws and offers them: "CR10" below.)*
  layer or legwear at all, and the 24 painted tops).

## CR4 A1b: noses, mouths, ears, blush styles (2026-11-13)

The second face batch (CREATOR_PLAN 3.1), drawn as part scripts in `core/data/parts/face/a1b_{nose,mouth,ears,blush}.txt`:

| slot | values | new | live now | gate (shape, bust px) |
|---|---|--:|--:|--:|
| nose | 12..23 | 12 | 24 | 2 |
| mouth | 20..31 | 12 | 32 | 4 |
| ears | 16..31 | 16 | 32 | 24 |
| blush style | 5..15 | 11 | 16 | 2 |

**51 new parts live** (all age class ALL; no gene bit added: the gene lists were 5, 5, 5 and 4 bits wide).
Left, with the reason:
* ear folds: the 7 folds were already painted and live (CR3), nothing to add.
* extra eyes 4-6 (3): `eye_count` is 1..3 through the look, the generators and `resident_sanitize`; a gene
  change belongs with the save work, not an art batch (as in A1a).
* muzzles and whiskers (24), teeth and tongues (12), freckles, moles, scars and plasters (40): deep fields,
  they wait for CR5 (deep parts saved); the lead's CR5 is not on the branch yet.

**What changed besides data.**
* `mat blush` / `mat blush dark` (`PS_MAT_BLUSH` = 127, `portrait_script.c` `pm_of`): the cheek pink the painters use
  (`RAMP_PASTEL_PINK` 5, and 4 for the dark tone), kept in the render's material memo (no RAM of its own).
  `tools/parts_build.py` knows the name. Blush needs it: no colour gene is a blush colour.
* Frames: a nose frame is the nose (256 = the size slider's radius), a mouth frame is the mouth (256 = half width;
  drawn in a neutral face, an expression or talking draws the painter's smile), a blush frame is one cheek. Ears are
  head-anchored (`scale 128`, group 0, behind the head).
* The mouth, nose and blush slots carry a small `gate=` in the catalog (a mouth is 3-4 px wide on the bust, so
  the 24 px gate of the big slots cannot hold; 4 px for mouths, 2 px for noses and blush). That is a weak gate,
  recorded like the A1a pupils: several mouths look alike at 1x and read at the creator's 2x crop. The mouths
  were redrawn bolder (radius 70+, full width) until every pair differed by at least 4 px.
* Template names (`def`) are global to a directory: this batch prefixes them (`nink`, `mink`, `bpk`, `esk`).
* `core/tests/test_cr4_a1b.c`: lists full (24 / 32 / 32 / 16 live), every new part live, scripted, all ages, under
  the cost cap; every blush style paints blush pink (fails without `mat blush`); a scripted mouth gives way to
  an expression; scripted ears show on the chibi and the fighter.
* `core/tests/scripts/creator_parts_face_b.txt` (both screen sizes): opens the Nose, Mouth, Ears and Blush style
  grids, walks onto the new parts and tries them on (several sit in reward sets and show locked).
* PS1: scripted values draw as the slot's default until CR10 (no part VM), so the PS1 creator does not offer
  them; no resident byte added (see docs/PS1.md "CR4 A1b").

Review: the sheets (`slot_nose`, `slot_mouth`, `slot_ears`, `slot_blush`, each colour and `_shape`) were looked
at by the builder; the sign-off is the `A1b` lines in `core/data/parts/review.txt`. Nothing is a tongue, lips,
tobacco, vape or drug prop, nor suggestive on any age: the plaster nose and the gap tooth sit in "Little Ones",
the zipper mouth is a plain line with ticks (Plushie Factory, locked behind the set).
## CR-SLIDERX: the cheat "Slider range x1 / x2 / x3 / x4" (2026-11-15)

Owner request 2026-11-13 ("creator body and sliders", item 4), part 2 of CR-BODY. Options, Cheats page: **Slider range**,
x1 (default) / x2 / x3 / x4. It multiplies both the effect and the range of the 11 build sliders (Height, Build, Head size,
Eye size, Eye gap, Eye height, Eye tilt, Brow height, Nose size, Mouth size, Horn size). Voice and personality sliders are not
build sliders and are not scaled.

* **The option.** `OPT_SLIDER_RANGE` = 69, the next free OPT2 id (`town.h`), values 0..3, default 0. Saved in the OPT2 chunk
  (the chunk is one byte longer; an older chunk, or a save with no chunk, reads x1; a byte past 3 reads x1). It is a world
  setting like Stick (not machine-wide). It is ungated: unlike the twelve other cheats it has no unlock row (it gives no
  advantage, only a different drawing), so every player can try it. Name and help are in the language packs
  (`core/lang/es/ui_cat02.tsv`, `ui_scr00.tsv`); the values "x1".."x4" are the same in every language.
  Presets never touch it (the Cheats page is outside them), Defaults puts it back to x1.
* **What the slider stores never changes.** The sliders stay 0..15 (4 bits) in the gene, so a look made at x3 is the same
  look when x1 is back: nothing is clamped on save, nothing is flagged, nothing can break an old build. The multiplier acts on the
  **look to draw** only: `look_for_stage` for a grown-up (adult or elder; a baby, toddler, child or teen is never scaled) and
  the creator's preview of its draft (`view_of`). Each slider goes `def + (value - def) * m`, then is clamped to its own safe
  range. The default step stays the default at every multiplier. At x1 nothing is touched: the look, the cache keys and every
  pixel are the same bytes as before (proved by `crsx_x1_is_bit_for_bit_what_was_drawn_before`).
* **The table.** `portrait_age.c` `look_sliders[]`: for each of the 11 sliders the `DoomoLook` byte, the default (the test checks
  it against `CR_SLIDERS` in `creator_data.c`) and the range the renderers draw safely. The ranges were found by moving each
  slider through values far past the limit and keeping those where every formula in `portrait*.c` stays positive and every
  step still changes the picture; going further crashed a renderer, so they are the real limits:

  | slider | default | safe range | slider | default | safe range |
  |---|---|---|---|---|---|
  | Height | 7 | -14..29 | Eye tilt | 8 | -8..23 |
  | Build | 8 | -6..27 | Brow height | 7 | -10..22 |
  | Head size | 11 | -8..27 | Nose size | 6 | -2..27 |
  | Eye size | 10 | -6..27 | Mouth size | 6 | -2..27 |
  | Eye gap | 7 | -8..27 | Horn size | 7 | -10..27 |
  | Eye height | 8 | -10..27 | | | |

  So Height at x4 runs -14..29 (the 16 steps are 4 apart, the low end stops at -14: Short saturates at x3 and x4); a slider
  whose low end cannot go lower (Mouth, Nose) gains only at the high end. A body type's head step is added after the scaling and
  clamped to the same range. Extremes stay comic: only sizes move inside the clamp, no part is added, nothing is a body or a
  sexual shape at any range (the creator shots of the extremes at x1 and x4 were looked at, evidence `x1_vs_x4_height_build_head.png`: a bigger head, a
  taller or chonkier citizen in the same clothes).
* **The renderers.** The 11 `DoomoLook` fields are `int8_t` now (`resident.h`; the saved look is still 0..15, the same bytes).
  `portrait.c` `sanitize` clamps them with the same loop as the scaling (`look_sliders_fix`, one body): to 0..15 as it always did
  at x1, to the safe range otherwise, so a wild raw byte is never trusted at x4. The portrait cache keys carry the look as drawn
  (a x3 body is another key); the one thing memoised outside the key, the body hash per resident (`blh`), is dropped when the option changes.
* **The creator.** The preview shows the range (the bust, the figure, the turntable); the bar value is the effect, so at x3 one step
  of Height reads "+3" -> "+9" (`dist * m`), and the notch is still at the default. Reset (A) and undo work on the stored step.
* **Tests.** `core/tests/test_cr_sliderx.c` (12 tests, host, in `make -C core test`): the table against the creator's;
  the option (id, page, bytes shared with Stick, defaults, OPT2 round trip, an old chunk, a wild byte, no chunk); x1 bit for bit;
  every slider at every multiplier equals the formula and stays inside its range, the saved look is untouched; a look made at x3 is the same look at x1;
  a minor is never scaled; **every slider x every multiplier x every step**: the bust, figure, fighter and chibi change whenever
  the slider's effective value changes and only then, nothing writes outside any picture (canary bytes; `SAN=1` adds the
  sanitizer); the extremes on every species and body types at once; the cache after x1 -> x3 -> x1; the creator's preview and draft.
  A table is printed (lowest-to-highest pixels per slider: Height 4,501 / 4,810 / 4,810 at x2 / x3 / x4, Build 2,175 / 2,362 / 2,362,
  Head size 3,830 / 4,234 / 4,587 ...).
* **The same on every platform.** `tools/slider_scripts.py` writes `creator_sliders_x2.txt`, `_x3`, `_x4` from the CR-BODY script
  (one `opt 69 N` line in front of the creator; `--check` is part of `make -C core check-gen`, the runner and every harness fail when
  the option does not read back). They run on the native runner at both sizes (`make -C core scripts`), the GBA ROM
  (`make -C gba test-creator-sliders` runs x1..x4), the PS1 harness (`cmake --build --preset ps1 --target harness`) and the Dreamcast
  (`make -C dc ui-compare`, the three are in its default list), each followed by `tools/slider_shots_check.py`: every slider's lowest
  and highest preview must differ, and A must bring it back.
* **Memory.** PS1: +272 B resident (`_end` 0x801ee550 -> 0x801ee660; 72,352 -> 72,080 B below the stack top with the boot FMV; inside
  CREATOR's 4 KB share, docs/PS1.md "CR-SLIDERX"): the slider loop 216 B, the table 44 B, the option rows and the int8 loads, minus 260 B from `sanitize`; measured on the tip `5879aa3f` and the tip + CR-SLIDERX.
  GBA: `.bss`, `.iwram`, `.iwram_bss`, `.data` identical (free EWRAM unchanged at 6,404 B after CR5, ROM `.text` +192 B, `.rodata` +572 B; the option's byte replaced a bit, docs/GBA.md ledger
  row 58). On the landing tree (origin `e597703e`) the PS1 margin is 130,000 B below the stack top (the tip alone 132,320 B; the package costs 272 B resident plus one 2 KB sector of the home overlay group, and needed a fix in `ovl_plan.py`, docs/PS1.md "CR-SLIDERX"); GBA `.bss` 254,836, `.iwram` 11,272, `.iwram_bss` 4,088, `.data` 816 (free EWRAM 6,412 B, unchanged by the package). Old saves load with x1.
* **Not done here.** Only the build sliders scale; the voice, personality and enum rows do not. A resident drawn by a script that
  reads a slider (none does today) would need the same table. The cheat acts only on the paths that go through
  `look_for_stage` (portraits, figures, fighters, chibis, the creator preview). A few direct readers of the saved look
  (the title screen figures in `fp_title.c`, `exorcism_gfx.c`, the paw in `combat_hud.c`) still draw an adult at its
  saved size, so at x2..x4 the same citizen can look different there than in the overworld. Routing them through
  `look_for_stage` is open. The style test (`crsx_extremes_stay_inside_with_every_style_randomised`) varies every style
  with each slider at an end, so a future style that breaks a safe range is caught.

## Extending

* **A new catalog option** (e.g. a new hat): nothing to do - rows use the
  `*_COUNT` and the name tables.
* **A new row**: add it to the tab's array in `creator_data.c` (`field` =
  `offsetof(DoomoResident, ...)`). It is then covered by undo, randomise
  this tab, the tests and locks.
* **A preset**: append (field, value) pairs ending with `CR_NOFIELD`;
  species presets stay 3 per species, in species order.
* **An unlockable**: add it to `doomo_unlocks_creator` (ids 256..319).

## Tests

`make -C core test` runs `test_creator.c` (creating a citizen through the
real scene, Hellvile and district switching, a full district, editing a
premade citizen in place, cancelling, the protagonist, undo/redo, locks and
grandfathering, the randomiser vs locks, species parts, copying a premade
look, nicknames and their save chunk, drawing every phase at both sizes)
and both runner scripts at 240x160 and 320x240.

The undo/redo controller regressions pass physical GBA input masks through the
real input layer. They check releasing the face button first, SELECT first, or
both together, while preserving the selected row and timeline. The section-tip
check draws the actual creator for GBA, PlayStation and Dreamcast button names
in English and Spanish at both resolutions. The handheld chord script also
opens the part-search keyboard after each edit; an accidental turntable or
leaked A/B press cannot pass that route.

CR10 known limits (lander review, 2026-11-15): the PS1 look pool is 384 B, so a GBA or Dreamcast look with more than
about 40 deep runs loads on the PS1 with an empty pool (nicknames and gene bits stay) and the next PS1 save drops it.
Hair try-on measures 27.52 fps on the PS1 (floor 26), below the 30 target until S3-2. The tail and outer windows of
`creator_parts.txt` do not reach their grids yet (outer was measured by hand: 30.00). PS1 resident use is 21,024 B
against the 4 KB share: not landed until the coordinator releases about 17 KB of the reserve.
