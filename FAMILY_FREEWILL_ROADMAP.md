# Family free will, switching and story roadmap

Owner: freeplay / life. Written after F2 (family dashboard) landed.
Goal: the household is a living cast. You can care for everyone, switch to
play as any member, and while you are not controlling them they live on their
own: they look after each other, keep and grow the relationships you built,
can help (or hurt) the story, and can be lost to the story or to random
disasters.

## Ground rules (from SCRIPT_STYLE R5/R6 and family.h, not negotiable)
- A minor is never shown dying. A child, toddler, baby or teen can be hurt,
  sick, scared or "move away" (FAMLOSS_GONE); only adults, elders and pets
  can die, and never as a joke.
- Every loss goes through `family_lose()` so it leaves a memorial, shows a
  toast, and respects the Loss option (`family_loss_set`).
- Nothing new is written to a save while the household is empty. Any new saved
  byte is a new LIFE section (add-only) and must pass test_save_budget.
- Everything must run on the GBA (household cap 10, no big tables, no heap).

## Done
- **F2 v7**: Family screen, add-member wizard, memorials, island menu entries.
- **F2 v8 (this step, the easy part)**: Care for everyone is now a real menu
  (Quick care that gives each member what they need most, Choose the care...
  play / talk / clean / comfort, and Check on everyone, a short report of who is
  low on what). The list marks members who need care and tags the one you are
  controlling. "Play as them" is in the member menu; it explains itself until
  the play-as package lands, then switches for real.

## Phase 1: Switching (needs PA1)
Depends on: PA1 (playas.c: `playas_switch`, `playas_available`, `playas_can_be`).
Today these are weak defaults, so nothing can be switched yet.
- Family screen: "Play as them" already calls `playas_switch(id, TAGIN)`.
- Add a recent-characters strip (`playas_recent`) so you can hop between the
  family and your hero in one press.
- Story stays the hero's (`playas_story_locked`): while you play a family
  member, story writes are refused. Free play has no such lock.
- Size: S once PA1 exists. Tests: journey that switches and switches back.

## Phase 2: Free will for members you are not controlling (F7)
A small daily pass, run from sim.c `day_rollover` next to `family_loss_daily()`,
skipping `playas_avatar()`.
- Residents already have the sim (needs, moods, relationships); they simply keep
  living. New: members of the household tend each other (an adult feeds or
  comforts the lowest-need minor or pet; a partner comforts a low partner).
  That calls `family_care()` so neglect stops, with a news line now and then.
- Pool members (people and pets who are not citizens) have no sim record, so
  they need a tiny state: **bond** (0..15) per member, and a **mood** nibble.
  Needs one new LIFE section (`LIFE_SEC_BOND`, 1 byte per member, 20 B worst
  case, 10 B on GBA) rather than touching `FamilyMember`.
- Autonomy level option (Off / Gentle / Lively) in Options, saved with the
  other options. Off = today's behaviour.
- Size: M. Risk: save budget (small); sim determinism (use the town RNG only).

## Phase 3: Relationships that carry on (F8)
- Residents: their friendships, crushes and couples already advance in the sim;
  make sure household members count (no skipping because they "live with you").
- Pool members: bond with the player and with each member grows when they are
  cared for or spend the day together, decays slowly when ignored. Bond gates
  events (a child confides, a sibling squabbles and makes up) and endings facts
  (`life_ending_facts`: kids, best friends).
- A "Family" tab line per member: "Close to Pip", "Wants more time with you".
- Romance rules unchanged: `playas_romance_ok`, LS0 stage gate, minors never.
- Size: M. Depends on Phase 2's bond byte.

## Phase 4: Contributing to the story (F9, with LS3 / LS4)
- Household members can help story beats once the story is cleared: an adult
  member with a skill (job, hobby, persona) can be "away helping" for a day and
  bring back an item, money or a news line; a bond-5 child can leave a small
  gift. Uses the existing life-event engine (LS3), reserved callback block
  `CB_LIFE_FIRST..CB_LIFE_LAST` (16 callbacks), not new story code.
- Never required for the main story; it is a bonus, so skipping it costs nothing.
- Size: M-L, mostly writing (events text, English first, Spanish batch later).

## Phase 5: Story deaths and random disasters (F10, with F6 and LS3)
- Disasters (storm, fire, illness wave, demon night, power cut) are daily rolls
  at a low chance, weighted by the Loss option and the hero's progress. Each is
  a life event with warning, a choice for the player when in control, and an
  automatic outcome when not.
