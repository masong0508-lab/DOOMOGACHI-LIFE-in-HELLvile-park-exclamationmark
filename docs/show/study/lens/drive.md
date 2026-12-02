# Lens: the lead's want, and how a first episode teaches its world

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Analyst report for the pilot rebuild of "BOREagotchi TIME! in HELLVILE PARK...", episode 101 "Mingle Night".

Base: the 162 episode-1 cards. 143 stand on subtitles and 19 on synopses. 68 of the 162 are closest comps.
Every number is a count I ran with Python on `digest/codes.csv`, the full cards in `shards/`, or my extract `digest/lens_drive.jsonl`.
I read 68 episode-1 cards closely. They include 39 comps (all 23 comp first episodes with a newcomer lead, and 16 more), all 34 cards with a near-silent or very passive lead, and 11 cards chosen to spread over decades (1981 to 2019) and genres. 7 of the 68 are from before 2000, and 7 stand on synopses.
Scratch work is in `lens/work_drive/`: `an.py` (count tables), `rd.py` (card reader), `handcodes_v2.txt` (my reading codes), `chain.txt` (A-part chain codes), `read_ids.txt` (the 68 cards I read).

Labels: COUNTED means the claim rests on codebook codes or measured timing. READING means it rests on my close reading; then I say how many of the cards I read show it.

## 1. The question

What does the lead of a first episode want, when do we see it, and how does the episode teach its world around that lead?
When the lead is new, quiet or mostly watching, what do real first episodes do so that the story still moves and the lead still chooses something at the climax?

## 2. What the numbers say

### 2.1 What leads want (want_kind), episode 1 (COUNTED)

| want_kind | ep1 all (N=162) | ep1 comps (N=68) | newcomer leads (N=48) | other leads (N=114) |
|---|---|---|---|---|
| keep_things_as_they_are | 36 (22%) | 15 (22%) | 8 (17%) | 28 (25%) |
| win_or_prove | 24 (15%) | 8 (12%) | 6 (12%) | 18 (16%) |
| join_or_belong | 23 (14%) | 7 (10%) | 13 (27%) | 10 (9%) |
| protect_or_save | 23 (14%) | 12 (18%) | 2 (4%) | 21 (18%) |
| get_object_or_place | 19 (12%) | 8 (12%) | 5 (10%) | 14 (12%) |
| solve_or_find_out | 13 (8%) | 9 (13%) | 5 (10%) | 8 (7%) |
| do_a_job_or_mission | 11 (7%) | 3 (4%) | 5 (10%) | 6 (5%) |
| escape_or_survive | 7 (4%) | 6 (9%) | 3 (6%) | 4 (4%) |
| none_clear | 6 (4%) | 0 (0%) | 1 (2%) | 5 (4%) |

Leads who meet a stranger at home (resident_meets_newcomer) want to keep things as they are in 10 of 20.

### 2.2 How we learn the want (want_shown_by), episode 1 (COUNTED)

| want_shown_by | ep1 all (N=162) | ep1 comps (N=68) | newcomer leads (N=48) |
|---|---|---|---|
| action | 143 (88%) | 59 (87%) | 43 (90%) |
| spoken | 14 (9%) | 8 (12%) | 4 (8%) |
| narration | 5 (3%) | 1 (1%) | 1 (2%) |
| others_tell | 0 | 0 | 0 |
| not_shown | 0 | 0 | 0 |

Newcomer leads who want to belong: shown by action in 13 of 13.

### 2.3 Lead type, episode 1 (COUNTED)

| lead_type | ep1 all (N=162) | ep1 comps (N=68) |
|---|---|---|
| newcomer | 48 (30%) | 23 (34%) |
| ordinary_to_chosen | 40 (25%) | 21 (31%) |
| expert | 21 (13%) | 9 (13%) |
| resident | 21 (13%) | 8 (12%) |
| resident_meets_newcomer | 20 (12%) | 4 (6%) |
| ensemble | 10 (6%) | 2 (3%) |
| other | 2 (1%) | 1 (1%) |

### 2.4 Newcomer leads against all other leads, episode 1 (COUNTED)

Base: 48 newcomer cards, 114 other cards. Exposition allows two codes per card, so it adds to more than 100%.

| measure | newcomer (N=48) | other leads (N=114) |
|---|---|---|
| want: join_or_belong | 13 (27%) | 10 (9%) |
| want: protect_or_save | 2 (4%) | 21 (18%) |
| exposition: newcomer_asks | 16 (33%) | 10 (9%) |
| exposition: mentor_explains | 19 (40%) | 39 (34%) |
| exposition: discovered_by_lead | 9 (19%) | 12 (11%) |
| exposition: withheld | 2 (4%) | 11 (10%) |
| climax: lead acts | 15 (31%) | 59 (52%) |
| climax: lead watches | 18 (38%) | 23 (20%) |
| climax: lead fails | 9 (19%) | 9 (8%) |
| climax: lead helps | 2 (4%) | 11 (10%) |
| ending: new_normal | 14 (29%) | 20 (18%) |
| dialogue lines per minute, median (timed subtitle cards) | 17.7 (n=43) | 15.3 (n=99) |

