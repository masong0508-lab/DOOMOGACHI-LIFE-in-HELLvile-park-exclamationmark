# One story, one thread: a plan for the game and the show

**Status: approved by the owner on 29 December 2026 (all four questions of section 10: yes) and carried out. All six
steps are done. Sections 12 to 16 say what changed, and where the result left the drafts below.**
The owner asked to "start making plans to make the game and show story more cohesive and linear instead of the
out of nowhereness". This page says why the story feels sudden, gives both the game and the show one shared
thread, lists the loose joints with a small fix for each, and puts the work in order.

It was written after reading every main script of the game in order (the prologue to the epilogue), the
series overview, the pilot story pass, the New Game+ plan, *Hoof*'s opening and the Season 4 and 5 treatment.
Canon stays [`story_final.md`](story_final.md). Where this plan and canon differ, the difference is marked.

## 1. The short version

* **The story is not missing big scenes.** Its causes are mostly there. They are often left unsaid, said too
  late, or said in a side quest you can miss.
* **The fix is mostly one line per joint.** 23 joints in the game need a short line or a changed word. No scene
  moves, no save changes.
* **Jokes may still come out of nowhere. Plot points may not.** The abrupt comedy stays exactly as it is.
* **One thread for everything:** *you came to be counted, and nobody is counted until somebody says their name.*
* **One habit for everything:** every episode, game or show, picks something up from the last one and hands
  something on to the next.
* **Four decisions are the owner's.** They are in section 10.

## 2. Why it feels sudden

These are counts from the shipped game, not impressions.

1. **The goal line says where, often not why.** The game has 59 goal lines. By my count 34 give a place and no
   reason: "See Rivet at her workshop (NE)". Chapter 4 is the clearest case. You are there to find your pet.
   There are 11 goals before you find it, and only the last two mention it.
2. **Big payoffs have no set-up in the main story.**
   * The epilogue says "Oh, and your suitcase is still packed. Since the bus." The last scene opens it. Nothing in
     the main story says or shows a suitcase before that. The design had one land on the road in the first scene;
     it was never drawn.
   * Mother Nox is half of the ending. Her name is first heard at the end of Chapter 3.
   * The villain is on a shop wall from the first day of Chapter 2, but nobody ever says "that cloud with the
     crown is Lord Vapula".
   * The contract with its "page 412" appears for the first time in the scene where it is torn up.
3. **The story has 27 episodes but only 4 title cards.** When one episode ends and another begins, nothing says
   so. Loading a save does not remind you what was going on.
4. **Side quests crowd the thread.** Chapter 1 has 6 main episodes, and 17 side missions can be open in it.
   In Chapter 2 it is 36. Eleven of the early ones carry the mystery's best clues, and they look the same as the
   rest.
5. **Some dates disagree** (section 7), so an attentive player cannot trust the clues.

The show is in better shape on paper. It has a set-up ledger already, and it shows causes the game leaves out.
Its weak places are the pilot's stall crawl (see the [pilot story pass](../../show/ep101/STORY_PASS.md)), the
middle of Season 1, where five episodes stand side by side instead of leading to each other, and Season 4, where
the demons come back and no earlier season says why they could.

## 3. The thread

> **You came to be counted. In this town nobody says the sad things out loud, so nobody says the names of the
> people the sad things land on. Say the name, and everybody gets counted.**

It is already the game's best idea. An exorcism works by saying a real person's name. The town sign counts
people. The last crowd scene says "Population: one thousand and one". The plan only makes the line between them
visible.

| | Wants | Hides | Learns to say |
|---|---|---|---|
| You (Sunny, Marvin or your own) | a place on the sign | a suitcase still packed | "It's home." |
| The Mayor | everybody happy | a lost cloud, and where he sent the sad | "I was scared." |
| The town | "It's fine!" | the other side | "We did that." |
| Hellvile's workers | somebody to say stop | that nobody knows their names | their own names, first in the book |

**The cause chain behind everything, in order.** Each line happens *because of* the one above it.

1. A boy called Giggs loses his cloud, puts up a stone and tells nobody.
2. The cloud comes back eleven years ago, huge and lonely, and frightens the Mingle. Giggs, now the Mayor, does
   not recognise it and closes the park.
