# Engine lens: from episode 1 to episode 3, the engine that repeats

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Analyst report for the pilot rewrite of "BOREagotchi TIME! in HELLVILE PARK...", episode 101 "Mingle Night".
Counts were run with Python on `digest/codes.csv`, the shard cards and `digest/lens_engine.jsonl`
(scripts and output in `lens/work_engine/`: `ecount.py` and `ecount_out.txt`, `enotes.py`, `enotes2.py`).
My reading notes, one line per series: `lens/work_engine/engine_notes.tsv` and `hook1.tsv`.

## 1. The question

What does a first episode promise that episodes 2 and 3 then deliver every week, and what does a first episode do that later episodes do not?
From that: what must our pilot show once and completely, what must it hold back, and how must it end so that the viewer already knows what episode 102 is?

## 2. What the numbers say

Bases: 162 series; 162 episode 1 cards, 161 episode 2 cards, 159 episode 3 cards (159 series have all three).
68 series are "closest comps" (67 with all three). Of 482 cards, 427 stand on subtitles, 54 on synopses, 1 on a transcript.
Episode 1 cards: 143 on subtitles, 19 on synopses.

### 2.1 How episodes 2 and 3 relate to episode 1 (relation_to_ep1)

Base: episode 2 and 3 cards.

| code | all eps 2-3 (N=320) | ep 2 (161) | ep 3 (159) | subtitle cards (284) | comps eps 2-3 (135) |
|---|---|---|---|---|---|
| same_format_new_case | 132 (41%) | 64 | 68 | 114 | 52 (39%) |
| continues_serial | 93 (29%) | 52 | 41 | 88 | 41 (30%) |
| new_cast_member_focus | 63 (20%) | 29 | 34 | 57 | 22 (16%) |
| expands_world | 32 (10%) | 16 | 16 | 25 | 20 (15%) |

By series family (exclusive groups made from each series' genre tags with the digest's own patterns; base: eps 2-3 cards of that family). Our show belongs to "dark + comedy".

| code | comedy / everyday (103) | comedy + action, no dark tag (96) | dark + comedy (79) | dark, no comedy tag (32) | action only (10) |
|---|---|---|---|---|---|
| same_format_new_case | 59 (57%) | 41 (43%) | 22 (28%) | 8 (25%) | 2 |
| continues_serial | 10 (10%) | 24 (25%) | 39 (49%) | 13 (41%) | 7 |
| new_cast_member_focus | 26 (25%) | 22 (23%) | 9 (11%) | 5 (16%) | 1 |
| expands_world | 8 (8%) | 9 (9%) | 9 (11%) | 6 (19%) | 0 |

Series by the pair of codes on episodes 2 and 3 (base: 159 series with all three; comps 67).

| pattern of eps 2 and 3 | all | comps |
|---|---|---|
| same format both times | 47 | 17 |
| same format + one new-cast or new-world episode | 30 | 14 |
| serial both times | 32 | 15 |
| serial + one new-cast or new-world episode | 23 | 8 |
| new cast or new world both times | 21 | 10 |
| one format, one serial | 6 | 3 |

How episode 1 ends predicts the pattern (base: 159 series).

| episode 1 ending_kind | series | format both | format + new | serial both | serial + new |
|---|---|---|---|---|---|
| cliffhanger | 19 | 0 | 1 | 14 | 4 |
| ominous_hint | 13 | 1 | 5 | 1 | 4 |
| vow_or_setting_out | 17 | 2 | 1 | 6 | 3 |
| new_normal | 34 | 14 | 7 | 4 | 2 |
| gag_button | 44 | 21 | 9 | 5 | 4 |
| quiet_image | 23 | 6 | 4 | 1 | 5 |

### 2.2 How the ending changes from episode 1 to 3 (ending_kind)

Base: cards of that episode.

