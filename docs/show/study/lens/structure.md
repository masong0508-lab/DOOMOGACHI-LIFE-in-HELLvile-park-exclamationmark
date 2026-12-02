# Lens: macro-structure and timing

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Analyst report for the pilot rewrite of "Mingle Night" (episode 101). Scripts and raw counts:
`lens/work_structure/s1_counts.py` (output `out_counts.txt`), `s2_more.py` (`out_more.txt`),
`s3_read.py` (card slices), `reading_tags.py` (my close-reading tags; output `out_reading.txt`).
Older scripts in that folder (a1 to a13, show*.py, reading_codes.py) are from the stopped first
attempt; this report reuses only its loader `load.py`, which I checked, and none of its numbers.

In one paragraph: our song is in the right place and our cold open is the right length, but it
does three jobs where real first episodes do one. The middle of 101 has no turn where real first
episodes put a reveal. Act One cuts its time into scenes three times shorter than real ones. The
lead watches a climax that real first episodes give to the lead. And 101 ends seven times where
real first episodes end once, with at most one short button after the credits.

## 1. The question

How is a first episode laid out in time: what comes before the opening song, where the song sits,
what turns at the middle, how it ends, and what comes after the credits? How do episodes 2 and 3
differ, and what does that mean for a 22:00 pilot with a 1:38 title song?

## 2. What the numbers say

Bases. "All" = 482 cards (162 series, episodes 1-3). "Ep 1" = 162 cards. "Ep 2-3" = 320 cards.
"Comps" = the series closest to our show (68 episode 1 cards). Timing rows use only cards with a
subtitle file AND a full runtime (21 min or more): 139 episode 1 cards, 277 episode 2-3 cards.
Song positions come from long gaps in the dialogue (55-150 s near the start = opening song),
so a song "length" is the dialogue gap around it, a few seconds longer than the song.

### 2.1 The cold open (the scene before the opening song)

| Base | cards | cold open present / known | length median (quartiles) | n with a length |
|---|---|---|---|---|
| Ep 1, all | 162 | 106 / 158 | 100 s (55 to 143.5) | 98 |
| Ep 1, subtitle cards | 143 | 102 / 143 | 100 s (55 to 142) | 97 |
| Ep 1, comps | 68 | 48 / 66 | 102.5 s (50.5 to 157.5) | 42 |
| Ep 2-3, all | 320 | 199 / 312 | 60 s (36 to 93) | 197 |

Episode 1 cold-open lengths (base: 98 ep 1 cards with a length): up to 30 s: 8; 31-60 s: 22;
61-100 s: 22; 101-150 s: 24; 151-200 s: 8; over 200 s: 14. Ours (100 s) sits at the median.

What job the cold open does (avant_job, one code per card), with episode 1 lengths:

| avant_job | Ep 1 (N=162) | Ep 1 comps (N=68) | Ep 2-3 (N=320) | Ep 1 length median (quartiles), n |
|---|---|---|---|---|
| none (no cold open) | 49 | 17 | 103 | - |
| world_narration | 27 | 18 | 24 | **56 s** (41.5 to 95.5), n=23 |
| everyday_intro | 22 | 5 | 33 | 131.5 s (98 to 183), n=22 |
| inciting_incident | 20 | 12 | 17 | 118.5 s (110 to 145), n=18 |
| gag_sketch | 9 | 1 | 34 | 100 s (46 to 138), n=9 |
| mystery_image | 7 | 4 | 4 | 140 s (77.5 to 219), n=7 |
| mood_or_scenery | 6 | 3 | 8 | 76 s, n=6 |
| flashforward | 4 | 2 | 0 | 72 s, n=4 |
| recap | 0 | 0 | 34 | - |
| continues_cliffhanger | 0 | 0 | 25 | - |
| other | 7 | 1 | 18 | - |
| unknown | 11 | 5 | 20 | - |

Read: a narrated legend is the most common first-episode cold open (27 of 102 ep 1 cards with a
coded job; 18 of 68 comps) and the shortest kind (median 56 s).

### 2.2 The opening song

Position of the opening song (card field, all cards):

| Base | after the cold open | at the very start | no song | song at the end | unknown |
|---|---|---|---|---|---|
| Ep 1 (N=162) | 79 | 32 | 16 | 5 | 30 |
| Ep 1 comps (N=68) | 36 | 9 | 7 | 4 | 12 |
| Ep 2-3 (N=320) | 185 | 75 | 10 | 0 | 50 |

Code music_story_use = op_withheld_or_moved: ep 1: 25 of 162; ep 1 comps: 14 of 68; ep 2-3: 8 of
320. In ep 1 it rises with darkness: none 2 of 34, hint 5 of 32, threat 9 of 59, death_or_gore 9 of 37.

Measured song position (full-length subtitle cards where an opening-song gap was found):

| Base | n | song starts at, median (quartiles) | gap length, median (quartiles) | song over at, median (quartiles) | over by 3:20 |
|---|---|---|---|---|---|
| Ep 1 | 87 | 84 s (36 to 131) | 94 s (85 to 102.5) | **179 s** (127 to 231) | 52 of 87 |
| Ep 1 comps | 35 | 89 s (48.5 to 128) | 94 s (87 to 104) | 183 s (140 to 239) | 22 of 35 |
| Ep 2-3 | 216 | 50.5 s (21 to 86) | 93 s (86 to 100) | **147 s** (116 to 175) | 180 of 216 |

