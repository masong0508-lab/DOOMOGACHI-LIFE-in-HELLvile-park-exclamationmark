# Sequel portable mechanics prototype

This is an isolated C99 prototype, not a playable sequel or an original-game change.

## Life ledger

- 100 playable lives including the founder; hide count above 10, reveal exactly once per forward timeline upon reaching 10.
- A permanent active-character death commits a strictly increasing event ID. Wrong actor, duplicate/stale event, pending succession and exhausted timelines cannot spend more lives.
- A voluntary switch between eligible living characters costs nothing. Succession requires explicit selection and remaining lives. Eligibility is supplied by the authoritative world roster; the prototype is not a substitute for validating identity, health, age, availability and estate rules.
- The 20-byte HFL1 record uses explicit little-endian fields and CRC32. Corruption/invalid states are rejected without changing the destination. This is a wire format experiment, not the complete save system or authentication.
- Integrate death, ledger, roster, estate, research, RNG and successor state in one recoverable game-save transaction. Allocate monotonic death event IDs within the timeline; never reuse them after a committed death. A load of an earlier save intentionally restores the earlier timeline. Recoverable incapacitation and NPC deaths must not call the permanent-death operation.

## Build and test

```sh
cd sequel/prototype
cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all life_ledger.c test_life_ledger.c -o /tmp/hoof-ledger-test
/tmp/hoof-ledger-test
```

Local host result: 5,516 checks, zero failures. Exercises the entire 100-death sequence, the exact warning boundary, successor and switch guards, duplicate events, restoration of earlier saves, and single-bit corruption in every record byte at every death. No native console build, UI integration, mortality balance, actual first-game import or hardware timing is claimed.

## Next implementation slices

1. Versioned persistent person IDs and eligible-candidate views (not raw pointers). Sort deterministically using role-relevant combat, research, health and household availability; no hidden exact lifespan on screen.
2. Atomic save transaction with estate and roster changes, then interrupted-write and real game-save import tests. Preserve all source saves.
3. Bounded calendar/household scheduler and a terrestrial sample/research prerequisite chain. Prototype field survey, laboratory analysis, chemical decoding and coordinate confirmation independently of the Parkship's later milestone.
4. Port feasibility builds for the four primary platforms, then GameCube/PSP candidates. Profile real RAM and frame time before locking asset limits.

See [preproduction](../../docs/sequel/PREPRODUCTION.md) for design constraints.

## Successor ranking prototype

Provides seven sort modes (mission readiness, combat, research, health, age, family and travel), three mission-specific readiness formulas, and filters for descendants, household members and other citizens. Previews four learned skills with a world-authorized 0–80% transfer fraction; never changes genetic traits, health, age, inventory or the input roster. The 16-entry paged query uses stable person-ID tie breaks and no dynamic allocation. Use a stable unique-ID roster snapshot and restart pagination when query or roster changes. Eligibility and the right to inherit are authoritative world-model decisions; these routines do not authorize succession or commit estate changes.

```sh
cd sequel/prototype
cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all successors.c test_successors.c -o /tmp/hoof-successor-test
/tmp/hoof-successor-test
```

Local C99/UBSan: 3,030 checks, zero failures. Covers a 1,000-person paged roster, stable order, mission-dependent ranking, invalid input, preview bounds, selection filtering and immutability. No native console/UI, actual save import, genetics or integrated death/estate transaction is claimed. Score weights and transfer cap are experimental balance choices. Next: roster adapter, eligibility validation at selection, atomic estate and death-ledger save transaction, compact console UI and research/calendar progression.

## Fictional vice and recovery prototype

Eight-byte logical per-person state (four-byte event cursor and four one-byte fields). Authorized fictional choices update bounded pressure and impairment; a deterministic per-event hash introduces variable dependency risk. An authored adult incident is represented only through its aftermath, care needs and a readiness penalty, not as a player-administered action. It never creates dependency or a reward merely because someone was harmed. Support and recovery are available without requiring a purchase. Adult choice/incident gate is 21 in this prototype; actual roster and consent authorization must be validated by the world model. Every effect is fictional balancing, not a model of real substances, treatment, dosage or recovery time. Do not expose actual product instructions.