| ending_kind | ep 1 (162) | ep 2 (161) | ep 3 (159) | comps ep 1 (68) | comps ep 2 (68) | comps ep 3 (67) |
|---|---|---|---|---|---|---|
| cliffhanger | 19 | 14 | 16 | 10 | 8 | 11 |
| ominous_hint | 14 | 14 | 13 | 11 | 12 | 11 |
| hook total (the two above) | 33 (20%) | 28 (17%) | 29 (18%) | 21 (31%) | 20 (29%) | 22 (33%) |
| vow_or_setting_out | 17 (10%) | 11 (7%) | 11 (7%) | 4 | 4 | 3 |
| new_normal | 34 (21%) | 28 (17%) | 23 (14%) | 16 (24%) | 9 (13%) | 7 (10%) |
| gag_button | 45 (28%) | 49 (30%) | 45 (28%) | 15 | 18 | 15 |
| quiet_image | 24 (15%) | 30 (19%) | 38 (24%) | 10 | 11 | 15 |
| other | 9 | 15 | 13 | 2 | 6 | 5 |

Hook endings by family (base: cards of that family and episode): dark + comedy 18 of 40 in ep 1, 12 of 40 in ep 2, 13 of 39 in ep 3. Comedy / everyday: 2 of 52, 2 of 52, 4 of 51.
Paired by series (base 159): 32 series end episode 1 on a hook; only 10 of them hook again in episode 2, 13 in episode 3. The same ending kind on all three: 25 of 159.
The scene after the credits (c_part_job) does not change: none 67/66/67, preview only 55/54/51, gag 22/21/27, sting or reveal 8/6/5 (eps 1/2/3).

### 2.3 How the cold open changes after episode 1 (avant_job and timing)

| avant_job | ep 1 (162) | ep 2 (161) | ep 3 (159) | comps ep 1 (68) | comps eps 2-3 (135) |
|---|---|---|---|---|---|
| none | 49 | 51 | 52 | 17 | 37 |
| world_narration | 27 (17%) | 13 (8%) | 11 (7%) | 18 (26%) | 16 (12%) |
| inciting_incident | 20 (12%) | 5 | 12 | 12 (18%) | 6 (4%) |
| everyday_intro | 22 | 16 | 17 | 5 | 10 |
| mystery_image + flashforward | 11 | 1 | 3 | 6 | 2 |
| gag_sketch | 9 (6%) | 14 (9%) | 20 (13%) | 1 | 14 |
| recap | 0 | 23 (14%) | 11 (7%) | 0 | 17 |
| continues_cliffhanger | 0 | 17 (11%) | 8 (5%) | 0 | 15 |
| mood, other, unknown | 24 | 21 | 25 | 9 | 18 |

Timing (subtitle cards with a cold open and a measured length):

| measure | ep 1 | ep 2 | ep 3 |
|---|---|---|---|
| cold open length, median | 100 s (n=98) | 59.5 s (n=102) | 59.5 s (n=98) |
| cold opens of 120 s or more | 37 of 98 | 13 of 102 | 13 of 98 |
| same series: ep 1 cold open longer than ep 2 | 56 of 87 pairs (45 by 30 s or more) | | |
| opening song withheld, late or at the end (music_story_use, all cards) | 25 of 162 | 4 of 161 | 4 of 159 |
| no opening song at all (op_position, all cards) | 16 of 162 | 6 of 161 | 4 of 159 |
| runtime 30 min or more (double-length premiere) | 0 of 162 | 0 of 161 | 0 of 159 |

### 2.4 The lead's want and the lead's position

| want_kind | ep 1 (162) | ep 2 (161) | ep 3 (159) | comps ep 1 (68) | comps ep 2 (68) | comps ep 3 (67) |
|---|---|---|---|---|---|---|
| keep_things_as_they_are | 36 (22%) | 20 (12%) | 15 (9%) | 15 (22%) | 7 | 6 |
| protect_or_save | 23 (14%) | 31 (19%) | 26 (16%) | 12 (18%) | 16 (24%) | 15 (22%) |
| join_or_belong | 23 (14%) | 18 | 27 | 7 | 8 | 8 |
| win_or_prove | 24 | 23 | 24 | 8 | 10 | 9 |
| get_object_or_place | 19 | 26 | 25 | 8 | 10 | 9 |
| solve_or_find_out | 13 | 14 | 15 | 9 | 8 | 9 |
| other kinds | 24 | 29 | 27 | 9 | 9 | 8 |

Does the want repeat? (Base: 159 series with all three; comps 67.) Same kind in ep 1 and ep 2: 60 of 159 (comps 25 of 67).
Same kind in all three: 28 of 159 (comps 13 of 67). Three different kinds: 46 of 159 (comps 20 of 67).
Of 23 series whose episode 1 want is join_or_belong, 5 keep it in episode 2.