Long songs: 43 of the 87 ep 1 gaps are 95 s or longer (ours is 98 s). Of those 43, 37 come after a
cold open; their song starts at a median 105 s (quartiles 51.5 to 136). The 44 shorter ep 1 songs
start at a median 58 s.

### 2.3 The first spoken line

| Base | n | first line, median (quartiles) | by 10 s | by 30 s |
|---|---|---|---|---|
| Ep 1, all timed | 143 | 16.6 s (4.7 to 80.3) | 57 | 87 |
| Ep 1 with a cold open | 102 | 8.9 s (3.1 to 24.8) | 54 | 80 |
| Ep 1 without a cold open | 41 | 92 s (71 to 107): after the song | 3 | 7 |
| Ep 2-3, all timed | 285 | 7.3 s (2.3 to 80.8) | 159 | 199 |

In 91 of 97 ep 1 cold opens with a length, the first line falls inside the cold open.

### 2.4 Shape and middle

| ep_shape | Ep 1 (N=162) | Ep 1 comps (N=68) | Ep 2-3 (N=320) |
|---|---|---|---|
| single_story | 137 | 60 | 241 |
| two_or_three_segments | 14 | 6 | 35 |
| a_plot_b_plot | 3 | 1 | 32 |
| many_sketches | 7 | 1 | 12 |
| other | 1 | 0 | 0 |

midpoint_kind by shape (base: all 482 cards):

| midpoint_kind | single_story | a_plot_b_plot | two_or_three_segments | many_sketches | other |
|---|---|---|---|---|---|
| reveal | 122 | 9 | 0 | 0 | 0 |
| escalation | 79 | 4 | 3 | 2 | 0 |
| reversal | 65 | 6 | 3 | 0 | 0 |
| location_change | 59 | 10 | 11 | 0 | 1 |
| arrival | 36 | 4 | 3 | 1 | 0 |
| segment_break | 0 | 0 | 29 | 12 | 0 |
| none_clear | 17 | 2 | 0 | 4 | 0 |

Episode 1 one-story episodes (single_story + a_plot_b_plot, N=140): reveal 42, escalation 29,
reversal 24, arrival 20, location_change 18, none_clear 7. Comps ep 1 (N=68): reveal 27,
escalation 11, arrival 10, location_change 7, reversal 6, segment_break 6, none_clear 1.

Where the middle falls on the clock (full-length subtitle cards with both songs found): the
midpoint between the end of the opening song and the start of the ending song is at a median
745 s = 12:25 (quartiles 12:00 to 13:01, n=68 ep 1). Cards that state a time for their turn
(weak: 22 ep 1 cards) put it at a median 694.5 s = 11:35 (quartiles 10:56 to 12:45).

### 2.5 Climax, the lead at the climax, ending

| climax_kind | Ep 1 (N=162) | Ep 1 comps (N=68) | Ep 2-3 (N=320) |
|---|---|---|---|
| fight_or_chase | 61 | 30 | 88 |
| reveal_or_twist | 32 | 17 | 48 |
| choice_or_confession | 24 | 6 | 48 |
| gag_topper | 19 | 4 | 51 |
| quiet_gesture | 8 | 3 | 26 |
| performance_or_event | 7 | 1 | 23 |
| other | 6 | 2 | 23 |
| ritual_or_cure | 5 | 5 | 13 |

lead_agency in ep 1 (N=162): acts 74, watches 41, fails 18, helps 13, na 16. By climax kind (ep 1):
fight_or_chase: acts 39 of 61; choice_or_confession: acts 16 of 24; reveal_or_twist: watches 21 of 32.
By lead type (ep 1): newcomer leads watch 18 of 48 and act 15 of 48; ordinary_to_chosen leads act 27 of 40.

| ending_kind | Ep 1 (N=162) | Ep 1 comps (N=68) | Ep 2-3 (N=320) |
|---|---|---|---|
| gag_button | 45 | 15 | 94 |
| new_normal | 34 | 16 | 51 |
| quiet_image | 24 | 10 | 68 |
| cliffhanger | 19 | 10 | 30 |
| vow_or_setting_out | 17 | 4 | 22 |
| ominous_hint | 14 | 11 | 27 |
| other | 9 | 2 | 28 |

Climax x ending, ep 1 (N=162; rows climax, columns ending):

| climax \ ending | gag_button | new_normal | quiet_image | cliffhanger | vow | ominous_hint | other |
|---|---|---|---|---|---|---|---|
| fight_or_chase (61) | 19 | 13 | 7 | 7 | 6 | 5 | 4 |
| reveal_or_twist (32) | 6 | 5 | 6 | 6 | 4 | 4 | 1 |
| choice_or_confession (24) | 2 | 5 | 4 | 5 | 6 | 1 | 1 |
| gag_topper (19) | 14 | 2 | 1 | 0 | 0 | 0 | 2 |
| quiet_gesture (8) | 2 | 3 | 2 | 0 | 1 | 0 | 0 |
| performance_or_event (7) | 2 | 3 | 2 | 0 | 0 | 0 | 0 |
| other (6) | 0 | 1 | 2 | 1 | 0 | 1 | 1 |
| ritual_or_cure (5) | 0 | 2 | 0 | 0 | 0 | 3 | 0 |