3. The town is sad, so he turns the shared fountain into a one-way drain. Every fear goes under the Wall.
4. Ten years of fear make the cloud a duke: Lord Vapula. Hellvile's people have to pump his breath away.
5. He grows too big for that side, and he wants to be felt by the people who made him. So he comes back as fog.
6. The town will not talk about the fog, so Vex, who loves him, can sell it to them in a bottle.
7. People breathe it in. What they breathe in is a person over there, worn out and unnamed.
8. You are new. You ask, you listen, and you say the name. That is why it starts now, and why it is you.

## 4. The game, joint by joint

"Joint" means the place where one step hands over to the next. Every sample below fits the text box (3 lines of
27 characters). They are drafts for tone, not final lines. The final lines are in `core/data/story`.

### Chapter 1: Welcome to Hillvile

| # | Where | Now | Missing | Smallest fix (draft) |
|---|---|---|---|---|
| 1 | Ep 1.1, the arrival | The Mayor welcomes you | What you want; the suitcase | MAYOR: "A suitcase! Unpack it when / it feels like home. That's / the rule. I made it up." |
| 2 | Ep 1.2, the cottage; again in Interlude III | You decorate | The suitcase staying shut (three times, then it opens in the epilogue) | "(Your suitcase goes by the / door. Shut. Not yet.)" Later: "(The suitcase is still by / the door. Still shut.)" |
| 3 | Ep 1.3 to 1.4 | PIP: "New mission: make friends!" | A reason for these three | PIP: "Want to be on the sign? / Three folks must know you: / Steamy, Hattie, Grampy!" |
| 4 | Ep 1.4, between the three | Each neighbour ends in a joke | One sends you to the next | STEAMY: "Hattie needs an audience. / Bring the duck. He never / laughs. It'll be good." |
| 5 | Ep 1.5, the Mayor's gift | A framed photo of himself | Mother Nox, two chapters before her name | "(The photo's been cut in / half. The other half was / holding a soup ladle.)" |
| 6 | Ep 1.6, the Wall | Thumps and fog | The gatekeeper, before he breaks the gate | "(Behind the gate, a tummy / rumbles. A big one.)" |

### Chapter 2: Something in the Vapor

| # | Where | Now | Missing | Smallest fix (draft) |
|---|---|---|---|---|
| 7 | Ep 1.6 to 2.1 | A shop appears overnight | The shop sells last night's fog | VEX: "You're all shy about that / fog, so I bottled it! / Grape! Cherry! Mauve!" |
| 8 | Ep 2.1 to 2.2 | "See Dr. Bloom" | Why her. She gave you a "mostly decorative" thermometer in Ep 1.5; it never goes off | "(Dr. Bloom's decorative / thermometer goes off. It / says: GRAPE.)" |
| 9 | Ep 2.3 to 2.4 | "Get a free duck from Steamy" | Why today. The strange duck of Ep 1.4 is waiting to be used | "BZZT. Steamy: FREE DUCKS / in the plaza! The odd one / squeaked ALL night. Help." |
| 10 | Ep 2.5 to 2.6 | "That was a PERSON." Then: "See Rivet" | Who Rivet is. Her coat hook came in Ep 1.5, signed "-R", and nobody says that -R is an imp from over there | Leave the scene alone. Put the reason in the goal: "Ask Rivet: she's from over there (NE)" |
| 11 | Ep 2.6 | Rivet names Lord Vapula in passing | That he is the crowned cloud you keep seeing | RIVET: "That cloud with the crown, / in the shop window? That's / Lord Vapula. He's real." |
| 12 | Ep 2.7 | You win in the cellar, then the gate cracks anyway | Your win *causes* it: the quiet way in is shut, so he takes the loud one | VAPULA: "They shut my little / door. {..}Gatekeeper. / The big one." |

### Chapter 3: Hell Invades

| # | Where | Now | Missing | Smallest fix (draft) |
|---|---|---|---|---|
| 13 | Ep 3.3, the four nests | Any order. The arrow already goes plaza, beach, Fun Fair, graveyard | Each nest leads to the next, and all of them lead to one small grave | After the Fun Fair: "(All the fog is coming from / one place. The graveyard. / One very small stone.)" |
| 14 | Ep 3.4 | The fountain cracks | Why now | "Four nests were drinking / from it. Now nobody is. / It has to go somewhere." |
| 15 | Ep 3.4, the note on the rim | Written by Dr. Quark, whom the main story never mentions | The person who said "I'll watch the fountain" is standing there | "in Dr. Bloom's writing" |
| 16 | Ep 3.5 to 3.6 | "The tower by the Wall" | How a shop became a tower | FUZZ: "Everything in that fountain / went up the vape shop. It's / a tower now. He's on top." |
| 17 | Ep 3.6 to 3.7 | He is in a jar, and demons come anyway | What he was carrying is loose | "He's in a jar. What this / town fed him for ten years / is not in the jar." |
| 18 | Ep 3.7 | Your pet breathes in the Mayor's fear and runs | Why it runs. It is the fear that once ran away and shut a gate | The voice, from inside the pet: "They'll hate you now. / {d}Run." |