| lead_type | ep 1 (162) | ep 2 (161) | ep 3 (159) |
|---|---|---|---|
| newcomer | 48 (30%) | 24 (15%) | 22 (14%) |
| ordinary_to_chosen | 40 (25%) | 12 (7%) | 10 (6%) |
| resident_meets_newcomer | 20 (12%) | 8 | 9 |
| resident | 21 (13%) | 92 (57%) | 91 (57%) |

Of 46 series (with all three) whose episode 1 lead is a newcomer, 26 code that lead a resident in episode 2 and 30 in episode 3.

### 2.5 Other shifts after episode 1

| measure (base: cards of that episode) | ep 1 (162) | ep 2 (161) | ep 3 (159) |
|---|---|---|---|
| one single story (ep_shape) | 137 (85%) | 118 (73%) | 123 (77%) |
| an A plot and a B plot | 3 (2%) | 18 (11%) | 14 (9%) |
| climax is a fight or chase | 61 (38%) | 42 (26%) | 46 (29%) |
| climax is a public event (performance_or_event) | 7 (4%) | 7 (4%) | 16 (10%) |
| death or gore on screen (dark_level) | 37 (23%) | 18 (11%) | 11 (7%) |
| first wrong signal in the cold open | 38 (23%) | 13 (8%) | 11 (7%) |
| world taught by narrator or text (exposition, multi) | 61 (38%) | 29 (18%) | 33 (21%) |
| world taught by a newcomer asking | 26 (16%) | 15 (9%) | 6 (4%) |
| world kept as a mystery on purpose | 13 (8%) | 6 (4%) | 5 (3%) |

Lead at the climax, comps: acts in 24 of 68 episode 1 cards (35%) and 67 of 135 episode 2-3 cards (50%); watches in 21 of 68 (31%) and 33 of 135 (24%).

### 2.6 Close reading: 84 series lines (250 cards)

