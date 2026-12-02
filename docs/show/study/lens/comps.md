# Lens: the closest comps, read deeply

_Copied from the study's working folder on 2026-12-02. Sunny's pronoun corrected to "they" (canon: `docs/show/SERIES_OVERVIEW.md` Appendix B) where a report had "she"._

Lens report for the pilot rewrite of "BOREagotchi TIME! in HELLVILE PARK...", episode 101 "Mingle Night".
Sources: codes.csv, stats.md/json, the lens extract (69 cards of the 23 nearest comps), and 11 more comp cards from the shards (the ritual climaxes).
Every number below comes from a count run with Python on those files. Scripts and my reading codes are in `lens/work_comps/` (tables.py, more.py, more2.py, notes.py, table.py, rit.py).

## 1. The question

The comps are the series closest to our show: a cute, comic or everyday surface over horror, death or a secret, often in a small community with a rule nobody says aloud.
How do their first episodes place the wrong thing, treat the people who keep the secret, use the lead and children near horror, stage a cure or a naming, and end; and which of these moves can rebuild "Mingle Night" inside our PG-21 limits?

## 2. What the numbers say

**Bases.** codes.csv has 482 cards (162 series, episodes 1 to 3). 203 cards of 68 series carry comp = 1 ("comps"); 279 cards of 94 series are "the rest".
Episode 1 alone: 68 comps, 94 rest. "Deep 23" = the 23 comp series whose full cards are in this lens's extract (69 cards: 23 episode-1 cards read in full, 46 episode-2 and 3 cards read by their key fields).
Of the 203 comp cards, 176 stand on subtitles and 27 on synopses. In the deep 23, four series are synopsis-only (Toilet-Bound Hanako-kun, Shadows House, Tamagotchi!, Kirby: 12 of 69 cards).

### 2.1 Where comps differ from the rest (episode 1)

Base: episode-1 cards; comps n = 68, rest n = 94. Multi-code dimensions (shift, exposition) can pass 100%.

| Code (dimension) | Comps ep 1 | Rest ep 1 | Reading |
|---|---|---|---|
| No dark at all (dark_level none) | 2 of 68 (3%) | 32 of 94 (34%) | almost every comp shows something dark in episode 1 |
| First wrong signal in the cold open (first_wrongness) | 24 of 68 (35%) | 14 of 94 (15%) | comps warn early |
| First wrong signal by the first third (cold open + first third) | 57 of 68 | 44 of 94 | |
| Cold open is a legend, narrator or storybook (avant_job world_narration) | 18 of 68 (26%) | 9 of 94 (10%) | our cold open is the comp norm |
| Wrong detail in a cute frame (shift) | 15 of 68 (22%) | 6 of 94 (6%) | the comps' main shift |
| Calm reaction to horror (shift) | 18 of 68 (26%) | 12 of 94 (13%) | the paint-over as a joke |
| Slow dread build (shift) | 11 of 68 (16%) | 4 of 94 (4%) | |
| Gag undercuts dark (shift) | 22 of 68 (32%) | 27 of 94 (29%) | no difference |
| Rule withheld on purpose (exposition) | 10 of 68 (15%) | 3 of 94 (3%) | |
| Rule shown by someone breaking it (exposition) | 9 of 68 (13%) | 15 of 94 (16%) | no comp advantage |
| Mentor explains (exposition) | 31 of 68 (46%) | 27 of 94 (29%) | |
| Ending: ominous hint | 11 of 68 (16%) | 3 of 94 (3%) | the comps' signature ending |
| Ending: cliffhanger | 10 of 68 (15%) | 9 of 94 (10%) | |
| Ending: gag button | 15 of 68 (22%) | 30 of 94 (32%) | |
| Ending: new normal | 16 of 68 (24%) | 18 of 94 (19%) | |
| Climax: ritual or cure | 5 of 68 (7%) | 0 of 94 (0%) | comp-only |
| Climax: reveal or twist | 17 of 68 (25%) | 15 of 94 (16%) | |
| Climax: fight or chase | 30 of 68 (44%) | 31 of 94 (33%) | |
| Lead acts at the climax | 24 of 68 (35%) | 50 of 94 (53%) | comp leads act less |
| Lead watches at the climax | 21 of 68 (31%) | 20 of 94 (21%) | |
| Lead is a newcomer | 23 of 68 (34%) | 25 of 94 (27%) | |
| Lead is ordinary-to-chosen | 21 of 68 (31%) | 19 of 94 (20%) | |
| Want shown by action (want_shown_by) | 59 of 68 (87%) | 84 of 94 (89%) | a mute lead is normal here |

Across all three episodes the same signature holds: ominous hint 34 of 203 comp cards (17%) against 7 of 279 (3%); ritual or cure 14 of 203 against 4 of 279; withheld 17 of 203 against 7 of 279.

### 2.2 Cross-tabs that matter for our lead and our climax

| Cross-tab (base) | Result |
|---|---|
| Newcomer leads, comps ep 1 (n = 23): climax agency | watches 10, fails 5, acts 4, na 3, helps 1 |
| Newcomer leads, rest ep 1 (n = 25): climax agency | acts 11, watches 8, fails 4, na 1, helps 1 |
| Comps, all episodes: reveal-or-twist climaxes (n = 48) | the lead watches in 25 |
| Comps, all episodes: fight-or-chase climaxes (n = 64) | the lead acts in 34 |
| Comps, all episodes: ritual-or-cure climaxes (n = 14) | acts 7, watches 4, helps 2, fails 1 |
| Comps, all episodes: ritual-or-cure endings (n = 14) | ominous hint 5, quiet image 5, new normal 2, gag 1, other 1 |
| Comps ep 1: ominous-hint endings (n = 11) by dark level | threat 5, death or gore 3, hint 3 |
| Comps ep 1: a story scene after the credits (gag, sting or epilogue) | 12 of 68 (rest: 23 of 94) |

### 2.3 Timing (subtitle-grounded cards only)

| Measure | Comps ep 1 | Rest ep 1 | Our script |
|---|---|---|---|
| Dialogue lines per minute, median (quartiles) | 16.1 (13.6 to 17.8), n = 58 | 16.1 (14.0 to 18.6), n = 84 | about 7 |
| Longest silence outside the songs, median | 34.2 s, n = 58 | 34.7 s, n = 84 | not measured |
| First line of dialogue, median | 14.9 s, n = 59 | 21.1 s, n = 84 | |
| Scenes per episode, median | 13, n = 58 | 16, n = 84 | about 10 stall scenes in Act One alone |
| Cold open length when present, median | 100 s, n = 41 | 96.5 s, n = 56 | 100 s |

