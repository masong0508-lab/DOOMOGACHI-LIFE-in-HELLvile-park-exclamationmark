# Cast models: the show's character design bible

Status: first full version, 2026-12-02, then checked line by line against the sources the same day (the check and
its list of changes: `show/build/cast_models/04_gap.md` section 7). It answers the owner's request: "also improve
and diversify all of the crowd castings and improve the design of the protagonists (also try if you can to
represent what model there is for all ports and games whenever may that be)".

Evidence for every claim is in the cast models survey, `show/build/cast_models/`:
`01_look_model.md` (the game's model, the 1000 citizens, the show's cast data), `02_reference_renders.md` (the
game's own pictures, design notes), `03_ports.md` (each port and game), `04_gap.md` (the game against the pilot
rig). Pictures are under `show/build/cast_models/ref/` and `show/build/cast_models/gap/sheets/`.

Contents

1. The rule
2. What a model is, and where it lives
3. The cast, one by one
4. Crowd casting
5. What the rig must gain
6. Open questions for the owner

---

## 1. The rule

**The show draws the game's people.**

* Every named character is a game look. It is a roster citizen (`core/data/roster/`), or a look in
  `show/series/looks/*.shw` built from the game's own parts. A show look starts from the roster record and lists
  only what the show changes.
* Every crowd member is one of the game's 1000 citizens, named by roster id. Ids 0 to 499 live in Hillvile, the
  good side. Ids 500 to 999 live in Hellvile, behind the Wall.
* Nobody is invented for a crowd. No random looks, no colour-swapped animals.
* The game's palette is the show's palette: 32 paints, 8 skin tones and 15 ramps (`core/src/palette.c`). Colours
  in this file are those palette names.
* "Improved for the show" means clearer, more appealing and more specific at 240x160. It never means a different
  species, a different colour scheme or a different age.
* The hard rules come first. A child stays a child and a teen stays a teen: Pip, the young cherub, the young imp,
  the storybook children, and every citizen whose life stage is child or teen. A minor is never in anything
  suggestive. A child is never harmed on screen and never shown possessed, soul-lost, dead or as a ghost. Nothing
  sexual, for anyone.

How to name people in a shot:

* A named character by its cast id: `sunny`, `pip`, `mayor` (`show/series/cast.shw`).
* A crowd member by roster id and name: `roster:29 Bluebell`.
* A crowd by a set of ids (a `kset` in `show/series/looks/crowds.shw`), never by a seed.

## 2. What a model is, and where it lives

### 2.1 A model in one page

A game character is one look record (`DoomoLook`, 48 bytes, `core/include/doomo/resident.h:20-69`) plus a life
stage. These are its parts.

| group | fields | how many |
|---|---|---|
| species | the creature: human, imp, cherub, ghoul, skeleton, slime, hellhound, cacoblob, batling, robot, plushie, ghost, mummy, mothkin, frogling, bunnykin, catfolk, foxkin, bearkin, pupkin, mousekin, sheepkin, raccoonkin, owlkin, turkey, animatronic | 26 |
| life stage | baby, toddler, child, teen, adult, elder. The game reshapes the same look for each stage: a child gets a bigger head, bigger eyes, a small nose and mouth and blush; an elder gets silver hair and stands one step shorter | 6 |
| body | a body type (average, round, lanky, stocky, tiny, hunched, buff, noodle, pear, top-heavy, and 6 creator-only), plus height, build and head size from 0 to 15 | 16 types |
| colours | skin or fur, hair, hair highlight, eyes, horns, marking, top, print, bottom, shoes, hat, accessory. Each names a paint; skin may name a natural tone (porcelain to ebony) | 32 paints, 8 tones |
| face | eye style, size, gap, height, tilt and count (1 to 3); brows; nose; mouth; fangs; cheeks (blush, freckles, dimples, sparkles and others) | 48 eye styles, 32 mouths |
| hair | style, colour, highlight; facial hair (never on a minor) | 64 styles |
| outfit | top and its print, bottom, shoes; an outer layer and legwear in the newer fields | 49 tops, 12 bottoms, 12 shoes |
| headwear and accessory | one hat, one accessory (glasses, bow tie, scarf, mask, rosary, teddy ...) | 36 hats, 22 accessories |
| extras | ears, horns, tail, wings, halo, markings, an aura of particles | 32 ears, 26 horns, 32 tails, 24 wings |

What is not a look:

* **Statuses.** Possessed, soul-lost, dead and ghost are states drawn over any look. They never apply to a child.
* **The pet.** It is LCD art on its own screen and a fixed pink plush sprite in the world (section 3.2).
* **The demons and bosses.** They are hand-made sprites (the Puff Demon), or have their own painters
  (Grumbleguts).

The game draws one look four ways, with the same pixels on every console:

| picture | size | used for |
|---|---|---|
| bust | 48x56 | dialogue; the face is largest here, so read the eyes and expressions in the bust |
| figure | 48x80 | the creator, the title, cut scenes. The fullest statement of a design: every field shows at once |
| chibi | 16x24, 4 directions x 4 walk frames | the overworld and crowds |
| fighter | 32x48, 5 views | third-person combat |

