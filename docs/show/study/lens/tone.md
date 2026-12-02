# Tone lens: comedy engines and the move between cute and dark

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Study: anime structure study, episodes 1 to 3 of 162 series (482 cards). Lens: tone. Analyst notes and scripts: `lens/work_tone/`.
Every number about the corpus is a count I ran with Python on `codes.csv`, `stats.md`, `lens_tone.jsonl`, or my close-reading notes kept as data in `work_tone/reading_tally.py`. Bases are named in each table. Beat numbers of our own script (CO-5, 2-02, PC-1 ...) come from `docs/show/PILOT_BEATSHEET.md`.
"all cards" = 482; "episode 1" = 162; "comps" = the 68 series closest to our show (203 cards, 68 of them episode 1); "on subtitles" = 428 cards that stand on a subtitle file or transcript.

## 1. The question

What makes these episodes funny, how dark do they get, and how do they move from the light to the dark and back?
We want rules for "Mingle Night": where the first wrong detail goes, how the fair turns to fog, how to get back to a joke, how to pay off runner gags, and what must never be a joke.

## 2. What the numbers say

Table: comedy_engine. Each cell is n of N cards in that column (share). Multi-code: columns can add to more than 100%.

| code | all cards (N=482) | episode 1 (N=162) | comps (N=203) | comps ep 1 (N=68) |
|---|---|---|---|---|
| straight_man_and_fool | 162 (34%) | 58 (36%) | 70 (34%) | 28 (41%) |
| character_gap | 158 (33%) | 54 (33%) | 62 (31%) | 26 (38%) |
| slapstick_or_visual | 137 (28%) | 49 (30%) | 55 (27%) | 17 (25%) |
| deadpan_understatement | 97 (20%) | 40 (25%) | 39 (19%) | 14 (21%) |
| absurd_logic_played_straight | 80 (17%) | 28 (17%) | 34 (17%) | 13 (19%) |
| running_gag_callback | 75 (16%) | 20 (12%) | 27 (13%) | 5 (7%) |
| escalation_rule_of_three | 51 (11%) | 12 (7%) | 19 (9%) | 2 (3%) |
| awkwardness | 50 (10%) | 10 (6%) | 18 (9%) | 4 (6%) |
| parody_or_meta | 49 (10%) | 21 (13%) | 16 (8%) | 7 (10%) |
| none | 26 (5%) | 7 (4%) | 18 (9%) | 5 (7%) |
| wordplay | 18 (4%) | 6 (4%) | 7 (3%) | 2 (3%) |

Table: dark_level. Each cell is n of N cards in that column (share).

| code | all cards (N=482) | episode 1 (N=162) | on subtitles (N=428) | comps (N=203) | comps ep 1 (N=68) |
|---|---|---|---|---|---|
| none | 103 (21%) | 34 (21%) | 83 (19%) | 10 (5%) | 2 (3%) |
| hint | 139 (29%) | 32 (20%) | 127 (30%) | 70 (34%) | 18 (26%) |
| threat | 174 (36%) | 59 (36%) | 154 (36%) | 87 (43%) | 29 (43%) |
| death_or_gore | 66 (14%) | 37 (23%) | 64 (15%) | 36 (18%) | 19 (28%) |

Table: first_wrongness. Each cell is n of N cards in that column (share).

| code | all cards (N=482) | episode 1 (N=162) | comps ep 1 (N=68) | non-comps ep 1 (N=94) |
|---|---|---|---|---|
| cold_open | 62 (13%) | 38 (23%) | 24 (35%) | 14 (15%) |
| first_third | 210 (44%) | 63 (39%) | 33 (49%) | 30 (32%) |
| middle | 92 (19%) | 25 (15%) | 8 (12%) | 17 (18%) |
| last_third | 10 (2%) | 2 (1%) | 1 (1%) | 1 (1%) |
| final_minute | 3 (1%) | 0 (0%) | 0 (0%) | 0 (0%) |
| none | 105 (22%) | 34 (21%) | 2 (3%) | 32 (34%) |

Table: shift. Each cell is n of N cards in that column (share). Multi-code: columns can add to more than 100%.

| code | all cards (N=482) | episode 1 (N=162) | comps (N=203) | comps ep 1 (N=68) |
|---|---|---|---|---|
| none | 154 (32%) | 41 (25%) | 37 (18%) | 6 (9%) |
| gag_undercuts_dark | 129 (27%) | 49 (30%) | 53 (26%) | 22 (32%) |
| calm_reaction | 64 (13%) | 30 (19%) | 40 (20%) | 18 (26%) |
| slow_dread_build | 49 (10%) | 15 (9%) | 34 (17%) | 11 (16%) |
| dark_undercuts_gag | 49 (10%) | 15 (9%) | 27 (13%) | 7 (10%) |
| wrong_detail_in_cute_frame | 46 (10%) | 21 (13%) | 32 (16%) | 15 (22%) |
| mask_slip | 26 (5%) | 6 (4%) | 18 (9%) | 4 (6%) |
| music_change | 22 (5%) | 9 (6%) | 7 (3%) | 4 (6%) |
| sudden_violence | 19 (4%) | 9 (6%) | 6 (3%) | 1 (1%) |
| hard_cut_silence | 14 (3%) | 7 (4%) | 7 (3%) | 4 (6%) |

Cross-tab: shift (rows) by dark_level (columns). Base: all cards, N=482 cards. Cell: n cards, then share of the row.