### Chapter 4: Hellvile Park

The pet is under the pumps. Today the chapter forgets that for three episodes. One idea fixes the whole middle:
**every step opens a bit more of the way down.**

| # | Where | Now | Missing | Smallest fix (draft) |
|---|---|---|---|---|
| 19 | Ep 4.1 to 4.2 | "Swap shifts at the pumps" | The stairs down only open when the pumps stop | TALLYWORN: "Your beep is under the / pumps. The stairs open when / the pumps stop. They don't." |
| 20 | Ep 4.2 to 4.3 | "Meet Mother Nox"; Haze, the shop clerk of Chapter 2, is suddenly a pump worker | Nox can open the gate below. Haze was sent back when the shop went up | TALLYWORN: "Stairs are clear. The gate / at the bottom only opens / for Mother Nox." HAZE: "When the shop went up, they / sent me home. Home's here. / Bellows number four." |
| 21 | Ep 4.3 to 4.4 | Three favours, then Wisp's room, then a night's sleep | The gate takes many hands, and it opens for the night shift (a line Tallyworn already has) | NOX: "That gate takes many hands. / None of them are yours. / Help three of mine. Ask." Then: "The gate opens for the / night shift. Till then, / take the little one home." |
| 22 | Ep 4.5, the big wheel | Turned by two workers we have never met | The people you helped should be the ones who help | "Shackles and Drudge" become "Clinker and Ploddy" |
| 23 | Ep 4.5 to 4.6 | The Mayor is beside you at the bottom, then must be fetched from Town Hall | Why he went home | MAYOR: "I'm going to see Nox. I / just need my good hat. It's / at home. Far, far away." |

### The goal lines

The goal is what a player reads most. These get a reason in the same line. The others are fine as they are.

| Now | With the reason |
|---|---|
| Meet Steamy, Hattie and Grampy (park, S, 0/3) | Get 3 neighbours to know you (park, S, 0/3) |
| See Dr. Bloom at the hospital (W) | Ask Dr. Bloom why it's all grape (W) |
| Fetch Father Fuzz from the church (W) | Steamy's possessed! Get Father Fuzz (W) |
| See Rivet at her workshop (NE) | Ask Rivet: she's from over there (NE) |
| Go down the hatch at Cloud Nine Vapor (SE) | Smash Vex's crate: Cloud Nine's hatch (SE) |
| Climb Cloud Nine Spire (E) | Stop Vapula: climb Cloud Nine Spire (E) |
| Meet everyone at the Wall gate (E) | Go after @E: meet at the Wall gate (E) |
| Talk to Tallyworn at the Pump (W) | Ask who heard @E: Tallyworn, Pump (W) |
| Swap shifts at the pumps (W, 0/5) | Stop the pumps to reach @E (W, 0/5) |
| Meet Mother Nox at her chapel (NW) | Ask Mother Nox to open the gate (NW) |
| Do 3 favours: follow the arrow (0/3) | Win 3 helpers for the gate (arrow, 0/3) |
| Follow Wisp to Hellvile Pits 13 (N) | Take Wisp home till the night shift (N) |
| Sleep in your new flat (Hellvile Pits, N) | Rest till the night shift: your flat (N) |
| Fetch the Mayor from Town Hall (HaHaland, N) | Get the Mayor and his good hat (HaHaland, N) |
| Unpack your suitcase at home (NW) | It's home now. Unpack the suitcase (NW) |

## 5. What the screen can do

Four small helps. They are code, so they come after the text.

1. **"Last time" on Continue.** One card with one line: what just happened and what you want now.
2. **A small episode card.** The 27 episodes already have names ("The Key in the Muffin", "Steamy Isn't Home").
   Show the name for a second when an episode starts. It turns "suddenly this" into "next, this".
