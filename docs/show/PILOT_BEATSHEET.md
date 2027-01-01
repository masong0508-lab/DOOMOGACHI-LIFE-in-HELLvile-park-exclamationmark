# BOREagotchi TIME! in HELLVILE PARK...
## Episode 101, "Mingle Night": Beat Sheet

| | |
|---|---|
| **Runtime** | **22:00 exactly** (1320 s, 39,600 frames at 30 fps nominal), including the cold open, the 0:50 main title, three eyecatch pairs, the tag, the end credits and the post-credits button. Every timecode below is computed from the beat lengths; the runtime proof is at the end. |
| **Shape** | Cold open, main title, four acts with an eyecatch pair at each break, tag, end credits, post-credits button |
| **Story clock** | 18:00 to midnight on Midsummer night. Act cards are the Mayor's festival clipboard; eyecatch cards carry the town clock |
| **Rating** | Submitted **TV-MA (V)** for graphic fantasy violence (the gore is on demons and monsters). Series TV-MA (L, S, V) from 102; 18+ elsewhere, 16+ where a territory's scale allows. Not made for kids. The four hard limits (`SERIES_OVERVIEW.md` §2) bind every beat: there is no suggestive material anywhere in the pilot, and the filter is on in every frame with a child in it |
| **Picture** | 384x216 native pixel canvas (the baseline; the W3 look-dev test confirms it against 480x270), scaled x5 nearest-neighbour to 1080p (x10 to UHD); 29.97 fps, with frame math at 30 nominal so the comic-timing ladder carries over from the game unchanged. The master frame rate is open decision D1 (`PILOT_ROADMAP.md`); every count in this sheet is at 30, and `GAG_BIBLE.md` Appendix A converts any of them to 24 |
| **Timing source** | This sheet is the single source of timing for Episode 101. Where another document gives a different TC or length, this sheet wins |
| **Companion docs** | `PILOT_ROADMAP.md` (front door), `PILOT_TREATMENT.md` (story, cast, locations), `PILOT_COLD_OPEN.md` (script), `COLD_OPEN_SHOTLIST.md` (board), `PRODUCTION_ROADMAP.md` (schedule and budget), `SERIES_OVERVIEW.md` (season), `GAG_BIBLE.md` (gag and standards rules) |

### How to read this sheet

