# BOREagotchi TIME! in HELLVILE PARK...

> **v2 dialogue pass (26 October 2026).** Dialogue rewritten for clarity, natural rhythm and jokes; see `DIALOGUE_NOTES.md`. Stage directions and timing notes are carried over from v1 and are approximate where a line changed length. New line IDs: `co14_better`, `co14_comeon`, `co15_tada`, `co17_eyes`, `a2_07_nana_05`.

> **Story pass (30 December 2026).** The changes F1 to F6 of `STORY_PASS.md`, approved by the owner on 29 December. Sunny now wants one thing we can see: to be counted. The Mayor puts the patrol's only sparkler in his pocket, therefore the sky is empty at nine, therefore something comes to ask why. At the climax Sunny holds the sheet up and Pip reads it out. Act One is 12 s longer and Act Four 12 s shorter, so the episode is still 22:00. New line IDs: `a1_04_steamy_05`, `a1_08_mayor_11`, `a1_10_pip_07`, `a1_10_pip_08`, `a1_10_mayor_03`, `a1_12_mayor_04` to `_06`, `a1_12_pip_01`. New words on an old ID: `a1_06_hattie_03`, `a1_08_mayor_04`, `a1_08_mayor_10`, `a1_09_nana_06`. **4-04 now plays before 4-03**; the numbers stay as they are, because line IDs, scene files and the other documents use them.

## Episode 101: "Mingle Night"

### The complete pilot script

