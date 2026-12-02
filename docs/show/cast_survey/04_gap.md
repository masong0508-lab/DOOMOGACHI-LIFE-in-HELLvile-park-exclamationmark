# Cast models survey, part 4: the gap between the game's models and the pilot rig

Survey date: 2026-12-02. The rig was read and rendered at `648f1505`. While this part ran, another session
committed `1da7b464` ("the acting rig, fixes from its checks"), and more edits to `rig.c`, `rig.h` and `mayor.c` are
in the working tree. Checked: the design is the same except that Sunny's iris is now COBALT (it was SKY; the game
says TEAL), Mr. Flops can be tucked under the arm (`RX_FLOPS_TUCK`), and Nana's apron frill and the pet's shell
lines changed tone. The cast functions moved down about 53 lines (`sk_sunny` is at `rig.c:1237` in `1da7b464`).
Line numbers below are at `648f1505`. This part changes no source file. It writes only this file,
`show/build/cast_models/gap/`, `show/build/cast_models/build/pp2/` and `docs/show/CAST_MODELS.md`.

STATUS: done. Sections 0 to 6; section 7 is the source check of this file and the bible, with its list of changes.

Paths below are relative to `show/build/cast_models/` unless they start with a repo folder.

## 0. The short version

* **One named character of thirteen matches the game: the Mayor.** The rig draws the other twelve in other colours,
  and five in another shape: Kevin is a cat (the game: a human), Bonejangles a plain skeleton in a top hat (the
  game: a silver animatronic with a crank and no hat), Bloom a round ghoul (the game: lanky, with horns, elf ears and
  glasses), Mascotty a white plastic head (the game: a peach bunnykin), the Puff Demon a purple puff with two red
  eyes (the game's sprite: a pink caco with one lime eye; the show's look: a CHERRY cacoblob with one lime eye).
* **The strongest shape of each character is missing.** Pip's tangerine cap, Nana's chef hat, Steamy's bucket hat,
  Hattie's beret, Fuzz's button eyes and rosary, Bloom's horns and glasses, Bonejangles' crank. These are the parts
  that read at chibi size (part 2, section 4.7).
* **The rig's people are chibis, not figures.** A rig adult is 1.75 heads tall. The game's adult figure is 2.3, its
  child 2.1 and its baby 1.9. So the rig's adults have a baby's build, and a child reads only as a smaller copy.
* **The rig cannot tell age.** A Skin has no life stage. The game reshapes a child, a teen and an elder from the
  same record (`core/src/portrait_age.c:73-119`).
* **The crowd is four animals in pastels.** The main title's 40 citizens are 11 bears, 11 bunnies, 10 cats and 8
  frogs. The episode's scenes use an older crowd painter with two ear shapes (83 bear, 59 bunny of 142 extras). The
  roster holds 26 species; the rig's four crowd kinds stand for 169 of the 1000 citizens (16.9%), and all eight rig
  kinds that are species for 405 (40.5%). No human, fox, pup, mouse, raccoon, owl, robot, ghost, skeleton or
  hellhound can be drawn: 18 species, 595 citizens.
