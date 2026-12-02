# Lens: the technique bank

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Status: skeleton with count tables. Sections are filled below as the work goes on.

## 1. The question

(being filled)

## 2. What the numbers say

Every number below was counted with Python from `digest/lens_techniques.jsonl` (via `work_techniques/flat.json`, checked equal to it),
`digest/codes.csv` and the shard cards. Family counts are from the keyword pass plus reading corrections (see section 3).

### T1. The base (all techniques in the extract)

| Base | cards | techniques |
|---|---|---|
| all | 482 | 1427 |
| episode 1 | 162 | 482 |
| episodes 2-3 | 320 | 945 |
| on subtitles (S) | 427 | 1275 |
| on synopsis (Y) | 54 | 149 |
| closest comps | 203 | 597 |
| closest comps, episode 1 | 68 | 202 |

### T2. Families by frequency (base: techniques; a technique has one family)

| # | Family | all (N=1427) | ep 1 (N=482) | ep 2-3 (N=945) | on subs (N=1275) | comps (N=597) | comps ep 1 (N=202) | cards with one (N=482) |
|---|---|---|---|---|---|---|---|---|
| 1 | OPEN: Cold open and the first minute | 127 (9%) | 62 (13%) | 65 (7%) | 123 (10%) | 54 (9%) | 30 (15%) | 126 |
| 2 | EXPO: Exposition folded into an activity (tour, lesson, game, pitch) | 121 (8%) | 53 (11%) | 68 (7%) | 110 (9%) | 58 (10%) | 25 (12%) | 118 |
| 3 | ENDING: Ending image and final beat | 106 (7%) | 24 (5%) | 82 (9%) | 91 (7%) | 47 (8%) | 10 (5%) | 105 |
| 4 | HOOK: Hook, cliffhanger, tag, preview | 85 (6%) | 29 (6%) | 56 (6%) | 80 (6%) | 30 (5%) | 7 (3%) | 83 |
| 5 | INTRO: Cast economy: introduce each by one trait in action | 81 (6%) | 23 (5%) | 58 (6%) | 65 (5%) | 37 (6%) | 8 (4%) | 76 |
| 6 | THREAT: Monster, villain and threat design | 77 (5%) | 18 (4%) | 59 (6%) | 69 (5%) | 40 (7%) | 12 (6%) | 71 |
| 7 | MYSTERY: Information control: secrets, withheld answers, the audience knows more | 58 (4%) | 15 (3%) | 43 (5%) | 55 (4%) | 27 (5%) | 5 (2%) | 56 |
| 8 | ESCAL: Set pieces: escalation, clocks, chases | 57 (4%) | 13 (3%) | 44 (5%) | 51 (4%) | 20 (3%) | 4 (2%) | 55 |
| 9 | PACE: Rhythm: silence, held beats, hard cuts, montage | 56 (4%) | 22 (5%) | 34 (4%) | 53 (4%) | 21 (4%) | 10 (5%) | 55 |
| 10 | FORMAT: Episode format: segments, A/B plots, recap, act breaks | 54 (4%) | 11 (2%) | 43 (5%) | 48 (4%) | 28 (5%) | 4 (2%) | 52 |
| 11 | PLANT: Plant and pay off (object, prop, line) | 52 (4%) | 16 (3%) | 36 (4%) | 46 (4%) | 21 (4%) | 7 (3%) | 52 |
| 12 | NARR: Narrator, caption, storybook, text on screen | 48 (3%) | 29 (6%) | 19 (2%) | 46 (4%) | 18 (3%) | 13 (6%) | 44 |
| 13 | TITLE: Where the title and the songs sit | 46 (3%) | 26 (5%) | 20 (2%) | 45 (4%) | 22 (4%) | 13 (6%) | 45 |
| 14 | RGAG: Repeat with a change: running gag, callback, rule of three, replay | 44 (3%) | 11 (2%) | 33 (3%) | 39 (3%) | 23 (4%) | 4 (2%) | 43 |
| 15 | WANT: The lead's want made visible early | 43 (3%) | 13 (3%) | 30 (3%) | 33 (3%) | 17 (3%) | 5 (2%) | 40 |
| 16 | RITUAL: Ritual, cure, naming, procedure | 36 (3%) | 10 (2%) | 26 (3%) | 31 (2%) | 13 (2%) | 2 (1%) | 36 |
| 17 | COMIC: Comic mechanics: gap, wordplay, parody, gag build | 36 (3%) | 9 (2%) | 27 (3%) | 34 (3%) | 14 (2%) | 4 (2%) | 35 |
| 18 | STRAIGHT: Play it straight: sincerity inside the comedy | 35 (2%) | 14 (3%) | 21 (2%) | 32 (3%) | 10 (2%) | 4 (2%) | 35 |
| 19 | CALM: Horror treated as routine (calm, deadpan, bureaucracy) | 32 (2%) | 12 (2%) | 20 (2%) | 30 (2%) | 16 (3%) | 7 (3%) | 32 |
| 20 | CAUSE: Cause and cost: an act sets off the trouble; the rule shows by its price | 29 (2%) | 16 (3%) | 13 (1%) | 23 (2%) | 8 (1%) | 6 (3%) | 28 |
| 21 | CLIMAX: Climax decided by the lead's own act or choice | 29 (2%) | 7 (1%) | 22 (2%) | 22 (2%) | 8 (1%) | 2 (1%) | 29 |
| 22 | WORDLESS: Wordless image and gesture carry the story | 26 (2%) | 7 (1%) | 19 (2%) | 25 (2%) | 7 (1%) | 1 (0%) | 26 |
| 23 | NONE: not placed | 26 (2%) | 5 (1%) | 21 (2%) | 21 (2%) | 9 (2%) | 1 (0%) | 26 |
| 24 | FOIL: Foil and partner: the pairing that makes scenes | 25 (2%) | 10 (2%) | 15 (2%) | 17 (1%) | 10 (2%) | 2 (1%) | 24 |
| 25 | TONE: Tone switch: cute frame, wrong detail, joke against horror | 24 (2%) | 9 (2%) | 15 (2%) | 20 (2%) | 12 (2%) | 6 (3%) | 24 |
| 26 | TWIST: Reveal, reversal, subverted expectation | 24 (2%) | 5 (1%) | 19 (2%) | 22 (2%) | 11 (2%) | 3 (1%) | 23 |
| 27 | MUSIC: Music and song inside the story | 18 (1%) | 7 (1%) | 11 (1%) | 17 (1%) | 10 (2%) | 5 (2%) | 18 |
| 28 | TOWN: The community: crowd, public event, festival | 18 (1%) | 3 (1%) | 15 (2%) | 16 (1%) | 5 (1%) | 2 (1%) | 17 |
| 29 | ECHO: Bookend, mirror, visual echo | 14 (1%) | 3 (1%) | 11 (1%) | 11 (1%) | 1 (0%) | 0 (0%) | 14 |