| shift | n | none | hint | threat | death_or_gore |
|---|---|---|---|---|---|
| none | 154 | 96 (62%) | 39 (25%) | 16 (10%) | 3 (2%) |
| gag_undercuts_dark | 129 | 4 (3%) | 41 (32%) | 65 (50%) | 19 (15%) |
| calm_reaction | 64 | 0 (0%) | 21 (33%) | 22 (34%) | 21 (33%) |
| dark_undercuts_gag | 49 | 0 (0%) | 12 (24%) | 19 (39%) | 18 (37%) |
| slow_dread_build | 49 | 0 (0%) | 10 (20%) | 28 (57%) | 11 (22%) |
| wrong_detail_in_cute_frame | 46 | 2 (4%) | 16 (35%) | 20 (43%) | 8 (17%) |
| mask_slip | 26 | 0 (0%) | 5 (19%) | 17 (65%) | 4 (15%) |
| music_change | 22 | 1 (5%) | 8 (36%) | 11 (50%) | 2 (9%) |
| sudden_violence | 19 | 0 (0%) | 0 (0%) | 7 (37%) | 12 (63%) |
| hard_cut_silence | 14 | 0 (0%) | 1 (7%) | 10 (71%) | 3 (21%) |

Cross-tab: shift (rows) by ending_kind (columns). Base: all cards, N=482 cards. Cell: n cards, then share of the row.

| shift | n | cliffhanger | ominous_hint | new_normal | gag_button | quiet_image | vow_or_setting_out | other |
|---|---|---|---|---|---|---|---|---|
| none | 154 | 6 (4%) | 5 (3%) | 26 (17%) | 59 (38%) | 35 (23%) | 8 (5%) | 15 (10%) |
| gag_undercuts_dark | 129 | 12 (9%) | 4 (3%) | 30 (23%) | 57 (44%) | 10 (8%) | 11 (9%) | 5 (4%) |
| calm_reaction | 64 | 5 (8%) | 6 (9%) | 13 (20%) | 16 (25%) | 15 (23%) | 6 (9%) | 3 (5%) |
| dark_undercuts_gag | 49 | 10 (20%) | 7 (14%) | 6 (12%) | 5 (10%) | 12 (24%) | 4 (8%) | 5 (10%) |
| slow_dread_build | 49 | 10 (20%) | 9 (18%) | 7 (14%) | 4 (8%) | 13 (27%) | 5 (10%) | 1 (2%) |
| wrong_detail_in_cute_frame | 46 | 6 (13%) | 16 (35%) | 7 (15%) | 6 (13%) | 6 (13%) | 2 (4%) | 3 (7%) |
| mask_slip | 26 | 3 (12%) | 6 (23%) | 6 (23%) | 4 (15%) | 3 (12%) | 3 (12%) | 1 (4%) |
| music_change | 22 | 2 (9%) | 2 (9%) | 4 (18%) | 2 (9%) | 7 (32%) | 3 (14%) | 2 (9%) |
| sudden_violence | 19 | 5 (26%) | 2 (11%) | 3 (16%) | 3 (16%) | 4 (21%) | 1 (5%) | 1 (5%) |
| hard_cut_silence | 14 | 4 (29%) | 0 (0%) | 1 (7%) | 2 (14%) | 2 (14%) | 3 (21%) | 2 (14%) |

Cross-tab: dark_level (rows) by ending_kind (columns). Base: episode 1, N=162 cards. Cell: n cards, then share of the row.

| dark_level | n | cliffhanger | ominous_hint | new_normal | gag_button | quiet_image | vow_or_setting_out | other |
|---|---|---|---|---|---|---|---|---|
| none | 34 | 1 (3%) | 0 (0%) | 7 (21%) | 16 (47%) | 7 (21%) | 1 (3%) | 2 (6%) |
| hint | 32 | 2 (6%) | 3 (9%) | 9 (28%) | 8 (25%) | 5 (16%) | 2 (6%) | 3 (9%) |
| threat | 59 | 12 (20%) | 6 (10%) | 14 (24%) | 15 (25%) | 4 (7%) | 6 (10%) | 2 (3%) |
| death_or_gore | 37 | 4 (11%) | 5 (14%) | 4 (11%) | 6 (16%) | 8 (22%) | 8 (22%) | 2 (5%) |

Cross-tab: first_wrongness (rows) by dark_level (columns). Base: episode 1, N=162 cards. Cell: n cards, then share of the row.

| first_wrongness | n | none | hint | threat | death_or_gore |
|---|---|---|---|---|---|
| cold_open | 38 | 0 (0%) | 7 (18%) | 20 (53%) | 11 (29%) |
| first_third | 63 | 1 (2%) | 12 (19%) | 28 (44%) | 22 (35%) |
| middle | 25 | 0 (0%) | 11 (44%) | 11 (44%) | 3 (12%) |
| last_third | 2 | 0 (0%) | 1 (50%) | 0 (0%) | 1 (50%) |
| none | 34 | 33 (97%) | 1 (3%) | 0 (0%) | 0 (0%) |

Cross-tab: avant_job (rows) by first_wrongness (columns). Base: episode 1, N=162 cards. Cell: n cards, then share of the row.

| avant_job | n | cold_open | first_third | middle | last_third | final_minute | none |
|---|---|---|---|---|---|---|---|
| none | 49 | 0 (0%) | 30 (61%) | 6 (12%) | 0 (0%) | 0 (0%) | 13 (27%) |
| world_narration | 27 | 11 (41%) | 11 (41%) | 3 (11%) | 1 (4%) | 0 (0%) | 1 (4%) |
| everyday_intro | 22 | 3 (14%) | 5 (23%) | 8 (36%) | 0 (0%) | 0 (0%) | 6 (27%) |
| inciting_incident | 20 | 12 (60%) | 3 (15%) | 3 (15%) | 0 (0%) | 0 (0%) | 2 (10%) |
| unknown | 11 | 0 (0%) | 7 (64%) | 2 (18%) | 0 (0%) | 0 (0%) | 2 (18%) |
| gag_sketch | 9 | 3 (33%) | 1 (11%) | 1 (11%) | 0 (0%) | 0 (0%) | 4 (44%) |
| mystery_image | 7 | 5 (71%) | 2 (29%) | 0 (0%) | 0 (0%) | 0 (0%) | 0 (0%) |
| other | 7 | 1 (14%) | 2 (29%) | 1 (14%) | 0 (0%) | 0 (0%) | 3 (43%) |
| mood_or_scenery | 6 | 1 (17%) | 1 (17%) | 1 (17%) | 1 (17%) | 0 (0%) | 2 (33%) |
| flashforward | 4 | 2 (50%) | 1 (25%) | 0 (0%) | 0 (0%) | 0 (0%) | 1 (25%) |