- Outcomes by stage: adults and pets can be lost (`family_lose` with
  FAMLOSS_ILLNESS / FAMLOSS_DEMON); minors are hurt, scared or sent away to
  safety (FAMLOSS_GONE), never shown dying. The player always gets one
  chance to prevent it: a warning day, an item, or being home.
- Story hooks: certain chapters can put a household member in danger as a
  story beat. Those use hand-written scripts (no random death), flagged so that
  Loss Off turns them into a rescue.
- Memorials (already in F2) show them afterwards; the endings read the count.
- Size: L. Needs a content review pass (tone), tests for every rule above.

## Order
1. PA1 lands (not ours) -> Phase 1 (tiny).
2. Phase 2 and 3 together (one new save section, one daily pass).
3. Phase 5 disasters without story hooks (random events are self-contained).
4. Phase 4 and the story hooks of Phase 5 with the LS3/LS4 writing.

## Decisions (owner, 1 Nov 2026)
- **Hub shortcut**: SELECT on the island hub now opens Family (reserved journey
  `life_care_all`). The Boreagotchi moves to the START menu (journey `life_pet`
  is now START, Down, Down, A). Inside Family, SELECT/L/R still flip the tab.
- **Autonomy**: a "Family free will" level, default **Normal**: Off, Min,
  Normal, High, Subconscious (the most, and silent). Set from Family >
  Care for everyone > Family free will. Saved in the family section's spare
  header byte (0 = Normal), so the default costs nothing and old saves load as
  Normal. Daily pass: `family_freewill_daily()` in sim.c `day_rollover`, before
  `family_loss_daily()`.
- **Lost partner**: leaves a **grieving** state for 14 town days (derived from
  the memorial, nothing saved): your shots do 50% damage rising back to 100%,
  and hits on you do 125% falling back to 100%. The partner ending route is not
  ended (F6 can still tune the tone).
- **Children**: amended R5. A minor can be lost to illness or Hell (never old
  age or neglect), only while Loss is on, always off-screen and gentle (toast
  "has gone to rest", a memorial). Loss Off keeps them safe (a rescue).
  `docs/design/story/SCRIPT_STYLE.md` still says children never die: it needs the
  same amendment before any story beat uses this.

## Done in this step (Phase 2/3 core)
- `LIFE_SEC_BOND` (id 9): one byte per household member in table order, low
  nibble bond 0..15 (default 3), high nibble mood 0..15 (default 8). Length = member
  count (20 B worst, 10 B on GBA, 4 B header); omitted while all are default. It
  uses exactly the 24 B `LIFE_SZ_SPARE`; test_save_budget passes.