### T3. Codes that bear on our weak points (codes.csv)


**How the lead's want is shown, episode 1** (base: 162 cards)

| code | n | share |
|---|---|---|
| action | 143 | 88% |
| spoken | 14 | 9% |
| narration | 5 | 3% |

**What the lead does at the climax, episode 1** (base: 162 cards)

| code | n | share |
|---|---|---|
| acts | 74 | 46% |
| watches | 41 | 25% |
| fails | 18 | 11% |
| na | 16 | 10% |
| helps | 13 | 8% |

**What the lead does at the climax, comps episode 1** (base: 68 cards)

| code | n | share |
|---|---|---|
| acts | 24 | 35% |
| watches | 21 | 31% |
| fails | 11 | 16% |
| na | 6 | 9% |
| helps | 6 | 9% |

**Last story beat before the ending song, episode 1** (base: 162 cards)

| code | n | share |
|---|---|---|
| gag_button | 45 | 28% |
| new_normal | 34 | 21% |
| quiet_image | 24 | 15% |
| cliffhanger | 19 | 12% |
| vow_or_setting_out | 17 | 10% |
| ominous_hint | 14 | 9% |
| other | 9 | 6% |

**Scene after the ending song, episode 1** (base: 162 cards)

| code | n | share |
|---|---|---|
| none | 67 | 41% |
| preview_only | 55 | 34% |
| gag_button | 22 | 14% |
| sting_or_reveal | 8 | 5% |
| other | 5 | 3% |
| epilogue | 5 | 3% |

