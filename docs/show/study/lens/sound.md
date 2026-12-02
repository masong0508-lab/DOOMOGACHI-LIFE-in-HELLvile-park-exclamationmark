# Sound, music and editing conventions (sound lens)

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Scripts (all in `lens/work_sound/`): `b1_counts.py` makes every COUNTED table, `b2_gaps.py` the song-sized gaps, `b3_notes.py` the sound-note census, `b6_reading.py` my close-reading log and its tallies. Every number below comes from one of them, from `stats.md` or from `codes_stats.md`.
Marks: COUNTED rests on codes or measured timing. READING rests on my close reading of cards. KNOWLEDGE is common craft knowledge of TV anime sound, not corpus evidence.

## 1. The question

The owner hears "very out of place sound effects and mixed timing and audio" in the pilot.
What do real anime episodes, first episodes most of all, do with talk, silence, songs and music inside the story, and which of those habits should "Mingle Night" copy, scene by scene?

## 2. What the numbers say

Bases. All cards: 482. Episode 1: 162. Cards with measured subtitle timing: 427 (426 subtitles, 1 transcript). Closest comps: 203 cards, 68 of them episode 1; 175 comps are timed, 58 of them episode 1. The 54 synopsis cards have no timing and are left out of every timing table.

### 2.1 Talk density: subtitle lines per minute of story (base: 427 timed cards)

| Group | n | median | quartiles | min |
|---|---|---|---|---|
| all timed | 427 | 16.6 | 14.3 to 18.4 | 7.9 |
| comedy, not dark | 270 | 17.1 | 14.9 to 19.4 | 7.9 |
| dark and comedy (our family) | 79 | 16.0 | 14.6 to 17.6 | 8.5 |
| dark, no comedy | 57 | 15.8 | 13.3 to 16.9 | 8.2 |
| neither | 21 | 15.1 | 12.5 to 16.8 | 10.2 |
| single story (our shape) | 342 | 16.3 | 14.2 to 18.0 | 7.9 |
| two or three segments | 39 | 18.2 | 16.6 to 20.3 | 9.8 |
| many sketches | 18 | 19.5 | 14.2 to 23.6 | 10.0 |
| episode 1 / 2 / 3 | 142 / 144 / 141 | 16.1 / 16.8 / 16.8 | | |
| dark level none / hint / threat / death | 83 / 126 / 154 / 64 | 17.7 / 17.1 / 15.9 / 15.5 | | |
| closest comps, episode 1 | 58 | 16.1 | 13.7 to 17.7 | 8.5 |

Families come from the digest's genre-tag patterns, made exclusive: "dark" matches horror, dark, thriller, psycholog, mystery, gore or suspense; "comedy" matches slice, comedy, gag, school, daily, iyashikei or parody.
How rare is a thin script? Below 8 lines a minute: 1 of 427. Below 10: 8 of 427. Below 12: 27 of 427. Below 14: 91 of 427.
The eight thinnest: My Neighbor Seki 3 and 1 (a 7-minute short with a silent lead), Mononoke 2, Chainsaw Man 1, Laid-Back Camp 1, Mushishi 2, Ranma 1/2 3, Girls' Last Tour 1.

### 2.2 The longest stretch with no spoken line (base: 427 timed cards)

| Group | n | median | quartiles | max |
|---|---|---|---|---|
| all timed | 427 | 29.4 s | 20.8 to 41.5 | 115.7 |
| episode 1 | 142 | 34.5 s | 23.2 to 44.9 | 107.3 |
| episode 2 / 3 | 144 / 141 | 28.4 / 25.2 s | | |
| comedy, not dark | 270 | 28.4 s | 20.0 to 39.7 | |
| dark and comedy | 79 | 26.8 s | 21.3 to 37.5 | |
| dark, no comedy | 57 | 34.6 s | 26.4 to 49.0 | |
| dark level none / hint / threat / death | 83 / 126 / 154 / 64 | 28.0 / 26.5 / 30.8 / 33.3 s | | |
| closest comps, episode 1 | 58 | 34.2 s | 24.6 to 43.2 | |