- A care act (yours or a housemate's, `family_care`) raises bond and mood by 1.
  Each day a pool member nobody cared for loses a bond point 25% of the time
  (only while free will is not Off). The Family list shows "Close to you"
  (bond 10+) or "Wants more time with you" (bond 0-1).

## Done: Phase 5 disasters (no story hooks)
- `family_disaster_daily()` (sim.c, after free will, before the loss pass): with
  Loss on, 4% a day to warn about a disaster aimed at a non-avatar member
  (illness wave, demon night, storm, fire, power cut). Warning toast + news now,
  outcome next town day. Care in between (you or a housemate) saves them.
  Illness/demon can take adults, elders and pets; a minor only one time in three
  (else they pull through); storm/fire/power only drop mood. Nothing is saved
  (a load cancels a pending one). Loss off: no disasters.

## Done: Phase 3 bond-gated events
- `family_events_daily()` (after free will, before disasters; Off = none,
  Subconscious = silent): a member you are close to (bond 10+) may confide in
  you (news line, mood +3); two non-pet housemates may squabble (moods -3) and
  make up the next day (moods +5). Words only, kid-safe, nothing saved.

## Done: Phase 4 household helpers (bonus, no LS3 yet)
- `family_help_daily()` (before the events pass): a member with bond 5+ may
  lend a hand. Adult, elder or teen: brings home H$20-60. Child: leaves a
  cupcake, flowers or plushie in your bag. Baby or toddler: a smile (news only).
  3-14% a day by free will level, silent at Subconscious, never when Off, never
  pets or the avatar. In a STORY island it waits until the ending was seen
  (`STORY_CH_DONE`); free play has no wait. Not yet wired to the LS3 life-event engine / `CB_LIFE_*` callbacks.
- No household = no RNG draw in any of these passes (test_sim's news hash).
- `SCRIPT_STYLE.md` now carries the owner's child-loss amendment.

## Done: Phase 3 "Close to Pip" (member-to-member, derived)
- `family_close_id(id)` / `family_close_line(id)`: the housemate a member is
  closest to is derived from the two members' bonds with the player (both 8+,
  highest combined bond wins, lower table slot breaks a tie; the avatar is never
  a candidate). No new saved byte (the bond section is full), no RNG, so a load
  always agrees with what was shown. The Family list shows "Close to Pip" when
  the member has no player-bond line to show ("Close to you" / "Wants more time
  with you" still come first). LS5 can read `family_close_id` for best friends.

## Done: PA1 landed, Phase 1 and LS5 facts are wired
- `playas.c` is in the tree (strong `playas_switch`, `playas_recent`, `playas_story_locked`). Family > "Play as them" and "Switched back!" switch for real (`fp_family.c`), the recent-characters hop is in `overworld.c` / `playas_scene.c`.
- `life_ending_facts` is strong in `family.c` (household, kids, best friends via `family_close_id`, neglect deaths). `make -C core test`: 722 passed, 0 failed.

## Done: Phase 4 away helping (no LS3 yet)
- An adult, elder or teen with bond 5+ may leave for a day (`family_away_start`, news "headed out to lend a hand"; the Family list shows "Away helping today"). The next town day `family_away_return` brings home H$20-60 (two days in three) or a small find (scrap, gears, glitter, flowers or a blood orange). One trip at a time, nothing saved (a load cancels it), not when free will is Off, silent at Subconscious, a lost member or one you now play brings nothing. Children, babies and toddlers still give their gift or smile at once and never leave. Same story wait as before. Test: `family_away_helping`; `make -C core test` 723 passed, 0 failed.

## Done: E11 Mature on the options screen
- Game page, last row: **Mature** (Off, Censored, On; the pack level comes with a pack). Lowering it never asks. Raising it asks for the grown-ups' code first when one is set (SCENE_SECURITY_CODE, ASK; three wrong tries lock it as before, backing out changes nothing), then "Are you 18 or older?" (default No). With no code set only the 18+ question is asked. "Reset page" puts Mature back to Off. Tests: three `e11_options_mature_*` in test_options_store.c; `make -C core test` 726 passed, 0 failed.

## Done: E3 secret finales E10 and E11 (rules only)
- `ending_resolve_finale` now ranks secret above the rest: E11 (needs `SF_NGPLUS`, `SF_BOTTLE_SEEN`, `SF_SUITCASE_OPEN`), then E10 (every secret sparkle that exists, slots 0..7 and 16..31, plus dream D2 played), then the provisional good rule. `ending_check_sparkles()` also fires when the last sparkle is found after the finale. Tests: `ending_e10_*`, `ending_e11_*`; `make -C core test` 728 passed, 0 failed. Nothing sets `SF_NGPLUS` yet (the NG+ restart is not built), so E11 cannot fire in play until it is.

## Still open
- The new family screens, toasts and event lines are English-only until the L8 re-translation pass.
- The ENDING_E02 finale rule (`ending_resolve_finale`: household 3+ and no neglect deaths) is still the provisional one; the real good-ending rule is a design call for you (E3), the bad ones are E4.
- Phase 4 is wired to the LS3 life-event engine / `CB_LIFE_*` callbacks (LS3's engine landed 2026-11-03 in `core/src/life_events.c`; away helping still runs from `family_help_daily`, and the disaster hooks are still to wire), disaster story hooks (hand-written scripts, Loss Off = rescue), and an owner tone check of the disaster, loss and event lines (a first read found them kid-safe and non-graphic).

## Done: F5 part 2, pets grow old and the uplift (doomo-lifesim1-pet-uplift-nov05i)
- A pet is old after `FAMILY_PET_OLD_DAYS` (45) town days here and passes peacefully `FAMILY_PET_OLD_PASS` (31) old days later (Loss on only; a warning toast 4 days before). Nothing new is saved: the old days use the pet's own age bits.
- The uplift (`family_uplift`): the story's finish unlocks it (UL_LIFE_PET_UPLIFT, with household tier 1); a pet with bond 8+ becomes a talking, playable housemate who never grows old and is never a partner. The family menu has the row; stories can call `CB_FAM_UPLIFT` / `CB_FAM_UPLIFT_OK`.

## Household coherence pass — 2026-11-28 (candidate)

- Daily autonomous care selects available, capable caregivers and living or ghost recipients, skips an away helper, ignores corruption as a low need, and distributes High/Subconscious care among distinct recipients. Dependents win equal-need ties.
- Existing resident hygiene, energy, happiness, sanity and social stats receive small matching care actions; ghosts do not receive hygiene care. Pool members retain compact neglect and mood records. No invented meals or medicine, no automatic inventory spending. Actual resident-to-resident care credits the pair rather than the avatar; pool-to-pool relationship storage is a later task.
- No save layout changes, no added persistent RAM fields, bounded daily pass, and no new loss rules. Preserve all family age/safety gates.
- Regression cases: duplicate recipient, away caregiver, invalid/dead target, corruption, actual caregiver attribution, and no fake consumable/ghost care. Isolated extracted-function host harness: baseline 10 of 17 failed, candidate 17/17 with UBSan. Full native and console CI still required.
- Next: reliable household membership/residence transactions, actual pairwise bonds for pool identities, daily schedules and shared activity queues, resource-aware optional care, clearer family UI; retain existing save compatibility and hardware budgets.

## Group-care consistency follow-up (candidate)

- Group quick/selected care now uses a home-and-available participant gate like shared family activities. Excludes the current avatar, away helpers, residents elsewhere/asleep, deceased or possessed residents. Ghosts do not receive hygiene care. Too-tired residents are not counted as playing.
- Include social need in the dashboard's priority scan; do not treat ghosts' hunger or hygiene as unmet. Count an urgent need as helped only if its value actually improves, and distinguish unavailable residents in the check-on report. No inventory spending or save format changes.
- Isolated C helper harness (minimal stand-ins for resident/family queries): 14 checks; former behavior fails 11, candidate passes 14 with UBSan. This is not native game or console execution. Added a native scene regression for present/away and social priority; exact-head CI remains required.

## Pairwise resident relationship coherence (candidate)

- A resident's closest housemate now comes from their actual saved relationship edge (score >=25), not two unrelated bonds with the player. Exclude invalid/deceased residents and the current avatar. Ghosts remain eligible under the existing life rules. Pool-only bonds keep their legacy compact fallback; mixed pairs no longer invent closeness. No new persistent RAM or save fields.
- Isolated C function regression: baseline 11 failures / 15 checks, replacement 15/15 under UBSan. Native integration test added for actual relationship scores, death/ghost handling and pool separation; full core/console CI and visual profiling remain required. The isolated harness uses minimal stand-ins for the real roster and relation APIs.

## Research integration: reliable life-event eligibility (candidate)

- Daily household social events exclude away helpers, the current avatar and invalid/deceased/possessed residents. These are day summaries, not an instantaneous location check at midnight; ordinary resident schedules and ghost interactions remain supported.
- Old-stories eligibility now counts eligible elders without drawing RNG. Random participant selection occurs only when the event actually fires. No persistent memory or save-layout change. Added native regression for repeated eligibility queries, two elders and an away elder receiving no mood award.
- Isolated C eligibility harness using stand-ins for family/resident APIs: original behavior 10 failures out of 17 checks; replacement 17/17 under UBSan. Full game build and console tests are pending. F9 helper-reward eligibility, actual resource-backed event effects, household-only pair bonds and coherent action scheduling are still follow-up tasks.

## Household-help availability and reward consistency (candidate)

- Shared eligibility for helper selection, direct rewards, departure and return excludes the active character, pets, the away helper, low bonds and invalid or possessed/deceased resident records. The existing living/ghost rule and age-based departure rules remain intact. Re-check before rewarding, including after an away trip. An empty eligible roster no longer draws RNG. No new save fields or persistent memory.
- Isolated extracted C helper regression using minimal roster/relationship/inventory stand-ins: baseline 16 failures out of 26 checks; candidate 26/26 with UBSan. Native integration regression added; exact-head core/console CI pending. This does not yet persist away trips or limit all distinct legitimate helper events to one per day.

## Preserve helping trips through saves (integration branch)

The existing eight-byte family records now store a pending helping trip in the formerly zero reserved byte (one marker, no additional save space). Older records remain valid; old builds ignore this optional marker. Loading does not award any reward. A successful return consumes the trip; malformed or duplicate markers clear only the trip, and removing the member clears its marker before a pool ID can be reused. Existing age, role, active-avatar and availability checks still gate reward delivery. Isolated extracted codec regression: baseline 6 failures out of 53 checks; changed codec 53/53 under UBSan. Added LIFE-chunk integration tests for a pending trip and reused ID. Full console verification required.