Proportions to keep (measured on the game's own pictures):

* An adult figure is 2.3 heads tall, a child 2.1, a baby 1.9. A chibi is 1.8.
* Heads are nearly the same size for everyone. Bodies change. In the named cast every head is within 10% of
  Sunny's, while Pip's body is 0.6 of Sunny's and Dr. Bloom's is 1.35.
* The head is wider than the body. Legs are short.
* Eyes carry the face: big coloured irises with two white highlights. The iris colour is part of who a character is.
* Outlines are coloured: each part is outlined in its own deep shade, lighter at the top left. Pure black is rare.
* Shading is soft, 3 to 4 hue-shifted tones per part, lit from the top left. Metal, slime and the animatronic are
  glossy; knits and plush are soft.

What reads at small size (a crowd): the head-top shape (ears, hat, hair, horns), the top's colour and cut, the fur
colour, and big face pieces (glasses, masks, beards). Prints, jewellery and small marks need a close-up.

### 2.2 Where the model lives, on each platform and in each game

Every console and the sequel draw people with the same core painters from the same record. "A look made on the GBA
shows the same on the PS1, and the other way round" (`docs/CREATOR.md:866`). The table is the short form of
`show/build/cast_models/03_ports.md` section 10.

| picture | GBA | PS1 | Dreamcast | PS2 Deluxe | Hoof (sequel) | teaser trailer | show engine | pilot proof |
|---|---|---|---|---|---|---|---|---|
| chibi | yes, 16x24 at x1 | yes | yes, doubled | yes, doubled | yes: its only picture, two residents | its own chibi painter, older cast | yes, crowds up to 256 | the rig, any size |
| bust | yes | yes | yes | yes | no | no | yes, up to x3 | no (close-ups of the rig) |
| figure | yes | yes | yes | yes | no | no | yes, up to x2 | the rig's normal view |
| fighter | yes | only when the 3D model is off | yes | yes | no | no | yes | no |
| 3D | no | the hero only, in third-person combat | no | planned, not built | no | no | in the spec, not built | no |

Notes for designers:

* **The PS1's 3D model** reads the look's colours, hair cap, ears, horns, halo, tail and wings. It drops hats,
  accessories, markings, patterns, beards, species heads and expressions. It is the poorest picture of a design:
  never take a design from it. It always holds a toy gun, and with no town loaded (the engine test) it shows Pip's
  look (`ps1/src/model.c:46`): never use those frames for Pip, who is never armed.
* **The game's heroes** are seed-made presets (`core/src/hero.c`): Sunny, a SILVER bunnykin in a TANGERINE dress
  (she), and Marvin, a MINT foxkin (he); the co-op guests are Ember, Rook and Wick. Only Sunny is in the show, with
  the show's own look (section 3.1).
* **The sequel "Hoof"** draws two fixed residents as chibis (Riley, a foxkin; Jules, a bunnykin). Its art style is
  still open.
* **The teaser trailer** has its own chibi painter and an older cast (the Mayor a cherub sheep, Nana a bunny, Pip a
  mouse). It is not canon for the show.
* **The show engine** links the game's painters. Its Mayor look is stale (section 3.5).
* **The pilot proof** (`pilot_proof/`) has its own jointed plush rig. It shares no data with the game yet. Section 5
  says what it needs.

---

## 3. The cast, one by one

### 3.0 Rules for every character

* **Start from the game look.** The colours, species, body type, hat and accessory come from the look. The rig
  makes them clearer; it does not replace them.
* **Heads stay, bodies change.** Draw every head of the named cast at about the same size. Show age, build and
  height with the body. A child has an adult-size head on a small body.
* **Proportion targets for the rig:** adults about 2.1 heads tall, elders 2.0 with a slight stoop, children 1.8, the
  pet and Mascotty their own (sections 3.2 and 3.12). Today every rig character is 1.75 (section 6, question 3).
* **Eye colour shows** wherever an eye is 2 pixels or bigger. The iris colour is the game's.
* **Outline in the part's own dark shade.** Keep the near-black ink only for far drawings and small dark details.
* **One identifier per character.** It is the shape that tells you who it is in a wide shot. No crowd member in
  the same shot wears it: no LAVENDER top hat near the Mayor, no TANGERINE cap near Pip, no chef hat near Nana.
* **The silhouette test.** Fill each named character with solid black at 30 pixels tall. It must still be
  recognisable. Every identifier below passes it.
* **Three sizes in the 240x160 frame.** Far (about 20 to 30 pixels tall): head-top shape, top colour, fur colour.
  Medium (40 to 70 pixels): the face, eye colour, the outfit's cut. Close (a head of 60 pixels or more): stitches,
  freckles, prints, the rosary's beads.

Heights in the game, from the looks' own body type and sliders (Sunny = 1.00; "body" is legs and torso, the head is
almost the same for all; the figure formulas of `core/src/portrait_body.c` `pb_layout()`, at the saved sliders; the
game's elder and child stages change them as the notes say, `core/src/portrait_age.c:73-119`):

| character | body type | body | shoulders | note |
|---|---|--:|--:|---|
| Dr. Bloom | lanky | 1.35 | 0.80 | the tallest body in the cast |
| Mayor Giggs | lanky | 1.32 | 0.80 | plus a long neck and a tall top hat: the tallest shape in town |
| Hattie Haha | average | 1.04 | 0.97 | a smaller head (size 10) on a taller body |
| Kevin | average | 1.02 | 1.03 | the most ordinary shape |
| Sunny | average | 1.00 | 1.00 | the reference |
| Miss Lulla | average | 0.96 | 1.10 | |
| Grampy Bean | average | 0.96 | 1.13 | an elder: the game draws him one step shorter (0.94) |
| Bonejangles | average | 0.94 | 0.90 | |
| Steamy | stocky | 0.86 | 1.24 | short legs, broad |
| Mascotty | round | 0.86 | 1.26 | head size 15, the top of the slider (Pip's is 15 too), and the tallest ears |
| Father Fuzz | round | 0.84 | 1.29 | |
| Nana Puddin | round | 0.80 | 1.26 | an elder: the game draws her one step shorter (0.78) |
| Rivet | stocky | 0.76 | 1.34 | |
| Pip | tiny | 0.61 | 0.82 | a child: the head is 1.04 of Sunny's. The game's child stage draws Pip at height 3, not the saved 1: body 0.64 |

### 3.1 Sunny, the lead

**Game look.** `look:sunny` (`show/series/looks/cast.shw:22-32`): a young adult bunnykin, silent. The game's hero
preset Sunny is a different, seed-made design (section 6, question 1).

* **Silhouette:** two tall upright bunny ears, a messy HONEY fringe between them, a hood at the back of the neck, a
  plain average body. The plainest shape in the cast, on purpose: Sunny is the one who notices.
* **Proportions:** average body, height 8; the reference for everyone else. Ears one head tall.
* **Colours:** fur HONEY, muzzle patch BONE, inner ears from the pastel pink ramp, tail BONE (the game draws a
  bunny tail in the second fur colour when the look has a fur marking, `core/src/portrait_body.c:1337-1338`). Eyes
  TEAL. Hoodie MINT with a WHITE drawstring pair. Pants NAVY. Sneakers WHITE.
* **Eyes and mouth:** round eyes with a TEAL iris and two highlights; thin brows; a black button nose; a closed
  flat mouth at rest; blush.
* **Outfit:** the MINT travel hoodie, hood down; NAVY pants; WHITE sneakers.
* **Identifier:** the MINT hoodie on HONEY fur. The packed suitcase is the prop.
* **Pose and motion:** stands perfectly still, ears up, paws at the sides, suitcase in one paw. Acts with ears,
  eyes, posture and timing. Plush squash up to 34%; the ears lag the head by 2 frames. At the freeze: "Sunny opens
  their mouth. Nothing comes. ... Sunny closes it." (`docs/show/PILOT_BEATSHEET.md:622`; shot `a4s05`).

**Never change.** HONEY fur, the MINT hoodie, TEAL eyes. Sunny never speaks (the series gives Sunny three lines in
all, the first in Season 2: `docs/show/SERIES_OVERVIEW.md:199`) and is never seen hurt. Sunny's silence
is never a yes. No costume cue that would settle the pronoun question (section 6, question 2).

**Fix in the rig** (`sk_sunny` in `pilot_proof/rig.c`): fur BONE to HONEY; the SKY lapelled jacket to a MINT
hoodie (hood, pocket, drawstrings); iris to TEAL (it was SKY, and COBALT since the rig commit `1da7b464`), shown
at medium size; add the BONE muzzle; NAVY pants and
WHITE sneakers (legs need their own colour); the fur tuft becomes a HONEY fringe of three or four locks. Retire
`cast.c`'s `sunny_draw` (a fourth design, still in 26 scene files) as scenes move to the rig.

### 3.2 The pet

**Game model.** The pet is not a look. On its screen it is 32x32 LCD art: form 0 Mochiblob (a drop with dot eyes, a
smile and blush) after the hatch, form 12 Impkin (small horns, a grin, a devil tail) by morning
(`core/src/pet_gfx.c:33-54`; `show/series/cast.shw:31`). In the world it is `SPR_PET`, a pink cat-eared plush
(`core/art/spr_items.c:508`). The show's `look:pet` is a BUBBLEGUM slime.

* **Silhouette:** a round mochi drop, a little wider than tall, on two stubby feet. On day 2, two horn nubs.
* **Proportions:** its own: one round body, no neck. About 0.6 of Sunny's height, so it sits on a shoulder or a
  window sill.
* **Colours:** body BUBBLEGUM, belly a lighter BUBBLEGUM; cheeks ROSE; horn nubs CHERRY; shell cap BONE (101 only).
* **Eyes and mouth:** two JET dot eyes with one highlight each: the LCD face. A small smile; a round "beep" mouth; a
  far-too-wide chomp.
* **Identifier:** the round pink drop with LCD dot eyes; then the horn nubs.
* **Pose and motion:** curls up in half an eggshell on the sill, facing the Wall. Plush body, 34% squash; the horns
  stay rigid (hell); the LCD face never squashes. Says only "beep" (the raw GBA beep).

**Never change.** The pet is never harmed. Its name is never said or shown. Half plush, half brimstone: the body
squashes, the horns and face do not.

**Fix in the rig** (`rig_pet_draw` in `pilot_proof/rig.c`): body MINT to BUBBLEGUM (the show look and `SPR_PET` agree on
pink, and a MINT pet merges with Sunny's MINT hoodie); keep the face undistorted when the body squashes; keep the
shell cap as a hatchling prop for episode 101; add Impkin's small devil tail with the horns (section 6, question 4).

### 3.3 Pip and Mr. Flops (a child)

**Game look.** `look:pip` = roster 42 (child, KID) with the show's patrol cap (`show/series/looks/cast.shw:81`).

* **Silhouette:** a TANGERINE cap with a wide peak between two tall WHITE ears with BUBBLEGUM tips; a big head on a
  tiny body; Mr. Flops under one arm.
* **Proportions:** a child: about 1.8 heads tall. The head is as big as Sunny's; the body is 0.6 of Sunny's. Age
  reads from that shape, not from size alone.
* **Colours:** fur WHITE, ear tips BUBBLEGUM. Eyes SKY, size 14 (the biggest in the cast with Mascotty's costume
  eyes, also 14). Freckles and blush.
  Overalls TANGERINE (the hi-vis patrol bib), cap TANGERINE, sneakers LEMON.
* **Eyes and mouth:** anime eyes with a SKY iris and two big highlights; worried brows; a button nose; a pout at rest.
* **Outfit:** TANGERINE overalls with the patrol badge on the bib; the cap; LEMON sneakers.
* **Identifier:** the TANGERINE patrol cap.
* **Mr. Flops:** a WHITE toy bunny, one ear up and one folded down, a BUBBLEGUM nose and inner ear, two JET dot eyes,
  no mouth (`show/art/gen/props.py:399-420`). Pip carries him; he is never an accessory part.
* **Pose and motion:** Mr. Flops held tight with both arms, chin up, brave. Plush squash 34% (the top of the cast's
  plush range, as for Sunny, Fuzz and Hattie), ears lag 2 frames, Mr. Flops 3. At the firework Pip stands three steps
  back, then one more for Mr. Flops (`docs/show/PILOT_BEATSHEET.md:672`).

**Never change.** Pip is a child in every scene. Friendship and courage only. Never in reach of the possessed,
never armed, never in an innuendo or gore scene (the filter stays on). No adult parts: no makeup, no adult tops,
heels, chains or gas masks (the show's `kid_problems()` list, `show/tools/showtk/art/cast/lookdata.py:640-673`).
Pronoun: they.

**Fix in the rig** (`sk_pip` in `pilot_proof/rig.c`): outfit SKY to TANGERINE overalls; add the cap; the LEMON sash goes, and
its gold badge moves onto the bib; Mr. Flops pink to WHITE with a pink nose; child proportions (an adult-size head
on a 0.6 body) instead of a whole skin scaled to 0.55; show the SKY iris and freckles.

### 3.4 Nana Puddin

**Game look.** `look:nana` = roster 1, the head baker, an ELDER, with the show's apron dress (`TOP_MAID`).

* **Silhouette:** a tall puffed WHITE chef hat over a round wool head; sheep ears out to the sides; a round body; a
  long skirt to the ankles.
* **Proportions:** round body, short (0.80 of Sunny's body); an elder, so she stands one step shorter with a slight
  forward lean.
* **Colours:** wool WHITE, muzzle BONE, curls silver-WHITE (the game turns an elder's hair SILVER with a WHITE
  highlight). Glasses CHOCOLATE round frames. Eyes CHOCOLATE. Top PEACH with WHITE polka dots and a WHITE apron.
  Long skirt CARAMEL. Slippers ROSE. Chef hat WHITE.
* **Eyes and mouth:** closed happy-arc eyes behind round glasses: she is always smiling; dot brows; a button nose; a
  wide smile; dimples; blush.
* **Outfit:** the PEACH polka apron dress, the CARAMEL long skirt, ROSE slippers.
* **Identifier:** the chef hat, with the round glasses.
* **Pose and motion:** wipes her paws on her apron; flour puffs off her. The one silent look at the Mayor, exactly
  eight frames. Wool: 30% squash, recovering slowly over 3 frames.

**Never change.** An elder. The chef hat and the glasses. No horns.

**Fix in the rig** (`sk_nana` in `pilot_proof/rig.c`): add the chef hat; remove the horns (`RX_HORNS`: roster 1 has none); the
LAVENDER knit cardigan becomes the PEACH polka top; add the long CARAMEL skirt and ROSE slippers; glasses frames
CHOCOLATE; happy-arc eyes at rest; elder proportions and silver-white curls. Retire `cast.c`'s `nana_draw`.

### 3.5 Mayor Giggs

**Game look.** Roster 0, a turkey (`core/data/roster/hillvile_000.txt:25-36`). The owner made the turkey canon in
the game too (`docs/design/held/OWNER_DECISIONS.md:17`). The show's own `look:mayor` is stale: it is an owlkin with
a "turkey signature" that the game draws as a bearded owl, and it keeps older SILVER tufts and a GRAPE band
(`show/series/looks/cast.shw:56-67`). Use roster 0.

* **Silhouette:** a tall, crooked LAVENDER top hat on a long bare neck; WHITE feather tufts out at both sides; a
  feather fan behind; long legs on clawed feet. The tallest shape in town.
* **Proportions:** lanky (body 1.32 of Sunny's), narrow shoulders, a long neck.
* **Colours:** bare head and neck SKIN_PEACH; snood and wattle CHERRY; beak TANGERINE above and HONEY below; eyes SKY;
  tufts WHITE. Top hat LAVENDER with a MAGENTA band. Suit TEAL with lapels and tails; bow tie MAGENTA; pants CHARCOAL;
  feet TANGERINE. Fan feathers RUST and CHOCOLATE with BONE tips (`core/src/portrait_turkey.c:170-172`, 428-429; the
  rig's fan adds CARAMEL).
* **Eyes and mouth:** bulging round eyes with small pupils and a SKY iris; a goofy beak grin.
* **Outfit:** the TEAL tail coat, the MAGENTA bow tie; the JUDGE rosette on his lapel and the clipboard are props
  (`show/series/looks/cast.shw:43`).
* **Identifier:** the crooked LAVENDER top hat.
* **Pose and motion:** chest out, one arm up for a speech, clipboard to his chest; "Hee. Hee."; theatrical panic.
  The wattle, snood, tufts and fan wobble on their own clock; the hat lags 2 frames on takes; a freeze stops them.
  Plush 22%.

**Never change.** A turkey. The top hat and the bow tie. No wings and no halo (`show/series/cast.shw:36`).

**Fix in the rig** (`pilot_proof/mayor.c`): almost nothing. It is the best match in the pilot. Show the SKY iris;
drop the wing flutter from any shot. For the show data: point `look:mayor` at `roster:0` (part 1, row D4).

### 3.6 Father Fuzz

**Game look.** `look:fuzz` = roster 77, a plushie bear priest of St. Cuddles.

* **Silhouette:** round plush bear ears; a round body in a JET robe to the floor; a gold cross on a rosary.
* **Proportions:** round body (0.84 of Sunny's), broad.
* **Colours:** plush CARAMEL with a PEACH patch, a seam down the face and a WHITE tag. Eyes JET buttons; brows thick
  (dark CARAMEL). Priest top and robe JET, WHITE collar. Sandals CHOCOLATE. Rosary and cross LEMON. Sparkles round
  him now and then.
* **Eyes and mouth:** two JET button eyes, each with a WHITE glint (and four thread holes in a close-up); a stitched
  mouth that reads as two white teeth.
* **Identifier:** the button eyes and the rosary.
* **Pose and motion:** arms wide: "THE POWER OF CUDDLES COMPELS YOU!", with no wink. Plush 34%; a hug squashes the one
  hugged, not Fuzz.

**Never change.** A plushie (seams, buttons, a tag). His rite is a hymn, holy water and a name, shown with affection
and never mocked.

**Fix in the rig** (`sk_fuzz` in `pilot_proof/rig.c`): use the plush kind, not the bear; robe CHARCOAL to JET (with JET-light
folds so it reads against the outline); button eyes on both sides; add the PEACH patch, the face seam and the
rosary; the satchel goes.

### 3.7 Dr. Bloom

**Game look.** `look:bloom` = roster 111, a ghoul doctor, in the show's LAVENDER scrubs.

* **Silhouette:** tall and thin; long elf ears pointing out sideways; a ROSE bob with two small WHITE spiral horns
  standing up through it.
* **Proportions:** lanky: the tallest body in the cast (1.35 of Sunny's), narrow shoulders (0.80), an oval head.
* **Colours:** skin MINT, darker MINT rings under the eyes, ROSE stitches on one cheek. Hair ROSE with a WHITE
  streak. Horns WHITE. Eyes ROSE. Glasses TEAL. Scrubs LAVENDER, top and pants. Clogs MINT.
* **Eyes and mouth:** droopy, calm, tired eyes; thin brows; a dot nose; a small dry smile with one fang.
* **Identifier:** the TEAL glasses under the horned ROSE bob.
* **Pose and motion:** a clipboard or her hands in her scrub pockets; head a little tilted; slow blinks. Plush 30%;
  never hurried. "Cold hands and a dry wit."

**Never change.** A MINT ghoul, lanky, the horns, the glasses, the LAVENDER scrubs.

**Fix in the rig** (`sk_bloom` in `pilot_proof/rig.c`): scrubs BUBBLEGUM to LAVENDER; the GRAPE bun becomes a ROSE bob with a
WHITE streak; add the elf ears, the spiral horns and the TEAL glasses; a lanky body; iris ROSE. The stethoscope can
stay as a prop.

### 3.8 Steamy

**Game look.** `look:steamy` = roster 2, the frogling bath-house keeper, with a bucket hat. She/her.

* **Silhouette:** a LEMON bucket hat sitting between two frog eye bumps; a stocky body; a lizard tail behind.
* **Proportions:** stocky: short legs, broad (shoulders 1.24 of Sunny's).
* **Colours:** skin TEAL with darker TEAL spots and a pale throat; eyes JET; hat LEMON; apron dress SKY with a WHITE
  apron; sandals SKY. Bubbles (the steam) float round her.
* **Eyes and mouth:** anime eyes, arched brows, a wide frog smile, blush.
* **Identifier:** the LEMON bucket hat.
* **Pose and motion:** a rubber duck in each hand; "knows every duck by name, except one". Jelly squash, 30%, on
  every move.

**Never change.** A TEAL frogling; she/her; the bucket hat.

**Fix in the rig** (`sk_steamy` in `pilot_proof/rig.c`): skin LIME to TEAL; outfit CYAN to a SKY apron dress; the folded towel
becomes the LEMON bucket hat (a towel may hang over a shoulder as a prop); add the lizard tail and the bubbles; fix
the source comment that says "his".

### 3.9 Hattie Haha

**Game look.** `look:hattie` = roster 71, the plushie comedian.

* **Silhouette:** a CHERRY beret tipped to one side on a round-eared plush bear; a smaller head on a taller body.
* **Proportions:** average body, a little taller than Sunny (1.04), head size 10.
* **Colours:** plush SKY with CHERRY stitches, freckles and blush. Two TEAL button eyes. Suit SKY with WHITE
  stripes. Pants CHERRY. Sneakers CHERRY. Beret CHERRY.
* **Eyes and mouth:** button eyes; a stitched mouth, wide enough to flap for her lines.
* **Identifier:** the CHERRY beret.
* **Pose and motion:** on a crate in her tent, one paw out, leaning in for the punchline; a comic's double take and
  a held beat. Plush 34%.

**Never change.** A SKY plushie with a CHERRY beret.

**Fix in the rig** (`sk_hattie` in `pilot_proof/rig.c`): fur ROSE to SKY; outfit GRAPE to a SKY striped suit with CHERRY
pants; accent LEMON to CHERRY; two TEAL button eyes, not one; add the beret.

### 3.10 Kevin

**Game look.** `look:kevin` (`show/series/looks/cast.shw:121-131`): a human, the three-eyed face painter. The owner:
"the NPC Kevin, three-eyed face painter, stays as is" (`OWNER_DECISIONS.md:42`).

* **Silhouette:** a bald round head with normal ears; a third eye in the forehead; painter's overalls.
* **Proportions:** average: the most ordinary shape in the cast, with one odd thing.
* **Colours:** skin SKIN_TAN; stubble a darker TAN; three FOREST eyes; overalls SKY with ROSE polka spatter; pants
  NAVY; sneakers WHITE.
* **Eyes and mouth:** three round eyes; flat brows; a flat mouth. Only the third eye blinks.
* **Identifier:** the third eye. Nothing may cover the forehead: no hat, no hair line, no ears in front of it.
* **Pose and motion:** stands square, brush in hand, a small flat wave. Plush 30%. "Flat and friendly."

**Never change.** A human. Three FOREST eyes. Bald, with stubble.

**Fix in the rig** (`sk_kevin` in `pilot_proof/rig.c`): a human kind (no muzzle, normal ears, a dot nose); SKIN_TAN; stubble;
SKY polka overalls and NAVY pants; keep the third-eye blink.

### 3.11 Miss Lulla

**Game look.** `look:lulla` = roster 36, the daycare sheepkin.

* **Silhouette:** a big round cap of HONEY curls on white wool, sheep ears out to the sides, a teddy in her arms.
* **Colours:** wool WHITE; hair HONEY; eyes GRAPE; sweater LEMON; pants SKY; sneakers WHITE; fur socks BONE; the teddy
  SKY.
* **Eyes and mouth:** heavy-lidded sleepy eyes, raised brows, a soft closed smile.
* **Identifier:** the HONEY curls with the SKY teddy.
* **Pose and motion:** a slow sway, as if a baby sleeps on her shoulder. Wool, 30%. She can nap any baby in under a
  minute.

**Never change.** Her daycare children stay in the background and stay children.

**Fix in the rig:** a new `sk_lulla` on the sheep kind (HONEY hair cap, sleepy lids, LEMON sweater, SKY pants, the
teddy as a prop).

### 3.12 Mascotty

**Game look.** `look:mascotty` = roster 106 wearing the town's mascot costume head.

* **Silhouette:** a huge head (size 15, the top of the slider; only Pip matches it in the cast) with very tall PEACH
  ears, on a round body.
* **Proportions:** her own: the head is a costume, so the body below is a normal round adult's.
* **Colours:** costume PEACH; eyes COBALT (wide, felt); nose a big black button; cheek hearts LEMON; freckles;
  overalls ROSE with WHITE stripes; clogs WHITE.
* **Eyes and mouth:** wide staring felt eyes with one fixed highlight; no brows; a stitched smile.
* **Identifier:** the giant PEACH head with LEMON cheek hearts.
* **Pose and motion:** perfectly still in a crowd that bobs. No breath, no blink, no idle clock, no squash. She waves
  very slowly (6-frame phases), only to someone who stood still. Lit by a cool light from nowhere. At most one
  Mascotty beat per act.

**Never change.** The head stays on until the canon finale beat at the end of season 3, where it comes off
(`docs/show/PILOT_TREATMENT.md:230`, `docs/show/SERIES_OVERVIEW.md:668`). She is a mystery, never a threat to a
child.

**Fix in the rig** (`sk_mascotty` in `pilot_proof/rig.c`): WHITE plastic to a PEACH plush costume (soft shading, one seam);
SKY suit to ROSE striped overalls; black eyes to COBALT felt eyes; add the cheek hearts and the button nose; keep
the zip and the stillness.

### 3.13 Bonejangles

**Game look.** Roster 5, an animatronic (`hillvile_000.txt:134-138`): "a possessed animatronic skeleton built as a
tribute to a death-obsessed artist. Silver skull casing on a steel frame, hinged jaw, eye-lights, a wind-up crank,
and the ribcage is a six-bar xylophone." The owner made this canon (`OWNER_DECISIONS.md:17`). The prose that calls
him a skeleton is older.

* **Silhouette:** a SILVER skull head with a wind-up crank on one side (a steel shaft and a HONEY handle,
  `core/src/portrait_head.c:593-603`); a bare ribcage of xylophone bars (six in the canon text); a bow tie; pants and
  boots.
* **Proportions:** average body, a little shorter than Sunny (0.94).
* **Colours:** skull casing SILVER with steel bolts and a riveted forehead plate; eye-lights CHARTREUSE in hollow
  sockets; piano-key teeth (`portrait_head.c:404-406`); lipstick CHERRY (`portrait_head.c:1650-1651`), blush from the
  pastel pink ramp, a beauty mark, sparkles. Ribs, from the top, in the game's six paints: CHERRY, TANGERINE, LEMON,
  LIME, SKY, GRAPE (`core/src/portrait_body.c:1081-1100`; the game draws five bars in the figure, CHERRY to SKY, four
  in the bust and three in the chibi). Bow tie ROSE. Pants HONEY. Boots WHITE.
* **Eyes and mouth:** small CHARTREUSE lights in dark sockets; a hinged jaw that clacks.
* **Identifier:** the crank on the skull; the rib xylophone.
* **Pose and motion:** mallets up, playing his own ribs: "Clack clack!". Hardware squash, 18%; the ribs clack on
  impact. Possessed: stillness, red sockets, a doubled voice, 0% squash, a twitch; the ribs glow purple.

**Never change.** Possession is a state, never a different look. The host always comes home whole.

**Fix in the rig** (`bones_draw`, `pilot_proof/cast.c:104`): keep the rib mechanics, but colour the bars in the
game's paints (the rig's ROSE, TANGERINE, LEMON, MINT, SKY, LAVENDER become CHERRY, TANGERINE, LEMON, LIME, SKY,
GRAPE); BONE to SILVER plating with gloss; add the crank, the bolts, the jaw hinge and the CHARTREUSE eye-lights;
remove the band top hat (not in the game); bow tie CHERRY to ROSE; add HONEY pants and WHITE boots; restyle him to
the cast's outline and shading.

### 3.14 The rest of episode 101

| who | game model | design for the show | never change |
|---|---|---|---|
| Grampy Bean (`grampy`) | roster 88, a human ELDER | UMBER skin, a bald dome, ONE droopy CARAMEL eye, a SILVER full beard, a FOREST sweater vest with HONEY plaid, a BONE bow tie, BONE pants and slippers. The main-title pop-in, and a background chibi in the stampede shot `a2_20` (`show/ep101/shots/a2.shw:250`); no lines in 101 | one eye; the beard; an elder |
| Rivet (`rivet`, masked) | roster 13 with a welding helmet and gas mask | TANGERINE imp skin, a CHARCOAL welding helmet over a CHARCOAL gas mask, NAVY overalls, CHARCOAL combat boots, a devil tail, nub horns, sparks | her face is never shown before episode 108 |
| Clinker (`clinker`) | roster 753, a skeleton gate labourer | heard, never seen in 101; on screen only "it" or "something" | not drawn in 101 |
| GURGLE (`gurgle`) | a voice | Grumbleguts' belly, heard through the sealed gate; caption box only | not drawn |
| Grumbleguts (`grumbleguts`) | roster 729 and his own painter (`core/src/grumbleguts_gfx.c`) | not seen in 101: a big round rear silhouette pressing the gate's shut grille, bouncing once in the main title. From 102, the game's own figure | no innuendo in 101; with a child in the scene he is only the grumpy uncle |
| The Puff Demon (`puff_demon`, `big_puff`) | the game's sprite `SPR_PUFF_DEMON` (46x39, 8 frames) | a floating pink caco (the pastel pink ramp, as the game's sprite draws it) with ONE half-lidded LIME eye, a toothy grin, small horns and fluttering bat wings. Hugged, it puffs into hearts and stuffing (the filter) | one eye; hugged, never gored |
| The Hellvile hand (`hellvile_hand`) | a CHARCOAL imp | a sooty CHARCOAL imp arm in a RUST sweater cuff, lighting a fuse; hand only | no face in 101 |
| The young cherub (`young_giggs`), a child | built on roster 0, so a turkey child | crayon register; seen from behind: WHITE wild tufts, a SKY t-shirt, NAVY shorts, a small feather fan | a child; no face; section 6, question 6 |
| The young imp (`young_imp`), a child | a CHERRY imp child | crayon register; two small CHERRY hands with nub horns above, setting down two bowls | a child; no face |
| The storybook children (`sb_bunny_1..6`, `sb_imp_1..6`) | twelve child looks (`show/series/looks/storybook.shw:42-79`) | crayon register; the bridge crowds of the flashback | children: the crowd rules of section 4.4 |
| Fluffy (`fluffy`) | a WHITE slime | a crayon cloud on a string with two dot eyes; heart eyes when the fireworks go up | crayon only |
| The cloud lady, the crowned shadow | a LAVENDER ghost; a GRAPE cacoblob with a LEMON crown and GRAPE cloak | sepia silhouettes in Fuzz's insert: the outline and glowing eyes count | silhouettes only |

---

## 4. Crowd casting

The town has 1000 people. The show uses them. Today the pilot does not: its title crowd is four animals in pastels
(11 bears, 11 bunnies, 10 cats, 8 frogs of 40), its far side is two black shapes, and its episode scenes use an
older crowd with two ear shapes. The roster holds 26 species, four life stages, ten body types and 629 jobs.
Picture: `show/build/cast_models/gap/sheets/crowd_today_vs_roster.png`.

### 4.1 How a shot picks its crowd

1. **The side of the Wall.** Hillvile crowds come from ids 0 to 499, Hellvile crowds from 500 to 999. The two sides
   mix only when the story brings them together. In any shot that shows the Wall face-on, Hillvile is screen left and
   Hellvile screen right (`docs/show/GAG_BIBLE.md:1013`, `docs/show/SERIES_OVERVIEW.md:166`).
2. **The place.** Start from the place's pool: the roster's archetype groups (the `archetype` field of
   `show/build/cast_models/roster.json`; 193 groups). Examples:
   * the bake tent: bakery, cafe, candy, grannies, judges;
   * Hattie's tent: comedians, theatre, circus, puppeteers;
   * the fair: carnival, circus, magicians, balloonists, kites, gamers, influencers;
   * the bandstand: orchestra, choir, buskers, idols;
   * the plaza at dawn: lamplighters, florist, cafe, mail;
   * the Hillvile side of the Wall: wallwatch, crossing, knights, rangers;
   * Hellvile: gate_laborers, gate_guards, cafe_inferno, burnt_bakers, caco_bookies, doom_band, bat_couriers,
     hex_witches, crypt_grannies.
3. **The job and the time of day.** Work outfits stand near the work: chef hats at the food stalls, lab coats by
   the doctor's tent. Daytime holds families and workers. Dusk holds the festival crowd and the lamplighters. Night
   holds the NIGHT_OWL citizens (121) and the far side. The morning after holds the early workers: bakers, mail,
   crossing guards.
4. **Recurring faces first.** Take about six in ten of a crowd from the side's recurring people (section 4.3), the
   rest from the place's pool. A recurring face keeps its home spot in a set from shot to shot: Maestro Mew by the
   bandstand, Bluebell at the flower stall, Tipsy Toes at the food tent.
5. **Check** the diversity rules (4.2) and the children's rules (4.4). Write the crowd as a set of roster ids in
   `show/series/looks/crowds.shw`, never as a seed.

### 4.2 Diversity rules

For a crowd of n people on screen at once:

* **Species:** at least n/2 different species up to 16 people; at least 8 for 16 to 29; at least 12 for 30 or
  more. No species is more than a quarter of a crowd, unless the shot names a themed group (a choir, the storybook
  bunnies). The show's own `giggle_adults` set (40 people, 20 species) passes; the pilot's title crowd (40 people, 4
  kinds) does not.
* **Life stages:** a grown-up crowd holds adults and elders only, with at least one elder in every ten. Families
  follow section 4.4. None of the show's five grown-up crowd sets holds an elder today (`giggle_adults` has 0 of 40):
  add elders when they are next edited.
* **Bodies:** at least three body types in any eight neighbours. Two neighbours never share both body type and
  height.
* **Colours:** two neighbours never share a top colour or a fur colour. At most two of one hat in any eight
  neighbours. Keep each side's own mix: Hillvile pastels and NAVY; Hellvile JET, CHARCOAL, BLOOD and GRAPE with
  pastel accents.
* **Skin tones:** humans in a Hillvile crowd come in several natural tones. The roster has all eight, porcelain to
  ebony.
* **Identifiers:** nobody in a crowd wears a named character's identifier in the same shot (section 3.0).
* **Repeats:** a citizen appears once in a frame. A crowd bigger than its pool repeats a look only more than three
  places apart and never in the front row.
* **Named characters:** never in a crowd. That covers the 14 named citizens of episode 101 (ids 0, 1, 2, 5, 13, 36,
  42, 71, 77, 88, 106, 111, 729, 753), the Season 1 list (`docs/show/SERIES_OVERVIEW.md` Appendix B, line 813; with
  roster records in `show/build/cast_models/01_look_model.md` section 3.4b), and the story roles of the Lock List and
  the later specials (Lady Smog 502, Mr. Solemn 555, Honkers 501).
  The one exception is Mascotty, who stands in crowds by design.
* **Motion:** crowds ripple, never switch: a 0 to 3 frame stagger by citizen id. Hillvile critter-folk squash like
  plush, up to 34%. In Hellvile the hell parts (horns, spikes, wings) never wobble; the soft parts squash.

### 4.3 The recurring background people

These are the pilot's regulars: 42 from Hillvile and 40 from Hellvile. They are adults and elders only. Their
species follow each side's own mix. No hat is worn more than four times in a list. 22 of the Hillvile people and 9
of the Hellvile people are already in the show's crowd sets.

They were picked by `show/build/cast_models/gap/tools/select_recurring.py` (the rules above and a readability score
from the survey's chibi test), then reviewed by hand; every swap is listed in that file, except the two of the source
check (below the Hellvile table). The game draws them on `show/build/cast_models/gap/sheets/recurring_hill.png` and
`recurring_hell.png`: use those as their model sheets.

"What reads" is what tells each one apart at crowd size: fur, hat, top, face pieces, horns and wings.

**Hillvile (42)**

| id and name | species | what reads | job |
|---|---|---|---|
| 3 Maestro Mew | Catfolk | PEACH fur; JET suit, monocle | Conductor |
| 4 Sandwichy | Bearkin | CHOCOLATE fur; SKY bucket hat, SKY dress, backpack | Sandwich Artist |
| 6 Umbrellina | Mousekin | LAVENDER fur; TEAL beret, TEAL overalls, glasses | Lost and Found Clerk |
| 9 Dame Fluff | Pupkin | PEACH fur; SILVER horned helmet, WHITE armour, cape | Knight |
| 10 Lady Tiara | Catfolk | BUBBLEGUM fur; LAVENDER tiara, LAVENDER dress, earrings | Princess |
| 14 Lagspike | Human | OLIVE skin; WHITE headphones, LIME hoodie, glasses | Streamer |
| 17 Updraft | Owlkin | WHITE feathers; CARAMEL cap, CARAMEL sweater, scarf, angel wings | Balloonist |
| 20 Hugsley | Plushie | MINT plush; SKY overalls, bow tie, butterfly wings, full beard | Town Mascot |
| 21 Keysie | Raccoonkin | CHARCOAL fur; TEAL beret, TEAL overalls, glasses | Key Keeper |
| 28 Rainbow Ewe | Sheepkin | LEMON wool; MINT flower crown, MINT sweater | Rainbow Painter |
| 29 Bluebell | Bunnykin | HONEY fur; WHITE flower crown, WHITE dress | Florist |
| 30 Judge Hoo | Owlkin | HONEY feathers; NAVY robe, glasses, angel wings, moustache | Judge |
| 31 Plot Twist | Human | UMBER skin; GRAPE sweater vest, glasses | Novelist |
| 32 Inkwell | Mothkin | LAVENDER; LAVENDER beret and sweater, glasses, antennae, butterfly wings | Book Mender |
| 35 Haybale | Plushie | SKY plush; SKY bucket hat, SKY overalls | Farmer |
| 37 Grindella | Raccoonkin | CHARCOAL fur; WHITE cap, TANGERINE crop top, backpack, goatee | Skate Coach |
| 38 Gumball | Slime | LEMON goo; LIME party hat, LIME t-shirt | Candy Maker |
| 59 Tumbleweed | Bunnykin | WHITE fur; CHERRY party hat, CHERRY dress, bow tie | Acrobat |
| 63 Splash | Pupkin | CHOCOLATE fur; WHITE cap, WHITE overalls | Rescue Swimmer |
| 67 Sprinklr | Robot | MINT plating; no top | Garden Bot |
| 73 Crumbelina | Cherub | PEACH skin; ROSE crown, ROSE suit, cape, angel wings | Royal Baker |
| 86 Valkyrie | Bearkin | HONEY fur; LEMON horned helmet, SILVER armour, cape | Royal Guard |
| 104 Tock | Human, elder | FAIR skin; HONEY beret, FOREST sweater, glasses, moustache | Clockmaker |
| 112 Tidepool | Foxkin | WHITE fur; WHITE cap, TEAL crop top | Surf Instructor |
| 117 Smoochy | Cherub | PEACH skin; BUBBLEGUM flower crown, BUBBLEGUM robe, angel wings | Cupid Courier |
| 124 Hosey | Robot | LEMON plating; TANGERINE helmet, TANGERINE overalls, antennae | Firefighter |
| 143 Tipsy Toes | Catfolk | CHARCOAL fur; WHITE chef hat, HONEY t-shirt | Waiter |
| 187 Bozzlebee | Human | EBONY skin; WHITE propeller hat, CYAN dress, bow tie, goatee | Clown |
| 196 Soliloquy | Ghost | ECTOPLASM; GRAPE dress | Playwright |
| 198 Midnyte | Batling | VAPE_PURPLE fur; JET dress, tiny bat wings | Goth Poet |
| 204 Pa Puff | Bunnykin | CARAMEL fur; LEMON t-shirt, glasses | Stay-home Parent (Puffling's father) |
| 240 Elixa | Human, elder | BROWN skin; GRAPE witch hat, GRAPE robe, unicorn horn, wizard beard | Alchemist |
| 257 Biscuit Bo | Pupkin, elder | JET fur; LEMON sweater, glasses | Retiree |
| 269 Old Hazel | Foxkin, elder | SILVER fur; NAVY suit, monocle | Duck Whittler |
| 282 Nightnight | Human | PORCELAIN skin; WHITE beanie, NAVY pyjamas, glasses, spiral horns | Bedtime Reader |
| 310 Glimmer | Sheepkin, elder | BONE wool; COBALT witch hat, COBALT robe, unicorn horn, wizard beard | Unicorn Groomer |
| 407 Coral Reef | Frogling | LIME skin; CYAN bucket hat, CYAN crop top, sunglasses | Lifeguard |
| 425 Tutti | Mummy | CARAMEL wraps; CHOCOLATE fez, CHOCOLATE sweater vest, bandages | Museum Guide |
| 429 Prestochi | Foxkin | RUST fur; WHITE top hat, JET suit, monocle | Stage Magician |
| 435 Gingham | Mousekin | SILVER fur; PEACH flower crown, PEACH t-shirt, backpack | Blanket Folder (Mimsy's parent) |
| 477 Grizzle Gil | Human, elder | TAN skin; LEMON helmet, FOREST leather jacket, full beard | Retired Hero |
| 483 Granny Purl | Bearkin, elder | MINT fur; LAVENDER sweater, glasses, butterfly wings | Retired Knitter |

Hillvile: 19 species, 7 elders, 9 body types, 26 furs and skins. The seven humans wear 7 of the 8 natural skin tones,
and the two cherubs the eighth (PEACH).

**Hellvile (40)**

| id and name | species | what reads | job |
|---|---|---|---|
| 500 Scallywag | Imp | CHERRY skin; LEMON bandana, BLOOD t-shirt, eyepatch, nub horns, full beard | Sulfur Pirate |
| 503 Igorina | Human | PEACH skin; WHITE lab coat, gas mask | Lab Assistant |
| 504 Femurfly | Skeleton | BONE; JET cap, BLOOD tank top | Bone Ball Player |
| 505 Gutterworth | Ghoul | TEAL skin; CHARCOAL cloak, monocle, dragon wings | Ghoul Landlord |
| 513 Scaldie | Imp | GRAPE skin; BLOOD bandana, BLOOD t-shirt, bow tie, devil horns | Cafe Inferno Cook |
| 518 Sausagina | Hellhound | BLOOD fur; WHITE overalls, devil horns | Sausage Maker |
| 521 Squeakvent | Mousekin | CHARCOAL fur; SLIME hazmat suit, gas mask | Lab Rat |
| 527 Cauldra | Batling | JET fur; JET witch hat, FOREST dress, bat wings | Potion Brewer |
| 534 Gunkface | Frogling | FOREST skin; WHITE cap, NAVY overalls, devil horns | Pipe Fitter |
| 543 Hexagonia | Imp | BLOOD skin; JET witch hat, FOREST dress, devil horns, tiny bat wings | Hex Witch |
| 544 Seraphail | Human | FAIR skin; JET cloak, halo horns, bone wings, a broken halo | Fallen Angel |
| 547 Mopsworth | Slime | CHARTREUSE goo; CHARCOAL cap, FOREST t-shirt | Sin Bin Janitor |
| 551 Taxfang | Imp | CHERRY skin; CHARCOAL sweater vest, glasses, tall devil horns, tiny bat wings | Tax Imp |
| 575 Shriekie | Ghost | ECTOPLASM; a mask | Jump Scarer |
| 588 Hexley Purr | Catfolk | JET fur; JET dress, chains | Bad Luck Charmer |
| 600 Grimgramps | Skeleton, elder | BONE; CHARCOAL robe, monocle, wizard beard | Retired Reaper |
| 601 Nightwing | Batling | VAPE_PURPLE fur; JET headphones, MAGENTA crop top, sunglasses, bat wings | Club Promoter |
| 602 Brutus | Hellhound | RUST fur; HELLFIRE skull cap, RUST leather jacket, chains | Hellhound Bouncer |
| 616 Wormwood | Imp | ROSE skin; GRAPE party hat, SLIME t-shirt, nub horns, tiny bat wings | Worm Gummy Chef |
| 635 Blazeguard | Hellhound | CHARCOAL fur; CHARCOAL horned helmet, CHARCOAL plate armour, devil horns, flame wings | Vapor Knight |
| 637 Towzer | Imp | ROSE skin; TANGERINE traffic cone, TANGERINE leather jacket, sunglasses, devil horns, bat wings, full beard | Tow Truck Imp |
| 674 Grandmummy | Mummy, elder | WHITE wraps; WHITE witch hat, GRAPE cloak, bandages | Crypt Granny |
| 721 Bonesworth | Skeleton, elder | WHITE; FOREST sweater | Retiree |
| 737 Spoilio | Imp | HELLFIRE skin; WHITE top hat, NAVY cloak, monocle, tall devil horns, tiny bat wings, handlebar moustache | Spoiler |
| 742 Eyeballer | Cacoblob | TANGERINE; WHITE cap, ROSE suit, many horns | Cacoblob Bookie |
| 750 Ramsey | Sheepkin | CHARCOAL wool; WHITE beanie, JET leather jacket, nose ring | Black Sheep |
| 758 Crushbot | Robot | SILVER plating; JET horned helmet, devil horns, mech wings, full beard | Doom Bot |
| 768 Barnaby | Raccoonkin | CARAMEL fur; BONE bandana, BLOOD t-shirt, earrings, moustache | Sulfur Pirate |
| 776 Mother Rot | Ghoul, elder | MINT skin; FOREST sweater, glasses | Bone Soup Cook |
| 797 Muzzle | Hellhound | CHOCOLATE fur; CHARCOAL skull cap, CHARCOAL leather jacket, chains, devil horns, tiny bat wings | Doorhound |
| 848 Bloodbank | Batling | LAVENDER fur; JET lab coat, mask, goat horns, bat wings | Blood Bank Bat |
| 884 Binbin | Raccoonkin | CHARCOAL fur; NAVY bandana, LEMON hoodie | Lookout |
| 887 Loanie | Cacoblob | GRAPE; MAGENTA top hat, MAGENTA suit, sunglasses | Loan Shark |
| 902 Nightshift | Owlkin | CHOCOLATE feathers; NAVY sweater, glasses | Night Shift Guard |
| 903 Dreadie | Mothkin | PEACH; WHITE witch hat, JET cloak, skull necklace, antennae, butterfly wings | Gloom Merchant |
| 905 Espressoul | Ghoul | LIME skin; JET apron dress | Cafe Inferno Cook |
| 920 Batty Betty | Batling, elder | LAVENDER fur; GRAPE sweater, glasses, tiny bat wings | Crypt Granny |
| 932 Throttle | Bearkin | JET fur; SILVER skull cap, HELLFIRE leather jacket, chains, full beard | Hell Biker |
| 933 Funny Bone | Skeleton | BONE; BONE party hat, GRAPE t-shirt, bow tie, devil horns, mutton chops | Bone Jester |
| 984 Shuffles | Foxkin | TANGERINE fur; RUST top hat, RUST suit, monocle | Card Sharp |

Hellvile: 20 species, 5 elders, 10 body types, 25 furs and skins.

Two swaps after the source check (2026-12-02): 544 Seraphail and 887 Loanie replace 502 Lady Smog and 555 Mr. Solemn.
Lady Smog is a story character on the series bible's Lock List (her insert only in Season 1, a rite later:
`docs/show/SERIES_OVERVIEW.md:204`, 263, 668), and Mr. Solemn is a guest with a clue in the Feast special
(`SERIES_OVERVIEW.md:699`). Neither may stand in a crowd. The swap keeps two humans and two cacoblobs; the game draws
the two new people on `show/build/cast_models/verify/recurring_hell_swaps.png` (`recurring_hell.png` still shows the
old two). The show's `kset hellvile_silhouettes` also holds 502 (`show/series/looks/crowds.shw:55`): swap her out
there too.

Kept out of random crowds, on purpose: 53 Pirouette and 54 Pomelina (Pip's household: only beside Pip, as family),
150 Bixby Maple (the Deputy Mayor), 374 Dr. Hollow (the other ghoul doctor: never mistaken for Dr. Bloom), 999 Lord
Vapula (a boss), Rivet's family (595 Anvil, 596 Sprocket, 598 Nana Clank; her little sibling 597 Bolt is a child
and is out by section 4.4), and every named and Season 1 character. The show's crowd sets do not follow this yet:
`giggle_adults` holds 53 and 374 (`show/series/looks/crowds.shw:23-24`) and `plaza_dawn` holds 53 (`crowds.shw:30`).
Swap them out when those sets are next edited.

### 4.4 Children in crowds

* **Who is a child.** A citizen whose life stage is child (50, the KID trait) or teen (20), and every show look with
  `age=child`. Never decide by size: 151 adults and elders are as small as a child.
* **Who may be cast.** Only children whose look passes the show's `kid_problems()` check. 27 of the 50 pass today:
  18 Button Nose, 42 Pip (named), 75 Kit Tumble, 122 Turnip Twin, 126 Bitty Boo, 129 Snugglet, 159 Cherubino, 166
  Campfire, 174 Ringlet, 192 Cubby, 207 Puffling, 217 Peanut, 247 Badgeworth, 293 Smores, 301 Trail Mix, 326 Scamper,
  364 Pippa Pop, 400 Dandy Lion, 406 Tadpole, 433 Mimsy, 439 Bunbury Jr, 453 Knotty, 473 Puddlejump, 702
  Knucklehead, 765 Snitchet, 928 Sparky Jr, 945 Grrrtrude. The other 23 stay out until a show look fixes the part
  that fails. The check is never relaxed. Of the 20 teens only 11 Freckles passes the same check: 4 fail on height or
  body type alone (25, 40, 93, 262) and 15 wear an adult-coded part (eyeliner, chains, earrings, lipstick, lashes,
  platforms). Under this rule a teen, like a child, needs a show look that passes before a crowd casts them.
* **Where.** The daycare (the vetted set `lulla_kids`), and daytime family scenes at the fair, the park and the
  parade, beside their own household's adults (the FAMILY lines of `core/data/roster/edges.txt`; the survey's
  `household` field). Ready pairs: 207 Puffling with 204 Pa Puff and 205 Ma Puff (their other child, 206 Puff Jr,
  fails the check and stays out); 433 Mimsy with 435 Gingham and 434 Twopence; 18 Button Nose with 19 Tuck-In and
  20 Hugsley; 192 Cubby with 193 Hammerbelle and 194 Kneady Paws; 364 Pippa Pop with 363 Frappella and 365 Matcha
  Mimi.
* **The daycare shot.** Shot `a1_07a` makes its eleven daycare children with the random generator
  (`show/ep101/shots/a1.shw:268`). Cast them from `kset lulla_kids` instead.
* **Never.** A child is never in a panic or danger crowd (children are led away first: three steps back, as Pip),
  never in a possession or fog shot, never in the far-side silhouettes, never near an innuendo beat, and never a
  recurring face in a grown-up crowd. The filter stays on while a child is in frame.
* **Teens** are minors too. In episode 101 they appear only with their families.
* **Hellvile's children** (the imp brats and hellpups) are children too. Episode 101 shows none of them; the six
  storybook imps and the young imp are the flashback's own child looks, under the same rules.
* **In the rig,** a child has child proportions (section 3.0) and child parts only.

### 4.5 Hellvile as people

* **In episode 101 the far side is behind the Wall** and is seen as silhouettes. Cut each silhouette from a real
  Hellvile citizen's figure and light its eyes in the citizen's own eye colour (LEMON, HELLFIRE, CHERRY, MAGENTA,
  VAPE_PURPLE, SLIME ...). Real outlines differ: witch hats, crowns, top hats, many horn shapes, bat ears, wings,
  bandanas. The same ids return in colour later, so the far side is already people.
* **Before episode 108 a Hellvile person is hands, a voice or a silhouette only**, Grumbleguts excepted from 102
  (the series bible's Lock List, `docs/show/SERIES_OVERVIEW.md:252-263`). That covers all of 101, its main title
  included: the planned second huggle pass, where the other side joins, shows them as silhouettes.
* **When the story lets the far side be seen** (from 108, by the Lock List), draw them in colour, as the game does:
  "demonic and edgy but still drawn cute" (`docs/ROSTER.md:8`). Show them at work: Cafe Inferno cooks, gate
  labourers, bookies, hex witches, grannies.
* **Warm beats go first to SOFTIE citizens** ("secretly lovely"; 77 of them live in Hellvile).
* **The same palette.** Hellvile adds JET, CHARCOAL, BLOOD and GRAPE to the shared pastels. It is not another
  world.
* **Never a threat to a child** on screen. Demon parts are drawn cute: small horns, little wings, fangs as tiny
  white points.

## 5. What the rig must gain

Ordered by value. Cost: **cheap** is a table entry or a few lines; **medium** is a new drawing function; **large**
is a new body.

1. **The named cast's colours** (cheap: one line per skin, the `sk_*` functions in `pilot_proof/rig.c`). Section 3's fixes:
   Sunny HONEY, MINT, NAVY and TEAL; Pip TANGERINE; Nana PEACH and CARAMEL; Fuzz JET; Bloom LAVENDER and ROSE;
   Steamy TEAL and SKY; Hattie SKY and CHERRY; Mascotty PEACH, ROSE and COBALT; the pet BUBBLEGUM; the Puff Demon
   pink with one LIME eye. Every protagonist then reads as the game's.
2. **The seven identifiers** (cheap to medium, one drawing each): Pip's cap with a peak (`RX_CAP` exists), Nana's
   chef hat, Steamy's bucket hat, Hattie's beret (`RX_BERET` exists), Bloom's glasses, horns and elf ears, Fuzz's
   two button eyes and rosary, Bonejangles' crank. These are the silhouettes.
3. **`Skin sk_roster(int id)`: a roster citizen as a Skin** (medium). A generated header, for example
   `pilot_proof/roster_looks.h`, holds the 1000 records: species, life stage, body, height, build, head size, skin,
   hair and its colour, eye style, colour and count, ears, horns, tail, wings, halo, top and its colour, bottom,
   shoes, hat, accessory and their colours. A script makes it from the game's own records (the way the survey's
   `cm_host --roster` reads them), never by hand, and a check compares it with the game, as the survey's
   `tools/check_game_bytes.py` does. The function maps the record to a Skin: the species to a rig kind, the skin to
   the fur, the top colour to the outfit, the hat and accessory to their parts, the stage to the proportions. Until a
   kind exists, the nearest one stands in (BUNNYKIN to BUNNY, BEARKIN to BEAR, CATFOLK to CAT, FROGLING to FROG,
   GHOUL, SHEEPKIN, PLUSHIE, IMP). Then `crowd()` takes a list of ids, and the episode's older `crowd_draw` (14
   scenes) is retired. This one step casts the whole town.
4. **Coloured outlines, and eye colour in far shots** (medium: the ink and eye code). Outline each part in its own
   dark tone; keep the near-black ink for the far drawing's small details. Draw the iris colour as a dot in the far
   eye. The style then matches the game in every shot.
5. **A life stage in the Skin** (medium). A `stage` field: adult, teen, child, elder. A child: an adult-size head on
   a 0.6 body, eyes a fifth bigger, a small nose and mouth, blush. An elder: silver hair, one step shorter, a stoop.
   Adults lengthened to about 2.1 heads (section 6, question 3). A child Skin refuses adult parts in code.
6. **More kinds, by how many citizens each unlocks:**

   | kind | citizens | cost |
   |---|--:|---|
   | human (also Kevin and Grampy) | 116 | medium: a plain head, normal ears, a nose, hair |
   | skeleton (also Bonejangles' frame) | 46 | medium: a skull, ribs, bone limbs |
   | foxkin | 45 | cheap: fox ears, cheek ruffs, a big white-tipped tail |
   | hellhound | 45 | cheap: dog ears, a flame tail, ember dots |
   | batling | 44 | cheap to medium: bat ears, wings |
   | raccoonkin | 39 | cheap: an eye mask, a ringed tail |
   | robot | 39 | medium: a square head, an antenna, plating |
   | pupkin | 38 | cheap: floppy ears, a waggy tail |
   | mousekin | 36 | cheap: big round ears, a long tail, whiskers |
   | ghost | 28 | large: no legs, a wisp tail |
   | mothkin | 27 | medium: antennae, butterfly wings, a neck ruff |
   | owlkin | 24 | medium: ear tufts, a beak, a facial disc, a fan |
   | slime | 23 | large: a goo body and a puddle |
   | cherub | 18 | medium: a halo, angel wings, a human face |
   | cacoblob | 14 | large: a floating ball with one eye |
   | mummy | 11 | medium: wraps |

   Most critter kinds are ears, a tail and a muzzle on the body the rig already has: cheap. With all of them the rig
   draws the 26 species.
7. **Headwear, by how many citizens wear it** (cheap each): cap 101 (exists), bandana 61, beanie 51, top hat 43
   (port it from `mayor.c`), headphones 29, bucket hat 28, witch hat 24, beret 21 (exists), party hat 19 (exists),
   chef hat 16, flower crown 16 (the flower exists), crown 13, horned helmet 12. These thirteen cover 434 of the 496
   citizens who wear a hat.
8. **Hair** (medium): ten shapes (messy, short, emo fringe, long, bob, curly, side shave, twintails, spiky,
   ponytail) cover 331 of the 605 citizens with hair.
9. **Tops that change the outline** (medium): dress and long skirt (a hem), suit (lapels and tails, from `mayor.c`),
   robe and cloak (`RX_ROBE` exists), lab coat, overalls (bib and straps), armour, leather jacket. Prints such as
   stripes and polka dots only in close-ups.
10. **Face pieces and accessories** (cheap each): glasses (exists; give it a frame colour), sunglasses, monocle,
    eyepatch, gas mask, mask, bow tie (exists), scarf (exists), chains, backpack, cape, teddy, rosary.
11. **Horns, wings, tails, halos** (cheap to medium): devil, nub, ram, goat and tall devil horns; tiny bat, bat,
    angel and butterfly wings; devil and flame tails; a halo. These make Hellvile read as itself.
12. **The Skin fields** that carry it all: `stage`; `species` (the game's 26, beside the rig's body `kind`); `hair`
    and its colour; `hat` and its colour; `top` (the cut) beside `outfit` (its colour); `bottom` and its colour;
    `shoes` colour; `acc` and its colour; `eye` style, `iris` (exists) and eye count (Kevin 3, Grampy 1, a cacoblob
    1); `horns`, `wings`, `tail`, `halo`; `height` and `build` from the record (in place of `s` and `fat`); and
    `roster`, the id, so a shot can be checked against its crowd set.
13. **Model-sheet pages** to check every design against its game picture (cheap: one scene file, like
    `pilot_proof/scenes/rigsheet.c`):
    * one page per named character: the rig drawing at far, medium and close sizes beside the game's figure, bust
      and chibi, with named palette chips;
    * a turnaround (front, three-quarter, side, back) and the expressions the scenes use;
    * the cast line-up at one scale: the heights of section 3.0, and the silhouette test in solid black;
    * a children's page for Pip and the vetted crowd children: never the possessed, ghost or dead states, never a
      prop weapon;
    * the crowd page: `sk_roster` for the 82 recurring people beside their game figures;
    * the far-side page: the Hellvile 40 as silhouettes with their own eye colours.

## 6. Open questions for the owner

Each has a recommended answer. Until the owner answers, the recommendation is the working rule.

1. **Which Sunny is the model?** The show's look (a HONEY bunnykin in a MINT hoodie) or the game's hero preset (a
   SILVER bunnykin with CURLY HONEY hair in a TANGERINE dress)? *Recommended:* the show's look. The owner said "show
   stays as is" (`docs/design/held/OWNER_DECISIONS.md:60`), and the preset was rolled from a seed; nobody designed
   it. The game team may want the show's colours for the preset, as the game took the show's turkey Mayor.
2. **Sunny's pronoun on screen.** The show's documents say they; the game says she ("Sunny: female; show stays as
   is"). *Recommended:* the show keeps its documents as they are, and the design adds no cue that settles it. The
   owner confirms what the show says on screen.
3. **Longer adults.** Every rig character is 1.75 heads tall, a baby's build in the game. *Recommended:* adults about
   2.1 heads with the same big head; children stay 1.8; elders 2.0 with a stoop. Try it on the line-up page before
   any scene changes.
4. **The pet's colour.** MINT in the rig, pink in the show's look and in the game's world sprite. *Recommended:*
   BUBBLEGUM. A MINT pet also merges with Sunny's MINT hoodie.
5. **The Puff Demon's colour.** The game's sprite is pink with one LIME eye (measured on `SPR_PUFF_DEMON`); the show's
   `look:puff_demon` says CHERRY, "hellfire red"; the rig draws it GRAPE with two red eyes. *Recommended:* the game's
   sprite, pink with one LIME eye; update the show's look to match.
6. **The young cherub.** The prose says a nine-year-old cherub; the look is built on roster 0 and is a turkey child.
   *Recommended:* young Giggs is a turkey child, because he grows up to be the turkey Mayor. Call him "young Giggs" in
   the cast notes. He is seen from behind, where his tufts and fan read.
7. **Elders in the show.** The show's cast format has no elder age, so Nana and Grampy are drawn as adults.
   *Recommended:* add `age=elder` and draw them as the game does: silver hair, one step shorter.
8. **Bonejangles' hat.** The rig gives him a small red top hat; the game gives him none. *Recommended:* remove it.
   The crank is his head-top shape.
9. **Mascotty's eyes.** Dead black plastic in the rig, COBALT felt in the game. *Recommended:* COBALT, with one
   fixed highlight and no blink. The stillness carries the joke.
10. **Children in the pilot's crowds.** *Recommended:* only in daytime family groups beside their own household's
    adults, and in the daycare. Never in panic, danger, possession or far-side shots.
11. **Season 1 characters in 101's crowds.** *Recommended:* never by random casting; only as planned cameos chosen in
    the shot list, so nobody doubles a character who has a story later.