Ending by darkness (ep 1): cliffhanger 16 of 19 and ominous_hint 11 of 14 sit in threat or
death_or_gore episodes; gag_button spreads over all four levels (none 16, hint 8, threat 15, gore 6).

### 2.6 After the ending song (C-part)

| Base | none | preview only | gag_button | sting_or_reveal | epilogue | other | a story scene after the song |
|---|---|---|---|---|---|---|---|
| Ep 1 (N=162) | 67 | 55 | 22 | 8 | 5 | 5 | **40** |
| Ep 1 comps (N=68) | 30 | 24 | 6 | 5 | 1 | 2 | 14 |
| Ep 2-3 (N=320) | 133 | 105 | 48 | 11 | 11 | 12 | 82 |

Length of the spoken material after the ending song (full-length ep 1 subtitle cards):
gag_button median 21 s (quartiles 14 to 28.5, n=19); sting_or_reveal median 27.5 s (n=6);
preview only median 15 s (n=38). Episodes with a cold open have a story C-part more often
(30 of 106) than episodes without (10 of 52).

### 2.7 Scenes, story time, pace

| Measure (full-length subtitle cards) | Ep 1 | Ep 1 comps | Ep 2-3 |
|---|---|---|---|
| Scenes, median (quartiles) | 15 (11 to 20), n=138 | 13 (9 to 19), n=58 | 12 (10 to 18), n=277 |
| Seconds per scene, median (quartiles) | 86 s (64 to 116) | 100 s (65 to 137) | 102 s (73 to 133) |
| Episodes averaging under 45 s a scene | 9 of 138 | 3 of 58 | 16 of 277 |
| Story time outside the two songs | 1268 s (1232 to 1333) | 1273 s | 1248 s |
| Ending song starts at | 1324 s = 22:04 (n=99) | 1321.5 s (n=40) | 1324 s (n=212) |
| Subtitle lines per minute | 16.1 (13.9 to 18.1); none at 8 or below | 16.1 (13.7 to 17.7) | 16.8 (14.9 to 18.6) |
| Longest silence outside the songs | 34.5 s (23 to 45) | 34 s | 27 s |

Scene counts are estimates and the method varies by card: 230 cards counted gaps of 4 s or
more (median 14), 134 counted place and time changes by reading (median 12).

Episodes 2-3 relate to episode 1 as (N=320): same_format_new_case 132, continues_serial 93,
new_cast_member_focus 63, expands_world 32.

### 2.8 Our episode against these numbers

| Our 101 today | Value | Where real ep 1 sits |
|---|---|---|
| Cold open | 100 s, three jobs | median 100 s; a narrated legend alone runs a median 56 s |
| Title song | 1:40 to 3:18 (98 s) | ep 1 song over at a median 2:59; 52 of 87 over by 3:20 |
| Middle of the story | about 12:20 (between title end and credits) | ep 1 median 12:25 |
| Act One stalls | about ten stalls in 5:20, about 30 s each | 9 of 138 ep 1 episodes average under 45 s a scene |
| Climax | a cure; the lead holds a sheet, a child reads | ritual_or_cure 5 of 162 ep 1; the lead acts in 74 of 162 |
| Lines per minute | about 7 | ep 1 minimum 8.5; quartiles 13.9 to 18.1 |

## 3. Patterns

What I read. 88 episode 1 cards: all 68 comps, plus 20 non-comp subtitle cards picked two per
decade-and-family cell (1990s to 2020s; comedy, action, dark). 9 of the 88 stand on synopses.
55 of them have a cold open whose content the card describes. My tags are in
`work_structure/reading_tags.py`.

| Close-reading tag (base: 55 cold opens read) | Count |
|---|---|
| Jobs done by the cold open: one / two / three | 39 / 11 / 5 |
| Length by jobs, median: one / two / three | 85 s (n=37) / 142.5 s (n=10) / 288 s (n=5) |
| Last beat before the song leaves: a promise of the show / an open question / a mood or place / a threat or shock / a punchline | 21 / 13 / 8 / 7 / 6 |
| First scene after the song: continues the cold open's thread / cuts to another time or place / cannot tell | 35 / 18 / 2 |
| Narrated legends only (18): hand over a promise / cut away after the song | 15 / 10 |
| Closing beats after the climax, before the ending song (base: all 88 read): one / two / three | 80 / 7 / 1 |

### P1. A first episode starts with a scene before the song, and it is longer than in later episodes.
- COUNTED. A cold open in 106 of 158 episode 1 cards with a known answer; median 100 s (55 to 143.5,
  n=98). Episodes 2-3: 199 of 312; median 60 s (36 to 93, n=197). It is a modern habit: 4 of 17
  episode 1 cards from the 1990s have one, 64 of 86 from the 2010s.
- Examples: Princess Tutu ep 1 (56 s), Another ep 1 (100 s), Bocchi the Rock! ep 1 (170 s), Ghost Hunt ep 1 (200 s).
- Counter-examples: Natsume's Book of Friends ep 1, Death Note ep 1 and Azumanga Daioh ep 1 open on the song.
- Why it works: a new viewer has not agreed to stay; the reason to stay must come before a
  90-second song asks for patience.