```sh
cd sequel/prototype
cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all vice.c test_vice.c -o /tmp/hoof-vice-test
/tmp/hoof-vice-test
```

Local C99/UBSan: 4,492 checks, zero failures, including 256 reproducible seeds, event replay prevention, bounded state, age/authorization checks and support/recovery. No native console runtime, UI, persistence, NPC consent validation or campaign integration claimed. The caller must schedule authorized events exactly once and validate age, permission, identity and event IDs; state belongs to the affected person and must never be transferred automatically to a successor. Keep clinic/support routes viable without mandatory purchases. Verify explicit portable save serialization and integrate alongside household, health, finances and mission readiness before shipping.

## Persistent research progression prototype

Eight project nodes use an acyclic prerequisite graph. Field survey, sample archival, imaging, deeper fictional probing, code discovery and coordinate validation form one route. Engineering can progress once imaging is complete; construction requires both validated coordinates and completed engineering. Progress and institutional supplies belong to the world, not the player. Each authorized work event uses bounded game points and consumes shared research supplies; replay, unavailable projects, invalid events and insufficient stock cannot mutate the state. The explicit 32-byte HFR1 record uses CRC32 and rejects invalid prerequisite states. The caller must verify real completed activities, transfer actual resources and commit the project and world state together. These are provisional balance values, not real chemistry or campaign duration. A complete construction project does not yet launch a real ship or override story/crew/infrastructure gates.

Local C99/UBSan: 4,480 checks, zero failures, including ledger succession during research, serialization at every work step and corruption rejection. All four standalone prototype suites were also rerun: 5,516 life-ledger, 3,030 successor, 4,492 fictional vice and 4,480 research checks. Dedicated Hoof prototype CI now runs these tests separately from original-game console CI. No console executable or full campaign is claimed. Next: integrate actual world resources, authored samples, coordinate records, work roles, visible activities, atomic save transactions and a measured terrestrial vertical slice.

## Integrated campaign checkpoint

HFC1 joins the life ledger, institutional research and active learned skills in one 68-byte explicit, CRC-protected record. A shared monotonic event serial prevents replay across these modules; only the active person can commit authorized work and supplies, and no active-person work proceeds during pending succession. An authorized successor receives the bounded learned-skill preview while ordinary character switching transfers no skills. Failed commands and invalid records leave the previous snapshot intact. The combined compilation revealed a name collision between the engineering skill and research project; the research constant is now HOOF_PROJECT_ENGINEERING, preserving its numeric value and wire format.

Local strict C99/UBSan, using exact upstream component blobs: 8,449 checkpoint checks and 4,480 research checks passed. The checkpoint test exercises all eight projects, succession during ongoing work, and single-bit corruptions at each work step. Dedicated prototype CI now builds the combined module. This is an in-memory transaction and a serialized record, not yet a durable console save journal or a complete world roster. The caller must authorize actual resource transfers, death, selection and living character state; persist roster skills and estate changes with the checkpoint; and handle independent NPC activity outside this player-action layer. Full console rendering, input, household scheduling and campaign playability remain unimplemented in this prototype.

## Resource-backed household checkpoint

**November 29, 2026 — empty-pantry recovery:** When food is exhausted and a
meal is needed, the scheduler still prefers a capable well-fed adult for the
12-fund shopping activity. If none exists, the first capable hungry adult in
the existing need/person-ID order can buy the two servings. Children, away
members, members below 35 health after daily drain and members below 30 energy
after daily drain cannot shop. Shopping remains the adult's one featured
activity; other hungry members can eat immediately, while a solo shopper can
eat the following day. Existing pantry food is served first.