* The slowest measured episode in the whole corpus runs 7.9 lines a minute (stats.md, n = 427). Only 9 of 426 subtitle cards run at 10 or fewer. Our 7 is below every measured episode.
* The quietest comp first episodes: Chainsaw Man 8.5, Girls' Last Tour 9.8, Hell Teacher Nube 10.5, Mieruko-chan 10.7, To Your Eternity 11.4, Hell Girl 11.9 (n = 58).
* Cold open length by family (deep 23, episode 1, subtitle cards; my family reading, section 3.2): B family median 38 s (n = 5: Squid Girl 23, Dropkick 37, Nube 38, Dorohedoro 126, Mieruko-chan 187); Aw family 120 s (n = 6); Ab family 66 s (n = 5, one without a cold open); S family 262 s (n = 2).
* Ritual comps hold a little more silence: longest silence median 32.5 s (n = 11) against 29.6 s for the other comp cards (n = 164). The gap is small.
* Song length is not a problem for us: the opening-song gap median is 93 s (85 to 101, n = 306); our title runs 98 s.

### 2.4 My reading codes over the deep 23 (episode 1, read in full)

READING, base 23 episode-1 cards. Definitions in `work_comps/notes.py`.

| Question | Counts |
|---|---|
| Family (3.2) | B on the table, played for comedy 8; Aw hidden from the lead, audience warned in the cold open 7; Ab hidden, no warning 5; S on the table, played straight 2; N no dark 1 |
| Audience shown something dark in the cold open | 16 of 23 (the codes say 12 of 23; the 4 differences are cold opens that state a dark premise calmly: Dropkick, Hanako-kun, Wonder Egg Priority, Summer Time Rendering) |
| Rule reaches us mainly through what people will not say or see | 5 of 23 (Another, School-Live!, Higurashi, Princess Tutu, Madoka) |
| Last story beat is one image or one line | 18 of the 22 whose card gives the ending (two beats 3, three beats 1) |
| Who keeps the secret | frightened or kind 8; villain 6; comic fool 3; the lead herself 1; no secret 5 |
| Minors near horror | none near harm 12; threatened then saved 4; lost off screen 2; hurt, killed or shown dead on screen 5 |
| Where the one big image sits | climax 13; last shot 5; cold open 3; first half 2 |
| Trouble set off by an act in the present | 13 of 23 |
| How the wider cast is introduced | one shared event 10; small cast 8; one by one 4; a guide on a walk 1 |
| Lead's want visible by the second beat after the title | 15 of 23 (6 already in the cold open) |

A rough code-only proxy for the families (dark early plus a gag or calm shift = B; withheld, late or dread shifts = A) splits the 68 comp first episodes into A 30, B 28, S 8, N 2. It agrees with my reading on 17 of 23. It misses mostly on comic-horror shows that also code dread shifts (Mieruko-chan, Hell Teacher Nube, Toilet-Bound Hanako-kun). Treat it as a hint, not as a count of families.

## 3. Patterns

### 3.1 The 23 deep comps, one row each

First episode of each. Cold-open windows are measured from the subtitle song gaps. Later beats are placed in a third of the story time by their order on the card (the cards do not time them), so read them as early, middle or late, not as minutes. S = subtitle card, Y = synopsis card. Family codes are explained in 3.2.