Table: payoff_style. Each cell is n of N cards in that column (share). Multi-code: columns can add to more than 100%.

| code | all cards (N=482) | episode 1 (N=162) | comps (N=203) | comps ep 1 (N=68) |
|---|---|---|---|---|
| line_returns | 214 (44%) | 76 (47%) | 112 (55%) | 38 (56%) |
| object_returns | 206 (43%) | 74 (46%) | 95 (47%) | 35 (51%) |
| promise_kept_or_broken | 189 (39%) | 64 (40%) | 77 (38%) | 28 (41%) |
| skill_or_rule_used | 89 (18%) | 24 (15%) | 45 (22%) | 12 (18%) |
| running_gag_tops | 89 (18%) | 32 (20%) | 28 (14%) | 8 (12%) |
| visual_echo | 35 (7%) | 17 (10%) | 15 (7%) | 6 (9%) |
| none | 18 (4%) | 3 (2%) | 2 (1%) | 1 (1%) |

Setups paid off per episode. Base: all 482 cards (stats.md): median 3, quartiles 3 to 4, range 1 to 5. My count on the extract: episode 1 (N=162): 3 pairs on 79 cards, 4 pairs on 71, 5 pairs on 5, fewer than 3 on 7. Comps episode 1 (N=68): 3 pairs on 34, 4 pairs on 32, 2 pairs on 2. The card form allowed at most 5, so this is a floor, not a full count of every callback.

Comedy and danger in one episode. A card with a comedy engine (not "none") and dark_level threat or death_or_gore: 216 of 482 all cards; 90 of 162 episode 1 cards; 44 of 68 comps episode 1 cards. Among the 216, only 15 have shift "none": almost every episode that mixes jokes and danger names a technique for the move.

How the move is staged, by keyword. I searched the free-text "shift technique" field of each card for the device it names. These are rough keyword counts, not codes (script: `work_tone/kwcount.py`, output `kwcount_v2.txt`). Base: cards with a shift text; the main shift codes as columns.

| device named in the shift text | all (N=425) | comps (N=193) | gag_undercuts_dark (N=129) | calm_reaction (N=64) | wrong_detail_in_cute_frame (N=46) | slow_dread_build (N=49) | dark_undercuts_gag (N=49) |
|---|---|---|---|---|---|---|---|
| a cut | 110 (26%) | 53 (27%) | 32 (25%) | 23 (36%) | 14 (30%) | 14 (29%) | 16 (33%) |
| quiet or silence | 97 (23%) | 40 (21%) | 25 (19%) | 12 (19%) | 4 (9%) | 20 (41%) | 11 (22%) |
| music or sound changes | 58 (14%) | 25 (13%) | 11 (9%) | 6 (9%) | 7 (15%) | 7 (14%) | 4 (8%) |
| same voice or register kept | 42 (10%) | 27 (14%) | 7 (5%) | 20 (31%) | 6 (13%) | 4 (8%) | 6 (12%) |
| a face (stare, smile, eyes, glare) | 19 (4%) | 8 (4%) | 3 (2%) | 2 (3%) | 8 (17%) | 0 (0%) | 2 (4%) |
| food or a meal | 18 (4%) | 10 (5%) | 10 (8%) | 5 (8%) | 2 (4%) | 4 (8%) | 0 (0%) |
| off-screen, heard or told | 10 (2%) | 7 (4%) | 2 (2%) | 4 (6%) | 2 (4%) | 3 (6%) | 2 (4%) |

Measured timing that bears on tone (stats.md, base: cards with subtitle timing):

| measure | n | median | quartiles | min to max |
|---|---|---|---|---|
| dialogue lines per minute | 427 | 16.6 | 14.3 to 18.4 | 7.9 to 36.0 |
| lines per minute, comedy / slice of life family | 350 | 16.8 | 14.7 to 18.9 | |
| lines per minute, horror / dark / thriller family | 137 | 15.9 | 13.8 to 17.1 | |
| longest silence outside the songs (s) | 427 | 29.4 | 20.8 to 41.5 | 6.5 to 115.7 |
| longest silence, horror family / comedy family (s) | 137 / 350 | 30.8 / 28.0 | | |
| seconds per scene (estimate) | 427 | 96.7 | 70.2 to 129.1 | |
| cold open length, episode 1 (s) | 98 | 100 | 55 to 143.5 | |

Episode 1 cards with a scene after the ending credits: 101 of 162 (stats.md). Our present script runs at about 7 lines a minute: lower than every one of the 427 measured episodes (lowest 7.9).

My close reading, as counts (script: `work_tone/reading_tally.py`, which holds each judgment as data). I read 82 cards closely: 62 of the 68 comps episode 1 cards, then 20 other episode 1 cards spread over genres and decades (1980s 1, 1990s 8, 2000s 19, 2010s 43, 2020s 11 across all 82). 7 of the 82 stand on synopses. I also checked single runners in three episode 2 cards (Hell Teacher Nube e2, Soul Eater e2, Cromartie High School e2).