The 645-check household suite includes solo and dependent recovery, the
well-fed preference, stable ties, exact funds/health/energy boundaries and
save/reload between shopping and eating. The prior scheduler fails 26 of these
assertions. All 15 strict C99/UBSan suites now pass 41,376 checks. HFH1 fields,
record size and resource costs remain unchanged.

HFH1 contains the existing campaign checkpoint plus one household of up to ten living roster entries, each with four needs, availability, employment, the last committed featured daily activity and its social partner (if any). A deterministic daily pass consumes actual pantry servings, can buy two servings with household money, prioritizes urgent meals and rest, records reciprocal social participation, earns bounded wages only for adults with employment, and permits requested active-character research only when needs and institutional supplies allow. An explicit material donation debits the household stock and credits campaign research stock together. The schedule rejects repeated/skipped dates and pauses for pending succession. Away residents are left for their own simulation; no automatic permanent death is modeled by this household layer. Day costs, wages and thresholds are prototype balance values, not final in-game economics. Stable person IDs, eligibility, living roster, authorized research access and actual resources must come from the world model; the test explicitly updates the household roster after succession. One featured daily activity is a simplified abstraction and not a final hourly schedule. Explicit work practice reserves an employed adult's existing study activity, pays six opening funds, and raises the existing wage skill by up to ten (cap 100). It earns no wages or institutional research that day. The next ordinary work activity uses the existing integer wage formula; ten skill points do not always increase the wage. This plan adds no saved activity ID or household wire field.

The explicit little-endian 252-byte record binds both snapshots with an outer CRC and validates duplicate IDs, fields and reciprocal social records. Loading a malformed record does not mutate either snapshot. No heap allocation. This is a logical checkpoint, not an actual durable console save journal, multi-household world, real-time animation system or playable build. Local strict C99/UBSan using exact upstream campaign, life-ledger, research and successor components: 552 checks passed; the initial no-op scheduler failed 284 of the same 552 checks. Dedicated prototype CI now compiles and tests this combined module. Next: durable two-bank journal; authoritative person and relationship records, action queues and visible traversal, coarse inactive-household simulation, and a real opening-region vertical slice.

## Two-bank checkpoint recovery

HFJ1 wraps the household/campaign checkpoint in a 264-byte record (magic, monotonic generation, 252-byte payload and outer CRC32). The journal scans both banks, rejects ambiguous equal-generation records and unreadable media, writes only the older/invalid bank, and validates the exact readback before reporting success. An intact older bank survives a torn write or corruption in the other. Corrupt-only media is reported as an error, not an empty new game. Generation wrap is rejected; no heap allocation. The adapter must accurately distinguish missing files from I/O errors, flush successful writes to durable storage, and never modify the other bank. This is not yet a console filesystem implementation; a failed write that actually reached durable media may be recovered as the latest valid generation on a subsequent load. CRC32 detects accidental corruption, not deliberate manipulation. Local strict C99/UBSan: 1,084 checks passed, including all 264 truncated-write boundaries, invalid snapshots, readback corruption and unreadable-bank refusal. Dedicated prototype CI includes this suite. Next: console-specific storage adapters, actual roster and estate transactions, original-save conversion, bounded world simulation and a playable opening-region vertical slice.

## Seeded finite lifespan

HFA1 is a 24-byte portable per-person record. A seeded baseline reserve and yearly deterministic variation combine with health, danger, resilience and world-authorized fictional medicine/rare-item modifiers. The yearly burden stays positive even under exceptional care. Only a completed authorized next year for the active person advances the campaign serial, and natural death goes through the campaign death ledger exactly once. Institutional research persists. The age record is currently separate from the HFJ1 household journal: the authoritative world must keep each person's immutable seed, age and reserve, including inactive residents, and commit them alongside the campaign; reinitialization on character switching is not a legitimate gameplay operation. The medical inputs are fictional game balance tiers, not real-world medical guidance or a permission to manufacture benefits. Local strict C99/UBSan: 1,697 checks passed, including 128 seeds with ordinary favorable conditions versus sustained exceptional advantages, producing mean additional simulated years of 66 and 143, respectively. This is an illustrative balancing model, not a measured frequency of succession or a final age distribution. Actual item acquisition, yearly schedule, medical research prerequisites, roster and journal integration remain outstanding.