3. **A "because" line in the quest log**, under the goal.
4. **Thread missions first.** The side missions that carry the mystery get a thread mark and are offered before
   the others. There are 11 early ones: S107, S108, S121, S127, S134, S135, S137, S142, S158, S196 and S199
   (12 since SP4: S158 can only follow S157, so S157 has the mark too).
   While one is waiting, show at most three other "?" bubbles in Chapters 1 and 2.

Limits to respect: on the PS1 the program has about 1.6 KB to spare, so this text must live in the episode packs
and never in fixed tables. On the GBA the cards must hold 30 fps like every other screen.

## 6. The show

### Season 1 ("Something in the Vapor"): one chain, not thirteen boxes

All thirteen planned episodes stay. What changes is the first minute and the last minute of each. Links that are
new are in *italics*; the rest is already in the series overview.

| Ep | Because... | ...so this week | It hands on |
|---|---|---|---|
| 101 Mingle Night | Sunny arrives with a shut suitcase, and the sign says 500 | Sunny wants to be the 501st, and says the first name | The pink "1" falls over the Wall |
| 102 Open Late | The "1" is gone and something behind the gate is chewing | Sunny knocks to get it back | He ate it. And: "Nobody knocks." |
| 103 Three Neighbours | *With no "1", the Mayor's rule applies: three neighbours must sign for you* | Steamy, Hattie and Grampy, *and three signatures* | A duck, a laugh and a packet of seeds that all face the Wall |
| 104 Fluffy Cupcakes | *Three signatures earn a housewarming* | The Mayor's toast slips; the thumps and the second boat come | The candle is lit, and the far glow blinks back |
| 105 Grand Opening | The glow comes closer each morning and nobody will mention it | *Somebody bottles it* and sells it | *Bloom's "decorative" thermometer reads GRAPE* |
| 106 Things Move | *So Sunny takes the thermometer to Bloom* | Three clues, while the house moves by itself | "It's in the air." |
| 107 The Bottle | It is in the air, so it gets into someone: Steamy | Two rites, one lost | "That was a PERSON." |
| 108 Don't Make It Weird | A person from over there. Only one neighbour admits to coming from there | Rivet names *the crowned cloud* and Vex's crate | *What the shop delivers is in half the kitchens in town* |
| 109 Muffin Recall | *One of those kitchens is Nana's* | Six muffins, and Nana says a name herself | Three rites in two weeks: Fuzz is out of dummies |
| 110 Buckwheat | The cure is running out | Fuzz looks for stuffing and finds his doubt | Every dummy's head stops facing *the same spot by* the Wall |
| 111 The Very Hungry Demon | Fuzz is spent when a whole street goes | Lulla, who is no priest, says the name | *So anyone can. The town knows now* |
| 112 Night Patrol | Pip wants proof for the grown-ups | The fog borrows Pip's voice; the loose brick has a friend behind it | *Crate tracks, from the Wall to the shop's hatch* |
| 113 The Cellar | The tracks end at the hatch | They smash the crate. *His quiet door is shut* | *So he takes the loud one.* The gate cracks |

### Seasons 2 to 5: one question each

| Season | The question | It starts because | It ends by handing on |
|---|---|---|---|
| 2 Hell Invades | Can we get our neighbours back? | The crate was smashed, so the gate was broken | We made him. And the pet has run off with the Mayor's fear |
| 3 Hellvile Park | Can we get the pet back? | It ran where that fear always runs: behind the Wall | The Wall falls, the contract is torn up, and there are two big dents under the last stone |
| 4 Park Life | Can we live together when it hurts? | The torn contract (page 412) has a price; Sunny's death is the first grief the town may not hide | The voices on the radio are borrowed, and the dents under the Wall move |
| 5 The final war | Will we turn our neighbours away because a voice told us to? | Season 4's scouts heard ferries turn back, and took it for a vote | People who know each other's names cross anyway |

Two roots make Seasons 4 and 5 grow out of the first three:

* **The borrowed voice.** The first possession, eleven years ago, spoke the children's fears *in their own
  voices*. The fog borrows Pip's voice in 112. So when a radio borrows Nell's voice in Season 4, we have been
  warned twice. The answer is always the same: somebody says it out loud in their own voice.
* **The torn contract.** In Season 3 everyone tears a page out of the 900-page contract. New Game+ already says
  that in Hell, tearing a contract is signing it. Use the same cause for the second invasion (decision 3).

### The pilot