| reading question | cards | result |
|---|---|---|
| wrong signals before the first on-screen danger | 15 | 2 to 6, median 3; the first on-screen danger sits at the midpoint or later in 13 of 15 |
| running gags with a return (verified in the full card) | 19 gags in 18 cards | 2 appearances in 10, 3 in 6, 4 in 3; last appearance at the climax, final scene or tag in 15 of 19; first appearance in the cold open or first scene in 11 of 19; the last one is changed in 17 of 19 |
| a child or cute creature near danger | 16 (+3 counter-examples) | the harm lands on a proxy (an adult, a partner creature) in 5; told or off-screen in 5; the child wins in 4; the child's comic point of view in 3; the scare released by a gag in the same scene in 2; plain silence in 1 |
| one serious beat in a comic episode | 12 | held with no joke right after in 3; the others come back through a gag, a meal or a warm image |
| failed tries before the working fix | 8 | 1 try in 2, 2 tries in 3, 3 tries in 3 |

## 3. Patterns

### P1. Pilots are funny through a double act and a gap, not through runners
* COUNTED. Comps episode 1 (N=68): straight man and fool 28 (41%), character gap 26 (38%), slapstick 17 (25%), deadpan 14 (21%), absurd logic 13 (19%). Running gag callback only 5 (7%) and rule of three only 2 (3%). All episode 1 cards: running gag callback 20 of 162 (12%); episodes 2-3: 55 of 320 (17%).
* Examples: Squid Girl e1 (a would-be conqueror deflated by a straight reply), The Devil Is a Part-Timer! e1 (an overlord as a polite clerk), Natsume's Book of Friends e1 (a fearsome demon who is a plump cat), Welcome to Demon School! Iruma-kun e1, Beelzebub e1 (a tough boy with a baby on his head).
* Counter-examples: Nichijou e1 and Pop Team Epic e1 run on repeats and loops (both non-comps, both nearly without danger).
* Why it works: a gap is funny the first time you see it. A runner needs a first time before it can pay.

### P2. The comps go dark in episode 1, and they say so early
* COUNTED. Dark level threat or death: 48 of 68 comps episode 1 (71%) against 96 of 162 of all episode 1 (59%). Death or gore: 37 of 162 episode 1 (23%) but only 29 of 320 episodes 2-3 (9%). The first wrong signal is in the cold open or the first third in 57 of 68 comps episode 1 (84%), against 101 of 162 episode 1 (62%) and 44 of 94 non-comps episode 1 (47%). Only 2 of 68 comps episode 1 have no wrong signal at all.
* With a world-narration cold open (our storybook), 11 of 27 episode 1 cards put the first wrong signal in the cold open and 11 more in the first third.
* Examples: Shiki e1 (a night search before the summer chatter), Another e1 (a narrated legend of a dead girl), Princess Tutu e1 (a storybook raven), Puella Magi Madoka Magica e1 (a dream of a ruined city), Shadows House e1.
* Counter-examples: Gabriel DropOut e1 and Tamagotchi! e1 (no dark level at all; both cute shows that never threaten).
* Why it works: the first episode sells the mix. If the dark arrives late, the audience feels tricked, not promised.

### P3. Comedy and danger almost always come with a named move between them
* COUNTED. A comedy engine plus threat or death: 216 of 482 cards; 90 of 162 episode 1; 44 of 68 comps episode 1. Of the 216, only 15 have no shift technique.
* The most used moves, comps episode 1 (N=68): a gag right after the dark 22 (32%), the town stays calm 18 (26%), a wrong detail in a cute frame 15 (22%), slow dread 11 (16%), a joke that turns real 7 (10%). All cards (N=482): 129 (27%), 64 (13%), 46 (10%), 49 (10%), 49 (10%). The calm reaction and the wrong detail are used about twice as often in the comps' first episodes as in the whole corpus.
* Examples: Dorohedoro e1 (a cheerful line right after a brutal beat), Kemono Friends e1, Magical Girl Raising Project e1, Puella Magi Madoka Magica e1.
* Counter-example: Mononoke e1 (coded death or gore, with no comedy engine and no named move; its paper-textured look and its silences carry the tone).
* Why it works: the move tells the audience how to feel. Without it, a gag next to a death reads as a mistake.

### P4. Each move goes with its own darkness and its own ending
* COUNTED (all cards). A gag right after the dark: half sit at threat (65 of 129) and 57 of 129 end on a last joke. A wrong detail in a cute frame: 16 of 46 end on an ominous hint, against 41 of 482 overall. A joke that turns real: only 5 of 49 end on a last joke; 10 end on a cliffhanger and 12 on a quiet image. Slow dread: 4 of 49 end on a joke. Sudden violence: 12 of 19 reach death or gore. The calm reaction spreads evenly over hint, threat and death (21, 22, 21 of 64).
* Episode 1 by dark level: no dark ends on a joke in 16 of 34; threat ends on a cliffhanger in 12 of 59; death or gore ends on a quiet image or a vow in 16 of 37 and on a joke in only 6.
* Examples: Kemono Friends e1 (gag move, gag ending), Shadows House e1 and Princess Tutu e1 (wrong detail, ominous ending), Erased e1 (joke turns real, cliffhanger).
* Counter-example: Dorohedoro e1 uses the gag move at death-or-gore level and still ends on an ominous hint.
* Why it works: the ending keeps the promise the move made. Our method (a cute picture with something wrong in it) promises an ending with one thing still wrong.

### P5. How the main moves are staged
READING (27 of the 82 cards, named below), with the keyword counts above as a check.

**A gag right after the dark.** The joke comes in the next shot, from a reaction.

