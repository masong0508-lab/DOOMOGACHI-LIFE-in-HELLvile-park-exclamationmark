# BOREagotchi and Universe's Hoof: current objectives

This ledger covers **BOREagotchi TIME! in HELLVILE PARK** and **Universe's
Hoof** in this repository. The existing console targets are Game Boy
Advance, PlayStation, PlayStation 2 and Dreamcast. The native implementation
provides shared-model, image and input regression checks.

## December 9 continuation: correct gifts, household overview and VMU reads

Shared-home visits retain the selected gift recipient separately from the
canonical room address. The gift labels name that resident, and their
wishes, thanks, talk and reaction follow the same identity. The shared entry
greeting fits full-length names without repeating both names from the HUD.
No new saved or scene fields are added.

Hoof's notebook adds a read-only household overview on Left. Both residents'
needs, health, skill, usual wage and last activity are visible with the live
day and resources. Current state stays separate from home-plan previews.
The small case-file day counter is bounded, while the overview shows the
full value. Console journeys check navigation and cold-restored images.

Hoof's Dreamcast adapter reuses VMU metadata only after installing connection
callbacks. Device/epoch changes and failed operations invalidate it. The
focused two-bank save drops from 24 to 9 block reads with the same seven
writes; both bank scans and complete written-bank verification remain.
These I/O counts do not establish physical-VMU timing. The release evidence
records the separate paired emulator measurement. Existing interrupted-write
orphan blocks remain unresolved.

GBA renderer code stays unchanged in this pass. The retained Graveyard and
Sewers profiles did not justify another small boundary shortcut as a scene
FPS improvement. Steady 30 drawn FPS and the complete 120x80 minimum remain
active objectives. See the [changes, regression coverage and limits](benchmarks/boregotchi-hoof-household-2026-12-09.md).

## December 9 continuation: clearer creator and household outcomes

The original creator keeps the selected row's action and START Menu in its
main bar. Secondary shortcuts share the remaining space; handheld row help
uses the existing detail footer after a pause. The review's finish prompt
names Move in! or Save changes. Options, story locks and input behavior stay
intact.

Hoof's preview names the selected plan and shows the actual post-practice
skill and next wage. The work menu explains the remaining practices until
the next wage tier. Shared receipt drawing removes repeated wording while
preserving the preview-only notice and accurate manual-save feedback.

The GBA terminal-wall path drops an invariant window comparison while
retaining its clipping checkpoint. A paired real-ROM workflow compares
pixels, full scenes, ordinary timings and memory against the starting main;
small kernel savings do not close the 30 drawn FPS objective. See the
[changes, verification and limits](benchmarks/boregotchi-hoof-clarity-2026-12-09.md).

## December 9 continuation: presence and previews

Original-game household simulation now respects the same traveller flag as
the room renderer: absence blocks automatic household formation and shared
at-home social care, while membership and deliberate advice are preserved.

Hoof previews the selected home plan with the actual household model on a
private snapshot. Both residents' expected activities and needs, the next
day, food and funds are visible before commitment. Reading or saving a
preview cannot spend a day, award resources or change the save format.
The controller journeys exercise returning to the same choice and the
separate real confirmation across the four console ports.

The independent Dreamcast host suite is now its own CI gate, with the same
complete target, timeout and screenshot retention. The split addresses
the timed-out Core run on the previous main; it is not a gameplay FPS claim.
The 30 drawn FPS target, complete scenes, 120x80 GBA minimum and all existing
port/memory/save gates remain active. See
[validation and limits](benchmarks/boregotchi-hoof-preview-2026-12-09.md).

## December 9 continuation: work practice and first saves

Hoof adds a separate **Home Work** page after the filed relief receipt.
An employed active adult can spend six opening funds and one real household
day studying the shelter receipts. Their existing work skill rises by up
to ten, capped at 100; practice earns no wage that day. The preview shows
the actual skill and integer wage before and after. Other residents follow
their real needs and routine. Cancellation, refusal and held controls do
not spend another day, and the existing 512-byte checkpoint remains readable
by the previous cartridge, including its trained wages.

Dreamcast first saves avoid a redundant directory rename after the data
and allocation table have been committed. Every data block is still read
back and checked. Replacing an existing save retains its temporary-copy
transaction and recovery behavior. The interruption tests retain the known
allocation-before-directory orphan case; this change does not resolve all
VMU interruption or save-stall work.

The GBA upscale oracle now covers additional multicolor uniform-word and
mixed-boundary images. The associated renderer experiment was rejected
because its isolated speedup did not produce a useful full-scene gain.
A PS1 fog shortcut was also rejected after matched full-disc measurements.
The complete images, minimum 120x80 GBA view and existing port gates remain.
See [measurements, compatibility and limits](benchmarks/boregotchi-hoof-work-save-2026-12-09.md).

