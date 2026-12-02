# Main title redo: "Huggle Up!", an anime-style opening with the huggle motif

Owner, 2026-11-15: "when all is said and done, redo the intro of the tv show, to replicate the feelings,
the pacings and the motions of these anime intros, while incorporating the huggle motif into the
song / chorus-bridge".

Owner, 2026-12-02: "make sure the beats aren't just random but like a show, and use those videos that I gave
you as templates for the kind of intro I want, while rewriting the lyrics and including the huggle motif as
part of the post chorus before the ending bridge". This file is the plan that was built from that. Status:
see the end of the file.

The intro is the main title of the pilot, "Doomtastic Times" (`PILOT_ROADMAP.md`, the 0:50 cut boarded
by song section; `PILOT_BEATSHEET.md` "INTRO: HAHALAND FROM ABOVE").

## The three references (the owner's uploads; only these measurements are kept, never the media)

The songs and footage are someone else's work. We take the feel, the pacing and the kinds of motion,
and write our own melody, lyrics and pictures. Nothing is sampled, traced or copied.

| Reference | Length | Shots | Average shot | Tempo (estimate) | Cuts per 9 s, start to end |
|---|---:|---:|---:|---:|---|
| Attack on Titan, opening 1 | 1:32 | 97 | 0.95 s | ~185 BPM | 4, 0, 1, 8, 15, 5, 14, 3, 15, 31 |
| Going Wild Going Green (theme) | 1:30 | 77 | 1.17 s | ~152 BPM | 3, 4, 14, 11, 20, 8, 5, 7, 3, 1 |
| Shinryaku! Ika Musume, opening | 1:29 | 47 | 1.90 s | ~185 BPM | 10, 1, 2, 2, 2, 2, 14, 2, 3, 8 |

Measured with ffmpeg scene detection (threshold 0.30) and an onset autocorrelation; tempo can be off by
a factor of two. All three stay at full loudness from the first seconds to the last.

What the numbers say:

* **Attack on Titan: the slow fuse.** Almost no cuts for the first 27 s (held, heavy shots), then bursts
  that grow to 31 cuts in the last 9 s. The feeling comes from holding back, then letting go.
* **Going Wild Going Green: the bounce.** Brisk from the start, busiest in the middle (20 cuts in 9 s),
  then it calms down into a long final pose.
* **Ika Musume: the comedy rhythm.** Long held shots (about 2 s) with two bursts: one at the very start
  and one at the chorus (14 cuts in 9 s). The jokes live in the holds.

## The huggle motif (what it is)

The huggle motif is the owner's own melody: `pad1.mid` (2026-10-25), 150 bpm, C minor, in three-note
falling cells. It is in the game as `MOTIF_HUGGLE` (`core/music/common/motifs.dms`) and in the pilot as
**the Mingle tune**: the music box plays it in the cold open, the Mayor hums it and stops, and at the end of
the episode he gets one note further. So the motif already means something in the story: it is the song of
the party the town has painted over.

```
C  Bb G  | C  Bb G  | Bb Ab F  | Bb Ab F  | Ab G  Eb | C . .  | C' Bb Ab | Eb . (rest)
```

Twenty notes, 24 beats. The first three notes are the head and are never bent.

## The song: "Huggle Up!" (replaces the 0:50 "Doomtastic Times" main title cut)

One clean form on a fixed grid. No stops, no record scratch, no tempo change (owner, 2026-11-15). The
cheek comes from what happens on the beat, never from breaking the beat.

* **180 BPM, E flat major.** One beat is exactly 10 frames at 30 fps, one bar is 40 frames, so every cut
  and every hit can sit on a frame. The huggle motif is quoted at its own pitch (C minor is the relative
  minor of E flat), in the owner's own rhythm.
* **1:38.0 = 2,940 frames:** 70 bars of song and a 3.5-bar end pose. (The first cut was 1:30. The owner
  asked on 2026-12-02 to "extend that moment with a repeat of the motif once more": the huggle is now sung
  twice, which adds 8 seconds.)