| episode | just before | what changes | back to comedy |
|---|---|---|---|
| Squid Girl e1 | a grave vow to invade, said gravely in the cold open | a flat reaction shot | at once: the vow becomes the set-up |
| Zombie Land Saga e1 | the lead's death and a house of corpses, played straight, with a long wordless stretch | the next cut puts the same horror in a goofy pose (a falling head) | at once |
| Mob Psycho 100 e1 | a briefing on a tunnel with a mass-death past | the ghosts are victims of a banana peel; the real spirit is met in a near-silent stretch | straight to banter at a bus stop and a ramen counter |
| Kemono Friends e1 | a lazy sunny walk | a scream heard off-screen | a character gag in the same minute; the scare never outlasts the scene |
| Natsume's Book of Friends e1 | a spirit threatens a cruel punishment | a plain flashback of not being believed | a food joke, then a gift of buns at the end |

**The town stays calm.** The voice does not change; the content does. There is no way back because the calm is the joke. Keyword check: 20 of 64 calm-reaction texts name a kept voice or register, against 42 of 425 overall.

| episode | just before | what changes | back to comedy |
|---|---|---|---|
| Magical Girl Raising Project e1 | a mascot's sweet welcome | the same cute voice announces a cull, after the credits | no: the unchanged tone is the chill |
| Odd Taxi e1 | a comic radio bit in the cab | the same radio voice reads missing-girl news | the cab banter goes on, flat |
| Humanity Has Declined e1 | fairies and free sweets | a skinned chicken in the grass, then a cheerful bread robot that bleeds | the flat narration is itself the joke |
| Death Parade e1 | a polite game-show host | the game gets crueller; the host stays polite | no |
| Miss Kobayashi's Dragon Maid e1 | breakfast | one cold, polite line about curses | the next shot is housework |

**A wrong detail in a cute frame.** The detail is often a face. Keyword check: 8 of 46 wrong-detail texts name a face, against 19 of 425 overall. The show usually does not go back to comedy at once: the detail is left in the picture.

| episode | just before | what changes | back to comedy |
|---|---|---|---|
| Summer Time Rendering e1 | long, relaxed summer scenes with jokes | one image: a girl staring at her own house at night; the eyecatch cuts on it | no; the dread carries on |
| Shadows House e1 (synopsis) | a bright day of cleaning, bread and cards | a hostile glare from a window, held to the last shot | no; the episode ends on it |
| Another e1 | a warm, sunlit first day | a classmate's flinch, a quick change of subject | the cheer goes on, cold underneath |
| Princess Tutu e1 | a cute gag beat | a cold narrator line or a lonely close-up of the prince's eyes | the next school gag |
| Wonder Egg Priority e1 | pastel mascots and a class poll | the cheer itself becomes the threat | no |

**Slow dread and the hard cut.** The sound drops before the picture turns. Keyword check: 20 of 49 slow-dread texts name quiet or silence, against 97 of 425 overall.

| episode | just before | what changes | back to comedy |
|---|---|---|---|
| Puella Magi Madoka Magica e1 | sunlit family breakfast comedy | a quiet walk in an empty corridor, then a hard cut into a maze in another art style | no; cliffhanger |
| Mieruko-chan e1 | loud friend chatter | a hard cut to near-silent sound; the camera shows the creature before the heroine does | her deadpan inner voice and small gags |
| Beastars e1 | light bickering | a hard cut to dim, silent night; the longest quiet of the episode sits at the first night walk | no |
| Cardcaptor Sakura e1 | sibling teasing | a stretch of about 45 s with few lines in the library | the voice is a snoring toy: a gag |
| Higurashi e1 | twenty minutes of friendly comedy | a slow scene at a junkyard and a cold account of an old murder | no; the old laughs read backwards |

**A joke turns real.**

| episode | just before | what changes | back to comedy |
|---|---|---|---|
| Erased e1 | ten minutes of warm family jokes | the dark news arrives on a TV in the same room | no |
| Toilet-Bound Hanako-kun e1 (synopsis) | a comedy of failed love tips | the comic want itself causes the curse | yes, as a new normal |
| Chainsaw Man e1 | a sweet small dream, given room | the villain mocks the same dream | the dream comes back as the last offer |
| Pokemon e1 | funny lab scenes | the partner creature takes the hit and the jokes stop | a wonder image, not a joke |

**A friendly face turns (mask slip, 26 of 482; 17 of the 26 at threat).** Sailor Moon e1: a friend's mother at a bright shop sale is the monster. Hell Teacher Nube e1: the music and the teacher's face change while he stays the same comic man. Ghost Stories e1: a parade of joke ghosts, then the door shuts and one ghost speaks as a person. This is our possessed band leader.

Counter-example to all of the above: Dorohedoro e1 changes no music at all; a casual line simply follows a brutal beat.

Why it works: the audience reads the turn from what changes in the sound and in a face before the story says anything.

### P6. The first scare is earned by a few small wrong things
* READING, 15 cards: 2 to 6 wrong signals before the first on-screen danger, median 3. The first on-screen danger sits at the midpoint or later in 13 of 15.
* The signals rise in kind: a picture, then a sound or a word, then an absence or a warning. Examples: The Promised Neverland e1 (a forbidden gate, a daily test, a fence that makes no sense, a farewell; the danger just after the middle), Princess Tutu e1 (a storybook raven, a cold guardian, a teacher who is a cat, a listener in the dark; the attack in the second half), Madoka e1 (a dream, a stare, a stranger who knows the way, a warning; the maze in the second half), From the New World e1 (six signals; a vanishing at the end).
* Counter-examples: Wonder Egg Priority e1 shows its danger in the first half; School-Live! e1 never shows it in episode 1.
* Why it works: each small wrong thing is a question. The scare answers the questions, so it feels earned and not random.