Bins (base 427): under 15 s: 33. 15 to 30 s: 189. 30 to 45 s: 118. 45 to 60 s: 83. Over 60 s: 4.
This measure rarely passes 60 s, most likely because the timing script files long gaps as "songs". In 51 of 427 timed cards it flagged a song-sized gap (41 s or more) in the middle of the story, 58 gaps in all. In those cards the real longest quiet is longer than the table says. Section 3 (pattern 4) reads what fills them.

### 2.3 The first spoken line of episode 1 (base: 142 timed episode 1 cards)

| First line comes at | cards |
|---|---|
| 0 to 5 s | 37 |
| 5 to 15 s | 33 |
| 15 to 30 s | 16 |
| 30 to 60 s | 15 |
| 60 to 120 s | 32 |
| over 120 s | 9 |

| Episode 1 opens with | n | first line, median | quartiles |
|---|---|---|---|
| a cold open, then the opening song | 79 | 7.4 s | 3.0 to 23.1 |
| the opening song first | 32 | 96.1 s | 84.4 to 107.3 |
| no opening song | 16 | 14.4 s | 9.1 to 26.5 |
| a cold open told as narration, legend or storybook | 25 | 4.5 s | 2.0 to 6.9 |
| a cold open that is a mystery image | 7 | 24.0 s | 11.9 to 68.8 |
| a cold open of mood or scenery | 6 | 82.2 s | 9.9 to 143.6 |

With a cold open, the first line falls in its first quarter in 59 of 77 measurable cards. A narrated cold open is talking by 7 s in 21 of 25.
Of the 41 episode 1 cards whose first line comes after 60 s, 28 are late because the song plays first; only 3 open on mood or scenery.

### 2.4 Where the songs sit

From `stats.md`: in episode 1 the opening song follows a cold open in 79 of 162, opens the episode in 32, comes at the end in 5, is missing in 16, unknown in 30. The episode 1 cold open runs a median 100 s (quartiles 55 to 143.5, n=98). The opening-song gap runs 93 s (85 to 101, n=306). The ending song starts at a median 1324 s, about 22:04 (n=315); its gap runs 92 s (84.7 to 96).
My count (base: 323 timed cards with an ending-song gap): talk goes on after the ending song in 232 of 323, for a median 23 s (14 to 30). That mixes after-credits scenes and spoken previews.
After the credits in episode 1 (code c_part_job, base 162): nothing 67, a preview only 55, a gag button 22, a sting or reveal 8, an epilogue 5, other 5.
The opening song is withheld or moved in 25 of 162 episode 1 cards against 8 of 320 later episodes (14 of 68 comps episode 1).
The mid-episode break (eyecatch): 25 cards give a time; median 700 s, about 11:40 (quartiles 11:04 to 12:07; range 9:16 to 14:30).

### 2.5 Music inside the story (codes; columns as in `codes_stats.md`)

| music_story_use | all 482 | ep 1 162 | ep 2-3 320 | subtitles 428 | comps 203 | comps ep 1 68 |
|---|---|---|---|---|---|---|
| none noted | 399 | 119 | 280 | 349 | 162 | 46 |
| a song or tune inside the story | 24 | 13 | 11 | 22 | 14 | 7 |
| score stops for a gag or scare | 7 | 2 | 5 | 7 | 0 | 0 |
| insert song over the climax | 11 | 4 | 7 | 11 | 7 | 3 |
| ending song over the last scene | 4 | 1 | 3 | 4 | 3 | 0 |
| opening song withheld or moved | 33 | 25 | 8 | 32 | 18 | 14 |
| repeated theme (leitmotif) | 18 | 6 | 12 | 16 | 9 | 3 |