I read all 68 comps and 16 other series spread over 1981 to 2022 (Dr. Slump, Dragon Ball, Ranma, Sailor Moon, YuYu Hakusho, Pokemon, Cardcaptor Sakura, Cowboy Bebop, Azumanga Daioh, Aria, Gintama, K-On!, Hyouka, Tamako Market, Kobayashi's Dragon Maid, Spy x Family).
9 of the 84 have synopsis-only episode 1 cards. For each series I wrote the engine in one line and coded six things by hand.

Engine families (base: 84 series read; comps in brackets).

| family: what repeats each week | series | does episode 1 run one whole unit? | eps 2-3 codes (cards) |
|---|---|---|---|
| CASE: a fixed lead or team takes a new case, client, spirit or job | 27 (24) | whole 22, part 5 | same format 31 of 54 |
| SERIAL: one story moves on, one step or one fact per episode | 22 (21) | whole 3, part 18, none 1 | continues serial 29 of 44 |
| HOUSEGUEST: a strange being lives with ordinary people and bends the week's errand | 11 (8) | whole 11 | same format 10 of 21 |
| PLACE: a town, street, school or riverbank; a new resident, custom or event each week | 7 (5) | whole 6, none 1 | new cast 6, new world 5, same format 3 of 14 |
| JOURNEY: a new stop each week | 7 (5) | whole 4, part 2, none 1 | same format 5 of 14 |
| MONSTER: a source sends one threat a week to the home place | 5 (3) | whole 4, part 1 | same format 7 of 9 |
| GOAL: a group climbs toward a show, a test or a goal, one step a week | 3 (1) | part 3 | mixed |
| SKETCH: chapters, no line | 2 (1) | whole 2 | same format 4 of 4 |

"Episodic" below means CASE, MONSTER, HOUSEGUEST, PLACE and SKETCH: 52 of the 84.

| what I coded (base) | result |
|---|---|
| episode 1 runs one whole unit of the weekly engine (52 episodic) | 45 of 52 |
| episode 1 only sets up the premise (22 serials) | 18 of 22 |
| how episode 1 ends (84): home found / threat / gag / quiet image / engine starts | 23 / 20 / 20 / 13 / 8 |
| same, episodic only (52) | 17 / 10 / 15 / 6 / 4 |
| same, serials only (22) | 4 / 10 / 2 / 4 / 2 |
| episode 1's pointer to next week (84): next case or guest named / engine stated / next cast member / threat / question / none / case continues | 24 / 13 / 12 / 13 / 9 / 9 / 4 |
| same, episodic only (52) | 19 / 9 / 7 / 3 / 2 / 8 / 4 |
| same, serials only (22) | 1 / 4 / 2 / 10 / 5 / 0 / 0 |
| long thread by episode 3 (84): none / one piece per episode / opened, no answer / goal or meter / big answer | 34 / 24 / 19 / 4 / 3 |
| same, episodic only (52) | 32 / 9 / 8 / 1 / 2 |
| episode 1 hands the lead a named tool or procedure that ends later troubles (52 episodic) | 19 of 52 |

Whole corpus, as a rough second estimate: adding the stopped first attempt's labels for the 78 series I did not read gives CASE + MONSTER 48, SERIAL 35, PLACE 20, HOUSEGUEST 19, SKETCH 18, JOURNEY 13, GOAL 9 (of 162).
Its labels match mine on 72 of the 84 series we both labelled, so treat this line as a rough guide only.

## 3. Patterns

**P1. Episodes 2 and 3 either rerun the format or carry on the story; the genre family decides which.** COUNTED.
Of 320 episode 2-3 cards, 132 rerun the format with a new case and 93 carry on a serial; 63 centre on a new cast member and 32 open a new part of the world.
Comedy / everyday shows rerun the format in 59 of 103 cards. Dark + comedy shows carry on a serial in 39 of 79 and rerun the format in only 22. Comps: 52 of 135 format, 41 serial, 20 new world.
Examples (format): Natsume's Book of Friends 2-3, Hell Girl 2-3, Mushishi 2-3, Sailor Moon 2-3, Squid Girl 2-3. Examples (serial): Higurashi 2-3, Another 2-3, The Promised Neverland 2-3, Erased 2-3.
Counter-example: Dorohedoro, a dark comedy that reruns its format in ep 2 and opens a new part of the world in ep 3.
Why it works: within two episodes the viewer learns whether each week is a closed story or a chapter, and can settle in.

**P2. How episode 1 ends tells the viewer which engine they bought.** COUNTED.
Of 19 series whose episode 1 ends on a cliffhanger, 14 run serial in both eps 2 and 3 and none rerun a pure format. Of 44 that end on a gag, 21 rerun the format twice and 9 more once. Of 34 that end settled (new_normal), 14 rerun the format twice and 7 once. An ominous hint splits: of 13, 5 rerun the format once and add one new-cast or new-world episode.
Examples: Another 1, The Devil Is a Part-Timer! 1, Erased 1 (cliff, then serial); Squid Girl 1, Dropkick on My Devil! 1 (gag, then format); Hell Teacher Nube 1, Mushishi 1 (settled, then format).
Counter-example: Hell Girl 1 ends on an ominous detail and is still a pure format show.
Why it works: a cliff promises "what happens next"; a settled close promises "more of this".

**P3. First episodes do not end on hooks more than later episodes do; they end settled more often.** COUNTED.
Hook endings: 33 of 162 in ep 1, 28 of 161 in ep 2, 29 of 159 in ep 3 (comps 21 of 68, 20 of 68, 22 of 67). Settled endings fall from 34 to 28 to 23 (comps 16, 9, 7). Vows fall from 17 to 11 to 11. Quiet images rise from 24 to 38.
In our own family the picture differs a little: dark + comedy episode 1s hook in 18 of 40, against 12 of 40 and 13 of 39 later.
Examples (settled pilot): xxxHolic 1, Welcome to Demon School! Iruma-kun 1, Arakawa Under the Bridge 1, Sgt. Frog 1, Chainsaw Man 1 (home found, with a threat inside it).
Counter-examples: Another 1, Puella Magi Madoka Magica 1, Paranoia Agent 1.
Why it works: the pilot has to show the home the viewer will come back to; one wrong detail is enough to keep the dark promise.

**P4. Episode 1 is the newcomer's episode; by episode 2 the newcomer lives there.** COUNTED.
Newcomer leads: 48 of 162 in ep 1, 24 of 161 in ep 2, 22 of 159 in ep 3. Residents: 21, then 92, then 91. Of 46 newcomer-led series, 26 code the lead a resident by episode 2. Teaching the world through a newcomer's questions falls from 26 to 15 to 6.
Examples: Iruma-kun 1 to 2 (wakes in the demon house as a grandson), Higurashi 1 to 2, Haibane Renmei 1 to 3, Arakawa Under the Bridge 1 to 3, Kobayashi's Dragon Maid (the dragon is a regular by ep 3).
Counter-examples: Kemono Friends and Kaiba stay newcomers for all three (both are journeys).
Why it works: the audience needs a guide once; after that the guide must belong, or the place never becomes home.

**P5. The first cold open is longer and explains the world; later cold opens joke, recap or pick up.** COUNTED.
Median length 100 s in ep 1 against 59.5 s in eps 2 and 3; in 56 of 87 paired series the ep 1 cold open is the longer one. World narration: 27 of 162 in ep 1, 11 of 159 in ep 3 (comps 18 of 68 against 16 of 135 later). Gag sketches rise from 9 to 14 to 20; recaps and cliff pick-ups appear only after ep 1. The opening song is withheld or moved in 25 of 162 ep 1 cards and 4 of each later episode. No premiere in the corpus runs double length (0 of 162).
Examples: Another 1 (a told legend), Mushishi 1, Arakawa Under the Bridge 1, Princess Tutu 1 (storybook), then Sayonara Zetsubou Sensei 2-3 and Iruma-kun 3 (gag cold opens).
Counter-examples: Natsume's Book of Friends and Hell Girl have no cold open in any of the three episodes.
Why it works: the pilot pays the entry fee (the world's rule) once; a returning viewer wants a laugh, not a lecture.

**P6. The want changes; the engine repeats.** COUNTED.
The same want kind holds across all three episodes in 28 of 159 series (comps 13 of 67); three different kinds in 46. The reluctant lead (keep_things_as_they_are) falls from 36 to 20 to 15. In comps, protect_or_save rises from 12 to 16 to 15. A belonging want is kept into episode 2 in only 5 of 23 series.
Examples: Natsume (keep things, then protect, protect), Mushishi and Hell Girl (the week's want belongs to the guest or client), Sailor Moon (protect, solve, protect).
Counter-examples: Squid Girl (win or prove all three), Sayonara Zetsubou Sensei and Beelzebub (keep things all three): sitcoms where the lead's stuck want is the joke.
Why it works: viewers come back for the machine; the lead's want becomes whatever this week's guest needs.

**P7. Episode 1 is one story, darker, and proves the danger once; B plots and event climaxes come later.** COUNTED.
Single story: 137 of 162 in ep 1, 118 of 161 in ep 2. A and B plots: 3, then 18, then 14. Death or gore on screen: 37, then 18, then 11. First wrong signal in the cold open: 38, then 13, then 11. Climaxes that are public events: 7, 7, then 16.
Examples: Chainsaw Man 1 and Summer Time Rendering 1 (death or gore in the pilot); Tamako Market 2, xxxHolic 2 and Dropkick on My Devil! 2 (B plots arrive).
Counter-example: Squid Girl 1 runs two or three segments from the start.
Why it works: a first episode must be easy to follow and must make the stakes real one time; later ones can spread out.

**P8. Episodic shows run one whole unit in episode 1; serials mostly only set the premise.** READING (84 series read).
45 of 52 episodic series run one complete turn of the weekly engine in episode 1. 18 of 22 serials only set it up.
Examples: Hell Girl 1 (the whole procedure on day one), Natsume's Book of Friends 1 (one name returned), Hell Teacher Nube 1 (one pupil, one ghost), Ghost Stories 1 (one ghost sealed), Squid Girl 1.
Counter-examples: Mononoke 1, Ghost Hunt 1 and Gintama 1 split their first case over two or more episodes.
Why it works: once the viewer has seen the wheel turn once, next week is already imaginable.

**P9. Episodic pilots point at next week with the format, not with a threat.** READING (84 series read).
Of 52 episodic pilots, 19 end by naming the next case or guest, 9 state the engine aloud, 7 bring in the next cast member; only 3 point with a threat. Of 22 serials, 10 point with a threat and 5 with a question.
Examples: Hell Girl 1 (the next client is shown), Hell Teacher Nube 1 (the toilet ghost has appeared), Dropkick on My Devil! 1 (an ice devil comes next), Ghost Stories 1 (the ghost now lives in the family cat, and building work on the mountain will wake more), Yo-kai Watch 1 (the first medal starts the collecting game).
Counter-example: Paranoia Agent 1 is episodic (a new victim a week) but points with a question.
Why it works: a named next case is a concrete reason to return; the viewer can picture it.

**P10. Long threads move one piece per episode, or not at all, by episode 3.** READING (84 series read).
34 show no long thread by ep 3; 24 add one piece per episode; 19 open a question and give no answer; 4 run a goal or a meter; 3 give a big answer.
Examples (one piece a week): Higurashi (a murder case, a suspicion, a clinic), Puella Magi Madoka Magica (an offer, its rules, a death), Another (the ignored girl, the eyepatch, the extra student), Dusk Maiden of Amnesia (how they met, someone else who can see her).
Examples (open, no answer): The Devil Is a Part-Timer! (an unseen magic user), Beastars (who ate the alpaca), Zombie Land Saga (why she died).
Counter-examples (big answer early): School-Live! 3 (how it began, in flashback), Made in Abyss 2 (the mother's message), Hyouka 3.
Why it works: one piece a week pays the viewer for coming back without spending the mystery.

**P11. Town and community shows spend episodes 2 and 3 on new residents and new corners.** READING with codes (7 PLACE series read).
Their 14 episode 2-3 cards: 6 centre on a new cast member, 5 open a new part of the world, 3 rerun a format. They end on quiet images in 8.
Examples: Arakawa Under the Bridge 2, Haibane Renmei 2-3, Tamako Market 3, Aria 2-3, Tamagotchi! 2.
Counter-example: Sailor Moon, a school-and-town show with a monster engine, reruns its format in both eps 2 and 3.
Why it works: in a town show the town is the product, and each new face is a new door. A town show with a monster-style trigger (like ours) can do both: one leak and one new resident per episode.

**P12. Many episodic pilots hand the lead a tool or a rite that ends later troubles.** READING (84 series read).
19 of 52 episodic pilots do: a book of names (Natsume's Book of Friends), a dead mother's book of ghosts and a sleeping chant (Ghost Stories), a card book (Cardcaptor Sakura), a straw doll and a thread (Hell Girl), "form, truth and regret" before the sword is drawn (Mononoke), a secret-leak rite (Sarazanmai).
Counter-examples: Humanity Has Declined and Cowboy Bebop solve each week by improvising.
Why it works: the rite is the moment the audience waits for each week, like a catchphrase, and it lets each episode end cleanly.

**P13. The closest models to our engine.** READING.
A cheerful place that will not name its dead or its danger: Higurashi (a happy village club, one unspoken fact per episode), Shiki (the village calls the deaths illness), School-Live! (a club day painted over the truth). A trigger that returns each week: Ghost Stories (a newcomer family in the mother's old town; one ghost a week; the first ghost hides in the family pet), Sailor Moon (each week the plot hides inside a town business), Tamako Market (one street event per episode, with a small odd guest). A rite built on saying the unsaid: Mononoke (truth and regret must be spoken), Natsume (one name returned), Sarazanmai (each fight leaks a secret).

## 4. Rules for our pilot

1. **Run one whole turn of the weekly wheel in 101, in order, once: the town's event, the leak, the town pretends, Sunny and the pet act, the thing goes home, the town repaints.**
Evidence: 45 of 52 episodic pilots I read run one complete unit.
Where: Act One through the ending.
Change: the present script has event, leak, pretending and cure, but no closing repaint; add a short repaint beat (the town paints over the night as "a lovely Giggle") as the reset that will close every episode.

2. **By the end of Act One, show that the town's own painting-over lets the leak in.**
Evidence: 9 of 52 episodic pilots state the engine aloud, and the monster-style engines name a weekly source (Ghost Stories 1: building work wakes the ghosts; Sailor Moon 1-3).
Where: cold open (the old letter bleeding back) and Act One (nine o'clock, no fireworks).
Change: fixes "nothing in the present causes the fog": make the bleed-back and the fog the same thing, so any later event can be a trigger.

3. **Make the cure a rite that can repeat: the thing goes home when the unsaid thing is said. Give Sunny the deciding step.**
Evidence: 19 of 52 episodic pilots hand the lead a repeatable rite or tool (READING); comps' leads act at the climax in 24 of 68 pilots but 67 of 135 later episodes (COUNTED).
Where: the cure, Acts Three and Four.
Change: the name stops being one-off lore and becomes the weekly rule. Sunny cannot speak, so each week Sunny finds and shows the unsaid thing and someone in town says it. In 101, Sunny finds the sheet (not the baker) and holds it up against the Mayor's wish; the child reads it (a plain, safe act).

4. **Turn the recipe tin into a source that can return, or shrink it.**
Evidence: tools like a book of names or a dead mother's book of ghosts recur weekly in Natsume and Ghost Stories (part of the 19 of 52 above); long threads move one piece per episode in 24 of 84 series read.
Where: the cure, Act Three.
Change: the baker's tin becomes her box of old-park things from before the Wall; each episode one item gives one name and one piece of the Wall thread. If that is not wanted, the tin is a one-off and should get less screen time.

5. **Introduce only the residents the engine needs; give the others one episode each later.**
Evidence: 63 of 320 episode 2-3 cards centre on a new cast member (29 in ep 2, 34 in ep 3); in the PLACE series I read, 11 of 14 later cards add a resident or a corner.
Where: Act One stalls.
Change: ten residents in five minutes become four or five with jobs in the wheel: the Mayor (host and repainter), the priest (the cure that fails), the baker (the box), the band leader (the one possessed), one child (says the name). The rest are background faces, each owed a later episode.

6. **Close the newcomer's arrival in 101: by the last scene Sunny and the pet have a place in town.**
Evidence: newcomer leads fall from 48 of 162 in ep 1 to 22 of 159 in ep 3; 26 of 46 newcomer series code the lead a resident by ep 2; settled endings are most common in ep 1 (34 of 162, comps 16 of 68); 10 of 26 newcomer-led pilots I read end on a home found.
Where: the ending.
Change: gives the lead a want we can see from Act One (to be let in, and to keep the egg) and closes it: a room above the bakery, or Sunny's name added to the welcome board.

7. **Give the pilot one settled ending with one wrong detail, not an open cliff.**
Evidence: hooks are no more common in pilots overall (33 of 162 against 29 of 159 in ep 3); a cliffhanger pilot led to a serial in 14 of 19 series and to a pure format in none.
Where: the ending.
Change: seven endings become three beats: the thing goes home; the town repaints and Sunny is home; one firework answers from beyond the Wall.

8. **Hold back the Wall: show that someone is there, never who or why.**
Evidence: of 84 series read, 19 leave their opened question unanswered by ep 3, 24 give one piece per episode, and only 3 give a big answer; keeping the world a mystery on purpose is mostly a pilot device (13 of 162 in ep 1, 5 of 159 in ep 3).
Where: the fog and the ending.
Change: cut any line that explains Hellvile or why the Wall stands. The storybook legend stays a legend, and the answering firework is the one new fact.

9. **Make the answering firework the final story image before the credits, seen by Sunny and the pet while the town looks away.**
Evidence: an ominous hint (calm on top, one thing wrong) ends 14 of 162 pilots and 11 of 68 comp pilots; pilots ending that way reran the format once and added one new-cast or new-world episode in 5 of 13 series.
Where: the ending.
Change: the Mayor's firework becomes part of the repaint (the town's denial). The answer from beyond the Wall is the promise that the Wall will leak again.

10. **Point the tag at 102 by showing next week's town event being made ready: a preview of the next unit, not a new threat.**
Evidence: 19 of 52 episodic pilots point ahead by naming the next case or guest; a sting or reveal after the credits is rare in pilots (8 of 162; gag 22, preview only 55).
Where: the tag and the button.
Change: the Mayor's crew paints the banner for 102's event; the pet's "beep." is the button.

11. **Keep the long storybook cold open for 101 only. Plan 102's cold open at about a minute, as a gag or an everyday sketch.**
Evidence: median cold open 100 s in ep 1 against 59.5 s later; world narration 27 of 162 in ep 1 (comps 18 of 68) against 11 of 159 in ep 3; gag cold opens rise from 9 to 20.
Where: the cold open, and 102.
Change: none to 101's 1:40, which sits on the ep 1 median. The storybook can come back later as a short motif, not a weekly lecture.

12. **Keep 101 one story with no B plot. Each stall must hand Sunny something the fog, the cure or the ending uses, or go.**
Evidence: 137 of 162 pilots are single stories; A and B plots appear in 3 pilots against 18 episode 2s.
Where: the whole episode, mostly the stalls.
Change: fixes "the stall scenes could play in any order": each stall plants an object or a line that pays off later.

13. **Let Sunny's want in 101 be to belong; from 102 on, let the want be whatever the week's event needs.**
Evidence: the same want kind holds across all three episodes in only 28 of 159 series; a belonging want carries into ep 2 in 5 of 23; protect_or_save grows in comps (12, 16, 15).
Where: Act One (101), and planning for 102.
Change: belonging is answered at the end of 101 (rule 6) and never becomes the weekly want.

14. **Keep the pet's teething as a small running gag that ticks on each week, not a plot.**
Evidence: weak. Goal or meter threads (Mob Psycho 100's rising counter, YuYu Hakusho's egg that grows with good deeds) show up in 4 of 84 series read.
Where: the ending and the tag.
Change: one new tooth per episode at most, never a step in the cure. The pet only ever says "beep.".

Which present threads are engine and which are one-offs:

| thread in the present script | verdict | rule |
|---|---|---|
| the name nobody will say | engine: the weekly rite (the unsaid thing must be said) | 3 |
| the baker's recipe tin | one-off as written; engine only if it becomes the box of old-park things | 4 |
| the firework answered from beyond the Wall | the long thread: one piece per episode, never answered in 101 | 8, 9 |
| the pet teething | running gag, at most a small meter | 14 |
| the town pretends it is weather / the repaint | engine: the reset that closes every episode | 1, 2 |

## 5. What does not transfer, and why

- **The cliffhanger pilot of serial horror (Another, Higurashi, Erased, Summer Time Rendering).** A cliff pilot led to a serial in 14 of 19 series. Our engine is weekly with one thread; a cliff at the end of 101 would promise a serial we will not deliver.
- **Splitting the first case over two or three episodes (Mononoke, Ghost Hunt, Gintama, Humanity Has Declined).** Our pilot has to be a whole sample of the show. A two-part pilot never shows the wheel turn once.
- **A villain's headquarters that sends the weekly threat (Sailor Moon's queen, Kirby's king).** Our leak has no sender we may show; a villain scene beyond the Wall would answer the long thread in week one.
- **Proving the danger with a death in the pilot (Zombie Land Saga kills its lead, Summer Time Rendering kills two, Chainsaw Man's gore).** 37 of 162 pilots show death or gore. Our rules allow gore only on adults and demons and need a cute filter around children; the band leader's possession can carry the danger without a death.
- **Spoken goals and vows.** Vow endings (17 of 162 pilots) and wants that the lead says aloud need a speaking lead. Sunny never speaks and the pet only beeps, so every want and every vow must be shown in action.
- **Talk-driven engines (Hozuki's Coolheadedness, Sayonara Zetsubou Sensei, Hyouka's reasoning).** They run on dense dialogue: the corpus median is 16.6 lines a minute (n=427; quartiles 14.3 to 18.4). Our present script has about 7 a minute, below the corpus minimum of 7.9. Our rite must be seen, not argued.
- **A rotating lead (Soul Eater gives each of eps 1-3 to a different pair).** Our lead and pet are fixed; rotation belongs to the residents (rule 5), not to the lead.

## 6. Limits of this evidence

- Only episodes 1 to 3 were carded. We cannot see whether formats hold after that, or how the long threads pay off.
- relation_to_ep1 gives one code per card. In town shows, "new cast member" and "new part of the world" episodes are close to a format of their own, so the format share is if anything too low for place shows.
- 54 cards stand on synopses (19 of them episode 1 cards). They cannot carry timing; every length here comes from subtitle cards only (n = 98, 102 and 98 cold opens).
- The engine families, the "whole unit" judgement, the pointer to next week, the thread kinds and the list of repeatable rites are my own reading, by one reader. The stopped first attempt's labels match mine on 72 of 84 series at the family level.
- The reading sample leans on comps (68 of 84), so dark comedies are over-represented in the family counts. The 162-series family estimate uses unchecked earlier labels for 78 series.
- The genre families come from free-text genre tags matched by patterns; a series can sit at the edge of two families.
- No premiere in the corpus is double length (0 of 162 at 30 minutes or more), so this study says nothing about long pilots.
- Sound and music notes are sparse; "opening song withheld or moved" counts only what card writers noticed.
- Three series lack an episode 3 card (159 of 162 have all three); two of them are in my reading set (Ghost Stories, Dr. Slump).