The pilot already plants the suitcase and the shut gate. Its [story pass](../../show/ep101/STORY_PASS.md) already
follows this method, and its changes match the thread. Two of them waited for the owner's yes, because they add
lines (they are in the script since SP5, section 15): **F1**, Sunny wants to be counted (the back of the ticket, the sign), and **F2**, the Mayor takes the
sparkler, so the empty sky is what brings the fog. Together they add about 19 seconds, and the joined-up Act Four
gives 12 of them back. They are the pilot's version of this plan, so decision 1 covers them too.

### After the first game

*Hoof* opens on a strange print in United Park. If two big dents are seen under the last stone of the Wall, in the
game's festival and in the Season 3 finale, the second game starts from something we already saw. Nobody explains
it. Kevin puts a flowerpot in one of them. The print's meaning stays closed, as the
[sequel plan](../../sequel/PREPRODUCTION.md) asks (decision 4).

## 7. One calendar

| When | What | Giggs | Rivet |
|---|---|---|---|
| 32 years ago | The last Mingle with the little cloud. Giggs and Nox share a blanket, cupcakes and soup | 9 | |
| 12 years ago | Anvil builds the two-way fountain | 29 | 8 |
| 11 years ago | The cloud comes back. "Close the park." | 30 | 9 |
| 10 years ago | The Wall, the lock, the one-way drain, the contract | 31 | 10 |
| Today | You step off the bus | 41 | 20 |

Three lines in the shipped game did not fit it (corrected in SP1, with three more that turned up; section 12):

* **Ep 4.6, the summit's flashback** says "forty years ago". Giggs would be a baby. It should say "thirty-two years
  ago", which also makes it the same night he lost his cloud.
* **Ep 4.7, Charlotte** has sent cookies "through a loose brick" for "thirty years". The Wall is ten years old. It
  should say "ten years".
* **Ep 3.7, the Mingle flashback** says Rivet is six. She welded the lock one year later, "I was ten". It should
  say nine. The fountain flashback (and show 108) then has her at eight, not six.

Canon's own table had the same two mistakes: the shared blanket was "about 40 years ago" there, and Rivet was six
at the fountain. It also let the cloud stay away for "thirty years"; it was gone for twenty-one. All corrected in SP1,
in [`story_final.md`](story_final.md), the series overview and the show's canon digest.

## 8. Set-ups to add

The show keeps a list of what is planted and where it pays. The game has the same list since SP2:
`core/data/story/ledger.txt`, checked by `make -C core story-check` (18 payoffs, 10 people). These are the payoffs
that had no plant in the game's main story before SP1.

| Payoff | Plant to add (joint) | The show plants it in |
|---|---|---|
| The suitcase opens (epilogue) | 1, 2, and Interlude III | 101 to 113, never opened |
| Mother Nox (Ep 4.3, the summit) | 5, the half photo with the ladle | 101, two bowls |
| Grumbleguts breaks the gate (Ep 2.7) | 6, the rumble | 102, his whole debut |
| Lord Vapula is the crowned cloud | 11 | 105, 106, 111 |
| Page 412 (Ep 4.5, New Game+) | HAZEY in Ep 4.2: "Page 412 says nobody / stops! {..}I read it once. / It was very long." | 113 (the end card, "1 of 900"), Season 3 (Hazey, then the Pump room) |
| Charlotte (her gift in Ep 4.4) | name her with the burnt cookies of the prologue | 102, 112 |
| The print in *Hoof* | Ep 4.7, under the last stone: "(Under the last stone: two / big dents in the ground. / Older than the Wall.)" | the Season 3 finale |

## 9. Rules for every new scene

1. Join it to the scene before with **"because"** or **"but"**. If only "and then" fits, it is not ready.
2. A big surprise needs **two earlier plants**. Write them in the ledger first.
3. A person who matters is **heard of, or leaves a mark, before they arrive**.
4. Each episode **picks something up in its first minute and hands something on in its last**.
5. Every goal says **why** in the same line as **where**.
6. **A joke may come from nowhere. A plot point may not.**

## 10. Decisions for the owner

**Answered on 29 December 2026: "Approve story plan". Yes to all four.**

1. **The thread** in section 3: is this what the story is about? A yes also lets F1 and F2 into the pilot's
   script. *Recommended: yes.*
2. **Changing about 40 short lines in the finished game**: the 23 joints, the 15 goals and the 3 dates. No scene is
   added, moved or cut. *Recommended: yes.*
3. **Why the demons come back** in Season 4: the torn contract, the same cause New Game+ uses. The Duchess herself
   would stay in the game. *Recommended: yes. The other way is to leave it unexplained and plant that mystery from
   Season 3 on.*