| | |
|---|---|
| **Series** | BOREagotchi TIME! in HELLVILE PARK..., an adult animated comedy-horror adapted from the game *BOREagotchi TIME!* |
| **Episode** | 101, "Mingle Night" (the pilot) |
| **Rating** | TV-MA (V), 18+. DOOM-level gore through the cute/brutal filter, only where the beat sheet puts it, always on demons. No sexual or suggestive material, no swearing ("Fudge!" is the strongest word), and no child in any frame with gore |
| **Running time** | 22:00 exactly (00:00:00:00 to 00:22:00:00 at 30 fps): cold open 1:40, main title 0:50, four acts, three eyecatch pairs, tag, end credits and a post-credits button |
| **Length** | About 60 pages (3,313 screenplay lines at 55 lines a page; title page, cast list and production timing notes not counted) |
| **Draft** | Production draft for the table read and scratch recording, 25 October 2026; dialogue pass 26 October; story pass 30 December. Assembled from the four supervised script parts (writers 1-4, the punch-up pass and the script supervisor's pass) |
| **Written by** | [writing credit TBD] · Created by [creator credit TBD] |
| **Sources** | Timing: `docs/show/PILOT_BEATSHEET.md` (wins every conflict). Characters and voices: `PILOT_TREATMENT.md`, `docs/design/story/story_final.md`. Comic timing: `GAG_BIBLE.md`. Decisions D1-D18 at their recommended defaults (`PILOT_ROADMAP.md`). Main title lyric: "Doomtastic Times", `LYRICS.md` (final lyrics) |
| **Line IDs** | Every spoken line ends with its line ID in an HTML comment (`<!-- a1_08_mayor_03 -->`), which the rendered page hides. The same IDs are in `lines.csv`, the actors' sides (`sides/`) and the show engine's `lines.shw`. IDs are provisional until the freeze, before the first take is recorded |

---

## Cast

### Speaking roles (12)

| Role | Who | Lines | First heard |
|---|---|---|---|
| **MAYOR GIGGS** (he, 40s) | Mayor Gigglesworth: a round, fussy TURKEY with a fanned tail and flapping wings, a too-tall top hat on a pompadour, a handlebar moustache and a bow tie, with Mad Hatter energy. The town's showman and its chief non-looker | 44 | CO-5 (the hum) |
| **NANA PUDDIN** (she, about 70) | The sheepkin head baker. Calls everyone "sweet pea" and bakes two of everything, out of habit | 23 | 1-09 |
| **PIP** (they, a child; voiced by an adult) | The tiniest bunnykin in town and the whole Junior Festival Patrol, with MR. FLOPS, a toy bunny with one floppy ear | 19 | 1-10 |
| **FATHER FUZZ** (he, 40s) | The plushie bear priest of St. Cuddles. Believes nothing is unhuggable | 16 | 2-05 |
| **BONEJANGLES** (he, 50s) | Hillvile's skeleton bandleader and xylophone teacher, who plays his own ribs. Possessed for most of the night | 15 | 1-08 |
| **CLINKER** (she, 40s-50s; heard, never seen) | The name behind the breath: a Hellvile gate labourer who writes chalk poems and rates everyone else's. Her voice sits 8 frames under the possessed Bonejangles | 12 | 1-14 (inside the fog) |
| **DR. BLOOM** (she, 30s-40s) | A ghoul doctor in pastel scrubs, with cold hands and a dry wit | 5 | 2-05 |
| **STEAMY** (she, 30s) | The frogling bath-house keeper, who knows every rubber duck by name except one | 6 | 1-04 |
| **KEVIN** (he, 30s) | Runs face painting. Three eyes. Nobody ever asks about the third one | 3 | 1-05 |
| **HATTIE HAHA** (she, 30s-40s) | The plushie comedian. Her jokes are about not saying things | 3 | 1-06 |
| **MISS LULLA** (she, 30s) | The sheepkin daycare worker who can nap any baby in under a minute | 1 | 1-07 |
| **GURGLE** (it; heard through the sealed gate) | A belly behind the gate. Its words live in the captions; the same performer gives the purr | 3 + the purr | PC-1 |

### Silent and non-verbal roles

| Role | Note |
|---|---|
| **SUNNY** (they, 20s) | The lead: a bunnykin newcomer with one suitcase and ears that notice everything. **Silent: no lines, no breaths, no efforts.** Every Sunny moment is picture and foley |
| **THE PET** (it) | Hatches in 2-04. Says only "beep." (the raw piezo sound, six times, nobody performs it). Nana's "...He's teething." is the one time it is "he" |
| **MASCOTTY** (she) | A figure in a giant bunny head, perfectly still in every crowd. Silent |
| **GRUMBLEGUTS** (he) | **Not seen in the pilot.** Heard only: a gurgle, padlocks, a BOING, and one low purr after the credits. He debuts in Ep 102 |
| **THE GIGGLING FOUNTAIN** | Two stone faces that giggle 8 frames late (two library sound takes) |
| **WALLA** | The Giggle crowd, Hattie's tent crowd, the storybook kids, a laugh beyond the Wall and the fog's many voices: 22 scripted walla lines, best left to TTS |
| Also seen | MR. FLOPS (Pip's toy), RIVET (a welding mask and a signature, "—R"), GRAMPY (main title), Puff Demons and the Big Puff |

### How to read the dialogue

* Gaps are frames at 30 fps: `[R5]` 0.17 s · `[R8]` 0.27 s · `[R13]` 0.43 s · `[R21]` 0.70 s · `[R26]` 0.87 s. You don't have to count them. Each piece of speech on either side of a gap is its own recording, and the engine places the gap.
* `{d}` = deadpan (flat, no smile, no music under you). `{w}` = wavy (the fog). `{big}...{/}` = the word lands whole. `{..}` = a 0.27 s pause inside the line. A word in CAPITALS is stressed, not shouted (Pip's "CLINKER!" is the one shout). `...` at the start of a line means come in a little late and small. A `/` inside a line is a line break in the dialogue box, not a pause.
* `POSSESSED BONEJANGLES / CLINKER` lines are two recordings with the same words; Clinker is recorded in sync, and the engine slides her 8 frames late.
* Comic-timing marks in the action: `[HOLD 13]` a held frame count, `[FREEZE 13]` everything stops, `[MUTE]` the score cuts, `[BUTTON +13]` the topper 13 frames after the joke, `[INSERT 4]` / `[TRUTH 4]` a 4-frame whiplash insert, `[ONE CHANGE]` the frame comes back with exactly one thing different, `[NO BUTTON]` a beat that must not get a gag, `[!RIPPLE]` a crowd reaction staggered 0-3 frames, `3x@15` three hits 15 frames apart, `FC` a frame check for the animators.
* `**Timing.**` paragraphs after each scene are production notes: the beat length, the word count and how the dialogue fits. Each scene's timecode line reads `start-end · length · word cap · words used`. `used` is counted from this text (songs, hums, laughs and "beep." are left out) and checked by `show/tests/docs/test_pilot_pages.py`. `cap` is what the length holds, so `used` is never higher. The word count in a `**Timing.**` note is the same number.

---

## COLD OPEN, "The Last Mingle"
`00:00-01:40 · 1:40 · 6 beats · shots 1-21 · 4 words`

> **Refresh note.** This is `PILOT_COLD_OPEN.md` reproduced shot for shot in the shared format, with the shot list's timings. The TV-MA re-aim of the beat sheet changed one thing, and SC05 marks it **[TV-MA refresh]**: the third bleed's red is *paint* (CANDY's deepest red, not blood), boarded as an A/B with a pink drip (`PILOT_ROADMAP.md` D16). Nothing else changes: no new lines and no re-timing. The same note is now in `PILOT_COLD_OPEN.md` too.

### SC01 · CO-1 · INSERT - A CALENDAR PAGE - CRAYON STORYBOOK
`00:00-00:03 · 0:03 · shot 1 · cap 0 · used 0`

FADE IN:

Everything is drawn in children's-book crayon on paper grain. The lines boil gently on twos, the way a child's drawing would if it could breathe.

CRAYON SCRATCH on frame 0, the first sound of the series. A crayon circles one square, MIDSUMMER, then scribbles fireworks all round it, happily, outside the lines.

[+60] MUSIC: a MUSIC BOX starts a sweet little tune in F. This is the MINGLE.

**Timing.** 3.0 s. No dialogue.

### SC02 · CO-2 · EXT. HELLVILE PARK - BANDSTAND - NIGHT (STORYBOOK, LONG AGO)
`00:03-00:33 · 0:30 · shots 2-8 · cap 0 (walla only) · used 0`

SHWIP. A circle iris opens (13 f) on ONE park. No Wall. A river with a bridge. Dead centre of frame, a round bandstand strung with lanterns.

Two long tables: a tower of cupcakes on the north side, a cauldron of soup on the south.

SUPER (in a child's handwriting, typing on): *Long ago, the whole park threw one big Midsummer party.* `s_co02`

Kids run across the bridge both ways, little bunnies one way and little imps the other [!RIPPLE]. Nobody minds. Their babble floats up from far away.

> **KIDS** (WALLA, FAR)  
> *(a soft bed; no word stands out)*  
> Cupcakes! <!-- w_kids_01 -->  
> Wait for me! <!-- w_kids_02 -->  
> Soup! There's soup! <!-- w_kids_03 -->  
> Look, lanterns! <!-- w_kids_04 -->  
> Race you to the bridge! <!-- w_kids_05 -->  
> Hi! Hi! Hi! <!-- w_kids_06 -->

SUPER: *Everybody came. They called it the Mingle.* `s_co03`

From behind: a SMALL TURKEY CHICK, all fluff and stubby wings, holds up a string. We never see the chick's face. A small CLOUD bobs on the end of the string, with two dot eyes and a smile. It blinks.

At the soup table, two small horned hands, sooty grey, set down two bowls. Clink. [15 f] Clink.

Crayon fireworks bloom over the bandstand on alternate beats: soft thumps, no bangs, each bloom ramping up over 8 f. The cloud rises to look. Its eyes POP into hearts.

SUPER: *Fluffy the cloud loved the fireworks most.* `s_co06`

CLOSE ON the small hand and the loop of string. A burst lights it. [R8] The loop slips off the fingers. A single PLUCK. [HOLD 13] The hand stays open.

SUPER: *Then the string slipped... and nobody noticed.* `s_co07`

The fireworks fade to embers. The cloud drifts south over the river after the last spark, getting smaller. It does not look back.

[MUTE 29] The music box stops mid-phrase on one particular note. Mark it on the cue sheet: it is the Mayor's note. Then the tune picks up again, softer.

SUPER: *Fluffy drifted away. Not everybody got home.* `s_co08`

SMASH CUT TO:

**Timing.** 30.0 s. No cast dialogue. The kids' walla sits at -28 to -20 dB under shots 2-3 only.

### SC03 · CO-3 · EXT. HELLVILE PARK - BANDSTAND - NIGHT (STORYBOOK, LATER)
`00:33-00:41 · 0:08 · shot 9 · cap 0 · used 0`

THUD. [SHK_RUMBLE 13 f] The same bandstand from the same angle, with a WALL straight through the middle of it, exactly on the centre line. The crayon has lost its pink.

South of the Wall: a table with two bowls. North of it: a table with one cupcake.

[SILENCE] No music at all. This is the first silence of the series. Never trim it.

[+2 s] SUPER (appears all at once, no typing): *Then came the Wall. And nobody says why.* `s_co09`

**Timing.** 8.0 s, about 7 s of it silent. No dialogue.

### SC04 · CO-4 · EXT. HELLVILE PARK - BANDSTAND BANNER - NIGHT (STORYBOOK)
`00:41-00:56 · 0:15 · shots 10-11 · cap 0 · used 0`

Over the north half of the bandstand hangs a crayon banner: MINGLE.

MUSIC: the music box comes back, thinner, with one voice.

A pink paint roller slides in from the left, squeaking, and crosses in 30 f. It leaves a new word behind it, still wet: GIGGLE.

SUPERS pop on, one per downbeat: *Now each side throws its own party.* / *Half the park each.* `s_co11_a..b`

The music stops.

SUPER (appears): *And no more fireworks.* `s_co11_d`

[R26] A beat of silence. Then the music box takes up its phrase again, alone, and holds one note into the cut.

MATCH CUT TO:

**Timing.** 15.0 s. No dialogue. "Half the park each." gets the first laugh, and "And no more fireworks." is the break.

### SC05 · CO-5 · EXT. HELLVILE PARK - BANDSTAND - DAWN (MIDSUMMER)
`00:56-01:17 · 0:21 · shots 12-18 · cap 20 · used 20 (locked lines frame-locked; v2 mutters fit the gaps)`

The same banner from the same angle, on the same letter baseline, but real now, in the show's own warm pixel art. GIGGLE, in wet pink paint. A drip.

The held note becomes a HUM at exactly the same pitch. Pull back to find MAYOR GIGGS (40s, he), a round TURKEY with a fanned tail and flappy wings, a too-tall top hat on a pompadour, a handlebar moustache and a bow tie (Mad Hatter energy: everything is a tea party, even this), up a ladder with a paint roller. The south half of the bandstand behind him is boarded up, and the Wall stands behind the boards.

> **MAYOR**  
> *(hums the Mingle; stops dead)*  
> Mm-mm, mm-mm-mm, mm-mm-mm, mm-- <!-- co12_hum -->

[+120] He stops on the same note the music box stopped on. [R8] He blinks.

> **MAYOR**  
> *(two falling notes; smile pops second)*  
> ...Hee. Hee. <!-- co13_heehee -->

[R8] Below, the GIGGLING FOUNTAIN's two stone faces giggle back, a quarter-second late. CC: *[the fountain giggles, late]*

He steps back on the rung to admire the banner.

> **MAYOR**  
> *(to himself, tickled with the pun)*  
> There. Giggle. Much better. <!-- co14_better -->

Behind the pink paint, the wet N of MINGLE blooms back through.

[3x@15] He rolls over it: squeak. It blooms back, bigger. He rolls again: squeak, lower. Bigger still.

> **MAYOR**  
> *(through his teeth, still smiling)*  
> Oh, come ON. <!-- co14_comeon -->

 He rolls again: squeak, lowest. It blooms back biggest of all, red this time, and a red drip runs down.

**[TV-MA refresh]** *The red is paint, CANDY's deepest red and not blood. The BLOOD ramp stays out of the cold open because children are on screen in it. This is the series' first red. The animatic boards this shot as an A/B, with the drip kept pink in the B version (`PILOT_ROADMAP.md` D16).*

[R13] He whips out a cupcake balloon [POP], ties it over the N (TINK) and pats it twice.

> **MAYOR**  
> *(pleased with himself, quiet)*  
> Perfect. <!-- co15_perfect -->  
> [R8]  
> *(a little bow to nobody)*  
> Ta-da! Nobody'll ever know. <!-- co15_tada -->

He glances south, at the boarded-up half of the bandstand and the Wall beyond it.

[FREEZE 13] He stops. His wings stop.

[INSERT 4: crayon. The small empty hand, the loop of string sliding away. PLUCK owns the audio.]

[ONE CHANGE: back on the same frame, the cupcake balloon has turned to face the Wall.]

[+2 f] A small rubber creak. [R8] The Mayor's eyes slide to it. 
> **MAYOR**  
> *(a sharp little tut)*  
> Hey. Eyes on the party. <!-- co17_eyes -->

[R13] He reaches up and turns it back to face the town. Squeak.

> **MAYOR**  
> *(a firm pat, as to a pet)*  
> Stay. <!-- co18_stay -->

He climbs down briskly. Clack, clack, clack. His wings start up again on the way down. The balloon stays put.

For now.

**Timing.** 21.0 s. 20 words, about 7.5 s of speech, plus the 4.0 s hum. Three lines are the old ones ("...Hee. Hee." 1.07 s, "Perfect." 0.57 s, "Stay." 0.40 s). The four mutters sit in the gaps between them, as drawn (`pilot_proof/shots.c`). The old lines are frame-locked to the shot list: shot 12 hum +0..+120, shot 13 +4..+36, shot 15 +153..+170, shot 18 +38..+50.

### SC06 · CO-6 · EXT. FOUNTAIN PLAZA / NANA'S BAKERY WINDOW - DAWN
`01:17-01:40 · 0:23 · shots 19-21 · cap 0 · used 0`

A lantern-string *fwip*. High and wide: HaHaland waking up pastel. MUSIC: HaHaland Day in a dawn arrangement, music box and celesta, low. Dawn birds, distant hammering, the fountain.

Citizens string lanterns between the lamp posts, a ripple of bunnies, bears and frogs [!RIPPLE]. A poster on a lamp post: MIDSUMMER GIGGLE TONIGHT! (half the park, all the fun!) `s_co19_poster`

At the far edge of the plaza stands a figure in a giant bunny head: MASCOTTY (she). She is perfectly still, in a crowd that never stops moving.

We drift across the plaza toward the bakery.

NANA'S BAKERY WINDOW. An oven TIK. There are two of everything in the window: two loaves, two buns, two cakes.

A woolly paw (NANA PUDDIN's) tucks a tea towel round an EGG in a basket and sets a small lamp beside it. *Tink.* The paw stays a moment [R21], then goes.

A tag on the basket turns in the warm air: *for whoever's next* `s_co20_tag`

CLOSE ON THE EGG. A basket creak.

Far off, a bus horn plays two notes, the first two of the theme's chorus hook. [30 f] The egg wobbles. TIK.

The horn again, nearer, three notes this time. [30 f] The egg wobbles harder. TIK, lower.

The score ducks out. SHWIP: a heart iris closes on the egg in 5 f and holds there, in silence, for about 2 s.

CRACK.

SMASH CUT TO:

**Timing.** 23.0 s. No dialogue. The CRACK is frame 0 of the main title (00:01:40:00) and the song's first downbeat.

---

## MAIN TITLE, "Doomtastic Times" (main title cut)
`SC07-SC13 · 01:40-02:30 · 0:50 · a locked block · no cast dialogue`

This is a montage, boarded by song section. The vocal belongs to the theme's singer, not to a cast role. The lyric is quoted below from the theme's `LYRICS.md` (final lyrics, main title cut). The beat sheet's section TCs are provisional. The master (50.35 s, 150 bpm, 1 bar = 1.6 s = 48 f) splits as: intro bars 2-9, verse 10-13, the *wall window* bar 14, pre-chorus 15-16, chorus 17-24, post-chorus 25-28, button 29-30. The main title is re-boarded by section at conform, and beat 1-01 absorbs up to ±5 s.

> **Main title lyric (conformed to `LYRICS.md`, final lyrics, main title cut).** Sung by the theme's singer, not by a cast role. The revised lyric no longer sings the theme line anywhere, so the verse-tag placeholder is lifted; the series still spends that line only in dialogue, three times, starting in 1-08. Verse (V1, V3, V5): *"Ohayo, HaHaland! The fountain goes 'Ha!'" / "So all of us smile back," / "Paint it pink, paint it over the crack!"* ("crack!" is clipped to a stop-consonant button into the wordless wall window bar). Pre-chorus (P4): *"Knock, knock, knock! Come out!"*, and the gate answers with KEEP OUT. FOREVER. Chorus (C1-C7): *"Doomtastic Times! (Hey!) / Out of sight and out of mind! / Doomtastic Times! / Out of breath and out of time! / Say it out loud! Out loud! / We're on the safe side! / Doomtastic, Doomtastic Times!"* Button (O1): *"Doomtastic Times!"* C2 still needs the canon owner's sign-off (pre-approved fallback, same notes: *"Out of sight and up all night!"*).

| SC | Beat · TC | Song section | Picture and sound |
|---|---|---|---|
| 07 | MT-1 · 01:40-01:46 | Intro | A white flash off the crack (3 f at most, reduced luminance). The camera cranes up over pastel HaHaland. The logo's letters DROP on the intro hits and squash wide as they land. |
| 08 | MT-2 · 01:46-01:59 | Verse, then the wall window bar | The cast POPs in, one per beat (4-6 f, overshoot), each with a CUTE-skin name plate: Sunny and the suitcase; the pet; Mayor Giggs; Nana; Pip with Mr. Flops; Father Fuzz; Dr. Bloom; Steamy; Hattie; Grampy; Bonejangles at his ribs; Rivet, shown only as a welding mask and sparks. **Pilot variant: Grumbleguts does not pop in.** Mascotty never pops in. She is in every verse shot, perfectly still, and nobody points her out. The verse ends on "...over the crack!" On the wordless wall window bar, the camera arrives at the Wall to the WALL motif alone. |
| 09 | MT-3 · 01:59-02:06 | Pre-chorus | A brick wipe runs down the Wall line and opens a split screen. Both sides run at the Wall, mirrored to the frame, and knock on the same beat (the song's two snare hits). The Hellvile side is silhouettes only. |
| 10 | MT-4 · 02:06-02:08 | The drop, at the end of the pre-chorus | A record scratch is the drop. A tape-stop, then 14 f of near-silence, and the camera stops on the gate: seven padlocks, KEEP OUT. FOREVER., and a small barred grille with its shutter shut. |
| 11 | MT-5 · 02:08-02:21 | Chorus | On the lift, hellify rots the verse shots pixel by pixel (0 to 16 over 21 f). **FC (standards):** the rot runs only on the verse shots with no child in them; Pip's pop-in is not reprised under hellify, so the filter stays on in every frame with a child. A first-person corridor: a PUFF DEMON, all fluff and fang, bobs toward the lens. On the chorus's sweetest line (C6, "We're on the safe side!") the filter drops on "side!", and the demon bursts into red mist and gibs that slap the lens and slide off on twos by the next bar. A tooth *tink*s off the glass. The vocal keeps smiling. The red stays local to the burst, and there is no child in the corridor. Three candles go out in rhythm, on beats 1, 3 and 5. On the last bar, behind the shut grille, a big round rear silhouette presses against the gate and bounces once: BOING. [2 f] The padlocks jump. It has no detail and no face, and nothing names it. |
| 12 | MT-6 · 02:21-02:26 | Post-chorus to the last chord | The frame splits at the Wall, and the pastel half and the Hellvile half meet on the logo. The Mayor's pink roller crosses the logo from frame 15 (squeak) and paints over its red drip. On the last chord the drip bleeds back through. No sticker. |
| 13 | MT-7 · 02:26-02:30 | After the button | [MUTE 13] Thirteen frames of silence. Then the smallest bubble in the show. |

> **PET**  
> beep. <!-- mt7_pet_01 -->

The last sparkle is purple, and it sinks (21 f). DISSOLVE (13 f) to the Giggle banner. The episode title reads GIGGLE NIGHT, with MINGLE showing through the wet paint. `s_mt7_title`

**Timing.** A locked 50.0 s block. The master runs 50.35 s, and 1-01 absorbs the difference. The only dialogue is one "beep." (raw piezo, `process=none`), gag beep 1 of 6.

---

## ACT ONE, "18:00 Welcome!"
`02:30-08:02 · 5:32 · 14 beats · SC14-SC27 · cap 367 · used 363`

*The act's shape:* the filter at full strength, and one newcomer who wants to be counted. The sign won't keep the "1", and the ticket says why: no welcome, no number. **Therefore** Sunny carries the Mayor's wet page from stall to stall to find him, **therefore** has to find the rest of his speech, and its pages turn up across the fair together with a key, an egg and a friend. The speech is one sentence long, **but** the "1" is on a lantern until after the fireworks, **but** this town does nothing at nine, **therefore** something comes to ask why. **No OMINOUS cue until the fog in SC27.** Silence target about 72 s (22%).

### SC14 · 1-01 · ACT CARD / EXT. CANDY HILLS ROAD - SUNSET (18:00)
`02:30-02:43 · 0:13 · at its shortest (can stretch 5 s) · cap 0 · used 0`

CARD: the HEE_HEE bell on frame 0. The Mayor's festival clipboard, in the CREAM window skin. His handwriting pops in one line every 8 f: *18:00 Welcome! · 19:00 Bake-Off! · 20:00 Bandstand! · 21:00 (we don't do that) · 22:00 Bedtime!* "18:00 Welcome!" gets a tick. `s_a1_01_card`

[3 s] CUT TO:

The CANDY HILLS at sunset, pastel day melting into pink. A PINK BUS is already halfway across them, at a constant speed. No easing: not up the hills, not down them, not round the bends. MUSIC: HaHaland Day (C major, 140 bpm), tinny, from the bus radio.

In the back window: SUNNY (20s, they), a bunnykin with one suitcase and ears that notice everything.

The bus brakes. [SCRATCH] The radio slides down and dies with it. In the silence, Sunny is thrown off the step [DROP, SQUASH 1.22/0.80] and lands sitting in the road.

[8 f] The suitcase lands: BOING, the small sting that breaks the silence. It bounces twice and settles beside Sunny as if it had got there first.

The door folds shut. The bus leaves at exactly the speed it arrived. The dust it leaves behind is pink.

**Timing.** 13.0 s. No dialogue. The main title has just shown the bus crossing the hills, so here it is halfway already. Layout: the card 0-3.0 s · the last of the crossing 3.0-5.5 s · the scratch and Sunny's landing 5.5-6.7 s · the suitcase and its two bounces 7.0-8.5 s · the door, and the bus leaving, 8.5-11.5 s · pink dust 11.5-13.0 s. This beat absorbs the main title conform: the crossing can stretch by up to 5 s, but it has nothing left to give. Never trim the scratch or the BOING.

### SC15 · 1-02 · EXT. TOWN SIGN - SUNSET
`02:43-03:03 · 0:20 · cap 0 · used 0`

A SIGN drops in [DROP, SHK_TAP]: *HaHaland! Population: 500 lovely citizens.* `s_a1_02_sign`

Sunny looks up at it. The last digit rolls over with a cheerful chime: 501. [R8] TINK. The "1" falls off and lands at Sunny's feet. The sign reads 500 again.

Under the 500, if you pause, you can see a 1000 that has been painted over.

Sunny picks up the "1" and holds it against the gap. 501. Sunny lets go. It stays up for exactly R13. TINK.

Sunny puts it back and leans on it with both paws. 501. It's a good number. One paw comes off, and it holds. The other paw comes off. TINK.

[R13] A pencil scratch. Underneath, small, in pencil, someone has added: *and Sunny.* `s_a1_02_pencil` MUSIC: two bars of the HOME motif on the music box, the only score in the scene.

Sunny looks left, then right. Nobody is here. Nobody is holding a pencil.

A pink TICKET flutters down onto Sunny's head [SQUASH 4 f]: *MIDSUMMER GIGGLE, ADMIT ONE (NEW)* `s_a1_02_ticket`

Sunny turns it over. On the back, in a round, happy hand: *NEW? You count once you have been welcomed. See the Mayor.* `s_a1_02_ticket_back` [HOLD for reading: 3.8 s] Under it, too small to hold for: *(One speech, one neighbour.)*

The fallen "1" tips over and rolls away downhill, toward a string of lanterns in the distance. Sunny grabs the suitcase and goes after it.

**Timing.** 20.0 s. No dialogue. Layout: the sign 0-2.5 s · 501 and the first TINK 2.5-4.0 s · Sunny's two tries 4.0-8.0 s · the pencil 8.0-10.5 s · nobody 10.5-11.5 s · the ticket, front and back, 11.5-17.8 s · the "1" rolls off 17.8-20.0 s. The three TINKs are a rule of three. About 16 s of the scene is unscored, counting toward the act's silence budget. **What the scene is for (story pass F1):** it gives Sunny a want we can see. Sunny wants to be the 501st, and the town's own rule says how. The pencil line is the other answer, and nobody has seen who wrote it.

### SC16 · 1-03 · EXT. GIGGLING FOUNTAIN, PARK GATE - SUNSET
`03:03-03:16 · 0:13 · cap 0 · used 0`

Sunny follows the "1" as far as the park gate, under the GIGGLE banner, and loses it among the lanterns. Somewhere inside it is still going: *tik, tik, tik.* The cupcake balloon is still tied over the N, still facing front. MUSIC: HaHaland Day and festival walla drift over from the park, filtered by the distance.

Just inside the gate stands the GIGGLING FOUNTAIN: two laughing stone faces, turned away from each other.

Sunny reaches the basin. [R8] The fountain giggles. At nobody. Late. CC: *[the fountain giggles, late]* <!-- lib:fountain/giggle_v1 -->

A soggy page turns over in the water. Sunny fishes it out: *WELCOME SPEECH, p.1.* The ink of every sentence has run. In the margin, wherever a sentence used to be: *Hee. Hee.* `s_a1_03_page1`

Sunny holds the ticket up beside it. *Welcomed. Welcome.* It's the same word. Somebody is going to need this page.

Sunny stops still.

[R5] The fountain giggles again, on time this time. CC: *[the fountain giggles, on time: ...Hee.]* <!-- lib:fountain/hee_v1 -->

Sunny takes one careful step back from the fountain, and goes to look for somebody to give a page to.

**Timing.** 13.0 s. No cast dialogue. The fountain's two sounds are performed library takes (about 0.8 s and 0.4 s). This scene and SC05 and SC21 are the only fountain plants. Add none. The ticket beside the page takes about 1 s, out of the walk-up.

### SC17 · 1-04 · EXT. THE MIDSUMMER GIGGLE, HOOK-A-DUCK - DUSK
`03:16-03:32 · 0:16 · Giggle crawl (elastic: the duck's reply) · cap 25 · used 25`

THE MIDSUMMER GIGGLE: a pastel fun fair under lantern strings on the north half of Hellvile Park. Candy-striped stalls and a happy walla bed (the Giggle crowd). MUSIC: HaHaland Day, diegetic, from the fair's speakers.

HOOK-A-DUCK: a tub of floating rubber ducks. STEAMY (30s, she), a frogling bath-house keeper in a steam-damp apron, introduces them to Sunny with a hook pole, like a proud mother at a recital. Sunny has come about a page, and holds it up. It drips into the tub. The ducks come first.

> **STEAMY**  
> *(proud, quick, even, lilting)*  
> This is Duckworth! <!-- a1_04_steamy_01 -->  
> [15 f]  
> That's Quackers. He bites. <!-- a1_04_steamy_02 -->  
> [15 f]  
> And that's... <!-- a1_04_steamy_03 -->

[SHOCK, POP] One duck at the back of the tub is facing the Wall.

> **STEAMY**  
> *(a little wobble of alarm)*  
> ...Huh. I don't know that one. <!-- a1_04_steamy_04 -->

[R13] The duck squeaks by itself. Nobody touched it.

[R8] Steamy squeezes Duckworth at it, nervously. Squeak.

[R8] The unknown duck squeaks back: squeak [15 f] squeak [15 f] squeak [R26] ...squeak. Three, then one.

Steamy turns her back on it, and reads Sunny's page upside down. She knows that handwriting.

> **STEAMY**  
> *(too bright; very glad of a new subject)*  
> The Mayor's! He loses it every Midsummer. Try the comedian. <!-- a1_04_steamy_05 -->

She points the way with Quackers, at arm's length. He bites.

[BUTTON, under the line: behind her back, very slowly, her other paw is sinking Duckworth under the water. *Blub.*]

**Timing.** 16.0 s. 25 words, about 8.4 s of speech. Layout: the walk-up and the wet page 0-1.2 s · the names, 15-16 f apart, 1.2-5.4 s · SHOCK and "...Huh." 5.5-7.4 s · the lone squeak and Duckworth's answer 7.8-8.7 s · the reply 9.0-11.2 s · the page and the way to the comedian 11.5-15.2 s, with the *blub* under it · the bite, and out, 16.0 s. **The reply** is the unknown duck's series rule (`GAG_BIBLE.md` §6.18: it squeaks back 3-then-1). Here it quietly plants the Wall's knock before 1-13, and the *blub* comes back when Steamy sinks herself in 3-01. **The link (story pass F1):** Sunny now knows whose page it is, and who to ask next. This scene can't be cut any more. In a short version the reply goes first (3 s).

### SC18 · 1-05 · EXT. THE MIDSUMMER GIGGLE, FACE PAINTING - DUSK
`03:32-03:41 · 0:09 · Giggle crawl (elastic: the whole scene) · cap 23 · used 23`

A sign on an easel: *ANY FACE (within reason)* `s_a1_05_sign`

KEVIN (30s, he), a citizen with three eyes (two where you'd expect them, one in the middle), holds his palette like a shield. Sunny, on the way to the comedian, stops in front of him with the wet page. He thinks he knows what Sunny is looking at.

> **KEVIN**  
> *(pre-emptive, cheerful-flat)*  
> Yep. Three eyes. Go on, you can look. <!-- a1_05_kevin_01 -->

[R5] Only the third eye blinks. *Tik.*

[R13]

> **KEVIN**  
> *(a touch wistful; don't milk it)*  
> Everyone asks about the first two. Nobody asks about the third one. <!-- a1_05_kevin_02 -->  
> [R8]  
> He's very sensitive. <!-- a1_05_kevin_03 -->

Sunny holds the page up higher.

[BUTTON +13: the first two eyes look helpfully toward the bandstand. The third one looks at the Wall. Kevin doesn't notice.]

**Timing.** 9.0 s. 23 words, about 6.9 s of speech plus 0.9 s of gaps (R5, R13, R8). The first line starts on the cut, and the eyes take the last second. In a short version this is the scene that goes, whole: the search still joins, from Steamy straight to Hattie.

### SC19 · 1-06 · EXT. THE MIDSUMMER GIGGLE, HATTIE'S TENT - DUSK
`03:41-03:57 · 0:16 · Giggle crawl · cap 15 · used 15`

A little striped tent with a crate for a stage. SIGN: *HATTIE HAHA, LIVE! (mostly)* `s_a1_06_sign`. A dozen adults sit on folding chairs.

HATTIE HAHA (30s-40s, she), a plushie comedian, mic-close and unhurried, waits for quiet. She gets it. Then a wet page comes up over the front of the crate, with two ears behind it. She takes it without looking, the way you take a prop from a stagehand, and reads off it.

> **HATTIE**  
> *(a pro at work)*  
> Knock knock. <!-- a1_06_hattie_01 -->

> **TENT CROWD**  
> *(loose unison, eager)*  
> Who's there? <!-- w_tent_01 -->

> **HATTIE**  
> *(relaxed; let it land)*  
> Exactly! Nobody ever says! Thank you, I'm here all night. <!-- a1_06_hattie_02 -->

> **TENT CROWD**  
> *(a snort-laugh ripple)*  
> (laughter) <!-- w_tent_02 -->

Under the laugh she looks down at the page for her next one. She turns it over. She turns it back. There isn't a next one. There's nothing on it at all.

The tent's laugh dies down. [R8] A second laugh answers from beyond the Wall. It is late, far away, and just one voice.

> **BEYOND THE WALL** (WALLA, DISTANT, FILTERED)  
> *(one laugh, exactly R8 late)*  
> (a laugh) <!-- w_wall_01 -->

CC: *[a laugh from beyond the Wall, late]*

Hattie looks toward it. The music ducks to nothing. [R26]

> **HATTIE**  
> *(small, to herself, eyes on the Wall)*  
> {d}...Yikes. <!-- a1_06_hattie_03 -->

[R21] Then, through the canvas, from the next tent, much closer: CC: *[a soft shh, next door]* <!-- lib:lulla/shh_v1 -->

Hattie gives the page back by its one dry corner, and tips her mic down.

**Timing.** 16.0 s. 15 words (13 for Hattie, 2 for the crowd), about 5.9 s of speech. Layout: quiet, and the page, 0-2.0 s · the joke 2.0-7.2 s · the laugh, with her look at the page under it, 7.2-9.3 s · R8 · the late laugh 9.6-10.5 s · R26 · "...Yikes." 11.4-12.3 s · R21 · the shush 13.0-13.9 s · the page back and the mic down 13.9-16.0 s. The late laugh lags the ripple by the same 8 f as the fountain: that lag is a series rule. "...Yikes." and the shush are as drawn on 3 December (`MINGLE_NIGHT_PICKUPS.md`).

### SC20 · 1-07 · EXT. THE MIDSUMMER GIGGLE, MISS LULLA'S CRAFT TENT - DUSK
`03:57-04:10 · 0:13 · Giggle crawl (elastic: the flap) · cap 16 · used 16`

On the cut: a finger, on a pair of lips.

It belongs to MISS LULLA (30s, she), a sheepkin daycare worker who can nap any baby in under a minute, with a teddy under her other arm. Through the tie in the canvas she can see Hattie, and Hattie can see her. The two of them keep quiet together. [R13] Then Lulla lowers her hand.

MISS LULLA'S CRAFT TENT, hushed and warm. MUSIC: the fair's HaHaland Day comes through the canvas, ducked 6 dB. Eleven small children sit drowsily at a low table with crayons in their fists. They stay in the background, in the filter's softest pastels. WALLA: an optional drowsy murmur (the `w_lulla` bed, adults pitched up).

Sunny holds up the page. Lulla shakes her head at it, and looks at the string of drawings over the table instead.

The camera pans along the string at a constant speed. Eleven drawings. Every one of them is the same: a purple cloud wearing a crown. The crayons are different and the hands are different, but the cloud is the same. None of them has a string.

> **MISS LULLA**  
> *(hushed, proud; second half softer)*  
> They all drew the same friend.{..} Purple cloud, little crown. I've no idea who he is. <!-- a1_07_lulla_01 -->

The last one is on the same cream paper as Sunny's page. Sunny points. Lulla unpegs it and turns it over. The back is blank. She pegs it up again.

Through the tent flap, across the fair, a sign by the Wall reads *Cloud Nine Vapor, COMING SOON* `s_a1_07_vapor`. It flickers purple. [21 f] It flickers again. It is only a sign: there is no product and no smoke.

Beyond the flap, the crowd bobs past. In the middle of it, Mascotty stands perfectly still.

Over all of their heads a spotlight comes on, at the bandstand. Lulla points Sunny at it.

[NO BUTTON: a rest after four gags.]

**Timing.** 13.0 s. 16 words, about 5.5 s of speech including the R8 inside the line. Layout: the finger, and Hattie through the canvas, 0-1.0 s · the page, the pan and the line 1.0-6.7 s · the cream paper 6.7-8.0 s · the flap 8.0-13.0 s, with the spotlight in its last second. The constant pan carries the line. The scene has no punchline, by design. **The blank sheet (story pass F1)** is a small plant for the fourth sheet in 1-12: this town has more of the Mayor's paper in it than he thinks.

### SC21 · 1-08 · EXT. BANDSTAND (NORTH HALF) - DUSK
`04:10-04:59 · 0:49 · cap 92 · used 92`

THE BANDSTAND. The north half is lit, hung with lanterns and packed with the Giggle crowd. The south half is boarded up all the way to the Wall. BONEJANGLES (50s, he), Hillvile's skeleton bandleader and xylophone teacher, waits beside the stage with two mallets and his own ribs. MUSIC: HaHaland Day, live from the bandstand.

A SPOTLIGHT sweeps the crowd, overshoots, swings back and lands on Sunny: suitcase, ticket, soggy page and all. Sunny holds perfectly still. It doesn't help. The crowd turns to look [!RIPPLE].

MAYOR GIGGS flaps up onto the rail, wings flapping, arms wide.

> **MAYOR**  
> *(bright patter, a curtain call)*  
> Welcome, welcome! I'm Mayor Gigglesworth. Friends call me Giggs. Enemies don't exist! <!-- a1_08_mayor_01 -->

The crowd cheers [!RIPPLE]. He sees whose face the spotlight is on. It's a new one. A gobble gets out before he can stop it.

> **MAYOR**  
> *(one involuntary turkey noise; he pats his waistcoat as if it had been somebody else)*  
> (gobble) <!-- a1_08_mayor_10 -->

He reaches for his speech with a flourish and flips up the schedule on his clipboard. Behind it, where three pages should be, there is only the clip, and air.

> **MAYOR**  
> *(the smile stays; the eyes don't)*  
> Now, my speech! I've given it four hundred times... <!-- a1_08_mayor_02 -->  
> [R8]  
> ...and I can't find a single PAGE. <!-- a1_08_mayor_03 -->

Sunny holds page one up: high, in both paws, at arm's length, so that he can read it. It drips. **FC:** this is the pose that 4-01 repeats.

> **MAYOR**  
> *(love at first sight)*  
> Page one! Oh, I like you. You can stay. <!-- a1_08_mayor_04 -->

[R8] He remembers something. The smile doesn't move.

> **MAYOR**  
> *(helpful, fast, running out of certainty at the end)*  
> ...Once I've welcomed you. Can't count you before the speech. It's the rule. I wrote it. I think. <!-- a1_08_mayor_11 -->

Sunny looks at the page. It says p.1. Sunny starts looking for a p.2.

He takes it in two fingers, clips it on, and spins to the crowd.

> **MAYOR**  
> *(to the crowd, a promise)*  
> Speech at eight o'clock, everybody! Don't be late! <!-- a1_08_mayor_05 -->

The crowd cheers. Sunny's eyes drift past him to the boarded half. The camera drifts after them, creeping toward the boards one whole pixel at a time (0.04 px/f): step, step, step.

The Mayor steps into the lens. His smile fills the frame.

> **MAYOR**  
> *(smiling straight into the lens)*  
> Now, Hellvile Park has two sides. This side, and... <!-- a1_08_mayor_06 -->

[FREEZE 13] TAPESTOP: the band's music slides down and dies. His wings stop. He stops mid-breath, mid-smile.

> **MAYOR**  
> *(restarting, too smoothly)*  
> ...the weather side! Lovely weather over there. Never go. <!-- a1_08_mayor_07 -->

There is no music.

> **MAYOR**  
> *(flat, no wink: he means it)*  
> {d}We don't talk about the other side. <!-- a1_08_mayor_08 -->

[HOLD 13] Then, [R8] late, far off at the gate, the fountain giggles. CC: *[the fountain giggles, late]*

> **MAYOR**  
> *(two falling notes, same as dawn)*  
> Hee. Hee. <!-- a1_08_mayor_09 -->

Bonejangles slams a FANFARE down his ribs, mallets flying.

> **BONEJANGLES**  
> *(fanfare-happy, two crisp hits)*  
> Clack clack! <!-- a1_08_bone_01 -->

MUSIC: HaHaland Day crashes back in on the downbeat. The crowd cheers as if nothing happened, because, as far as HaHaland is concerned, nothing did.

**Timing.** 49.0 s. 92 words, about 32 s of speech: the Mayor's patter runs at 2.8 words a second and the deadpan slower. Layout: the spotlight 0-3.0 s · up onto the rail 3.0-4.0 s · the patter 4.0-8.4 s · the cheer and the gobble 8.4-9.4 s · the clipboard, and nothing behind it, 9.4-10.6 s · "four hundred times" to "PAGE" 10.6-16.6 s · page one, held high, 16.6-17.8 s · "You can stay." and the rule 17.8-27.5 s · the clip and the spin 27.5-28.1 s · "Don't be late!" 28.1-30.8 s · the creep 30.8-34.8 s · "two sides", FREEZE 13, "the weather side" 34.8-41.6 s · the deadpan 41.6-44.6 s · HOLD 13, R8, the fountain and "Hee. Hee." 44.6-47.2 s · "Clack clack!" and the downbeat 47.2-49.0 s. The creep needs its 4 s to read as movement: at 0.04 px/f the camera moves 1 px every 25 f. **It is the tightest scene in the act.** If the animatic runs long, let the cheers overlap the welcome, then cut the gobble. Never touch the rule, or the chain from the creep to "Clack clack!". **The rule (story pass F1)** is why the other two pages matter: no speech, no "1". He says "It's the rule. I wrote it. I think." again in 103.

### SC22 · 1-09 · EXT. BAKE TENT - NIGHT (19:00)
`04:59-05:54 · 0:55 · bite test elastic (up to -10 s) · cap 82 · used 80`

CLIPBOARD INSERT, held 1 s: the Mayor's pen ticks *19:00 Bake-Off!* `s_a1_09_card`

THE BAKE TENT. Long tables of entries. MUSIC: the NANA motif. The Mayor wears a JUDGE rosette on his bow tie and carries a tiny fork.

NANA PUDDIN's stall has two of everything: two loaves, two cakes, and two pies side by side. The first pie has a name card, NANA. The second has a blank one. Beside them stands a big square tin with NANA'S RECIPES painted on its side. Its lid says something too, under a sticker of a pie. You can read the first letter, an M, and the last, an E. `s_a1_09_tin`

NANA PUDDIN (about 70, she), the sheepkin head baker, all wool and flour, wipes her paws on her apron.

The Mayor tastes the first pie. His eyes close.

> **MAYOR**  
> *(judging, transported)*  
> Mm! Flaky! Buttery! A-plus! <!-- a1_09_mayor_02 -->

STAMP: an A+ on the first pie's card. His stamp drifts over to the second pie and stops above the blank card.

> **MAYOR**  
> *(lightly, too lightly)*  
> And, ah... who's the second one for? <!-- a1_09_mayor_01 -->

> **NANA**  
> *(not looking up)*  
> Habit, sweet pea. <!-- a1_09_nana_01 -->

[R8] He doesn't stamp it. He moves on to the next table, fast.

Nana turns to Sunny, takes the lid off the tin and lifts out a tray: a dozen identical muffins.

> **NANA**  
> *(cosy, amused at herself)*  
> Now, your new house key's baked in one of these muffins. Don't ask me which. I forgot. I always forget. <!-- a1_09_nana_02 -->

Sunny looks at twelve muffins. Twelve muffins look back.

[3x@15] Sunny bites one. Crunch. Bites another. Crunch, bigger and lower. Bites a third. CRUNCH, bigger and lower again. Nana calls each one by ear as it lands.

> **NANA**  
> *(by ear, like a wine expert)*  
> Raisin. <!-- a1_09_nana_03 -->  
> Raisin. <!-- a1_09_nana_04 -->  
> ...That's a button. <!-- a1_09_nana_05 -->

Sunny takes a button out of their mouth and looks at it. Behind the counter, Nana's paw goes to her cardigan, which is one button short. She carries on as if it isn't. Sunny bites a fourth muffin.

[R13] CRUNCH, the biggest and lowest yet. Sunny's ears go straight up.

[INSERT 4: an x-ray of the muffin. The key inside it has tiny horns. A 4-f tone owns the audio.]

[ONE CHANGE: back on the same shot, Sunny is holding the key. It is small, pink and perfectly ordinary, with no horns.] [+2 f] *Tik.*

> **NANA**  
> *(delighted, a little late)*  
> There it is! Mind your teeth. <!-- a1_09_nana_10 -->

The tray goes back in the tin, on top of something folded, and the lid goes back on the tray. *Tunk.* The tin goes to the back of the stall, pie sticker to the front.

She lifts both pies at once, one on each paw, from long practice. Underneath them, flattened and faintly pie-shaped, is a page. She folds it into something she can feed a person off. Then she breaks the crimp off the pie with the A+ and puts that on it.

> **NANA**  
> *(brisk; feeding people is the one thing she never forgets)*  
> Have the crimp off mine, love. His speech'll catch the crumbs. <!-- a1_09_nana_06 -->

Sunny eats the crimp and looks at the plate. The plate is PAGE TWO. It has a ring of pie juice on it, and down the margin: *Hee. Hee. Hee. Hee.*

Nana reaches under the counter and brings up the basket from the window: the egg in its tea towel, the little lamp, the tag that says *for whoever's next.*

> **NANA**  
> *(softer)*  
> And this. It's an egg. <!-- a1_09_nana_11 -->  
> It's been waiting for the right person. <!-- a1_09_nana_07 -->

She holds it out. Sunny takes hold of it. She doesn't let go. [R13] Then she does.

> **NANA**  
> *(bright, a fib)*  
> The last one hatched into a little demon! Ha! Only kidding. <!-- a1_09_nana_08 -->

[R8] MUSIC OUT.

> **NANA**  
> *(the brightness falls out; small)*  
> ...Mostly. <!-- a1_09_nana_09 -->

[BUTTON +13: Nana tucks the tea towel tighter round the egg, the way she did at dawn.]

**Timing.** 55.0 s. 80 words, about 34 s of speech, with Nana at about 2.4 words a second, plus about 1.6 s of gaps (R8 twice, R13 twice, the 4-f insert, the +2 f tik), making 35.6 s. The clipboard, the tin, the bites, the pie lift and the egg hand-over take about 14 s, which leaves about 5 s spare. That spare, and the chewing, is where the bite test's elastic 10 s lives: it can stretch or trim, but the 15-f bite interval never changes. The full trim (-10 s, Appendix G's 21:00 and 2x11 versions) also needs `a1_09_mayor_02`, `a1_09_nana_10` and `a1_09_nana_11` cut. **The tin (story pass F3)** is Act Three's goal, put down here in plain sight: the muffins come out of it, it stays on the stall when Nana goes to the bandstand, and 2-07 asks where it is. Under the muffins is the sheet. **The crimp** is as drawn on 3 December (`MINGLE_NIGHT_PICKUPS.md`): the Mayor hasn't welcomed anybody yet, and Nana has already fed them.

### SC23 · 1-10 · EXT. FUN FAIR, LANTERN STRING - NIGHT (19:40)
`05:54-06:26 · 0:32 · cap 75 · used 73`

A LANTERN STRING over the fun fair. MUSIC: the PIP motif, pizzicato, with HaHaland Day ducked underneath.

PIP (a child, they), the tiniest bunnykin in town, wearing a JUNIOR FESTIVAL PATROL sash, stands on tiptoe on a sturdy crate and ties something to a lantern with one paw. Under the other arm is MR. FLOPS, a toy bunny with one floppy ear, one not, and a stitched smile.

The thing on the lantern is Sunny's fallen "1". Its tag, in crayon, reads *LOST PROPERTY* `s_a1_10_tag`.

Pip sees Sunny and hops down.

> **PIP**  
> *(fast, official, proud)*  
> Found your number one! Lost stuff goes on a lantern, so the owner can find it. <!-- a1_10_pip_01 -->

The owner has found it. Sunny puts a paw up for it.

> **PIP**  
> *(a crayon comes out from behind one ear; strictly business)*  
> Are you counted yet? <!-- a1_10_pip_08 -->

Sunny shakes their head. The crayon goes back.

> **PIP**  
> *(tapping the sash; sorry about it)*  
> Patrol rules. <!-- a1_10_pip_02 -->

Pip salutes. Mr. Flops, held by the arm, salutes too.

> **PIP**  
> *(proud)*  
> I'm the whole patrol. <!-- a1_10_pip_05 -->  
> [R8]  
> *(a glance at Mr. Flops; correcting the record)*  
> And Mr. Flops! <!-- a1_10_pip_06 -->

[R13]

> **PIP**  
> *(hopeful, straight to it)*  
> When do the fireworks start? <!-- a1_10_pip_03 -->

The MAYOR sweeps past at speed, clipboard first, in the middle of his rounds.

> **MAYOR**  
> *(passing, brightly)*  
> Ooh, at nine o'clock there's a lovely... <!-- a1_10_mayor_01 -->

[FREEZE 13] He stops mid-stride with one foot in the air. His wings stop.

> **MAYOR**  
> *(restarting, brighter)*  
> ...nothing! Nothing at nine! A lovely big nothing! <!-- a1_10_mayor_02 -->

He thaws and walks on at twice the speed [PANIC].

INSERT, held 1 s (a held insert, not a whiplash): his clipboard as he passes. *21:00 (we don't do that)* `s_a1_10_card`

Pip isn't worried. Pip reaches into the sash and holds up ONE SPARKLER, still in its paper wrapper.

> **PIP**  
> *(it has all been thought of)*  
> For nine o'clock. Patrol brought one. <!-- a1_10_pip_07 -->

The Mayor comes back into frame, backwards, at exactly the speed he left it. He takes the sparkler out of Pip's paw, kindly, and fast.

> **MAYOR**  
> *(warm; a little out of breath)*  
> Lovely! I'll keep that safe. <!-- a1_10_mayor_03 -->

Into his waistcoat pocket. *Crinkle.* He goes again, forwards.

[R13] Pip's paw is still up, and still open. **FC:** it is the shape of the small open hand in the storybook (CO-2). Don't point it out.

> **PIP**  
> *(to Sunny, matter-of-fact; putting the paw away)*  
> I saw fireworks once. But I was a baby, so it doesn't count. <!-- a1_10_pip_04 -->

[BUTTON +13: Mr. Flops' good ear flops down.]

**Timing.** 32.0 s. 73 words, about 22.4 s of speech: Pip at 1.3x the cast tempo (about 3.4 words a second), the Mayor at 2.8. Layout: the tying, and "number one", 0-6.0 s · the paw, the crayon and the rule 6.0-9.5 s · the salute and the whole patrol 9.5-13.0 s · "fireworks?" 13.4-14.8 s · the Mayor's pass, FREEZE 13 and nothing 14.8-20.6 s · the clipboard 20.6-21.6 s · the sparkler comes out 21.6-24.3 s · and goes in 24.3-26.8 s · the open paw, R13 · "so it doesn't count." 27.3-30.9 s · the button at 31.3 s. This scene plants the LOST PROPERTY lantern for 2-03 and the post-credits button. **Why Sunny doesn't just take the "1" (story pass F1):** only somebody who has been counted can sign for it, and nobody gets counted before the speech. **The sparkler (F2)** is the reason for the rest of the night: it was the only firework in town. It pays in 1-13, 4-06 and 4-08. **Safety:** it never leaves its wrapper here. Pip never lights it and never holds a flame. **"I'm the whole patrol." / "And Mr. Flops!"** plants 4-06: "For the patrol." is a firework for exactly one kid and one toy, and Pip's extra step is Mr. Flops' own.

### SC24 · 1-11 · EXT. FUN FAIR, EDGE OF THE CROWD - NIGHT (19:55)
`06:26-06:44 · 0:18 · cap 0 (walla only) · used 0`

MUSIC OUT, entirely. Only the crowd's walla is left, close and ordinary (the Giggle bed).

Mascotty stands at the edge of the fun fair, lit by a cool light from nowhere. One paw is closed on a piece of paper. Only its corner shows. On the corner: *Hee.* `s_a1_11_corner`

Sunny, with the egg in the crook of one arm and the suitcase in the other paw, stops in front of her. That's the last page.

Neither of them moves. [R21] Both idle clocks have stopped. The crowd bobs and chatters round two perfectly still figures, like water round two stones.

Her paw opens [8 f]: PAGE THREE.

Sunny sets down the suitcase and takes it.

She waves, very slowly, at quarter speed. One music-box note.

Sunny waves back with the page, just as slowly.

**Timing.** 18.0 s. No dialogue. The R21 of stillness is the minimum. Hold the two of them for as long as the standoff plays, about 3 s. The paw opens in 8 f and the wave takes about 3 s. It is creepy, then sweet, and the scene has no line at all.

### SC25 · 1-12 · EXT. BANDSTAND - NIGHT (20:00)
`06:44-07:07 · 0:23 · cap 30 · used 30`

THE BANDSTAND. The whole Giggle has gathered. Bonejangles waits with his mallets up.

Sunny hands up pages two and three. The Mayor squares all three like a newsreader, ticks *20:00 Bandstand!* on his clipboard, and taps the mic. THUMP, THUMP.

He reads the whole speech. It is three pages long and one sentence.

> **MAYOR**  
> *(grand, every word a gift)*  
> Welcome to HaHaland, where.{..}.{..}. <!-- a1_12_mayor_01 -->

The three dots type on, 8 f apart, with a page turn under each one: *fwip. fwip. fwip.*

> **MAYOR**  
> *(read off the page, flat)*  
> {d}hee. hee. <!-- a1_12_mayor_02 -->

[HOLD 13]

> **MAYOR**  
> *(beaming, to Sunny)*  
> Short and sweet! It kills every time. <!-- a1_12_mayor_03 -->

> **CROWD** (WALLA)  
> *(a ripple of real laughter)*  
> (laughter) <!-- w_giggle_01 -->

It does kill. Bonejangles hits a rimshot on his ribs: ba-dum-CLACK.

So that's Sunny welcomed. It's official. The Mayor sweeps one arm down at Sunny, like a man unveiling a statue.

> **MAYOR**  
> *(huge; then the paw comes out, palm up, quite ordinary)*  
> Five hundred and one!{..} ...Where's your one? <!-- a1_12_mayor_04 -->

The crowd cheers in the gap [!RIPPLE], and stops when he asks.

A sash pops up at the edge of the stage, saluting. So does Mr. Flops.

> **PIP**  
> *(the patrol, reporting)*  
> Lost property. It's on a lantern. <!-- a1_12_pip_01 -->

Everybody looks along the lantern string [!RIPPLE]. There it is, over the teacups: pink, and very small.

> **MAYOR**  
> *(no trouble at all)*  
> Straight after the... <!-- a1_12_mayor_05 -->

[FREEZE 13]

> **MAYOR**  
> *(bright)*  
> ...nothing. <!-- a1_12_mayor_06 -->

He clips the pages back in behind his schedule, fast. For one second, a fourth sheet shows among them. It is a different colour, pale grey, and it isn't his paper. He does not turn it over.

Bonejangles strikes up the bandstand set: HaHaland Day on his ribs, the hook in C major. The Giggle dances. Sunny looks up at the lantern.

**Timing.** 23.0 s. 30 words, about 10.8 s of speech. Layout: the pages, the tick and the mic 0-3.8 s · the speech, all of it, 3.8-7.7 s · HOLD 13 · "It kills every time." 8.1-10.3 s · the laugh and the rimshot 10.3-11.5 s · "Five hundred and one!", the cheer, "Where's your one?" 11.5-14.6 s · Pip 14.9-16.8 s · "Straight after the...", under the look along the string, 16.9-18.0 s · FREEZE 13 · "...nothing." 18.4-19.2 s · the clip and the fourth sheet 19.2-21.0 s · the set 21.0-23.0 s. The three page turns land on the three dots, so they cost no time, and they show the joke: three pages for one sentence. The fourth sheet must hold for a full second (30 f), clear of any other action, because it is a rewatch clue. The flat "hee. hee." is the speech gag, not the Mayor's tic: it is a separate read and not the library take. **The pay-off that doesn't come (story pass F1):** the welcome has been given, so all Sunny needs is one pink number on one lantern, right after the fireworks, on the one night this town has none. In 2-03 that is the lantern that floats away.

### SC26 · 1-13 · EXT. THE MIDSUMMER GIGGLE - NIGHT (21:00)
`07:07-07:32 · 0:25 · cap 2 · used 2`

BONG. The town clock strikes nine, bright and quick, and on the first stroke the whole Giggle looks up [!RIPPLE]. Bonejangles' mallets stop in mid-air.

The sky is empty. There are no fireworks, only stars.

[MUTE] The score cuts out, though the sequencer keeps running. The last stroke dies away. [R26] Silence.

One cricket.

[R21] Far off, a balloon pops.

At the front, one face isn't looking at the sky. PIP is looking at the Mayor's waistcoat. [R13] His paw comes down over the pocket and pats it shut. *Crinkle.*

> **MAYOR**  
> *(to the sky, small)*  
> ...Hee. Hee. <!-- a1_13_mayor_01 -->

[INSERT 4: beyond the Wall, a pipe heaves a purple sigh. No faces. A low sigh owns the audio, with no music.]

[ONE CHANGE: back on the same wide, every lantern flame now leans south.] [+2 f] They gutter.

From the Wall: thump. [15 f] Thump. [15 f] Thump. [R26] ...Thump. It sounds like somebody asking.

At the edge of the crowd, Mascotty lifts one foot and thumps back: thump, thump, thump. [R26] Thump.

Nobody turns. Only Sunny sees.

**Timing.** 25.0 s. 2 words, about 1.1 s: the library take, the tic's third and last use of the episode. The rest of the scene is silence, a cricket, a pop, a crinkle, a sigh and eight thumps. Pip's look and the pocket take about 2 s, 1 s of it new. **The cause (story pass F2):** the town does nothing at nine, therefore something that loved the fireworks comes to ask where they are. Nobody says so on screen. The crate in 2-03 and the answer in 4-08 do. The Wall's 3-then-1 is the rhythm the unknown duck squeaked back in 1-04, at the same spacing. Don't point it out. There is still no OMINOUS cue: the strangest thing so far still gets no music.

### SC27 · 1-14 · EXT. BANDSTAND / THE BOARDS - NIGHT
`07:32-08:02 · 0:30 · ACT OUT · cap 7 · used 7`

Bonejangles starts to play again, alone: the hook, bright, as if that will help. A few people sway along. Nobody looks south.

FOG pours over the boards from the south half, low and lilac. MUSIC: the first OMINOUS cue of the series rises underneath it.

The lanterns go out from the south, one after another, faster and faster: *pff* [21 f] *pff* [13 f] *pff* [8 f] *pff* [5 f] *pff* [3 f] *pff* [2 f] *pff*.

Two red eyes POP open in the fog. *Tik.* [R8] Two more. [R5] Two more. [R3] Two more.

Every eye goes still. [MUTE 40]

Then comes a voice made of many voices.

> **FOG** (WALLA STACK)  
> *(many voices, whispered to half-sung)*  
> {w}come and PLAY with us <!-- w_fog_01 -->

> **CLINKER** (V.O., HER LAYER IN THE STACK)  
> *(same words; flat; slid R8 late)*  
> {w}come and PLAY with us <!-- a1_14_clink_01 -->

[R8] One more voice follows, small and too sweet: a child's.

> **FOG** (A CHILD'S VOICE)  
> *(child-pitched echo, adult performer)*  
> {w}...us <!-- w_fog_02 -->

The fog drifts toward Miss Lulla's craft tent. Its lantern is still lit inside, and the flap is closed. A card hangs beside it, in crayon: PIP IS IN.

At his FREE HUGS booth, FATHER FUZZ (40s, he), the plushie bear priest of St. Cuddles, freezes mid-reach, paws out for the next hug.

[INSERT 4: his point of view, in sepia. The kids' tent, eleven years ago tonight. In the doorway stands a cloud-shaped lady with glowing eyes. Behind her is a crowned silhouette, with no string.]

[ONE CHANGE: back on Fuzz. His paws are shaking.]

The fog stops at the tent's guy-ropes. It never reaches the tent. It turns away, toward the music.

Bonejangles plays on, bright. Then the fourth note of his tune bends [13 f] from C to B♭. MUSIC: the HOOK pivots into the RIFF on the E-E-G cell the two tunes share.

The fog pours into his ribcage: the possession inhale. His ribs stretch [10 f] and hold [5 f]. FWOOMP [SHK_FWOOMP].

Sunny pulls the egg in close, tea towel and all.

The last lanterns go out. All of them.

> **ACT OUT (08:02).** One light is left in the park: Bonejangles' ribcage, glowing purple from the inside, like a paper lantern. Everything in frame still bobs, him included. Only his skull moves differently: it turns to camera, slowly [26 f].

> **BONEJANGLES**  
> *(tiny, flat, slightly wrong)*  
> {d}...Clack. <!-- a1_14_bone_01 -->

CUT ON THE CLICK, which is the frame-0 sound of the OUT card.

**Timing.** 30.0 s. 7 words, about 3.4 s of speech: the fog line is slow and stretched at about 2.5 s, the echo 0.4 s and "...Clack." 0.5 s. Add the MUTE 40 (1.3 s), making about 4.7 s. Everything else is picture. The scene has no gag and no button except the act out: it is comic timing with the release removed. The fog never reaches the tent, and no child is ever in a frame with the fog. Layout: he plays and the boards glow 0-3.2 s · seven lanterns 4.2-5.9 s · the eyes 7.7-8.2 s · MUTE 40 at 8.4 s · the voice 9.7-12.3 s · "...us" at 12.5 s · the tent 13.2-15.4 s · FREE HUGS from 15.4 s · the INSERT at 17.1 s · the paws to 18.6 s · the ropes 18.6-20.9 s · the bend at 21.6 s · the stretch at 22.6 s and FWOOMP at 23.1 s · the egg and the last two lanterns 24.3-25.9 s · one light 25.9-28.2 s · the skull turns 28.3-29.1 s · "...Clack." at 29.5 s.

**As drawn (1 January):** twelve shots (`pilot_proof/scenes/sc27.c`).

* **Nobody looks south, so the picture does.** The camera leaves him while he plays. Violet light comes through the gaps of the boards first, then the breath, as if somebody had opened an ice box.
* **Each lantern has its own piece of the fair.** When it goes out, the tents and the faces under it go dark. Only seven go here. The eighth, and Sunny's pink "1", go out at the end.
* **In the MUTE the fog stands still too.** Only the eyes are there.
* **Pip's card.** Pip is beside Sunny at nine and is not in this scene. The card says where they are, so the fog is not walking toward just any tent.
* **At the ropes** one pair of eyes looks at the lit tent, blinks, and looks back toward the music.
* **Father Fuzz's paws** are the only thing that changes between his two pictures. In the INSERT the lady stands in the light of the door and the crown is a shadow on the canvas.
* **The fog goes round him** before it goes in, and it blows out the lanterns of the stage. From then on his ribs play the RIFF by themselves; his mallets hang still.
* **The last light** falls on the boards, the banner and the edges of the heads. Everybody bobs in time. The skull doesn't.
* The WALL motif enters under the hook, one note to each of his bars: E, F, E, B♭. The bars run on through the whole scene, so the bent note, the RIFF and the hook share one count.

---

**END OF ACT ONE**

---

## EYECATCH PAIR 1 (BREAK 1)
`SC28-SC29 · 08:02-08:12 · 0:10 · no dialogue`

### SC28 · EC1-OUT · OUT CARD: THE LANTERN (clock 21:00)
`08:02-08:07 · 0:05`

On frame 0, the act-out click, then the HEE_HEE bell. A paper lantern printed with the logo hangs with the Giggle banner behind it, and the town clock in the corner reads 21:00. Pure HaHaland. A seamless 5 s loop. MUSIC: a 2-bar cut of the theme's hook, in major. `s_ec1_out`

### SC29 · EC1-IN · IN CARD: THE LANTERN, ONE CHANGE
`08:07-08:12 · 0:05`

A 4-f hellify flash at reduced luminance. Then the same card returns with one persistent change: the lantern glows purple from the inside, like a ribcage. Deep in the background, by the banner pole, Mascotty stands, 8 px tall. MUSIC: the hook turned minor (the RIFF), resolving on the ITS_FINE sting. `s_ec1_in`

**Timing.** 10.0 s. No dialogue.

---

## ACT TWO, "21:00 (we don't do that)"
`08:12-12:27 · 4:15 · 8 beats · SC30-SC37`

*The act's shape:* stillness, then the ratings, then panic. Then the hatch in the middle of the panic, the rite's first try, the clue, and the long walk the act ends on. One truth insert (2-03); everything else is behind HaHaland's filter.

**The possessed voice.** Every possessed line is two takes with the same words: Bonejangles (`bone`) and Clinker (`clink`). The engine slides Clinker's take exactly 8 f (267 ms) late, so record her in sync with his take and never lag on purpose. Possessed, Bonejangles speaks in rhyming couplets and says "we", and rates things out of ten: always a whole number, always flat, and a comment after a number is always "Needs X."

### SC30 · 2-01 · ACT CARD / EXT. BANDSTAND - NIGHT
`08:12-08:34 · 0:22 · cap 22 · used 22`

CARD: THE MAYOR'S CLIPBOARD (CREAM window skin), as in Act One, with one change: "21:00 (we don't do that)" is now underlined twice, in a hand that shakes. `s_a2_01_card`

SFX: the HEE_HEE bell on frame 0, as on every act card. It has never sounded less appropriate.

The second underline wobbles, overshoots and stops. [HOLD 2 s]

CUT TO:

The bandstand. Every lantern in the park is out. The only light is BONEJANGLES' ribcage, glowing purple from the inside like a paper lantern.

**FC:** on the first frame of this shot his bob is already 0. Around him the crowd stands frozen mid-party: a bubble wand halfway to someone's mouth, a balloon on a very still paw.

His eye sockets go red: the left one, [R2], then the right. *Tik. Tik.*

The ribs keep playing by themselves: the RIFF in E minor, with no hands on them. His ears and ribs twitch on every frame. Nothing else on him moves.

MUSIC: the RIFF on the ribs becomes the score. Under it, a low OMINOUS bed.

In the crowd, SUNNY holds the egg in its tea towel against their chest. Sunny is the only still thing in the park that is still on purpose.

His jaw does not move. The voice comes out of the ribs, and the purple glow pulses once per syllable.

> **POSSESSED BONEJANGLES / CLINKER**  
> *(dead flat; one syllable per beat)*  
> We came on the fog, and we came for the cake. <!-- a2_01_bone_01 + a2_01_clink_01 (sync late=R8) -->

[R13: one beat of the RIFF]

> **POSSESSED BONEJANGLES / CLINKER**  
> *(same weight on every word)*  
> You left us no slice, so the whole thing we'll take. <!-- a2_01_bone_02 + a2_01_clink_02 (sync late=R8) -->

The second voice lands on "take" 8 frames after the first, and then there is only the ribs.

[BUTTON +13: something small and wrong. His skull tilts one pixel toward the cake table, with a creak.]

**Timing.** 08:12-08:34 · beat 22.0 s · **dialogue ≈ 10.3 s** (22 words, one syllable each). The couplet runs exactly 6 bars of the RIFF at 140 bpm: 11 beats, a 1-beat rest (≈ R13), 11 beats, a 1-beat rest that carries Clinker's 8-f tail. Layout: card 0-3.1 s · waking (the held fair, the eyes, Sunny) 3.1-10 s · couplet 10-20.3 s · button and hold 20.3-22 s. Fits. **As drawn (1 January):** the card is Act One's own page, with its three ticks. It stays the same page for the rest of the night: SC40, SC49 and SC53 show it again, with everything the night has done to it. The second underline shakes more than the first and runs past the last bracket. From the cut to the end everything sits on the RIFF's beats: 44 of them, and SC31 begins on the next one. First the whole fair from behind the crowd, and nothing in it moves but the light; then the faces, seen from the stage, in the middle of whatever they were doing. Each syllable pushes thin jets of fog out between the ribs. "The cake" is on the picture when it is said: two floors, and one slice has gone. "You left us no slice" is on a neighbour with the last bite on a fork, and on the word "slice" only the eyes move. All the neighbours here are grown up.

### SC31 · 2-02 · EXT. BANDSTAND - CONTINUOUS
`08:34-09:07 · 0:33 · cap 16 · used 14`

The skull turns across the crowd one pixel at a time. Wherever it points, someone's breathing stops, in a slow ripple.

In Sunny's arms the tea towel twitches. Once. Nobody sees it.

The skull reaches the cake table at the foot of the bandstand. NANA PUDDIN stands there with a pie. Beside her is MAYOR GIGGS, clipboard clutched to his bow tie, wings stopped dead.

Then, out of pure reflex, Nana cuts a slice and holds it up.

> **NANA**  
> *(by reflex, holding out a slice)*  
> ...Pie, sweet pea? <!-- a2_02_nana_01 -->

The ribs stop. MUSIC: out. [SILENCE]

> **POSSESSED BONEJANGLES / CLINKER**  
> *(a bored verdict)*  
> Six. <!-- a2_02_bone_01 + a2_02_clink_01 (sync late=R8) -->

[R8]

> **POSSESSED BONEJANGLES / CLINKER**  
> *(flatter still)*  
> {d}Needs salt. <!-- a2_02_bone_02 + a2_02_clink_02 (sync late=R8) -->

The words just appear: no type-on, no bounce. The slice droops one pixel.

[15 f] The Mayor snatches a cupcake, shakes skull sprinkles over it (*shk-shk-shk*) and holds it out with both hands, hopefully.

> **POSSESSED BONEJANGLES / CLINKER**  
> *(verdict)*  
> Four. Too pink. <!-- a2_02_bone_03 + a2_02_clink_03 (sync late=R8) -->

[15 f] He drops the cupcake, whips out his speech (all three pages) and holds it up, title first: WELCOME SPEECH.

> **POSSESSED BONEJANGLES / CLINKER**  
> *(final)*  
> Two. <!-- a2_02_bone_04 + a2_02_clink_04 (sync late=R8) -->

[R13] The Mayor lowers the speech. Slowly. All the way down.

[BUTTON +13] Nana looks at the Mayor's speech, lowered all the way. Then at her slice. She draws the slice in a little closer.

> **NANA**  
> *(to her slice; quietly winning)*  
> ...Six. Beat your speech. <!-- a2_02_nana_02 -->

[R21] Nobody moves. Then one note comes back from the ribs. Then another. The RIFF starts again, slow as a music box winding up, and speeds up with every note. Each note, the crowd's eyes go a little wider [!RIPPLE].

The ribcage swells like a lantern filling with breath: 10-f stretch, then a 5-f hold with a 1-px jitter...

SMASH CUT TO:

**Timing.** 08:34-09:07 · beat 33.0 s · **dialogue ≈ 7.2 s** (14 words, including four 8-f Clinker tails). Layout: the stare-down 0-12 s · Nana's offer and the ratings run 12-24.5 s · the button 24.4-26.0 s · R21, then the RIFF's accelerating return and the swell 26.0-33 s. The ratings run is unscored, from the ribs stopping to their first note back (≈ 11.5 s). Reading of "offers 15-16 f apart": each offer starts 15-16 f after the previous rating ends. **As drawn (1 January):** the RIFF goes on from SC30 without a seam and breaks off in the middle of its ninth bar. It is cold where the fog came from, so everybody has a small cloud at the mouth. Where the skull looks it is a little red, and where it is red the clouds stop, one neighbour after the other. Nana's arm cuts the slice by itself; the rest of Nana has not moved. The verdicts stand over the one who is judged or over him: no voice is louder than another. The cupcake lands on the cloth. The speech shows its title, WELCOME SPEECH, and as it goes down it uncovers the Mayor's face. The notes that come back follow a fixed curve: each comes 16 % sooner than the one before, and every one of them makes every eye a little wider.

### SC32 · 2-03 · EXT. FUN FAIR - NIGHT
`09:07-09:37 · 0:30 · cap 35 · used 35`

FWOOMP (`SHK_FWOOMP`). The ribcage lets the breath out, and the RIFF crashes back in at swing tempo (dial S2). Every frozen clock in the crowd thaws at once, at double speed. [PANIC ALL]

Panic, on an accelerating curve. Citizens flee in every direction except toward the Wall, each flicking off a sweat drop every third frame.

> **CROWD**  
> *(walla, running)*  
> Fudge! FUDGE! <!-- w_giggle_03 -->

At the cake table the Mayor throws both arms up, beaming the beam of a man in charge.

> **MAYOR**  
> *(arms up, beaming; diving on "under")*  
> Everybody stay calm! I'll be under here. <!-- a2_03_mayor_01 -->

On "under" he dives under the cake table in a smear of wings. The tablecloth drops shut behind him. [R8]

> **MAYOR** (O.S.)  
> *(from under the tablecloth; squeaky)*  
> Being calm! <!-- a2_03_mayor_02 -->

The tablecloth trembles. His tail fan pokes out the back, quivering.

From between the ribs come PUFF DEMONS. They pop out like popcorn: one, two, then dozens. Each is a fist-sized purple puff with stubby horns, red eyes and far too many teeth. They spill down the bandstand steps into the fun fair. DEMON SQUEAKS.

> **CROWD**  
> *(polite panic)*  
> Single file, please! <!-- w_giggle_04 -->

Nobody goes single file. A citizen trips flat and waves the others on, nobly.

> **CROWD**  
> Leave me! Save the cupcakes! <!-- w_giggle_05 -->

THE TEACUPS. Empty now, still turning, and then turning backwards. TEACUPS WHIRRING IN REVERSE.

> **CROWD**  
> Not the teacups! <!-- w_giggle_06 -->

A Puff Demon bounces into the nearest cup. It gets sucked down, spinning, and sprays out of the top as CONFETTI: pink, gold, one little heart. It's pretty.

[TRUTH 4: on the RIFF downbeat, the same wide shot as it really is. The cup goes through the demon like a blender: a red spiral of fur, meat and teeth whirls up the rim, with one eyeball riding it round. A WET SHRED owns the audio.] **FC:** the wide holds the teacups and the empty fair. No child is in frame, and the red stays inside the cup.

[ONE CHANGE: the inside of that teacup is red, and it stays red.]

[+2 f] *Plip.* One drop. [R8] The nearest Puff Demon peers over the rim into the red cup, and gulps.

MUSIC: the RIFF re-enters on the grid.

THE ABSOLUTELY NOT SCARY HOUSE. SIGN: NOTHING INSIDE! (we checked) —Mayor `s_a2_03_house_sign`. In its windows every cardboard ghost turns to face the Wall [!RIPPLE]. *Fwip-fwip-fwip.*

> **CROWD**  
> Is this the weather?! <!-- w_giggle_07 -->

EXT. BANDSTAND - CONTINUOUS

**FC (standards):** a new `scene=` starts here, at the bandstand. The teacups scene above holds the truth insert and no child (seen or heard); this one holds Pip and no gore, and the red cup is never in it. That way the engine's per-scene `STD-KIDS` lint and the bible's per-frame rule (hard limit 3) both pass.

A GUST of fog slams into the bandstand. The boards over its south half tear loose (CLATTER, CLATTER, CLATTER) and cartwheel off into the dark. Under them is a wooden crate, stencilled MINGLE · DO NOT OPEN, with a small stencilled rocket under the words. `s_a2_03_crate`

In the background of the same wide, with no cut to it, the gust snaps a lantern string. One unlit lantern lifts free and starts to float. It is tagged LOST PROPERTY in crayon, with Sunny's "1" hanging from it.

PIP'S OWN SHOT, framed off the teacups: no teacups, no demons, no fog in it. PIP pops up from behind a hay bale, the Junior Festival Patrol sash askew. They hold MR. FLOPS up so he can see too. Ears straight up.

> **PIP**  
> *(pure joy, full chest)*  
> {big}FIREWORKS!{/} <!-- a2_03_pip_01 -->

A WIDE OF THE STAMPEDE, with no Pip and no teacups in it. Every runner stops mid-stride, plants a foot and turns to face camera-left [!RIPPLE].

> **EVERYONE**  
> *(in unison, exasperated)*  
> NOT NOW, PIP. <!-- w_giggle_02 -->

They set off again at exactly the speed they stopped. In the foreground of the same wide, two citizens reach the gap between two hay bales at the same moment, stop dead and bow to each other. The stampede piles up behind them.

> **CROWD** (ONE CITIZEN)  
> *(very polite)*  
> After you! <!-- w_giggle_08 -->

> **CROWD** (THE OTHER)  
> *(politer)*  
> No, after YOU! <!-- w_giggle_10 -->

Above their heads, in the background, the LOST PROPERTY lantern drifts off into the dark, toward the Wall. Nobody notices. The bow is the foreground gag, so the audience is looking the wrong way too.

The camera cranes up over the stampede and finds the one figure in it who isn't moving: Sunny, in the middle, holding the tea-towel bundle to their chest. The crowd splits around them like water round a stone.

**Timing.** 09:07-09:37 · beat 30.0 s · **dialogue ≈ 12.2 s** (35 words, at the cap: the Mayor 9 words in two files ≈ 3.6 s plus the R8 between them, Pip 0.8 s, the unison 1.0 s, seven walla shouts ≈ 6.8 s laid over the action). Layout: FWOOMP and panic 0-1 s · the Mayor's dive 1-4.8 s · the Puff Demons 4.8-8 s · the teacups and the truth insert 8-13 s · the Not Scary House 13-16 s · the gust, the crate and the lantern 16-20 s · Pip 20-21 s · "NOT NOW, PIP." 21-23 s · the bow in the gap, with the lantern drifting behind it, 23-25 s · the stampede finds Sunny 25-30 s. **As drawn (31 December**, `pilot_proof/scenes/sc32.c`**):** the gust, the crate and the lantern are one picture now. The boards leave in three clatters on the right; when it is quiet again, the string breaks on the left. In every later scene the south half stands open, with the crate in it. Pip has the crayon behind one ear. The lantern now drifts through the "After you!" picture where it can be seen (it used to be above the frame).

### SC33 · 2-04 · EXT. FUN FAIR, THE STAMPEDE - NIGHT
`09:37-10:12 · 0:35 · cap 1 · used 1`

CLOSE ON SUNNY. The stampede streams past behind them. The tea towel slips, and there is the EGG, with this morning's hairline crack.

It wobbles. Every 6 frames: *tock... tock... tock.* Sunny's ears go up.

A Puff Demon bounces off Sunny's shoulder. Sunny doesn't move.

Every 3 frames: *tocktocktocktock.*

On the RIFF's downbeat, it hatches. FLASH (white, 3 f max, reduced luminance). The two halves of shell fall away, and there are two glossy eyes.

[HOLD 21] [MUTE 29] The score drops out. Behind Sunny the chaos goes on in perfect silence: citizens running, demons bouncing, a cupcake tumbling end over end, none of it making a sound.

[f21] The smallest speech bubble in the show.

> **PET**  
> beep. <!-- a2_04_pet_01 -->

CAPTION: [beep.]

[R8, f29] SUPER (it appears; it does not type): ...it's fine. `s_a2_04_fine` MUSIC: the ITS_FINE sting under it.

The nearest Puff Demons flinch [!RIPPLE].

Far off on the bandstand, the possessed bandleader turns. His whole skull rotates toward Sunny, stiff, with no squash. The purple ribs point at the pet like a lamp.

[R13]

> **POSSESSED BONEJANGLES / CLINKER**  
> *(flat, and completely sincere)*  
> ...Ten. <!-- a2_04_bone_01 + a2_04_clink_01 (sync late=R8) -->

MUSIC: the RIFF re-enters on the grid, and the stampede's sound floods back in.

Sunny and the pet look at each other for the first time. Sunny's ears come down around it like a hood. [HOLD 26] No gag.

The pet climbs Sunny's arm in two plush hops and settles on Sunny's head, between the ears. It fits exactly. Without looking down, Sunny scoops the two halves of shell into the tea towel and tucks the bundle under one arm, the way you keep a ticket stub. (They go on the cottage windowsill in T-1.)

Around them the swarm now leaves Sunny a perfect circle of room, like rain round an umbrella. One brave Puff Demon creeps up behind them. The pet turns its head and looks at it. Just looks. The demon backs away very slowly, the way you back away from a bee.

[BUTTON +13: it backs into a hay bale. *Poff.*]

Sunny turns toward the bandstand. Two figures are pushing through the crowd toward its steps.

**Timing.** 09:37-10:12 · beat 35.0 s · **dialogue ≈ 1.2 s** ("beep." ≈ 0.2 s, "...Ten." ≈ 0.7 s plus the 8-f tail). The signature gag: no walla or dialogue over the mute. Layout: the wobbles 0-10 s · the hatch at 10.0 s, with "beep." at +21 f and the caption at +29 f · the flinch, the turn, R13 and "...Ten." 10-14 s · the aftermath 14-35 s: the look, the climb and the circle of room with no scripted gag for about 9 s, then the brave demon, the button and the turn to the bandstand.

### SC34 · 2-05 · EXT. BANDSTAND STEPS - NIGHT
`10:12-10:40 · 0:28 · cap 48 · used 48`

The crowd has regrouped at a safe distance: behind hay bales, behind the cake table, behind each other. The cake table's tablecloth glows faintly, in the shape of a turkey's tail fan. Behind the table is Nana, and behind Nana are Pip and Mr. Flops. Pip stays behind an adult and well out of reach for the rest of the act, and the fog keeps to the fair, away from the steps.

FATHER FUZZ, plush bear priest of St. Cuddles, comes through the crowd at a youth-group leader's trot, a satchel bouncing on his hip.

> **FUZZ**  
> *(trotting; cheerful, urgent)*  
> Pardon me! Clergy! Coming through! <!-- a2_05_fuzz_03 -->

Citizens step aside for him, and several hug him on the way past. He hugs each one back without breaking stride. DR. BLOOM follows at a walk: a ghoul in pastel scrubs.

> **BLOOM**  
> *(behind him, flat)*  
> Doctor. Move. <!-- a2_05_bloom_03 -->

The crowd parts for her instantly, and a little further than it needs to.

They reach the steps. Sunny arrives at the bottom, the pet on their head. Up on the bandstand, possessed Bonejangles stands as he has all act: dead still, ears twitching every frame, the ribs playing the RIFF on their own.

Bloom climbs, takes his wrist bone between two fingers, and holds up one finger of her other hand at the ribs.

The ribs stop mid-bar. MUSIC: the RIFF ducks out.

Silence. She checks a pastel fob watch. *Tik. Tik. Tik. Tik.* Her lips move as she counts. Fuzz waits. The crowd waits. Two red eye sockets slide down to look at her hand. She does not look up.

> **BLOOM**  
> *(clinical)*  
> No pulse. <!-- a2_05_bloom_01 -->

[R8]

> **BLOOM**  
> *(dry; the tiniest smile)*  
> Relax. He's a skeleton. He never has one. <!-- a2_05_bloom_02 -->

She lets go. The ribs take up the RIFF again, sulkily, from where they stopped.

Fuzz kneels at the rail and takes three candles from his satchel. He sets them down 15 f apart, each one landing with a TINK and a `SHK_TAP` [3x@15]. Three small gold flames, the only warm light in the park.

MUSIC: the FUZZ hymn motif enters, small, under the RIFF.

> **FUZZ**  
> *(steady, teaching)*  
> Three steps: a beat, holy water, and its real name. Three candles, three tries. <!-- a2_05_fuzz_01 -->

On "Three tries." he nods at each candle in turn. Then he rolls up his plush sleeves.

> **FUZZ**  
> *(gentle; means every word)*  
> A demon's just a scared thing in a loud coat. You help it take the coat off. <!-- a2_05_fuzz_02 -->

This is played straight. The candlelight holds on his face. Nobody laughs.

[BUTTON +13: the ribs answer him with three lazy notes in minor, stepping down: the musical version of a yawn.]

**Timing.** 10:12-10:40 · beat 28.0 s · **dialogue ≈ 18.5 s** (48 words at ≈ 2.7 w/s; Bloom slower). Layout: the entrance 0-3.5 s · the wrist 3.5-4.5 s · the pulse check, unscored, 4.5-11.5 s (four tiks, then Bloom's two lines, 6.6-11.0 s) · the candles 12-13.5 s · "Three steps..." 13.5-18.7 s, the sleeves under the end of it · the creed 19.0-25.3 s · R13, the yawn and a hold 25.7-28 s. It fits, but it is full. If the animatic runs long, take the time from the candles, never from the creed.

### SC35 · 2-06 · EXT. BANDSTAND - NIGHT
`10:40-11:20 · 0:40 · cap 12 spoken (+ a sung phrase) · used 10 (+ 12 sung)`

TRY 1.

Fuzz plants himself at the top of the steps, square to the possessed, the candles at his back. Arms flung wide: a bear about to hug a building. Bloom stands a step below.

> **FUZZ**  
> *(full chest, arms wide, no wink)*  
> THE POWER OF CUDDLES COMPELS YOU! <!-- a2_06_fuzz_01 -->

It types out big, every "!" flashing every 3 f. The score ducks under him.

[R13]

> **POSSESSED BONEJANGLES / CLINKER**  
> *(tiny, instant)*  
> ...One. <!-- a2_06_bone_01 + a2_06_clink_01 (sync late=R8) -->

The words are the size of a crumb.

[R8] Fuzz's arms stay wide, and so does his smile.

> **FUZZ**  
> *(undimmed)*  
> One's a start! <!-- a2_06_fuzz_03 -->

THE RHYTHM. Fuzz claps on two and four, on the 140 bpm grid, and sings the first phrase of the St. Cuddles hymn, bright and in major. He claps alone. Nobody in the crowd joins in.

> **FUZZ**  
> *(SUNG: major; clapping on 2, 4)*  
> Come in close, come in close,  
> hold the one who's frightened most. <!-- a2_06_fuzz_02 -->

Bar by bar, the ribs answer him with the same notes in minor, a hair behind, and the gap keeps growing:

* **Bar 1:** "Come in close," on the grid. The ribs echo it in minor.
* **Bar 2:** "come in close," 2 f late. His claps start chasing the ribs.
* **Bar 3:** "hold the one who's," 5 f late. His ears pin back. He sings louder. It doesn't help.
* **Bar 4:** "frightened most," 8 f late, and it comes out of him in minor. He hears it, and his ears go down.

The ribs play the phrase once more on their own, perfectly, in minor, to show him how it's done.

KAZOO: three notes, 15 f apart, stepping down [3x@15].

The first candle goes out with a red flash (local to the candle, 3 f max, reduced saturation) and a thread of smoke.

FAIL x1 SLAMs in from 2.0x. `SHK_STAMP`. The FAIL sting. `s_a2_06_fail`

[BUTTON +13: under the cake table, a plump little hand reaches out and pulls the tablecloth down another inch.]

Fuzz looks at the dead candle. His paws, still mid-clap, are shaking, the way they shook at his FREE HUGS booth. He presses them together, flat, until they stop. Bloom sees it and says nothing. [HOLD 21]

Two gold flames are left on the rail. The ribs pick the RIFF back up, easy, like a victory lap, as the camera drifts down to the boards at the bandleader's feet.

**Timing.** 10:40-11:20 · beat 40.0 s · **spoken dialogue ≈ 4.2 s** (10 words: the battle cry ≈ 2.4 s, "...One." ≈ 0.9 s with its tail, "One's a start!" ≈ 0.9 s) **plus the sung phrase ≈ 6.9 s** (4 bars at 140 bpm, inside the duel). Layout: the stance 0-2 s · the cry, the rating and the comeback 2-7 s · the duel (4 sung bars, 4 answered bars and the ribs' solo bar) 7-22.5 s · the kazoo, the candle and FAIL 22.5-25.5 s · the button 26 s · the paws 27-34 s · the victory lap 34-40 s.

### SC36 · 2-07 · EXT. BANDSTAND BOARDS - NIGHT
`11:20-12:00 · 0:40 · cap 59 · used 59`

The ribs stop. MUSIC: out. There is no score while the bones write: only the chalk.

Possessed Bonejangles folds down to the boards in one stiff hinge, like a ruler. One finger bone touches the wood, and chalk dust falls from it. He writes at a constant speed, with no easing, and the camera reads it over his shoulder.

CHALK, on the boards (written, never spoken aloud): `s_a2_07_poem`

*Down by the Wall where the pumps go clink,*

SFX: CHALK SCRAPE. After "clink", from far off beyond the Wall, a faint, real *clink* answers. CAPTION: [a faint clink, beyond the Wall]

*we work all night, and we-*

The chalk stops mid-word.

[STILL 13] Every idle clock in frame stops, even the twitching.

> **POSSESSED BONEJANGLES / CLINKER**  
> *(rating its own poem; unimpressed)*  
> ...Three. Needs an ending. <!-- a2_07_bone_01 + a2_07_clink_01 (sync late=R8) -->

MUSIC: the low OMINOUS bed creeps back in under them.

Behind Nana's apron at the foot of the steps, Pip leans out, ears turned toward the Wall. Mr. Flops leans out too.

> **PIP**  
> *(quick, quiet, very sure)*  
> Something over the Wall keeps going clink. Like in the poem. <!-- a2_07_pip_01 -->

Nana is looking at the chalk the way she looks at a cake that's sunk.

> **NANA**  
> *(slow; remembering)*  
> Last Mingle, somebody gave my pie a six. <!-- a2_07_nana_01 -->

[R8]

> **NANA**  
> *(the warmth drops out)*  
> Said it needed salt. The CHEEK. <!-- a2_07_nana_02 -->

Fuzz looks at the two candles left, and the light comes back into his face.

> **FUZZ**  
> *(quick; hope rising)*  
> If we find out its name, we can send it home! <!-- a2_07_fuzz_01 -->

> **NANA**  
> *(steady, sure)*  
> Everybody signed my sheet. It's in my recipe tin. <!-- a2_07_nana_03 -->

The tablecloth lifts an inch: two eyes and a moustache.

> **MAYOR**  
> *(from under the table; small)*  
> ...And where's the tin? <!-- a2_07_mayor_01 -->

> **NANA**  
> *(already going)*  
> On my stall. I'll get it. <!-- a2_07_nana_05 -->

She gets one step. Pip, Mr. Flops tight under one arm, has caught hold of her paw.

Nana looks down. She doesn't say anything. She lets Pip keep it, and stays.

Everyone turns [!RIPPLE] toward the far side of the fair, where the stall is.

MUSIC: the RIFF returns, low.

PUSH IN across the whole dark fun fair to the BAKE TENT on the far side, its bunting hanging limp. Between here and there, in the fog, in the teacups and in the dark under every stall, are red eyes. They blink pair by pair at R8 intervals, like a string of lights coming on wrong. The push-in ends at the tent's open flap. At the back of a stall, very small, stands a square tin with a pie on its lid. **FC (standards):** the push-in starts past the group, so no child is in it; the red teacup's inside stays dark (eyes only).

[NO BUTTON]

**Timing.** 11:20-12:00 · beat 40.0 s · **dialogue ≈ 23.6 s** (59 words; Nana at about 2.4 words a second, Pip at 1.3x tempo). Layout: the ribs stop 0-0.6 s · the chalk, unscored, 0.6-8.2 s, about 9 characters a second as drawn, with the Wall's clink at about 5.1 s, right after the comma · STILL 13 · the rating 9.0-11.2 s · Pip 11.6-14.8 s · Nana 15.2-18.6 s, R8, 18.9-21.3 s · Fuzz 21.7-25.4 s · Nana 25.6-29.5 s · the Mayor 29.9-31.2 s · "On my stall. I'll get it." 31.4-33.6 s · the step, Pip's paw and the look down 33.6-35.4 s · the turn, and the push-in, 35.4-40.0 s. **Shorter on 30 December:** the October words were 74, about ten seconds more than the beat has. **Why Sunny goes (story pass F3):** the tin is the one from 1-09, still on the stall. Nana would fetch it herself, but Pip has her paw. So in 2-08 it is Sunny who steps down. Pip's paw in Nana's comes from the pictures of 3 December (`pilot_proof/scenes/sc36.c`). In those pictures Nana also says "I know her." and "What did you call her?"; the script keeps "somebody" and "its name", because "That was a PERSON." belongs to 107. The scene was drawn again on 31 December and has these words. **As drawn:** under the tablecloth there are two eyes and a beak (the approved Mayor has no moustache). There are thirteen pairs of eyes, eight frames apart; the last two are at her own stall, beside the tin.

### SC37 · 2-08 · EXT. WHACK-AN-IMP BOOTH - NIGHT
`12:00-12:27 · 0:27 · cap 0 · used 0 (plus "beep.")`

Sunny stands at the edge of the bandstand, the pet on their head. Sunny looks at the tent. [R8] At the eyes. [R8] Back at the tent.

Sunny steps down off the bandstand, into the dark.

Halfway there stands the WHACK-AN-IMP booth. As Sunny passes, its plastic imps pop up out of their holes [!RIPPLE], see the fog, and pull their lids shut over their heads, one after another, 2 f apart. *Clack clack clack clack clack.* One lid lifts a crack, sees Sunny, and shuts again. *Clack.*

On the counter, under its own caged work lamp (the one light on this side of the fair that still works), sits RIVET'S PRIZE CASE: welded steel, rivets the size of buttons, and a lid you could stand on.

MUSIC: the RIFF drops out.

The camera tilts down into the case (13-f smoothstep). On purple velvet lie three prizes, each with a tag, and each tag holds for its reading time:

* A BUBBLE WAND. Its tag says BUBBLE WAND. `s_a2_08_tag_wand`
* The PUMP SHOTGUN: a bath-house bellows, a length of drainpipe and a bike bell, welded into something you would not want pointed at you. Its tag, PARTY PUMP, is pinned over an older one that reads SLAUGHTER. `s_a2_08_tag_pump`
* A WELDED SAW. PURRING SAW, pinned over MEATCLEAVER. `s_a2_08_tag_saw`

A SIGN is taped to the glass in a blunt hand: TOP PRIZE. Please don't. —R `s_a2_08_sign`

MUSIC: the RIVET motif (G mixolydian, plus an anvil hit), a 2-bar sting under the sign. Then silence.

Sunny looks at the case. At the tent. At the case.

Sunny's paw goes onto the glass: a 6-f pull back, a 3-f press and an 8-f settle, the pad squashing flat on the contact frame [SQUASH 4 f].

[R13]

On Sunny's head, the pet looks down at the prizes.

> **PET**  
> beep. <!-- a2_08_pet_01 -->

CAPTION: [beep.]

> **ACT OUT (12:27).** One candle is out and two are left. The only name that might work is in a tin across a fair full of red eyes. A paw is on the glass. "beep." The glass cracks on frame 0 of the OUT card.

**Timing.** 12:00-12:27 · beat 27.0 s · **dialogue ≈ 0.2 s** ("beep."). Layout: the looks 0-3 s · the walk and the imps 3-8 s · the case, with the RIFF out, 8-10 s · the three tags 10-17 s (the wand 1.5 s, the pump 2.8 s, the saw 2.7 s) · the sign and the RIVET sting 17-20.5 s · silence, the looks and the paw 20.5-24.5 s · R13 · "beep." at ≈ 25 s · hold to the cut at 27.0 s. Unscored ≈ 15 s.

---

**END OF ACT TWO**

---

## EYECATCH PAIR 2 (BREAK 2)
`SC38-SC39 · 12:27-12:37 · 0:10 · no dialogue`

### SC38 · EC2-OUT · OUT CARD: THE EGGSHELLS (CLOCK 21:40)
`12:27-12:32 · 0:05`

SFX: on frame 0, the prize-case glass CRACKS (the act out's sound). Then the HEE_HEE bell.

Two eggshell halves hang from the lantern string like two tiny lanterns. Between them is a tiny "beep." bubble: text only, no sound. `s_ec2out_bubble` In the corner the town clock reads 21:40. Pure HaHaland. A seamless 5 s loop.

MUSIC: the theme's hook in major, 2 bars.

### SC39 · EC2-IN · IN CARD: THE EGGSHELLS, ONE CHANGE
`12:32-12:37 · 0:05`

[FLASH: hellify, 4 f, reduced luminance, Harding-checked]

The same card, with exactly one change: a tiny Puff Demon sits in the second shell, where the pet would be, and beeps, lower. SFX: the piezo beep pitched down, a demon's copy. It is a sound effect, not one of the pet's gag beeps. CAPTION: [a lower beep]

MASCOTTY stands in the deep background, 8 px tall, at the same depth as in EC1-IN.

MUSIC: the RIFF, resolving on the ITS_FINE sting.

---

## ACT THREE, "22:00 ~~Bedtime!~~ weather"
`12:37-16:52 · 4:15 · 7 beats · SC40-SC46`

*The act's shape:* filter, filter, truth (a rule of three across 3-01, 3-02 and 3-03); the whiplash to silence on the steps (protected hold 1 of 3); the truth again, and the REWIND; then the tin, and the name nobody can say. This is the gore act: two truth inserts and 70 s of first person, all of it on demons, with no child in any of those frames. First person has no voice in it. In the two first-person scenes, `[~f260]` is a frame count from the start of that scene at 30 fps.

*Carried over from Act Two:* the Mayor has been under the cake table at the foot of the bandstand since 2-03; the inside of one teacup is red; Rivet's prize case stands open, its glass cracked; the chalk poem is still on the boards; two of Fuzz's three candles are lit; Fuzz's satchel holds the holy water.

### SC40 · 3-01 · ACT CARD / EXT. FUN FAIR - NIGHT (CUTE MODE)
`12:37-13:27 · 0:50 · elastic ±20 s · cap 6 · used 6`

CARD: THE MAYOR'S CLIPBOARD (CREAM window skin), the same page as Act One's. The pen stops on the last line, *22:00 Bedtime!*, and crosses out *Bedtime!*: one hard stroke, [R5] then two more. Above it, in the same shaking hand, smaller, as if it doesn't want to be overheard: *weather*. `s_a3_01_card`

SFX: the HEE_HEE bell on frame 0. The pen scratches.

[HOLD 1 s]

CUT TO:

POP: the first bubble, on the HOOK's downbeat (the cut's frame-0 sound).

THE FUN FAIR, CUTE MODE: a flat side view, like a platform game. Every lantern has been dark since nine, but HaHaland's filter makes even this cute: the dark is a soft lilac, and the PUFF DEMONS bouncing between the stalls are round as gumdrops. Dozens of them. Red eyes, far too many teeth.

MUSIC: the cute arrangement of the HOOK (dial S1). Glockenspiel and music box, much too sweet for the situation.

SUNNY marches in from screen-left, the pet riding on their head between the ears. Behind them, Rivet's prize case stands open, its glass cracked, the velvet empty. In Sunny's paw: the BUBBLE WAND. Slung across their back on a strap: the PUMP SHOTGUN and the WELDED SAW, tags fluttering. PARTY PUMP. PURRING SAW.

Every bubble the wand makes glows a little, like a lamp. Sunny is bringing the only light.

**WAVE 1** (4 bars). Demons squeak out from under a stall. Sunny swings the wand on the beat, like a conductor. A stream of bubbles, and each one swallows a demon whole. Inside, the demons press their faces to the film, offended. The bubbles float up. On every second beat one POPs (hit-stop 2 f, a POP shake, SPARKLE) into a cartoon heart and a puff of plush stuffing, which drift down like snow. The pet nods along on every pop.

Bar 3, on a pop's beat:

[TRUTH 4: the same bubble as it really is. The demon bursts like a water balloon, and out of the burst drops an anatomical heart, still beating. A WET POP owns the audio.] **FC:** no child in frame. The red stays inside the burst.

[ONE CHANGE: on the grass, among the cartoon hearts, one is beating.] [+2 f] *ba-dum.* [R8] The pet looks down at it.

Sunny steps carefully over it and keeps marching. `[ELASTIC: wave tail]`

**WAVE 2** (4 bars). Past the TEACUPS, still turning backwards. The red one is still red. Demons spill out of the cups at Sunny. Bubble, bubble, bubble. Pop, pop, pop, on the beat.

On a pop's beat:

[TRUTH 4: a Bubble Wand hit as it really is. The film snaps tight round the demon like cling wrap and keeps on shrinking. The bubble fills with red, and splits. A WET POP owns the audio.] **FC:** no child in frame. The red stays inside the bubble.

[ONE CHANGE: the wand's next bubbles come out faintly pink.] [+2 f] *blip.* [R8] Sunny looks at the wand. Blows one more. Pink. Sunny carries on.

THE HOOK-A-DUCK, the tub from 1-04. At the back, the duck nobody knows still faces the Wall. In the middle, up to her eyes in the water, STEAMY is hiding, a rubber duck balanced on her head for camouflage.

A bubbled demon drifts across the tub at exactly hook height.

Steamy's hook pole rises out of the water by pure reflex and catches the bubble by one stubby horn, the way you'd hook a duck by its ring. She lifts it to eye level. The demon looks at her through the film. She looks at the demon. [R13]

> **STEAMY**  
> *(the same little tune, smaller)*  
> ...Nope. Don't know that one either. <!-- a3_01_steamy_01 -->

[BUTTON +13: the bubble pops in her face: one heart, one puff of stuffing. She sinks slowly back under until only the duck on her head shows. *Blub.*]

**WAVE 3** (4 bars) `[ELASTIC: the whole wave]`. The thickest swarm yet, between Sunny and the far side of the fair. Sunny conducts it: a blizzard of bubbles, a pop on every beat, hearts and stuffing coming down like a snow globe shaken hard. The last demons break and flee, squeaking, toward the BAKE TENT, bouncing over each other to get there first.

`[ELASTIC: tail]` The camera trucks right with Sunny through the falling hearts, past Fuzz's FREE HUGS booth, empty, its sign hanging by one corner. Ahead, the demons are piling onto the bake tent's roof.

**Timing.** 12:37-13:27 · beat 50.0 s · **dialogue ≈ 2.5 s** (6 words). **As drawn (1 January):** the card is the same page. "weather" stands beside the crossed-out word, not above it, a letter at a time, and no two letters stand on the same line.
* Layout: card 0-2.5 s · entrance 2.5-6 s · wave 1 6-12.9 s (4 bars at 140 bpm; insert at ≈ 10.3 s) · its tail 12.9-16.3 s · wave 2 16.3-23.2 s (insert at ≈ 20.6 s) · Steamy 23.2-30.5 s (the line at ≈ 26.6 s, the button at ≈ 29.6 s) · wave 3 30.5-37.4 s · tail 37.4-50 s.
* **The trim** takes wave 3 (6.9 s) and up to 13 s of the tails, so the shortest version is 30 s. Both inserts and Steamy survive every cut.
* The only joke is Steamy. The inserts' returns are the switch, not gags.

### SC41 · 3-02 · EXT. BAKE TENT - NIGHT
`13:27-13:42 · 0:15 · cap 0 · used 0 (plus "beep.")`

SQUELCH on frame 0.

THE BAKE TENT. Over the flap, in bunting letters: BAKE TENT. `s_a3_02_tent_sign`

On the roof the fleeing demons pile into a tower, one on top of another (*squelch, squelch, squelch*), and run together like wet dough into ONE BIG PUFF, three times the size, perched on the ridge pole. The canvas sags under it. Hell drips and never wobbles: it doesn't bounce once. A rope of drool lowers from its mouth to the grass. *Plap.*

Two red eyes the size of pie dishes roll down to Sunny.

Sunny blows a bubble at it. It bounces off. *Bwip.* [15 f] A bigger one. *Bwoop.* [15 f] The biggest yet. *BWOMP.* [3x@15] The Big Puff doesn't so much as wobble. The third bubble sails away over the fair and pops somewhere far off, very small. *pip.*

The look chain, R8 apart:
* Sunny looks over their shoulder at the Pump Shotgun.
* [R8] The pet leans forward over Sunny's brow and looks at Sunny, upside down.
* [R8] Sunny looks at the camera. [HOLD 8: into the lens]

> **PET**  
> beep. <!-- a3_02_pet_01 -->

CAPTION: [beep.]

Sunny drops the wand. The shotgun swings round in a 3-f smear into both paws. Sunny pumps it.

SFX: *SQUEAK*: a rubber-duck squeak out of the bath-house bellows. It is the filter's sound, and the last cute sound in the act. CAPTION: [squeak]

[SCRATCH] The camera brakes (`TW_BRAKE`, `SHK_BRAKE`). The HOOK tape-stops over 5 f. Then 14 f of silence.

Sunny pumps it again.

SFX: CHK—

SMASH CUT TO: (in the gap between the two halves of the CHK-CHK)

**Timing.** 13:27-13:42 · beat 15.0 s · **dialogue ≈ 0.2 s** ("beep.").
* Layout: the stack 0-6 s · three bubbles 6-8 s (15 f apart) · the eyes and the drool 8-9.5 s · the look chain 9.5-11.3 s · "beep." at ≈ 11.5 s · the wand drops and the shotgun swings round 11.8-13.6 s · squeak at 13.6 s · SCRATCH and silence 13.7-14.4 s · CHK— at ≈ 14.7 s, and the cut at 15.0 s lands between the two halves of the sound.
* This scene plays the act's one SCRATCH. 3-03 opens on the second half of the CHK-CHK, so the scratch isn't heard twice.

### SC42 · 3-03 · INT. THE ABSOLUTELY NOT SCARY HOUSE - NIGHT (FIRST PERSON)
`13:42-14:22 · 0:40 (1,200 f) · first person · cap 0 · used 0`

FIRST PERSON. For 40 seconds we are Sunny's eyes. (This is the trailer's s10 raycaster, re-staged for 16:9.)

—CHK, on frame 0: the truth's half of the pump. On it comes the hell slide (chromatic, falling) as HELLIFY rots the palette pixel by pixel over 21 f, from pastel down into the HELL and BLOOD ramps.

Ahead is the front of THE ABSOLUTELY NOT SCARY HOUSE, a smiling cartoon ghost painted over the door. The sign: NOTHING INSIDE! (we checked) —Mayor `s_a2_03_house_sign`. The rot crawls across its letters while we read it. [≈ 2 s]

The barrel of the Pump Shotgun rises into the bottom of frame. The door creaks open on dark.

MUSIC [~f39]: the insert song: "Doomtastic Times", TV size, in its DOOM-side arrangement. It comes in on the last two bars of the pre-chorus, "Knock, knock, knock! Come out!", sung sweetly over detuned guitars, as the door creaks open.

[~f135] [SLAM] On the chorus's downbeat THE HUD slams up into the bottom of frame, a 32-px strip:
* hearts on the left: three;
* shells on the right: eight;
* in the centre slot, the pet's face in LCD green, glancing left, right, left;
* the weapon plate: PARTY PUMP;
* under it, a tiny plate: RIP AND TEAR... GENTLY;
* and the mode label: GORE: BRUTAL. `s_a3_03_hud`

[HOLD 8] GORE: BRUTAL sits there in red.

[SLAM, stamp: 4 f] A round sticker slaps over it: a doily edge, a smiling rubber stamp, HELLVILE PARK BOARD OF DECENCY (approved). `s_a3_03_sticker` The pet's face looks down at it.

[13 f] A Puff Demon pops up from behind a cardboard tombstone, squeaking, all teeth.

[~f160] BLAM. [HIT-STOP 2] `SHK_SHOTGUN`. The muzzle flash stays on the barrel. The demon comes apart: red mist, gibs, a loose eyeball. Inside the blast there's a paper RIP: the sticker tears off the HUD in a spray of red, flutters down the lens end over end and drops out of frame. On the same frame the plate flips: PARTY PUMP → SLAUGHTER. The label underneath still says GORE: BRUTAL.

The pet's face grins.

[BUTTON: the eyeball rolls to a stop, and its pupil turns, *tik*, toward the Wall.]

CHK-CHK.

**WAVE 1: THE CORRIDOR OF CARDBOARD GHOSTS.** Cardboard ghosts swing on wires, smiling, harmless. Real Puff Demons hide between them.
* One lunges. BLAM: it smears down a cardboard ghost's smile. A tooth *tinks* off the lens. CHK-CHK.
* Two come at once. BLAM: one red bloom, and a horn clonks into an abandoned popcorn bucket. *Clonk.* CHK-CHK.
* Splatter slides down the lens on twos and is gone before the next hit. (Shells: 5.)

**BETWEEN WAVES.** A cardboard ghost swings round on its wire into the sights. BLAM, by reflex. It just falls over flat. *Fwap.* No red at all: it's cardboard. The pet's face winces.

[R13] It has landed face down. Painted on its back: THANK YOU FOR NOT SCREAMING —Mayor `s_a3_03_ghost_back` (Shells: 4.)

**THE WALK.** Ahead: six painted doors, all shut, each with a brass knocker. On door one the knocker lifts by itself: *knock* [8 f] *knock*. The song ducks under it. CC: *[knock, knock]* [R13] Nobody says who's there. (Hattie's 1-06 joke, answered.)

**WAVE 2: THE ROOM OF DOORS.** MUSIC: the post-chorus (the stab riff, the HOOK on twin leads, a gang shout of "Hai!"). The doors bang open in a ripple, and a demon bursts out of every one.
* BLAM: door one. CHK-CHK.
* BLAM: door four, and an eyeball rolls under door five. CHK-CHK.
* Door six gets to the lens first. SPLAT: demon blood across the glass, and a heart pops off the HUD (three to two). The pet's face winces. The red slides off on twos.
* BLAM: door six, and most of the door with it. (Shells: 1.)

MUSIC: the post-chorus's own stab tears on the record and tape-stops.

**BETWEEN WAVES**, in the gap: on a little plinth with a doily sits a box of shells labelled PARTY POPPERS. Pinned under that label is an older one: SHELLS. `s_a3_03_ammo_box` Sunny's paw takes it. (Shells: 6.) The pet's face grins.

**WAVE 3: THE COSTUME ROOM.** MUSIC: the Hellvile riff on DOOM guitars, instrumental only. *Oi!* Rails of white bedsheet-ghost costumes on hangers run all the way to the back wall, and a Puff Demon's red eyes show through the eyeholes of every one.
* BLAM: a red bloom spreads through a white sheet. CHK-CHK.
* BLAM. BLAM. Sheets shred, and eyeballs roll out from under the hems.
* Two sheets lunge together. BLAM: one red bloom through both. CHK-CHK.
* The last one. BLAM: a gib slaps the lens and slides off. (Shells: 1.)

MUSIC [~f999]: the second chorus, from its downbeat.

THE BACK DOOR: EXIT. Through it, a strip of night and the back wall of the bake tent, its canvas lit from inside. On the canvas is a shadow that fills it: the Big Puff is inside now, and so is the tin.

The barrel comes up. One shell on the HUD. CHK-CHK.

MUSIC: "...Say it out—"

WHIPLASH CUT TO:

**Timing.** 13:42-14:22 · beat 40.0 s (1,200 f) · **dialogue 0 s**.
* Layout: hellify and the sign f0-75 · the door f75-135 · HUD, sticker and first blast f135-190 · wave 1 f190-340 · the cardboard ghost and its back f340-450 (the sign reads for 2.3 s) · the walk and the knock-knock f450-519 (knocks at about f475 and f483, then R13 of nobody answering) · wave 2 f519-711 · the pickup f711-770 · wave 3 f770-999 · the exit and the shadow f999-1,200.
* **Blasts:** 12 in about 28 s, never more than 2 a second (the cap is 3). Every kill has a sound on frame 0 and a gore button. The lens is clean before each wave's first hit.
* **Music, suggested conform** (150 bpm, 12 f a beat; check against the DOOM-side stem when it lands):
  * f39: the pre-chorus's last 2 bars;
  * f135: chorus 1, with the HUD slam on its downbeat;
  * f519: the post-chorus, ending in its own tape-stop at f711;
  * f711: 6 bars of the Hellvile riff, **instrumental only** (the bridge's riff bars, looped; never into the bridge vocal, "The Wall said 'Boo!'...");
  * f999: chorus 2;
  * f1,200: the hard cut, three frames after the vocal's "out".
* The vocal is cut on "Say it out—". The act's question is who will say it, and the song is cut off on the word.
* First person: 40 s, plus 30 s in 3-05, which is 70 s against the 75 s cap.

### SC43 · 3-04 · EXT. BANDSTAND - NIGHT
`14:22-15:02 · 0:40 · PROTECTED HOLD 1 of 3 · cap 22 · used 21`

[SILENCE] The insert song is gone in the middle of a word. Its sequencer runs on under the mute, so it can come back on the grid in 3-05.

Frame 0: one bandstand board CREAKS under a plush foot. It's the only sound.

THE BANDSTAND STEPS, wide. On the rail are two gold flames and one dead wick. At the top, possessed BONEJANGLES stands where he has stood all night: dead still, ears and ribs twitching on every frame, purple light leaking out between his ribs. The ribs are silent.

On the bottom step, FATHER FUZZ is on his way up, paws already open. DR. BLOOM catches his sleeve.

> **BLOOM**  
> *(quiet, urgent; hand on his sleeve)*  
> Father, don't. <!-- a3_04_bloom_01 -->

[R8] He looks at her hand and pats it, once.

> **FUZZ**  
> *(gently; certain)*  
> Nothing is unhuggable. <!-- a3_04_fuzz_01 -->

She lets go.

He climbs, one step at a time. *pff. pff. pff.* The camera holds wide and doesn't follow.

Behind the hay bales the crowd watches him go, and one after another they forget to breathe [!RIPPLE]. Behind Nana's apron, Pip puts a paw over Mr. Flops' eyes and keeps their own open. Under the cake table the tablecloth lifts an inch: the Mayor's eyes, not blinking.

The red sockets follow Fuzz all the way up.

At the top he stops, one step below the bones, and opens his arms. [R13] Then he steps in and hugs the possessed bandleader the way he hugs everybody: all the way, eyes shut, cheek against the ribs.

CONTACT FRAME. Fuzz's hugs always squash the one being hugged. This one doesn't squash at all. The ribs play a chord by themselves: minor, detuned, terrible. It hangs in the air and won't stop ringing.

Fuzz holds on.

KAZOO: one note, low, sagging flat, and long.

The second candle goes out with a red flash, local to the candle (3 f max, reduced saturation), and a thread of smoke.

FAIL x2 SLAMs in. `SHK_STAMP` `s_a3_04_fail`

He holds on for one breath more. The bones never hug back.

The chord finally rings out. He lets go, one paw, then the other. He steps back down, one step, two, and sits on the steps, small. Bloom climbs up and sits on the step below him. She doesn't say anything.

> **FUZZ**  
> *(flat with grief, to his paws)*  
> Eleven years ago tonight, I hugged someone who really needed it. <!-- a3_04_fuzz_02 -->

[R13]

> **FUZZ**  
> *(nothing left)*  
> It didn't work then either. <!-- a3_04_fuzz_03 -->

[HOLD 4 s: 120 f, breathing idles only] Fuzz and Bloom on the steps. Above them, the possessed twitches. One gold flame on the rail.

[NO BUTTON]

HARD CUT TO:

**Timing.** 14:22-15:02 · beat 40.0 s · **dialogue ≈ 10.9 s** (21 words; Fuzz at about 2 words a second on the steps).
* Layout: creak and "Father, don't." 0-1.6 s · the pat and "Nothing is unhuggable." 1.9-4 s · the climb 4-16 s · contact and the chord at 16 s, ringing to ≈ 22 s · kazoo 19 s · candle 20 s · FAIL x2 20.3 s · letting go and sitting 20.5-27 s · the confession 27-32.2 s · R13 · "It didn't work then either." 32.6-35.2 s · HOLD 4 s to 39.2 s, then the shot holds to the cut at 40.0 s.
* **The 12 s climb is the beat's slack.** If the animatic needs time anywhere in this beat, take it from the climb, never from the hold.
* Unscored ≈ 34 s: everything except the chord's ring and the kazoo, which are diegetic.
* No gag after the chord. Pip's paw over Mr. Flops' eyes comes before it, and is played straight.

### SC44 · 3-05 · INT. BAKE TENT - NIGHT (FIRST PERSON)
`15:02-15:32 · 0:30 (900 f) · first person · cap 0 · used 0 (plus "beep.")`

HARD CUT IN on the bar line. Frame 0: the insert song comes back, on the pre-chorus's last two bars again: "Knock, knock, knock! Come out!"

FIRST PERSON, through the back flap of the BAKE TENT, hellified. The HUD is back: two hearts, one shell, the plate reading SLAUGHTER.

[f0-120] The Big Puff has come down through the roof and filled the tent. It sits on Nana's stall like a hen on an egg, and poking out from under it, pie sticker and all, is NANA'S RECIPE TIN. Its eyes roll down to the lens.

[~f130] It spits. SPLAT: a gob of demon blood across the lens, and a heart pops off the HUD (two to one). The red slides off on twos.

[~f150] [POP 4] On the HUD, the pet's face grows a horn nub. Its eyes go red. It glares.

[~f200]

> **PET**  
> *(from the HUD)*  
> beep. <!-- a3_05_pet_01 -->

CAPTION: [beep.]

[R5] The whole Big Puff flinches.

[~f260] BLAM: the last shell. [HIT-STOP 3] `SHK_SHOTGUN`. Half its face is gone: mist, teeth coming down like hail, an eye spinning off into the dark. A tooth *tinks* off the lens. The other half of the face is still snarling.

MUSIC: the chorus, sweetly: "Say it out loud! Out loud!"

CHK-CHK. The shell count reads 0.

[~f360] The Big Puff lunges, half a mouth open wide enough to take the lens. CLICK. Empty.

[R13] Silence. The song stops dead with the gun: a stop-time.

[~f380-400] The weapon slot SPINS like a fruit machine (*brrrrrt*) and lands on the WELDED SAW. Its plate flips: PURRING SAW → MEATCLEAVER. `s_a3_05_plate_saw` MUSIC: the song slams back in on its last line: "Doomtastic, Doomtastic—"

[~f420-450] A rev. It PURRS (the filter's sound), then it SCREAMS (the truth's), under the chorus's last hit: "—Times!"

[~f450-600] The saw goes in at the crown of the Big Puff's head and goes all the way down. `SHK_SAW`. A geyser of red bursts up through the tent's roof and comes back down as red rain.

[~f600] The boss pop: [HIT-STOP 8] plus 1 reduced white frame. The lens is painted red, ramping in over 8 f. It holds and drips, slowly.

[~f630-655] Through a gap in the drips, an eyeball rolls along Nana's stall and stops on the lid of the tin, facing the Wall. *Tik.*

[~f660-681] REWIND. The tape-rewind sound; hellify runs backwards over 21 f. The red drains up off the lens. The geyser runs back down into its hole and comes out again as a shower of hearts. The eyeball rolls backwards off the tin. The HUD drops out of frame.

[f681-900] The filter. MUSIC: a cute bed. Hearts float down through the hole in the roof onto everything. One tuft of plush stuffing drifts down and lands on the lid of the tin, where the eyeball was.

Sunny's paws come into frame and lift the tin. The view turns, the front flap brushes past the lens, and outside it turns back and looks up at the sign over the flap.

[ONE CHANGE: the sign now reads BAKE TEN.] `s_a3_05_tent_sign` [HOLD for reading: at least 33 f]

**Timing.** 15:02-15:32 · beat 30.0 s (900 f) · **dialogue ≈ 0.2 s** ("beep.").
* The frame plan is the beat sheet's: tin 0-120 · nub ~150 · beep ~200 · flinch R5 later · last shell ~260 (hit-stop 3) · CLICK ~360 and R13 · slot spin and plate flip ~380-400 · rev ~420-450 · saw ~450-600 · boss pop ~600 (hit-stop 8 and 1 reduced white frame) · red lens and the eyeball ~600-660 · REWIND ~660-681 · the filter, the stuffing and BAKE TEN to 900.
* **Added:** the spit at ~f130, so the horn nub at ~f150 follows the bible's rule that the nub shows at one heart. Sunny leaves 3-03 on two hearts.
* **Music, suggested conform:** f0 the pre-chorus's last 2 bars · f96 the chorus · "Say it out loud! Out loud!" at ≈ f282-330, over the half face · the CLICK at f360 is a one-beat stop-time · back in at f384 on "Doomtastic, Doomtastic" under the spin · the last "Times!" at f432, under the rev. In 3-03 the song was cut off on "Say it out—"; here it gets to finish the line.
* **Harding:** the red lens ramps in over 8 f and drains over 21 f (in the REWIND), so it is never a strobe. Log it.
* The REWIND clears the eyeball before the tin reaches Pip in 3-06. No sticker in this scene. No child in the tent.

### SC45 · 3-06 · EXT. BANDSTAND STEPS - NIGHT
`15:32-16:07 · 0:35 · cap 8 · used 0 (silent by design)`

Frame 0: *pff*. A heart lands on the lid of the tin.

THE BANDSTAND STEPS. Hearts are still drifting down out of the dark. Up through them from the fair comes Sunny, carrying NANA'S RECIPE TIN in both arms, with the tuft of stuffing on its lid and the pet on their head. MUSIC: the cute bed from 3-05 plays on.

The crowd comes out from behind the hay bales [!RIPPLE]. Under the cake table the tablecloth lifts, and the Mayor crawls out, top hat first, and stands up brushing at his knees, as if he'd only dropped something.

Fuzz is still on the steps where we left him, Bloom on the step below. Up on the bandstand, possessed Bonejangles twitches. One gold flame on the rail.

Sunny holds the tin out to NANA. [R8] She takes it in both paws, the way you'd take back a baby you'd lent somebody, and sits on the step beside Fuzz with it on her knees. Down on the grass in front of them, Pip gets up on tiptoe to see, and holds Mr. Flops up so he can see too. The Mayor leans in over Nana's shoulder.

The lid comes off. *Tunk.* It's the sound it made at the bake-off. She lifts out the tray, with the muffins nobody got to, and there is the rest of the tin.

Under the tray are Nana's Mingle keepsakes: a dried lantern-flower, a curl of ribbon, a cookie cutter shaped like a little horn, and a slip of paper in a round, careful hand: *Charlotte's turn: #9*. `s_a3_06_slip` She lifts them out one at a time and sets each one down gently.

Under them, folded in four, is a sheet of paper. She opens it out.

*MIDSUMMER MINGLE · WHO'S BRINGING WHAT?* `s_a3_06_sheet_title`

MUSIC: a fragment of the NANA motif, 2 bars.

The camera tilts down the column, one name every 26 f, each landing with a small pop. Names from both sides of the Wall share the one column, in a dozen different hands. `s_a3_06_sheet_01` to `_06`

*Nox: bone soup (2 bowls)*

*Giggs: cupcakes (+1)*. A plump little hand (the Mayor's) darts into frame and folds the corner down over the "(+1)". [4 f] *Fwip.* The hand withdraws.

*Charlotte: cookies (sorry)*. Nana's thumb comes to rest on it. [R21]

*Fuzz: hugs*. Fuzz's ears go down a pixel.

*Bonejangles: music*. Up on the bandstand, with nobody touching them, the possessed ribs give one soft note. *Plink.*

MUSIC: out. [SILENCE]

*Clinker: a poem (will rate yours)* [HOLD 13]

The corner of Nana's mouth twitches. Fond.

[BUTTON +13: up on the bandstand, the possessed skull turns one pixel toward the sheet, with a creak.]

The looks, R8 apart:
* Fuzz looks from the sheet to the boards, where the chalk still reads *...where the pumps go clink, / we work all night, and we-*;
* [R8] then up at the bones;
* [R8] Nana looks at Fuzz;
* [R8] the Mayor looks away, at nothing in particular.

Down on the grass, Pip's ears go straight up. Pip has read it too.

MUSIC: the FUZZ hymn motif, small.

Fuzz gets to his feet, the first time he has stood since the hug. He takes the sheet from Nana carefully, as if it might tear, and looks at the last candle. Then he climbs back up the steps, and this time he doesn't stop until he's at the top.

**Timing.** 15:32-16:07 · beat 35.0 s · **dialogue 0 s**. The breakdown recommends none, and the sheet is read by the camera, never aloud.
* Layout: the arrival and the crowd 0-6 s · the hand-over 6-9 s · the lid, the keepsakes and the slip 9-12 s · the sheet's title 12-14 s · the names 14-21.9 s (26 f each, plus the fold's 4 f, the thumb's R21, and HOLD 13 and reading time on the last) · the twitch and the button 21.9-22.8 s · the looks and Pip 22.8-26 s · the hymn motif and Fuzz's climb 27-35 s.
* The NANA motif runs from 14 s and stops as "Bonejangles: music" lands. Unscored ≈ 7.5 s (19.6-27 s), against the 8 s planned for the last name.
* The laughs are the "(+1)" fold and "(will rate yours)". The thumb on "Charlotte" is not a joke: hold it.

### SC46 · 3-07 · EXT. BANDSTAND - NIGHT
`16:07-16:52 · 0:45 · ACT OUT · cap 25 · used 25 (+ 12 sung)`

TRY 3.

The top of the bandstand steps.
* FATHER FUZZ squares up to the possessed bandleader again, the sign-up sheet tucked in his satchel strap. One gold flame on the rail.
* Bloom is a step below him.
* Sunny stands at his side, the pet on their head.
* Pip is behind him, down at the foot of the steps with Nana, Mr. Flops under one arm.
* The Mayor sits off to one side of the steps, his clipboard flat on his knees.

> **FUZZ**  
> *(renewed; a coach before the match)*  
> Okay. All three. From the top. <!-- a3_07_fuzz_01 -->

THE RHYTHM. On the next downbeat the pet starts to beep, on every beat of the 140 bpm grid, steady as a clock.

> **PET**  
> *(metronome: one per beat)*  
> beep. <!-- a3_07_pet_01 -->

CAPTION: [beep. beep. beep. beep.]

Fuzz claps on two and four and sings the St. Cuddles hymn, bright and in major: the phrase that lost the duel in 2-06.

> **FUZZ**  
> *(SUNG, in major; holds the tempo)*  
> Come in close, come in close,  
> hold the one who's frightened most. <!-- a3_07_fuzz_03 -->

The ribs answer him in minor, as before, a hair behind, pulling. This time something holds him.

* **Bar 1:** "Come in close," on the grid, on the beep. The ribs echo it in minor.
* **Bar 2:** "come in close," and the ribs drag, and Fuzz's claps start to drift... Behind him, Pip claps on two and four, with the beep. Then Nana. Then the whole crowd claps in [!RIPPLE] `w_giggle_09`: the crowd that wouldn't join in at 2-06. His claps come back onto the grid.
* **Bar 3:** "hold the one who's." The ribs pull harder. Nothing moves. Bloom lifts two fingers, as if taking a pulse from the air.

> **BLOOM**  
> *(clinical; almost surprised)*  
> ...Steady. <!-- a3_07_bloom_01 -->

* **Bar 4:** "frightened most," on the grid, in major. The ribs' echo trails off, out of things to say. The last flame stands up straight and tall.

Fuzz hums on. The beeps and the claps keep time under everything that follows.

THE WATER. Fuzz takes a small flask from his satchel and puts it in Sunny's paws.

> **FUZZ**  
> *(soft, to Sunny)*  
> Gently. <!-- a3_07_fuzz_04 -->

Sunny cups one paw, fills it, and pours it over the ribs [21 f], gently, the way you'd water a seedling. A soft hiss. A curl of steam. Where the water lands, the purple dims one shade. The bones shudder, and the ribs miss a note. The flame grows.

THE NAME. Fuzz drops to one knee beside the last candle, unfolds the sign-up sheet and holds it up to its light. Over his shoulder, his finger runs down the column (*Nox... the folded corner... Charlotte... Fuzz... Bonejangles...*) and stops on the last line. He breathes in. [8 f]

> **FUZZ**  
> *(reading it out; it catches)*  
> Cl- <!-- a3_07_fuzz_02 -->

[FREEZE: cut off on frame 0] [MUTE] Everything stops on the same frame: the hymn, the claps, the beep. Fuzz's mouth stays open on the shape of the next sound. Nothing comes out of it.

[R21]

On the steps, the Mayor doesn't look up from his clipboard.

> **MAYOR**  
> *(quietly, from the steps; almost kind)*  
> Father. <!-- a3_07_mayor_01 -->

[R13]

> **MAYOR**  
> *(same; every word equal weight)*  
> We don't say their names over here. Not ever. <!-- a3_07_mayor_02 -->

[FREEZE ALL ADULTS] [!RIPPLE 0-3 f] One idle clock after another stops: the crowd, Nana, Bloom, and last of all the Mayor, mid-breath. Fuzz is already stopped. Of the grown-ups, only the possessed bones keep twitching.

Three others still have a running clock:
* Pip, whose ears turn from one grown-up's face to the next;
* the pet, looking at Sunny;
* and Sunny, who could stand perfectly still if they wanted to, and for once doesn't. One ear turns toward the sheet.

[HOLD 2 s]

The last flame shrinks to a blue bead. [26 f] MUSIC: the WALL motif (E-F-E-B♭), low, once.

[SILENCE] The town stays frozen. The bones twitch. The bead burns. [R26]

> **POSSESSED BONEJANGLES / CLINKER**  
> *(both voices; dead flat)*  
> {d}We'll wait. We've got all night. <!-- a3_07_bone_01 + a3_07_clink_01 (sync late=R8) -->

The words just appear. The blue bead holds.

> **ACT OUT (16:52).** Rhythm and water have both landed, and the name is written right there. The Mayor: "Father. We don't say their names over here. Not ever." Every adult is frozen. The last flame is a blue bead. {d}"We'll wait. We've got all night." Cut on the flame's gutter, the frame-0 sound of the OUT card.
>
> *The question the break leaves:* Who on this side will say it?

**Timing.** 16:07-16:52 · beat 45.0 s · **dialogue ≈ 11.5 s** (25 words) **plus the sung phrase ≈ 6.9 s** (4 bars at 140 bpm).
* Layout: "Okay. All three. From the top." 0.2-2.4 s · the rhythm 2.6-9.5 s ("...Steady." in bar 3, ≈ 7.4 s) · the water 9.5-15.5 s · the name 15.5-24.5 s · "Cl-" 24.5 s · R21 · "Father." 25.4-26 s · R13 · "We don't say their names over here. Not ever." 26.4-30.2 s · the freeze ripple 30.2-31.5 s · the three who still move 31.5-33.5 s · the flame 33.5-34.4 s, with the WALL motif to ≈ 38 s · silence 38-40.2 s · "We'll wait. We've got all night." 40.2-43.4 s · the bead holds to the cut at 45.0 s.
* Unscored ≈ 16.5 s ("Cl-" to the WALL motif, then the motif's end to the cut), against the 15 s planned.
* No gag. The name gets an R13 or more on either side of it and no button, ever (`GAG_BIBLE.md` §6.22). The Mayor's reaction is its B-side, at the first step: he stops it.
* **As drawn (31 December):** the whole town claps, seen from the stage. The sheet is SC45's; the last line comes up already under Fuzz's paw, so nobody reads the name here. The crowd stops first, seen from the stage. Nana, Bloom and the Mayor stop in one held shot, while Pip looks from face to face. The WALL motif plays over the frozen town with the Wall behind it.

---

**END OF ACT THREE**

---

## EYECATCH PAIR 3 (BREAK 3)
`SC47-SC48 · 16:52-17:02 · 0:10 · no dialogue`

### SC47 · EC3-OUT · OUT CARD: THREE CANDLES (CLOCK 22:59)
`16:52-16:57 · 0:05`

SFX: on frame 0, the flame's gutter (the act out's sound). Then the HEE_HEE bell.

Three candles on the bandstand rail, drawn the way HaHaland would draw them. Two are out, with little curls of smoke like question marks. The third burns a cheerful gold. `s_ec3out` In the corner the town clock reads 22:59. Pure HaHaland. A seamless 5 s loop.

MUSIC: the theme's hook in major, 2 bars.

### SC48 · EC3-IN · IN CARD: THREE CANDLES, ONE CHANGE
`16:57-17:02 · 0:05`

[FLASH: hellify, 4 f, reduced luminance, Harding-checked]

The same card with exactly one change: the last flame leans toward the Wall (screen-right), as if it's listening. `s_ec3in`

MASCOTTY stands in the deep background, 8 px tall, at the same depth as in EC1-IN and EC2-IN.

MUSIC: the RIFF, resolving on the ITS_FINE sting.

---

## ACT FOUR, "23:00 ________"
`17:02-20:45 · 3:43 · 8 beats · SC49-SC56 · cap 119 · used 109`

**Act shape: four movements** (story pass F5). Each one ends on one image.
1. **It goes home** (4-01, 4-02, 4-04, 4-03). Nobody on this side can say the name. Sunny can't either, but Sunny can hold it up. A child reads it out. Did it work? The priest thinks he was lucky. Then the bandleader wakes, finishes the poem, and the breath arrives home on time: "...Seven."
2. **The town tries to put the lid back on** (4-05). "Old draft!"
3. **One** (4-06, 4-07). A child asks for one firework, and the sparkler is still in the Mayor's pocket. On the way up the hill his wings stop at a small stone.
4. **The answer** (4-08). One rocket, and then somebody else's.

**4-04 plays before 4-03.** The numbers are locked, so a scene that moves keeps its number. The priest's doubt now comes while the bones are still empty and nobody knows if it worked, and the poem is answered at once.

Protected holds 2 (4-03) and 3 (4-08) are in this act. The last story beat has no button: its button comes after the credits.

**Continuity in, from writer 3's 3-07.** This draft opens on 3-07's last frame as the beat sheet stages it. If writer 3's staging differs, match theirs.
* FATHER FUZZ is on one knee in front of the possessed BONEJANGLES. He holds the sign-up sheet up, turned toward himself to read it. His mouth is still on "Cl-". DR. BLOOM is a step below him (writer 3's 3-07 staging).
* PIP stands behind Fuzz, down at the foot of the steps beside Nana (writer 3's 3-07 staging), holding MR. FLOPS.
* MAYOR GIGGS sits off to one side of the bandstand steps, his clipboard on his knees. NANA PUDDIN is at the foot of the steps.
* SUNNY is at the rail with the pet on their head, one paw still wet from the holy water.
* Three candles stand on the rail. Two are out; the third is a blue bead.
* Every adult in the town is frozen. Only the bones still twitch. Three clocks still run: Pip's, the pet's and Sunny's (writer 3's 3-07).

### SC49 · 4-01 · ACT CARD / EXT. BANDSTAND - NIGHT
`17:02-17:25 · 0:23 · cap 1 · used 1`

CARD: THE MAYOR'S CLIPBOARD, in the CREAM window skin. The whole night is on it: *18:00 Welcome!* ✓ · *19:00 Bake-Off!* ✓ · *20:00 Bandstand!* ✓ · *21:00 (we don't do that)*, underlined twice · *22:00 ~~Bedtime!~~ weather*. Then the next line pops in [8 f]: `s_a4_01_card`

*23:00 ________*

It's blank. He never planned past bedtime.

Faintly, back to front, a line of somebody else's handwriting shows through the paper from a sheet clipped behind. It is too faint to read.

SFX: the HEE_HEE bell, once, flat: one dull ding, a semitone low, with no jingle after it.

CUT TO:

THE BANDSTAND. The freeze holds exactly where Act Three left it. Nobody breathes. Nobody blinks.

Only the possessed Bonejangles moves: red sockets, a purple ribcage, his ears and ribs twitching on every frame. On the rail, the blue bead burns very small.

Nana's mouth works. It finds the first sound.

> **NANA**  
> *(the sound dies in her mouth)*  
> Cl... <!-- a4_01_nana_01 -->

[R13] Her eyes go to the Mayor.

[R13] The Mayor looks at the sky, and keeps looking at it.

[R13] Sunny opens their mouth [8 f].

Nothing comes. Not a word, not a breath.

[R13] The pet leans over the edge of Sunny's head and looks down into Sunny's face, upside down.

[R13] Sunny closes their mouth [13 f].

On the rail, the blue bead leans toward the Wall, the way it did on the IN card. There isn't much of it left.

Sunny looks at the sheet in Father Fuzz's stopped paw. Sunny can't say it. But there is one thing Sunny has been doing all day.

Sunny walks up to him and takes the sheet. His paw stays exactly where it was, holding nothing. Sunny turns round and holds the page up: high, in both paws, at arm's length, so that somebody can read it.

**FC:** the same pose and the same framing as page one in 1-08.

Nobody reads it. Nobody looks. [SILENCE]

Then, down at the foot of the steps, somebody SNIFFS. The pet looks round first.

**Timing.** 17:02-17:25 · beat 23.0 s · **dialogue ≈ 0.4 s** (1 word; the breakdown's talk window is 0.5 s). Layout: the card 0-3.0 s (the bell on frame 0, the blank line pops at 0.3 s) · the held freeze 3.0-7.4 s · "Cl..." 7.4-8.3 s · Nana's look and the Mayor's 8.7-11.0 s · Sunny's mouth opens at 12.6 s, nothing comes for about 1.2 s, the pet looks at 13.9 s, and the mouth closes by 15.0 s · the bead leans at 15.4 s · the walk 16.2-18.6 s · the sheet taken at 18.6 s and held up at 19.6 s · the sniff at 22.0 s · the cut at 23.0 s. These are the times of the drawn scene (`pilot_proof/scenes/sc49.c`). **As drawn (31 December):** the sheet leaves his paws in a close shot, over the candles, so that the paws and the blue bead stay behind alone. While Sunny holds the page up, one short shot looks past it from behind: a hundred faces, and not one turned to it. The pet sits in front of the last line, so the name is still covered. The whole beat is unscored (the bell is a sound effect), and there is no gag in it. **What it does (story pass F4):** Sunny's silence is a choice, and now it is an act too. The newcomer doesn't know the rule. The child doesn't obey it. It takes both. **Writer's note:** the countdown to Sunny's three canon lines starts here, with a closed mouth. Nothing on screen says so.

### SC50 · 4-02 · EXT. BANDSTAND - CONTINUOUS
`17:25-17:55 · 0:30 · cap 23 · used 21`

PIP, at the foot of the steps beside Nana. Of the town's own, only Pip is still breathing, blinking and twitching an ear: one idle clock still running among a hundred stopped ones (the newcomers, Sunny and the pet, are the only others). **FC:** Pip's, Sunny's and the pet's clocks run; every other adult's reads 0. Nobody has taught Pip to freeze yet.

Pip is crying, and has Mr. Flops in a fierce two-armed headlock, the way you hold something so it doesn't have to see.

Pip looks from face to face. Nana, frozen. The Mayor, frozen, still looking at the sky. Fuzz, frozen in the middle of "Cl-", with nothing in his paw. Then up, at the sheet. It isn't even small writing.

MUSIC: a low OMINOUS bed creeps back in under the twitching ribs.

> **PIP**  
> *(crying; holding it together, officially)*  
> My eyes are just doing a rain. <!-- a4_02_pip_01 -->

[R13] Nobody moves. Nothing is funny.

> **PIP**  
> *(cracking on NAME)*  
> ...It's just a NAME! <!-- a4_02_pip_02 -->

Pip lets go of the headlock, takes Mr. Flops by one ear and marches up the steps, towing him: *bup, bup, bup.* Past frozen Bloom. Past frozen Fuzz. Pip stops under the sheet, on Sunny's far side, so that Fuzz and Sunny are both between Pip and the bones.

[MUTE ALL] Everything goes: the bed, the twitching, the night air.

[R5]

> **PIP**  
> *(full chest; dry and alone)*  
> CLINKER! The name is CLINKER! It says so RIGHT HERE! <!-- a4_02_pip_03 -->

On the last three words Pip's paw jabs the page, once a word. The paper jumps. Sunny doesn't let go of it. **FC:** the voice plays dry and unprocessed, the only sound in the mix.

[R13] The silence holds after the name.

MUSIC: the TRUE NAME motif, soft.

The purple drains out of the ribs [21 f], from the top rib to the bottom. The red goes out of the sockets. The twitching stops.

On the rail, the blue bead swells back into a warm gold flame.

MUSIC: the CHOIR comes in under it, soft, not triumphant.

The grown-ups thaw in a ripple [!RIPPLE]: breath, blink, ears. The Mayor thaws last, R8 behind everyone, and his wings restart with a stutter.

Fuzz looks at his empty paw. Then he turns on his knee to look at the small person beside him.

Sunny lowers the sheet. Pip is still crying. Pip picks Mr. Flops up by the middle and holds him properly.

[NO BUTTON] The name never gets one (`GAG_BIBLE.md` §6.22).

**Timing.** 17:25-17:55 · beat 30.0 s · **dialogue ≈ 7.4 s** (21 words: 2.6 s and 1.5 s crying, then 3.3 s shouted), plus 0.9 s of gaps; the breakdown's talk window is 10 s. Layout: Pip's look round 0-5.0 s (the bed comes in at 1.5 s) · "rain" 5.0-7.6 s · R13 · "NAME" 8.0-9.5 s · the march 9.5-11.0 s · MUTE ALL at 11.0 s, then R5 · "CLINKER!..." 11.2-14.5 s · R13 · the TRUE NAME motif, the 21-f drain and the flame 15.1-17.5 s · the CHOIR, the thaw and Fuzz's turn 17.5-25.0 s · Pip and Mr. Flops 25.0-30.0 s. Unscored ≈ 5.5 s (the first 1.5 s, and from MUTE ALL to the motif). **The R13 before the name** (§6.22): the march gives about 1.5 s with no speech before the name, and MUTE ALL then R5 stays exactly as the beat sheet times it. The R13 after the name is written in. **As drawn (31 December**, `pilot_proof/scenes/sc50.c`**):** the look round is seen from a child's height, over the tips of Pip's own ears. In front of the sheet's last line sits the pet; it looks at Pip, then gets out of the way. The last line is in the same hand as the poem on the boards: it starts big and runs out of room. Pip passes Bloom only (Fuzz stands on the other side of Sunny). While Pip marches, Sunny kneels and brings the page down to where a child can reach it. When Nana's clock starts again, she looks at the empty place beside her before she looks at the stage. Fuzz's smile at Pip is the only answer anybody gives. **Safety:** Pip stays behind Fuzz and Sunny for the whole beat, and neither the fog nor the breath ever comes near them.

### SC52 · 4-04 · EXT. BANDSTAND STEPS - NIGHT
`17:55-18:15 · 0:20 · plays before 4-03 · cap 10 · used 10`

Bonejangles' ribcage lets out a breath: a long, soft sigh. The ribs settle [10 f]. No FWOOMP.

Out between two ribs comes the breath: a small, tired puff, no bigger than a muffin, grey-lilac, with no face. It sags like somebody at the end of a long shift, and it trails a thin line of chalk dust.

MUSIC: the GOODBYE motif, under the puff.

It drifts south at a constant speed, away from the steps where Pip stands, over the torn-up boards and over its own unfinished poem in chalk, *...and we-*, without stopping.

Bonejangles stays exactly as it left him: folded over, his sockets dark. Nobody's home yet. Nobody likes to say so.

Fuzz sits down on the steps, on the same step as in Act Three. The last candle is in his paws, its flame gold again. He looks at the bones. He looks at his paws. They are shaking a little, the way they have since nine o'clock.

> **FUZZ**  
> *(small, to his paws)*  
> ...I got lucky. <!-- a4_04_fuzz_01 -->

[R13]

> **FUZZ**  
> *(rueful; the smallest smile)*  
> You can't run a church on luck. <!-- a4_04_fuzz_02 -->

Sunny looks at him. Then hugs him anyway [SQUASH 6 f]. There's no sound but plush: *pff*.

MUSIC: the GOODBYE motif makes room for the FUZZ hymn's amen, solo, 2 bars at half tempo.

Fuzz goes stiff with surprise. [R13] His free arm comes round Sunny.

[BUTTON +13: his other arm, the one with the lit candle, goes straight out to the side, holding the flame well clear of two people made of plush.]

Far behind them, small, the puff has reached the gate in the Wall. SIGN: seven padlocks, KEEP OUT. FOREVER. `s_gate_keepout` Under them, the small barred grille, its shutter shut. The puff stops at the keyhole.

[R13] It waits there, the way you wait when you've lost your key.

**Timing.** 17:55-18:15 · beat 20.0 s · **dialogue ≈ 3.8 s** (10 words), plus R13. Layout: the sigh 0-2.0 s · the puff sets off at 2.5 s and drifts behind everything that follows, at constant speed, until 14.0 s · Fuzz sits, the bones, the paws 5.0-7.0 s · "...I got lucky." 7.0-8.4 s · R13 · "You can't run a church on luck." 8.8-11.2 s · Sunny's look 11.2-12.4 s · the hug lands at 12.4 s · R13 · the candle arm at about 13.6 s · the amen 12.5-19.4 s · the puff at the keyhole 14.0-20.0 s. The hug answers "Nothing is unhuggable." The button keeps the beat light: his crisis is seeded here, not spent. **Why it plays here (story pass F5):** the bones are still empty, so his doubt is a real question. The answer is the first thing in the next scene. **As drawn (31 December**, `pilot_proof/scenes/sc52.c`**):** the boards lie on the grass, chalk side up, and the puff crosses them line by line; its shadow falls on *...and we-*. Sunny is on the step already when Fuzz sits down. The mallets have rolled to the step and lie beside him, so they are where Bonejangles finds them. No lamp comes back on tonight: the light in this scene and the next is the one candle. In the hug both faces stay in the picture. At the keyhole the puff leans to one side and then to the other, like somebody who looks along an empty street.

### SC51 · 4-03 · EXT. BANDSTAND STEPS / THE SEALED GATE - NIGHT
`18:15-18:49 · 0:34 · PROTECTED HOLD 2 of 3 · cap 36 · used 33`

Beside the hug, somewhere in a heap of bones, two warm pinpricks light. A jaw drops open and re-seats with a *click*. Bonejangles comes back into himself and sits down hard on the top step, with a soft clatter.

> **BONEJANGLES**  
> *(himself again; small, confused)*  
> ...Clack? <!-- a4_03_bone_01 -->

[R13] Everybody on the steps breathes out [!RIPPLE]. It worked.

> **BONEJANGLES**  
> *(gentle, puzzled)*  
> Something was in there with me. It kept trying to finish a poem. <!-- a4_03_bone_02 -->

He looks across at the gate. The puff is still at the keyhole. It is still waiting.

He finds his mallets on the step and counts himself in with two soft clacks on his collarbone. The music makes room for him.

He plays the hook on his ribs: HaHaland Day in C major at 140 bpm, the redeemed form. **FC:** the fourth note lands on C, not B♭.

> **BONEJANGLES**  
> *(spoken-sung, in time; warm)*  
> Down by the Wall where the pumps go clink, / we work all night, and we dream in pink. <!-- a4_03_bone_03 -->

The last note rings out.

The puff waits until the note has quite finished ringing. Then it goes through the keyhole, a little at a time, with a sound like somebody blowing softly across the top of a bottle. A smudge of chalk dust is left on the lip of the keyhole.

[R21] [SILENCE]

From the other side of the Wall comes a voice, small, and for the first time on time:

> **CLINKER** (V.O.)  
> *(beyond the Wall; small; on time)*  
> ...Seven. <!-- a4_03_clink_01 -->

**FC:** `late=0`. There is no 8-frame slip, because the voice was always on the other side.

[HOLD 4 s: 120 f] The gate. Bonejangles on the step, the mallets in his lap. One step down, Fuzz and Sunny, still mid-hug, the candle still held out to the side. Behind them the town, thawed and breathing. Idle clocks only. No music, no gag.

[NO BUTTON]

**Timing.** 18:15-18:49 · beat 34.0 s · **dialogue ≈ 14.5 s** (33 words: "...Clack?" 0.6 s, his line 6.2 s at 2.1 words a second, the couplet 6.9 s, "...Seven." 0.8 s); the breakdown's talk window is 17 s. Layout: the wake 0-2.6 s · "...Clack?" 2.6-3.2 s · R13 and the breath out · the line 3.9-10.1 s · the look and the count-in 10.1-12.9 s · one bar of the hook 12.9-14.6 s · the couplet over 4 bars 14.6-21.5 s · the ring and the keyhole 21.5-28.3 s · R21 · "...Seven." 29.0-29.8 s · HOLD 4 s, 30.0-34.0 s. Unscored ≈ 8 s (from the end of the ring to the cut). **Protected:** never trimmed and never undercut. On screen the breath is only "something" and "it", never "she", which keeps "That was a PERSON." for 107. **As drawn (31 December**, `pilot_proof/scenes/sc51.c`**):** while he talks, one hand feels along his ribs. On "finish a poem" the other hand starts to write in the air, and stops in the middle. The big C falls on the pink bar. On "pink" both mallets land on it, and for as long as it rings its light is on him. A faint pink is on the puff as well, until the note has gone. It goes in in five small pushes, and each one leaves a little more chalk on the lip. The held picture looks along the Wall: the gate, large, at the left; the three of them small beside their candle; the tents and the town behind.

### SC53 · 4-05 · EXT. BANDSTAND - NIGHT
`18:49-19:14 · 0:25 · cap 22 · used 20`

The Mayor flaps up onto the bandstand rail, wings flapping again, clipboard under one arm. Every inch the host. MUSIC: the MAYOR motif, too bright.

> **MAYOR**  
> *(brightly, arms wide, to everyone)*  
> Right! Everybody home! Lovely weather tonight! Lovely, lovely weather! <!-- a4_05_mayor_01 -->

> **CROWD** (WALLA)  
> *(a relieved ripple)*  
> (relieved sighs, a laugh) <!-- w_giggle_11 -->

The Giggle lets its breath out [!RIPPLE]. Hats go back on.

> **MAYOR**  
> *(cheerful, wagging a finger)*  
> Nobody look at the boards! <!-- a4_05_mayor_03 -->

Every head turns to look at the boards [!RIPPLE]. Every head snaps back [!RIPPLE, at 2x].

> **MAYOR**  
> *(pen out, with a flourish)*  
> Let's make it OFFICIAL! <!-- a4_05_mayor_04 -->

He lifts the schedule to write on the blank line, and the sheet clipped behind it flips up. It is the pale grey fourth sheet from 20:00. It isn't his paper, and it isn't his handwriting.

SIGN: *You never asked where it went.* `s_a4_05_draft`

[FREEZE: the Mayor; his wings stop. HOLD 69 f, the sheet's reading time.] Under it, the MAYOR motif plays on, as bright as ever.

He folds it very fast [4 f]: fold, fold, and into his waistcoat pocket. Something in there crinkles.

[MUTE 14]

> **MAYOR**  
> *(brisk, far too casual)*  
> Old draft! <!-- a4_05_mayor_02 -->

MUSIC: the MAYOR motif re-enters on the grid, exactly as bright as before.

At the foot of the steps, Nana looks at him for exactly R8. She says nothing.

[BUTTON +13: on the blank line, in his round, happy hand, the Mayor writes *23:00 Home!* Then, from the same waistcoat pocket the folded page went into, he takes the Bake-Off stamp and stamps it: *A+*. `s_a4_05_home` A grade it hasn't earned.]

The Giggle goes home in twos and threes. As the crowd thins, Pip climbs up onto the MINGLE crate and sits down.

**Timing.** 18:49-19:14 · beat 25.0 s · **dialogue ≈ 7.1 s** (20 words at about 2.8 words a second), plus the sheet's 2.3 s reading hold (0.3 s a word plus 0.5 s, `GAG_BIBLE.md` §4.13); the breakdown's talk window is 8 s. Layout: up onto the rail 0-1.5 s · the locked line 1.5-4.9 s · the relief ripple 4.9-6.4 s · "boards" 6.4-8.1 s · the head-turn ripple 8.1-9.6 s · "OFFICIAL" 9.6-11.0 s · the lift and the flip 11.0-12.4 s · FREEZE and reading hold 12.4-14.7 s · the 4-f fold · MUTE 14 · "Old draft." 15.3-16.1 s · Nana's R8 · the button 16.8-19.0 s · the crowd goes home, and Pip climbs onto the crate, 19.0-25.0 s. Unscored ≈ 0.5 s (the MUTE 14). **The new words** all sit in the bright patter before the flip, as the breakdown asks, and nothing new comes after it. "Lovely, lovely weather!" is the "weather side" callback. **The button's A+** is the Bake-Off stamp from 1-09 ("Mm! A-plus!"): Hillvile grades with letters, a minute after Hellvile counted "...Seven." (`GAG_BIBLE.md` §6.19), and "Let's make it OFFICIAL!" sets it up. **As drawn (31 December):** he flies in over the heads of the town, loses a few feathers, and lands on the front of the stage on the motif's top note. The breath, the hats and both head turns are seen from the stage; the heads turn to the left, where the boards were. The grey sheet is as wide as the picture, with only his two eyes above it. The motif plays on under it and loses its last note in the pocket. "Home!" is written on the motif's first five notes and the stamp falls on the sixth. The town leaves to the left, never toward the Wall. Pip throws Mr. Flops up first, then climbs after him.

### SC54 · 4-06 · EXT. BANDSTAND, THE MINGLE CRATE - NIGHT
`19:14-19:46 · 0:32 · cap 26 · used 23`

The bandstand, emptied. The south boards still lie where the gust threw them. In the gap sits the crate, stencilled MINGLE · DO NOT OPEN, with a little stencilled rocket under the words `s_a2_03_crate`. PIP sits on it, legs swinging, Mr. Flops in their lap. Nana, Fuzz with the candle, Bonejangles, and Sunny with the pet are still here. The Mayor comes down the steps.

MUSIC: the PIP motif, pizzicato, slower than it was at 19:40.

> **PIP**  
> *(proud, tired)*  
> I didn't cry. <!-- a4_06_pip_01 -->

[R8]

> **PIP**  
> *(honest, smaller)*  
> I did a little. <!-- a4_06_pip_02 -->

[R13]

> **PIP**  
> *(very small; hopeful anyway)*  
> ...Not even one teeny firework? <!-- a4_06_pip_03 -->

MUSIC OUT.

The Mayor looks at the crate. [R13] Then at the Wall. [R13] Then down, at his own waistcoat. His paw is already on the pocket.

[HOLD 21]

*Crinkle.* Out comes the sparkler, still in its paper wrapper.

> **MAYOR**  
> *(quiet; deciding)*  
> One. <!-- a4_06_mayor_01 -->

[R13]

> **MAYOR**  
> *(a little warmer)*  
> A small one. <!-- a4_06_mayor_02 -->

[R13]

> **MAYOR**  
> *(to Pip, gently)*  
> For the patrol. <!-- a4_06_mayor_03 -->

Pip's ears go straight up. Pip hops down off the crate.

MUSIC: the MAYOR motif, slow.

> **PIP**  
> *(instantly official)*  
> Patrol! Three steps back! <!-- a4_06_pip_04 -->

[3x@8] Step. Step. Step. Pip stops and looks down at Mr. Flops. [R13] One more step, for Mr. Flops.

[BUTTON +13: without a word, Nana takes one small step back too.]

Fuzz holds out the last candle. The Mayor lights the sparkler from it himself, at arm's length. *Fsss.* White and gold. It is about the smallest firework there is, and it lights the whole of Pip's face from four steps away.

That was all he meant to do.

He looks at the crate. DO NOT OPEN. He gives the sparkler to Fuzz to mind. Fuzz, with a candle in one paw now and a sparkler in the other, puts both arms straight out to the sides and stands very still.

The Mayor opens the crate. The lid creaks for the first time in eleven years. Dust. Inside, packed in straw, is a nest of old rockets, each stencilled like the lid. He lifts out the smallest and blows the dust off. Underneath, the paper is pink. He shuts the lid.

Sunny holds out both arms, and he puts the rocket in them. He takes the sparkler back from Fuzz and turns to the old path up the hill. The others fall in behind him, with Pip four steps back.

**Timing.** 19:14-19:46 · beat 32.0 s · **dialogue ≈ 7.7 s** (23 words: Pip at the 1.3x cast tempo, the Mayor slow), plus 2.3 s of written gaps (R8, R13, HOLD 21, R13, R13); the breakdown's talk window is 10 s. Layout: the empty bandstand and the crate 0-2.0 s · Pip's three lines 2.0-6.5 s · the looks, R13 apart, 6.5-9.3 s · HOLD 21 · the crinkle, "One." / "A small one." / "For the patrol." 10.0-14.2 s · the hop down 14.2-15.0 s · "Patrol!..." 15.0-16.4 s · the steps, 8 f apart, then the fourth R13 later, 16.4-17.9 s · Nana's step at about 18.3 s · the candle and the sparkler 18.7-21.0 s · the crate, and Fuzz with both arms out, 21.0-23.0 s · the rocket 23.0-28.5 s · into Sunny's arms, and off, 28.5-32.0 s. Unscored ≈ 7.7 s, from Pip's last question to "For the patrol." **The sparkler (story pass F2)** is the one he took "to keep safe" in 1-10. He gives it back the only way he is allowed to. **The turn:** he meant one small one. The rocket is one more than he meant, which is how the hum goes too. **The gag** is the safety staging. The kid ends up well back from the grown-up with the fire, the extra step is the topper on a rule of three, and Father Fuzz's candle arm from 4-04 comes back as two. The lid is shut and the crate is behind them before anybody goes near the rocket with a light. **The callback:** in 1-10 Pip told Sunny "I'm the whole patrol." [R8] "And Mr. Flops!", so "For the patrol." is a firework for one kid and one toy, and the extra step is Mr. Flops' own. **As drawn (31 December):** he flaps down beside the crate, not down its steps. His look at the Wall is a short shot of the Wall itself, 0.6 s. The boards the gust took (1-20) lie on the grass at the right. Fuzz keeps both arms straight out, even while everybody walks off. The smallest rocket is grey with dust and pink only on its nose, where his paw wiped it; he blows the rest off, away from everybody, and the lid is shut before Sunny gets it. Nobody has put a lamp on again, so the candle is the only light until the sparkler catches. They leave straight toward us, because Pip has just stepped back to the right and SC55 walks to the right.

### SC55 · 4-07 · EXT. THE JOKE GRAVEYARD, LAUNCH HILL PATH - NIGHT
`19:46-19:57 · 0:11 · cap 0 · used 0`

The same movement: there is no pause at the bandstand and no new music. Side-on, at a constant walking pace, the procession crosses the JOKE GRAVEYARD from left to right:
* the Mayor first, the sparkler held well out in front of him, so that its light goes ahead over the grass;
* Sunny a good way behind him, with the rocket in both arms and the pet on their head;
* Nana, holding Pip's paw, with Mr. Flops;
* Fuzz, with the last candle;
* Bonejangles at the back, clicking softly as he walks.

MUSIC: the slow MAYOR motif carries on from the crate.

The light slides over the joke graves as they pass. SIGN: *Rest in pieces, Mr. Huggins the 1st* `s_a4_07_grave_huggins`. Others pass behind it, not held for reading: THE GREAT CAKE OF '89 `s_a4_07_grave_cake`, GRANDPA PUFF'S MOUSTACHE `s_a4_07_grave_moustache`.

Then it finds a small stone, child-sized, lettered in a child's hand. SIGN: FLUFFY THE CLOUD. DRIFTED. `s_a4_07_grave_fluffy` There is no year. On top of it sits a cupcake with pink icing, and it is fresh.

[MUTE 13] On frame 0 of it, the Mayor's wings stop. His feet don't.

His face goes sad for exactly R8. **FC:** 8 f of EXPR SAD, then EXPR HAPPY (canon W16).

The wings start again. The motif re-enters on the grid. He goes on.

Only Sunny, behind him, saw the wings stop. Sunny looks at the stone as they pass it, then at the back of the Mayor's hat, and keeps walking.

**Board note:** the camera stays low on the path, and the sky stays out of frame. No shot in this beat links the stone to the sky.

[BUTTON: the release is the wings starting again, and nothing else.]

**Timing.** 19:46-19:57 · beat 11.0 s · **no dialogue**. Layout: the procession and the joke graves 0-3.6 s (Mr. Huggins' stone in frame for at least 2.0 s) · the small stone enters at 3.6 s · the wings stop and MUTE 13 at 4.6 s, with the sad face for R8 inside it · the wings restart at 5.0 s · Sunny passes the stone 5.1-8.4 s · on up the hill 8.4-11.0 s. Unscored ≈ 0.4 s. **NO BUTTON ration:** the wings restarting is this beat's release, so 4-07 and 4-08 are not two un-buttoned beats in a row (`GAG_BIBLE.md` §4.17). **As drawn (31 December):** three shots (`pilot_proof/scenes/sc55.c`). The hillside is drawn at four levels of light and the sparkler decides which one is seen, so the light really finds each stone and leaves it again. Mr. Huggins' stone is taller than the Mayor's hat, and the words stay clear above it for the whole first shot. The small stone comes in lit, 1.0 s before the wings stop, with the cupcake on it. He looks down at it: the lids drop at the outside for exactly 8 f, and then the happy face is back. His feet and the sparkler go on through the quiet, so the two sounds that stop are the tune and the wings. The stone is getting dark again when Sunny passes it. Then Sunny looks up at the hat, over the cut and all the way up the hill.

### SC56 · 4-08 · EXT. LAUNCH HILL - NIGHT
`19:57-20:45 · 0:48 · PROTECTED HOLD 3 of 3 · ACT END · cap 1 · used 1`

The top of the hill. An old iron launch stand, rusted, points south over the Wall. Below lies the whole park, dark, with the Wall straight down the middle of it, on the frame's centre line.

The Mayor takes the rocket from Sunny and sets it in the stand. Pip stops well back, four steps behind the furthest grown-up, holding Mr. Flops tight. Sunny with the pet, Nana, Fuzz and Bonejangles stand in a loose line. At the very back, where nobody saw her arrive, stands MASCOTTY, perfectly still.

He touches the sparkler to the fuse. It catches. *Fsss.* The sparkler goes out in his paw. It was only a small one.

[MUTE] The score goes. The sequencer keeps time.

The rocket climbs [26 f], thin and quiet, and opens high over the Wall as a PINK HEART. *Thump*, soft, on frame 0 of the bloom, with no bang. The light ramps up over 8 f or more.

> **PIP**  
> *(barely voiced)*  
> ...Oh. <!-- a4_08_pip_01 -->

THE FACES. One wide, from below. Every face goes pink in a ripple [!RIPPLE]: Nana, Fuzz, Bonejangles, Sunny and the pet. And at the back, Mascotty's big bunny head, lit pink too.

THE MAYOR, close. He watches it. At the edges of his shot, the pixels bleed into crayon [8 f]: paper grain and a boiling line. For a moment the frame is the storybook again, and he is nine. His face stays his own (no crayon face for young Giggs, `GAG_BIBLE.md` §8.7).

[R26]

BRICK WIPE: bricks stack down the Wall line, 5 courses of 2 f each [10 f]. Then the wipe stops halfway.

THE SPLIT [60 f]. Left half: the hill, and the heart fading over the Wall. Right half: HELLVILE, shot tight. A sooty hand strikes a match, *scratch*, and lights a fuse, *fsss*. Beside it stands a table with two bowls on it. No faces. Each half keeps its own sound.

The wipe closes [10 f], right to left, with a trowel *tink* on the last course.

The pink heart sinks away in sparks. Then nothing.

Then, from the south, from over the Wall, a small PURPLE FIREWORK goes up and opens, small. *Thump.* It's an answer.

Nobody speaks. Every head turns to it [!RIPPLE]. Pink sparks and purple sparks fall side by side over the Wall.

The Mayor hums.

> **MAYOR**  
> *(hums the Mingle; one note further)*  
> Mm-mm, mm-mm-mm, mm-mm-mm, mm-mm-- <!-- a4_08_mayor_01 -->

**FC:** it is the same tune as at dawn (F major), and he gets exactly one note further than he did on the ladder. Then he stops.

[HOLD 4 s: 120 f] The last pink speck and the last purple speck over the Wall. Breathing idles only. No music, no gag.

[IRIS♥ out, 5 f] The heart iris closes on the two specks, with no *shwip*: the act's last beat takes no button, not even a sound one.

[NO BUTTON]

FADE TO BLACK.

> **ACT END (20:45).** There's no act-out line and no button. The last image is the pink heart fading over the Wall and a purple spark answering it. The tag starts after the black and a time cut.

**Timing.** 19:57-20:45 · beat 48.0 s · **dialogue ≈ 0.5 s** ("...Oh.") **plus the 4.6 s hum**; the breakdown's talk window is 0.5 s. Layout: the arrival and the stand 0-7.0 s (the slow MAYOR motif) · the lighting and the fuse 7.0-10.0 s · MUTE at 10.0 s · the climb (26 f) and the bloom at 10.9 s · "...Oh." at 11.5 s · the faces wide 12.0-18.0 s · the Mayor's close and the crayon bleed (8 f at 19.0 s) 18.0-21.0 s · R26 · the wipe in 21.9 s, the 60-f split 22.2-24.2 s, the wipe out to 24.5 s · the heart sinks 24.5-28.0 s · the purple firework 28.0-31.5 s · nobody speaks 31.5-37.0 s · the hum 37.0-41.6 s · HOLD 4 s, 41.6-45.6 s · the 5-f iris · black 45.8-48.0 s, then the time cut. Unscored ≈ 33 s, from the MUTE to the cut, less the hum. **Protected:** the final story beat, never trimmed or undercut. The split is D7's 2 s half-split. **Harding:** the firework blooms are ramped (Appendix B already logs 4-08). **As drawn (1 January):** thirteen shots (`pilot_proof/scenes/sc56.c`, with the hill, the view, the light and the fireworks in `hill_set.h`). Everything is drawn in its day colours, and the light decides which of them are seen: the sparkler, then the heart, then the purple answer. From the top of the hill the left half is Hillvile, with the river, the roofs, the tents and the bandstand. The right half is only black outlines, an edge of light and a few embers, so Season 1 still shows nothing of Hellvile. Everybody is seen from behind and dark, with a line of pink on them, and Mascotty is in the picture only from the moment the heart lights her. "...Oh." comes at 12.15 s, on Pip's own face, close; then the camera pulls back and the pink reaches Nana, Fuzz, Bonejangles, Sunny and the pet, and Mascotty last. The heart is in both of Nana's lenses, and in both of the Mayor's eyes. The crayon is at the edges for about two seconds and gives the night back before the wipe. In the split there is **one** heart over the Wall, and each side has half of it. The hum is the show's own Mingle (the creator's melody, C minor, 3/4, 150 bpm; now in `pilot_proof/mingle.h`), not the game's tune in F: its last eight notes, with the Ab he stopped on at dawn, a breath, and then the Eb, which is the tune's last note. He beats time with the burnt-out sparkler.

**END OF ACT FOUR**

---

## TAG, "Morning"
`20:45-21:20 · 0:35 · 2 beats · SC57-SC58 · cap 12 · used 12`

### SC57 · T-1 · INT. PINK DOOR COTTAGE - DAWN
`20:45-21:00 · 0:15 · cap 0 · used 0`

FADE IN [13 f] on a time cut. MUSIC: the HOME motif on the music box, from frame 0.

Inside, looking at the door. A little pink key turns in the lock, *click*. It's the key from the muffin. The PINK DOOR swings open and wobbles like jelly [JELLY: `TW_WOBBLE` at plush amplitude, 34%], *bwobble*. In the doorway, against the dawn: Sunny, the suitcase, and the pet on Sunny's head.

Sunny's first sight of home. One empty room, a crate and a window. That's all.

Sunny takes the key out of the lock and steps in. The door wobbles shut behind them. Sunny sets the suitcase down by the door, *thud*, soft. It stays packed.

There is one nail in the wall. Sunny hangs the key on it. It's the first thing of Sunny's in the house.

[BUTTON +13: the shut door is still wobbling, so the key is still swinging. On the wall behind it, for one swing, its shadow has two tiny horns.] **FC:** the key itself has none. The horns are only ever in the x-ray (1-09) and in this shadow.

Sunny crosses to the window, unfolds the tea towel and sets two eggshell halves side by side on the sill. The pet hops down off Sunny's head into one of them, curls up, and turns to face the window [13 f]. Through it, far off in the peach dawn, stands the Wall.

The other half stays empty.

**Timing.** 20:45-21:00 · beat 15.0 s · **no dialogue**. Layout: the fade 0-0.4 s · the key and the jelly door 0.4-3.0 s · the room 3.0-5.0 s · in, the door shut, the suitcase 5.0-7.2 s · the key on the nail 7.2-8.4 s · the button at about 8.8 s · the shells and the pet 9.7-13.5 s (the 13-f turn ends at 13.5 s) · hold to 15.0 s. The jelly door is canon. **As drawn (1 January):** nine shots (`pilot_proof/scenes/end.c`, with the cottage in `home_set.h`). HOME is played at 84, so the 15 seconds are seven bars, and the lock, the door, the suitcase and the key on its nail fall on beats. The room is one set: the pink door, a crate, the nail, the window and the sill. The light in it is the door's own. Shut, the door glows pink and its heart lies on the floor; open, the dawn comes in with Sunny's shadow in it. The light on the far wall wobbles with the jelly. Sunny stands still for 0.7 s in the doorway and looks, and that is the whole reaction. The shadow on the nail has its horns for one beat, and for that beat one tooth of the music box goes flat. The two shells on the sill are the halves Sunny tucked away in SC34.

### SC58 · T-2 · INT. PINK DOOR COTTAGE - CONTINUOUS
`21:00-21:20 · 0:20 · cap 12 · used 12`

A KNOCK. On a jelly door it doesn't knock at all: *bwomp. bwomp. bwomp.* [3x@15] The door wobbles with each one.

Sunny opens it. NANA PUDDIN stands on the step with two muffins on a napkin in one paw. Under her arm is her second pie dish, the one that had the blank name card at the Bake-Off. MUSIC: the NANA motif.

> **NANA**  
> *(warm, at the door)*  
> Morning, sweet pea. <!-- t2_nana_04 -->

One each: one muffin goes into Sunny's paws, and she sets the other on the sill beside the pet's eggshell.

Sunny holds theirs up to one ear and gives it a careful shake.

> **NANA**  
> *(amused; she knows)*  
> Just muffin. <!-- t2_nana_05 -->

She holds out the pie dish. It has been scrubbed clean. In the middle of it sits one cookie, burnt nearly black.

> **NANA**  
> *(lightly)*  
> Somebody returned my dish. <!-- t2_nana_01 -->

[R13] She doesn't say who. Her thumb rests on the rim of the dish for a moment [R21].

Then she sees the pet. Over the rim of the eggshell, still facing the Wall, poke two tiny horn nubs.

> **NANA**  
> *(knowing)*  
> Ah. <!-- t2_nana_02 -->

[R8]

> **NANA**  
> *(warm, amused, keeping a secret)*  
> ...He's teething. <!-- t2_nana_03 -->

[R21]

SMASH CUT TO: END CREDITS, on the ITS_FINE sting.

**Timing.** 21:00-21:20 · beat 20.0 s · **dialogue ≈ 6.1 s** (12 words at about 2.0 words a second), plus 1.4 s of gaps; the breakdown's talk window is 6 s. Layout: the knocks 0-2.0 s · the door 2.0-3.5 s · "Morning, sweet pea." 3.5-4.9 s · one each 4.9-7.2 s · the shake 7.2-8.8 s · "Just muffin." 8.8-9.8 s · the dish 9.8-11.5 s · "Somebody returned my dish." 11.5-13.5 s · R13 and the thumb (R21) to 14.6 s · the horn nubs 14.6-17.3 s · "Ah." · R8 · "...He's teething." 18.0-19.3 s · R21 · SMASH at 20.0 s. **The new words** ("Morning, sweet pea." and "Just muffin.") come at the door, before the dish line, as the breakdown asks. Nana never says who returned the dish. "...He's teething." is canon (Interlude I), and it is the only time the pet is "he". **As drawn (1 January):** fifteen shots. Every *bwomp* pushes a dent through the door, and the key on the nail jumps with it. Nana has the dish under her arm from her first frame. Sunny's shake is three short ones, and nothing rattles. The dish is seen twice from straight above, clean with one burnt cookie in the middle, and the second time Nana's thumb strokes the rim. The pet sits with its back to us. Its nubs are already there in the first shot of the sill, too small to notice, and they grow in two tiny steps, *tik*, *tik*, before Nana looks. She says "Ah." to the window and "...He's teething." to Sunny, and then she smiles with her eyes shut.

---

## END CREDITS
`21:20-21:50 · 0:30 · 1 beat · SC59 · no dialogue`

### SC59 · CR-1 · END CREDITS
`21:20-21:50 · 0:30 · cap 0 · used 0`

Frame 0 is the ITS_FINE sting from T-2's smash. Then comes a music-box arrangement of the theme's chorus hook, so the episode closes on the instrument it opened with.

CARD: the episode's title card from the main title. The pink paint has peeled off it now: MINGLE NIGHT. One last curl of pink hangs off the M. `s_cr1_title`

Then crayon storybook stills of the night, one every 4 s, each dissolving into the next over 13 f (the credits dither dissolve). They have paper grain and boiling lines, and the filter is on. Tonight is history now, and this is how history is told:
1. **The banner:** GIGGLE NIGHT over MINGLE, with the cupcake balloon tied over the N, facing front.
2. **The bubbles:** Sunny and the pet with the Bubble Wand, and bubbles rising with smiling Puff Demons inside.
3. **The Big Puff** bursting into hearts over the BAKE TEN tent: hearts and stuffing, and no red anywhere.
4. **Three candles** on the rail: two out, with curls of crayon smoke, and one burning gold.
5. **A pink heart** over the Wall, with small faces looking up at it.
6. **A purple firework** answering it from the other side.

The music-box hook plays through, then stops one note short of home. It is unresolved on the last frame. The Mingle tune is not heard: it stays unfinished, saved for the finale.

The credits sit in a CREAM window panel at the side of each still, clear of its focal point and never over a face.

**The credits list (draft for the creator).** Every voice line reads "[performer TBD]" until a recorded take replaces all of that role's TTS lines. A role still on TTS when the episode ships reads "Kokoro TTS (synthetic voice)". `show deliver --require human-voice` lists the roles still on TTS.

| Card | Over | Credit lines | Notes |
|---|---|---|---|
| 1 | The title card, 0-6 s | BOREagotchi TIME! in HELLVILE PARK... · "Mingle Night" · Created by [creator credit TBD] · Written by [writing credit TBD] | The creator confirms how they want to be credited. The provenance log (spec §10.8) covers how drafting help is disclosed in the description |
| 2 | Still 1, 6-10 s | VOICE CAST, in order of appearance: MAYOR GIGGS · STEAMY · KEVIN · HATTIE HAHA · MISS LULLA · BONEJANGLES | Mayor: the creator is recommended (breakdown §3.4). Steamy: TTS, or the creator with their own lilt. The rest: TTS until recorded |
| 3 | Still 2, 10-14 s | NANA PUDDIN · PIP · CLINKER · FATHER FUZZ · DR. BLOOM · GURGLE | Pip: the creator is recommended. Nana or Fuzz: the creator's third role. Clinker: stays Kokoro TTS (synthetic voice). GURGLE: one performer, who also performs the purr. The purr is not credited separately, so his name stays off screen in 101 |
| 4 | Still 3, 14-18 s | SUNNY . . . . . . . . . *(nothing after the dots)* · THE PET . . . . . beep. · MASCOTTY . . . . . (nobody knows who) · The Giggle crowd, the fog and the children of HaHaland . . . . . [walla performers TBD] | The three silent roles get gag credits. The walla, the fog and the kids stay Kokoro TTS (synthetic voices), voiced as adults |
| 5 | Still 4, 18-22 s | MUSIC · Main title "Huggle Up!": music and lyrics [TBD], vocal [TBD] · Score, "HaHaland Day" and "Mingle": [TBD] · Music-box arrangements: [TBD] · The pet's "beep." is the original GBA piezo | The credits follow D4's split sheet. While the vocal is the temp render, it reads "vocal: Kokoro TTS (synthetic voice)" |
| 6 | Still 5, 22-26 s | Animated in the BOREagotchi TIME! game engine (PS1) · Voices: Kokoro TTS · *[only if in the mix]* Salamander Grand Piano V3 by Alexander Holm, CC BY 3.0 · *[only if in the mix]* DWSD / freesound.org, CC BY | The two CC BY lines appear only if the mix log says those samples are in the episode (`SELF_MADE_ROADMAP.md` §7) |
| 7 | Still 6, 26-30 s | No citizens of either side were harmed in the making of this episode. · (The demons were.) · HaHaland: Population 500 lovely citizens. · © 2026 Dippinn Productions. All rights reserved. | The population line sets up the post-credits button. The © line waits on the entity (risk R1) |

**Timing.** 21:20-21:50 · beat 30.0 s · **no dialogue**. Layout: the sting on frame 0 · the title card 0-6.0 s · six stills at 6, 10, 14, 18, 22 and 26 s, each crossfading over 13 f · the hook left unresolved on the last frame at 30.0 s. Each card holds about 4 s; the busiest (cards 2 and 3, six names each) need about 2.3 s to read. **As drawn (1 January):** the sting is one cheerful bar with one wrong F# under it, and the F# is the last to go. Then the song's hook plays on the music box at 120, two bars for every picture, so each picture changes on a first beat; the last bar stops on the D before the C. On the card the blue of MINGLE NIGHT is back, and the last pink flakes come down past it. The six pictures are wax crayon, filled in with slanted strokes. The paper, the sky and the grass stand still, and only what was drawn on top wanders, 7.5 times a second. The letters in them are lettered by hand.

---

## POST-CREDITS BUTTON
`21:50-22:00 · 0:10 · 1 beat · SC60`

### SC60 · PC-1 · EXT. THE SEALED GATE - NIGHT
`21:50-22:00 · 0:10 (300 f) · cap 2 · used 2 (captioned babble)`

Night at the sealed gate, from the Hillvile side. SIGN: seven padlocks, KEEP OUT. FOREVER. `s_gate_keepout` The small barred grille, its shutter shut. SFX on frame 0: crickets, and a dry rustle of paper.

[0-90] In from frame left, over the top of the Wall, drifts the LOST PROPERTY lantern. It is unlit, with its crayon tag (`s_a1_10_tag`) and Sunny's pink "1" swinging under it. It sinks, slowly, out of sight behind the gate.

[R13, ~103] A wet CRUNCH. CC: *[wet crunch]*

[~110-158] From behind the gate comes a gurgle so deep the padlocks rattle: once (~118), twice (~133), three times (~148), each rattle bigger than the last.

> **GURGLE** (O.S.)  
> *(three deep, wet swells)*  
> gurgle. <!-- pc1_gurgle_01 -->

CC: *[GURGLE: gurgle.]*

[R13, ~161] BOING. The gate bulges outward once [`TW_BOING`] and settles. The shutter stays shut.

[R8 after it settles, ~180] A small dialogue box appears, whole, with no type-on. Its name plate reads GURGLE.

> **GURGLE** (O.S.)  
> *(a thoughtful gloop; then two syllables)*  
> ...needs salt. <!-- pc1_gurgle_02 -->

The box stays up for 42 f (~180-222). CC: *[GURGLE: ...needs salt.]*

[~225-250] From behind the gate comes a low, satisfied purr, dry and close. *(Non-speaking: GURGLE's performer, who plays Grumbleguts from 102. `PILOT_ROADMAP.md` D8.)* <!-- pc1_grum_01 --> CC: *[low purr]*

[~255] SMASH CUT TO: the DIPPINN PRODUCTIONS card.

The purr's tail is cut dead on frame 0. That hard audio cut is the cut's sound, so this is not a silent smash (Season 1 has none, `GAG_BIBLE.md` §4.7). After it, the card is silent.

[~289-300] On the card's last frame, very small:

> **GURGLE** (O.S.)  
> *(tiny; ends on the last frame)*  
> gurgle. <!-- pc1_gurgle_03 -->

CC: *[GURGLE: gurgle.]*

END OF EPISODE. 22:00:00.

**Timing.** 21:50-22:00 · beat 10.0 s (300 f) · **voice ≈ 2.7 s of captioned babble** (the gurgle under the rattles ≈ 1.6 s, "...needs salt." ≈ 0.8 s, the last "gurgle." ≈ 0.3 s) **plus a 0.8 s purr**; the breakdown's cap is 2 words. Layout, in frames, from the beat sheet: the lantern 0-90 · the crunch ≈ 103 · the rattles at ≈ 118, 133 and 148 · the BOING at ≈ 161 · the box ≈ 180-222 · the purr ≈ 225-250 · the smash to the card ≈ 255 · the last "gurgle." ends on frame 300. There's no score. **Grumbleguts is not seen:** there is nothing in the grille, the shutter never opens, and the only shape is the gate's one bulge. The "1" crosses the Wall, so HaHaland stays at Population 500. His belly rates the snack like everyone else tonight, and that closes the ratings runner. **As drawn (1 January):** two shots and the card. The first is wide, and the lantern goes down behind the battlements right over the gate. The cut in to the gate (f96) is on the same line, seven frames before the crunch. Seven padlocks hang on the gate, and each rattle shakes them further and brings more dust out of the arch. The BOING pushes the whole gate towards us once, sign and all. The crickets stop at the crunch and do not start again. The card is the studio's own wordmark (`docs/media/dippinn_productions.png`) at half its size, in `dippinn_mark.h`.

---

**END OF EPISODE 101**