**How the rule is taught, episode 1** (base: 162 cards; a card can carry two codes)

| code | n | share |
|---|---|---|
| gag_demonstrates | 61 | 38% |
| narrator_or_text | 61 | 38% |
| mentor_explains | 58 | 36% |
| newcomer_asks | 26 | 16% |
| shown_by_breaking | 24 | 15% |
| discovered_by_lead | 21 | 13% |
| withheld | 13 | 8% |
| none_needed | 9 | 6% |

**Setups and pay-offs, episode 1** (base: 162 cards; a card can carry two codes)

| code | n | share |
|---|---|---|
| line_returns | 76 | 47% |
| object_returns | 74 | 46% |
| promise_kept_or_broken | 64 | 40% |
| running_gag_tops | 32 | 20% |
| skill_or_rule_used | 24 | 15% |
| visual_echo | 17 | 10% |
| none | 3 | 2% |

**First dark or wrong signal, episode 1** (base: 162 cards)

| code | n | share |
|---|---|---|
| first_third | 63 | 39% |
| cold_open | 38 | 23% |
| none | 34 | 21% |
| middle | 25 | 15% |
| last_third | 2 | 1% |

**Job of the cold open, episode 1** (base: 162 cards)

| code | n | share |
|---|---|---|
| none | 49 | 30% |
| world_narration | 27 | 17% |
| everyday_intro | 22 | 14% |
| inciting_incident | 20 | 12% |
| unknown | 11 | 7% |
| gag_sketch | 9 | 6% |
| mystery_image | 7 | 4% |
| other | 7 | 4% |
| mood_or_scenery | 6 | 4% |
| flashforward | 4 | 2% |

**Newcomer leads, episode 1: want shown by x lead agency** (base: episode 1 cards with lead_type newcomer)

N = 48

| want shown by | acts | helps | watches | fails | na | total |
|---|---|---|---|---|---|---|
| action | 14 | 1 | 17 | 7 | 4 | 43 |
| narration | 0 | 0 | 1 | 0 | 0 | 1 |
| spoken | 1 | 1 | 0 | 2 | 0 | 4 |

**Ending kind by dark level, episode 1** (base: 162 episode 1 cards)

| ending | none | hint | threat | death_or_gore |
|---|---|---|---|---|
| gag_button | 16 | 8 | 15 | 6 |
| new_normal | 7 | 9 | 14 | 4 |
| quiet_image | 7 | 5 | 4 | 8 |
| cliffhanger | 1 | 2 | 12 | 4 |
| vow_or_setting_out | 1 | 2 | 6 | 8 |
| ominous_hint | 0 | 3 | 6 | 5 |
| other | 2 | 3 | 2 | 2 |

### T4. Talk density and silence, per card (shards, subtitle timing)

| Base | n with timing | lines/min median | lines/min q1 | cards at or under 10 lines/min | longest silence median (s) |
|---|---|---|---|---|---|
| all | 427 | 16.6 | 14.3 | 9 of 427 | 29.4 |
| episode 1 | 142 | 16.1 | 13.9 | 4 of 142 | 34.5 |
| comps episode 1 | 58 | 16.1 | 13.6 | 2 of 58 | 34.2 |


## 3. Patterns (technique families)

(being filled)

## 4. Rules for our pilot

(being filled)

## 5. What does not transfer, and why

(being filled)

## 6. Limits of this evidence

(being filled)