4. **The two dents under the Wall**, so *Hoof* does not come from nowhere either. *Recommended: yes.*

Not needed now: what Sunny dies of in Season 4. It should be something the audience could have seen coming from the
season's first episode.

## 11. The work, in order

| Step | What | Touches | Checks | Size |
|---|---|---|---|---|
| SP1, **done** | The 23 joints, 15 goals, 3 dates and the new plants | `core/data/story/*.dsc`, text only | `story-check`, core tests, GBA `story`, `home`, `game`; PS1 RAM; goals still fit two lines | one session |
| SP2, **done** | The ledger as a file, and a check that fails when a payoff has no plant | `core/data/story`, `core/tools` | core tests | half a session |
| SP3, **done** | "Last time" on Continue, episode cards, the "because" line | `core/src/story*.c`, all ports | every port's build, fps, PS1 RAM | one or two sessions |
| SP4, **done** | Thread missions first | side mission offers | core tests, a full playthrough | one session |
| SP5, **done** | The chain of section 6 in the series overview; F1 and F2 in the pilot's script | `docs/show` | the pilot's own checks | one session |
| SP6, **done** | Seasons 3 to 5: the contract, the borrowed voice, the dents | `docs/show`, `docs/sequel/TV_CONTINUITY.md` | read against the owner's decisions | one session, with the Codex session |

SP1 needs decisions 1 and 2. SP5 needs 1. SP6 needs 3 and 4. SP2 to SP4 can start any time after SP1.
Two sessions share this branch: before SP1 or SP6 starts, its files go into the shared notes
([`SPRITES.md`](../held/status/SPRITES.md), [`PILOT.md`](../held/status/PILOT.md)).

Dialogue edits and added `say` lines do not touch the save lock or the flow lock
([`SCRIPT_LOCKS.md`](SCRIPT_LOCKS.md)). The hard rules stand: nothing here changes who may flirt, what children
see, or how heavy scenes are handled.

## 12. What SP1 changed

All 23 joints, all 15 goals, the dates and the new plants are in the game. It is text only: no scene, branch, flag or
save record changed, and both locks still pass. The main story grew by 27 boxes (1,172 to 1,199). The goals are no
longer than before, and each one still says where to go.

Where the final line is not the draft, the scenes themselves were the reason:

| Joint | What the game says now | Why not the draft |
|---|---|---|
| 3 | PIP: "New mission: get on the / sign! You're in pencil. / Paint takes three friends." In Ep 1.5 NANA answers: "The / Mayor's looking for paint." | The sign already shows your name in pencil, and the epilogue already pays it: "I went to paint your name / on the sign. Pip had / beaten me to it." |
| 4 | All three send you on: Steamy to Hattie, Hattie to Grampy, Grampy to Steamy | You can meet them in any order. The odd duck stays with Steamy, because she needs it in Ep 2.4 |
| 8 | "BZZT. Dr. Bloom: Your / thermometer texted me. / It says GRAPE. Come in." | The thermometer hangs in your cottage and the scene is in the shop |
| 13 | "(From the top of the wheel / you see where all the fog / came from: the graveyard.)" | The nests can be done in any order. This is true in all of them, and it does not give the small stone away |
| 16 | FUZZ: "That fountain fed the tower / by the Wall. The one that / was a vape shop." Then: "It's cracked now. And Lord / Vapula is at the top, / getting hungry." | He already said "four nests, one tower" in Ep 3.1. What is new is why it must be now |
| 21, 22 | NOX: "The night shift comes up at / dawn. They'll hold the gate / for you. I asked." Ep 4.5 opens with Anvil and the night shift holding it up | You sleep first and reach the gate in the morning. Both goals of Ep 4.4 say dawn now |
| The dents | "Under the last stone: two / big dents, side by side. / Older than the Wall." Then: "Kevin puts a flowerpot in / one of them. It's fine." | A plant hides better under a joke. The print in *Hoof* has two toes |

Also corrected on the way, because the same reading showed them:

* **Three more dates.** Mother Nox in the side mission about the two halves (forty years ago is now thirty-two),
  Nana's sourdough starter ("older than the Mayor", so fifty and not thirty), and the mission "Day 3,653", which opened
  after Tallyworn had written 3,661. It is "Day 3,662" now.
* **Five people who changed pronoun between scenes:** Clinker, Ploddy, Hazey, Keysie and Lagspike. The lines now follow
  the roster.