### P7. A small comic want can open the door to the dark
* READING, 5 cards: Toilet-Bound Hanako-kun e1 (a love charm), The Promised Neverland e1 (a forgotten toy taken back), Princess Tutu e1 (a wish said aloud at night and overheard), Ghost Stories e1 (a cat slips into the forbidden building), Cardcaptor Sakura e1 (a book opened out of curiosity).
* COUNTED context: a joke that turns real, 49 of 482 cards.
* Counter-examples: in Shiki e1 and Erased e1 the dark comes from outside (a night search, a news report), with no comic cause.
* Why it works: the audience shares the blame. The dark is not weather; somebody did a small thing.

### P8. Coming back to a joke after a scare: same scene, a reaction or the same horror in a silly pose
* COUNTED: a gag right after the dark is the most used move (129 of 482; 22 of 68 comps episode 1).
* READING: Zombie Land Saga e1, Squid Girl e1, Kemono Friends e1, Mob Psycho 100 e1, Dropkick on My Devil! e1 (the same horror redrawn as slapstick, a flat reaction, or a character gag within the same scene).
* Counter-examples: Made in Abyss e1 (no joke after a dangerous moment), Is This a Zombie? e1 (cartoon gore always gets a gag, but one thread, the killer in the news, never does).
* Why it works: the laugh lets the audience breathe out. Using the same horror for the joke keeps the threat alive.

### P9. Keeping a child or a cute creature safe while something dreadful happens near them
* READING, 16 cards (no code covers this).
  * The harm lands on a proxy: an adult or a partner creature takes the hit (Pokemon e1, Digimon Adventure e1, Princess Tutu e1, Hell Teacher Nube e1, Hinamatsuri e1). 5 of 16.
  * The harm is told or off-screen (Kemono Friends e1, Erased e1, Yo-kai Watch e1, Mob Psycho 100 e1, Higurashi e1). 5 of 16.
  * The child wins: the child's own flaw or fear becomes the winning move (Ghost Stories e1, Cardcaptor Sakura e1, Sailor Moon e1, Dragon Ball e1). 4 of 16.
  * The child's comic point of view filters the danger (Spy x Family e1, Dragon Ball e1, Hinamatsuri e1). 3 of 16.
* Counter-examples: The Promised Neverland e1 shows a dead child; Made in Abyss e1 shows a hurt body in a children's story; Wonder Egg Priority e1 sends a young teen into attacks.
* Why it works: the audience can enjoy the dread only if it trusts the show with the small ones.

### P10. Comedies earn one serious beat by dropping the volume, not by changing the character
* READING, 12 cards. The beat is one line or one short scene. It comes when the room empties or the music stops. A comic character says it plainly. Then the show comes back through a gag, a meal or a warm image; 3 of 12 hold it with no joke right after.
* Examples: Gintama e1 (a sad story is cut off by gags, then told in full in a quiet bar), Haibane Renmei e1 (the group leaves, the room goes quiet, the dark idea is said in the quiet after the last laugh), Land of the Lustrous e1 (one flat line states a permanent loss, and the scene is allowed to sit), Dusk Maiden of Amnesia e1 (one quiet exchange in a lift between two gags), Cowboy Bebop e1 (a death sits between two plain meals), Usagi Drop e1 (a child asks about death; the comedy stops for silence; feeding her is the way back).
* Counter-example: Bocchi the Rock! e1 cuts away from every sincere beat with a panic image before it can land.
* Why it works: the audience has been laughing at these people, so one plain line from them carries weight a drama would have to build.

### P11. A running gag pays in 2 to 4 appearances, and the last one is changed
* READING, 19 runners in 18 cards (each checked in the full card): 2 appearances in 10, 3 in 6, 4 in 3. The first is in the cold open or the first scene in 11 of 19. The last is at the climax, the final scene or the tag in 15 of 19. The last one is changed (a new meaning, a reversal, a use) in 17 of 19.
* Two shapes: a bookend (twice: once early, once at the end; Squid Girl e1, Summer Time Rendering e1, Kemono Friends e1, Spy x Family e1, Cowboy Bebop e1) and a ladder (three or four, about one per act, the last one turned: Mob Psycho 100 e1's rising counter, Sailor Moon e1's crying that becomes the weapon, Chainsaw Man e1's debt that ends at nothing, Soul Eater e2's rules recited three times and then played straight).
* Spacing: only one card has timestamps. Welcome to the N.H.K. e1 plays its song-through-the-wall gag three times, at about 3:38, 7:04 and 11 minutes, unchanged, and pays it in later episodes.
* COUNTED context: a running gag that tops is the pay-off style of 89 of 482 cards and 8 of 68 comps episode 1; of the 89, 29 also code the runner engine and 26 the rule of three.
* Counter-example: Nichijou e1 fires three hits and the answering fourth inside one scene.
* Why it works: the audience learns the pattern on the second appearance and waits for it; the change on the last appearance rewards the wait.

### P12. Failures before the fix: one to three, and the fix was planted early
* READING, 8 cards: 1 failed try in 2, 2 in 3, 3 in 3. Kemono Friends e1 (fails a tree, a sprint and a quiz, then her bag holds the answer), Mob Psycho 100 e1 (salt fails twice, then the boy), Mieruko-chan e1 (salt and beads fail), Hell Teacher Nube e1 (a fake-looking exorcism fails, the real one wins), Is This a Zombie? e1 (a chant fails, then works).
* COUNTED context: the rule of three is mostly a light-episode engine: 20 of 51 such cards have no dark at all, and only 2 of 68 comps episode 1 use it. Pay-offs from early plants are common: an object returns in 206 of 482, a rule or skill is used in 89 of 482.
* Why it works: each failure teaches the rule, so the fix feels fair.