In the comps alone, newcomer leads act in 4 of 23, watch in 10 of 23 and fail in 5 of 23.

### 2.5 How the world's rule is taught (exposition, up to two codes), by lead type, episode 1 (COUNTED)

| lead_type | n | gag_demonstrates | narrator_or_text | mentor_explains | newcomer_asks | shown_by_breaking | discovered_by_lead | withheld | none_needed |
|---|---|---|---|---|---|---|---|---|---|
| newcomer | 48 | 18 | 17 | 19 | 16 | 6 | 9 | 2 | 0 |
| ordinary_to_chosen | 40 | 12 | 12 | 24 | 5 | 8 | 7 | 4 | 0 |
| resident | 21 | 7 | 8 | 1 | 0 | 1 | 1 | 5 | 6 |
| expert | 21 | 11 | 12 | 10 | 1 | 3 | 0 | 1 | 0 |
| resident_meets_newcomer | 20 | 7 | 7 | 4 | 3 | 5 | 3 | 1 | 1 |
| ensemble | 10 | 5 | 4 | 0 | 1 | 0 | 1 | 0 | 2 |
| all ep1 | 162 | 61 | 61 | 58 | 26 | 24 | 21 | 13 | 9 |

Which device goes with which lead: newcomers get questions answered (newcomer_asks 16 of 48, against 10 of 114 for everyone else). Chosen leads get a mentor (24 of 40). Residents need no rule or get it withheld (11 of 21). Experts get a narrator or a gag (12 and 11 of 21).
The cold open that tells a legend or rule (avant_job world_narration) is the most common avant job in comp first episodes: 18 of 68. For all first episodes it is second: 27 of 162, after no avant at 49 of 162.

### 2.6 What the lead does at the climax (lead_agency), episode 1 (COUNTED)

By lead type (N=162):

| lead_type | n | acts | watches | fails | helps | na |
|---|---|---|---|---|---|---|
| newcomer | 48 | 15 | 18 | 9 | 2 | 4 |
| ordinary_to_chosen | 40 | 27 | 6 | 2 | 5 | 0 |
| expert | 21 | 12 | 4 | 3 | 1 | 1 |
| resident | 21 | 7 | 8 | 2 | 2 | 2 |
| resident_meets_newcomer | 20 | 11 | 5 | 1 | 3 | 0 |
| ensemble | 10 | 2 | 0 | 0 | 0 | 8 |
| all | 162 | 74 | 41 | 18 | 13 | 16 |

By climax kind (N=162):

| climax_kind | n | acts | watches | fails | helps | na |
|---|---|---|---|---|---|---|
| fight_or_chase | 61 | 39 | 9 | 6 | 6 | 1 |
| reveal_or_twist | 32 | 6 | 21 | 1 | 2 | 2 |
| choice_or_confession | 24 | 16 | 1 | 3 | 3 | 1 |
| gag_topper | 19 | 3 | 3 | 5 | 0 | 8 |
| quiet_gesture | 8 | 3 | 3 | 0 | 1 | 1 |
| performance_or_event | 7 | 4 | 2 | 1 | 0 | 0 |
| ritual_or_cure | 5 | 1 | 2 | 1 | 1 | 0 |
| other | 6 | 2 | 0 | 1 | 0 | 3 |

By ending kind (N=162):

| ending_kind | n | acts | watches | fails | helps | na |
|---|---|---|---|---|---|---|
| gag_button | 45 | 22 | 5 | 7 | 3 | 8 |
| new_normal | 34 | 17 | 9 | 4 | 3 | 1 |
| quiet_image | 24 | 5 | 10 | 3 | 3 | 3 |
| cliffhanger | 19 | 7 | 8 | 3 | 0 | 1 |
| vow_or_setting_out | 17 | 10 | 5 | 0 | 2 | 0 |
| ominous_hint | 14 | 8 | 3 | 1 | 2 | 0 |
| other | 9 | 5 | 1 | 0 | 0 | 3 |

Of the 18 newcomer leads who watch, 12 watch a reveal_or_twist climax.
The 5 ritual_or_cure climaxes: Ghost Stories 1 (acts), Hell Girl 1 (helps), Shadows House 1 and The Morose Mononokean 1 (watch), Arakawa Under the Bridge 1 (fails).

### 2.7 Pace (COUNTED, measured from subtitle files)