Spanish: 27 new boxes and the reworded ones show in English until the translation pass, like every rewritten line
([`SCRIPT_LOCKS.md`](SCRIPT_LOCKS.md) section 6).

## 13. What SP3 added

A player who loads a save, starts an episode or opens the quest log is now told where they are and why
([`docs/STORY.md`](../../STORY.md), "What just happened, and why"; the code is `core/src/story_recap.c`):

* **After a load:** the episode's card, the goal, and one line. *"Last time: Your key was in a muffin. And Nana gave
  you a warm egg."* One press closes it. No scene starts before it.
* **When an episode starts:** a card under the goal for about three seconds. *"Chapter 1 - Episode 2 / The Key in the
  Muffin"*. A full playthrough shows 28 cards in order: 27 episodes and the epilogue. Interlude III has none: it is one
  long quiet scene.
* **In the quest log:** the episode's name under the chapter, and *"Why: ..."* under the goal. The list below it shows
  what you have done in this chapter; the step you are on is the goal, so it is no longer in the list twice. On light
  windows the headings were white on pale pink. They are readable now.

"Last time" and "Why" are the same 59 sentences, one for each goal. A test fails when a new goal has none.

Where this differs from section 5: the reasons live in the episode packs, as planned. The **names** of the episodes are
in the story program instead. A card must come up the moment an episode starts, and on the PS1 a pack is a disc read.
The story program is itself loaded from the disc in one piece, so the names cost no memory that stays.

Measured: PS1 74,816 bytes free, the same as before. GBA 8 bytes of memory. On the GBA walking with a card up stays at
30 fps; while the "Last time" box stands a frame costs 7 ms (20 ms without it, because the world stands still); the
quest log's page costs 24 ms instead of 20. The first half second after a load was under 30 fps before (the map fades
in while the town catches up) and still is: 9 of its frames take 50 ms, it was 7.

Spanish: the names and labels are translated (`core/lang/es/ui_story.tsv`). The 59 sentences are story text and stay
English until the translation pass.

## 14. What SP4 changed

**Fewer people ask at once, and the mystery asks first.** In Chapter 2 more than thirty people have something to ask,
and a map holds 24 of them. Small errands came first, so the missions that carry the mystery were often not in town at
all. Now twelve missions have the thread mark: the eleven of section 5, and S157, because S158 can only follow it.
Their givers show a purple "?" and are always in town. While one of them waits to be taken, Chapters 1 and 2 show
three others at most, so 7 to 11 people have a bubble instead of 19 to 24. What you take makes room for the next.
Nothing is lost.

**Nobody pops in or out.** The cast of the town changes with every step of the story. People used to vanish, appear
or jump to another spot in front of you. Now whoever you can see stays, and who is new waits until you look away.

**The whole game, on foot.** The plan asked for a full playthrough. The old test finished the main story by jumping
from place to place. The new one (`core/tests/test_walk.c`) presses the buttons and walks: the main story twice, all
108 side missions that are written and all 49 old errands. It found faults that had been there for a long time, and
all of them are fixed:

* **Episode 3.1 could not be passed on foot.** Rivet stood behind Nana in the church's shelter. Seventeen people had
  twelve places there, and one place closed the way in.
* **Two of the twelve mysteries could never be finished.** The little grave of "Flowers for a Cloud" (S196) was inside
  the graveyard's fence. In "Ignore That One" (S134), and in "Night Patrol" (S101), the person to photograph vanished
  right after the hug or the walk.
* **Photos and walks together never worked in the main town**, because its number is 0 and the code read that as "none".
* **You could get stuck for good** on the corner of a stair.
* **The second game of a session could stop in Interlude III** for good, and a task that was under way came along from
  the other save.
* **People stood in trees, lamps, barrels, a mailbox, the park's fountain and lava.** They have places of their own now.
* **Two pump workers of Episode 4.2 never offered their errands** (Q31, Q35), and at the cloud in front of the vapor
  shop (Q12) A always talked to Ribbonetta instead of taking the picture.
* **Search tasks never said which town they meant.** Now the goal says it when you are in the other one.
* A cutscene closed with START and SELECT left its music and its effects running.

When a photo needs somebody and they are not there yet, they now walk in from the edge of the picture.