### P13. Pay-offs: lines and objects come back, about three per episode
* COUNTED: line returns 214 of 482 (44%), 38 of 68 comps episode 1 (56%); object returns 206 of 482 (43%), 35 of 68 (51%); a promise or fear comes true 189 of 482 (39%). Setups paid off per card: median 3 (stats.md, 482 cards); 150 of 162 episode 1 cards list 3 or 4 pairs (a floor: the card form stopped at 5).
* Examples: Chainsaw Man e1 (a small dream comes back as the last offer), Kemono Friends e1 (a plea comes back as a joke), Natsume's Book of Friends e1 (a bun shop comes back as a gesture), Higurashi e1 (a stuck doll is the last image).
* Counter-example: Kirby: Right Back at Ya! e1 (synopsis) lists only two pairs.
* Why it works: a return lets the audience feel clever, and it tells them the show was planned.

## 4. Rules for our pilot

Times are for the present 22:00 layout: cold open 0:00 to 1:40, title to 3:18, Act One to 8:38, Act Two to 12:53, Act Three to 17:08, Act Four to 21:03, then the tag, the credits and the button. The runner beats named below are from `docs/show/PILOT_BEATSHEET.md` (Appendices C and D).

1. **Put the first wrong detail in the cold open, inside the cute picture, and do not explain it.** Evidence: 24 of 68 comps episode 1 put the first wrong signal in the cold open and 57 of 68 by the end of the first third; with a storybook-style cold open, 11 of 27 episode 1 cards put it there. Where: cold open. Change: keep the letter that bleeds back; no line of dialogue comments on it.

2. **Between the cold open and the first scare, plant three more wrong details in Act One, no more, in rising order: a picture, a sound, an absence.** Evidence: 2 to 6 wrong signals, median 3, before the first on-screen danger (15 cards read). Where: Act One. Change: today about seven things feel wrong before the possession (the letter, the egg's sign, the fallen "1", the late giggle, no fireworks, the knock, the fog). Keep the letter, then the giggle, then the missing fireworks, then the knock as the steps; let the fallen "1" play as a plain joke until the credits. Order the stalls by how wrong their detail is, so the stalls can no longer play in any order.

3. **Let something the fair does for a laugh open the door to the fog.** Evidence: a small comic want causes the dark turn in 5 cards read (Toilet-Bound Hanako-kun e1, The Promised Neverland e1, Princess Tutu e1, Ghost Stories e1, Cardcaptor Sakura e1). Where: Act One, before nine o'clock. Change: fixes "nothing in the present causes the fog": the knock should answer a gag we saw (for example a stall game or the Mayor's repainting that says the forbidden word), not arrive on a timer.

4. **Write the fair at 15 to 17 lines a minute, as set-up and reaction pairs.** Evidence: the median is 16.6 lines a minute over 427 measured episodes and the lowest is 7.9; straight man and fool (28 of 68) and the character gap (26 of 68) are the top engines of the comps' first episodes. Where: Act One. Change: today about 7 lines a minute, below every measured episode. Residents talk across Sunny; Sunny's look and the pet's beep are the plain reactions. The fog's silence only reads as a turn if the fair was busy.

5. **Stage the turn from fair to fog as: full fair, then the music stops, then the episode's longest quiet (20 to 40 s, almost no lines), then one sound (the knock), and show the fog to the audience before any resident notices it.** Evidence: 20 of 49 slow-dread texts name quiet or silence; the longest silence outside the songs has a median of 29.4 s (quartiles 20.8 to 41.5, 427 episodes); read in Madoka e1, Mieruko-chan e1, Beastars e1, Mob Psycho 100 e1, Cardcaptor Sakura e1. Where: the end of Act One, at nine o'clock. Change: make the missing fireworks the hush and put the knock inside it; nothing else in the episode may be quieter for longer.

6. **After the turn, keep the town's voice exactly as bright as before: the Mayor calls the fog weather in the voice that sold the fair.** Evidence: the calm reaction is used by 18 of 68 comps episode 1 against 64 of 482 cards overall, and works at every dark level (21, 22, 21 of 64); 20 of 64 calm-reaction texts name a kept voice. Where: the fog, Act Two. Change: only the score may change under the town; no resident changes register until Act Four.

7. **Play the possession as a friendly face that turns, and come back to a joke inside the same scene, by putting the horror itself in the silly frame.** Evidence: a gag right after the dark is the most used move (129 of 482; 22 of 68 comps episode 1), and 57 of those 129 end on a joke; Sailor Moon e1 and Zombie Land Saga e1 show the two halves. Where: the fog, the first rating. Change: the first rating comes within a few seconds of the reveal; no scare outlasts its scene.

8. **Time the three failed cures to shrink: about 60 s, 40 s, 20 s (each under the first-quartile scene of 70 s), each funny, and the third one costs something real.** Evidence: 1 to 3 failed tries before the fix in 8 cards read; scenes run a median 96.7 s (quartiles 70.2 to 129.1); when a joke turns real, only 5 of 49 episodes end on a joke. Where: the cure, Act Three. Change: the third cure's failure should hurt an adult or a demon (never the child or the pet) and stop the laughing, so the name reads as the only way left.

9. **Plant the recipe tin in Act One, in plain sight, before the cures need it.** Evidence: an object returns in 206 of 482 cards and a rule or skill is used to win in 89; Kemono Friends e1 and Hell Teacher Nube e1 win with things shown early. Where: Act One (the bakery) and the cure. Change: the tin is new in Act Three today; show it at the bakery where the egg waits.

10. **Allow one serious beat only, the name nobody will say. A comic character says it plainly, in a drop of volume; hold it; come back through a small warm act, not a punchline.** Evidence: 12 cards read; the beat is one line or one short scene in each; 3 of 12 hold it with no joke right after and the rest come back through a gag, a meal or a warm image. Where: the end of the cure and Act Four. Change: of the seven endings, only this beat is sincere; the way back can be food from the baker or the pet's beep.