| measure | base | median (quartiles) |
|---|---|---|
| dialogue lines per minute | ep1 timed cards, n=142 | 16.1 (13.9 to 18.1) |
| same, newcomer leads | n=43 | 17.7 (15.4 to 19.8) |
| same, near-silent lead (my reading code S) | n=8 | 14.1 (lowest 8.8) |
| same, very passive lead (my reading code P) | n=23 | 14.3 (lowest 11.2) |
| same, all other ep1 leads | n=111 | 16.4 |
| longest silence outside the songs | ep1, n=142 | 34.5 s (23.1 to 45.1) |
| first line of dialogue | ep1, n=143 | 16.6 s |

Only 4 of 142 timed first episodes run under 10 lines a minute: Chainsaw Man 1 (8.5), My Neighbor Seki 1 (8.8), Laid-Back Camp 1 (9.1), Girls' Last Tour 1 (9.8).
Across all 427 timed cards the lowest is 7.9 (stats.md). Our pilot's 7 lines a minute would sit below every timed episode in the corpus.

### 2.8 From my close reading (READING; 68 cards)

The first attempt left hand codes for all 162 episode-1 cards. I re-read 68 of them and changed 4 codes: three leads from near-silent to very passive (Aggretsuko 1, Kaiba 1, Beastars 1: they do speak aloud) and one want beat (Arakawa Under the Bridge 1, from A2 to A1). The counts below use the 68 cards I read. The first-pass codes for all 162 are shown as a cross-check only.

When is the want on screen? (the first beat that shows it; A1 is the first beat after the opening song)

| first shown in | 68 read | cumulative | 34 newcomers read | cumulative | 162 first-pass |
|---|---|---|---|---|---|
| cold open (AV) | 8 | 8 | 4 | 4 | 25 |
| A1 | 27 | 35 | 10 | 14 | 52 |
| A2 | 7 | 42 | 6 | 20 | 32 |
| A3 | 12 | 54 | 5 | 25 | 25 |
| A4 | 9 | 63 | 6 | 31 | 12 |
| A5 | 2 | 65 | 0 | 31 | 4 |
| after the midpoint | 3 | 68 | 3 | 34 | 6 (+6 no single lead) |

Who carries the talk in the first half?

| talk carried by | 68 read | 34 quiet leads |
|---|---|---|
| a group | 26 | 15 |
| a paired talker (guide, partner, intruder) | 15 | 9 |
| the lead aloud | 10 | 0 |
| the lead's inner voice or narration | 10 | 8 |
| a mentor or authority | 5 | 1 |
| an outside narrator | 2 | 1 |

The first obstacle (68 read): the lead's own lack 13, a rule or duty 12, a refusal 11, a secret or a subject people avoid 9, danger 8, an unwanted arrival 6, a mishap 5, none 3, a rival 1. Newcomers (34): lack 8, refusal 7, secret 6, rule 5, mishap 3, danger 2, none 2, arrival 1.

What pulls the A-part from beat to beat (68 read; 34 newcomers in brackets): a concrete errand, object or goal 15 (7); a question followed clue to clue 10 (4); a stranger's arrival 8 (4); a debt or forced job after a mishap 6 (5); a danger that grows 6 (1); a rule that is announced and then bites 4 (3); a clock 3 (2). A routine day or a tour with no single pull: 16 (8).

How many people a first episode makes us remember (named characters with a beat of their own): median 5, quartiles 4 to 6, in the 68 read; 54 of 68 have six or fewer. The first-pass codes for all 162 give the same median and 132 of 162 at six or fewer.

## 3. Patterns

### P1. The want is shown in the hands, not said.
COUNTED. Shown by action in 143 of 162 first episodes. Spoken in 14, narrated in 5, told by others in 0. Newcomers who want to belong show it by action in 13 of 13.
Examples: Laid-Back Camp 1 (Rin picks an empty off-season site and runs her own fire routine), Wonder Egg Priority 1 (Ai keeps the Egg warm at home like a pet), Hidamari Sketch 1 (Yuno works through her lunch while the clock runs), K-On! 1 (Yui drifts from booth to booth), Kemono Friends 1 (Kaban keeps trying each animal test and failing politely).
Counter-examples: Pokemon 1 and One Piece 1 (the lead declares the dream aloud), Squid Girl 1 (she announces the invasion). All are loud leads.
Why it works: the audience believes what a character does over what she says, and a want in action keeps the picture busy while the world is explained.

### P2. The want is on screen in the first beat after the title, and nearly always by the third.
READING, 68 cards. On screen by the cold open or the first A-part beat in 35 of 68, by the third beat in 54 of 68. Only 3 of 68 wait until after the midpoint. Newcomer leads are slower: 14 of 34 by the first beat, 25 of 34 by the third. The 162 first-pass codes agree: 77 of 162 by the first beat, 134 of 162 by the third.
Examples: Summer Time Rendering 1 (the cold-open dream asks him to protect her sister), Squid Girl 1 (cold open), Laid-Back Camp 1 (A1, the hidden view of the mountain), Hidamari Sketch 1 (A2, a forgotten assignment due after lunch), Kemono Friends 1 (A2, the library will tell her what she is).
Counter-examples: Kirby: Right Back at Ya! 1, Dragon Ball 1 and Ranma 1/2 1 (the lead arrives late; the town or a household carries the first beats). Each still gives someone else a want in A1.
Why it works: an audience will sit through world-building for someone it is already rooting for, not before.