| Section | Bars | Frames | Time | Music | Picture |
|---|---:|---|---|---|---|
| Intro | 1-8 | 0-319 | 0:00 | The slow fuse. A solemn choir chants "Hee. Hee." over the Wall (C minor); the band slams in on bar 5 with the RIFF | Held, heavy shots: the Wall at dawn from below, the Mayor on his ladder against the sun, then the pastel town and the logo |
| Verse (A-melo) | 9-24 | 320-959 | 0:10.7 | The bounce. Eight sung lines of two bars; the second bar of a line leaves room for a gang echo | Comic holds of about 1.5 s. The town says hello, the newcomer arrives, Nana hands over the egg |
| Pre-chorus (B-melo) | 25-32 | 960-1279 | 0:32.0 | Call and response: a knock-knock joke told three times, one step higher each time; snare roll in bar 32 | Knocks at the Wall ("Nobody!"), at the padlocked gate ("Just the weather!"), then from inside the egg. Shots shorten from one bar to a quarter bar |
| Chorus (sabi) | 33-48 | 1280-1919 | 0:42.7 | The HOOK motif with the title on its top note. Royal-road middle. The last two bars turn to G7 to set up C minor | The hatch on the downbeat, the hero run, feed / hug / clean beats, the corridor and the sticker **on the lyric**, lovely weather, the lanterns go out |
| Post-chorus: THE HUGGLE, first time | 49-54 | 1920-2159 | 1:04.0 | The huggle motif, sung by the town, as a fast fairground waltz: eight cells of three beats (24 beats = 6 bars), each cell exactly one second | One hug per cell. Every hug relights a lantern. The last two cells rise to the top of the Wall: eyes behind the spikes, and a small red lantern goes up. They heard |
| THE HUGGLE, second time | 55-60 | 2160-2399 | 1:12.0 | The motif again, bigger: the other side of the Wall sings it too (three low voices an octave under, from the right; their guitar plays the tune; a drum and bells under every cell) | A split screen, ours left and theirs right, the same hug mirrored; their lanterns light red one a cell; both piles; a pet on each; two paws on the two faces of one brick |
| Turnaround | 61-62 | 2400-2479 | 1:20.0 | Two bars back in four | The push-in on that brick; night comes back; the paw lets go |
| Ending bridge | 63-70 | 2480-2799 | 1:22.7 | Half-time for four bars (the music box answers with the motif's head from far away), then the build to the bVI-bVII-I cadence | Two long held shots (the calm), then the fastest cutting of the song |
| End pose | 71-73.5 | 2800-2939 | 1:33.3 | "NEXT! BOREagotchi TIME!", final chord on bar 72, ring-out, "beep." | The jump, the group pose, the logo slam; the roller paints over the drip; the drip bleeds back; "beep." |

The post-chorus is the only place the motif is sung in full, and it is sung twice: the first time by the
town, the second time by both sides at once. The bridge then answers with the head only, from far away.
The episode's own rule still holds: the Mayor never finishes the tune.

### Lyrics (rewritten 2026-12-02)

Sweet and sincere on the surface, as HaHaland would sing it. The jokes are in the double meanings and in
the picture. The theme line ("We don't talk about the other side.") is still never sung.

```
[INTRO - choir, solemn]
Hee. Hee. Hee. Hee.
Hee, hee, hee, hee - HA! HA! LAND!

[VERSE]
Good morning, HaHaland!               (hee hee!)
The sky is made of candy,
five hundred friendly neighbors,
and the paint is always handy!
Somebody new in town?                 (hello!)
Here's your muffin, here's your key!
We saved a little egg for you,
what's inside? We'll see!

[PRE-CHORUS]
Knock, knock!   (Who's there?)   Nobody!
Knock, knock!   (Who's there?)   Just the weather!
Knock-knock-knock-knock!   (Who's there? Who's there?)
Oh! Wait! It's just our -

[CHORUS]
BOREagotchi TIME! (hey!)   Feed it, hug it, watch it run!
BOREagotchi TIME! (hey!)   Half the park and all the fun!
Smile, smile, smile! There's nothing to see here!
Lovely, lovely weather all year!
BOREagotchi TIME! (hey!)   Clean it, love it, hold it tight!
BOREagotchi TIME! (hey!)   It won't bite you! ...Well, it might!
When the lanterns all go out,
here's what we do:

[POST-CHORUS - the huggle motif, twice]
Huggle up!  Huggle up!
Snuggle up!  Snuggle up!
All of us IN -
nobody's OUT!
                    (and again, both sides of the Wall)
Huggle up!  Huggle up!
Snuggle up!  Snuggle up!
All of us IN -
nobody's OUT!

[ENDING BRIDGE]
Somewhere past the paint and the padlocks
somebody's humming along...
So set one more place at the table
for whoever, whoever's NEXT!

BOREagotchi TIME!        (beep.)
```

Why each part is there (the song tells the show's story in order, so the beats follow):

1. **Intro:** the Wall, played as solemnly as the Attack on Titan opening plays its wall. The chant is the
   Mayor's nervous "Hee. Hee."
2. **Verse:** the town introduces itself and paints over what it does not like ("the paint is always
   handy"); the newcomer gets the muffin, the key and the egg (Act One of the pilot).
3. **Pre-chorus:** something knocks three times. The town's first two answers are denials. The third knock
   comes from inside the egg, and the answer is the title.
4. **Chorus:** the pet. Care verbs from the virtual-pet game; the town's slogans ("half the park and all the
   fun", "lovely weather"); "nothing to see here" is sung exactly as the sticker lands. It ends on a
   question: when the lanterns go out, what do we do?
5. **Post-chorus:** the answer is the huggle. The hug is this show's cure (Father Fuzz: "Nothing is
   unhuggable."). "All of us in, nobody's out" is sung over a park with a Wall through it.
6. **Ending bridge:** somebody on the other side hums the same tune. "For whoever's next" is the tag on
   Nana's egg.

### The cheek, kept on the beat

* **"Nothing to see here! ♥"** is now a sung line. In bar 38 the puff demon bursts on the lens on beat 1
  ("NO-") and the star sticker slaps over it on beat 3 ("SEE"), with the snare. The band never stops.
* The fountain giggles its "hee hee" 8 frames late, as it always does.
* Mascotty is in the crowd shots, perfectly still, while everyone else bounces.
* The Hellvile side mirrors the hugs and the knocks, in silhouette. Neither side can see the other.
* A hug toward a child stays a plain hug the child may decline: Pip hugs Mr. Flops and waves Father Fuzz off.
* No child is in the corridor shot or in any frame with the truth (red) in it.

### Melody, chords and bar map

The score is `pilot_proof/song/huggle_up.py` (notes, chords, lyrics per syllable, arrangement, mix). It
writes the master, the stems, a MIDI file, the bar map and the captions. The picture reads nothing at run
time: 180 BPM is 40 frames a bar, so `pilot_proof/scenes/title.c` works in bars and beats.

Motifs used: HOOK (the chorus: `G G Bb G Eb'` = "BORE-a-got-chi TIME"), RIFF (the intro's guitar, the HOOK
turned dark), HUGGLE (post-chorus, and its head in the bridge), HEE_HEE (the choir and the gang echo).

## The board (shots cut on the grid)

About 78 shots, average 1.15 s. Planned cuts per 9 s: 3, 6, 6, 7, 14, 11, 10, 10, 3, 13. That is the slow
fuse of Attack on Titan at the start and its burst at the end, the comic holds of Ika Musume in the verse,
and the busy middle of Going Wild Going Green.

| Section | Shots | What is on screen |
|---|---:|---|
| Intro | 4 | S1 crane up the Wall at dawn. S2 the Mayor on the ladder against the sun, coat in the wind. S3 "LAND!": the pastel town from above, crane down. S4 the logo letters drop on the beats |
| Verse | 14 | The plaza hops on the beat / the late fountain. Sunny and the cotton-candy cloud / Mascotty still. Nana sets out two pies / Pip marches past the FREE HUGS booth and salutes instead. The Mayor rolls GIGGLE over MINGLE / the N blooms back, balloon over it. The bus, the late suitcase / the wall of waving paws. The muffin, the bite, the x-ray key with horns. The egg and its tag. Everyone leans in / the egg knocks |
| Pre-chorus | 14 | The Wall shakes twice / the Mayor blocks the lens: "Nobody!". The padlocks jump / the umbrella: "Just the weather!". Four knocks from the egg in four quick cuts. Split screen: both sides listen. Sunny lifts the egg, four lit faces. The crack runs round the shell |
| Chorus | 22 | The hatch. Feed, hug, run. The hero run, the cast joining. Crane up: the park in two halves, the other side running too. Three smiles. The corridor: burst, sticker. The Mayor's umbrella under a sunny sky with a storm behind the Wall / the crowned cloud peeks over. The pet dances. Clean, love, hold. The Bubble Wand. The chomp and the horn nub. Night falls / four lanterns out, eyes in the fog. Father Fuzz rolls up his sleeves / opens his arms |
| The huggle | 9 | One hug per cell, a lantern relit by each: Fuzz and a Puff Demon (it turns into hearts), Nana and Sunny, Bonejangles and Dr. Bloom, Pip and Mr. Flops, the whole town (Mascotty in the middle, not hugging), the pet on top ("IN"), over the Wall to the same hug in silhouette, the split screen with two hands on the same brick ("OUT!"). Then the push-in on that brick |
| Ending bridge | 12 | Held: the dolly along the Wall at night, the Mayor alone. Held: a small purple firework answers; he hums one note. Nana sets a second place / everyone adds to the table. Then eight quarter-bar flashes of the show's gags |
| End pose | 2 | The jump and the group pose. The logo slam, the roller, the drip that comes back, "beep." |

Flash rules (Harding / PSE): white flashes 3 frames at most at reduced level; red stays local; the fast
flashes at the end keep the same average brightness and never go above 3 changes a second in luminance.

### Motion rules for this title (and for the pilot's animation pass)

* Every action has three parts: anticipation (2-6 frames the other way), the action, and a settle with
  overshoot. No pose pops in from nothing.
* Weight: a landing squashes for 2-3 frames, then recovers; a jump stretches on the way up.
* Follow-through: ears, tails, wattles, coat tails and held props lag the body by 2-4 frames and overshoot.
  The rig computes this from the motion itself.
* Feet stay planted unless a step is drawn. Nobody slides or floats.
* The camera moves with a reason (to follow, to reveal, to push in on a joke). No idle zooms.

### One geography

HaHaland is always screen left, the Wall is in the middle or at the right edge, and Hellvile is screen
right: in the wide shots, in every split screen and in the end pose. The cast looks and runs to the
right to reach the Wall; the other side looks and runs to the left. A late sound comes from the right.

### Same fix in the trailer

The trailer's title sting (`trailer/README.md` shot `s02_title`) still has the old break: the splat, 10
frames of silence, then the sticker. When the trailer is next touched it gets the same treatment.

## Episode length

The new title is 1:30, the old cut was 0:50. With nothing else changed the pilot runs 22:40. If 22:00 must
hold, the elastic beats of the beat sheet can give the 40 seconds back, or a 0:50 short version can be cut
from this one (intro 4 bars, verse 8, pre-chorus 4, chorus 8, huggle 8, end pose).

## Status (2026-12-02)

Built: the song (`pilot_proof/song/huggle_up.py`), the acting rig (`pilot_proof/rig.c`), the title
(`pilot_proof/scenes/title.c`) and the assembly (`pilot_proof/assemble_title.sh`). A first preview was sent to
the owner. It rebuilds from git on any machine after `sh show/tools/fetch_audio_assets.sh`.

Measured on the first cut:

* **Length** 2,700 frames = 1:30.0. Every cut is on the beat grid.
* **Cuts** 78 in the cut list (77 shots and one 4-frame x-ray insert), average shot 1.15 s. Per 9 s:
  **3, 6, 8, 5, 15, 9, 9, 8, 4, 11**. The same scene detector that measured the references (threshold 0.30)
  finds only 27 of them, because a cut from one pastel shot to another changes few pixels; the references
  are live-coloured footage. Compare by the cut list, not by the detector.
* **Song** -14.0 LUFS, -1.3 dBTP, no clipping; its tone is inside the kit's J-pop reference curve.
* **Words** The lead vocal alone was read back by a speech recogniser (Whisper small). Most lines come back
  right ("Good morning, HaHaland", "and the paint is always handy", "Feed it, hug it, watch it run", "Half
  the park and all the fun", "It won't bite you, well it might", "For whoever, whoever is next"). Lines it
  misreads: "huggle up" (a made-up word: it hears "hug-a-lup"), "lovely, lovely". The lyric is also in the
  mp4 as a subtitle track.

Known limits, to fix with the owner's notes: the voice is synthetic (Kokoro, the same as the October theme)
and should be replaced by a singer; the mix was balanced by meter, not by ear; some shots are a first pass.