* **TC** is programme time (mm:ss) from the first frame of the cold open. Beat lengths are whole seconds.
* **The ladder** (`comic_timing.md`): R2 blink (2 f), R3 react, R5 beat, **R8 take (267 ms)**, R13 hold, R21 pause, R26 deadpan.
* `{d}` **deadpan**: the line just appears, with no type-on, no bounce, no music. `{w}` is wobble text. `{..}` is a 13-f pause inside a line.
* **FREEZE**: that character's idle clock stops. **STILL**: every idle clock in frame stops. **HOLD n**: the shot holds n frames. **MUTE n**: the score is out for n frames while the sequencer keeps time, so the music re-enters on the grid.
* **INSERT** is a whiplash insert. It always runs **4 frames** (the broadcast minimum, subliminal-image rules), owns the audio for its length, and cuts back to the same shot with exactly one persistent change.
* **TRUTH INSERT** is a whiplash insert of a filtered moment as it really is (`GAG_BIBLE.md` §4.16): HaHaland's filter shows confetti, the truth shows the gore, and the gag is the switch. 4 frames, owns the audio, returns with one persistent change, never in a frame with a child. The pilot has three (2-03, and two in 3-01).
* **Elastic beats** for territorial cuts: the Giggle crawl 1-04 to 1-07 (the first cut, up to 15 s: 1-05 whole, then the duck's reply in 1-04 and the flap in 1-07, 3 s each; the page now joins the other stalls into one search, so they stay), 3-01 the cute run (+/-20 s; its two truth inserts sit in waves 1-2 and are never trimmed) and the bite test in 1-09 (up to 10 s). The bus in 1-01 can stretch by 5 s to absorb a shorter main title, but it has nothing left to give. The most the elastic beats can give is 45 s; Appendix G shows the version cuts that use them.
* **Protected holds** (never trimmed, never undercut): 3-04 Fuzz on the steps, 4-03 "...Seven." and 4-08 the firework.
* **Words.** This sheet wins for time. The script (`ep101/PILOT_SCRIPT_v2.md`) wins for words: where a line is quoted here in an older form, use the script's.
* **Order.** Beat numbers are locked, so a beat that moves keeps its number. Since the story pass of 30 December 2026 (`ep101/STORY_PASS.md`), 4-04 plays before 4-03.
* **Episode numbers.** Three-digit numbers (102, 107) are TV episodes. "Ep 2.6" style numbers are the game's chapter episodes, which the show adapts (game Ep 2.6 becomes TV 108).

## Rundown

| Segment | TC in | TC out | Length | Ends on |
|---|---|---|---|---|
| COLD OPEN, "The Last Mingle" | 00:00 | 01:40 | 1:40 | The CRACK, which is the main title's first downbeat |
| MAIN TITLE, "Doomtastic Times" (main title cut) | 01:40 | 02:30 | 0:50 | GIGGLE NIGHT, with MINGLE showing through the paint |
| ACT ONE, "18:00 Welcome!" | 02:30 | 08:02 | 5:32 | "...Clack." Bonejangles' ribcage lit purple |
| EYECATCH PAIR 1 | 08:02 | 08:12 | 0:10 | — |
| ACT TWO, "21:00 (we don't do that)" | 08:12 | 12:27 | 4:15 | "beep." The prize-case glass cracks |
| EYECATCH PAIR 2 | 12:27 | 12:37 | 0:10 | — |
| ACT THREE, "22:00 ~~Bedtime!~~ weather" | 12:37 | 16:52 | 4:15 | "We'll wait." The last flame is a blue bead |
| EYECATCH PAIR 3 | 16:52 | 17:02 | 0:10 | — |
| ACT FOUR, "23:00 ________" | 17:02 | 20:45 | 3:43 | The answering firework; the hum one note further. NO BUTTON |
| TAG, "Morning" | 20:45 | 21:20 | 0:35 | "...He's teething." |
| END CREDITS | 21:20 | 21:50 | 0:30 | The music-box hook, unresolved |
| POST-CREDITS BUTTON | 21:50 | 22:00 | 0:10 | GURGLE: "...needs salt."; his purr / Dippinn card: "gurgle." |
| **Total** | **00:00** | **22:00** | **22:00** | |

---

## COLD OPEN, "The Last Mingle"
**00:00 to 01:40 (1:40; 6 beats)**

Crayon storybook, then a match cut to pixel art. No narrator: captions are in a child's hand, so the first spoken words of the series are the Mayor's "...Hee. Hee." Full script: `PILOT_COLD_OPEN.md`. Shot-by-shot board: `COLD_OPEN_SHOTLIST.md` (shot numbers below).

### CO-1 · 00:00 to 00:03 · 0:03
**INSERT. A CRAYON CALENDAR PAGE (STORYBOOK)**

| | |
|---|---|
| **What happens** | A child's crayon circles MIDSUMMER on a calendar page and scribbles fireworks round it, outside the lines. |
| **Joke / scare** | None. It promises the look: children's-book crayon on paper grain, lines boiling on twos. |
| **Timing** | Crayon scratch on frame 0. The music box enters at frame 60. |
| **Music / SFX** | MINGLE on the music box (F major, 96 bpm, head C-F-A-F). Crayon scratch. |
| **Build / reuse** | Shot 1. `PAL_CRAYON`, 2-frame line boil. |

### CO-2 · 00:03 to 00:33 · 0:30
**EXT. HELLVILE PARK, THE BANDSTAND (ONE PARK) - NIGHT (STORYBOOK, LONG AGO)**

| | |
|---|---|
| **What happens** | Circle iris in on one park with no Wall. A cupcake tower on the north table, a soup cauldron on the south. Kids run across the bridge both ways. From behind, a small cherub holds a cloud on a string; two small horned hands set down two bowls. Fireworks. The cloud looks up with heart eyes. The string slips, and the small hand stays open. The cloud drifts south after the last spark.<br>SUPERS (typing on): "Every Midsummer night, the whole park had one party." / "It was called the Mingle." / "It loved fireworks." / "The string slipped. Nobody noticed." / "Not everybody went home." |
| **Joke / scare** | The first sad thing in the series, played as a lullaby. No faces on the cherub or the imp: friendship only, identities held for F4. |
| **Timing** | Iris opens in 13 f. Crowd ripple 0-3 f. Bowls clink 15 f apart. The loop slips R8 after the last burst, then HOLD 13 on the empty hand. The music box MUTES for 29 f mid-phrase, on the exact note where the Mayor will stop humming. |
| **Music / SFX** | Music box; soft crowd babble; firework thumps on alternate beats; a single PLUCK on the slip. |
| **Build / reuse** | Shots 2-8. |

### CO-3 · 00:33 to 00:41 · 0:08
**EXT. HELLVILE PARK, THE BANDSTAND - NIGHT (STORYBOOK, LATER)**

| | |
|---|---|
| **What happens** | SMASH to the same framing with a Wall through the bandstand. The crayon has lost its pink. Two bowls on the south table, one cupcake on the north.<br>Deadpan SUPER (appears, no type-on): "Nobody talks about why." |
| **Joke / scare** | The thesis as one composition: one party, cut in half. |
| **Timing** | THUD on frame 0, RUMBLE shake 13 f, then silence. The caption appears 2 s in. |
| **Music / SFX** | Silence: the first music-free stretch of the series. |
| **Build / reuse** | Shot 9. The Wall sits exactly on the frame's vertical centre line (x = 192), the line every brick wipe in the series will use. |

### CO-4 · 00:41 to 00:56 · 0:15
**EXT. HELLVILE PARK, THE BANDSTAND BANNER - NIGHT (STORYBOOK)**

| | |
|---|---|
| **What happens** | A crayon banner reads MINGLE. A pink paint roller crosses it from frame left and leaves GIGGLE.<br>SUPERS pop on the beat: "Now there's a different party." / "Same night." / "Half a park." Then the deadpan appears: "No fireworks." |
| **Joke / scare** | List-and-break. "Half a park." is the first laugh; the deadpan is the break. |
| **Timing** | The roller crosses in 30 f, squeak on its first frame. Captions land on music-box downbeats (POP, 4-6 f, overshoot). The music cuts for the deadpan and holds R26 of silence, then the music box picks its phrase back up and carries into the match cut. |
| **Music / SFX** | The music box returns thinner, one voice. Roller squeak. |
| **Build / reuse** | Shots 10-11. |

### CO-5 · 00:56 to 01:17 · 0:21
**EXT. HELLVILE PARK, BANDSTAND - DAWN (MIDSUMMER)**

| | |
|---|---|
| **What happens** | MATCH CUT to pixel art on the same frame: the real banner at dawn, GIGGLE in wet pink paint. Mayor Giggs is up a ladder with a roller, humming the Mingle. He stops on the same note. MAYOR: "...Hee. Hee." The fountain giggles back, late. The wet N of MINGLE blooms back through the pink; he rolls it out three times and it blooms back three times, bigger each time, and the third bleeds red, with a red drip (paint: the series' first red, `PILOT_ROADMAP.md` D16). Topper: he ties a cupcake balloon over it and pats it. MAYOR: "Perfect." He glances south at the boarded half and the Wall. FREEZE; his wings stop. INSERT (crayon): the small empty hand, the string sliding off. Back to the same shot with one change: the balloon has turned to face the Wall. He turns it back and gives it a firm pat. MAYOR: "Stay." He climbs down, briskly. |
| **Joke / scare** | The rule of three on the bleeding N, and the balloon turning (the first wrongness). "Stay." is the button: he talks to it like a pet. |
| **Timing** | The hum takes over from the music box at its exact pitch on frame 0. Stop + R8. The fountain giggles 8 f (267 ms) after his line. Rule of three: roll and bloom alternate at 15/16 f; three roller squeaks, each lower; the third bloom adds a red drip (CANDY's deepest red, not BLOOD: the truth's ramp stays out of the cold open, which has children in it); topper R13 later (TINK). FREEZE 13 into the 4-f INSERT, which owns the audio; a rubber creak 2 f after the cut back; his eyes slide at R8; he turns it back at R13; "Stay." 17 f after. |
| **Music / SFX** | MINGLE hummed, dry and close. HEE_HEE as speech. Fountain giggle. Three descending roller squeaks. TINK. PLUCK (insert). Balloon creak and squeak. Ladder clacks in threes. |
| **Build / reuse** | Shots 12-18. Mayor preset must be a cherub (the trailer's TK_MAYOR is a sheep). |

### CO-6 · 01:17 to 01:40 · 0:23
**EXT. FOUNTAIN PLAZA / NANA'S BAKERY WINDOW - DAWN**

| | |
|---|---|
| **What happens** | High and wide on the plaza waking up pastel: citizens string lanterns; a poster reads MIDSUMMER GIGGLE TONIGHT! (half the park, all the fun!). At the far edge, Mascotty stands perfectly still. Drift to Nana's bakery window: two of everything. Nana's woolly paw tucks a tea towel round an egg, sets a small lamp beside it, lingers, withdraws. A tag turns: "for whoever's next". CLOSE ON THE EGG: a far bus horn (two notes), a wobble; the horn nearer (three notes), a bigger wobble. A heart iris closes on the egg and holds in silence. CRACK. |
| **Joke / scare** | Mascotty's stillness (W4), the series' first background wrongness. The egg is the hand-off. |
| **Timing** | Lantern-stringers ripple 0-3 f. Each wobble lands 30 f after its horn. The heart iris closes in 5 f and holds about 2 s in silence. The crack is frame 0 of the main title and the first downbeat of the song. |
| **Music / SFX** | HaHaland Day in a dawn arrangement (music box and celesta, low) under the plaza and the window; dawn birds; the fountain. The bus horn plays the first two, then three, notes of the theme's chorus hook (conform to the master). The score drops out on the heart iris, so the crack lands out of silence. |
| **Build / reuse** | Shots 19-21. Egg sprite from `artgen` props. |

---

## MAIN TITLE, "Doomtastic Times" (main title cut)
**01:40 to 02:30 (0:50; 7 beats)**

A locked 0:50 block, boarded by song section and conformed to the master in `docs/show/theme/` when it lands. Section TCs below are provisional. Beat 1-01 (the bus drive) is the elastic shot that absorbs up to +/-5 s, so the episode stays at 22:00. Mascotty never pops in; she is simply in every verse shot, perfectly still.

### MT-1 · 01:40 to 01:46 · 0:06
**INTRO: HAHALAND FROM ABOVE**

| | |
|---|---|
| **What happens** | White flash off the crack. Crane up over pastel HaHaland; the logo letters drop on the intro hits. |
| **Joke / scare** | The promise: the sweetest town you ever saw. |
| **Timing** | White flash 3 f max at reduced luminance. Letters enter on DROP (4-6 f, squash 1.22-1.38 wide). |
| **Music / SFX** | Song intro. |
| **Build / reuse** | Trailer s02 (parallax crane-up), re-staged 16:9. |

### MT-2 · 01:46 to 01:59 · 0:13
**A-MELO (VERSE): THE CAST POPS IN**

| | |
|---|---|
| **What happens** | The cast pops in on the beat, each with a CUTE-skin name plate: Sunny and the suitcase, the pet, Mayor Giggs, Nana, Pip with Mr. Flops, Father Fuzz, Dr. Bloom, Steamy, Hattie, Grampy, Bonejangles at his ribs, and Rivet (welding mask and sparks only). Pilot variant: Grumbleguts does not pop in (from 102 he enters rear first with a record scratch, the only cast member who enters backwards, in a verse shot of his own with no child in it). |
| **Joke / scare** | Mascotty never pops in. She is in every verse shot, perfectly still. |
| **Timing** | POP entrances 4-6 f with overshoot (0.4x to 1.2x), one per beat. |
| **Music / SFX** | Verse. |
| **Build / reuse** | Chibi presets (see the treatment's fix list). |

### MT-3 · 01:59 to 02:06 · 0:07
**B-MELO (PRE-CHORUS): THE MIRRORED KNOCK**

| | |
|---|---|
| **What happens** | Pan to the Wall. A brick wipe runs down the Wall line and opens a split screen. Both sides run at the Wall, mirrored frame for frame, and knock on the same beat. The Hellvile side is silhouettes only. |
| **Joke / scare** | Both halves want the same thing, and neither can see the other. |
| **Timing** | Mirrored to the frame. Knocks land on the song's two snare hits. |
| **Music / SFX** | Pre-chorus; the knocks are in the mix. |
| **Build / reuse** | Trailer s03 (town pan to the Wall). |

### MT-4 · 02:06 to 02:08 · 0:02
**DROP: THE GATE**

| | |
|---|---|
| **What happens** | The song's drop is the record scratch. The camera stops on the gate: seven padlocks, KEEP OUT. FOREVER., and a small barred grille, its shutter shut (the plant for 102). |
| **Joke / scare** | Brakes on the fun. |
| **Timing** | Tape-stop into 14 f of near-silence, then the drop. |
| **Music / SFX** | The song's own drop (the demo's "Hell slide" bar, or its equivalent in the master). |

### MT-5 · 02:08 to 02:21 · 0:13
**SABI (CHORUS): HELLIFY**

| | |
|---|---|
| **What happens** | On the lift, hellify rots the verse shots pixel by pixel. The first-person corridor flips from the filter to the truth on the downbeat, on the chorus's sweetest line: a Puff Demon bursts into red mist and gibs across the lens while the vocal keeps smiling. Three candles go out in rhythm. Behind the shut grille, a big round rear silhouette presses against the gate and bounces once: BOING; the padlocks jump. |
| **Joke / scare** | The DOOM half arrives as a promise, and the cute song over it is part of the joke: the theme stays sugary and the picture does the brutality. The silhouette is Grumbleguts' only appearance in the pilot: no detail, no face. He debuts in 102. |
| **Timing** | Hellify 0 to 16 over 21 f. The burst on the downbeat, its gibs sliding off the lens on twos by the next bar. Candles out on beats 1, 3 and 5. One BOING on the last bar, the padlocks jumping 2 f after it. Red local to the burst (Harding). No child in the corridor shot. |
| **Music / SFX** | Chorus. |
| **Build / reuse** | Trailer s10 (raycaster, cute/brutal), s11 (candles). |

### MT-6 · 02:21 to 02:26 · 0:05
**END POSE: THE LOGO**

| | |
|---|---|
| **What happens** | The frame splits at the Wall; the pastel and Hellvile halves meet on the logo. The Mayor's pink paint roller crosses the logo and paints over the red drip (squeak). On the last chord the drip bleeds back through. |
| **Joke / scare** | HaHaland paints over things (GIGGLE over MINGLE), and they bleed back: the show's thesis on its own logo. No sticker (`GAG_BIBLE.md` §6.20). |
| **Timing** | The roller crosses in 30 f from frame 15, squeak on its first frame; the bleed-back lands on the last chord (the one persistent change). |
| **Music / SFX** | Roller squeak. Last chord. |
| **Build / reuse** | `docs/media/title.png` logo, rebuilt at 384x216, + the roller from CO-4/CO-5. |

### MT-7 · 02:26 to 02:30 · 0:04
**PILOT TITLE CARD**

| | |
|---|---|
| **What happens** | 13 f of silence. "beep." The last sparkle is purple, and it sinks (the canon Chapter 1 card button). Dissolve to the Giggle banner: the episode title reads GIGGLE NIGHT, with MINGLE showing through the wet paint. |
| **Joke / scare** | The episode's real title is visible under the fake one. |
| **Timing** | 13 f mute, "beep.", sparkle sink over 21 f, dissolve 13 f. |
| **Music / SFX** | BEEP (raw GBA piezo). |

---

## ACT ONE, "18:00 Welcome!"
**02:30 to 08:02 (5:32; 14 beats)**

**Act card:** The Mayor's festival clipboard in the CREAM window skin, his handwriting popping in line by line: 18:00 Welcome! · 19:00 Bake-Off! · 20:00 Bandstand! · 21:00 (we don't do that) · 22:00 Bedtime! "18:00 Welcome!" gets a tick. HEE_HEE bell on frame 0.

### 1-01 · 02:30 to 02:43 · 0:13
**ACT CARD / EXT. CANDY HILLS ROAD - SUNSET (18:00)**

| | |
|---|---|
| **What happens** | Act card (3 s). A pink bus, already halfway across the candy hills, holds its constant speed and brakes with a record scratch. Sunny is thrown off the step; the suitcase lands 8 f later and bounces. The bus leaves. |
| **Joke / scare** | The record-scratch brake and the late suitcase. |
| **Timing** | Card lines pop 8 f apart. The bus has no easing; constant speed is the gag. SCRATCH = tape-stop over 5 f, 14 f of silence, then the small sting: the suitcase BOING. **At its shortest:** the crossing can stretch by up to 5 s for the main title conform, but it has nothing left to give. |
| **Music / SFX** | HaHaland Day (C major, 140 bpm) from the bus radio, cut by the SCRATCH. BOING. |
| **Build / reuse** | Trailer s03 (town pan and record-scratch brake). |

### 1-02 · 02:43 to 03:03 · 0:20
**EXT. TOWN SIGN - SUNSET**

| | |
|---|---|
| **What happens** | "HaHaland! Population: 500 lovely citizens." It updates to 501, and the "1" falls off. Under the 500, a 1000 has been painted over. Sunny holds the "1" back up against the sign, twice, and twice it falls. In pencil, someone has added "and Sunny." Nobody is here. A pink ticket flutters onto Sunny's head: MIDSUMMER GIGGLE, ADMIT ONE (NEW). On its back: "NEW? You count once you have been welcomed. See the Mayor." The fallen "1" rolls away downhill toward the lanterns, and Sunny goes after it. |
| **Joke / scare** | The falling "1" starts the population runner: HaHaland stays at 500 until "Population: 1,001." The pencilled "and Sunny." is the warmth under the joke. **The want:** from here on we can see what Sunny is after, which is to be counted (`ep101/STORY_PASS.md`, F1). |
| **Timing** | TINK R8 after the update. Sunny's first try holds for R13; the second is held up with both paws and falls when the second paw comes off (a rule of three TINKs). The pencil line appears R13 later with a pencil scratch on frame 0. The ticket lands on a 4-f squash; its back holds 3.8 s for reading. |
| **Music / SFX** | No score except two bars of the HOME motif (music box) under the pencil line. |

### 1-03 · 03:03 to 03:16 · 0:13
**EXT. GIGGLING FOUNTAIN, PARK GATE - SUNSET**

| | |
|---|---|
| **What happens** | Sunny follows the "1" to the park gate under the GIGGLE banner, where the cupcake balloon still faces front, and loses it among the lanterns. The Giggling Fountain giggles at nobody, late. A soggy page turns in the basin: WELCOME SPEECH, p.1, with "Hee. Hee." in the margin wherever a sentence used to be. Sunny holds the ticket beside it (*welcomed*, *welcome*) and stops still. The fountain giggles again, on time: "...Hee." |
| **Joke / scare** | W1, the late giggle, planted plainly. B-plot (S107 "Speech Notes"): page one. No speech, no welcome; no welcome, no "1": Sunny now has a page to give back. |
| **Timing** | The late giggle comes R8 after Sunny reaches the basin; the on-time "...Hee." R5 after Sunny stops. |
| **Music / SFX** | Fountain giggle FX. Festival walla and HaHaland Day from the park, filtered with distance. |

### 1-04 · 03:16 to 03:32 · 0:16
**EXT. THE MIDSUMMER GIGGLE, HOOK-A-DUCK - DUSK**

| | |
|---|---|
| **What happens** | Steamy (frogling, bath-house keeper) runs the Hook-a-Duck. STEAMY: "This is Duckworth! That's Quackers. He bites. And that's..." [SHOCK] "...Huh. I don't know that one." One duck faces the Wall. It squeaks by itself. Steamy squeaks a duck back at it, nervously, and it answers: three, then one. She turns to Sunny's wet page instead, and reads it upside down: "The Mayor's! He loses it every Midsummer. Try the comedian." She points with Quackers. He bites. |
| **Joke / scare** | List-and-break, with the squeak exchange as the scare and the *blub* of Duckworth, sunk behind her back, as the button. **Therefore:** the page is the Mayor's, and the comedian may know where he is. |
| **Timing** | Names 15-16 f apart. SHOCK emote on a POP. The lone squeak R13 after; Steamy's answer R8 after that; the reply 3-then-1 at 15 f, with R26 before the last. The *blub* sits under her line and costs no time. |
| **Music / SFX** | Diegetic HaHaland Day (fair speakers). SQUEAK x6. *Blub.* |

### 1-05 · 03:32 to 03:41 · 0:09
**EXT. THE MIDSUMMER GIGGLE, FACE PAINTING - DUSK**

| | |
|---|---|
| **What happens** | Kevin, who has three eyes, runs face painting: ANY FACE (within reason). Sunny stops with the page. KEVIN: "Yep. Three eyes. Go on, you can look." Only the third eye blinks. KEVIN: "Everyone asks about the first two. Nobody asks about the third one." [R8] "He's very sensitive." Sunny holds the page higher. The first two eyes look helpfully at the bandstand. The third looks at the Wall. Kevin doesn't notice. |
| **Joke / scare** | The two-beat gag, a sad-funny button (canon line), and an answer nobody hears: one eye knows where the trouble is. |
| **Timing** | The first line starts on the cut. R5 to the blink (a 2-f lid). R13 to the button. The eyes take the last second. |
| **Music / SFX** | Diegetic fair music. A tiny blink TIK. |

### 1-06 · 03:41 to 03:57 · 0:16
**EXT. THE MIDSUMMER GIGGLE, HATTIE'S TENT - DUSK**

| | |
|---|---|
| **What happens** | HATTIE HAHA, LIVE! (mostly). Hattie, a plushie comedian on a crate, takes Sunny's page as a prop and reads off it: "Knock knock." CROWD: "Who's there?" HATTIE: "Exactly! Nobody ever says! Thank you, I'm here all night." The tent laughs in a ripple. She looks at the page for her next one: there is nothing on it at all. A second laugh comes from beyond the Wall, late. Hattie looks toward it. HATTIE: "...Yikes." From the next tent, much closer: *shh.* |
| **Joke / scare** | The episode's first joke that is also a scare. It also seeds her Ep 4.7 festival opener, on a stage in this same spot. |
| **Timing** | Ripple 0-3 f. She reads the page, front and back, under the laugh. The late laugh lands R8 after it dies, the same lag as the fountain (the lag is a series rule). "Yikes." is a deadpan at R26, with no music. The shush comes R21 later and carries over the cut. |
| **Music / SFX** | Snort-laugh ripple; the music ducks to nothing for the deadpan. |

### 1-07 · 03:57 to 04:10 · 0:13
**EXT. THE MIDSUMMER GIGGLE, MISS LULLA'S CRAFT TENT - DUSK**

| | |
|---|---|
| **What happens** | A finger on a pair of lips: Miss Lulla, who can see Hattie through the tie in the canvas. They keep quiet together. Eleven children's drawings on a string; every one shows the same crowned purple cloud. MISS LULLA: "They all drew the same friend. Purple cloud, little crown. I've no idea who he is." The last one is on the same cream paper as Sunny's page. She turns it over: blank. Through the tent flap, a sign by the Wall reads Cloud Nine Vapor, COMING SOON, flickering purple (a sign only, with no product). In the bobbing crowd outside, Mascotty is perfectly still. A spotlight comes on at the bandstand, and Lulla points Sunny at it. |
| **Joke / scare** | No punchline: a rest after four gags in a row (W12 and W4). |
| **Timing** | The drawings pan at constant speed, under the line. The flap gets its five seconds: the sign flickers twice, 21 f apart; Mascotty's idle clock is stopped while every other citizen bobs; the spotlight is the last second. |
| **Music / SFX** | Diegetic HaHaland Day, ducked 6 dB inside the tent. |

### 1-08 · 04:10 to 04:59 · 0:49
**EXT. BANDSTAND (NORTH HALF) - DUSK**

| | |
|---|---|
| **What happens** | A spotlight finds Sunny. MAYOR: "Welcome, welcome! I'm Mayor Gigglesworth. Friends call me Giggs. Enemies don't exist!" He reaches for his speech. The clipboard is empty. "I've given it four hundred times..." [R8] "...and I can't find a single PAGE." Sunny holds page one up, high, for him to read. "Page one! Oh, I like you. You can stay." [R8] **"...Once I've welcomed you. Can't count you before the speech. It's the rule. I wrote it. I think."** (to the crowd) "Speech at eight o'clock, everybody!" Sunny's eyes go to the boarded half; the camera drifts after them; the Mayor steps into the lens. "Hellvile Park has two sides. This side, and..." [FREEZE, HOLD 13] "...the weather side!" {d}"We don't talk about the other side." [HOLD 13] The fountain giggles, late. "Hee. Hee." Bonejangles plays a fanfare on his ribs: "Clack clack!" |
| **Joke / scare** | The theme line, use 1 of 3, as a joke. The lens-block. The rule he wrote, he thinks. **Therefore** pages two and three matter: no speech, no "1". |
| **Timing** | Page one goes up at arm's length in both paws: 4-01 repeats this pose and this framing. The camera creeps at 0.04 px/f (canon) until he blocks it. FREEZE 13 with the music tape-stopped. Deadpan with no music; HOLD 13; fountain R8. The fanfare brings the music back on the downbeat. |
| **Music / SFX** | HaHaland Day live from the bandstand. TAPESTOP into the freeze. HEE_HEE. Rib-xylophone FANFARE. |

### 1-09 · 04:59 to 05:54 · 0:55
**EXT. BAKE TENT - NIGHT (19:00)**

| | |
|---|---|
| **What happens** | Clipboard insert: 19:00 Bake-Off! Nana Puddin's stall has two of everything, including two pies; the second has a blank name card. Beside them, a big square tin: NANA'S RECIPES on its side, and a pie sticker over the word on its lid (M...E). MAYOR (judging): "Who's the second one for?" NANA: "Habit, sweet pea." She lifts a tray of muffins out of the tin. "Your new house key's baked in one of these muffins. Don't ask me which. I forgot. I always forget." Bite test: raisin, raisin, "that's a button," then a crunch. INSERT (x-ray): the key has tiny horns. The tray goes back in the tin, on top of something folded, and the tin stays on the stall. Under the twin pies, page two, which she folds into a plate: "Have the crimp off mine, love. His speech'll catch the crumbs." Then the egg in a tea towel: "It's been waiting for the right person." She holds on to it a beat too long. "The last one hatched into a little demon! Ha! Only kidding." [R8] "...Mostly." |
| **Joke / scare** | The bite-test rule of three, then "...Mostly." B-plot: page two, as a plate. **The tin** is Act Three's goal, put down in plain sight (story pass F3). |
| **Timing** | Bites 15-16 f apart, each crunch bigger, pitch stepping down. The x-ray INSERT runs 4 f (the game uses 3; the show's broadcast minimum is 4). Hesitation R13; R8 before "...Mostly." |
| **Music / SFX** | NANA motif. Bite crunches. A 4-f tone under the x-ray. Music out for "...Mostly." |

### 1-10 · 05:54 to 06:26 · 0:32
**EXT. FUN FAIR, LANTERN STRING - NIGHT (19:40)**

| | |
|---|---|
| **What happens** | Pip, in a JUNIOR FESTIVAL PATROL sash with Mr. Flops under one arm, is hanging Sunny's fallen "1" from a lantern, tagged LOST PROPERTY in crayon. PIP: "Found your number one! Lost stuff goes on a lantern, so the owner can find it." Sunny puts a paw up for it. "Are you counted yet?" Sunny isn't. "Patrol rules." Then: "When do the fireworks start?" MAYOR (passing): "There's a lovely..." [FREEZE 13] "...nothing! Nothing at nine!" Clipboard insert: 21:00 (we don't do that). Pip holds up one sparkler, still in its wrapper: "For nine o'clock. Patrol brought one." The Mayor comes back and takes it, kindly and fast: "Lovely! I'll keep that safe." *Crinkle.* Pip's paw stays up, open. PIP (to Sunny): "I saw fireworks once. But I was a baby, so it doesn't count." |
| **Joke / scare** | "...nothing!" and the clipboard. The Mayor walks back in backwards. Then the open paw, which is the small open hand of CO-2 again. It plants the LOST PROPERTY lantern for the post-credits, and **the sparkler, the only firework in town** (story pass F2). |
| **Timing** | Mayor FREEZE 13 with his wings stopped. The clipboard insert is a held 1 s insert, not a whiplash. He returns at exactly the speed he left. R13 on the open paw. Pip's lines run at 1.3x the cast tempo. **Safety:** the sparkler never leaves its wrapper here; Pip never lights it and never holds a flame. |
| **Music / SFX** | PIP motif (pizzicato). HaHaland Day ducked. A paper crinkle. |

### 1-11 · 06:26 to 06:44 · 0:18
**EXT. FUN FAIR, EDGE OF THE CROWD - NIGHT (19:55)**

| | |
|---|---|
| **What happens** | Mascotty stands at the edge of the crowd, paw closed on a paper with one word on its corner: *Hee.* Sunny stops in front of her. Neither moves. The crowd bobs round two perfectly still figures. Her paw opens: page three. Sunny takes it. She waves, very slowly. |
| **Joke / scare** | The pilot's scene between two characters who never speak: creepy, then sweet. B-plot: page three. |
| **Timing** | R21 of stillness from both (both idle clocks stopped; only the crowd moves). The paw opens over 8 f. The wave plays at quarter speed. |
| **Music / SFX** | Music out entirely; crowd walla only. One music-box note on the wave. |

### 1-12 · 06:44 to 07:07 · 0:23
**EXT. BANDSTAND - NIGHT (20:00)**

| | |
|---|---|
| **What happens** | The Mayor reads the whole speech to the town, all three pages. It is one sentence. MAYOR: "Welcome to HaHaland, where..." {d}"hee. hee." [HOLD 13] "Short and sweet! It kills every time." The crowd ripples with laughter. So Sunny is welcomed: "Five hundred and one! ...Where's your one?" PIP: "Lost property. It's on a lantern." MAYOR: "Straight after the..." [FREEZE 13] "...nothing." He clips the pages in behind his schedule. Among them is a fourth sheet in a different colour, which he does not turn over. Bonejangles strikes up the bandstand set on his ribs. |
| **Joke / scare** | The three-page speech is one sentence long (S107, canon). **But:** the "1" is one lantern away, right after the fireworks, on the one night this town has none. |
| **Timing** | Ellipsis dots 8 f each. HOLD 13. Crowd ripple 0-3 f. The cheer fits in the gap before "Where's your one?". FREEZE 13. The fourth sheet is on screen for 1 s (a rewatch clue). |
| **Music / SFX** | Bonejangles' rib-xylophone HaHaland Day: the hook in C major, diegetic. |

### 1-13 · 07:07 to 07:32 · 0:25
**EXT. THE MIDSUMMER GIGGLE - NIGHT (21:00)**

| | |
|---|---|
| **What happens** | The town clock strikes nine. The whole Giggle looks up. The sky is empty. One cricket. Far off, a balloon pops. Pip isn't looking at the sky: Pip is looking at the Mayor's pocket. He pats it shut. *Crinkle.* MAYOR: "...Hee. Hee." INSERT: beyond the Wall, a pipe heaves a purple sigh. Back with one change: every lantern flame leans south. From the Wall: thump, thump, thump... thump. Mascotty thumps her foot back, three, then one. Only Sunny sees. |
| **Joke / scare** | "21:00 (we don't do that)" paid off as an empty sky. **Therefore** something that loved the fireworks knocks to ask where they are (story pass F2). The pipe insert is a rewatch clue for the plumbing reveal (S2E7). |
| **Timing** | Clock strike on frame 0. Look-up ripple 0-3 f. MUTE, then R26 of silence; the cricket; the balloon pop R21 later. The INSERT owns the audio for 4 f (a low sigh, no music); the flames gutter 2 f after the cut back. Thumps 15 f apart, a gap of R26, then the fourth. |
| **Music / SFX** | No score (the sequencer keeps running under the mute). **No OMINOUS cue yet**: canon holds it back until the fog, so the fog stays the first real scare. |

### 1-14 · 07:32 to 08:02 · 0:30
**EXT. BANDSTAND / THE BOARDS - NIGHT**

| | |
|---|---|
| **What happens** | Fog pours over the boards. The lanterns go out from the south, faster and faster. Red eyes pop open in the fog: one pair, then more. Every eye goes still. A voice made of many voices: {w}"come and PLAY with us" (the second "us" in a child's voice). The fog drifts toward Lulla's craft tent, where a card in crayon says PIP IS IN. At his FREE HUGS booth, Father Fuzz freezes. INSERT (his point of view): the kids' tent eleven years ago tonight, a cloud-shaped lady with glowing eyes, a crowned silhouette behind her, with no string. Back with one change: his paws are shaking. The fog turns away from the tent, toward the music. Bonejangles plays on, and the fourth note of his tune bends from C to B♭. |
| **Joke / scare** | None. The first real scare of the series: comic timing with the release removed. |
| **Timing** | Lanterns go out on an accelerating curve (21, 13, 8, 5, 3, 2 f). Eyes: an accelerating three plus one (R8, R5, R3). MUTE 40. {w} wobble text. The kids'-tent INSERT runs 4 f. The fog never reaches the tent (canon; hard limit 3 staging). The pitch bend takes 13 f. |
| **Music / SFX** | **The first OMINOUS cue of the series enters with the fog.** The possession inhale (10-f stretch, 5-f hold, FWOOMP) as the fog enters the ribs. The HOOK pivots to the RIFF on the shared E-E-G cell. |
| **Build / reuse** | Trailer s07 (possession inhale), s08 (party freeze). One emissive ribcage layer for Bonejangles. |

> **ACT OUT (08:02).** Every lantern is out. One light is left in the park: Bonejangles' ribcage, glowing purple from the inside. Everything else in frame still bobs; his skull turns to camera, slowly (26 f). {d}**"...Clack."** Cut on the click, which is the frame-0 sound of the OUT card.
>
> *The question the break leaves:* What is inside him?

*Act check: 13 + 20 + 13 + 16 + 9 + 16 + 13 + 49 + 55 + 32 + 18 + 23 + 25 + 30 = 332 s = 5:32.*

---

## EYECATCH PAIR 1
**08:02 to 08:12 (0:10; 2 beats)**

### EC1-OUT · 08:02 to 08:07 · 0:05
**OUT CARD: THE LANTERN (clock 21:00)**

| | |
|---|---|
| **What happens** | A paper lantern printed with the logo, the Giggle banner behind it, the town clock in the corner at 21:00. Pure HaHaland. |
| **Joke / scare** | — |
| **Timing** | Frame 0: the act-out click, then the HEE_HEE bell. A seamless 5 s loop. |
| **Music / SFX** | A 2-bar cut of the theme's hook in major. |

### EC1-IN · 08:07 to 08:12 · 0:05
**IN CARD: THE LANTERN, ONE CHANGE**

| | |
|---|---|
| **What happens** | A 4-f hellify flash, then the same card with exactly one persistent change: the lantern glows purple from the inside, like a ribcage. Season runner: Mascotty stands tiny in the deep background by the banner pole (8 px tall; see the treatment). |
| **Joke / scare** | "Previously on" in one change. |
| **Timing** | Hellify flash 4 f at reduced luminance (Harding-checked). |
| **Music / SFX** | The hook turned minor (the RIFF), resolving on the ITS_FINE sting rearranged into the theme's key. |

---

## ACT TWO, "21:00 (we don't do that)"
**08:12 to 12:27 (4:15; 8 beats)**

**Act card:** The clipboard, "21:00 (we don't do that)" now underlined twice in a nervous hand.

### 2-01 · 08:12 to 08:34 · 0:22
**ACT CARD / EXT. BANDSTAND - NIGHT**

| | |
|---|---|
| **What happens** | Bonejangles stops bobbing. His eye sockets go red; his ribcage glows purple like a paper lantern; the ribs keep playing by themselves. Two voices, the second running late: POSSESSED BONEJANGLES: "We came on the fog, and we came for the cake. / We came for the party you only half make." |
| **Joke / scare** | Possession shown as stillness, not body horror. |
| **Timing** | bob = 0 on frame 0 of the act. The possessed idle: ears and ribs twitch too fast. The second voice is slid exactly 8 f behind the first. |
| **Music / SFX** | The RIFF (E minor) on the ribs becomes the score. A low OMINOUS bed. |

### 2-02 · 08:34 to 09:07 · 0:33
**EXT. BANDSTAND - CONTINUOUS**

| | |
|---|---|
| **What happens** | The ratings. Nana, by reflex: "...Pie, sweet pea?" The ribs stop. POSSESSED BONEJANGLES: "Six." [R8] {d}"Needs death." The Mayor shakes skull sprinkles onto a cupcake and holds it out, hopefully: "Four. Too much death." The Mayor holds up his speech: "Two." He lowers it, slowly. |
| **Joke / scare** | The ratings runner begins: a rule of three with the numbers stepping down, escalating to the personal. Clinker's two canon ratings (Chain Q) plus one. |
| **Timing** | Offers 15-16 f apart. Topper R13 later (the speech lowering). |
| **Music / SFX** | The ribs fall silent for each rating; the deadpan "Needs death." plays in silence. |

### 2-03 · 09:07 to 09:37 · 0:30
**EXT. FUN FAIR - NIGHT**

| | |
|---|---|
| **What happens** | Panic, accelerating. The Mayor dives under a cake table: "Everybody stay calm! I'll be under here. Being calm!" Puff Demons spill from the ribs into the fun fair. The teacups spin backwards. A Puff Demon is sucked into a backwards-spinning teacup and sprays out as confetti. **TRUTH INSERT (4 f):** the same frame as it really is: the demon shredded in a red spiral. Back with one change: the inside of that teacup is red, and stays red. In the Absolutely Not Scary House, every cardboard ghost turns to face the Wall. A gust of fog tears the bandstand boards loose; underneath is a crate stencilled MINGLE, DO NOT OPEN. PIP: "FIREWORKS!" EVERYONE: "NOT NOW, PIP." In the background the same gust snaps a lantern string, and the LOST PROPERTY lantern with Sunny's "1" floats free into the dark, toward the Wall. Nobody notices. |
| **Joke / scare** | "Being calm!" and "NOT NOW, PIP." The first truth insert: the show tells you what the confetti is. |
| **Timing** | The stampede runs on an accelerating curve, with a sweat drop every third frame. The insert lands on a RIFF downbeat and owns the audio; it is cut into a wide of the teacups with no child in frame (Pip's "FIREWORKS!" is its own shot, after it, framed off the teacups, so the red cup is never in a frame with a child). "NOT NOW, PIP." staggered 0-3 f. The lantern drift is background only, with no cut to it. |
| **Music / SFX** | The RIFF at swing tempo (dial S2). Demon squeaks. Teacups whirring in reverse. A wet shred (4 f), then the RIFF re-enters on the grid. |

### 2-04 · 09:37 to 10:12 · 0:35
**EXT. FUN FAIR, THE STAMPEDE - NIGHT**

| | |
|---|---|
| **What happens** | The hatch. In Sunny's arms the egg wobbles, then wobbles faster, and hatches on the RIFF's downbeat: a white flash, two glossy eyes. The chaos plays on behind in silence. The smallest speech bubble in the show: "beep." A deadpan SUPER appears: "...it's fine." The nearest Puff Demons flinch. The possessed Bonejangles turns. [R13] "...Ten." |
| **Joke / scare** | The series' signature gag: hatched in hell. |
| **Timing** | Wobble period 6 f, then 3. White flash 3 f max at reduced luminance. HOLD 21 and MUTE 29 (the sequencer keeps running; the music re-enters on the grid). R8 to the caption. Demon flinch ripple 0-3 f. R13 to "...Ten." |
| **Music / SFX** | RIFF downbeat, then mute, then the BEEP (the raw GBA piezo, the one sound kept unprocessed), then re-entry on the grid. |
| **Build / reuse** | Trailer s04 (pet hatch), recoloured from LCD green to the cute palette. |

### 2-05 · 10:12 to 10:40 · 0:28
**EXT. BANDSTAND STEPS - NIGHT**

| | |
|---|---|
| **What happens** | Father Fuzz and Dr. Bloom push through the crowd. BLOOM (taking Bonejangles' wrist): "No pulse." [R8] "He never has one." Fuzz sets three candles on the rail. FUZZ: "Three parts. The rhythm, the water, the name. Three tries." He rolls up his plush sleeves. "A demon is a frightened thing in a loud coat. You take the coat off." |
| **Joke / scare** | "He never has one." The creed is played straight: it states the rule of the show's procedural. |
| **Timing** | R8 to the button. The candles land 15 f apart, each with a TAP shake. |
| **Music / SFX** | The RIFF ducks out for the pulse check. The FUZZ hymn motif enters, small. Candle TINKs. |

### 2-06 · 10:40 to 11:20 · 0:40
**EXT. BANDSTAND - NIGHT**

| | |
|---|---|
| **What happens** | Try 1. FUZZ: "THE POWER OF CUDDLES COMPELS YOU!" POSSESSED BONEJANGLES: "...One." The prayer-rhythm duel: Fuzz claps his hymn, and the ribs answer with the same notes in minor, dragging him later and later until his own hymn turns minor. Kazoo notes step down, and the first candle goes out. FAIL x1. |
| **Joke / scare** | The battle cry, and its rating. |
| **Timing** | The duel runs on the 140 bpm grid; Fuzz drifts 8 f late over 4 bars. Kazoo: 3 notes, 15 f apart. Candle out with a red flash local to the candle, 3 f max (a single flash, reduced saturation; never full-screen). FAIL x1 SLAMs in from 2.0x. |
| **Music / SFX** | FUZZ hymn against the RIFF. KAZOO. The FAIL sting. |
| **Build / reuse** | Trailer s11 (exorcism rule of three). |

### 2-07 · 11:20 to 12:00 · 0:40
**EXT. BANDSTAND BOARDS - NIGHT**

| | |
|---|---|
| **What happens** | The clue. The ribs stop; chalk dust falls from his finger bones as he writes on the boards: "Down by the Wall where the pumps go clink, / we work all night, and we-" [STILL 13] POSSESSED BONEJANGLES: "...Three. Needs an ending." PIP: "Something over the Wall keeps going clink. Like in the poem." NANA: "Last Mingle, somebody gave my pie a six." [R8] "Said it needed salt. The CHEEK." FUZZ: "If we find out its name, we can send it home!" NANA: "Everybody signed my sheet. It's in my recipe tin." MAYOR (from under the table): "...And where's the tin?" NANA: "On my stall. I'll get it." One step, and Pip has caught her paw. She stays. Everyone turns. The stall is across a fun fair full of red eyes. |
| **Joke / scare** | The bones rate their own poem. |
| **Timing** | The chalk writes at constant speed and stops mid-word. STILL 13: every idle clock stops. The turn is a crowd ripple 0-3 f. Push in on the tent's open flap, with the tin at the back of a stall, very small; eyes blink in the dark at R8 intervals. |
| **Music / SFX** | No score while the bones write: chalk scrape only. After "clink" in the poem, a faint real clink answers from the Wall (a rewatch clue). The RIFF returns low for the turn. |

### 2-08 · 12:00 to 12:27 · 0:27
**EXT. WHACK-AN-IMP BOOTH - NIGHT**

| | |
|---|---|
| **What happens** | Sunny looks at the tent, at the eyes, and back. Between them is the Whack-an-Imp booth; its plastic imps pop up, see the fog, and pull their lids shut. On the counter stands Rivet's welded prize case. On velvet inside: a Bubble Wand, a Pump Shotgun (Rivet's welded build: a bath-house bellows, a drainpipe, a bike bell) and a welded saw (`PILOT_ROADMAP.md` D15). Each prize has two name tags, a cute one pinned over a brutal one: PARTY PUMP over SLAUGHTER, PURRING SAW over MEATCLEAVER (the Bubble Wand's tag just says BUBBLE WAND). The sign: "TOP PRIZE. Please don't. —R". Sunny puts a paw on the glass. The pet, newborn, on Sunny's head: "beep." |
| **Joke / scare** | The imps hiding. Rivet's sign (she stays unseen until TV 108, game Ep 2.6). The two name tags plant the HUD flip in 3-03. |
| **Timing** | Imps pop up in a ripple and shut 2 f apart. The paw lands on a 4-f squash. R13 to "beep." |
| **Music / SFX** | The RIFF drops out. The RIVET motif (G mixolydian plus anvil) as a 2-bar sting under the sign. Silence. "beep." |

> **ACT OUT (12:27).** One candle out, two left, and the only name that might work is in a tin across a fair full of red eyes. Paw on the glass. **"beep."** The glass cracks on frame 0 of the OUT card.
>
> *The question the break leaves:* Can a silent newcomer, one day in town, with a one-hour-old pet, cross a fair full of red eyes?

*Act check: 22 + 33 + 30 + 35 + 28 + 40 + 40 + 27 = 255 s = 4:15.*

---

## EYECATCH PAIR 2
**12:27 to 12:37 (0:10; 2 beats)**

### EC2-OUT · 12:27 to 12:32 · 0:05
**OUT CARD: THE EGGSHELLS (clock 21:40)**

| | |
|---|---|
| **What happens** | Two eggshell halves hung on the lantern string, with a tiny "beep." bubble. The town clock reads 21:40. |
| **Joke / scare** | — |
| **Timing** | Frame 0: the glass crack, then the HEE_HEE bell. |
| **Music / SFX** | The hook in major, 2 bars. |

### EC2-IN · 12:32 to 12:37 · 0:05
**IN CARD: THE EGGSHELLS, ONE CHANGE**

| | |
|---|---|
| **What happens** | A 4-f hellify flash, then one persistent change: a tiny Puff Demon sits in the second shell, beeping lower. Mascotty is at the same deep-background depth as in pair 1. |
| **Joke / scare** | The demon copies the pet. |
| **Timing** | Hellify flash 4 f, reduced luminance. |
| **Music / SFX** | RIFF, resolving on ITS_FINE. |

---

## ACT THREE, "22:00 ~~Bedtime!~~ weather"
**12:37 to 16:52 (4:15; 7 beats)**

**Act card:** The clipboard: "Bedtime!" crossed out, "weather" written over it.

### 3-01 · 12:37 to 13:27 · 0:50
**ACT CARD / EXT. FUN FAIR - NIGHT (CUTE MODE)**

| | |
|---|---|
| **What happens** | Cute mode, side view. Sunny and the pet cross the fair with the Bubble Wand, trapping Puff Demons in bubbles that float up and pop into hearts and plush stuffing. **Wave 1, TRUTH INSERT (4 f):** a bubbled demon pops into a cartoon heart; the truth: an anatomical heart, still beating, falls out of the burst. Back with one change: one of the cartoon hearts on the grass is beating. **Wave 2, TRUTH INSERT (4 f):** a Bubble Wand hit, as it really is; back with one change: the wand's next bubbles come out faintly pink. Jokes come only between waves: Steamy, hiding in the duck pool, hooks a bubbled demon by reflex. STEAMY: "...I don't know that one either." |
| **Joke / scare** | Steamy's callback: same words, new context. Filter, filter, then (3-02 and 3-03) the truth: a rule of three across the beats. |
| **Timing** | Waves on 4-bar phrases; pops on the beat with a POP shake. The inserts land on a pop's beat, in waves 1 and 2 only. One joke only, between waves 2 and 3. **Elastic +/-20 s**: the trim takes wave 3 and the wave tails, never the inserts. No child in frame. |
| **Music / SFX** | The cute arrangement of the HOOK (dial S1). POP, SPARKLE; each insert owns the audio (a wet pop). |
| **Build / reuse** | The game's CUTE gore set, plus two truth frames from the BRUTAL set. Puff Demon sprites from `artgen`. |

### 3-02 · 13:27 to 13:42 · 0:15
**EXT. BAKE TENT - NIGHT**

| | |
|---|---|
| **What happens** | The demons stack into one Big Puff perched on the bake tent. Bubbles bounce off it. Sunny looks at the Pump Shotgun. The pet looks at Sunny. Sunny looks at the camera. "beep." The pump squeaks (the filter's sound). SCRATCH. Silence. CHK-CHK (the truth's). |
| **Joke / scare** | The look chain, ending on the camera; the squeak is the last cute sound. |
| **Timing** | Three bubble bounces 15 f apart, each bigger. Looks R8 apart. The squeak, then SCRATCH: tape-stop over 5 f, 14 f of silence, then the small sting: CHK-CHK. |
| **Music / SFX** | The cute HOOK, the squeak, SCRATCH, silence, CHK-CHK. |
| **Build / reuse** | Big Puff = the Puff Demon sprite at 3x. |

### 3-03 · 13:42 to 14:22 · 0:40
**INT. THE ABSOLUTELY NOT SCARY HOUSE - NIGHT (FIRST PERSON)**

| | |
|---|---|
| **What happens** | The brutal register, and the truth. First person through the funhouse shortcut to the back of the bake tent (sign: "NOTHING INSIDE! (we checked) —Mayor"). The HUD slams in: hearts for health, shells for ammo, the pet's face in the centre slot glancing left and right, the weapon plate (PARTY PUMP, which flips to SLAUGHTER on the first shot), and a tiny plate, RIP AND TEAR... GENTLY. The mode label reads GORE: BRUTAL; a HELLVILE PARK BOARD OF DECENCY (approved) sticker slaps over it, and **the first shell blows the sticker off the HUD in a spray of red**; it flutters down the lens. Cardboard ghosts, and real Puff Demons among them: buckshot turns the demons into red mist, gibs and loose eyeballs, and the pet's HUD face grins. A cardboard ghost hit by mistake just falls over flat, and the HUD face winces. |
| **Joke / scare** | The show announces its own rating as a joke, then breaks it: the episode's one sticker, and it loses (`GAG_BIBLE.md` §6.20). |
| **Timing** | In: SCRATCH, then hellify rots the palette over 21 f. The HUD slams on the insert song's downbeat. GORE: BRUTAL holds 8 f; the sticker SLAMs in 4 f and is blown off 13 f later on the first blast (hit-stop 2 f, `SHK_SHOTGUN`); the plate flips on the same frame. Every blast has a sound on frame 0 and a gore button (an eyeball rolls to a stop facing the Wall; a tooth *tink*s off the lens). Sunny is never seen hurt: a hit is a splash of demon blood on the lens and a heart popping off the HUD. Splatter slides off the lens on twos; red stays local (Harding). No child in the funhouse. |
| **Music / SFX** | **Insert song:** the TV-size chorus of "Doomtastic Times" in its DOOM-side arrangement (dial S3/S4). Fallback if no DOOM-side stem exists: the trailer RIFF, with the theme's hook quoted on the last blast. Shotgun SFX: the trailer's blast recipe, the CHK-CHK, wet bursts; the sticker's blow-off is a paper rip inside the blast. |
| **Build / reuse** | Trailer s10 raycaster, re-staged 16:9. 32-px HUD strip; pet face in 5 states; the weapon plate in two states. + The truth gore set (the game's BRUTAL set); lens splatter on twos; the sticker and its blow-off. |

### 3-04 · 14:22 to 15:02 · 0:40
**EXT. BANDSTAND - NIGHT**

| | |
|---|---|
| **What happens** | WHIPLASH CUT: the insert song drops to silence. BLOOM: "Father, don't." FUZZ: "Nothing is unhuggable." He hugs the possessed bandleader. The ribs play a terrible minor chord. Kazoo; the second candle goes out. FAIL x2. Fuzz sits down on the steps. FUZZ: "Eleven years ago tonight, I hugged someone who needed it." [R13] "It didn't work then either." HOLD 4 s. No gag. |
| **Joke / scare** | None after the chord. The hard cut from the gore to silence is the whiplash. **Protected hold 1 of 3.** |
| **Timing** | A hard cut, with the sequencer running under the mute so the song can re-enter on the grid. The chord lands on the hug's contact frame. HOLD 4 s (120 f) with breathing idles only. |
| **Music / SFX** | Silence. The minor chord (detuned rib xylophone). KAZOO. Then nothing. |

### 3-05 · 15:02 to 15:32 · 0:30
**INT. BAKE TENT - NIGHT (FIRST PERSON)**

| | |
|---|---|
| **What happens** | Back in first person, and the song re-enters on the grid. The tin, pie sticker and all, sits under the Big Puff. On the HUD, the pet's face grows a horn nub and glares. A "beep." makes the Big Puff flinch; the last shell takes half its face. CLICK: empty. The weapon slot spins to the saw, and its plate flips PURRING SAW → MEATCLEAVER (`PILOT_ROADMAP.md` D15). A rev. It saws the Big Puff top to bottom in a geyser over the tent; the lens is painted red, with a slow drip. The button: an eyeball rolls to a stop on Nana's tin, facing the Wall. A REWIND takes the show back to the filter: hearts raining down, one tuft of stuffing landing on the tin, and one change: the tent sign now reads BAKE TEN. (Without D15: the last shell, and the Big Puff bursts in a red shower; the same eyeball, the same REWIND.) |
| **Joke / scare** | The switch both ways: the truth, then the filter, with BAKE TEN as the one persistent change. No sticker. |
| **Timing** | 900 f at 30: re-entry on the bar line and the tin 0-120; the horn nub pops in 4 f at ~150; the beep ~200; the flinch R5 after it; the last shell ~260 (hit-stop 3 f, `SHK_SHOTGUN`); CLICK ~360, then R13 of silence; the slot spin and plate flip ~380-400; the rev ~420-450; the saw ~450-600 (the boss pop: hit-stop 8 f at 30, plus 1 reduced white frame); the red lens holds and drips ~600-660 (the red ramps in over 8 f and drains over 13 f or more); REWIND out of hellify over 21 f ~660-681; the filter's hearts, the stuffing and BAKE TEN to 900. **First-person total: 3-03 + 3-05 = 70 s (cap 75 s).** No child in the tent; the REWIND clears the eyeball before the tin reaches Pip in 3-06. |
| **Music / SFX** | The insert song's chorus to its last hit; the saw's rev under the chorus's last hit (it purrs, then screams). REWIND. A cute bed. |

### 3-06 · 15:32 to 16:07 · 0:35
**EXT. BANDSTAND STEPS - NIGHT**

| | |
|---|---|
| **What happens** | The tin opens with the same *Tunk* as in 1-09. Nana lifts out the tray, with the muffins nobody got to. Under it are her Mingle keepsakes, including a slip that reads "Charlotte's turn: #9". Under them, a sheet: MIDSUMMER MINGLE, WHO'S BRINGING WHAT? Names from both sides share one column. "Nox: bone soup (2 bowls)". "Giggs: cupcakes (+1)": the Mayor folds it over, fast. "Charlotte: cookies (sorry)": Nana's thumb rests on it for a moment. "Fuzz: hugs". "Bonejangles: music". And "Clinker: a poem (will rate yours)". |
| **Joke / scare** | "(will rate yours)": the clue lands as a laugh. The Mayor's "(+1)" fold. |
| **Timing** | Names read down at a constant 26 f each, with a small pop. The fold takes 4 f. Nana's thumb holds R21. "Clinker" comes last, HOLD 13. |
| **Music / SFX** | A 2-bar NANA motif fragment, then silence for the last name. |

### 3-07 · 16:07 to 16:52 · 0:45
**EXT. BANDSTAND - NIGHT**

| | |
|---|---|
| **What happens** | Try 3. FUZZ: "All three. From the top." The rhythm: the pet beeps on every beat, the crowd claps in, and the hymn holds in major. The water: Sunny pours a cupped paw of holy water, gently, onto the ribs. The name: Fuzz lifts the sheet. FUZZ: "Cl-" [FREEZE]. MAYOR (quietly, from the steps): "Father." {..} "Nobody on this side says those names." Every adult freezes. The last flame shrinks to a blue bead. POSSESSED BONEJANGLES (both voices): {d}"We'll wait." |
| **Joke / scare** | None. The scare is the town itself. |
| **Timing** | The beep is the metronome on the 140 bpm grid; claps ripple in 0-3 f. The pour takes 21 f. "Cl-" cuts off on frame 0 of a FREEZE; the adults' idle clocks stop in a ripple; only the possessed bones keep twitching. The flame shrinks over 26 f. "We'll wait." is a deadpan with no music. |
| **Music / SFX** | FUZZ hymn in major + BEEP metronome + claps. MUTE on "Cl-". The WALL motif (E-F-E-B♭) on the flame. |

> **ACT OUT (16:52).** Rhythm and water have both landed, and the name is written right there. The Mayor: **"Father. Nobody on this side says those names."** Every adult is frozen. The last flame is a blue bead. {d}**"We'll wait."** Cut on the flame's gutter, the frame-0 sound of the OUT card.
>
> *The question the break leaves:* Who on this side will say it?

*Act check: 50 + 15 + 40 + 40 + 30 + 35 + 45 = 255 s = 4:15.*

---

## EYECATCH PAIR 3
**16:52 to 17:02 (0:10; 2 beats)**

### EC3-OUT · 16:52 to 16:57 · 0:05
**OUT CARD: THREE CANDLES (clock 22:59)**

| | |
|---|---|
| **What happens** | Three candles on the bandstand rail, two of them out. The town clock reads 22:59. |
| **Joke / scare** | — |
| **Timing** | Frame 0: the flame's gutter, then the HEE_HEE bell. |
| **Music / SFX** | The hook in major, 2 bars. |

### EC3-IN · 16:57 to 17:02 · 0:05
**IN CARD: THREE CANDLES, ONE CHANGE**

| | |
|---|---|
| **What happens** | A 4-f hellify flash, then one persistent change: the last flame leans toward the Wall. Mascotty, same depth. |
| **Joke / scare** | — |
| **Timing** | Hellify flash 4 f, reduced luminance. |
| **Music / SFX** | RIFF, resolving on ITS_FINE. |

---

## ACT FOUR, "23:00 ________"
**17:02 to 20:45 (3:43; 8 beats)**

**Act card:** The clipboard's next line, "23:00 ________". It is blank: the Mayor never planned past bedtime. Faint mirror-writing shows through the paper from the sheets clipped behind it.

### 4-01 · 17:02 to 17:25 · 0:23
**ACT CARD / EXT. BANDSTAND - NIGHT**

| | |
|---|---|
| **What happens** | The freeze holds. NANA: "Cl..." Her eyes go to the Mayor. The Mayor looks at the sky. Sunny opens their mouth. Nothing comes. The pet looks at Sunny. Sunny closes it. The blue bead leans toward the Wall. Then Sunny walks up to Father Fuzz, takes the sheet out of his stopped paw, turns round and holds it up: high, in both paws, for somebody to read. It is the pose of page one in 1-08. Nobody looks. Down at the foot of the steps, somebody sniffs. |
| **Joke / scare** | None. Sunny's silence made into a choice, and then into an act (story pass F4); the countdown to Sunny's three canon lines starts here. |
| **Timing** | The card runs 3 s; its HEE_HEE bell plays once, flat. Look chain R13 each. Sunny's mouth opens over 8 f and closes over 13. The walk takes 2.4 s. The page is up by 19.6 s and stays up until the cut. The sniff comes at 22.0 s. |
| **Music / SFX** | Silence. One sniff. |

### 4-02 · 17:25 to 17:55 · 0:30
**EXT. BANDSTAND - CONTINUOUS**

| | |
|---|---|
| **What happens** | Pip, crying, holds Mr. Flops in a headlock and looks from face to face, then up at the sheet. PIP: "My eyes are just doing a rain." [R13] "...It's just a NAME!" Pip takes Mr. Flops by one ear and marches up the steps, past Bloom, past Fuzz, to stand under the page. MUTE ALL. Pip's voice alone, unprocessed: "CLINKER! The name is CLINKER! It says so RIGHT HERE!" On the last three words Pip's paw jabs the page. The TRUE NAME motif, then the CHOIR. The purple drains from the ribs and the town thaws. Fuzz looks at his empty paw, then at the small person beside him. |
| **Joke / scare** | None. A kid saying the thing out loud is the show's thesis, delivered as courage. Sunny holds it up and Pip reads it out: it takes both. Fuzz and Sunny are between Pip and the bones the whole time; the fog never touches them. |
| **Timing** | R13 between Pip's lines. The march takes 1.5 s. MUTE ALL, then R5 before the shout. One jab a word on the last three words. The purple drains over 21 f. |
| **Music / SFX** | TRUE NAME motif, then a soft CHOIR (not triumphant). |

### 4-04 · 17:55 to 18:15 · 0:20
**EXT. BANDSTAND STEPS - NIGHT**

| | |
|---|---|
| **What happens** | The breath leaves the ribs as a small, tired puff trailing chalk dust, and drifts south toward the sealed gate in the Wall beside the bandstand. Bonejangles stays folded over, his sockets dark. Nobody's home yet. On the steps Fuzz looks at him, then at his own paws. FUZZ: "...I got lucky." [R13] "You can't run a church on luck." Sunny hugs him anyway. No line. His candle arm goes straight out to the side. Far behind them the puff reaches the gate (its grille's shutter shut) and waits at the keyhole. |
| **Joke / scare** | Sincere, and kept light: the pilot's name was a lucky shout, not a true rite, so his Ch3 crisis is seeded, not spent. **It plays before 4-03** (story pass F5): the bones are still empty, so his doubt is a real question. The hug answers "Nothing is unhuggable." |
| **Timing** | The puff drifts behind everything else at constant speed, from 2.5 s to 14.0 s. R13. The hug lands on a 6-f squash, with no sound but plush. |
| **Music / SFX** | GOODBYE motif under the puff. It makes room for the FUZZ hymn's amen, solo, 2 bars. |

### 4-03 · 18:15 to 18:49 · 0:34
**EXT. BANDSTAND STEPS / THE SEALED GATE - NIGHT**

| | |
|---|---|
| **What happens** | Beside the hug, two warm pinpricks light in a heap of bones. BONEJANGLES (himself again): "...Clack?" [R13] Everybody on the steps breathes out: it worked. "Something was in there with me. It kept trying to finish a poem." He sees the puff, still waiting at the keyhole. He plays the hook on his ribs, in major, and finishes the poem for it: "Down by the Wall where the pumps go clink, / we work all night, and we dream in pink." The puff waits for the last note, then goes through the keyhole. From the other side, small, and for the first time on time: "...Seven." HOLD 4 s, with Fuzz and Sunny still mid-hug. |
| **Joke / scare** | The last rating of the runner is the emotional peak. **Protected hold 2 of 3.** "Something" and "it", never "she": "The Bottle" (107) keeps "That was a PERSON." |
| **Timing** | The couplet runs over 4 bars at 140 bpm. R21 of silence. "...Seven." lands on time: the 8-f lag is gone, because the voice was always on the other side. HOLD 4 s. No button. |
| **Music / SFX** | The HOOK in major on the ribs (the redeemed form). Silence for "...Seven." |

### 4-05 · 18:49 to 19:14 · 0:25
**EXT. BANDSTAND - NIGHT**

| | |
|---|---|
| **What happens** | MAYOR (brightly, to everyone): "Right! Everybody home! Lovely weather tonight! Lovely, lovely weather!" A relieved ripple goes through the crowd. He lifts the schedule to write "23:00 Home!" on the blank line, and the sheet clipped behind it flips up. In different handwriting: "You never asked where it went." He folds it very fast, into his waistcoat pocket. *Crinkle.* MUTE 14. MAYOR: "Old draft." Nana looks at him for exactly R8. |
| **Joke / scare** | "Lovely, lovely weather!" (a "weather side" callback) straight into the episode's coldest line. S107's last page, canon. |
| **Timing** | Relief ripple 0-3 f. The fold takes 4 f. MUTE 14. The R8 look is canon. |
| **Music / SFX** | The MAYOR motif, too bright, cut to MUTE 14. The crinkle is the sparkler's. |

### 4-06 · 19:14 to 19:46 · 0:32
**EXT. BANDSTAND, THE MINGLE CRATE - NIGHT**

| | |
|---|---|
| **What happens** | Pip sits on the MINGLE crate. PIP: "I didn't cry." [R8] "I did a little." [R13] "...Not even one teeny firework?" The Mayor looks at the crate, then the Wall, then down at his own waistcoat: his paw is already on the pocket. HOLD 21. *Crinkle.* Out comes the sparkler. MAYOR: "One." {..} "A small one." {..} "For the patrol." PIP: "Patrol! Three steps back!" Pip takes three steps back, then one more for Mr. Flops. The Mayor lights the sparkler from Fuzz's candle, at arm's length. That was all he meant to do. He looks at the crate. Fuzz minds the sparkler, both arms straight out, while the Mayor opens the lid and lifts out the smallest rocket. Sunny carries it. |
| **Joke / scare** | "I did a little." and the extra step for Mr. Flops: the safety staging (the kid well back from the adult with the firework) is the gag. **The sparkler** he took in 1-10 comes back out of the pocket (story pass F2), **but** one small one isn't enough, **therefore** he opens the crate nobody may open. |
| **Timing** | R8, R13. Looks R13 apart; HOLD 21; each {..} pause is 13 f. Pip's steps are 8 f apart; the fourth comes R13 later. The sparkler is lit by 21.0 s, the lid opens at 23.0 s and is shut again by 28.5 s. |
| **Music / SFX** | PIP motif, then silence, then a slow MAYOR motif. *Fsss.* A lid that hasn't moved for eleven years. |

### 4-07 · 19:46 to 19:57 · 0:11
**EXT. THE JOKE GRAVEYARD, LAUNCH HILL PATH - NIGHT**

| | |
|---|---|
| **What happens** | The Mayor leads the little procession up the old launch path through the joke graveyard ("Rest in pieces, Mr. Huggins the 1st"), with the sparkler held well out in front of him; Sunny comes a good way behind with the rocket. The light slides over the joke graves and finds a small stone lettered in a child's hand: FLUFFY THE CLOUD. DRIFTED. There is a cupcake on it. His wings stop. His face goes sad for exactly R8. Then the wings start again, and he goes on. Only Sunny, behind him, sees. |
| **Joke / scare** | None; the joke graves are background texture. This beat replaces any shot linking the cloud to the sky, so the Fluffy/Vapula reveal stays protected. |
| **Timing** | Constant walking pace. The wings stop on frame 0 of a 13-f mute. The sad face holds exactly R8 (canon W16). |
| **Music / SFX** | MUTE 13 under the stopped wings. Footsteps. |

### 4-08 · 19:57 to 20:45 · 0:48
**EXT. LAUNCH HILL - NIGHT**

| | |
|---|---|
| **What happens** | He lights it with the sparkler, which goes out in his paw. MUTE. The rocket climbs and opens over the Wall as a pink heart. PIP: "...Oh." Every face is lit: Nana, Fuzz, Bonejangles, Sunny, the pet, and Mascotty at the back. At the edges of the Mayor's shot the pixels bleed into crayon: for a moment he is nine. Then a brick wipe runs down the Wall line and stops halfway, and for 2 s the picture is split. On the Hellvile half a sooty hand lights a fuse; nearby stands a table with two bowls on it. No faces. The wipe closes. From the south, a small purple firework goes up in answer. Nobody speaks. The Mayor hums the Mingle tune and gets one note further than he did at dawn. He stops. HOLD 4 s. Heart iris out. [NO BUTTON] |
| **Joke / scare** | **Protected hold 3 of 3**: the final story beat, never undercut (comic_timing rule 11). First use of the series' Wall-wipe split screen. |
| **Timing** | The rocket climbs over 26 f; the heart blooms with a soft thump on frame 0 (no bang). Lit faces ripple 0-3 f. Crayon bleed 8 f. R26. Brick wipe 10 f in (5 courses, 2 f each, per `GAG_BIBLE.md` §8.2), 60 f held, 10 f out. Hum plus one note. HOLD 4 s (120 f). Heart iris closes in 5 f. |
| **Music / SFX** | MUTE through the rocket. The Mingle hummed (F major), one note further. Nothing else. |

> **ACT END (20:45).** No act-out line and no button. The last image is the pink heart fading over the Wall and a purple spark answering it. The tag starts after a fade to black and a time cut.

*Act check: 23 + 30 + 20 + 34 + 25 + 32 + 11 + 48 = 223 s = 3:43.*

---

## TAG, "Morning"
**20:45 to 21:20 (0:35; 2 beats)**

### T-1 · 20:45 to 21:00 · 0:15
**INT. PINK DOOR COTTAGE - DAWN**

| | |
|---|---|
| **What happens** | Fade in on a time cut. Sunny's first sight of home: the pink door wobbles like jelly; inside, the room is empty except for a crate and a window. Sunny sets the suitcase by the door, still packed, and hangs the key on the one nail in the wall. It is the first thing of Sunny's in the house. The key swings with the wobble, and for one swing its shadow has two tiny horns. The pet hops into one eggshell half on the windowsill and curls up, facing the Wall. |
| **Joke / scare** | The jelly door (canon). The key's shadow. |
| **Timing** | Door TW_WOBBLE at plush amplitude (34%). The suitcase sets down with a soft THUD. The key goes on its nail while the door is still wobbling; the shadow is the button. The pet turns to face the Wall over 13 f. |
| **Music / SFX** | HOME motif on the music box. |

### T-2 · 21:00 to 21:20 · 0:20
**INT. PINK DOOR COTTAGE - CONTINUOUS**

| | |
|---|---|
| **What happens** | A knock. Nana, with two muffins (one each) and her second pie dish, scrubbed clean, with a burnt cookie on it. NANA: "Somebody returned my dish." [R13] She doesn't say who. She sees the pet's two tiny horn nubs. NANA: "Ah." [R8] "...He's teething." |
| **Joke / scare** | "...He's teething." (canon Interlude I line). The dish plants Charlotte and the loose brick (Ep 102's tag; the same Thursday from the other side in 112). |
| **Timing** | R13, R8. SMASH to the credits on the ITS_FINE sting. |
| **Music / SFX** | NANA motif, then the ITS_FINE sting. |

---

## END CREDITS
**21:20 to 21:50 (0:30; 1 beat)**

### CR-1 · 21:20 to 21:50 · 0:30
**END CREDITS**

| | |
|---|---|
| **What happens** | The title card at the head of the credits has peeled to read MINGLE NIGHT. Crayon storybook stills of the night: the banner, the bubbles, the Big Puff bursting into hearts, three candles, a pink heart over the Wall, a purple firework answering it. |
| **Joke / scare** | Tonight is history now, so it is drawn in the history style, and history is told with the filter on. |
| **Timing** | One still per 4 s, crossfading over 13 f. |
| **Music / SFX** | A music-box arrangement of the theme's chorus hook. The Mingle tune stays unfinished; it is saved for the finale. |

---

## POST-CREDITS BUTTON
**21:50 to 22:00 (0:10; 1 beat)**

### PC-1 · 21:50 to 22:00 · 0:10
**EXT. THE SEALED GATE - NIGHT**

| | |
|---|---|
| **What happens** | Seven padlocks; KEEP OUT. FOREVER.; the grille, its shutter shut. The LOST PROPERTY lantern with Sunny's "1" drifts over the Wall and sinks out of sight behind the gate. A wet crunch. A gurgle so deep that the padlocks rattle, one, two, three. The gate bulges outward once, BOING, and settles. A small dialogue box appears with the name plate GURGLE: "...needs salt." Then, from behind the gate, a low, satisfied purr. Smash to the Dippinn Productions card, silent until its last frame: "gurgle." |
| **Joke / scare** | The "1" crosses the Wall; HaHaland stays at Population 500 until "Population: 1,001." Grumbleguts is not seen; he is heard once, purring (`PILOT_ROADMAP.md` D8). His belly (it) rates the snack like everyone else tonight, and the purr is the promise of 102. |
| **Timing** | 300 f at 30: the lantern sinks 0-90; the crunch R13 later (~103); rattles 15 f apart, each bigger (a rule of three: ~118, 133, 148); BOING R13 later (~161); the caption appears (no type-on) R8 after the gate settles (~180) and reads for 42 f; the purr ~225-250; smash to the Dippinn card ~255, "gurgle." on its last frame (300). |
| **Music / SFX** | VOICE_GURGLE (Grumbleguts' actor's processed bass babble). Padlock rattles. BOING. The purr, dry and close, performed by the same actor. Captions: "[GURGLE: gurgle.]", "[GURGLE: ...needs salt.]", "[low purr]". |

---

## Runtime proof

| Segment | Beats | Sum of beat lengths | Running total |
|---|---|---|---|
| COLD OPEN, "The Last Mingle" | 6 | 100 s (1:40) | 01:40 |
| MAIN TITLE, "Doomtastic Times" (main title cut) | 7 | 50 s (0:50) | 02:30 |
| ACT ONE, "18:00 Welcome!" | 14 | 332 s (5:32) | 08:02 |
| EYECATCH PAIR 1 | 2 | 10 s (0:10) | 08:12 |
| ACT TWO, "21:00 (we don't do that)" | 8 | 255 s (4:15) | 12:27 |
| EYECATCH PAIR 2 | 2 | 10 s (0:10) | 12:37 |
| ACT THREE, "22:00 ~~Bedtime!~~ weather" | 7 | 255 s (4:15) | 16:52 |
| EYECATCH PAIR 3 | 2 | 10 s (0:10) | 17:02 |
| ACT FOUR, "23:00 ________" | 8 | 223 s (3:43) | 20:45 |
| TAG, "Morning" | 2 | 35 s (0:35) | 21:20 |
| END CREDITS | 1 | 30 s (0:30) | 21:50 |
| POST-CREDITS BUTTON | 1 | 10 s (0:10) | 22:00 |
| **Episode** | **60** | **1320 s** | **22:00 = 39,600 f** |

Programme check: cold open 1:40 + main title 0:50 + acts 5:32 / 4:15 / 4:15 / 3:43 + eyecatches 3 x 0:10 + tag 0:35 + credits 0:30 + post-credits 0:10 = **22:00**. Story content (cold open, acts, tag) runs 20:00.

Budget checks: first-person footage 70 s (cap 75 s, built only from the trailer's s10 raycaster); Giggle crawl 4 stalls (54 s); speaking roles 12 (Appendix E); truth inserts 3 (12 f); censor stickers 1 (3-03, and it loses). The story pass of 30 December 2026 changed 12 beat lengths (Act One is 12 s longer, Act Four 12 s shorter) and the order of 4-03 and 4-04. `show/tests/docs/test_pilot_pages.py` adds the beat headers up again on every run and compares every table in this sheet, and the script's own times, with them: 60 beats, contiguous TCs, 1,320 s; Appendix F's 60 rows total 1,320.0 s.

---

## Appendix A. Holds and the silence budget

**Protected holds.** Three gag-free holds of 3-5 s carry the heart of the episode. They are never trimmed for time and never undercut (comic_timing rule 11: undercut at most half the sincere beats, never two in a row, never the final story beat).

| Hold | Beat | TC | What the audience sits in |
|---|---|---|---|
| 1 | 3-04 | 14:22 | Fuzz on the steps: "It didn't work then either." HOLD 4 s |
| 2 | 4-03 | 18:15 | The puff goes home; "...Seven.", on time. HOLD 4 s |
| 3 | 4-08 | 19:57 | The pink heart, the answering purple firework, the hum one note further. HOLD 4 s, heart iris, no button |

**Silence budget** (planned; measure on the animatic). Target: 20-25% of each act with no score (comic_timing rule 3). Diegetic music counts as music.

| Segment | Length | Planned unscored | Share | Main windows |
|---|---|---|---|---|
| Cold open | 1:40 | about 26 s | about 26% | The Wall smash (7 s), the R26 after "No fireworks.", the banner gag after the hum stops (16 s), the egg's iris hold. The cold open is not an act and sits 1 point over the target on purpose: the 7 s of silence after the Wall smash is the series' first silence and is not trimmed |
| Act One | 5:32 | about 72 s | about 22% | The town sign (16 s), the bus scratch, the lens-block freeze and deadpan, "...Mostly.", Mascotty's paw (17 s), 21:00 (25 s), "Yikes.", MUTE 40 and "...Clack." |
| Act Two | 4:15 | about 53 s | about 21% | The ratings (the ribs fall silent, 10 s), the hatch mute, the pulse check (8 s), the chalk poem (15 s), the prize case (15 s) |
| Act Three | 4:15 | about 55 s | about 22% | The scratch, the failed hug and hold (30 s), the last name on the sheet (8 s), "Cl-" to "We'll wait." (15 s) |
| Act Four | 3:43 | about 81 s | about 36% | The blank card and the page held up (23 s), MUTE ALL (5 s), the keyhole and "...Seven." (8 s), MUTE 14, the pocket (8 s), the grave, the rocket and the final hold (33 s). Added up from the script's scenes on 30 December. It is over the target on purpose: a third of the act is one town not speaking and one sky being looked at, and both are protected |

**Gag density** follows the bible, not the trailer (whose one gag per 1.7 s would exhaust 22 minutes): set pieces 1 gag per 1.5-3 s, dialogue 1 punchline per 3-6 lines, the ambient world 1 micro-gag per 20-40 s, and 5-15 s with no gag after every big beat (the hatch, the ratings, "Clack.", "We'll wait.", "...Seven.").

## Appendix B. Insert and flash log (Standards and Harding/PSE)

Every whiplash insert runs 4 frames, never 1 (broadcast codes forbid subliminal images). White and red flashes run 3 frames at most, at reduced luminance and saturation, and never more than 3 flashes in any second. White flashes may fill the frame; red flashes are always local (a candle, a muzzle), never full-screen. Blood is a held or sliding overlay, never a strobe; truth inserts keep saturated red local; any large red change (the lens painted red in 3-05) ramps in over 8 f or more, drains over 13 f or more, and is logged below. Every item is checked on a Harding/PSE pass before delivery.

| Beat (starts) | Event | Length | Notes |
|---|---|---|---|
| CO-2 (00:03) | Crayon firework blooms | ramped | Luminance ramps over 8 f or more; no bangs |
| CO-5 (00:56) | INSERT: the crayon empty hand (shot 17, 00:01:12:10) | 4 f | A memory, not a scare |
| MT-1 (01:40) | White flash off the crack | 3 f max | Reduced luminance |
| MT-5 (02:08) | Hellify; the truth on the corridor flip; three candles out in rhythm | 21 f ramp | Red local to the burst; candles 2 beats apart (well under 3/s) |
| 1-09 (04:59) | INSERT: x-ray of the key (tiny horns) | 4 f | The game uses 3 f; the show uses 4 |
| 1-13 (07:07) | INSERT: a pipe beyond the Wall heaves a purple sigh | 4 f | No faces; plumbing rewatch clue |
| 1-14 (07:32) | INSERT: the kids' tent eleven years ago (Fuzz's POV) | 4 f | Crowned silhouette without a string; the fog never reaches the children |
| EC1-IN (08:07) | Hellify flash | 4 f | Reduced luminance; repeated on EC2-IN and EC3-IN |
| 2-03 (09:07) | TRUTH INSERT: the teacup | 4 f | Red local; no child in frame; returns with one change |
| 2-04 (09:37) | White flash on the hatch | 3 f max | Reduced luminance |
| 2-06 (10:40) | Red flash, candle 1 out | 3 f max | Single flash, reduced saturation, local to the candle (full-screen red flashes are never used, `SERIES_OVERVIEW.md` §2) |
| 3-01 (12:37) | TRUTH INSERTS x2 (waves 1 and 2) | 4 f each | Red local; seconds apart (well under 3/s); no child in frame |
| 3-03 (13:42) | Hellify in; GORE: BRUTAL label; the sticker SLAM and blow-off; shotgun bursts (local muzzle flash); blood mist and lens splatter | 21 f / 8 f / 4 f + 13 f / per shot | The ramp is not a flash; the label is text; burst density checked under 3/s; splatter slides off on twos; checked for large red changes |
| 3-04 (14:22) | Red flash, candle 2 out | 3 f max | Single flash, reduced saturation, local to the candle |
| 3-05 (15:02) | The saw geyser; the red lens | ramped | Red ramps in over 8 f or more and drains over 13 f or more; never a strobe; on the Harding log |
| 4-06 (19:14) | The sparkler, lit until 4-08 | held | Small, white and gold, always local; its flicker is drawn on twos below 3/s and never fills the frame. Pip is four steps away |
| 4-08 (19:57) | Firework bloom; Wall-wipe split screen | ramped / 2 s | The split is a held shot, not an insert: a hand and two bowls only |

Standards notes carried on every beat above: **the four hard limits** (`SERIES_OVERVIEW.md` §2); there is no suggestive material anywhere in the pilot; the gore is the demons', through the filter (confetti on the Hillvile side) and the truth (first person, the main title's chorus, three truth inserts), and the filter is on in every frame with a child in it; the Pump Shotgun is never aimed at a citizen; Cloud Nine Vapor is a sign only, with no product and no smoke; Pip and Miss Lulla's kids are never touched by the fog; Grumbleguts is not seen (a silhouette, a gurgle, a caption and a purr); one censor sticker (3-03), and it loses.

## Appendix C. The ratings runner

The possessor rates everything in Clinker's voice, which runs exactly 8 f behind Bonejangles' own. The last rating of the night is also the emotional peak of the episode, and it is the only one that arrives on time.

| # | Beat | What is rated | Rating |
|---|---|---|---|
| 1 | 2-02 | Nana's pie | "Six." [R8] "Needs death." (canon, Chain Q) |
| 2 | 2-02 | The Mayor's skull-sprinkled cupcake | "Four. Too much death." (canon, Chain Q) |
| 3 | 2-02 | The Mayor's speech | "Two." |
| 4 | 2-04 | The pet's first "beep." | "...Ten." (the only thing both sides agree on) |
| 5 | 2-06 | "THE POWER OF CUDDLES COMPELS YOU!" | "...One." |
| 6 | 2-07 | Its own unfinished poem | "...Three. Needs an ending." |
| 7 | 4-03 | The ending Bonejangles gives it | "...Seven." From beyond the Wall, on time |
| + | PC-1 | Sunny's lost-property "1" | GURGLE: "...needs salt." (102 continues the runner in his own voice: Nana's muffin, "...Seven."; the Small Puff, "Six. Needs salt.") |

## Appendix D. Plants and payoffs

Everything the pilot plants has a canon payoff; nothing is paid off early.

| Plant | Where | Pays off |
|---|---|---|
| The fountain giggles 8 f (267 ms) late | CO-5, 1-03, 1-08 | S142 "The Fountain Is Late"; the fountain cracks at the midpoint (game Ep 3.4, S2E7) |
| The possessor's voice runs exactly as late as the fountain, and is on time only once it is home | Acts Two to Four | The breath and the giggle come from the same place; the midpoint shows the pipes |
| "...where the pumps go clink"; the pipe that sighs at 21:00 | 2-07, 4-03, 1-13 | The pump yard and its workers (Ep 4.2); the plumbing reveal (S2E7) |
| "Nobody on this side says those names." | 3-07 | Canon §0: a true name is the first time in years anyone on this side has said a worker's name |
| "We don't talk about the other side." (use 1 of 3, as a joke) | 1-08 | Use 2, the confession (Ep 3.4); use 3, Hattie's festival opener (Ep 4.7), on a stage where her tent stands tonight |
| The string slips; the empty hand (again as Pip's open paw, 1-10); the music box's muted note; the hum one note further | CO-2, CO-5, 1-10, 4-08 | "I had a cloud once" (Interlude III); "...Hi, Fluffy."; the finale's lift into F, the key of MINGLE |
| Eleven drawings of the same crowned purple cloud | 1-07 | W12 "Employee of the Month"; Lord Vapula |
| Fuzz's 4-f memory of the kids' tent | 1-14 | F2 "Mingle Night": Lady Smog, the failed hug, "Close the park." |
| "Giggs: cupcakes (+1)"; the cupcake on FLUFFY THE CLOUD. DRIFTED. | 3-06, 4-07 | W16, S196; Interlude III |
| The fourth sheet; "You never asked where it went." / "Old draft." (and his blank paper under a child's drawing, 1-07) | 1-07, 1-12, 4-01, 4-05 | F3 "The Plumber's Order" is in that handwriting (S107) |
| "Nox: bone soup (2 bowls)"; two bowls in the cold open and in the split screen | CO-2, 3-06, 4-08 | Mother Nox sets two bowls every Mingle (Ch4); F4 "Cupcakes and Bone Soup" |
| "Charlotte: cookies (sorry)"; the scrubbed dish with a burnt cookie | 3-06, T-2 | S199 "The Loose Brick": "Every Thursday. She never missed one. ...Neither did I." (Ep 102's tag; the same Thursday from the other side in 112) |
| "TOP PRIZE. Please don't. —R" | 2-08 | Rivet's debut (TV 108, game Ep 2.6): "You WON that?" [R8] "Nobody wins that." |
| The key with tiny horns; the horn nubs | 1-09, T-1, T-2 | The pet keeps its horns forever; post-credits of the series, its poop grows horns |
| The fallen "1" and the LOST PROPERTY lantern | 1-02, 1-10, 2-03, PC-1 | HaHaland stays at Population 500 until "Population: 1,001." (102: he burps it up and swallows it again) |
| **The want (F1):** "You count once you have been welcomed"; "It's the rule. I wrote it. I think." | 1-02, 1-08 | 1-12: welcomed, and still not counted. 103 ("...three neighbours sign for you. It's the rule. I wrote it. I think."); 113 ("...Five hundred and one."); "Population: 1,001." |
| **The only sparkler in town (F2)**, taken "to keep safe" | 1-10, 1-13, 4-05 | 1-13: the sky is empty, so something comes to ask why. 4-06: it lights the smallest firework there is; 4-08: it lights the rocket |
| **Nana's tin (F3)**, a pie sticker over the word on its lid (M...E) | 1-09, 2-07 | 3-05 and 3-06: the sheet with the name is under the muffins. The tin stays at the bakery |
| **Sunny holds a page up for somebody to read (F4)** | 1-04 to 1-08 | 4-01 and 4-02: the same pose, and a child reads it out |
| GURGLE, the padlocks, the BOING, the purr; the rear silhouette in the main title | PC-1, MT-5 | **Grumbleguts' debut, TV 102 "Open Late"**; the "1" inside him pays in 113 ("...Five hundred and one."); the gate cracks in 113 (game Ep 2.7) |
| The grille, its shutter shut | MT-4, 4-03, PC-1 | 102: the first knock in ten years; it opens rear first |
| The tiny Puff Demon in the second eggshell | EC2-IN | 102: the Small Puff, eaten through the grille ("Six. Needs salt.") |
| Two name tags on each prize | 2-08 | 3-03 and 3-05: the weapon plates flip with the register |
| The red teacup; the beating heart on the grass | 2-03, 3-01 | The truth is always one change away: the series' switch grammar |
| The thumps, 3 then 1; Mascotty thumping back | 1-13 | Thumpkin, "for my sister" (Ep 4.2); her head comes off in the rubble (Ep 4.6) |
| Cloud Nine Vapor, COMING SOON | 1-07 | Vex opens it (Ep 2.1); payoff: "plain-water vapes. They're terrible." |
| The MINGLE crate, DO NOT OPEN; GIGGLE painted over MINGLE | 2-03, CO-4 | The first real Mingle since the Wall (canon's "eleven years", twelve on the show calendar because the special is the next Midsummer): the series-closing special shares this episode's title |

## Appendix E. Speaking roles (12)

| # | Role | Pronoun | First line | Beats |
|---|---|---|---|---|
| 1 | Mayor Giggs | he | "...Hee. Hee." | CO-5, 1-08, 1-09, 1-10, 1-12, 1-13, 2-03, 2-07, 3-07, 4-05, 4-06, 4-08 (the hum) (in 2-02 he offers the cupcake and the speech without a line) |
| 2 | Nana Puddin | she | "Habit, sweet pea." | 1-09, 2-02, 2-07, 4-01, T-2 |
| 3 | Pip | they (kid) | "Found your number one!" | 1-10, 1-12, 2-03, 2-07, 4-02, 4-06, 4-08 |
| 4 | Father Fuzz | he | "Three parts." | 2-05, 2-06, 3-04, 3-07, 4-04 |
| 5 | Bonejangles (and possessed) | he | "Clack clack!" | 1-08, 1-14 ("...Clack." at the act out), 2-01 to 2-07, 3-07, 4-03 |
| 6 | Clinker (voice only) | she | the second voice, 8 f late | 2-01 to 3-07; "...Seven." in 4-03 |
| 7 | Dr. Bloom | she | "No pulse." | 2-05, 3-04 |
| 8 | Steamy | she | "This is Duckworth!" | 1-04, 3-01 |
| 9 | Kevin | he | "Yep. Three eyes." | 1-05 |
| 10 | Hattie Haha | she | "Knock knock." | 1-06 |
| 11 | Miss Lulla | she | "They all drew the same friend." | 1-07 |
| 12 | GURGLE | it | "...needs salt." (captioned babble, performed by Grumbleguts' actor) | PC-1 |

Non-speaking: **Sunny** (they), **the pet** (it; "beep." is the raw GBA piezo, a sound effect, not a performance), **Mascotty** (she). Walla: the Giggle crowd, Miss Lulla's kids. The fog's voice in 1-14 is not a 13th role: it is the walla group stacked with Clinker's actor, and its child's "us" is recorded by an adult walla performer, never by Pip's actor. The cast is adults only: Pip and every child in the walla are voiced by adults. GURGLE is Grumbleguts' actor's processed babble; his purr in PC-1 is non-speaking (under the alternative in `PILOT_ROADMAP.md` D8, the line "Mm. {..}Somebody new.", he becomes speaking role 13). Heard, not seen: Grumbleguts (he). Felt but not seen: Rivet (she), Charlotte (she), Fluffy.

## Appendix F. Week-1 animatic rows for `trailer/timeline.c`

Paste into a pilot copy of the `SCENES(X)` list (60 rows, one per beat; `PRODUCTION_ROADMAP.md` Appendix A builds the animatic from exactly these rows). Every row with no scene file renders as a timed placeholder card ("name / (scene coming soon)"), so this sheet becomes a 22:00 animatic on day one; replace the cards one by one as boards land. The trailer's music is pinned to `tk_scene_start()`, so the temp score follows any re-timing.

```c
#define SCENES(X) \
    X(e101_co_1     ,  3.0) /* 00:00 INSERT. A CRAYON CALENDAR PAGE (STORYBOOK) */ \
    X(e101_co_2     , 30.0) /* 00:03 EXT. HELLVILE PARK, THE BANDSTAND (ONE... */ \
    X(e101_co_3     ,  8.0) /* 00:33 EXT. HELLVILE PARK, THE BANDSTAND - NIGHT... */ \
    X(e101_co_4     , 15.0) /* 00:41 EXT. HELLVILE PARK, THE BANDSTAND BANNER... */ \
    X(e101_co_5     , 21.0) /* 00:56 EXT. HELLVILE PARK, BANDSTAND - DAWN... */ \
    X(e101_co_6     , 23.0) /* 01:17 EXT. FOUNTAIN PLAZA / NANA'S BAKERY... */ \
    X(e101_mt_1     ,  6.0) /* 01:40 INTRO: HAHALAND FROM ABOVE */ \
    X(e101_mt_2     , 13.0) /* 01:46 A-MELO (VERSE): THE CAST POPS IN */ \
    X(e101_mt_3     ,  7.0) /* 01:59 B-MELO (PRE-CHORUS): THE MIRRORED KNOCK */ \
    X(e101_mt_4     ,  2.0) /* 02:06 DROP: THE GATE */ \
    X(e101_mt_5     , 13.0) /* 02:08 SABI (CHORUS): HELLIFY */ \
    X(e101_mt_6     ,  5.0) /* 02:21 END POSE: THE LOGO */ \
    X(e101_mt_7     ,  4.0) /* 02:26 PILOT TITLE CARD */ \
    X(e101_1_01     , 13.0) /* 02:30 ACT CARD / EXT. CANDY HILLS ROAD - SUNSET... */ \
    X(e101_1_02     , 20.0) /* 02:43 EXT. TOWN SIGN - SUNSET */ \
    X(e101_1_03     , 13.0) /* 03:03 EXT. GIGGLING FOUNTAIN, PARK GATE - SUNSET */ \
    X(e101_1_04     , 16.0) /* 03:16 EXT. THE MIDSUMMER GIGGLE, HOOK-A-DUCK... */ \
    X(e101_1_05     ,  9.0) /* 03:32 EXT. THE MIDSUMMER GIGGLE, FACE PAINTING... */ \
    X(e101_1_06     , 16.0) /* 03:41 EXT. THE MIDSUMMER GIGGLE, HATTIE'S TENT... */ \
    X(e101_1_07     , 13.0) /* 03:57 EXT. THE MIDSUMMER GIGGLE, MISS LULLA'S... */ \
    X(e101_1_08     , 49.0) /* 04:10 EXT. BANDSTAND (NORTH HALF) - DUSK */ \
    X(e101_1_09     , 55.0) /* 04:59 EXT. BAKE TENT - NIGHT (19:00) */ \
    X(e101_1_10     , 32.0) /* 05:54 EXT. FUN FAIR, LANTERN STRING - NIGHT... */ \
    X(e101_1_11     , 18.0) /* 06:26 EXT. FUN FAIR, EDGE OF THE CROWD - NIGHT... */ \
    X(e101_1_12     , 23.0) /* 06:44 EXT. BANDSTAND - NIGHT (20:00) */ \
    X(e101_1_13     , 25.0) /* 07:07 EXT. THE MIDSUMMER GIGGLE - NIGHT (21:00) */ \
    X(e101_1_14     , 30.0) /* 07:32 EXT. BANDSTAND / THE BOARDS - NIGHT */ \
    X(e101_ec1_out  ,  5.0) /* 08:02 OUT CARD: THE LANTERN (clock 21:00) */ \
    X(e101_ec1_in   ,  5.0) /* 08:07 IN CARD: THE LANTERN, ONE CHANGE */ \
    X(e101_2_01     , 22.0) /* 08:12 ACT CARD / EXT. BANDSTAND - NIGHT */ \
    X(e101_2_02     , 33.0) /* 08:34 EXT. BANDSTAND - CONTINUOUS */ \
    X(e101_2_03     , 30.0) /* 09:07 EXT. FUN FAIR - NIGHT */ \
    X(e101_2_04     , 35.0) /* 09:37 EXT. FUN FAIR, THE STAMPEDE - NIGHT */ \
    X(e101_2_05     , 28.0) /* 10:12 EXT. BANDSTAND STEPS - NIGHT */ \
    X(e101_2_06     , 40.0) /* 10:40 EXT. BANDSTAND - NIGHT */ \
    X(e101_2_07     , 40.0) /* 11:20 EXT. BANDSTAND BOARDS - NIGHT */ \
    X(e101_2_08     , 27.0) /* 12:00 EXT. WHACK-AN-IMP BOOTH - NIGHT */ \
    X(e101_ec2_out  ,  5.0) /* 12:27 OUT CARD: THE EGGSHELLS (clock 21:40) */ \
    X(e101_ec2_in   ,  5.0) /* 12:32 IN CARD: THE EGGSHELLS, ONE CHANGE */ \
    X(e101_3_01     , 50.0) /* 12:37 ACT CARD / EXT. FUN FAIR - NIGHT (CUTE... */ \
    X(e101_3_02     , 15.0) /* 13:27 EXT. BAKE TENT - NIGHT */ \
    X(e101_3_03     , 40.0) /* 13:42 INT. THE ABSOLUTELY NOT SCARY HOUSE... */ \
    X(e101_3_04     , 40.0) /* 14:22 EXT. BANDSTAND - NIGHT */ \
    X(e101_3_05     , 30.0) /* 15:02 INT. BAKE TENT - NIGHT (FIRST PERSON) */ \
    X(e101_3_06     , 35.0) /* 15:32 EXT. BANDSTAND STEPS - NIGHT */ \
    X(e101_3_07     , 45.0) /* 16:07 EXT. BANDSTAND - NIGHT */ \
    X(e101_ec3_out  ,  5.0) /* 16:52 OUT CARD: THREE CANDLES (clock 22:59) */ \
    X(e101_ec3_in   ,  5.0) /* 16:57 IN CARD: THREE CANDLES, ONE CHANGE */ \
    X(e101_4_01     , 23.0) /* 17:02 ACT CARD / EXT. BANDSTAND - NIGHT */ \
    X(e101_4_02     , 30.0) /* 17:25 EXT. BANDSTAND - CONTINUOUS */ \
    X(e101_4_04     , 20.0) /* 17:55 EXT. BANDSTAND STEPS - NIGHT */ \
    X(e101_4_03     , 34.0) /* 18:15 EXT. BANDSTAND STEPS / THE SEALED GATE... */ \
    X(e101_4_05     , 25.0) /* 18:49 EXT. BANDSTAND - NIGHT */ \
    X(e101_4_06     , 32.0) /* 19:14 EXT. BANDSTAND, THE MINGLE CRATE - NIGHT */ \
    X(e101_4_07     , 11.0) /* 19:46 EXT. THE JOKE GRAVEYARD, LAUNCH HILL PATH... */ \
    X(e101_4_08     , 48.0) /* 19:57 EXT. LAUNCH HILL - NIGHT */ \
    X(e101_t_1      , 15.0) /* 20:45 INT. PINK DOOR COTTAGE - DAWN */ \
    X(e101_t_2      , 20.0) /* 21:00 INT. PINK DOOR COTTAGE - CONTINUOUS */ \
    X(e101_cr_1     , 30.0) /* 21:20 END CREDITS */ \
    X(e101_pc_1     , 10.0) /* 21:50 EXT. THE SEALED GATE - NIGHT */
/* total 1320.0 s = 22:00 */
```

## Appendix G. Version cuts (the arithmetic)

The elastic beats can give at most 45 s: the Giggle crawl 1-04 to 1-07 (15 s, from 54 s down to 39 s), the bite test in 1-09 (10 s) and 3-01 the cute run (20 s). In the crawl, 1-05 goes first and goes whole (9 s): the search still joins, from Steamy straight to Hattie. Then the unknown duck's reply in 1-04 and the flap in 1-07 give 3 s each. The bus in 1-01 is already at its shortest. The protected holds are never touched.

**2x11 version** (two 11:00 parts, for markets that schedule 11-minute blocks):

| Part | Runs | Sum |
|---|---|---|
| **Part 1, "The Giggle"** | Cold open 1:40 + a 0:20 short open (the main title cut's intro and end pose) + Act One trimmed to 5:12 (crawl -10 s, bite test -10 s) + Act Two without 2-08, 3:48. Eyecatch pair 1 is dropped. Ends on 2-07's push-in: "...Where's the tin?", and a tent across a fair full of red eyes | 100 + 20 + 312 + 228 = **660 s = 11:00** |
| **Part 2, "Say It"** | A 0:20 recap card (the clipboard, then two shots: the ribs and the tin) + the 0:50 main title + 2-08 0:27 (the prize case, "beep.") + Act Three 4:15 + eyecatch pair 3 0:10 + Act Four 3:43 + tag 0:35 + end credits 0:30 + post-credits 0:10. Eyecatch pair 2 is dropped | 20 + 50 + 27 + 255 + 10 + 223 + 35 + 30 + 10 = **660 s = 11:00** |

Part 1 carries no end credits; the full credits run once, at the end of Part 2. The cute run stays full length in Part 2, so the 2x11 version keeps 70 s of first person. The truth inserts in 3-01 survive every trim (they sit in waves 1-2).

**21:00 territorial cut** (only if a buyer asks): all three elastic beats at their minimum (-45 s), eyecatch pair 2 dropped (-10 s) and the end credits cut from 0:30 to 0:25 (-5 s) = -60 s, giving **1,260 s = 21:00**. First-person footage stays at 70 s, because 3-01 is the cute (side-view) run, not first person.

**Streaming:** the broadcast cut unchanged (22:00), with the eyecatches as chapter markers and a skip-intro marker on the main title.