## Hereditary identity prototype (draft 0.14 candidate)

HFT1 is a 28-byte explicit little-endian CRC32 record for stable person ID, canonical biological parent IDs (unknown permitted), original seed and three bounded fictional attributes: resilience, recovery and curiosity. Founders vary from 30–70; descendants average known parent values with a neutral 50 prior for an unknown parent and deterministic variation of ±10, clamped to 0–100. These values are proposed play-balance parameters, not a real genetics model. Adoption and household membership are social links, not automatic biological inheritance; no genes, learned skills, health, age, or dependency are overwritten by voluntary switching. Only the authoritative roster may allocate a new ID and authorize birth, validate ancestry, prevent duplicate birth/reseed and persist the record. This standalone function cannot detect roster-wide cycles or duplicate IDs. Never regenerate on reload or succession. HFT1 is not yet embedded in HFA1/HFJ1 or applied to live gameplay.

Local standalone strict C99/UBSan: 3,279 checks, zero failures (initial no-op: 2,823 failures); 256 seed pairs, canonical parent ordering, bounded traits, round trips, every single-bit corruption and invalid input. Exact-head CI and integration are required; not a playable sequel.

Next implementation slices: (1) authoritative persistent resident table joining HFT1, HFA1 and per-person learned skills, needs, vice and household IDs; immutable IDs and roster-wide cycle checks. (2) Active and offscreen annual updates: NPC death must never decrement the 100-life ledger; persist authorized ages and trait use in an atomic journal. (3) Original save import: read-only, versioned, optional migration with explicit preview, fresh-start parity, duplicate import rejection; preserve original files. (4) Rendered terrestrial vertical slice: United Park, home, career, site survey and lab on a contiguous navigable route; earn actual supplies and research progress with no forced death or early Parkship.


## Resident identity and annual progression (draft 0.15 candidate)

HFP1 stores an 80-byte explicit record per resident, joining the existing HFT1 genetics and HFA1 age records with household ID, four learned skills, four needs and the eight-byte fictional vice state. Stable, increasing person IDs and retained deceased ancestry records permit binary search and reject duplicate IDs, forward ancestry links and missing parents. New biological births require an authorized new ID and living known parents at the same calendar year. Unknown lineage is permitted; adoptive relationships are not biological parent pointers. Ruling: monotonically increasing internal IDs make cycle checks inexpensive; a later import must remap external IDs before appending. New residents start with 80/80/80 needs and 100 health; these are prototype defaults. Caller-supplied capacity is not a final population limit. Validate at load and structural edits, not every rendered frame.

The shared yearly burden calculation now applies to inactive residents, with explicit active/NPC paths. The per-person record and campaign checkpoint change together in memory: inactive deaths do not decrement the 100-life ledger, while active natural death does, once. Pending succession pauses annual work. Learned skills and individual traits/vice are separate; the active character's current learned skills are copied into their resident record during their annual step. Existing HFA1/HFT1/HFC1 wire formats remain unchanged. Local strict C99/UBSan tests using verified upstream dependency blobs (unused successor functions removed by linker GC): 1,319 resident checks, zero failures; initial no-op 659 failures. Prior trait suite 3,279 checks, zero failures. Dedicated CI additionally links the complete successor module and reruns all previous suites. No console timing or full-game build claimed.

Remaining: a full roster/household/research/estate durable journal; valid candidate mapping and atomic selection/switch that preserves both people's skill and age records; household membership moves and death cleanup, calendar scheduling at scale; optional first-game legacy import with remapped IDs; actual navigable terrestrial region. HFP1 checksums detect accidental corruption, not authentication. The record stores vice state but does not authorize adult events, nor does it replace the independent event scheduler. Do not claim a playable sequel yet.


## Persistent character handoffs (draft 0.16 candidate)