### P2. A cold open does one job. Each extra job costs about a minute more.
- READING (55 cold opens read), with COUNTED lengths. One job in 39 of 55, two in 11, three in 5.
  Median length: one job 85 s, two jobs 142.5 s, three jobs 288 s. By code, the narrated legend is
  the shortest kind: median 56 s (41.5 to 95.5, n=23 episode 1 cards).
- Examples (one job): Squid Girl ep 1 (a 23 s declaration of war), Welcome to Demon School!
  Iruma-kun ep 1 (31 s of narration), Mawaru Penguindrum ep 1 (a 50 s thesis on fate), Princess
  Tutu ep 1 (a 56 s storybook myth), The Promised Neverland ep 1 (60 s at a locked gate).
- Counter-examples: Made in Abyss ep 1 (world, rule and inciting find in 395 s), Summer Time
  Rendering ep 1 (dream, comic wake-up and arrival in 288 s), Beelzebub ep 1 (fairy-tale frame,
  a fight and a premise line in 142 s). They do several jobs by taking minutes, not by packing them.
- Our case: three jobs in 100 s is about 33 s a job, below the one-job lower quartile (46 s).
- Why it works: the viewer carries one clear thing across a 98-second song; three half-told
  things blur into "set-up".

### P3. The narrated legend is the comps' favourite first cold open. It hands over the show's promise, and after the song the story often cuts to the lead's present.
- COUNTED (job) and READING (hand-off, what follows). world_narration: 27 of 102 episode 1 cards
  with a coded job; 18 of 68 comps, their most common job. Read: 15 of 18 legends end on a promise
  of the show; after the song 10 of 18 cut to another time or place, 7 continue the thread.
- Examples: Princess Tutu ep 1 (a storybook myth, a raven escapes the book; after the song a duck
  dreams of a prince), Hell Teacher Nube ep 1 (a mission statement over dark images; after it a boy
  benched at football), Sgt. Frog ep 1 (a grave invasion trailer; after it the frog vacuums),
  Mushishi ep 1, Welcome to Demon School! Iruma-kun ep 1.
- Counter-examples: Another ep 1 (the legend hands over a threat, not a promise); Kyousougiga ep 1
  (the storybook narration runs on over the song; no cut).
- Why it works: a legend states the rule with authority in under a minute; the cut to the present
  lets the viewer make the link, which is a small pleasure.

### P4. The last beat before the song leaves something open in the viewer's hands.
- READING (55 cold opens). A promise of what the show will be 21; an open question 13; a mood or
  place 8; a threat or shock 7; a punchline 6. Question or threat: 20 of 55. Mystery images hand
  over a question 5 of 5; inciting incidents 7 of 16.