| Comp | Surface | Truth | First wrong signal (beat; cold open measured) | First real horror | Who knows the secret | What the lead wants | Episode 1 in one line | How it ends | Family |
|---|---|---|---|---|---|---|---|---|---|
| Squid Girl (2010, ep 1, S) | beach-diner sitcom | a sea creature has declared war on humanity | cold open (0:00-0:23) | - | everyone; nobody cares | to be feared, to conquer (said at once) | grand invasion -> broken wall -> debt and job -> failed take-over -> punished with her own ink | gag: the invader serves ink pasta | B |
| Puella Magi Madoka Magica (2011, ep 1, S) | sunny family and school comedy | wishes are contracts with a hidden price | cold open (0:00-2:58) | B4 (last third, by beat order) | the cold transfer girl; the cute creature | to keep her happy home, to be useful | dream -> breakfast -> dream girl arrives -> warning walk -> a voice asks for help -> maze -> rescue | cliffhanger: the offer of a wish | Aw |
| School-Live! (2015, ep 1, S) | candy-pastel school club | the world outside has fallen; the club lives barricaded | MID (middle third, by beat order) | - | the other club girls, who keep the lead happy | to keep school life as it is | wake -> club room -> dog chase tours an oddly empty school -> a window | ominous hint: what the scene does not say | Ab |
| Higurashi: When They Cry (2006, ep 1, S) | village school comedy and club games | a yearly murder in the village | A4 (first third, by beat order) | B5 (last third, by beat order) | the village and his friends, who deflect | to fit in | twenty minutes of games -> a quiet junkyard -> a murder story turns the laughs backward | ominous hint: the doll in the junkyard | Ab |
| Made in Abyss (2017, ep 1, S) | children's treasure-raid adventure | the hole kills and curses those who go down | cold open (0:00-6:35) | cold open (0:00-6:35) | the orphanage director | to go down after her mother (shown by action at once) | raid -> creature -> rescued -> finds a robot boy -> hides him -> he protects her -> wide view of the hole | quiet image: the town and the hole | S |
| Zombie Land Saga (2018, ep 1, S) | regional idol comedy | the lead and her band are dead | cold open (0:00-1:14) | cold open (0:00-1:14) | the masked producer, who will not answer | to know what happened, to go back to normal (asked aloud) | killed -> wakes in a mansion -> pitch -> fails to flee -> sleeping corpses -> music wakes them | gag: she hopes they will all get along, facing a row of zombies | B |
| Dorohedoro (2020, ep 1, S) | grimy buddy comedy with dumplings | a cursed man eats sorcerers' heads to find his face | cold open (0:00-2:05) | cold open (0:00-2:05) | nobody; the man in his mouth | to find who did it (shown by image) | kill -> home -> the alley -> routine -> partner cursed -> kill the caster -> face torn off -> nightmare | ominous hint: the nightmare | B |
| Wonder Egg Priority (2021, ep 1, S) | pastel pop, mascots, a gacha egg | dead girls, bullying, a friend's suicide | A4 (first third, by beat order) | A4 (first third, by beat order) | mascots who sing a refusal | to bring her dead friend back | egg at home -> class poll -> nightmare run -> rules -> flashback -> she protects a stranger -> the stranger is already dead | ominous hint: another buyer | S |
| Toilet-Bound Hanako-kun (2020, ep 1, Y) | school ghost-story rom-com | the cute ghost is a killer; wishes cost | AV (synopsis, no timing) | MID (synopsis, no timing) | the ghost himself | to win her crush with a wish (said at once) | wish -> wrong tips -> scales -> she swallows one -> crush likes another -> fish -> mermaid -> the ghost takes half the curse | new normal: bound to the ghost | B |
| Kemono Friends (2017, ep 1, S) | cute animal-girl road trip | an empty, post-human park | A1 (first third, by beat order) | A4 (first third, by beat order) | nobody | to learn what animal she is (asked of everyone) | chased in play -> named -> fails tests -> monster -> park rule -> map -> big monster -> promise -> robot | gag: the robot talks | Ab |
| Shadows House (2021, ep 1, Y) | cosy gothic manor, a maid and her mistress | dolls serve faceless masters in a cage | AV (synopsis, no timing) | - | the house | to serve well and be accepted | wake -> clean soot -> bread -> games -> makeover -> naming -> a glare from a window | ominous hint: a glare | Aw |
| Tamagotchi! (2009, ep 1, Y) | kids' town slapstick | none | - | - | - | to win a prize console | invention -> race with the whole cast -> a friend inflates -> he drops the race to catch him | gag: the prize forgotten in a bush | N |
| Kirby: Right Back at Ya! (2001, ep 1, Y) | cute village | a monster eats the livestock | A1 (synopsis, no timing) | B2 (synopsis, no timing) | the sage | not stated | frightened town -> prophecy -> hero crashes -> doubt -> monster -> win | new normal (inferred) | B |
| From the New World (2012, ep 1, S) | pastoral school, children with powers | a society that quietly removes children who fail | cold open (0:00-2:20) | CLX (last third, by beat order) | the teachers, who warn in whispers | to be accepted and graduate with friends | odd creature -> rite -> new school -> fable -> class game -> rumour -> warning -> a girl is gone | quiet image: an empty seat | Aw |
| Dropkick on My Devil! (2018, ep 1, S) | flat-share sitcom | a devil plots to kill her summoner | cold open (0:00-0:37) | B2 (last third, by beat order) | everyone | to kill the summoner and go home (said at once) | hot pot -> failed dropkick -> crowbar -> chainsaw -> stun gun at a birthday -> paralysed | gag: group photo | B |
| Mieruko-chan (2021, ep 1, S) | school slice of life with a food-loving friend | she sees monsters everywhere | cold open (0:00-3:06) | MID (middle third, by beat order) | only the lead | to live as if they were not there | silent TV horror -> school -> alone at a bus stop -> first ghost -> remedies fail -> a classroom of monsters | vow: she admits to herself that she sees them | B |
| Princess Tutu (2002, ep 1, S) | ballet-school comedy | a dead author's story is taking over the town | cold open (0:00-0:58) | B3 (last third, by beat order) | the storyteller; the cold guardian | to say sorry, then to make the prince smile | storybook -> duck's dream -> trips into the prince -> cat teacher -> blocked apology -> night wish -> chicks fall -> dance | ominous hint: she is reminded she is only a duck | Aw |
| Humanity Has Declined (2012, ep 1, S) | deadpan village errands with tiny fairies | humanity is dying out; the food has a grisly source | MID (middle third, by beat order) | CLX (last third, by beat order) | the factory and the fairies | to finish the job without anyone noticing | arrival -> chicken job -> flock escapes -> fairy sweets -> failed search -> skinned chicken -> lie spreads -> factory -> bleeding bread | vow: reluctant resolve | Ab |
| Shiki (2010, ep 1, S) | hot summer village, teen gossip | the new family are killing villagers | cold open (0:00-0:35) | A3 (first third, by beat order) | the new family; a doctor who cannot explain | to escape the village | night search -> summer -> three dead -> gossip -> the girl's dream -> watched -> search -> alone at night | ominous hint: narration over the night | Aw |
| Another (2012, ep 1, S) | friendly first day at a new school | a class curse; the class ignores a girl to survive | cold open (0:00-1:40) | CLX (last third, by beat order) | the class and teachers, who evade; the girl, who warns | to fit in and understand the girl | legend -> elevator -> new class -> told to keep away -> sees her -> evasions -> roof | cliffhanger: a warning that the class is near death | Aw |
| Hell Teacher Nube (1996, ep 1, S) | grade-school comedy with a goofy teacher | demons hide among people; the teacher carries one | cold open (0:00-0:38) | MID (middle third, by beat order) | the teacher (his hand); the boy (his plight) | to protect a pupil and win trust | benched boy -> rumour -> theatrical chant -> fake exorcism -> diagnosis -> boy hides -> chase -> the demon hand | new normal plus a joke | B |
| The Promised Neverland (2019, ep 1, S) | warm orphanage with a loving Mom | the children are farmed as food | A4 (first third, by beat order) | B2 (last third, by beat order) | Mom and the demons | to keep everyone safe, then get everyone out | routine -> tests -> tag -> gate doubt -> adoption -> the toy -> the truck -> the body -> vow | vow: escape together | Ab |
| Summer Time Rendering (2022, ep 1, S) | island summer, a funeral, cooking curry | shadow copies kill; time loops | cold open (0:00-4:40) | CLX (last third, by beat order) | island elders who call it superstition | to protect the dead girl's sister (asked of him in the cold open) | dream -> ferry -> funeral -> neck marks -> a second Mio -> legend -> shrine -> shots -> wakes on the ferry | cliffhanger: the loop | Aw |

Note (KNOWLEDGE, not on the card): School-Live! episode 1 is known for a last-minute reveal of the ruined school behind the club's cheerful picture. The card stops at a window, so its row undersells the turn.

### 3.2 The two families, and where we sit

READING, deep 23.

* **Family A: hide it; the turn is the hook** (12 of 23). Ab, no warning: School-Live!, Higurashi, Kemono Friends, Humanity Has Declined, The Promised Neverland. Aw, the cold open warns the audience while the characters do not know or will not say: Madoka, Shadows House, From the New World, Princess Tutu, Shiki, Another, Summer Time Rendering.
* **Family B: on the table at once, played for comedy** (8 of 23): Squid Girl, Zombie Land Saga, Dorohedoro, Toilet-Bound Hanako-kun, Kirby, Dropkick on My Devil!, Mieruko-chan, Hell Teacher Nube.
* Outside both: S, on the table and played straight (Made in Abyss, Wonder Egg Priority); N, no dark (Tamagotchi!).

**What Family A needs from its first ten minutes.** A warm, specific normal worth losing: the orphanage routine (Promised Neverland 1), lunch on a mat and a rigged card game (Higurashi 1), the family breakfast (Madoka 1). One to three wrong details that the audience may notice and the lead does not: the low fence and the "dangerous" gate (Promised Neverland 1), oddly empty school spaces (School-Live! 1), the transfer student who walks to the nurse's office without directions (Madoka 1). And a small want that will walk the lead into the secret: return a toy, fit in, follow a voice. The real horror comes after the midpoint (Promised Neverland B2, Princess Tutu B3, Madoka B4, Higurashi B5).