## December 8 continuation: pantry plans and viewport-edge residents

Hoof's Home Together now has a separate **Pantry** page. A present, capable
active adult can buy two food for twelve opening funds, spending a real day
and their featured activity on shopping. The other resident follows their
actual needs and routine. The result shows the real activities, food and
funds; cancel, failed purchases and held controls cannot spend another day.
The existing four home choices and 512-byte checkpoint remain intact.
The previous cartridge can load and resave the shopping checkpoint.
See [the pantry journey](media/hoof-pantry/README.md).

The original PS1 renderer now considers all four projected billboard corners
when deciding whether a resident tile touches the viewport. This fixes a
pitched-camera edge rejection while retaining geometry, facing, depth order
and the Normal/Near draw distances. The regression runs the production
packet path and detects the original failure; it does not claim GTE or FPS
coverage. Actual body and first-person routes remain separate gates.

GBA wall-texture misses avoid a redundant cache lookup, and outdoor risers
reuse a projected edge. Together these changes recover 56 fast-memory bytes,
with 6,208 bytes of stack reserve and effectively flat whole-scene FPS.
The complete combat replay stays unchanged. Measured kernel savings,
ordinary scene timing and memory limits are recorded separately in the
[continuation benchmark](benchmarks/boregotchi-hoof-pantry-rendering-2026-12-08.md).
The Dreamcast evidence artifact now retains the raw Hoof VMU checkpoints and
decoded state needed to recheck its cold-boot results after CI.

## December 8 continuation: controls, care and narrow drawing

The GBA creator now stays in its editor after undo/redo chords, regardless
of button-release order. Section help uses the mapped, translated prompt,
including Dreamcast START+Y. Hoof adds **Rest and eat (2 food)**: a real
recovery day for both present adults, with no participant wages and no new
save fields. Its controller, old-reader and restart checks retain the
512-byte checkpoint and existing story/music/relief credits.

The GBA narrow-rectangle path now groups adjacent endpoint words while
preserving the complete image. Longer paired Library windows improve from
24.1 to 25.7 and 22.0 to 22.7 drawn FPS. All 648 Library and 5,890 combat
frames match the previous verified build; 9,600 independent ARM rectangle
cases pass in both games. Difficult 3D FPS remains effectively flat, and
the shelf's peak frame remains over budget. The original main-stack reserve
is now 6,152 bytes against the unchanged 6,144-byte gate.

The combined Hoof cartridge passes 58 controller processes, and all 242
captured images match the isolated care build. Its 38 named windows measure
30.0–30.2 drawn FPS. PS1 card, PS2 card and Dreamcast VMU journeys now include
the recovery day and an explicit cold-boot resave of restored live state.
The associated pull request records the exact-source all-port results.
See [measurements, memory and limits](benchmarks/boregotchi-hoof-care-rendering-2026-12-08.md).

## Earlier December 8 follow-up

GBA publication now reserves time for every frame's display-register and
OAM updates. This fixes a late-publication shift discovered by the exact
image comparison. All 5,890 combat replay images match the corrected
reference, with completion inside VBlank and the 120×80 minimum preserved.
The short-wall optimization recovers eight IWRAM bytes; measured whole-scene
3D performance remains effectively flat.

The Library lobby now reuses its unchanged paragraph on GBA while preserving
the complete animated scene. Longer paired windows improve from 23.1 to 24.1
and 20.9 to 22.0 drawn FPS; peak work remains above budget. Hoof's Home
Together footer now reports manual-save success/failure and clears an older
confirmation when a new unsaved day begins. Both changes have independent
review, controller coverage and image/state regression checks. The Talk
experiments did not improve its measured scene and remain outside production.
See the [follow-up measurements and limits](benchmarks/boregotchi-hoof-followup-2026-12-08.md).

## Work carried forward on December 8, 2026