Any music code at all: 83 of 482. By source: 78 of 427 subtitle cards, 4 of 54 synopsis cards.
Shift codes about sound (base 482): a hard cut with the music stopping 14 (10 of them in "threat" episodes); the score changing to turn the mood 22.
The 24 tune-in-the-story cards end on a gag button in 8; their climax is a performance or event in 6.

### 2.6 How much the sound notes can carry

Sound notes: 482; empty 41. A keyword census finds 212 of 482 that name any sound fact beyond song positions (silence, a tune, a cue, an eyecatch). Of the 103 notes I read in full, 57 name something heard; the rest give only song positions or say the source cannot show audio. Many heard facts come from the card writer's memory, not the subtitles (for example Higurashi 1, Cowboy Bebop 1, Samurai Champloo 2).

## 3. Patterns

**P1. Anime talks steadily: about 16 subtitle lines a minute, and almost never under 10.** COUNTED.
Count: median 16.6 (base 427 timed); dark and comedy 16.0 (79); below 10 only 8 of 427.
Examples: Squid Girl 1 (17.4), School-Live! 1 (18.9), Welcome to Demon School! Iruma-kun 1 (20.7), Angel Beats! 1 (22.1), Puella Magi Madoka Magica 1 (14.2).
Counter-examples: Chainsaw Man 1 (8.5), Laid-Back Camp 1 (9.1), Girls' Last Tour 1 (9.8), My Neighbor Seki 1 (8.8, a short).
Why it works: steady talk is the comedy's beat and keeps the viewer placed; quiet only reads as a signal against it.

**P2. Darker episodes talk a little less and hold quiet a little longer; dark comedy keeps talking.** COUNTED.
Count: lines a minute fall from 17.7 (no darkness, 83) to 15.5 (death or gore, 64); the median longest quiet rises from 28.0 s to 33.3 s. The dark-and-comedy family has the shortest median longest quiet of the four families: 26.8 s (79).
Examples (all dark-and-comedy episode 1): Ghost Hunt 1 (22.9 lines, longest quiet 22.4 s), Ghost Stories 1 (20.4, 21.6 s), School-Live! 1 (18.9, 22.7 s), Humanity Has Declined 1 (18.0, 9.9 s), Odd Taxi 1 (17.6, 29.5 s).
Counter-examples: Mieruko-chan 1 (10.7 lines, 59.4 s) and Chainsaw Man 1 (8.5, 46.6 s), which go quiet to scare.
Why it works: in comedy-horror the jokes are spoken; holding the quiet back keeps it frightening when it comes.

**P3. Episode 1 spends one long quiet stretch; later episodes spend less.** COUNTED.
Count: median longest quiet 34.5 s in episode 1 (142), 28.4 s in episode 2 (144), 25.2 s in episode 3 (141); comps episode 1 34.2 s (58).
Examples: Non Non Biyori 1 (107 s), Laid-Back Camp 1 (75 s), The Promised Neverland 1 (60 s), Mieruko-chan 1 (59 s), Girls' Last Tour 1 (58 s).
Counter-examples: Squid Girl 1 (23 s), Is This a Zombie? 1 (22 s), Iruma-kun 1 (25 s).
Why it works: a pilot needs one moment where the viewer simply looks at the world; once is enough.

**P4. The long quiet sits on a set piece, never on a joke.** READING.
Count: I read 44 cards with long quiet stretches; 33 name the scene. Music-led set piece (song, choir, insert song, montage, transformation) 13; scenery, travel or night 7; action, chase or fight 5; death or grief 4; a wordless opening 4; thinking 1; other 1. A joke: 0 of 33.
Examples: Revolutionary Girl Utena 1 (the arena climb under a choir), Princess Tutu 1 (a waltz carries the transformation, about 35 s without a line), Laid-Back Camp 2 (a minute of quiet before a sunrise), To Your Eternity 1 (the death sequences), Humanity Has Declined 2 (a chase or fall), Zombie Land Saga 1 (the crash, felt before the first gag).
Counter-examples: Cromartie High School 3 and Pop Team Epic 2, gag shows whose long wordless stretch is a song; there the song is the joke.
Why it works: silence says "look now"; it needs a picture or a piece of music worth the look.