**What the warned half of Family A (Aw) adds.** A cold open that is certain and short: Another 1 opens on a narrated legend, Shiki 1 on a night search, Princess Tutu 1 on a storybook. Then visible avoidance early: a flinch, a change of subject, gossip, a whispered warning (Another 1, Shiki 1, From the New World 1). The audience reads every cute scene twice. Aw cold opens run longer than B ones: median 120 s (n = 6) against 38 s (n = 5).

**What Family B needs from its first ten minutes.** The rule said once in under a minute (Squid Girl 23 s, Dropkick 37 s, Nube 38 s), then normal people reacting calmly: the beach diner takes the invader for a cosplayer; the summoner opens her door unbothered. A want said or acted at once. A first escalation inside the act: Dropkick's crowbar after the failed dropkick, Nube's fake exorcism, Hanako-kun's useless love tips. The real horror can wait for the midpoint (Hanako-kun, Mieruko-chan and Nube all turn there), because the premise is already funny.

**Which is ours.** Our structure is Aw: the audience sees the legend and the bleeding paint in the cold open, and the town will not say the word. Our register is B: comedy first, and the town's cover story is the joke. The comps that already marry the two are the best single models:
* Another 1: legend in the cold open, a community that avoids it, a newcomer who talks to the one thing everyone ignores.
* Princess Tutu 1: storybook cold open, a cute school, a wordless rescue at the climax, the price said afterwards.
* Hell Teacher Nube 1: a premise prologue, a goofy authority, a failed ritual for laughs, then a real cure with a cost.
* Mieruko-chan 1: the comedy of pretending not to see.

So our first ten minutes need four things the Aw comps do and our script lacks: a visible want, wrong details and evasions in the stalls, a shared event that orders the stalls, and a knock set off by something done tonight.

### 3.3 Patterns

**P1. Comps warn the audience early.** COUNTED. First wrong signal in the cold open in 24 of 68 comp first episodes against 14 of 94 for the rest; by the first third in 57 of 68 against 44 of 94. Only 2 of 68 comp first episodes have no dark at all (rest: 32 of 94). Examples: Another 1 (a narrated legend), Shiki 1 (a night search), Princess Tutu 1 (a storybook), Madoka 1 (a dream of a ruined city), Squid Girl 1 (a grave declaration of war in 23 s). Counter-examples: Higurashi 1 (title cards only; real horror in the last minutes), School-Live! 1 (first wrong detail near the midpoint). Why it works: once the dark is promised, the cute surface plays as dramatic irony instead of as waiting.