11. **Whenever Pip or the pet is near danger, send the harm to an adult, a demon or an object; let danger to a child be heard or told, never shown; and let the child win.** Evidence: 16 cards read (a proxy takes the hit in 5, told or off-screen in 5, the child wins in 4); counter-examples The Promised Neverland e1 and Made in Abyss e1 do what we may not. Where: the stampede, the lost "1", Act Four. Change: the gate eats the "1", never near Pip; in Act Four Sunny holds the sheet and Pip reads the name, so the lead acts and the child wins.

12. **Use the ratings at most four separate times: the rule-of-three cluster (counts as one), one in the middle, the on-time topper at the climax, and the button after the credits.** Evidence: runners appear 2 to 4 times (19 read: 10 twice, 6 three times, 3 four times); the last is at the climax, final scene or tag in 15 of 19 and changed in 17 of 19. Where: the fog, the climax, the button. Change: Appendix C has six separate appearances (2-02, 2-04, 2-06, 2-07, 4-03, PC-1), four of them in the beats numbered 2-xx; merge 2-06 and 2-07, keep 4-03 as the topper. The ratings never rate a child or a child's act.

13. **Play the late giggle three times, about one per act and a few minutes apart, unchanged; let the third one land in a silence so it chills instead of laughs.** Evidence: the one timed runner in the corpus (Welcome to the N.H.K. e1) plays a sound gag three times, about 3.5 minutes apart, unchanged, and pays it later in the series. Where: Act One, the fog, the ending. Change: today it sits at CO-5, 1-03 and 1-08, all before the fog; move the third into the fog's quiet or after the answering firework. Do not pay it off in the pilot.

14. **Keep the lost "1" at three or four appearances: the sign in the first scene, Pip's lantern in the middle, the crunch after the credits.** Evidence: first appearances are in the cold open or first scene in 11 of 19 runners; last ones are at the climax, final scene or tag in 15 of 19. Where: Act One, the fog, the button. Change: today 1-02, 1-10, 2-03 and PC-1 fit the shape; keep Pip out of the post-credits scene.

15. **End the story on one ominous image, then one tag and one button.** Evidence: when the move is a wrong detail in a cute frame, 16 of 46 episodes end on an ominous hint, against 41 of 482 overall; 101 of 162 episode 1 cards have a scene after the credits. Where: the ending, the tag. Change: cut the seven endings to four beats: the thing goes home, the Mayor's one firework, the answer from beyond the Wall (the last story beat), then the tag; the button stays after the credits.

**Never played as a joke:** harm to a child or the pet; Pip's fear; the child reading the name; anything near self-harm; the loss behind the name. The ratings and the late giggle stay away from all of these.

## 5. What does not transfer, and why

1. **Harm shown on a child.** The Promised Neverland e1 shows a dead child, Made in Abyss e1 a hurt body in a children's adventure, and Higurashi e1 builds its dread around a murder told to a young cast. Our hard rule: never show harm to a child; a cute filter whenever a child is on screen.
2. **Self-harm or suicide as a gag.** Sayonara Zetsubou Sensei e1 opens on a suicide attempt played as farce; Chainsaw Man e1 mentions a suicide in passing. Our rule: self-harm only with care, never a joke or a mechanic. (Wonder Egg Priority e1 treats a friend's suicide with care; even that is a serious subject we do not need for a comedy pilot.)
3. **Lecherous or sexual comedy engines.** Soul Eater e1 (nosebleeds and lust), Panty and Stocking e1 (crude talk), Hell Teacher Nube e1 (a teacher who chases every woman), Ghost Stories e1 (a pervy boy). Our register has nothing sexual, and many of these gags sit near minors.
4. **Talk-driven runners and inner monologue.** Chainsaw Man e1's recited debt, Bocchi the Rock! e1's inner narration, Welcome to the N.H.K. e1's paranoid monologue. Our lead never speaks and the pet only beeps, so our runners must be pictures or sounds carried by others (the giggle, the "1", the ratings).
5. **Regeneration as a safety net for gore.** Dropkick on My Devil! e1, Angel Beats! e1, Is This a Zombie? e1 and Zombie Land Saga e1 make gore free because bodies heal. This transfers only for adults and demons, never for a child or the pet.
6. **The withheld turn.** School-Live! e1 keeps its dark truth for episode 2, and Magical Girl Raising Project e1 drops its threat after the credits. Our pilot must turn and resolve its fog inside 22 minutes; we can keep one unexplained hint (the answering firework), not the main turn.

## 6. Limits of this evidence

* Cards are summaries of subtitle files, not the video. Pictures without words (a stare, a wrong detail, a held shot) are under-recorded, so "a wrong detail in a cute frame" is probably undercounted.
* 54 of 482 cards stand on synopses; 9 of the 68 comps episode 1 cards do. They support codes, not timing. 7 of my 82 close reads are synopsis cards.
* Sound notes are sparse. Only one runner (Welcome to the N.H.K. e1) has timestamps; every spacing claim rests on it or on beat positions (cold open, first third, middle, climax), not seconds.
* The keyword table is a rough text search on a free-text field; treat its counts as a check, not as codes.
* The reading counts come from cards chosen on purpose (comps first), not a random sample, and from one reader.
* Multi-code dimensions take up to two codes, so their columns add past 100%.
* Episodes 1 to 3 only: runners and plants that pay later in a season are invisible here.
* The setups-and-payoffs field stopped at 5 pairs, so the pay-off count is a floor.
* No code covers child safety or the serious beat; those patterns rest on reading only.
* The "closest comps" list is the study's judgment. The comps lean darker than the corpus (no dark level in 2 of 68 comps episode 1 against 34 of 162 of all episode 1), so they show what our genre does, not what all anime does.