**P5. A hard cut to silence goes one way: from light into dread or grief.** READING (on coded cards).
Count: of the 14 cards coded "hard cut, music stops", 12 cut from comedy or warmth into dread or grief, 0 into a joke. All 7 cards coded "score stops for a gag or scare" are scares, deaths or held breath on reading; none is a joke.
Examples: Mieruko-chan 1 (loud friend scenes cut to silent beds for the ghost), Noragami 1 (a comic chase, then the music drops for a frightened hospital moment), Beastars 1 (bickering, then a silent night walk), Madoka Magica 1 (sunlit comedy, a quiet corridor, a hard cut into the maze), Angel Beats! 2 (the sad fact sits in the silence after the last gag), Durarara!! 1 (a bike that makes no sound is the dread cue).
Counter-examples: Mob Psycho 100 1 goes quiet into the dark and cuts straight back to banter; Dorohedoro 2 cuts both ways with no cue and lets calm voices carry the joke.
Why it works: viewers learn fast that a dead score means danger; spending that on a joke blunts the next scare.

**P6. On silence before a joke, the corpus is blind.** COUNTED and READING.
Count: no card I read (0 of 143) describes the score stopping on a punchline; the only code for it (7 of 482) turns out to be scares. Subtitles cannot show a half-second pause.
So the joke-timing conventions in section 4 are KNOWLEDGE, marked as such.

**P7. Episode 1 speaks early; a narrated legend speaks at once.** COUNTED.
Count: with a cold open, first line at a median 7.4 s (79) and inside the cold open's first quarter in 59 of 77; a narrated cold open speaks by 7 s in 21 of 25. Of 41 late starts (after 60 s), 28 are late only because the song comes first; 3 are mood openings.
Examples: Princess Tutu 1 (a storyteller voice over still pictures), Mawaru Penguindrum 1 (4.2 s), Mushishi 1 (4.3 s), Iruma-kun 1 (6.2 s), Another 1 (6.9 s).
Counter-examples: Higurashi 1 (139 s, mood), Kaiba 1 (152 s), Non Non Biyori 1 (145 s of scenery), Mieruko-chan 1 (64 s, a horror open).
Why it works: a voice in the first seconds tells the viewer whose story this is and in what register.

**P8. The cold open hands over to the song in one of three ways.** READING.
Count: 27 cards whose handover I read: a voice leads into or runs under the song 14; the cold open ends on a reveal, gag or bang and cuts to the song 9; a quiet end where the song lands as the exhale 3; a mundane sound before the title 1.
Examples: Laid-Back Camp 3 (the surprise reveal placed right before the song), KonoSuba 1 (the song starts on the reveal), Bocchi the Rock! 3 (a crumbling moment, then the cut), Madoka Magica 1 (a quiet dream, then the theme as the exhale), Kyousougiga 1 (narration keeps running into the song), In/Spectre 1 (a train announcement before the title card).
Counter-examples: Made in Abyss 1 (no title until 6:35), Little Witch Academia 1 (no song; a title card ends the prologue).
Why it works: the button gives the song a reason to start, so the song answers the last beat instead of interrupting it.

**P9. The songs sit in fixed slots, and a pilot is the one place they move.** COUNTED.
Count: song after a 100 s cold open in episode 1 (79 of 162); song gaps of about 93 s and 92 s; ending song from about 22:04; talk after it in 232 of 323. The song is withheld or moved in 25 of 162 pilots against 8 of 320 later episodes.
Examples (fixed): Squid Girl 1 (23 s cold open, then song, ending song, spoken tag), Summer Time Rendering 1 (4:48 cold open, song, ending, preview), Laid-Back Camp 3. Examples (moved): Erased 1 and Land of the Lustrous 1 (opening song played after the story), To Your Eternity 1 (title card at 4:43, no song), Angel Beats! 1 (no opening song).
Counter-examples: Made in Abyss 1 (title after 6:35 of story).
Why it works: fixed slots let the viewer relax into the show; moving them in a pilot turns the title into a reveal.