### P3. Newcomer leads want to belong, and the world comes to them as answers.
COUNTED. Newcomers are 48 of 162 leads. They want to belong in 13 of 48 (others 10 of 114). The rule reaches them through newcomer_asks in 16 of 48 (others 10 of 114) and through a mentor in 19 of 48. They almost never have the rule withheld (2 of 48).
Examples: Higurashi 1, Another 1, Dennou Coil 1, From the New World 1 (belong); Kemono Friends 1 (Serval answers as they walk), Haibane Renmei 1 (rules come as answers in a sickroom), BNA 1 (questions on the smuggler's boat), Dragon Ball 1 (Bulma answers the innocent).
Counter-examples: Death Parade 1 (the host reads the rules; the guest wants to survive), Squid Girl 1 (the rule is taught by gags).
Why it works: the newcomer's ignorance is the audience's, so every answer feels asked for.

### P4. Newcomer leads often watch the climax, but mostly when the climax is a reveal.
COUNTED. Newcomers act in 15 of 48 and watch in 18 of 48. Other single leads act in 57 of 104. In the comps, newcomers act in only 4 of 23. But 12 of the 18 newcomer watchers watch a reveal_or_twist. Across all first episodes a reveal puts the lead in the watcher's seat in 21 of 32, while a choice climax lets the lead act in 16 of 24 and a fight in 39 of 61.
Examples of watching a reveal: Another 1, Higurashi 1, The Devil Is a Part-Timer! 1, Durarara!! 1, From the New World 1.
Counter-examples (newcomers who act): Ghost Stories 1 (a cure: she leads the chant and orders her brother not to fear), BNA 1 (she throws herself between two sides and speaks up), Iruma-kun 1, One Piece 1, Ranma 1/2 1.
Why it works: a reveal lands when the newcomer sees it with us. A cure or a choice that the lead only watches reads as the lead being a camera.

### P5. A quiet lead always has a talker beside her; often the talker also carries the want.
READING, all 34 cards with a near-silent (10) or very passive (24) lead. The lead carries the talk aloud in 0 of 34. Someone else carries it in 26: a group in 15, a partner in 9, a mentor in 1, an outside narrator in 1. In the other 8 only the lead's inner voice talks. In 20 of 34 someone other than the lead also carries the goal the episode chases (a partner's plan, a group's deadline, a case, an intruder's agenda); in 14 the lead keeps her own want (`work_drive/quiet_want.txt`). The lead acts or helps about as often either way (9 of 20 against 7 of 14). COUNTED support: these episodes still run 14.1 (near-silent, 8 timed) and 14.3 (passive, 23 timed) lines a minute.
Examples: Mob Psycho 100 1 (the con-man boss talks; an on-screen counter shows what the boy holds in), Hyouka 1 (the girl's curiosity is the want; he gives one-word answers), Gurren Lagann 1 (Kamina says the dream; Simon digs), Kemono Friends 1 (Serval's chatter and plan), Durarara!! 1 (Kida's tour patter), Odd Taxi 1 (passengers and the radio talk).
Counter-example: To Your Eternity 1. The title lead cannot speak and the boy talks for two, but the boy dies, so the episode becomes his.
Why it works: the audience reads a quiet character through the people who bounce off her, and the talker supplies the jokes and the questions she cannot.

### P6. The quiet lead still chooses at the climax, with one gesture, not a speech.
READING plus COUNTED codes on the 34 quiet cards: the lead acts in 14 and helps in 2 (16 of 34), watches in 14. The acts I read are one physical act or one short decision, often after a stretch without dialogue.
Examples: Laid-Back Camp 1 (Rin chooses to help and shares her ramen), Mob Psycho 100 1 (he walks alone toward the danger; no dialogue for about half a minute), Usagi Drop 1 (the room goes quiet; Daikichi asks the child whether she wants to come home with him, against the room), K-On! 1 (a minute of music without dialogue, then her short decision to join), Kemono Friends 1 (a paper airplane draws the monster's gaze and Serval strikes), Hell Girl 1 (she unties a thread).
Non-lead silent characters also decide climaxes by a gesture: Demon Slayer 1 (the mute demon sister shields him instead of biting), Chainsaw Man 1 (the dog who only makes sounds offers the deal).
Counter-examples: Odd Taxi 1, Haibane Renmei 1, Ouran 1, Durarara!! 1, Tanaka-kun Is Always Listless 1 (the quiet lead watches).
Why it works: the audience has waited all episode for the silent one to move, so one visible choice weighs more than a speech.

#### Every episode-1 card with a near-silent (S) or very passive (P) lead, and how it copes (READING, 34 of 34 read)

| card | S/P | who talks | who carries the want | what the lead does at the climax (code) |
|---|---|---|---|---|
| Laid-Back Camp 1 | S | a calm how-to voice, then a chatty stranger | Rin (a quiet camp with a view) | chooses to help the stranded stranger, shares her ramen (acts) |
| Bocchi the Rock! 1 | S | her panicked inner voice; Nijika's orders | Nijika's band needs a guitarist tonight | plays the gig badly but stays on stage (acts) |
| The Disastrous Life of Saiki K. 1 (synopsis) | S | his own flat inner narration | Saiki (a plain life) | a gag set, no single climax (na) |
| Mob Psycho 100 1 | S | the con-man boss; an on-screen counter | the job and the boss | walks alone to the real spirit, settles it off-screen without dialogue (acts) |
| Kirby: Right Back at Ya! 1 (synopsis) | S | the frightened town and the sage | the town's wish for a saviour | beats the monster (acts) |
| Odd Taxi 1 | S | passengers, the radio, bar gossip | the case, not the driver | gets the call about the missing pills (watches) |
| Mieruko-chan 1 | S | her inner monologue | Miko, shown by never reacting | faces the haunted class and admits in her head she sees them (acts) |
| To Your Eternity 1 | S | the boy talks for both | the boy (reach the paradise) | stays by the dying boy and tries to feed him (fails) |
| Tanaka-kun Is Always Listless 1 | S | Ohta and classmates guess for him | Tanaka (least effort) | the supposed love sickness turns out to be a toothache (watches) |
| My Neighbor Seki 1 | S | her inner commentary; Seki is fully silent | Yokoi (follow the lesson) | braces for the domino finale (watches) |
| K-On! 1 | P | the other three girls | the club's April deadline | a minute of music, then her short decision to join (acts) |
| Aggretsuko 1 | P | an inner song in subtitles; office talkers | Retsuko (survive the day) | death-metal karaoke (acts) |
| Puella Magi Madoka Magica 1 | P | friends, Homura, Mami | Homura's warning, the creature's call | Mami fights; Madoka is rescued (watches) |
| Wonder Egg Priority 1 | P | the delinquent partner, on the run | Ai, shown as care for the Egg | protects a stranger girl (acts) |
| Paranoia Agent 1 | P | detectives, TV, message boards | the pressure on her | a second assault happens (watches) |
| Kemono Friends 1 | P | Serval | Serval's library plan | a paper airplane draws the monster's gaze; Serval strikes (helps) |
| Durarara!! 1 | P | Kida's tour patter | Mikado, said once in narration | sees the headless rider (watches) |
| Welcome to Demon School! Iruma-kun 1 | P | the demon grandfather; cutaway narrators | Iruma (stay unnoticed) | a panic throw beats the top student (acts) |
| Welcome to the N.H.K. 1 | P | his own narration | Satou (keep his room safe) | hears the girl's offer (watches) |
| Haibane Renmei 1 | P | the older girls | the older girls, then her questions | Reki holds on through the wing night (watches) |
| Dennou Coil 1 | P | the local girl | the case gives the tour a goal | a forced retreat (fails) |
| Dusk Maiden of Amnesia 1 | P | another girl's club diary | the club's rumour case | the club finds the ghost's name carved on a marker (watches) |
| Sonny Boy 1 | P | the group chat and the class leader | the class's rule-making | the vote; nobody can go back (watches) |
| Kaiba 1 | P | strangers who know his body | others using his body; a helper | carried through the gate as luggage (watches) |
| YuruYuri 1 | P | the club | Akari (to stand out) | her new persona is cut off by an arrival (fails) |
| Hyouka 1 | P | Chitanda and Satoshi | Chitanda's curiosity | solves the puzzle in a quiet speech (acts) |
| Usagi Drop 1 | P | the relatives | the room's question about the child | asks the child to come home with him, against the room (acts) |
| Beastars 1 | P | gossip and club politics | the murder and the club | an instinct chase corners the rabbit (acts) |
| Ouran High School Host Club 1 | P | the hosts | the debt | the club defends her (watches) |
| Hidamari Sketch 1 | P | her friends and the teacher | the forgotten assignment | quiet comic reveals (watches) |
| Tengen Toppa Gurren Lagann 1 | P | Kamina | Kamina's dream of the surface | the drill appears as he wants power; they bore through (acts) |
| FLCL 1 | P | his flat narration; Haruko | Haruko's intrusion | Haruko knocks the robot back (watches) |
| One-Punch Man 1 | P | monsters' speeches; a TV voice | none clear | one punch (acts) |
| Hell Girl 1 | P | classmates' rumour; the ritual speech | the bullying | unties the thread (helps) |

What the 34 share: the talker is never the lead aloud; the lead who acts does one thing with the body (help, play, walk toward, throw, untie, ask one question); the leads who watch are mostly in mysteries or slow slice of life, where watching is the point.

### P7. The A-part is a chain pulled by one device, not a list of meetings.
READING, 68 cards. In 52 of 68 one device pulls the A-part beats: an errand or object 15, a question 10, an arrival 8, a debt after a mishap 6, a growing danger 6, a rule that bites 4, a clock 3. For newcomers, 26 of 34. Only 16 of 68 are a routine day or a tour.
Examples: Dennou Coil 1 (a missing-pet case gives the tour of the town a goal), BNA 1 (a stolen wallet pulls her through the festival), Ghost Stories 1 (the cat runs into the forbidden building), Squid Girl 1 (a broken wall turns the invader into a worker), Ouran 1 (a broken vase), K-On! 1 (club members needed by the end of April).
Counter-examples: Higurashi 1 and Haibane Renmei 1 are a calm day, but each plants one object or question that the second half pays (the doll in the junkyard; the name from the dream). Durarara!! 1 is a guided tour held together by a list of warnings.
Why it works: when each scene hands over what the next scene needs, the order cannot be shuffled and the audience leans forward.

### P8. The first obstacle is the lead's lack, a refusal, a rule or a secret.
READING, 68 cards: lack 13, rule 12, refusal 11, secret 9. For newcomers (34): lack 8, refusal 7, secret 6, rule 5.
Examples (secret or refusal): Higurashi 1 (a friend says she does not know about the old events), Another 1 (he is told to stay away from the girl), Usagi Drop 1 (nobody says who the child is), Squid Girl 1 (nobody takes her seriously), Arakawa Under the Bridge 1 (she refuses every gift).
Counter-example: Laid-Back Camp 1 (the first obstacle is weather: clouds hide the mountain).
Why it works: an obstacle that comes from the town's own habit teaches the town and blocks the lead in the same beat.

### P9. A taboo is taught in layers: a legend, then people avoiding it, then one breach.
READING, 6 of 68 cards teach a rule by showing people avoid it: Another 1, Higurashi 1, Usagi Drop 1, Paranoia Agent 1, The Promised Neverland 1, Mieruko-chan 1. COUNTED support: a legend or rule in the cold open is the top avant job of comp first episodes (18 of 68); a rule shown by someone breaking it and paying is coded in 24 of 162.
Examples: Another 1 (a narrated legend, then classmates' evasions, then one warning from the girl), Paranoia Agent 1 (a montage of strangers dodging blame), The Promised Neverland 1 (the forbidden gate is routine; a friend's doubt; the children break the rule at the middle and see the truth), Ghost Stories 1 (the rule sits in the late mother's diary, read aloud in the chase).
Counter-examples: Kemono Friends 1 and Sonny Boy 1 state the rule plainly, right before it is tested.
Why it works: an audience learns a taboo fastest by watching people flinch, and the flinch makes the rule feel dangerous before anyone breaks it.

### P10. A first episode makes us remember about five people and parks the rest.
READING, 68 cards: median 5 (quartiles 4 to 6); 54 of 68 have six or fewer.
How the rest are parked (cards I read that show it): one early gathering in one room, at least 7 (Higurashi 1, Angel Beats! 1, Haibane Renmei 1, From the New World 1, K-On! 1, Sayonara Zetsubou Sensei 1, Ouran 1); a guide names or points out people as they pass, at least 4 (Durarara!! 1, Kemono Friends 1, Hakumei and Mikochi 1, Higurashi 1); a contest, a festival or caption cards give each one trait, 4 (Tamagotchi! 1, BNA 1, Zombie Land Saga 1, where five bandmates lie asleep on caption cards, Sayonara Zetsubou Sensei 1); a second wave held until after the midpoint, at least 5 (Ghost Hunt 1, Gabriel DropOut 1, Iruma-kun 1, Ouran 1, Sayonara Zetsubou Sensei 1).
Counter-examples: Kaiba 1 and Sailor Moon 1 (9 each), Ghost Hunt 1, Tamagotchi! 1 and Odd Taxi 1 (8 each). Each gives the extras one trait and no want.
Why it works: an audience can hold about five new faces with a want each; past that, faces blur into a crowd.

### P11. A thing in the lead's hands, or a gauge on screen, can carry a wordless want.
READING, 4 of 68 cards: Wonder Egg Priority 1 (the Egg cared for like a pet), Tengen Toppa Gurren Lagann 1 (the drill on a cord round his neck, and the machine he dug up and wants to show), Dragon Ball 1 (the keepsake ball), Mob Psycho 100 1 (an on-screen counter of what he holds in). Small count, but Wonder Egg Priority 1 is the closest match to our egg.
Counter-example: Laid-Back Camp 1 carries a quiet want with no object, only routine and place.
Why it works: an object gives a wordless lead something to protect, offer and refuse to give up, so the want is always in frame.

## 4. Rules for our pilot

Our timeline: cold open 0:00 to 1:40, title 1:40 to 3:18, Act One 3:18 to 8:38, Act Two 8:38 to 12:53, Act Three 12:53 to 17:08, Act Four 17:08 to 21:03, then tag, credits, button.
Minute mapping is my estimate. Episode 1 has a measured median cold open of 100 s (n=98) and opening song gap of 93 s, and a median of 5 listed A-part beats before a midpoint near the middle. So one A-part beat is roughly 1.5 to 2 minutes, A1 ends near 5:00 and A3 near 8:30.

1. **Put Sunny's want on screen by 5:00, through the egg.** From the moment they take the egg they keep it warm and safe and look for a place where they and the egg can stay; we see it in their hands (tucks it in their coat, shields it in the crowd, will not set it down).
   Evidence: want shown by action in 143 of 162, and newcomers' wish to belong is shown by action in 13 of 13; want on screen by the first A-part beat in 35 of 68 read.
   Where: cold open (the egg waits "for whoever's next") into Act One's first beat.
   Change: fixes "the lead wants nothing we can see for the first third"; the egg hand-off becomes the inciting beat and her want is to belong, with the egg.

2. **Have Sunny try for it and be turned away at least twice by 8:38.** Each try is a wordless offer (they show the egg, point at a warm spot, at the Wall) and each resident dodges.
   Evidence: want on screen by the third A-part beat in 54 of 68 read; newcomers' first obstacles are lack, refusal or secret in 21 of 34 read.
   Where: Act One.
   Change: the stall scenes become attempts, not introductions; the first obstacle is the town's habit of not answering.

3. **Give Sunny one talker for all of Act One and the fog: the child, as their self-appointed guide.** The child explains, asks out loud what Sunny points at, and names the town as they walk. Write toward 14 to 17 lines a minute.
   Evidence: in 0 of 34 read quiet-lead episodes does the lead carry the talk aloud (others carry it in 26, the lead's inner voice in 8), and they still run a median 14.1 to 14.3 lines a minute; newcomer-led first episodes run 17.7 (n=43); only 4 of 142 timed first episodes fall under 10, and our 7 is below the lowest of 427 timed cards.
   Where: Act One, the fog.
   Change: roughly doubles the line rate without giving Sunny a line, and sets up the child who reads the name at the climax.

4. **Let the talker say Sunny's want out loud once, after we have seen it, before 8:38.** One line from the child that names what Sunny is after.
   Evidence: in 20 of 34 read quiet-lead episodes someone other than the lead carries the goal the episode chases (Hyouka 1, Gurren Lagann 1, K-On! 1, Kemono Friends 1, Bocchi the Rock! 1), but the lead's own want still has to be seen first (rule 1).
   Where: Act One.
   Change: the audience hears the want named without Sunny breaking their silence.

5. **Make Sunny's questions gestures, and the town's flinch the answer.** They point at the Wall, at the bleeding letter, at the dark half of the park; the child asks aloud; the resident changes the subject, paints over, or laughs too loud.
   Evidence: newcomer_asks is the device that most sets newcomer leads apart (16 of 48 against 10 of 114).
   Where: Act One.
   Change: replaces silent stall visits with question-and-dodge beats, each a joke.

6. **Teach "we do not mention it" in three layers by 8:38: the storybook legend (keep it before the title), at least three dodges at the stalls, then one breach with a cost.**
   Evidence: a legend or rule in the cold open is the top avant job of comp first episodes (18 of 68); taboos are taught by showing people avoid them in 6 of 68 read; a breach with a cost teaches the rule in 24 of 162.
   Where: cold open, Act One, the fog.
   Change: the rule is learned by watching people flinch, not stated; the breach becomes the hinge into the fog.

7. **Chain the stall scenes with one errand, so each stall hands Sunny what the next one needs, and the chain ends at the Wall at nine.** The errand can serve the egg (a basket, a warm cloth, a lantern to see by); a stall that hands on nothing is cut or merged.
   Evidence: one device pulls the A-part in 52 of 68 read (errand 15, question 10, arrival 8, debt 6, danger 6, rule 4, clock 3); newcomers 26 of 34 (Dennou Coil 1, BNA 1, Ghost Stories 1).
   Where: Act One.
   Change: fixes "the stall scenes could play in any order".

8. **Name at most five residents with a beat of their own: the Mayor, the child, the baker, the band leader, the priest.** The other residents appear as walk-by gags the child names in a few words each, or in one group shot when the Giggle opens, or wait for later episodes. One economy to consider: make the child the baker's child, so the recipe tin is family.
   Evidence: median cast 5, quartiles 4 to 6, in 68 read, with 54 of 68 at six or fewer; extras are parked in one gathering (at least 7 of 68), by a guide's walk-by (at least 4), by a contest, festival or caption card (4), or held to the second half (at least 5).
   Where: Act One.
   Change: fixes "a dozen characters in five minutes".

9. **Make the fog answer a breach that Sunny's want caused, at about 8:30.** At nine, Sunny's gesture with the egg toward the Wall (or the old letter showing through at their touch) is the first time anyone "mentions" the other side, and the knock answers it.
   Evidence: the newcomer's own mishap starts the plot in the debt chains I read (Squid Girl 1, Ouran 1, Ghost Hunt 1; debt chains 6 of 68), and a broken rule turns the middle in Ghost Stories 1, The Promised Neverland 1 and Another 1.
   Where: end of Act One, the fog.
   Change: fixes "nothing in the present causes the fog", and gives Sunny a stake in the cure.

10. **At the cure, let Sunny make the one choice the town refuses: they take the name from the tin and give it to the child to read, in front of the Mayor, against the room.** Their act decides it; the child finishes it out loud.
    Evidence: newcomers watch in 18 of 48, but 12 of those watch a reveal, and our climax is a cure; leads act in 16 of 24 choice climaxes; quiet leads act or help in 16 of 34 read, by one gesture (Usagi Drop 1, Kemono Friends 1, Hell Girl 1, Laid-Back Camp 1).
    Where: the cure, Act Four.
    Change: fixes "the lead only watches at the climax"; holding the sheet up becomes a choice made against the Mayor.

11. **Clear the dialogue for 20 to 40 seconds around Sunny's act.**
    Evidence: the longest silence in a first episode has a median of 34.5 s (quartiles 23.1 to 45.1, n=142); K-On! 1, Mob Psycho 100 1 and Usagi Drop 1 put the quiet lead's decision right after a stretch without words.
    Where: the cure.
    Change: gives the climax its held moment without a speech.

12. **Let the first ending after the cure answer Sunny's want: they have a place.** The egg hatching in their hands can be that image; endings that do not pay their want are cut or moved to the tag.
    Evidence: new_normal is the most common newcomer ending (14 of 48, against 20 of 114 for other leads), and goes with a lead who acts in 17 of 34.
    Where: the ending, the tag.
    Change: helps with "seven endings in a row" by naming which ending is the real one.

## 5. What does not transfer, and why

1. **Inner voice as the talker.** 8 of 34 quiet-lead episodes let the lead talk inside her head (Bocchi the Rock! 1, Mieruko-chan 1, My Neighbor Seki 1). Sunny never speaks; a voice-over would break their silence and the pet's single beep. Use an outside talker.
2. **The newcomer who asks aloud.** The most newcomer-specific device (16 of 48) needs a voice. Only the gesture-plus-talker version transfers.
3. **Watching a reveal as the climax.** 12 of 18 newcomer watchers watch a reveal (Another 1, Higurashi 1). These are mystery openers that end on a question. Our climax is a cure that must close the episode, so the lead's hand has to be on it.
4. **The spoken dream.** Pokemon 1 and One Piece 1 have the lead shout the want (spoken in 14 of 162). Not open to Sunny.
5. **Withholding the rule.** Madoka Magica 1 teaches no rule at all (withheld in 13 of 162). A comedy of dodges needs the audience in on the taboo, or the dodges are not jokes.
6. **A partner who owns the whole episode.** In To Your Eternity 1 and Kirby: Right Back at Ya! 1 the boy or the town carries the want from start to end. Borrow the talker, not the hand-over; Sunny must keep their own want.
7. **An opener with no climax.** Ghost Hunt 1 is part one of three and has no true climax. Our pilot must close.

## 6. Limits of this evidence

- The 18 codes are one model coder's judgements on cards that are themselves summaries. The want_shown_by code never uses "others tell" or "not shown" on episode 1, which suggests the coder defaulted to "action".
- My reading codes (want beat, talker, first obstacle, cast count, chain device, quiet lead) come from one reader. The first pass on all 162 was made by the stopped attempt; I checked 68 and changed 4. There is no second coder.
- Beat positions are list positions in the card, not minutes. The minute mapping in section 4 is an estimate.
- 19 of 162 episode-1 cards stand on synopses and carry no timing. Some of my examples stand on synopses: Kirby: Right Back at Ya! 1, Shadows House 1, Hamtaro 1, Hakumei and Mikochi 1, Rilakkuma and Kaoru 1, The Disastrous Life of Saiki K. 1, Tamagotchi! 1.
- Lines per minute counts subtitle lines, which can merge or split speech and include signs. Our "7 lines a minute" may be counted differently, so treat the gap as large but not exact.
- The cast count depends on how many people the card writer named.
- The corpus leans to the 2010s (86 of 162 first episodes) and to school and comedy shows. It has few adult comedies with a silent lead, and the "closest comps" are a judgement call.
- The quiet-lead list came from the first-pass codes plus a keyword search. Unread cards may hold a few more.
- Sound notes are sparse; I did not use them.