| Objective | Work in this pass | Completion standard |
| --- | --- | --- |
| Complete, coherent scenes | Keep all visible residents and props, current-camera Hoof views, stable depth order and safe sprite-cache ownership. Remove duplicate representations of a controlled shared-home resident. | Actual renderer checks, ordinary controller routes and no missing-scene shortcuts. |
| Readable lighting and consistent art | Apply uniform night/atmosphere colour instead of whole-screen stippling. Refine the selected common demons while preserving their states and grounding. | Generated assets match their source; terrain, transparency and sprite checks retain their independent pixel and memory guards. |
| Creation screens and story progression | Keep the resident review page and navigation shortcuts. Gate new manual residents/household members on Chapter 1, Welcome Home; preserve editing, play-as and existing saves. | Exercise every entry point, final confirmation, cancellation, legacy-story catch-up and save/restart. |
| Neighbours' autonomous households | Let established adult neighbours form a shared home after a real encounter, with encouragement or a saved request to wait. Keep gifts and visits associated with the correct residents. | No daily rerolls from reopening or reloading; no duplicate actors; membership survives supported save imports. |
| Hoof household content | Home Together offers supper, the usual routine, food-backed recovery or cancellation after the relief order. Pantry adds a paid shopping day; Home Work adds a paid practice day using the adult's existing study activity and work skill. The kitchen return and both residents' activities persist through the existing checkpoint. Keep manual-save feedback visible and accurate. | Controller and cold-boot checks on each console; reading or cancelling cannot spend a day or repeat a reward, opening funds must cover a purchase or practice, later wages must use the saved skill, and an older save notice cannot imply a new day was saved. |
| Rendering performance | Measure GBA lighting, movement, 3D, Library and Talk separately. Keep the complete scene and the 120x80 minimum 3D image. | Report actual work, drawn FPS, peak frames and exact-image checks; a faster helper alone does not establish a whole-scene FPS gain. |
| Cross-port delivery | Build both games for all four existing consoles, retain source IDs and artifact hashes, and publish reviewed changes to main. | Verify the exact proposed source; a result from an older main commit is not a result for the new branch. |

The play-facing details are in [Household play](HOUSEHOLD_PLAY.md),
[Creator](CREATOR.md), [Sprite rendering](SPRITE_RENDERING.md) and
[Hoof's field-study guide](../sequel/slice/README.md).

## Platform gates

| Target | Required checks for this work |
| --- | --- |
| Shared/native | Unit tests, scripted scenes at 240x160 and 320x240, journey budgets, sanitizers, generated-file freshness and the 500-resident save-import cases. |
| GBA | Both cartridges, unchanged ROM/RAM/stack guards, full-scene sprite and terrain checks, actual ARM pixel/ABI guards, ordinary movement, creator controls and Hoof controller/save/recovery journeys. |
| PlayStation | Full original disc and overlays, the 72 KiB stack-reserve gate, sprite continuity, creator controls, and Hoof controller/card/restart journeys. |
| PlayStation 2 | Original and Hoof EE builds, compact disc packaging, visible original-game controller response, Hoof field/save/restart, and the Home Together controller/card journey. |
| Dreamcast | Both self-booting discs, KallistiOS/host checks, original-game creator/family coverage, and Hoof controller/VMU/restart journeys. |

The earlier December 8 integration review is [PR 21](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/pull/21).
Its CI, Dreamcast, PS2 and Hoof checks report their own exact source commits
and artifacts. Passing one console does not close another console's gate.

## Objectives that remain active

- **Steady 30 drawn FPS throughout.** Keep measuring combat, the cathedral,
  Graveyard, Sugar Rush Sewers, busy homes, creator, Talk, Studio and Concert
  windows. Preserve the complete image and the 120x80 floor while improving
  it. The [earlier full-scene benchmark](benchmarks/gba-full-scene-2026-12-08.md)
  and [latest continuation](benchmarks/boregotchi-hoof-work-save-2026-12-09.md)
  identify their exact builds and routes; measurements from different
  windows or profiling modes are not interchangeable.
- **Full controller playthroughs and real hardware.** Finite emulator routes
  cover specific behavior; they do not establish every campaign route,
  every festival outcome or physical-console timing, audio and storage.
- **Save and loading latency.** Retain the existing recovery and foreign-save
  protections while addressing long saves, scene transitions and the
  outstanding Dreamcast VMU interruption cases.
- **Household depth and clearer interfaces.** Continue the existing family,
  creator, relationship and pet-family roadmap. The new chance-formed shared
  home is a two-neighbour household; it does not complete the larger
  household-editor design. Keep plain instructions and controller-correct
  prompts, with all text fitting its available space. Hoof's bounded pantry
  and work-practice choices do not complete the larger M1 careers, shops,
  pets and interiors milestone.
- **Story, music and translation.** Preserve the existing story and songs,
  continue the Studio/Concert usability and performance work, extend Hoof
  beyond the opening field study, and track the established translation
  backlog. Hoof's currently authored text is English only. This pass does
  not finish those larger content goals.

Detailed earlier work remains in [ROADMAP](../ROADMAP.md),
[Status](STATUS.md), [family/free-will roadmap](../FAMILY_FREEWILL_ROADMAP.md)
and the [held-work roadmap](design/HELD_OFF_ROADMAP.md). Older measurements
there are historical; use their dated evidence rather than treating them
as current results.