* **The far side is two black shapes.** `sk_shade` draws an imp (21 of the title's 25) or a bear (4), with red or
  orange eyes. Hellvile is 500 citizens in 20 species, drawn in colour by the game: cute-goth people, not monsters.
* **The style gap touches everyone.** Black dot eyes in far shots (the game: coloured irises with two highlights),
  one near-black ink line round every part (68% of edge pixels against the game's 18%), and flat colours where the
  game shades each part in 3-4 hue-shifted tones.
* **What matches already:** the palette (the rig uses the game's own 256 colours, `pilot_proof/Makefile:16`), the
  plush look, the big head, paw hands, blush, ear and tail follow-through, and the Mayor.

Pictures: `gap/sheets/crowd_today_vs_roster.png` (new), `gap/sheets/recurring_hill.png`, `recurring_hell.png` (new),
and part 2's `ref/rig_vs_game.png`, `ref/rig_model_pages.png`, `ref/cast_lineup.png`.

## 1. How this was checked

* **The rig's source, read at `648f1505`:** `pilot_proof/rig.h` (the Skin: kind out of nine, scale, four colours,
  30 accessory bits, iris, rim light, `fat`, `headsz`), `pilot_proof/rig.c` (`rig_draw` lines 519-1050; the cast
  lines 1173-1216; the pet 1218-1329), `pilot_proof/mayor.c`, `pilot_proof/cast.c` (Bonejangles, the older Sunny,
  Nana and critter drawings), `pilot_proof/fx.c` (the episode's crowd and the Puff Demon),
  `pilot_proof/scenes/title_kit.h` (`crowd`, `bobber`) and `title_5_huggle.h` (`hugger`, `pile`).
* **The rig rendered read-only:** `git archive HEAD pilot_proof` into `build/pp2/src/`, plus one scene that lives
  only there (`build/pp2/src/pilot_proof/scenes/gapcrowd.c`). It calls `sk_citizen`, `sk_shade`, `rig_draw` and
  `crowd_draw` with the exact seeds the title and the scenes use. Built with
  `make -C build/pp2/src/pilot_proof BUILD=<abs>/build/pp2/out <abs>/build/pp2/out/gapcrowd`, then
  `gapcrowd --png <page> 0 out.png`. Part 2's renders of the named cast (`ref/rig_vs_game.png`, same commit) are
  reused: the rig has not changed in design since.
* **The game side:** the game's own painters through part 2's `build/tools/cm_host`.
* **The numbers:** `gap/tools/gap_analysis.py` reads `roster.json` (byte-checked against the game by part 1) and
  reproduces the rig's three crowd pickers with the toolkit's hash (`trailer/tk.c:460`). Check: it gives 20
  bunnies, 7 cats, 7 frogs and 6 bears for `sk_citizen(0..39)`, as part 2 counted from the pictures, and the same
  six first citizens. Output: `gap/gap_numbers.json`.
* **Proportions:** from the rig's own constants: the body ellipse 7.4 x 7.0 at `bodyy = -10.5`, the head 10 x 9 at
  `bodyy - 12` (`rig.c:546`, `656`, `722`). The head top is 31.5 design units above the ground and the head is 18
  tall: 1.75 heads. The head is 20 wide on a 14.8 wide body. The game's numbers are part 2's (section 4.1).

## 2. The named cast, one by one

"Game" is the show's look (`show/series/looks/*.shw`) where one exists, built on the roster record; part 1 section 3
has every field. "Rig" is what `pilot_proof` draws. Colours are palette names (`core/src/palette.c`).

### 2.1 Sunny (the lead)

* **Game:** `look:sunny` (`show/series/looks/cast.shw:22-32`): bunnykin, adult, AVERAGE body, height 8, MOCHI head
  size 13; HONEY fur with a BONE muzzle; ROUND TEAL eyes, THIN brows, BUTTON nose, FLAT mouth, blush; MESSY HONEY
  fringe; MINT hoodie, NAVY pants, WHITE sneakers; a bunny tail, drawn BONE (the second fur colour,
  `core/src/portrait_body.c:1337-1338`). (The game's own hero preset is a third design:
  SILVER fur, CURLY HONEY hair, SLEEPY ROSE eyes, TANGERINE dress, PEAR body; `core/src/hero.c`.)
* **Rig:** `sk_sunny()` (`rig.c:1184`): bunny, scale 0.9; BONE fur, SKY jacket with lapels and cuffs, ROSE accent,
  a fur tuft between the ears, SKY iris in close-up.
* **Matches:** bunny ears with pink insides, a tuft between the ears (the game's messy fringe in the same place),
  white tail, blush, a jacket-like top, a quiet face.
* **Wrong:** fur BONE (game HONEY); top SKY jacket (game MINT hoodie); iris SKY, COBALT since `1da7b464` (game
  TEAL); no NAVY pants (the rig draws legs in the outfit colour); the tuft is fur, not a HONEY fringe.
* **Missing:** the muzzle patch, the hood, the white sneakers, any colour in the eyes in a wide shot.
* **Age reading:** adult in both. The rig's 1.75-head build is younger than the game's 2.3.

### 2.2 The pet

* **Game:** the pet is not a look. On its screen it is 32x32 LCD art, form 0 Mochiblob (a drop, dot eyes, a smile,
  blush) and form 12 Impkin (small horns, a grin, a devil tail) (`core/src/pet_gfx.c:33-54`). In the world it is
  `SPR_PET`, a pink cat-eared puff (`core/art/spr_items.c:508`). The show's `look:pet` is a BUBBLEGUM slime
  (`looks/cast.shw:191`). The prose: "half plush and half brimstone", an "LCD face" (`PILOT_TREATMENT.md:179`).
* **Rig:** `rig_pet_draw` (`rig.c:1225-1305`): a MINT hatchling in a BONE shell cap, CHERRY horn nubs, TEAL iris.
* **Matches:** a round blob with dot eyes, blush, a small mouth, horn nubs that pop in (form 12's idea).
* **Wrong:** MINT (the show's look and `SPR_PET` are pink); the shell cap is the rig's own idea.
* **Missing:** the LCD face (the prose's signature), the devil tail of form 12.
* The rig's pet is the best fit of the three pet designs for the story (it hatches); keep its shape (section 6).

### 2.3 Pip and Mr. Flops (a child)

* **Game:** `look:pip` = roster 42 plus a patrol cap (`looks/cast.shw:81`): bunnykin, CHILD, TINY body, height 1,
  MOCHI head size 15; WHITE fur, ears tipped BUBBLEGUM; huge ANIME SKY eyes (size 14), WORRIED brows, POUT, freckles,
  blush; MESSY WHITE hair; TANGERINE overalls (the hi-vis patrol bib), TANGERINE cap, LEMON sneakers. Mr. Flops is a
  prop (`show/art/gen/props.py:401-420`): a WHITE toy bunny, one ear up and one folded, BUBBLEGUM nose.
* **Rig:** `sk_pip()` (`rig.c:1185`): bunny, scale 0.55, head +7%; WHITE fur, SKY outfit, LEMON sash with a gold
  badge, Mr. Flops (pink) held in the paw (an uncommitted edit adds a tuck under the arm).
* **Matches:** a white bunny, the smallest in town, big head, worried acting, Mr. Flops.
* **Wrong:** outfit SKY (game TANGERINE); a LEMON sash (the game has no sash part; the show chose cap and bib);
  Mr. Flops pink in the rig (the prop is white with a pink nose).
* **Missing:** the cap (the strongest shape at any size), the coloured iris and the size-14 eyes, freckles, the
  bubblegum ear tips, lemon sneakers.
* **Age reading:** the rig shrinks the adult body to 0.55 and adds 7% head. The game's child stage gives a bigger
  head (11+), bigger eyes (10+), a small nose and mouth and blush; with the rig's adults at 1.75 heads, Pip's
  proportions are the same as everyone's. Pip reads as a child only by size.

### 2.4 Nana Puddin

* **Game:** `look:nana` = roster 1 (`looks/cast.shw:72`): sheepkin, ELDER in the roster (the show draws ADULT),
  ROUND body, height 4; WHITE wool and CURLY WHITE hair (the game's elder stage turns it SILVER); HAPPY_ARC
  CHOCOLATE eyes behind round CHOCOLATE glasses; dimples, blush; a tall WHITE chef hat; PEACH maid top with WHITE
  polka dots, CARAMEL long skirt, ROSE slippers.
* **Rig:** `sk_nana()` (`rig.c:1188`): sheep; BONE wool, LAVENDER knit cardigan, ROSE accent, white frilled apron
  with a flour print, round glasses with SKY lenses, CARAMEL horn curls (`RX_HORNS`).
* **Matches:** sheep wool and side ears, round glasses, an apron, floury paws, a round body.
* **Wrong:** cardigan LAVENDER (game PEACH polka maid top); horns (roster 1 has none); lens SKY and frame CARAMEL
  (game CHOCOLATE frames).
* **Missing:** the chef hat (the top of her silhouette), the long CARAMEL skirt, slippers, closed happy-arc eyes.
* **Age reading:** the rig has no elder: no silver, no shorter stance. Her elder trait is in the game record.

### 2.5 Mayor Giggs

* **Game:** roster 0, `SPECIES_TURKEY` (`core/data/roster/hillvile_000.txt:25-36`; owner: "ADOPT SHOW CANON in the
  game (Mayor Giggs = Mad-Hatter turkey)", `docs/design/held/OWNER_DECISIONS.md:17`): SKIN_PEACH bare head and long
  neck, CHERRY snood and wattle, a TANGERINE beak with a HONEY lower half, bulging ROUND SKY eyes, WILD WHITE tufts, a
  tall crooked LAVENDER top hat with a MAGENTA band, TEAL suit with lapels and tails, MAGENTA bow tie, CHARCOAL pants,
  TANGERINE clawed feet, a fan of RUST and CHOCOLATE feathers with BONE tips (`core/src/portrait_turkey.c:170-172`,
  428-429); LANKY body. The show's `look:mayor` is stale (an owlkin plus a "turkey signature", with older SILVER
  tufts and a GRAPE band; part 1 row D4).
* **Rig:** `mayor.c`: the same turkey, drawn by its own code (TEAL coat, LAVENDER hat, MAGENTA band and bow, PEACH
  head, CHERRY snood, WHITE hair, CARAMEL/CHOCOLATE/RUST fan, CHARCOAL pants; `mayor.c:68-91`), ten faces.
* **Matches:** everything above. The best match in the pilot.
* **Wrong:** small: the rig's eyes are white with black pupils (game iris SKY); the rig's fan adds CARAMEL and has no
  BONE tips; a JUDGE rosette and clipboard are props the game has no part for (the show's choice).
* **Missing:** nothing of the design. The rig turkey also has wings in one extra (`rigsheet2` extras): the cast line
  says "no halo, no wings" (`show/series/cast.shw:36`).

### 2.6 Father Fuzz

* **Game:** `look:fuzz` = roster 77: plushie, ROUND body, height 6; CARAMEL plush bear with a face seam, a PEACH patch
  and a white tag; JET BUTTON eyes under THICK brows; STITCHED mouth; JET priest top and JET robe to the floor;
  LEMON rosary with a cross; SPARKLES aura.
* **Rig:** `sk_fuzz()` (`rig.c:1186`): bear, scale 1.0; CARAMEL fur, CHARCOAL cassock to the ground (`RX_ROBE`), white
  collar, a CHOCOLATE satchel strap and CARAMEL satchel.
* **Matches:** a caramel bear, the long dark robe, the white collar, round ears.
* **Wrong:** CHARCOAL (game JET); a bear (game plushie: seams and a tag); plain dot eyes; a satchel (the game has a
  rosary).
* **Missing:** button eyes (his signature at bust size), the face seam and patch, the rosary and cross, sparkles.

### 2.7 Dr. Bloom

* **Game:** `look:bloom` = roster 111 in scrubs: ghoul, LANKY body, height 11, OVAL head; MINT skin; ELF ears out to
  the sides; a ROSE bob with a WHITE highlight and two small WHITE spiral horns; DROOPY ROSE eyes behind TEAL glasses;
  ROSE stitches; one fang; LAVENDER nurse top and pants; MINT clogs.
* **Rig:** `sk_bloom()` (`rig.c:1187`): ghoul, scale 0.95; MINT skin, BUBBLEGUM scrubs with a V neck and a pen, a GRAPE
  bun, a stethoscope, one fang, tired-eye arcs.
* **Matches:** MINT skin, scrubs, one fang, tired eyes, a doctor's prop.
* **Wrong:** scrubs BUBBLEGUM (game LAVENDER); hair a GRAPE bun (game a ROSE bob); round build (game lanky).
* **Missing:** the elf ears, the horns, the TEAL glasses, the ROSE eyes, the height. The horns and ears are her
  silhouette.

### 2.8 Steamy

* **Game:** `look:steamy` = roster 2 with a bucket hat: frogling, STOCKY body, height 11, BEAN head; TEAL skin with
  darker TEAL spots; JET ANIME eyes, ARCHED brows; LEMON bucket hat; SKY maid dress (her apron) and SKY sandals; a
  lizard tail; BUBBLES aura. She is a she (roster 2; the rig's comment says "his", `rig.c:1180`).
* **Rig:** `sk_steamy()` (`rig.c:1189`): frog, scale 0.9; LIME skin, CYAN outfit, LEMON accent, a folded towel on the
  head, a scarf, spots.
* **Matches:** a frog with eye bumps, spots, a bath-house idea, a LEMON accent.
* **Wrong:** skin LIME (game TEAL); outfit CYAN (game SKY); a towel (game bucket hat); a scarf (game none).
* **Missing:** the bucket hat, the apron dress, the lizard tail, the bubbles, the stocky height.

### 2.9 Hattie Haha

* **Game:** `look:hattie` = roster 71: plushie, AVERAGE body, height 10, OVAL head size 10; SKY plush bear with CHERRY
  stitches, freckles and blush; TEAL button eyes; STITCHED mouth; a CHERRY beret; SKY striped suit, CHERRY pants,
  CHERRY sneakers.
* **Rig:** `sk_hattie()` (`rig.c:1190`): plush, scale 0.9; ROSE fur, GRAPE outfit, LEMON accent, a bow tie, a LEMON
  patch with stitches, the left eye a button.
* **Matches:** a plush bear with stitches and a patch; one button eye; a comic's bow.
* **Wrong:** fur ROSE (game SKY); outfit GRAPE (game SKY suit with CHERRY pants); accent LEMON (game CHERRY); one
  button eye (game two TEAL buttons).
* **Missing:** the CHERRY beret (her silhouette), the stripes, the smaller head on a taller body.

### 2.10 Kevin

* **Game:** `look:kevin` (`looks/cast.shw:121-131`; owner: "the NPC Kevin, three-eyed face painter, stays as is",
  `OWNER_DECISIONS.md:42`): HUMAN, AVERAGE body, height 9; SKIN_TAN; bald round head, NORMAL ears; three ROUND FOREST
  eyes (one in the forehead); FLAT brows, STUBBLE, FLAT mouth; SKY overalls with a ROSE polka print, NAVY pants,
  WHITE sneakers.
* **Rig:** `sk_kevin()` (`rig.c:1191`): cat, scale 0.95; HONEY fur, TEAL outfit, CHERRY accent, a third eye that
  blinks on its own, a scarf, whiskers, tabby stripes.
* **Matches:** the third eye, and it blinks alone (the script's gag).
* **Wrong:** the species (a cat; the show chose a human because ears and hair hide a forehead eye at bust size,
  `show/DECISIONS.md:27`); HONEY fur; TEAL outfit.
* **Missing:** the bald head, stubble, the polka overalls, a human face. The rig has no human kind at all.

### 2.11 Mascotty

* **Game:** `look:mascotty` = roster 106 in a costume head: bunnykin, ROUND body; PEACH fur; the biggest OVAL head
  (size 15); WIDE COBALT eyes (size 14), no brows, a big black BUTTON nose, a STITCHED mouth; LEMON cheek hearts,
  freckles; very tall PEACH ears; ROSE striped overalls; WHITE clogs. "Mascotty (pink)" (`looks/cast.shw:20`).
* **Rig:** `sk_mascotty()` (`rig.c:1192`): the mascot kind, head x1.18; WHITE moulded plastic, SKY suit, BUBBLEGUM "M",
  dead black eyes, a zip, a meshed grin. Never moves.
* **Matches:** a huge head on a round body, bunny ears, a fixed grin, a stillness that is the joke.
* **Wrong:** WHITE (game PEACH); SKY suit (game ROSE stripes); black eyes (game COBALT); hard plastic (the game's
  head is a soft plush costume).
* **Missing:** the cheek hearts, the button nose, the stripes, the clogs.

### 2.12 Bonejangles

* **Game:** `look:bonejangles` = roster 5, `SPECIES_ANIMATRONIC` (owner: "Bonejangles = possessed animatronic built as
  tribute to a death-obsessed artist", `OWNER_DECISIONS.md:17`; `hillvile_000.txt:134-138`): SILVER skull casing
  with a hinged jaw, seams, steel bolts and a riveted forehead plate; hollow sockets with CHARTREUSE eye-lights; a
  wind-up crank on the side of the skull (a steel shaft and a HONEY handle, `core/src/portrait_head.c:593-603`); a
  bare torso whose ribs are a rainbow toy xylophone in CHERRY, TANGERINE, LEMON, LIME, SKY and GRAPE
  (`core/src/portrait_body.c:1081-1100`: five bars in the figure, four in the bust, three in the chibi); ROSE bow
  tie; a CHERRY LIPSTICK mouth with blush and a beauty mark; HONEY pants, WHITE boots; AVERAGE body, height 5.
* **Rig:** `bones_draw` (`cast.c:104-250`): an older tube-limbed skeleton in BONE, rainbow rib bars (ROSE, TANGERINE,
  LEMON, MINT, SKY, LAVENDER), a CHERRY bow tie, round black sockets, a red band cap (a small top hat), JET shoes with
  white spats, mallets.
* **Matches:** a skull, a rainbow rib xylophone in the same order of hues, a bow tie, mallets, the clack.
* **Wrong:** BONE (game SILVER); a skeleton (game animatronic: plates, bolts, a jaw on hinges); a hat (game none);
  CHERRY bow tie (game ROSE); bare legs (game HONEY pants, WHITE boots); the rib bars in pastel paints (game CHERRY,
  TANGERINE, LEMON, LIME, SKY, GRAPE).
* **Missing:** the crank (his one unique shape), the eye-lights, the bolts and jaw seams, the lipstick.
* He is drawn by a different painter from the rest of the rig (tubes, not plush lozenges): he does not match the
  cast's style either.

### 2.13 The Puff Demon

* **Game:** `look:puff_demon` (`looks/cast.shw:198`): a CHERRY cacoblob, one big LIME eye, a SHARK mouth, three head
  spikes; the sprite `SPR_PUFF_DEMON` adds bat wings and small horns (`docs/ART.md:236` says "bubblegum"; part 1 row
  D13).
* **Rig:** `puff_demon` (`pilot_proof/fx.c`): "fist-sized purple puff, stubby horns, red eyes, far too many teeth"
  (GRAPE with CHERRY and BONE).
* **Wrong:** GRAPE (game CHERRY or BUBBLEGUM); two red eyes (game one LIME eye). The one eye is the cacoblob's
  species mark.

### 2.14 Characters the rig does not draw yet

Miss Lulla (roster 36: WHITE sheepkin, CURLY HONEY hair, SLEEPY GRAPE eyes, LEMON sweater, SKY pants, a SKY teddy),
Grampy Bean (roster 88: UMBER human elder, one eye, SILVER full beard, FOREST plaid vest), Rivet masked (roster 13
with a CHARCOAL welding helmet and gas mask), Clinker (roster 753, voice only in 101), the Hellvile hand (a CHARCOAL
imp arm in a RUST sweater), the young cherub (`young_giggs`, a turkey child seen from behind), the young imp (a CHERRY
imp child, hands only), Fluffy (a WHITE slime cloud), the cloud lady (a LAVENDER ghost) and the crowned shadow (a
GRAPE cacoblob with a crown and cloak), and Grumbleguts (roster 729, not seen in 101: only a rear silhouette at the
grille). Where the pilot shows them, it draws them with props or the older cast.c painters, or not at all.

### 2.15 The older drawings still in use

Scenes not yet moved to the rig still call `cast.c`'s first drawings: `sunny_draw` (26 scene files), `nana_draw`
(13), `critter_draw` (22, through `crowd_draw` and directly), `pet_draw` (11), `bones_draw` (19). Only 11 scene
files call `rig_play`. So most of the episode still shows a fourth Sunny design (`ref/rig_vs_game.png`, "cast.c
Sunny": a white bunny in a SKY coat) and the older crowd.

## 3. The crowd: the roster against the rig's pickers

Numbers from `gap/gap_numbers.json` (the 1000 citizens of `roster.json`) and the reproduced pickers.

### 3.1 Who the pilot puts in crowds today

| painter | where | what it draws | numbers |
|---|---|---|---|
| `sk_citizen(i)` (`rig.c:1193-1212`) | the main title (`crowd()` in `title_kit.h:233-240`, and 8 single calls) | 6 slots: bear, bunny, cat, bear, frog, bunny; 8 furs (HONEY, ROSE, BONE, MINT, PEACH, LAVENDER, CARAMEL, SKY); 8 outfit colours (TANGERINE, GRAPE, MINT, BUBBLEGUM, TEAL, LEMON, SKY, ROSE); a bow, scarf, cap or jacket; a party hat, flower, beret or tuft; spots, an eye mask or a bib; 5 widths and 3 head sizes (tables of 6 and 4 slots), 5 heights | the title's 40: 11 bears, 11 bunnies, 10 cats, 8 frogs. Over seeds 0..999: 333 bears, 328 bunnies, 177 frogs, 162 cats; 245 kind-fur-outfit mixes |
| `sk_shade(i)` (`rig.c:1213-1216`) | the title's far side (25 calls) | a JET silhouette: an imp 3 times in 4, else a bear; eyes UI red or HELLFIRE | the title's 25: 21 imps, 4 bears |
| `crowd_draw` (`fx.c:16-60`) -> `critter_draw` (`cast.c:451`) | the episode: 14 scenes (sc17, 18, 20, 24, 25, 26, 30, 31, 32, 33, 34, 43, 45, 53) | long ears 1 in 3, else round; 6 furs (CARAMEL, WHITE, HONEY, ROSE, SKY, CHOCOLATE); 5 outfits (MINT, LEMON, LAVENDER, TANGERINE, TEAL) | 142 extras: 83 round-eared, 59 long-eared; 54 different mixes |

### 3.2 What the roster holds, and how much of it the rig can show

| | the roster (Hillvile / Hellvile) | the rig today |
|---|---|---|
| species | 26; 23 on each side (part 1, 2.1) | crowd: 4 (bunny, bear, cat, frog) stand for 169 citizens, 129 of Hillvile (25.8%); the 8 rig kinds that are species stand for 405 (Hillvile 179, Hellvile 226). The other 18 species (595 citizens) cannot be drawn by the rig's crowd: HUMAN 116, SKELETON 46, FOXKIN 45, HELLHOUND 45, BATLING 44, RACCOONKIN 39, ROBOT 39, PUPKIN 38, MOUSEKIN 36, GHOST 28, MOTHKIN 27, OWLKIN 24, SLIME 23, CHERUB 18, CACOBLOB 14, MUMMY 11, and the one TURKEY and one ANIMATRONIC (the Mayor and Bonejangles have their own painters) |
| life stages | 895 adults, 50 children, 20 teens, 35 elders | none: a Skin has no age; a child is a smaller Skin |
| bodies | 10 types (AVERAGE 184, ROUND 166, TINY 156, LANKY 116, STOCKY 94, PEAR 93, BUFF 70, HUNCHED 52, TOP_HEAVY 45, NOODLE 24); heights 0..15 | one bean, 5 widths and 5 sizes; no lanky, hunched, top-heavy, noodle or buff shape |
| skin and fur | 39 values; 135 citizens wear a natural skin tone (120 in Hillvile: humans and cherubs) | 8 furs; no natural skin tone. Hillvile furs inside the rig's 8: 177 of 500; Hellvile: 96 of 500 |
| hair | 605 citizens have hair, in 31 styles (32 values with BALD: MESSY, SHORT, EMO_FRINGE, LONG, BOB, CURLY ...) | a tuft, a bun (Bloom) and Nana's wool; no hair styles |
| tops | 23 cuts, and 24 citizens with no top (TSHIRT 131, OVERALLS 118, HOODIE 87, SUIT 87, SWEATER 77, DRESS 71, SWEATER_VEST 66, LEATHER_JACKET 50, TANK 49, ROBE 38, CLOAK 36 ...) | one body colour, plus a jacket, knit, scrubs, robe or apron for the cast. A plain body colour stands for 431 citizens (t-shirt, sweater, hoodie, overalls, pajamas); the other 569 (suits, dresses, coats, cloaks, armour, robes, but also tanks, crop tops, band tees and no top) cannot be drawn in a crowd as they are |
| top colours | Hillvile pastels and navy; Hellvile, counted over those who wear a top: CHARCOAL 116, JET 113, BLOOD 43, GRAPE 37, NAVY 36 | 8 pastels: Hillvile tops inside them 197 of 500, Hellvile 57 |
| hats | 496 wear one of 23 (CAP 101, BANDANA 61, BEANIE 51, TOP_HAT 43, HEADPHONES 29, BUCKET 28, WITCH 24, BERET 21, PARTY 19, CHEF 16, FLOWER_CROWN 16, CROWN 13 ...) | cap, party hat, beret, flower: they stand for 157 of the 496 |
| accessories | 606 wear one of 19 (GLASSES 107, CHAINS 62, BOWTIE 60, EARRINGS 54, BACKPACK 52, SCARF 49, SUNGLASSES 37 ...) | bow, scarf, glasses in a crowd: they stand for 216 |
| horns, wings | horns on 224 (Hellvile 183); wings on 182 (Hellvile 118); halos on 43 | imp ear-horns on the far side only; no wings, no halos in a crowd |
| jobs | 629 titles; 193 archetype groups (bakery, gate laborers, cafe inferno ...) | none: a citizen is a colour, not a person with a job |
| distinct people | Hillvile 354 species-top-hat mixes, Hellvile 278 | 245 kind-fur-outfit mixes, all in one body |

### 3.3 The Hellvile side

* The roster draws Hellvile in colour, "demonic and edgy but still drawn cute" (`docs/ROSTER.md:8`): imps 115,
  ghouls 65, skeletons 46, hellhounds 45, batlings 41, raccoons 20 and 17 more species, 77 of them SOFTIE
  ("secretly lovely"). Their eyes are LEMON (59), HELLFIRE (61), CHERRY (60), MAGENTA (46), VAPE_PURPLE (41), SLIME
  (37) and more.
* The rig draws them as one JET shape with red or orange eyes. Even as silhouettes, the real citizens differ far
  more: witch hats, crowns, top hats, horn shapes, wings, bat ears, bandanas (`gap/sheets/crowd_today_vs_roster.png`,
  bottom right).
* In 101 the far side is seen as silhouettes (`GAG_BIBLE.md` and `crowds.shw:54`, "silhouettes only in 101"). A
  silhouette cut from the citizen's own figure keeps the same people for later episodes; `sk_shade` cannot.

### 3.4 Children in the pilot's crowds

* The rig's crowd has no children at all, and no way to mark one: a small Skin is not a child (151 adults and
  elders of the roster are height 0..4 too; part 1, 2.3).
* The show's data already has a vetted child set: `kset lulla_kids` (11 roster children who pass the kid-look check,
  `show/series/looks/crowds.shw:48-50`). 27 of the 50 roster children pass the check today; 23 fail it with their
  game looks (part 1, 2.2) and must be left out or changed before a crowd casts them.

## 4. Style gaps that touch every character

| | the game (part 2, section 4) | the rig |
|---|---|---|
| proportion | figure: adult 2.3 heads, teen 2.25, child 2.1, baby 1.9; chibi 1.8 | 1.75 heads for everyone; a child is the same shape at 0.55 |
| head and body | head 38 px wide on a 30 px body; legs 21 of 55 px | head 20 units wide on a 14.8 body; legs about 3 of 31.5 |
| eyes | big coloured irises, two white highlights, 24 styles; the colour is part of the character | black ovals with one glint below 2 px a unit; iris and two highlights only in close-up, with one default colour per kind |
| outline | each part outlined in its own deep shade, lighter at the top left; 18% dark edge pixels | one near-black ink (#181020) on 68% of edge pixels |
| shading | 3-4 hue-shifted tones per part, lit from the top left; fur dither; gloss on metal and slime | a ball shade per blob (`WB_SHADE`) and one darker tone; knit and fur patterns in close-up |
| colour | the 256-colour master palette | the same palette (good) |
| parts | 774 live parts in 38 lists; the roster uses the 400-odd classic ones | about 30 accessory bits, most for one named character |

## 5. What this means, in order

1. A `sk_roster(id)` that turns a roster record into a Skin, and the kinds it needs, removes most of the crowd gap
   at once (section 3) and gives every named character its game colours.
2. Seven missing hats and face parts (cap, chef hat, bucket hat, beret, glasses with the right frame, button eyes,
   the crank) fix the named cast's silhouettes.
3. A life stage in the Skin (proportions per stage) fixes the age reading.
4. Coloured outlines and coloured irises in far shots close most of the style gap.

The full list, ordered by value and cost, is in `docs/show/CAST_MODELS.md` section 5.

## 6. Pictures made for this part

| file | what it shows |
|---|---|
| `gap/sheets/crowd_today_vs_roster.png` | left: the pilot's crowds today (the title's 40 `sk_citizen`, the episode's `crowd_draw` in three scenes, the title's 25 `sk_shade`), rendered read-only; right: 40 Hillvile and 40 Hellvile citizens by the game's painters, and the Hellvile 40 as their own silhouettes |
| `gap/sheets/recurring_hill.png` | the 42 recurring Hillvile background people: bust, figure and chibi in three directions |
| `gap/sheets/recurring_hell.png` | the 40 recurring Hellvile background people, the same (drawn before the part 5 swap: it still shows 502 and 555; the two replacements are in `verify/recurring_hell_swaps.png`, section 7.5) |
| `gap/recurring.json`, `gap/recurring.tsv` | the 82 citizens with species, stage, body, skin, job, crowd sets and what reads (before the part 5 swap, section 7.5) |
| `gap/gap_numbers.json` | every count in section 3 |
| `gap/tools/gap_analysis.py` | the counts and the reproduced pickers |
| `gap/tools/pick_candidates.py`, `select_recurring.py` | the readability score and the selection, with the hand swaps listed in the file |
| `gap/tools/sheet_recurring.py`, `sheet_crowd_gap.py` | the two sheets (through part 2's `cm_host` and `sheets_more.citizen_sheet`) |
| `gap/tools/height_chart.py`, `gap/height_chart.json` | the named cast's figure boxes (not a true height chart: the figure shrinks heads to fit ears and hats); the body and head sizes in the bible's section 3.0 come from the look's body type and sliders instead (`portrait_body.c:93-100`, `portrait.c:434`) |
| `gap/recurring_rows.md` | the bible's two tables of recurring people, as generated |
| `build/pp2/` | the read-only rig copy (`src/`, `git archive HEAD pilot_proof`), the crowd scene `scenes/gapcrowd.c`, and its frames in `out/` |

Reused from parts 1 to 3, unchanged: `roster.json`, `cast_looks.json`, `ref/*.png`, `build/tools/cm_host` and its
sheet scripts.

## 7. Part 5: the bible checked against the sources

STATUS: done (2026-12-02). A second session checked `docs/show/CAST_MODELS.md` (the bible) and this file against
the sources themselves (`show/series/cast.shw`, `show/series/looks/*.shw`, `core/data/roster/*.txt`, the engine and
painter code, the show's documents), not against the survey reports. It fixed what was wrong in both documents; the
list of changes is 7.9.

### 7.1 How it was checked

* **Own tools, in `verify/`.** `vroster.py` reads `core/data/roster/*.txt` itself (it uses neither `roster.json` nor
  `tools/roster_build.py`). `vlooks.py` merges each show look over its roster base. `vrecurring.py` checks the
  bible's two tables of recurring people row by row. `vkids.py` applies the show's kid-look rule
  (`show/tools/showtk/art/cast/lookdata.py:640-673`) to the roster's children and teens. `vheights.py` recomputes
  the bible's height table with the figure formulas of `core/src/portrait_body.c` `pb_layout()`. `counts.c` prints
  the catalogue counts. `census_v.json` is the census; `heroes.tsv` is `hero_preset()` dumped by the game's own code
  (`build/tools/cm_host --heroes`).
* **Code read directly:** the painters (`portrait_body.c`, `portrait_head.c`, `portrait_hair.c`, `portrait_turkey.c`,
  `portrait_age.c`), `pet_gfx.c`, `core/art/spr_items.c`, `core/art/spr_demons.c`, `core/src/hero.c`,
  `core/gen/part_meta_data.c`, the ports and the rig (at `648f1505` with `git show`, the version this part names).

### 7.2 Roster numbers, recomputed

`verify/vroster.py`: 1000 records, ids 0 to 999, every look key written out. These numbers in the two documents
match: 895 adults, 50 children, 20 teens, 35 elders; 26 species, 23 on each side; 629 jobs; 193 archetype groups;
121 NIGHT_OWL; 77 SOFTIE in Hellvile (the 78th is Rivet, 13); 496 hat wearers; 606 accessory wearers; 605 with
hair; 135 natural skin tones (120 in Hillvile), all eight present; 39 skin values; horns 224 (Hellvile 183), wings
182 (Hellvile 118), halos 43; 151 adults and elders of height 0 to 4; the ten body types and their counts; the 16
kind counts of the bible's section 5 item 6; the 13 hats and their 434 wearers; the ten hair styles and their 331;
the rig coverage numbers (169, 129, 405, 179, 226, 595; furs 177 and 96; tops 197 and 57; hats 157; accessories
216; mixes 354 and 278); Hellvile eye colours (HELLFIRE 61, CHERRY 60, LEMON 59, MAGENTA 46, VAPE_PURPLE 41, SLIME
37); the bible's 35 archetype pools in 4.1, each on the side it is listed under. The catalogue counts of the bible's
section 2.1 are the creator's live parts (`core/gen/part_meta_data.c:729-768`: 48 eyes, 32 mouths, 64 hairs, 49
tops, 36 hats, 22 accessories, 32 ears, 26 horns, 32 tails, 24 wings; 774 live parts in 38 lists), and
`sizeof(DoomoLook)` is 48 (`resident.h:20-69`).

Wrong, now fixed: accessories are 19 kinds, not 20 (20 counts NONE); hair is 31 styles, not 32 (32 counts BALD);
tops are 23 cuts plus 24 citizens with no top; the Hellvile top colours (CHARCOAL 116, JET 113 ...) are counted over
those who wear a top (over all 500: 117, 116, 43, 40, 37); the rig's crowd has 5 widths and 3 head sizes (tables of 6
and 4 slots).

The rig's pickers, reproduced with the toolkit hash (`trailer/tk.c:460`): the title's 40 citizens are 11 bears, 11
bunnies, 10 cats, 8 frogs (with `n_crowd` 12 in `title_1_intro.h:71`, the verse crowds and the 8 single calls);
seeds 0..999 give 333 bears, 328 bunnies, 177 frogs, 162 cats. The far side: 21 imps and 4 bears over the 25
silhouettes drawn with `rig_play`, plus a 26th, a forced bear behind the huggle pile (`title_5_huggle.h:86`).
Scene files at `648f1505`: `sunny_draw` 26, `nana_draw` 13, `critter_draw` 22, `bones_draw` 19, `rig_play` 11 as
stated; `pet_draw` 11, not 12 (the 12th file only calls `rig_pet_draw`); the older crowd is in exactly the 14 scenes
listed (11 call `crowd_draw`, sc17, sc18 and sc20 through `crowd_bg` in `fair_common.h`).

### 7.3 Named characters: every look value

Each value the two documents give for a named character was looked up in `show/series/looks/*.shw`,
`show/series/cast.shw` or the roster record, and each painter detail in the painter code. Mismatches (all fixed):

| # | claim | source | fix |
|--:|---|---|---|
| 1 | Sunny's tail is WHITE | the game draws a bunny tail in the marking colour when the look has a fur marking (`core/src/portrait_body.c:1337-1338`); Sunny's marking is FUR_MUZZLE BONE (`show/series/looks/cast.shw:28`) | tail BONE |
| 2 | Sunny "Opens their mouth over 8 frames, nothing comes, closes it over 13." (in quotes) | no source has these words or frame counts; the beat is `docs/show/PILOT_BEATSHEET.md:622`, the shot `a4s05` (`show/ep101/shots/a4.shw:58-60`) | quote the beat sheet |
| 3 | Pip's eyes are "the biggest in the cast (size 14)" | Mascotty's look has `eye_size=14` too (`looks/cast.shw:151`) | "with Mascotty's" |
| 4 | Pip is "the floppiest character: 34%" | `plush:34` is also Sunny's, the pet's, Fuzz's and Hattie's (`cast.shw:28,30,43,56`) | "the top of the cast's plush range" |
| 5 | Mr. Flops has "a stitched smile" | the prop draws two JET eyes and a BUBBLEGUM nose, no mouth (`show/art/gen/props.py:399-420`) | "no mouth" |
| 6 | the kid rule bans "masks" | it bans `ACC_GAS_MASK`, not `ACC_MASK` (`lookdata.py:664-665`) | "gas masks" |
| 7 | the Mayor is `hillvile_000.txt:24-35` | the record's comment and look are lines 25-36; the hat and bow tie are on line 36 | 25-36 |
| 8 | the Mayor's beak is TANGERINE | upper TANGERINE, lower HONEY (`core/src/portrait_turkey.c:428-429`) | both halves |
| 9 | the Mayor's fan is CARAMEL, CHOCOLATE, RUST | the game: RUST and CHOCOLATE feathers, BONE tips (`portrait_turkey.c:170-172`); CARAMEL is the rig's (`pilot_proof/mayor.c`) | the game's colours |
| 10 | the JUDGE rosette is "on the bow tie" | "the JUDGE rosette on his lapel" (`looks/cast.shw:43`) | "on his lapel" |
| 11 | (missing) the show's `look:mayor` also has SILVER tufts and a GRAPE band | `looks/cast.shw:60,64`; roster 0 has WHITE and MAGENTA (`hillvile_000.txt:32,35`) | said, with "use roster 0" |
| 12 | Mascotty has "the biggest head in town (size 15)" | Pip's record also has `head_size=15` (`hillvile_000.txt`, record 42) | "only Pip matches it" |
| 13 | Mascotty "never takes the head off" | "The head stays on until the canon finale beat" (`docs/show/PILOT_TREATMENT.md:230`); it comes off in Season 3 (`SERIES_OVERVIEW.md:668`) | the finale exception |
| 14 | Bonejangles has a BRASS crank | BRASS is no palette paint; the game draws a steel shaft and a HONEY handle (`core/src/portrait_head.c:593-603`) | shaft and HONEY handle |
| 15 | his "lipstick and blush ROSE" | lipstick CHERRY (`portrait_head.c:1650-1651`); blush from the pastel pink ramp (`portrait_head.c:179`) | CHERRY, pastel pink |
| 16 | his ribs are ROSE, TANGERINE, LEMON, MINT, SKY, LAVENDER (and in 2.12 "the same order of colours" as the rig) | that is the rig's list (`pilot_proof/cast.c:151` at `648f1505`); the game's is CHERRY, TANGERINE, LEMON, LIME, SKY, GRAPE, five bars in the figure, four in the bust, three in the chibi (`core/src/portrait_body.c:1081-1100`) | the game's paints; a rig fix added |
| 17 | Grampy is a "Main-title pop-in only" | also a background chibi in the stampede shot `a2_20` (`show/ep101/shots/a2.shw:250`) | both appearances |
| 18 | height table: "Miss Lulla, Grampy Bean ... 1.10" | Grampy's build is 12, Lulla's 11: his shoulders are 1.13; as an elder the game draws him at 0.94 (`portrait_age.c:106-110`); Nana as an elder 0.78; Pip at the game's child height 3 is 0.64, not 0.61 (`portrait_age.c:92-98`) | split rows, stage notes |
| 19 | the Puff Demon in 04 section 0 is "a cherry cacoblob" in the game | the game's sprite is the pastel pink ramp with one LIME eye (`core/art/spr_demons.c:178-235`); CHERRY is the show's look (`looks/cast.shw:199`) | both named |

Checked and right: Sunny's look (`looks/cast.shw:22-32`: HONEY, BONE muzzle, TEAL ROUND eyes, THIN brows, BUTTON
nose (JET on a critter, `portrait_head.c:1375-1378`), FLAT mouth, blush, MESSY HONEY hair, MINT hoodie with WHITE
drawstrings (`portrait_body.c:940-952`), NAVY pants, WHITE sneakers; the pastel pink inner ears,
`portrait_hair.c:577`); the game's Sunny preset (PEAR, SILVER, HEART head, SLEEPY ROSE eyes, CURLY HONEY hair,
TANGERINE dress, PRONOUN_SHE: `hero.c:79` through `heroes.tsv`); the pet's LCD forms 0 and 12 (`pet_gfx.c:33-54`),
`SPR_PET` pink with triangle ears (`spr_items.c:508-520`), `look:pet` BUBBLEGUM (`looks/cast.shw:191-195`); Pip
(roster 42 plus `looks/cast.shw:81-84`); Nana (roster 1 plus `looks/cast.shw:72-74`; the elder's SILVER hair and
WHITE highlight, `portrait_age.c:106-110`); the rest of the Mayor (roster 0); Fuzz (roster 77; the plushie seam and
WHITE tag, `portrait_head.c:515-520`, 643-651); Bloom (roster 111 plus `looks/cast.shw:104-107`; the dark eye
rings, `portrait_head.c:438-440`); Steamy (roster 2 plus `looks/cast.shw:111-113`; the pale throat,
`portrait_head.c:492`); Hattie (roster 71); Kevin (`looks/cast.shw:121-131`); Lulla (roster 36 plus
`looks/cast.shw:142-144`); Mascotty (roster 106 plus `looks/cast.shw:150-154`); the rest of Bonejangles (roster 5:
the casing, CHARTREUSE eye-lights, piano-key teeth, bolts and plate, `portrait_head.c:404-430`); Rivet (roster 13
plus `looks/cast.shw:163-165`); Clinker (753, a skeleton gate labourer); Grumbleguts (729, `grumbleguts_gfx.c`
exists); the Hellvile hand, the cloud lady, the crowned shadow, the young cherub, the young imp, Fluffy and the twelve
storybook children (`looks/cast.shw:170-184`, `storybook.shw:15-79`); `SPR_PUFF_DEMON` (46x39, 8 frames,
`spr_demons.c:1223`, `docs/ART.md:236`); the owner's lines (`OWNER_DECISIONS.md:17, 42, 60`); every height and
shoulder ratio but Grampy's; and the quoted acting notes (`VOICE_BIBLE.md:123, 131`; `PILOT_TREATMENT.md:190, 227,
229`; `GAG_BIBLE.md:602, 607, 1196`; `PILOT_BEATSHEET.md:672`; `cast.shw` notes). The rig's skin lines at
`648f1505` (`rig.c:1184-1216`) are as section 2 says.

### 7.4 Children

* **The show's children** are `pip`, `young_giggs` and `young_imp` (`age=child tags=KID`, `cast.shw:39,74,76`) and
  the twelve storybook children (`storybook.shw:42-79`). The bible treats every one as a child (sections 1, 3.3, 3.14,
  4.4).
* **The roster's 50 children and 20 teens** are children for casting in the bible (4.4). `vkids.py` gives exactly the
  bible's 27 passing children, ids and names; the 11 of `kset lulla_kids` are among them. Only 1 of the 20 teens
  passes (11 Freckles): now said in 4.4.
* **Households:** the five ready pairs are FAMILY lines in `core/data/roster/edges.txt` (21-22, 60-61, 64-66, 91-92,
  101-102), and every parent is an adult. Puffling's household also holds 206 Puff Jr, a child who fails the check
  (lipstick): now said.
* **Rivet's family** is four (`edges.txt:16-19`): 597 Bolt is a child (KID in the roster and in the series bible's
  Appendix B). The bible's kept-out list named only the three adults: Bolt is now named as a child.
* **No child among the 82 recurring people** and none in the five grown-up crowd sets.
* **No child in a suggestive or harmful picture.** Every mention of Pip, the young cherub, the young imp, the
  storybook children and Lulla's kids was read, with the crowd rules and the model-sheet pages (section 5 item 13
  forbids the states and prop weapons on the children's page). One risk was not written down and now is: the PS1's
  3D model always holds a toy gun and, with no town loaded, wears Pip's look (`ps1/src/model.c:8-10, 46`); the bible
  now says never to use those frames for Pip.

### 7.5 The recurring background people

* `vrecurring.py` checks all 82 rows: every id exists, sits on its stated side, is an adult or an elder, and matches
  the roster's name, species, elder mark, job, skin and every listed colour and part. Four rows left out a part that
  reads in a crowd, now added: 635 Blazeguard (the helmet's CHARCOAL, devil horns), 637 Towzer (devil horns, a full
  beard), 737 Spoilio (tiny bat wings), 797 Muzzle (tiny bat wings).
* The summary lines are right (Hillvile 19 species, 7 elders, 9 body types, 26 furs and skins; Hellvile 20, 5, 10,
  26 before the swap below; no hat more than four times; 22 and 10 already in the show's crowd sets). "7 of the 8
  human skin tones" was unclear: the seven humans wear 7 tones and the two cherubs the eighth (PEACH).
* **Two story characters were in the Hellvile list**: 502 Lady Smog (the Lock List: "her insert only",
  `docs/show/SERIES_OVERVIEW.md:263`; a rite later, `:204`, `:668`) and 555 Mr. Solemn (a guest with a clue in the
  Feast special, `SERIES_OVERVIEW.md:699`; `docs/show/PILOT_ROADMAP.md:281`). The selector missed them because
  they are not in Appendix B. They are swapped for 887 Loanie (a cacoblob) and 544 Seraphail (a human), which keep
  the species mix, appear in no show document, and pass every rule; the game draws them in
  `verify/recurring_hell_swaps.png`. Hellvile now has 25 furs and skins, and 9 of its 40 are in the show's sets.
  `gap/recurring.json`, `recurring.tsv`, `recurring_rows.md` and `gap/sheets/recurring_hell.png` were not
  regenerated and still show 502 and 555.
* **The show's crowd sets break the kept-out list today:** `giggle_adults` holds 53 Pirouette and 374 Dr. Hollow
  (`show/series/looks/crowds.shw:23-24`), `plaza_dawn` holds 53 (`:30`), `hellvile_silhouettes` holds 502 (`:55`).
  None of the five grown-up sets holds an elder, against the one-in-ten rule. All now said in the bible.

### 7.6 The port table, spot-checked (seven cells)

1. **PS1, 3D: "the hero only, in third-person combat".** `ps1/src/view3d.c:553-555` calls `model_player_draw` only
   for the player's sprite with `CAM_THIRD_PERSON` and the model overlay in; `ps1/src/model.c:1-15`. Right.
2. **PS1, fighter: "only when the 3D model is off".** Otherwise the same loop draws the billboard image
   (`view3d.c:556-557`). Right.
3. **Dreamcast, chibi: "doubled".** The 320x240 screen is drawn at 2x (`docs/DREAMCAST.md:14, 309`). Right.
4. **Hoof, chibi: "its only picture, two residents".** `sequel/slice/game.c:29-31, 180-196` builds two fixed looks
   (a foxkin and a bunnykin) and draws them only with `bodyspr_render`. Right.
5. **Teaser trailer, chibi: "its own chibi painter, older cast".** `trailer/tk_chibi.c:553-562`: the Mayor a cherub
   sheep, Nana a bunny, Pip a mouse. Right.
6. **Show engine, 3D: "in the spec, not built".** `show/tools/showtk/actors.py:26` maps `model3d` to the figure.
   Right.
7. **Show engine, bust "up to x3", figure "up to x2", chibi "crowds up to 256".** `docs/show/SHOW_ENGINE_SPEC.md`
   9.2 (line 897) and `show/engine/show_crowd.c:3`. Right (the engine itself clamps `px` to 1..4,
   `show_actor.c:135-136`; x3 and x2 are the spec's shot sizes).

Also right: the PS2 doubles each 320x240 pixel (`ps2/README.md:75-77`); the GBA draws chibis at x1 (the concert's
front row at x2, `gba/src/blit2.c:4`).

### 7.7 Canon

* **Sunny never speaks:** right (`cast.shw:27-29`, `voice=none`, `SILENT`; `VOICE_BIBLE.md:175`). The series gives
  Sunny three lines in all, the first in Season 2 (`SERIES_OVERVIEW.md:199`): now said in the bible's 3.1.
* **The pet only says "beep.":** right (`cast.shw:31`; `PILOT_BEATSHEET.md:891`). The bible gives it nothing else.
* **Mascotty never moves:** right: no breath, blink, idle clock or squash (`cast.shw:63-65`). Her one very slow wave
  is canon (`PILOT_BEATSHEET.md:312`, `SERIES_OVERVIEW.md:365`, `GAG_BIBLE.md:1196`) and the bible keeps it to
  that beat. Wrong and fixed: "She never takes the head off" (item 13 above).
* **Geography:** nothing contradicted it, but the bible did not state it. Now in 4.1: whenever the Wall is face-on,
  Hillvile (HaHaland) is screen left and Hellvile screen right (`GAG_BIBLE.md:1013`, `SERIES_OVERVIEW.md:166`,
  `docs/show/INTRO_REDO.md:202`).
* **The Lock List** (`SERIES_OVERVIEW.md:252-263`): the bible's 4.5 said to draw the far side in colour in the main
  title's second huggle pass and at "the climax, the end". Before 108 a Hellvile person other than Grumbleguts is
  hands, a voice or a silhouette only. Fixed.

### 7.8 What could not be verified

* The measured proportions (adult figure 2.3 heads, child 2.1, baby 1.9, chibi 1.8), the outline and shading numbers
  (18% and 68% dark edge pixels, `#181020`) and "what reads at small size": part 2's renders, not re-measured.
* The rig's 1.75 heads from its constants (`rig.c:546, 656, 722` at `648f1505`): not re-derived.
* Painter details not traced to a line: Fuzz's four thread holes and "two white teeth", Mascotty's "tallest ears".
* "The other side joins" (the planned second huggle pass) is in the project's task list, not in a committed document.
* The rig is still being edited (the working tree is past `1da7b464`); its line numbers here stay at `648f1505`.
* The bible's section 6 questions are owner decisions, not facts to check; their premises were checked (the hero
  preset, the pronouns, the Puff Demon's colours, the young cherub's base, the hat and the eyes).
* `gap/recurring.json` and the sheets were not regenerated after the swap (7.5).

### 7.9 What was changed

In `docs/show/CAST_MODELS.md`:

1. Status line: says the bible was checked and points here.
2. 2.2 notes: the PS1 3D model holds a toy gun and shows Pip's look in its engine test (never use those frames for
   Pip); a line on the game's hero presets (Sunny, Marvin; the co-op guests Ember, Rook, Wick).
3. 3.0: the height table's source; Grampy split from Lulla (shoulders 1.13, elder 0.94); Nana's elder 0.78; Pip's
   child-stage 0.64; Mascotty's head size shared with Pip.
4. 3.1 Sunny: tail BONE, not WHITE; the unsourced timing quote replaced by the beat sheet's words; "never speaks"
   now notes the series' three lines, the first in Season 2.
5. 3.3 Pip: eye size shared with Mascotty; "the floppiest" removed; Mr. Flops has no mouth; "gas masks", not
   "masks"; the firework line cites the beat sheet.
6. 3.5 Mayor: roster lines 25-36; beak TANGERINE and HONEY; fan RUST and CHOCOLATE with BONE tips; the rosette on
   the lapel; the stale show look's SILVER tufts and GRAPE band named.
7. 3.12 Mascotty: head size wording; the head comes off at the canon finale.
8. 3.13 Bonejangles: the crank (steel shaft, HONEY handle) instead of BRASS; lipstick CHERRY, blush pastel pink; the
   rib colours and bar counts of the game; the rig fix now recolours the bars.
9. 3.14 Grampy: also a background chibi in shot `a2_20`.
10. 4.1: screen geography (Hillvile left, Hellvile right).
11. 4.2: the Season 1 list cites `SERIES_OVERVIEW.md` Appendix B and adds the story roles (502, 555, 501); the crowd
    sets hold no elder today.
12. 4.3: four rows completed (635, 637, 737, 797); 502 Lady Smog and 555 Mr. Solemn swapped for 887 Loanie and
    544 Seraphail, with the reason and the new sheet; Hellvile 25 furs and skins, 9 in the show's sets; the Hillvile
    skin-tone line made clear; Rivet's family names its four, Bolt as a child; the crowd sets that break the
    kept-out list named.
13. 4.4: 1 of 20 teens passes the check; households cite `edges.txt`; Puff Jr stays out; the storybook imps named
    as the flashback's children.
14. 4.5: the Lock List (no Hellvile person in colour before 108, the main title included).

In this file:

1. Section 0: the Puff Demon's game colours (pink sprite, CHERRY show look).
2. 2.1 Sunny: the tail is BONE.
3. 2.5 Mayor: roster lines 25-36; the beak, the fan and the stale look's tufts and band; the rig's fan in "Wrong".
4. 2.12 Bonejangles: the crank, the rib paints and bar counts, CHERRY lipstick; the rib colours in "Wrong" and
   "Matches".
5. 2.15: `pet_draw` is in 11 scene files, not 12.
6. 3.1: 5 widths and 3 head sizes, not 6 and 4.
7. 3.2: 31 hair styles, 23 top cuts plus no top, the other 569 tops named in full, Hellvile top colours counted
   over those who wear a top, 19 accessory kinds; the bodies row's 5 widths.
8. Section 6: the rows for `recurring_hell.png`, `recurring.json` and `recurring.tsv` say they predate the swap.
9. Section 7 (this section), new.

New files, all in `verify/`: `vroster.py`, `vlooks.py`, `vrecurring.py`, `vkids.py`, `vheights.py`, `counts.c`
(and its binary), `census_v.json`, `heroes.tsv`, `recurring_hell_swaps.png`.