Measured on the GBA: walking and running with the new cast stay at 30 fps; one change of the cast costs 8 to 9 ms once,
as before; somebody who walks in for a photo costs at most 5 ms, once. GBA: 80 bytes less memory free (3,932), the
same stack. PS1: 30 fps, 76,992 bytes free, 74,816 before ([`docs/PS1.md`](../../PS1.md), last section).

## 15. What SP5 changed

**Season 1 is one chain.** Every episode in the [series overview](../../show/SERIES_OVERVIEW.md) now opens with its
*joins*: what its first minute picks up and what its last minute hands on. Season 1 asks one question, *will this town
say what it did?*, and the thirteen episodes answer it a step at a time. The overview also has the one thread for all
five seasons and who carries which thing from one episode to the next.

**The pilot follows from itself.** The six changes of its [story pass](../../show/ep101/STORY_PASS.md) are in the
[script](../../show/ep101/PILOT_SCRIPT_v2.md) and the [beat sheet](../../show/PILOT_BEATSHEET.md):

* Sunny wants something we can see. A ticket at the town sign says you only count once the Mayor has welcomed you, so
  the stalls of Act One are one search for him and for the pages of his speech.
* Pip has brought the only sparkler in town. The Mayor puts it in his pocket "to keep it safe", so at nine there is
  nothing in the sky, and that is why something knocks.
* The tin with the names is on Nana's stall from the start.
* At the climax Sunny, who can't speak, holds the page up, and Pip reads the name out.
* Act Four has four movements instead of seven endings. The Mayor lights the one firework with the sparkler he took.
* The first thing Sunny owns in the new house is a key on a nail.

It has nine more lines and the same length, 22:00: Act One is 12 seconds longer and Act Four 12 seconds shorter.
Where the finished pages differ from the plan, and why, is in the story pass, section 10.

**The pages check each other.** The pilot's times stand in seven documents, and its word counts were kept by hand: 23
of them were wrong. `show/tools/show pages` now compares everything with the beat sheet, `--fix` writes the counts, and
a test does the same (`show/tests/docs`). It found one real mistake: in 2-07 the talk was about ten seconds longer than
the scene. It is shorter now, and it ends on Nana setting off for the tin and Pip holding her paw, so there is a reason
why Sunny goes.

Not done here: the scenes themselves. Two of the pilot's scenes are drawn on the new pages (Sunny holds the sheet up,
Pip reads it). About sixteen still show the old ones, and the new lines are not recorded.

## 16. What SP6 changed

**All five seasons are one chain.** Section 6 of the [series overview](../../show/SERIES_OVERVIEW.md) now has the
question of each season, what starts it and what it hands on. Under it stand the four threads that lead into the last
two seasons: where each is planted and where it pays off. The scenes themselves are in the
[United Park treatment](../../sequel/TV_CONTINUITY.md). The other session wrote its ferry, clinic and shelter scenes, and
every sentence of them is still there. What is new leads into them.

* **Page 412.** The show uses what the game already has: Hazey's foghorn, the torn pages, the form everyone must sign
  (S217), the pen Signhere keeps, and the sheet on the gatehouse door with VOID across it. In Season 4 the letters go,
  one by one. They come back by morning, and neater. It is Signhere. He knows that in Hell a torn page is a signed page.
  But it was the first contract nobody was sorry about, so he says "It's fine", like everyone in this town. He tells
  the truth in episode 17 of the last season.
* **What the page says** was not in the plan. "Nobody stops." has small print now: "In the event of a stoppage, the firm
  accepts whoever is left behind." This gives the other session's scouts their reason. They borrow voices to see
  whether one bank would leave the other. It also says how the war ends: nobody is left behind.
* **The borrowed voice** has three plants before the radio, not two. The third was in the game all along: in Ep 4.5 the
  fear in your pet talks like the Mayor, and lets go when he says it himself. The ferry's evening call, with its
  squeal, is in the background from the first episode of Season 4, so we know it before somebody borrows it.
* **The two dents** lie under the last stone, with Kevin's flowerpot in one. In Season 4 the forklift goes by, all his
  paint pots hop, and the flowerpot stands still. That is the first sign of the still water that saves the ferry.
* **The count.** When Sunny dies, the Mayor climbs up to make 1,001 into 1,000. At the top it still says "and Sunny." in
  Pip's pencil, and he comes down again. In the last minutes of the series there is no number on the sign any more.
  There are names.

The causes are the owner's decisions 3 and 4. How they are staged is a proposal, and the overview marks it as one
(its section 8, D11). What Sunny dies of is still open (D12). The meaning of the print stays closed.