The new control module builds a candidate from the live resident rather than a cached menu row, rejects missing/dead/ineligible residents, checks the source actor against the life ledger, and commits both personal skill records and the campaign checkpoint together in memory. Ordinary character switching consumes no lives and transfers no skills; authorized permanent succession uses the existing bounded learned-skill inheritance, without changing ages, needs, vice state, lineage, or institutional research. Explicit permanent non-aging death now has a roster-aware path: NPC death changes the resident but never spends a playable life; player death sets the pending ledger and spends exactly one. Recoverable incapacity must never enter that path. The world must supply fresh eligibility, relationship, lawful transfer percentage and travel readiness at action time; those values are not player-editable permissions. Pending succession freezes other permanent-death and yearly actions. No wire-format changes, dynamic allocation, or per-frame roster scans.

Local strict C99/UBSan using verified upstream component blobs: 87/87 control checks (initial no-op 44 failures), 1,319/1,319 resident checks and 3,279/3,279 traits checks. Exact-head dedicated CI will rerun all suites. The prior 0.15 dedicated workflow passed all ten suites; original-game Dreamcast screenshot parity is independent and still gated. This is not a playable sequel and the three-record in-memory commit is not durable disk persistence.

The world checkpoint below persists the handoff. The world commands below now reconcile selection, mortality and membership with this household. Console storage, estate transactions, multiple household schedules and optional read-only original-game legacy import remain open.


## World checkpoint

HFW1 saves one identified household and its campaign in the existing HFH1 record, followed by the full sorted registry, including deceased residents. The header contains the magic followed by three little-endian 32-bit fields for generation, household ID and resident count. The 252-byte HFH1 record and consecutive 80-byte HFP1 records follow. A final little-endian CRC32 covers all preceding bytes. A caller supplies a nonzero generation and exact-size buffer. The two-bank world journal below allocates consecutive generations.

The household owns its listed residents’ hunger, energy, social and health values. The campaign owns its ledger actor’s four learned skills, including during pending succession. Encoding copies those values into the saved resident records without changing the running state. Other needs and skills come from the registry. Loading checks both copies, ancestry, and membership before replacing any live data. Every living resident assigned to this household must appear in its list, including away members. Permanent death uses the lifespan reserve. A living resident can have zero health. Use the world commands below to remove a deceased member and reconcile social pairings in the same in-memory operation. Direct low-level control/aging calls still require caller-side household reconciliation. The deceased resident retains their identity, household history and lineage in the registry.

The caller supplies distinct, stable buffers for the wire image and roster. The decoder first validates the entire image, using the validated prefix to find parents by ID. Only then does it copy records into the destination. Scratch space stays constant as the roster grows. The 1,000-entry experiment cap bounds this format trial. At 500 and 1,000 entries the test writes and reloads 40,272 and 80,272 bytes. Host tests exercise a voluntary switch, a successor resuming survey work, the last life, an exhausted timeline, conflicting records and truncation at every byte of a three-resident snapshot. The HFJ1 journal continues to use its original fixed-size format.


### Two-bank world recovery

The world journal stores HFW1 directly in each bank. In an exclusive transaction it validates both registries, writes the next generation to the older or invalid bank, checks the exact stored length and compares the saved bytes in 128-byte chunks. Both bank formats share the same generation-selection rules. Identical copies of one generation can load. Divergent copies of one generation, unreadable storage, corrupt-only storage and generation overflow block saving. A write that reaches storage before reporting an error can appear on the next load.

The caller supplies a wire buffer that can hold the largest record encountered, 80,272 bytes for the 1,000-resident fixture, plus the live roster. The host storage fixture cuts a 512-byte write at every byte boundary and tests six cuts while growing from 500 to 1,000 residents. It also exercises shorter replacement records, stale trailing bytes and valid but incorrect readback. The console adapters must distinguish missing banks from errors, provide stable range reads, isolate each bank and durably flush successful writes. Flash sectors, card blocks, icons, peak RAM and recovery on actual console media remain unmeasured.