- Examples: Wonder Egg Priority ep 1 (a stranger offers a capsule: what is inside?), The Promised
  Neverland ep 1 (children at a locked gate talk about the outside), Puella Magi Madoka Magica ep 1
  (a dream of a girl fighting alone and a creature offering a deal), Shiki ep 1 (a search party
  calls a missing girl's name), Ghost Stories ep 1 (a voice answers from right behind).
- Counter-examples: Bocchi the Rock! ep 1 and Nichijou ep 1 close the cold open on a joke; Non Non
  Biyori ep 1 on a mood.
- Why it works: an open loop carries attention through the song; a closed joke has to win the
  viewer back afterwards.

### P5. Someone speaks within seconds.
- COUNTED (subtitle timing). Episode 1 with a cold open: first line at a median 8.9 s; 54 of 102
  by 10 s, 80 of 102 by 30 s; inside the cold open in 91 of 97. Without a cold open the first line
  waits for the song: median 92 s (n=41). Episodes 2-3: median 7.3 s (n=285).
- Examples: Shiki ep 1 (0.3 s), Kaguya-sama ep 1 (1 s), xxxHolic ep 1 (1.2 s), Princess Tutu ep 1 (3.3 s), Mushishi ep 1 (4.3 s).
- Counter-examples: wordless cold opens that sell place and mood: Higurashi ep 1 (first line at
  139 s), Non Non Biyori ep 1 (145 s), Kaiba ep 1 (152 s), Girls' Last Tour ep 1 (162 s). A first
  line after 30 s happens in 22 of 102 cold-open first episodes.
- Why it works: a voice says at once whose story this is and how to take it.

### P6. Episode 1 runs its song later than episodes 2-3, and darker first episodes sometimes drop it.
- COUNTED. Song over at a median 2:59 in episode 1 (2:07 to 3:51, n=87); 2:27 in episodes 2-3
  (1:56 to 2:55, n=216). No song or song at the end: 21 of 132 episode 1 cards with a known
  position; 10 of 270 in episodes 2-3. Code op_withheld_or_moved: 25 of 162 episode 1, 8 of 320
  episodes 2-3; in episode 1, 2 of 34 with no darkness against 9 of 37 with death or gore.
- Examples: Erased ep 1 (song held to the end), Land of the Lustrous ep 1 (song after the story),
  Angel Beats! ep 1 (no song), Chainsaw Man ep 1 (no song), Wonder Egg Priority ep 1 (a title card only).
- Counter-examples: Paranoia Agent ep 1 and Death Note ep 1 start on the song.
- Why it works: episode 1 spends its first minutes winning the viewer; later the song is a
  ritual the viewer has already accepted.

### P7. A long song sits after a cold open and starts near 1:45.
- COUNTED; READING for what follows. 43 of 87 measured episode 1 songs run 95 s or more (dialogue
  gap). 37 of those 43 follow a cold open, and they start at a median 1:45 (0:52 to 2:16).
  Shorter songs start at a median 0:58. Before a long song: everyday_intro 11, inciting_incident 7,
  world_narration 7, gag_sketch 5, no cold open 5 (of 43). After it (17 read): the story continues
  the cold open's thread in 10, cuts away in 7.
- Examples: Princess Tutu ep 1 (56 s legend, then a 128 s gap), Shiki ep 1 (35 s, then 137 s),
  The Promised Neverland ep 1 (56 s, then 115 s), Is This a Zombie? ep 1 (150 s, then 96 s),
  Mieruko-chan ep 1 (187 s, then 98 s), Ghost Hunt ep 1 (200 s, then 98 s).
- Counter-examples: Death Note ep 1 (a 113 s gap from 0:03) and Samurai Champloo ep 1 (100 s from 0:00).
- Our case: 1:40 to 3:18 is the textbook slot. The problem is the cold open's content, not the song's place.
- Why it works: a long song needs a reason to wait it out; the cold open buys that reason.

### P8. A single story turns on a reveal at the middle; a segment show only breaks.
- COUNTED. Episode 1 one-story episodes (single story or A/B plot, N=140): reveal 42, escalation
  29, reversal 24, arrival 20, location_change 18, none_clear 7. Comps episode 1: reveal 27 of 68.
  Newcomer leads: reveal 12 of 41. Across all 482 cards, a segment show's middle is a
  segment_break (29 of 49 two-or-three-segment cards, 12 of 19 sketch shows) and never a reveal.
- On the clock: the middle between the end of the opening song and the start of the ending song
  falls at a median 12:25 (12:00 to 13:01, n=68 episode 1, in 24-minute files). The 22 episode 1
  cards that give a time for the turn put it at a median 11:35 (10:56 to 12:45).
- Examples: Natsume's Book of Friends ep 1 (the cat explains the book of names), Hell Teacher Nube
  ep 1 (the diagnosis: a mind-eating demon), Mononoke ep 1 (the rule: Form, Truth and Regret),
  Another ep 1 (the class acts as if a girl is not there), Angel Beats! ep 1 (the one rule of the school).
- Counter-examples: Squid Girl ep 1 (a reversal: the invader becomes a debtor), Chainsaw Man ep 1
  (a reversal: the job is a trap), Non Non Biyori ep 1 (a change of place at 11:35), Sgt. Frog ep 1
  (a segment break at 10:55).
- Why it works: a reveal changes what the problem is, so the second half gets a new engine
  without new cast.

### P9. At the climax the lead decides it, unless the climax is a reveal; then the lead watches. Newcomers watch most.
- COUNTED. Episode 1 climaxes (N=162): fight_or_chase 61, reveal_or_twist 32, choice_or_confession
  24, gag_topper 19, quiet_gesture 8, performance_or_event 7, other 6, ritual_or_cure 5. The lead
  acts in 74 of 162. Fights: acts 39 of 61. Choices: acts 16 of 24. Reveals: watches 21 of 32.
  Newcomer leads: watch 18 of 48, act 15. Ordinary people given a power: act 27 of 40. All 5
  ritual_or_cure first-episode climaxes are comps: acts 1, helps 1, watches 2, fails 1.
- Examples: Ghost Stories ep 1 (a spell chanted together; the lead keeps her brother from fear and
  it works), Natsume's Book of Friends ep 1 (the lead frees a spirit's name himself), Mononoke ep 1
  (the lead names the spirit: acting inside a reveal), Hell Girl ep 1 (the client pulls the thread: helps).
- Counter-examples: Shadows House ep 1 and The Morose Mononokean ep 1 (someone else does the rite;
  the lead watches); Higurashi ep 1 (the lead only hears the truth).
- Why it works: the audience adopts whoever decides the outcome; if the newcomer watches, the
  pilot belongs to the town.

### P10. One closing beat, then the credits; a story scene after the credits is a short extra.
- READING (closing beats, 88 cards) and COUNTED (C-part). One closing beat in 80 of 88 read, two
  in 7, three in 1. A story scene after the ending song: 40 of 162 episode 1 (gag 22, sting 8,
  epilogue 5, other 5); 14 of 68 comps. A gag button runs a median 21 s (14 to 28.5, n=19).
  Episode 1 endings: gag_button 45, new_normal 34, quiet_image 24, cliffhanger 19,
  vow_or_setting_out 17, ominous_hint 14 (N=162); comps: new_normal 16, gag_button 15,
  ominous_hint 11 (N=68). The 5 rite climaxes end new_normal 2, ominous_hint 3. Cliffhangers (16
  of 19) and ominous hints (11 of 14) sit in threat or gore episodes.
- Examples: Hell Girl ep 1 (one beat: a smile and a mark on the skin), Another ep 1 (one line, cut
  to the song), Mieruko-chan ep 1 (a frozen smile, cut), Is This a Zombie? ep 1 (one beat, then a
  15 s gag after the song), Dorohedoro ep 1 (a 25 s gag card after the song), Wonder Egg Priority
  ep 1 (a sting after the song: another buyer).