**P10. The ending song takes over in one of two ways.** READING.
Count: of 12 ending handovers I read, 7 cut straight from a last line (cliffhangers and gags) and 5 start the song over the last scene or after a held quiet beat (loss, calm). The code for the second way is on only 4 of 482 cards, because subtitles cannot show it.
Examples (cut on the line): Madoka Magica 2 and 3, Wonder Egg Priority 3 (no recovery shot), Blue Exorcist 1, Is This a Zombie? 1 (straight after a one-line gag). Examples (song over the scene): Laid-Back Camp 1 (lyrics over the last scene), Mononoke 2 (a wordless coda over the song), Blue Exorcist 2 (the song starts as the grave scene starts), Haibane Renmei 1 (the song starts on a quiet beat after a thank-you), The Promised Neverland 1 (a silent last beat, then the song).
Counter-examples: Erased 1 and Land of the Lustrous 1 close on the opening song itself, played after the last line.
Why it works: a cut on a line leaves the question ringing; a song over the last image lets the feeling settle.

**P11. A tune inside the story returns, and its last return is changed.** READING, on top of COUNTED codes.
Count: tune or song inside the story 24 of 482 (13 of 162 episode 1; 7 of 68 comps episode 1); leitmotif 18 of 482. In my reading, 13 cards bring a tune, chant or rhyme back two or more times; in 6 the last return is changed (a new singer, sung better, turned against the threat, or the hidden source revealed); in 5 the tune belongs to the threat or to a mask.
Examples: Kemono Friends 3 (a lonely singer sings again, better, with an audience at the end), Hell Girl 2 (the stalker's rhyme is turned against him in the last scene), The Promised Neverland 1 (the caretaker's lullaby returns inside the horror), Welcome to the N.H.K. 1 and 2 (a song through the wall three times; next episode, who plays it), Tamako Market 1 (a half-remembered song of a dead mother is the lead's private want), Noragami 1 (the chant comes back in the final gag).
Counter-examples: K-On! 1 and Aggretsuko 1 use a performance once, as the release at the climax, with no return.
Why it works: a returning tune is a setup and pay-off the viewer can hear; each return is measured against the last.

**P12. One named sound becomes a signal.** READING.
Count: 13 of the 143 cards I read build a scene on one world sound with one meaning.
Examples: Durarara!! 1 (a bike with no engine sound), In/Spectre 1 (a train announcement as the turn), Yuki Yuna Is a Hero 1 (a phone alarm as the threat), Gurren Lagann 2 (a marching count before each quake), Sailor Moon 3 (a radio voice as the predator), Noragami 3 (a platform announcement as a running cue).
Counter-example: none found in my reading. Caveat: in Higurashi 1 (also in the 13) the cicadas that stop at dark moments come from the writer's memory, not the source.
Why it works: one sound with one meaning is learnable; by the third time the viewer fears it before anything happens.

**P13. A silent lead is carried by a talking observer.** READING (weak: 2 cards).
Count: My Neighbor Seki 1 and 3: the lead never speaks; the neighbour's spoken play-by-play carries every joke, and these are among the four thinnest scripts in the corpus (8.8 and 7.9 lines a minute).
Related: Haibane Renmei 1 (the newcomer's whispered narration), Beastars 1 (narration as the lead's inner voice).
Why it works: the viewer needs a voice to read the silent one's acts.

**P14. The mid-episode break is a card with a sting; the cards say almost nothing about its sound.** READING.
Count: break near 11:40 (25 cards that give a time). 14 cards I read describe the break: a show-title card (Sailor Moon 1, Demon Slayer 2 and 3, Little Witch Academia 1), a gag bumper or fake ad (Aggretsuko 1 and 2, Blue Exorcist 3, Dropkick on My Devil! 1), a promise of what comes next (Sgt. Frog 1), a card per part (Asobi Asobase 1 and 2), a 10 s intermission (Paranoia Agent 1 to 3), a plain gap (Iruma-kun 1). None describes its audio.
KNOWLEDGE: an anime eyecatch is a 2 to 5 s jingle, often an arrangement of the opening theme, sometimes with a voice saying the title; a second short jingle brings the viewer back.

## 4. Rules for our pilot

Our clock: cold open 0:00 to 1:40; title 1:40 to 3:18; Act One 3:18 to 8:38; Act Two 8:38 to 12:53; Act Three 12:53 to 17:08; Act Four 17:08 to 21:03; tag, credits and button 21:03 to 22:00.

**Rule 1. Write a four-line sound plan for every scene before it is cut: music in (on what frame), music out (on what frame), the one sound the scene is about, and where its silence falls and how long.**
Evidence: the episodes that use sound well name one cue per scene and give it one meaning (13 of 143 cards read, P12); no long quiet in 33 named cases is decoration (P4).
Where: every scene, from the storybook to the button.
Change: the scattered effects go; each scene gets one featured sound (the bus brakes, the egg's tap, the band, the knock, the priest's bell, the tin lid, the firework).

**Rule 2. Give every sound effect a visible source or a story cause; cut every effect that only decorates. Keep at most one stock comic sting, fixed for the whole series.**
Evidence: every sound the cards name is a signal inside the world, never decoration (13 signal cards, P12; 12 of 14 hard cuts make the sound change itself the event, P5). KNOWLEDGE: anime comedy uses a small, fixed kit of gag sounds, repeated until the viewer knows them.
Where: the fair stalls in Act One most of all; then everywhere.
Change: this answers the owner's note directly. An effect plays only if we see its source or it changes the story. The stall gags lose their stock noises unless the noise is the joke's object.

**Rule 3. Carry 14 to 17 short lines a minute over the whole episode, counted the way subtitles count (one sentence or clause is one line). Give the talk to the residents.**
Evidence: median 16.6 lines a minute (427 timed); dark comedy 16.0 (79); under 10 in only 8 of 427 (P1, P2).
Where: Act One, the fog and the cure carry the most talk; the climax the least.
Change: today's 7 lines a minute sits under almost every measured episode, even allowing that one script speech can make two subtitles. Add short reaction lines and overlapping fair chatter; cut long speeches into short ones.

**Rule 4. Because Sunny never speaks, give Sunny a talking guide in Act One who reads Sunny's acts aloud for the viewer.**
Evidence: the corpus's silent lead (My Neighbor Seki 1 and 3) works only through a neighbour's spoken play-by-play (2 cards, weak, P13).
Where: Act One, the bus to the Mayor's welcome; again in Act Four when Sunny holds up the sheet.
Change: the dozen residents stop introducing themselves one by one; the guide names them as they pass, and only three or four speak at length.

**Rule 5. Start the storybook voice within the first 5 seconds, over the first picture.**
Evidence: a narrated cold open speaks by 7 s in 21 of 25 pilots; with any cold open the first line falls in its first quarter in 59 of 77 (P7).
Where: the cold open.
Change: any music-only or ambience-only lead-in before the narrator is trimmed to a few seconds.

**Rule 6. Keep the cold open at about 1:40, end it on one button, and let one sound in that button become the first beat of the title song.**
Evidence: the pilot cold open runs a median 100 s (98 cards) and the song follows it in 79 of 162; of 27 handovers read, 9 cut on a button and 14 run a voice into the song (P8, P9). KNOWLEDGE: pre-lap, the next cue's first note entering under the last shot.
Where: the cold open into the title.
Change: of the three beats (legend, repaint, egg), only the egg ends on a sound. The legend and the repaint hand over on cuts, not on music swells. The egg's last image ends on one music-box note in the bakery window, and the title song starts on that note. No other effect sits on the cut.

**Rule 7. Play the Mingle tune four times in the story, each time one phrase further, each time stopped by a story event; only the last time does anyone finish it, and the finisher is the other side of the Wall.**
Evidence: in-story tunes return and change (13 returning tunes in 143 cards read; 6 with a changed last return; Welcome to the N.H.K. 1 puts the tune behind a wall; Tamako Market 1 builds a want on a song nobody can finish) (P11).
Where and how far: (1) cold open: the Mayor hums the first phrase while repainting, and the old letter bleeding back stops the hum. (2) Act One at nine o'clock: the Mayor hums to the phrase before the end; the knock on the Wall lands exactly where the next note should be. (3) The cure (a suggestion, not evidence): the baker's tin, or a music box beside it, plays the tune up to the same gap, which tells the priest that the missing note and the missing name are the same thing. (4) Act Four: the Mayor hums it to the gap after the firework; the last note answers from beyond the Wall.
The title song states the tune but stops short of its last note. That note is heard once in the episode, from the far side.
Change: the hum becomes a counted setup with a fixed distance per pass, instead of a mood.

**Rule 8. Spend one long silence, 30 to 45 s with no lines and no score, on the fog coming into the fair; keep every other wordless stretch under about 20 s.**
Evidence: the pilot longest quiet runs a median 34.5 s (quartiles 23 to 45, 142 cards); dark comedy runs shorter (26.8 s, 79); in 33 named long silences the scene is a set piece, never a joke (P3, P4).
Where: the fog, at the end of Act One into Act Two.
Change: scattered half-silences go; the fog gets the only long one: fair sounds thin out one by one, then nothing but the fog's one sound.

**Rule 9. Stop the music only when something is wrong. Cut hard from the fair's noise to near silence on the knock at nine o'clock, and again when the band leader turns.**
Evidence: 12 of 14 hard cuts to silence go from light into dread; all 7 coded music stops are scares, deaths or held breath; none is a joke (P5).
Where: nine o'clock and the knock (end of Act One); the possession (Act Two).
Change: no score drop-outs to sell a joke. A dead score means danger every time, so the viewer learns it once.

**Rule 10. Let the possessed band keep playing, wrong, while the town talks over it as if it were weather.**
Evidence: the score or a tune changing to turn the mood is coded on 22 of 482 cards; the calm reaction to horror on 64 of 482; a chanting crowd turned accuser in Hell Girl 3 (READING).
Where: Act Two, the fog at the fair.
Change: the scare comes from a visible source (the band) and the joke from the talk on top. Today the possession has no sound idea of its own.

**Rule 11. Time jokes with the cut and the line, not with silence: a short held beat with the room sound still under it, then the punchline or one visible-source sting.**
Evidence: KNOWLEDGE only. The corpus is blind here: 0 of 143 cards read describe a score stop on a punchline (P6).
Where: the stall scenes and the priest's three cures.
Change: each of the three cures ends on its own button sound from a visible object, not on a music cut.

**Rule 12. At the climax, take the music out under the child's reading of the name; bring the Mingle tune in when Sunny's act lets the thing go home.**
Evidence: music carries the climax as a set piece (insert song at the climax 11 of 482; Princess Tutu 1 lets a waltz carry 35 s without lines; K-On! 1 gives a performance a minute with almost no lines); music used as a plot switch in Zombie Land Saga 1 (READING).
Where: Act Four, the climax.
Change: Sunny stops only watching: Sunny's holding up the sheet is the music-in point. Keep the child's voice dry and warm in the frame (the cute filter); the dread silence never sits on the child.

**Rule 13. End on one beat and hand over on it: the answering note from beyond the Wall, then the credits. Either cut straight on that note, or let the credits music grow out of it over the last image. Not both, and nothing after it before the credits.**
Evidence: 7 of 12 ending handovers read cut straight from a last line, 5 run the song over the last scene (P10); the pilot ending is a gag button in 45, a new normal in 34 and a quiet image in 24 of 162 (codes).
Where: the end of Act Four.
Change: seven endings in a row become one; the other beats move to the tag or out.

**Rule 14. After the credits, play one tag of 20 to 30 s that ends on a gag button: the pet's single beep.**
Evidence: talk continues after the ending song in 232 of 323 timed cards, for a median 23 s; after-credits gag buttons in 22 of 162 pilots (P9).
Where: the tag and the button.
Change: the tag carries one of today's spare endings, no more.

**Rule 15. Give each act break the same 2 to 5 s sting, the first notes of the Mingle tune, under a visible card (the egg or the show logo). The sting always stops before the last note.**
Evidence: in 12 of the 14 break descriptions read the break is a card or a bumper, near 11:40 (25 cards that give a time); the cards are silent on its audio, so the sting itself is KNOWLEDGE (P14).
Where: the three act breaks (8:38, 12:53, 17:08).
Change: act breaks get one sound identity instead of effects; the sting also keeps the unfinished tune in the viewer's ear.

## 5. What does not transfer, and why

1. Subtitle counts are not script counts. A subtitle splits a long speech into two or three lines, and some files add signs and on-screen text (Bocchi the Rock! 1 counts on-screen text). Rule 3 therefore counts short lines the way subtitles do; it does not ask for twice as many speeches.
2. The 90 s ending song does not fit our clock. A TV anime slot runs about 24 minutes (KNOWLEDGE), with the ending song from about 22:04 and a 92 s song gap (`stats.md`); our 22:00 has 57 s for tag, credits and button. We keep the convention's logic (the song starts on the last beat) and drop its length.
3. One commercial break at 11:40 is not our act structure. Our four acts have three breaks. We borrow the sting and the card, not the position.
4. Sung insert songs at the climax come from idol, band and magical-girl shows (Zombie Land Saga 3, Angel Beats! 3, Princess Tutu 1). Our climax is a name read aloud by a child; lyrics would bury the voice. Use the tune, not a song.
5. The long scenery silences of gentle slice-of-life (Non Non Biyori 1's 145 s open, Laid-Back Camp 1's 75 s) suit shows with three characters. We meet a town in five minutes, and dark comedy has the shortest median long quiet (26.8 s).
6. Child-in-peril horror sound does not transfer. The Promised Neverland's lullaby turning into horror around children breaks our hard rules. Our scare sound sits on adults, demons and the Wall, never on the child.
7. Japanese stock gag sounds (the crow at an awkward moment, the bell; KNOWLEDGE) are a shared code for a Japanese audience. Ours must be built inside the show (Rule 2): one sting, repeated until it is ours.

## 6. Limits of this evidence

- No audio was analysed. Subtitles show when people talk, not when music plays or stops.
- Sound notes are sparse: 41 of 482 empty; 212 of 482 name any sound fact; of the 103 I read in full, 57 name something heard, and several of those rest on the card writer's memory.
- The music codes undercount: 399 of 482 say "none noted". "Ending song over the last scene" (4 of 482) is surely too low.
- The longest-silence measure stops near 60 s because the timing script files long gaps as songs (58 song-sized gaps in the middle of 51 stories). The cards do not store where the longest silence falls; what fills it rests on the 33 of 44 long-silence cards I read that name the scene.
- The break times (25 cards) come from a list made by the first attempt; I checked 16 of them against the notes.
- Families are genre-tag patterns, so a tag decides the family; the dark-and-comedy group has only 79 timed cards.
- Shorts sit in the corpus (My Neighbor Seki runs 7 minutes), which pulls the thinnest scripts down.
- The 54 synopsis cards carry no timing.
- Joke timing and eyecatch sound rest on KNOWLEDGE, not on these cards.
- Close reading: 103 cards read in full (61 episode 1; 39 comps episode 1; years 1986 to 2022), plus 40 cards read for one field (handover, shift or break). I scanned all 68 comps episode 1 notes; the 29 not read in full I saw as short snippets: they give song positions, narration or caption devices, or nothing (5 are empty). My tags are in `b6_reading.py`.