## Household rehearsal

A caller supplies a validated world, a cast of 32-bit person IDs in score order and a mask of assigned parts. The preview returns the subset whose living residents are present in the saved household. Empty, missing and away parts retain their positions. Opening the preview consumes no event serial and leaves the world unchanged. Attendance is one input to a rehearsal. The caller must check participation and content eligibility when it stages a performance.

The native test links the original Studio lyric-mask code and uses Concert Hall instrument slots. It exercises the lead, guitar, bass, drums and keys, then a solo and a duet with a gap between the singers’ slots. The cast remains caller-owned. HFW1 restores resident identity and attendance. Saving a score with its cast, playing it and recording a completed show are the next steps. [Sequel music handoff](../../docs/sequel/PREPRODUCTION.md#a-household-rehearsal-on-earth)

## Coherent world commands

Use `world_actions.h` when a transition touches the represented household.
`hoof_world_select` stages the source and target's current home-owned needs
before checking eligibility and applying the existing switch/succession rules.
Switching consumes no lives, transfers no learned skills, and does not change
residence or presence. A home member with zero health remains alive if their
lifespan reserve is positive, but is not eligible for selection.

`hoof_world_death` and `hoof_world_year` join mortality to the household and
campaign. Annual burden uses current household health even before a save/reload.
A permanent death removes the living entry in stable order and clears a
survivor's social peer/action to idle without reversing completed social gains.
The dead registry entry keeps identity, lineage, needs history, learned skills
and former household ID. Only the active person's permanent death spends a
playable life. The resulting pending or exhausted world can be journaled
immediately; no manual slot edits are needed.

`hoof_world_move` preserves current personal needs while changing the household
reference and this home's membership together. Entering this home requires
freshly authorized flags and wage skill; needs come from the resident, not the
caller. An away member still occupies a household slot. Other destinations are
references only, with `HOOF_NONE` meaning no assigned household. HFP1 does not
store outside employment, so re-entry needs explicit current job settings.
Moves do not transfer shared funds, food, materials, research or an estate.

`hoof_world_presence` records an authorized departure or return for a living
member of this home. It changes only the existing presence flag and campaign
event serial. Membership, employment, personal needs, resources and player
control remain intact. The last committed daily action and reciprocal social
peer are history until the next household day replaces them. Away members keep
their needs under the current scheduler; a return resumes their participation.
Studio duet and Concert Hall band availability use the same presence state.
Fresh events, strict boolean presence and actual changes are required; invalid,
unauthorized, stale, repeated and pending-succession commands do not mutate state.
The 844-check world-command suite covers departure, checkpoint reload, a day
away, return to work, ID zero, incapacitated members and event overflow. The
30-check rehearsal suite now uses public commands for both departure and return.
All 15 strict C99/UBSan suites pass 41,458 checks. HFW1 and HFH1 are unchanged.

All commands validate joins at event boundaries, stage a fixed amount of state,
and leave the world and entire roster untouched on rejection. Pending succession
blocks presence changes, moves, additional deaths and annual work; only authorized successor
selection can resume it. `hoof_world_valid` accepts generation zero before the
first save. Commands preserve generation; only a verified journal write advances
it. HFW1 still requires a positive encoded generation. All buffers must be
distinct and stable for the exclusive operation. There is no heap allocation,
roster-sized staging buffer or new wire format.

The new strict C99/UBSan suite passed 764 checks, after 365 failures against the
initial non-mutating stubs. It covers stale needs, incapacity, active/NPC death,
social cleanup, moving out/back, full households, invalid inputs, 32-bit IDs,
the complete 100-life sequence and interrupted saves after death. Existing
world-checkpoint and rehearsal journeys now use these commands. All 15 prototype
suites passed 41,283 checks locally. This is native prototype integration;
console storage, complete estates, multiple household schedules, first-game
import, persistent score/audio playback and the rendered survey route remain
separate milestones.