**P2. The cold open states the legend, and the acts never repeat it.** COUNTED and READING. A legend, narrator or storybook opens 18 of 68 comp first episodes against 9 of 94. In the deep 23 I read 7 such cold opens (Another, Princess Tutu, Nube, Dropkick, Squid Girl, Toilet-Bound Hanako-kun, Shadows House). In none of them is the legend told again as a story later in the episode. Later scenes show its effects (Another 1's evasions, Tutu 1's cat teacher whom nobody notices) or add one new fact in a line or two (Nube 1 names the case's demon in one speech). Counter-example: Hell Teacher Nube 2 and 3 restate the premise in every cold open, a format habit rather than a pilot one. Why it works: one statement up front buys the right to silence later; the town can refuse to talk because we already know.

**P3. The town's silence is the exposition.** COUNTED and READING. Wrong detail in a cute frame in 15 of 68 comp first episodes against 6 of 94, and in 11 of the deep 23. Rule withheld in 10 of 68 against 3 of 94. In 5 of the deep 23 first episodes the rule reaches us mainly through what people will not say or will not see (Another, School-Live!, Higurashi, Princess Tutu, Madoka). In Another 1 the class looks through one girl and classmates change the subject; in Princess Tutu 1 nobody but the heroine notices that the ballet teacher is a cat. Counter-example: Zombie Land Saga 1, where the producer pitches the whole rule at speed. Why it works: the audience does the noticing, which is the pleasure of a hidden-truth show.

**P4. Calm reaction is both the joke and the chill.** COUNTED. Calm reaction in 18 of 68 comp first episodes against 12 of 94 (all episodes: 40 of 203 against 24 of 279). Examples: Dorohedoro 1 (a cheerful line right after a kill), Humanity Has Declined 1 (the same flat narration over bleeding bread), Squid Girl 1 (customers take the invader for a cosplayer), Dropkick 1 (a summoner unbothered at her door), Mieruko-chan 1 (the frozen poker face). Counter-example: Made in Abyss 1 (no joke after danger; the tone hushes with depth). Why it works: the gap between the size of the thing and the size of the reaction is funny and frightening at once. It is exactly HaHaland's paint.

**P5. The comp ending is calm on top with one wrong thing.** COUNTED. Ominous hint ends 11 of 68 comp first episodes against 3 of 94 (all episodes: 34 of 203 against 7 of 279). In the Aw family it ties with the cliffhanger (3 each of 7). Examples: Higurashi 1 (the doll in the junkyard), Shadows House 1 (a glare from a window), Princess Tutu 1 (a reminder that she is only a duck), Dorohedoro 1 (the nightmare), Wonder Egg Priority 1 (another buyer at the machine). Counter-examples: the gag endings of Squid Girl 1, Zombie Land Saga 1 and Dropkick 1 (gag button 15 of 68). Why it works: the audience leaves holding a secret the characters have not seen, and the hook grows from the premise instead of from a new threat.

**P6. One last story beat, then at most one tag.** COUNTED and READING. After the credits, 12 of 68 comp first episodes carry a story scene (gag 6, sting 5, epilogue 1); the other 56 carry nothing, a preview or another short item. In 18 of the 22 deep first episodes whose card gives the ending, the last story beat is a single image or line, cut to the ending song; 3 stack two beats, 1 stacks three (Tamagotchi! 1), and none stacks more. Examples: From the New World 1 (an empty seat), Another 1 (a warning on the roof), Mieruko-chan 1 (the frozen smile), Higurashi 1 (the doll). Counter-examples: Wonder Egg Priority 1 (an answer at home, then a coda of another buyer), The Promised Neverland 1 (a vow, then Mom finds the forgotten toy: a two-beat form our ending can use). Why it works: one strong last beat is remembered; a run of endings spends the tension the episode built.

**P7. Comp newcomers often only watch, and the good ones still do one thing.** COUNTED and READING. Newcomer leads watch the climax in 10 of 23 comp first episodes and act in 4; in the rest, newcomers act in 11 of 25. Reveal climaxes are the reason: the lead watches 25 of 48 reveal climaxes across the comps. In 4 deep cards the newcomer still does one decisive thing: Kemono Friends 1 (the weak newcomer spots the weak point and throws a paper plane; others strike), Princess Tutu 1 (a wordless dance rescue), Another 1 (he climbs to the roof to speak to the girl everyone ignores), Higurashi 1 (he wins the card game by reading the scratches). Counter-example: Shadows House 1 (the lead receives her name; she does not act). Why it works: watching suits a reveal made for the audience; when the climax is a cure, the audience wants the lead's hand on it.

**P8. The trouble is set off by an act in the present, often a kind or curious one.** READING, 13 of 23 deep first episodes. Examples: Promised Neverland 1 (returning a forgotten toy takes two children past the forbidden gate), Madoka 1 (she answers a voice that asks for help), Another 1 (he talks to the girl the class ignores), Toilet-Bound Hanako-kun 1 (she swallows the scale without reading the cost), Wonder Egg Priority 1 (she cracks the egg), Princess Tutu 1 (a wish said aloud at night starts the story). Counter-examples: Shiki 1, From the New World 1, Hell Teacher Nube 1 (the dark arrives from outside). Why it works: when the lead's own good act opens the door, the story is about her, and closing it becomes her job.

**P9. Secret-keepers are mostly frightened and kind; villains are few and wear a kind mask.** READING. Of the 18 deep first episodes with a secret, the keepers are frightened or kind in 8 (and the lead herself in 1), villains in 6, comic fools in 3. Kind: School-Live! 1 (the club keeps the lead's sunny view), Another 1 (the class ignores a girl to survive; the girl warns the newcomer off), From the New World 1 (teachers warn in whispers), Summer Time Rendering 1 (the island calls it superstition), Hell Teacher Nube 1 (a boy hides his plight and refuses help). Villains: Promised Neverland 1 (Mom's smile is a mask), Madoka 1 (the cute creature hides the price), Princess Tutu 1 (a storyteller using the cast). Fools: Zombie Land Saga 1 (a producer who will not answer), Humanity Has Declined 1 (villagers who will not do the dirty work). Why it works: frightened, kind keepers make the secret sad instead of evil, and let us laugh at the cover-up without contempt.

**P10. Children near horror: objects and absence carry it; the shows that hurt a child are the ones we cannot copy.** READING, deep 23 first episodes: no minor near harm 12; a minor threatened then saved 4 (Madoka, Hanako-kun, Princess Tutu, Nube); a minor lost off screen 2 (From the New World's empty seat, Shiki's search); a minor hurt, killed or shown dead on screen 5 (Promised Neverland, Made in Abyss, Zombie Land Saga, Wonder Egg Priority, Summer Time Rendering). Objects stand in for a child: the forgotten toy (Promised Neverland 1), the doll in the junkyard (Higurashi 1), the white doll (Another 1), the empty seat (From the New World 1). Outside the extract, Ghost Stories 1 has children chant the cure together while the big sister orders her small brother not to be afraid. Why it works: an object or an absence lets the audience imagine the worst while the screen shows nothing cruel, and a child's plain voice can say what adults will not.

**P11. One big image, at the climax; hidden shows may hold it for the last shot.** READING, deep 23: climax 13, last shot 5, cold open 3, first half 2. In the 12 Family A shows: climax 6, last shot 4, cold open 2. At the climax: Princess Tutu 1 (an airborne dance, about 35 s without lines), Zombie Land Saga 1 (a row of corpses wakes to music), Hell Teacher Nube 1 (the demon hand unsealed), Humanity Has Declined 1 (the bread robot bleeds). Last shot: Higurashi 1, From the New World 1, Shadows House 1, Made in Abyss 1. Counter-examples: Shiki 1 and Dorohedoro 1 spend it in the cold open. Why it works: the budget lands where the episode's question is answered.

**P12. Ritual, cure and naming climaxes are a comp habit; the comps stage them as procedures with a cost.** COUNTED and READING. Ritual or cure climaxes: 14 of 203 comp cards against 4 of 279; 5 of 68 comp first episodes against 0 of 94. From reading all 14 comp ritual cards, plus Nube 1 and Hanako-kun 1:
* *Who performs.* The lead acts in 7 of the 14: Princess Tutu 2 and 3 dance with the afflicted; Natsume's Book of Friends 2 returns two names; in Ghost Stories 1 and 2 the children chant together; in Hell Girl 2 and 3 the client unties the thread. Elsewhere an expert performs while the lead watches or helps: Mushishi 2 and 3, The Morose Mononokean 1 and 2, Shadows House 1 (the mistress names the maid).
* *What it costs.* A soul and a mark on the body (Hell Girl 1). A rule that would end the heroine (Princess Tutu 3). The god fades because nobody is left to pray (Natsume 2). A demon sealed in the healer's own hand (Nube 1). Half the curse, taken by the helper (Hanako-kun 1). A bill and a job (Mononokean 1). A grudge that survives the rite (Ghost Stories 1 ends with the ghost swearing revenge).
* *How long it is held.* Princess Tutu 1 and 2 hold about 30 to 35 s with no lines. Mushishi 2 has a 51.5 s silence around the night cure; Hell Girl 1 a 53.4 s silence. Ghost Stories repeats a chant until it works.
* *How it ends.* Ominous hint 5 of 14, quiet image 5 of 14: the rite works, and one remainder is left. Over the 16 cures I read, 13 show a price or a remainder; the 3 that do not (Shadows House 1, Mushishi 3, Princess Tutu 2) feel like gifts, not victories.

Counter-example: Arakawa Under the Bridge 1, a naming played as pure comedy (the hero loses the argument and his name). Why it works: a cure is a procedure, so its suspense lives in what it costs and who pays; the price has to be visible and the rite has to breathe.

**P13. A name is the smallest unit of the unsaid.** READING. A keyword search finds a name said, called, given or erased in a key beat of 10 of the 69 deep cards; 8 survive reading: Shiki 1 (a search party calls a girl's name into the dark), Shadows House 1 (the maid is named), Another 3 (the dead girl's full name turns the legend into a person), Promised Neverland 2 (one whispered name opens the episode), From the New World 2 (a student's name is erased), Summer Time Rendering 3, Wonder Egg Priority 3, Zombie Land Saga 3 (the group gets its name). Outside the extract: Natsume's Book of Friends 2 (returning names frees spirits), Arakawa Under the Bridge 1 (a new name is given), Hell Girl (each episode closes on the target's name). Counter-example: a name rarely carries an episode-1 climax; in the deep 23 only Shadows House 1 does, and there the lead receives the name instead of speaking it. Why it works: saying a name is a climax anyone can follow, and refusing to say one is a joke anyone can see.

**P14. A big cast arrives through one shared event.** READING, deep 23: one shared event 10, small cast 8, one by one 4, a guide on a walk 1. Examples: Higurashi 1 (lunch, then a club game where only first place counts), Dropkick 1 (one hot pot, each person shown by how they eat), Tamagotchi! 1 (a race gives each racer one trait), Promised Neverland 1 (test results, then a game of tag that shows each child's weakness), Zombie Land Saga 1 (caption cards for a row of sleeping "legends"). Counter-example: Kemono Friends 1, where a guide names residents one by one along a walk. Why it works: the event gives every person one trait inside one frame, and its rounds give the scenes an order.

**P15. The want is visible almost at once, and by action.** COUNTED and READING. Want shown by action in 59 of 68 comp first episodes, and for newcomer leads in 20 of 23. By reading, it is visible by the second beat after the title in 15 of 23 deep first episodes, already in the cold open in 6. Examples: Made in Abyss 1 (she goes below the safe depth in the cold open), Wonder Egg Priority 1 (she keeps the egg warm like a pet), Princess Tutu 1 (the duck's dream of dancing with the prince), Promised Neverland 1 (she mothers the little ones), Mieruko-chan 1 (she will not look at the horror show). Counter-examples: Another 1 and Shiki 1 (the want shows at the fifth beat), Kirby 1 (none stated). Why it works: a thing reached for gives the audience a line to follow through the cute scenes.

## 4. Rules for our pilot

Our timeline as written: cold open 0:00 to 1:40; title 1:40 to 3:18; Act One 3:18 to 8:38; Act Two 8:38 to 12:53; Act Three 12:53 to 17:08; Act Four 17:08 to 21:03; tag, credits and button to 22:00.

1. **Show Sunny's want by action by 4:00, in the first scene after the title.** Evidence: the want is visible by the second beat in 15 of 23 deep first episodes, and shown by action for 20 of 23 comp newcomers. Where: Act One. Change: they arrive reaching for one concrete thing they can show without speaking (for example an old flyer for the Mingle fireworks they came to see), so the first third has a line and nine o'clock pays it off.
2. **Turn the stall run into one shared event with rounds that end at nine.** Evidence: one shared event introduces the cast in 10 of 23 deep first episodes (Higurashi, Dropkick, Tamagotchi!, Promised Neverland). Where: Act One. Change: the stalls become steps of one thing (a stamp card, a raffle, a contest) that must be done by nine, so they can only play in one order; name four or five residents with one trait each and let the rest stay crowd.
3. **Plant three wrong details and three evasions before 8:38, the first by about 5:00.** Evidence: wrong detail in a cute frame in 15 of 68 comp first episodes against 6 of 94; rule withheld in 10 of 68 against 3 of 94; what people will not say or see teaches the rule in 5 of the deep 23. Where: Act One. Change: when Sunny's flyer or egg points at the Wall, residents flinch, change the subject or sell her something else, each in a different funny way; nobody explains.
4. **Let something done tonight set off the knock at about 8:30, and let it be Sunny's own small kind act.** Evidence: the trouble starts with an act in the present in 13 of 23 deep first episodes (a returned toy, an answered cry for help, a word to the ignored girl). Where: the end of Act One, the fog. Change: fixes "nothing in the present causes the fog"; Sunny, not knowing the rule, does the one friendly Mingle thing nobody does any more, and the Wall answers.
5. **State the legend once, in the cold open, and never re-tell it after 3:18.** Evidence: legend or narrator cold opens in 18 of 68 comp first episodes against 9 of 94; in the 7 deep ones I read, nobody tells the legend again as a story; our 100 s equals the comp median (100 s, n = 41). Where: the cold open and Act Three. Change: keep the 1:40 cold open; the priest and the recipe tin show the old name, they do not explain the legend again.
6. **Play the possession with a calm cover that escalates three times in Act Two.** Evidence: calm reaction in 18 of 68 comp first episodes against 12 of 94. Where: the fog, 8:38 to 12:53. Change: the town's weather excuse grows in three steps (a drizzle, a forecast, an official weather festival) while the band leader gets worse; the cover is the joke and what it covers is the horror.
7. **Make the priest's three cures fail in three different ways by 17:08, each teaching one rule.** Evidence: Mieruko-chan 1 teaches its rule through three failed remedies; Hell Teacher Nube 1 fails a ritual for laughs before the real one. Where: the cure, Act Three. Change: each failure tells us something about the thing (it is not weather, it is not evil, it is looking for someone), and the third points at a name.
8. **Give the true cure a visible cost paid by an adult, and hold the rite 30 to 50 s without lines.** Evidence: ritual climaxes in 14 of 203 comp cards against 4 of 279; Princess Tutu holds its dance about 30 to 35 s, Mushishi 2 has a 51.5 s silence, Hell Girl 1 a 53.4 s silence; 13 of the 16 cure, rite or naming climaxes I read show a price or a remainder. Where: Act Four, about 18:00 to 19:30. Change: the Mayor must stop painting and allow the name, or the baker gives up the tin; the cost is seen, and it never lands on the child.
9. **Give Sunny the deciding move at the climax: they bring the name and hold it up against the town's wish; the child only reads it.** Evidence: comp newcomers act at the climax in only 4 of 23 first episodes, the rest's newcomers in 11 of 25; ritual comp leads act or help in 9 of 14. Where: Act Four. Change: fixes "the lead only watches"; Sunny takes a risk (crosses the Mayor, climbs the stand), and their holding is what makes the reading possible, as Kaban's paper plane does in Kemono Friends 1.
10. **Spend the one big image on the climax: the fog going home over the Wall as the name is read.** Evidence: the big image sits at the climax in 13 of 23 deep first episodes. Where: Act Four. Change: keep the cold open small (crayon), make the fog at the fair the second image, and give the most animation to the going-home.
11. **End the story on one beat by 21:03: one firework answers from beyond the Wall, then cut to the credits. Put the hatch and its "beep." after the credits.** Evidence: ominous hint ends 11 of 68 comp first episodes against 3 of 94; ritual comps end ominous or quiet in 10 of 14; 18 of 22 deep first episodes end on one beat and none on more than three; a story scene after the credits in 12 of 68. Where: the ending and the tag. Change: of the seven endings keep three in a row (it goes home, the Mayor lights one, one answers); move the rest into the tag or cut them.
12. **Make every keeper of the secret frightened and kind; let the Mayor be the comic fool with one private reason, shown in one shot by the end of Act Three.** Evidence: keepers are frightened or kind in 8 of 18 deep first episodes with a secret, villains in 6, and those villains wear a kind mask. Where: Acts One to Three. Change: no villain in HaHaland; the paint-over is fear, and the Mayor's reason (someone on the other side) turns the joke sad without a speech.
13. **Keep every child inside the cute filter: children may notice, know and say; they are never hurt, possessed, lost or chased on screen.** Evidence: the 5 deep first episodes that hurt or kill a minor on screen are exactly the techniques we cannot take; 6 more carry the threat to a minor with a rescue, an absence or an object (a toy, a doll, an empty seat). Where: the fog and the cure. Change: the possessed one stays an adult; the fog never touches a child on screen; the child who reads the name is safe and may decline; dread rides on an object (a balloon, a mitten, the egg).
14. **Raise the talk to at least 12 lines a minute in Acts One and Two (aim near 16), and spend quiet on only two holds: the knock and the rite.** Evidence: comp first episodes run a median of 16.1 lines a minute (n = 58); the slowest episode in the corpus runs 7.9; only 9 of 426 run at 10 or less. Where: Act One and the fog. Change: with a mute lead, the residents must talk to her, over her and around the Wall; silence becomes a tool instead of the default.

### Ten lessons from the comps

1. **Another 1:** let the town's avoidance teach the rule; one warning from the ignored one is worth a page of lore (rule 3).
2. **The Promised Neverland 1 and Madoka 1:** a small kind act in the present opens the door: a returned toy, an answered cry for help (rule 4).
3. **Hell Teacher Nube 1:** fail a ritual for laughs first; the real cure costs the healer something of his own (rules 7 and 8).
4. **Mieruko-chan 1:** three remedies fail in a row, and each failure teaches the rule (rule 7).
5. **Princess Tutu 1 to 3:** a storybook cold open, a wordless rite of about half a minute at the climax, the price said in one line afterwards (rules 5 and 8).
6. **Higurashi 1, School-Live! 1, Summer Time Rendering 2:** invest in a warm, specific normal, then let the turn replay earlier jokes with new meaning; our stall gags should come back during the cure (rule 2).
7. **Humanity Has Declined 1 and Dorohedoro 1:** keep one flat voice through the turn; the calm is both the joke and the chill (rule 6).
8. **Higurashi 1, From the New World 1, Shadows House 1:** end on one held image and let it be the last thing (rule 11).
9. **Ghost Stories 1 (card from the shards):** children can say the words of a cure together while an older child tells the youngest not to be afraid; the price falls elsewhere (rules 9 and 13).
10. **Kemono Friends 1:** a weak, quiet newcomer can decide a climax with one object and one look, and others finish it (rule 9).

## 5. What does not transfer, and why

### 5.1 Comp techniques that break our limits (do not take)

READING; each from the cards named.

* **A child's body as the reveal:** The Promised Neverland 1 (the adopted girl's body in a truck). Breaks "never show harm to a child". Take only the object (the forgotten toy).
* **Killing an innocent teenager on screen and playing her corpse for pratfalls:** Zombie Land Saga 1. Gore on the innocent, and a minor's death as a gag.
* **A minor's sudden on-screen death as the turn:** Madoka 3 (a girl killed in a witch's den), Summer Time Rendering 1 (the sister and the lead are shot), School-Live! 3 (a student lost in front of the teacher).
* **Possession or mind-eating of a child:** Hell Teacher Nube 1 (a demon feeds on a fifth-grader's mind; he is saved). Our possession stays on an adult.
* **Child explorers hurt on screen:** Made in Abyss 1.
* **Suicide and self-harm as the engine of a mechanic:** Wonder Egg Priority 1 to 3 (dream fights to undo suicides; scars revealed in episode 3). Self-harm only with care, never a mechanic.
* **Revenge on a minor as the payoff:** Hell Girl 1 (a schoolgirl bully ferried to Hell).
* **A child's near-drowning as a quick beat:** Squid Girl 3.
* **Cruelty as the joke:** Dropkick on My Devil! 1 to 3 (a starving angel denied meat for laughs; the card for episode 2 says cruelty is staged for comedy).
* **Accidental gore on a bystander as a gag:** Dorohedoro 1 (a rescued woman's face torn off by accident).
* **Children as murder suspects:** Higurashi 3 (needles suspected in sweets from the hero's young friends). It breaks the cute filter around kids.

### 5.2 Other things that do not transfer

* **The blind reversal.** School-Live!, Higurashi and Promised Neverland hook on surprise. Our cold open has already told the audience, so our hook is irony, not surprise. A slow reveal would make the audience wait for something they already know.
* **The open cliffhanger.** 10 of 68 comp first episodes end on open danger (Madoka 1, Another 1, Summer Time Rendering 1). Our pilot must close its night; an ominous hint fits, an unresolved danger does not.
* **The asking newcomer.** "Newcomer asks" teaches the rule in 9 of 68 comp first episodes. Sunny never speaks, so the residents must talk at them and objects must show.
* **The long, straight cold open.** Made in Abyss 1 (6:35) and Summer Time Rendering 1 (4:40) buy world-building time that a 22:00 episode with a 1:38 title cannot spend.
* **Rules shown by killing.** Dorohedoro 1 teaches its rule by killing a caster. Our rule is shown by naming.
* **The case-of-the-week reset.** Kirby, Nube, Ghost Stories and Hell Girl reset each week. That suits episode 2 on; the pilot needs one night that changes the town a little (one firework, one answer).

## 6. Limits of this evidence

* I read 23 first-episode cards in full and 46 episode-2 and 3 cards by their key fields, plus parts of 11 ritual cards from the shards. The other 45 comp series (134 cards) enter only through their codes.
* "Comp" was set by the study, not by me. It is a judgement of closeness, and the comps lean on teen and school casts, which is why child-harm techniques recur.
* Synopsis cards (27 of 203 comp cards; 12 of the 69 deep cards) carry no timing and may infer beats. The deep synopsis series are Toilet-Bound Hanako-kun, Shadows House, Tamagotchi! and Kirby. None of my timing numbers use them.
* The families, keepers, children codes, big-image places and want beats are my reading, coded once by one reader. A code-only proxy agrees with my families on 17 of 23.
* The thirds in the comp table come from beat order on the card, not from timing. Only the cold-open windows are measured.
* Cards are summaries of dialogue files. They miss pictures and music: School-Live! 1's final reveal is missing from its card, and sound notes are sparse, so I make no claims about scoring.
* Small numbers: 5 ritual climaxes in comp first episodes; family groups of 5 to 8. Read the differences as tendencies, not laws.
* Most comp first episodes run about 24 minutes, with the ending song at a median of 1324 s (stats.md, all cards). Our 22:00 includes the credits, so their minute marks map to ours only roughly.

## Appendix: full counts for the asked dimensions

Base and method as in 2.1; produced by `work_comps/tables.py`. "deep23 ep1" = the 23 series read in full.

**first_wrongness** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| first_third | 33 (49%) | 30 (32%) | 107 (53%) | 103 (37%) | 6 (26%) |
| none | 2 (3%) | 32 (34%) | 12 (6%) | 93 (33%) | 1 (4%) |
| middle | 8 (12%) | 17 (18%) | 37 (18%) | 55 (20%) | 3 (13%) |
| cold_open | 24 (35%) | 14 (15%) | 42 (21%) | 20 (7%) | 12 (52%) |
| last_third | 1 (1%) | 1 (1%) | 3 (1%) | 7 (3%) | 1 (4%) |
| final_minute | 0 (0%) | 0 (0%) | 2 (1%) | 1 (0%) | 0 (0%) |

**dark_level** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| threat | 29 (43%) | 30 (32%) | 87 (43%) | 87 (31%) | 10 (43%) |
| hint | 18 (26%) | 14 (15%) | 70 (34%) | 69 (25%) | 5 (22%) |
| none | 2 (3%) | 32 (34%) | 10 (5%) | 93 (33%) | 1 (4%) |
| death_or_gore | 19 (28%) | 18 (19%) | 36 (18%) | 30 (11%) | 7 (30%) |

**shift** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| none | 6 (9%) | 35 (37%) | 37 (18%) | 117 (42%) | 2 (9%) |
| gag_undercuts_dark | 22 (32%) | 27 (29%) | 53 (26%) | 76 (27%) | 5 (22%) |
| calm_reaction | 18 (26%) | 12 (13%) | 40 (20%) | 24 (9%) | 3 (13%) |
| wrong_detail_in_cute_frame | 15 (22%) | 6 (6%) | 32 (16%) | 14 (5%) | 11 (48%) |
| slow_dread_build | 11 (16%) | 4 (4%) | 34 (17%) | 15 (5%) | 5 (22%) |
| dark_undercuts_gag | 7 (10%) | 8 (9%) | 27 (13%) | 22 (8%) | 1 (4%) |
| mask_slip | 4 (6%) | 2 (2%) | 18 (9%) | 8 (3%) | 2 (9%) |
| music_change | 4 (6%) | 5 (5%) | 7 (3%) | 15 (5%) | 2 (9%) |
| sudden_violence | 1 (1%) | 8 (9%) | 6 (3%) | 13 (5%) | 1 (4%) |
| hard_cut_silence | 4 (6%) | 3 (3%) | 7 (3%) | 7 (3%) | 2 (9%) |

**ending_kind** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| gag_button | 15 (22%) | 30 (32%) | 48 (24%) | 91 (33%) | 5 (22%) |
| new_normal | 16 (24%) | 18 (19%) | 32 (16%) | 53 (19%) | 3 (13%) |
| quiet_image | 10 (15%) | 14 (15%) | 36 (18%) | 56 (20%) | 2 (9%) |
| cliffhanger | 10 (15%) | 9 (10%) | 29 (14%) | 20 (7%) | 3 (13%) |
| ominous_hint | 11 (16%) | 3 (3%) | 34 (17%) | 7 (3%) | 7 (30%) |
| vow_or_setting_out | 4 (6%) | 13 (14%) | 11 (5%) | 28 (10%) | 3 (13%) |
| other | 2 (3%) | 7 (7%) | 13 (6%) | 24 (9%) | 0 (0%) |

**lead_type** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| resident | 8 (12%) | 13 (14%) | 90 (44%) | 114 (41%) | 5 (22%) |
| newcomer | 23 (34%) | 25 (27%) | 37 (18%) | 57 (20%) | 9 (39%) |
| ordinary_to_chosen | 21 (31%) | 19 (20%) | 33 (16%) | 29 (10%) | 6 (26%) |
| expert | 9 (13%) | 12 (13%) | 22 (11%) | 19 (7%) | 2 (9%) |
| resident_meets_newcomer | 4 (6%) | 16 (17%) | 11 (5%) | 26 (9%) | 1 (4%) |
| ensemble | 2 (3%) | 8 (9%) | 7 (3%) | 28 (10%) | 0 (0%) |
| other | 1 (1%) | 1 (1%) | 3 (1%) | 6 (2%) | 0 (0%) |

**lead_agency** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| acts | 24 (35%) | 50 (53%) | 91 (45%) | 137 (49%) | 8 (35%) |
| watches | 21 (31%) | 20 (21%) | 54 (27%) | 56 (20%) | 9 (39%) |
| fails | 11 (16%) | 7 (7%) | 26 (13%) | 31 (11%) | 4 (17%) |
| na | 6 (9%) | 10 (11%) | 17 (8%) | 35 (13%) | 0 (0%) |
| helps | 6 (9%) | 7 (7%) | 15 (7%) | 20 (7%) | 2 (9%) |

**climax_kind** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| fight_or_chase | 30 (44%) | 31 (33%) | 64 (32%) | 85 (30%) | 13 (57%) |
| reveal_or_twist | 17 (25%) | 15 (16%) | 48 (24%) | 32 (11%) | 6 (26%) |
| choice_or_confession | 6 (9%) | 18 (19%) | 24 (12%) | 48 (17%) | 1 (4%) |
| gag_topper | 4 (6%) | 15 (16%) | 18 (9%) | 52 (19%) | 1 (4%) |
| quiet_gesture | 3 (4%) | 5 (5%) | 17 (8%) | 17 (6%) | 0 (0%) |
| performance_or_event | 1 (1%) | 6 (6%) | 7 (3%) | 23 (8%) | 0 (0%) |
| other | 2 (3%) | 4 (4%) | 11 (5%) | 18 (6%) | 1 (4%) |
| ritual_or_cure | 5 (7%) | 0 (0%) | 14 (7%) | 4 (1%) | 1 (4%) |

**exposition** (cards carrying each code; multi-code cells count once per code)

| code | comps ep1, n of 68 | rest ep1, n of 94 | comps all, n of 203 | rest all, n of 279 | deep23 ep1, n of 23 |
|---|---|---|---|---|---|
| mentor_explains | 31 (46%) | 27 (29%) | 91 (45%) | 88 (32%) | 8 (35%) |
| gag_demonstrates | 23 (34%) | 38 (40%) | 59 (29%) | 99 (35%) | 5 (22%) |
| narrator_or_text | 29 (43%) | 32 (34%) | 60 (30%) | 63 (23%) | 10 (43%) |
| shown_by_breaking | 9 (13%) | 15 (16%) | 37 (18%) | 38 (14%) | 3 (13%) |
| discovered_by_lead | 9 (13%) | 12 (13%) | 33 (16%) | 32 (11%) | 4 (17%) |
| newcomer_asks | 9 (13%) | 17 (18%) | 19 (9%) | 28 (10%) | 2 (9%) |
| none_needed | 1 (1%) | 8 (9%) | 11 (5%) | 51 (18%) | 1 (4%) |
| withheld | 10 (15%) | 3 (3%) | 17 (8%) | 7 (3%) | 7 (30%) |