- Counter-examples: Ghost Stories ep 1 and The Promised Neverland ep 1 close on two beats (relief,
  then a threat); Tamagotchi! ep 1 (a kids' show, synopsis card) closes on three.
- Why it works: once the climax lands, each extra ending spends the relief; one beat and a short
  button leave the viewer wanting more.

### P11. A first episode holds about 15 scenes of about a minute and a half.
- COUNTED (estimates). Episode 1: 15 scenes (11 to 20, n=138), 86 s a scene (64 to 116); only 9
  of 138 average under 45 s a scene. Comps episode 1: 13 scenes, 100 s. Episodes 2-3: 12, 102 s.
- Examples: few, long scenes: Girls' Last Tour ep 1 (6), Kaguya-sama ep 1 (6), Dropkick on My
  Devil! ep 1 (7), Higurashi ep 1 (7). Many, short: Dorohedoro ep 1 (41), Hell Girl ep 1 (39),
  Chainsaw Man ep 1 (38).
- Counter-examples: sketch comedy runs many short scenes on purpose: Nichijou ep 1 (37), Azumanga Daioh ep 1 (35).
- Our case: about ten stalls in 5:20 is about 30 s a stall.
- Why it works: a scene needs time to set a want, block it and turn; 30-second scenes become a parade of faces.

### P12. First episodes talk steadily and save silence for one peak.
- COUNTED (lines, silences); READING (where the silence sits, 4 cards). Subtitle lines a minute
  in episode 1: median 16.1 (13.9 to 18.1), lowest 8.5, none at 8 or below (n=138). Longest
  silence outside the songs: median 34.5 s (23 to 45); over 60 s in 2 of 138.
- Examples: Princess Tutu ep 1 (about 35 s without speech in the rescue dance), Non Non Biyori
  ep 1 (about 105 s of near-silence in the climax picnic), Mob Psycho 100 ep 1 (a wordless
  climax), Girls' Last Tour ep 1 (a wordless 86 s cold open).
- Counter-examples: Higurashi ep 1 and Kaiba ep 1 run more than two minutes before the first line.
- Our case: about 7 lines a minute is below every timed first episode.
- Why it works: talk carries the jokes and the information; silence only works against talk.

### P13. Episodes 2-3 drop the pitch.
- COUNTED. Cold open median 60 s (n=197). Its job becomes recap 34, gag_sketch 34,
  continues_cliffhanger 25 (93 of 320); world_narration falls to 24 of 320. Song over at a median
  2:27. First line at 7.3 s. Scenes 12. Relation to episode 1 (N=320): same_format_new_case 132,
  continues_serial 93, new_cast_member_focus 63, expands_world 32. Endings: gag_button 94 and
  quiet_image 68 of 320.
- Examples: Puella Magi Madoka Magica ep 2 (a 49 s pick-up; song over at 2:19), Higurashi ep 2 (a
  94 s pick-up and a joke; 2:30), Made in Abyss ep 2 (a 36 s recap; 2:11), Mob Psycho 100 ep 3 (a
  40 s gag; 2:11), Mononoke ep 2 (a 73 s recap; 2:18).
- Counter-example: Zombie Land Saga ep 3 (a 216 s recap and set-up; song over at 5:02).
- Why it works: the viewer knows the world, so the episode gets to the new case faster.

## 4. Rules for our pilot

Each rule: the instruction; the evidence; where it applies in 101; what it changes today.

**R1. Give the cold open one job and about one minute: the storybook legend, nothing else.**
Run the crayon storybook for 45 to 75 s. Let its last page be the present: the banner freshly
painted GIGGLE, the old letter bleeding back. Show the Mayor only as a hand with a brush.
- Evidence: one job in 39 of 55 cold opens read (median 85 s); narrated legends run a median 56 s
  (n=23 episode 1 cards) and are the comps' top cold-open job (18 of 68).
- Where: cold open.
- Change: 1:40 becomes about 1:00. The Mayor is introduced at the welcome in Act One. The egg
  moves to Act One (R5).

**R2. Let the narrator speak by 0:05.**
- Evidence: in episode 1 with a cold open the first line comes at a median 8.9 s; 54 of 102 by 10 s.
- Where: cold open.
- Change: no wordless lead-in of more than a few seconds before the storybook voice.

**R3. End the cold open on one open thing, then cut straight to the title.**
The last image is the bleeding letter: a question with a small threat in it.
- Evidence: 20 of 55 cold opens read hand over a question or a threat, 21 a promise; mystery
  images hand over a question 5 of 5.
- Where: the last five seconds of the cold open.
- Change: today the egg in the bakery window ("for whoever's next") comes after the bleeding
  letter, a third and softer hook that steps on the first. One hook only.

**R4. Start the 98 s title song right after the cold open, between 0:45 and 1:45; keep it, do not withhold it.**
- Evidence: episode 1 songs end at a median 2:59 (2:07 to 3:51, n=87); 37 of the 43 long songs
  (95 s or more) follow a cold open and start at a median 1:45. Dropping the song is a dark-drama
  move (9 of 37 gore first episodes against 2 of 34 with no darkness).
- Where: title.
- Change: with R1 the song runs about 1:00 to 2:38, about 40 s earlier than today; those 40 s go
  to the story. (Today's 1:40 to 3:18 is also normal; the change comes from R1, not from the song.)

**R5. After the title, cut to Sunny's present and put the egg in Sunny's hands in the first scene (by about 4:00).**
- Evidence: after a narrated legend, 10 of 18 read episodes cut away to another time or place,
  usually the lead's ordinary present (Princess Tutu ep 1, Hell Teacher Nube ep 1, Sgt. Frog ep 1).
- Where: Act One, first scene.
- Change: the egg leaves the cold open and becomes Act One's first event, so Sunny holds
  something to protect or deliver from minute 3.

**R6. Write 14 to 16 scenes of 60 to 120 s; give Act One four of them.**
Act One: the arrival and the egg; one continuous walk through the fair with three residents who
matter (the Mayor's welcome inside it); nine o'clock in two short scenes.
- Evidence: episode 1 median 15 scenes (11 to 20, n=138), 86 s a scene (64 to 116); only 9 of 138
  average under 45 s a scene.
- Where: Act One and the whole episode.
- Change: about ten stall scenes of about 30 s become one walk of about two minutes. The other
  residents wait for later episodes (R14).

**R7. Put the midpoint at about 11:35, and make it a reveal that changes the problem.**
Let the priest's cures fail one by one in the fog section; the third failure shows that the cure
needs the name nobody will say. End the section there.
- Evidence: reveal is the most common episode 1 one-story midpoint (42 of 140; 27 of 68 comps).
  The middle of the story time falls at a median 12:25 in 24-minute files (n=68), and the 22 cards
  that time their turn put it at 11:35. In our 22:00 cut the middle of the time between the end of
  the title and the credits is about 11:35.
- Where: the fog, turning into the cure.
- Change: the "the cure needs a name" discovery moves from inside Act Three to the end of the fog
  section; the three cures become the escalation before it; Act Three becomes the hunt for the name.

**R8. Make Sunny's own act decide the climax. A calm rite is fine; a watching lead is not.**
Sunny chooses, at a cost, to do the one act that makes the cure possible in public (for example,
putting the name where the whole park must see it). The child may still read the name aloud.
- Evidence: the lead acts in 74 of 162 episode 1 climaxes; newcomer leads act in only 15 of 48 and
  watch in 18; rites are 5 of 68 comp first episodes and the lead acts in 1 of them (Ghost Stories ep 1).
- Where: the cure, at the climax.
- Change: from "holds the sheet up while a child reads" (helps, close to watching) to an act only
  Sunny does, by choice.

**R9. After the climax, play one ending beat, then the credits: the Mayor lights one firework and one answers from beyond the Wall.**
- Evidence: 80 of 88 cards read close on one beat; rite climaxes end on new_normal or ominous_hint
  (2 and 3 of 5); comps end new_normal 16, gag_button 15, ominous_hint 11 of 68.
- Where: the ending.
- Change: seven endings in a row become one. The tag before the credits goes; the thing going
  home is the last image of the climax, not a separate ending.

**R10. After the credits, one button of 25 s or less: the egg hatches, the pet says its one word, cut.**
- Evidence: a story scene after the ending song in 40 of 162 first episodes, most often a gag (22);
  a gag button runs a median 21 s (14 to 28.5, n=19).
- Where: the tag.
- Change: tag plus button become a single button. No next-episode preview (see section 5).

**R11. Let the one ending beat answer the cold open.**
The legend says the park once had one party; the ending gives one answer across the Wall.
- Evidence: 23 of 106 episode 1 cold-open cards list the cold open in a set-up and pay-off pair
  (text search of the cards); 9 of 55 cold opens I read are answered outright by the ending
  (Squid Girl ep 1, Is This a Zombie? ep 1, Beelzebub ep 1, Madoka Magica ep 1, The Promised Neverland ep 1).
- Where: the ending.
- Change: the firework answer already exists; make it the single closing beat and cut the endings
  that compete with it.

**R12. Talk about twice as much: aim for 14 lines a minute outside the songs; keep silences under 45 s except one held moment at the climax.**
- Evidence: episode 1 median 16.1 subtitle lines a minute (13.9 to 18.1); the lowest of 138 is 8.5;
  longest silence median 34.5 s, over 60 s in 2 of 138.
- Where: Act One, the fog, the cure.
- Change: from about 7 lines a minute up. Sunny never speaks, so residents talk to Sunny and to each
  other; the pet's word is not a line. Subtitle events and script lines are not the same unit: treat
  14 as a direction, not a quota.

**R13. Build 101 on this 22:00 skeleton (title song 1:38; credits assumed at 1:05).**

| Clock | Block | Scenes | What it does | Evidence |
|---|---|---|---|---|
| 0:00-1:00 | Cold open | 1 | Storybook legend. First word by 0:05. Last image: the old letter bleeding through fresh GIGGLE paint. | one job (39 of 55); legends median 56 s |
| 1:00-2:38 | Title song | - | 98 s | ep 1 song over at a median 2:59 |
| 2:38-4:00 | Arrival | 1 | The bus; the bakery; the egg handed to Sunny. | cut to the present (10 of 18 legends) |
| 4:00-6:00 | The Giggle | 1 | One walk; three residents who matter; the Mayor's welcome; the Wall in view. | 86 s a scene |
| 6:00-8:00 | Nine o'clock | 2 | No fireworks; the cause on screen; the knock; the fog. Inside the first third (ends 8:35). | first dark signal in the cold open or first third in 101 of 162 |
| 8:00-11:35 | The fog | 3 | The band leader possessed; "weather"; the priest's cures fail one, two, three. | escalation into the turn |
| 11:35 | Midpoint | - | Reveal: the cure needs the name nobody will say. | reveal 42 of 140 |
| 11:35-17:00 | The name | 4 | Who knows it; who refuses; a low point; Sunny finds the recipe tin. | - |
| 17:00-19:45 | Climax | 1 | Sunny's own act decides it; a child reads the name; the thing goes home. | lead acts 74 of 162 |
| 19:45-20:30 | Ending | 1 | One firework; one answer from beyond the Wall. | one beat (80 of 88) |
| 20:30-21:35 | Credits | - | 65 s | - |
| 21:35-22:00 | Button | 1 | The egg hatches; the pet's one word; cut. | gag button median 21 s |

Fifteen scenes; story time about 19:17, about 77 s a scene. The clock times after 8:00 come from our
own budget, not from counts: the corpus does not time climaxes.

**R14. Keep the residents the pilot drops for episodes 2 and 3, and plan those with a one-minute cold open and the title over by about 2:30.**
- Evidence: episodes 2-3 cold open median 60 s (n=197); song over at a median 2:27 (n=216);
  they relate to episode 1 as same_format_new_case 132, continues_serial 93,
  new_cast_member_focus 63 (of 320).
- Where: beyond the pilot; it is what lets the pilot cut the stall parade.
- Change: the pilot stops trying to introduce everyone; seven of the ten stall residents become
  later spotlights.

## 5. What does not transfer, and why

1. **The 24-minute clock.** The minute marks come from broadcast files of about 24 minutes (the
   ending song starts at a median 22:04 in episode 1, n=99; story time outside the songs is a
   median 21:08, n=139). Our whole episode is 22:00 with about 19:17 of story. Place beats by
   position (for example, halfway between the end of the title and the credits), not by the
   corpus minute.
2. **The next-episode preview.** 55 of 162 first episodes end with a preview and nothing else. It
   is a weekly-broadcast habit. A pilot that may stand alone should not promise an episode that
   does not exist yet. Use a story button (R10).
3. **Holding back the opening song.** 21 of 132 first episodes with a known song position drop the
   song or move it to the end, and the move rises with darkness (9 of 37 gore episodes). It is a
   shock device for grim dramas (Erased ep 1, Land of the Lustrous ep 1, Angel Beats! ep 1). Our
   register is comedy first, and the 1:38 song is the show's brand; withheld, nobody hears it.
4. **The fight climax.** fight_or_chase is the top episode 1 climax (61 of 162; 30 of 68 comps).
   Our climax is a cure by naming, a child is on screen, and our rules keep harm away from
   children and gore on adults and demons only. Take the rite-with-agency form instead
   (Ghost Stories ep 1, Natsume's Book of Friends ep 1).
5. **Very long cold opens.** Made in Abyss ep 1 (395 s), Mob Psycho 100 ep 1 (375 s) and In/Spectre
   ep 1 (811 s) spend a quarter of a 24-minute episode or more before the song. With about 19
   minutes of story we cannot.
6. **Segment and sketch shapes.** Their middle is just a break (41 of 68 segment and sketch cards).
   101 is one story; the stall walk must not play as a run of sketches.
7. **Dialogue density as a number.** Lines a minute were measured from English subtitles of
   Japanese episodes. A subtitle event is not a script line, and our lead never speaks. The rule
   (R12) is a direction, not a target to hit to the decimal.
8. **Recaps and cliffhanger pick-ups.** These are episode 2-3 jobs (recap 34, continues_cliffhanger
   25 of 320; none in episode 1).

## 6. Limits of this evidence

- **Song positions are inferred.** Opening and ending songs are read from long gaps in the
  dialogue (55 to 150 s near the start). A gap includes title cards and wordless seconds, so it
  runs a little longer than the song. No opening-song gap was found in 52 of 139 timed
  full-length episode 1 cards; the card's song position is unknown in 30 of 162.
- **Scene counts are estimates** made two ways: a rule on gaps of 4 s or more (median 14, n=230)
  and reading place and time changes (median 12, n=134). Use the range, not the exact number.
- **The midpoint's place on the clock is weak.** The 12:25 figure is the arithmetic middle of the
  story time, not a measured turn. Only 22 episode 1 cards give a time for the turn, and only 18 of
  162 midpoint texts mention the eyecatch.
- **Codes are one judgment per card.** The coder's "no cold open" (49 episode 1 cards) and the
  card's own field (52 absent) disagree slightly; 11 episode 1 cold opens are coded unknown.
- **Synopsis cards carry no timing.** 54 of 482 cards stand on synopses; 9 of my 88 read cards do.
  They count for structure codes, never for timing.
- **My reading tags are one reader's calls on card summaries,** not on the episodes. The card's
  "ending" field asks for the last beat, which pushes the closing-beat count toward one.
- **Climax timing is not measured anywhere,** so the clock times after 8:00 in R13 come from our
  own budget.
- **Sound is thin.** music_story_use is "none noted" in 119 of 162 episode 1 cards.
- **The corpus leans modern and dark among comps.** 17 episode 1 cards come from the 1990s and 17
  from the 2020s, 86 from the 2010s; older shows put the song first (10 of 17 in the 1990s), so the
  cold-open habit is a modern one. Comps lean toward horror and the supernatural.
- **Six episode 1 cards are short-form** (under 21 minutes) and are left out of timing.
