# BOREagotchi and Universe's Hoof: objectives

This ledger covers **BOREagotchi TIME! in HELLVILE PARK** and **Universe's
Hoof** in this repository. Both games target Game Boy Advance, PlayStation,
PlayStation 2 and Dreamcast. Native checks exercise their shared models,
images, input and save formats.

## December 9, 2026: broad gameplay and interface pass

| Area | Implemented outcome | Verification focus |
| --- | --- | --- |
| Original household care | Care respects travellers, the controlled avatar and actual availability. Quick care selects a need it can help and identifies food, medicine or rest still needed. | Needs, presence, availability and unchanged resident IDs. |
| Household dashboard | Member rows describe availability and needs; the report gives the next useful action. | Full-length names, narrow screens and mapped controls. |
| Helping trips | Choose an eligible helper through a paged menu, confirm departure, or recall the current helper without a reward. | Fresh age, home, story and free-will checks; default-No confirmation, held buttons, save/reload and cancellation. |
| Household consistency | Moving into the player's family clears a conflicting neighbour household while retaining the relationship. | Normalization, old saves and 500-resident imports. |
| Studio song protection | Inspire asks before replacing edits; deleting an open page leaves its working song unsaved; saving preserves the page's Favorite choice. | Actual menu actions, song bytes and book state. |
| Studio exit flow | The unsaved-song dialog can open the current or first available book page for an explicit save. | Keep writing, save, cancel and leave paths. |
| Studio undo | Losing Concert-owned scratch cannot partially restore a whole-song undo or its joined arrangement. Newer valid small edits remain undoable. | Scratch reclamation and complete song/arrangement comparisons. |
| Studio controls | Tab navigation describes the real controller chord; Play has a button-help card; GBA chord-set and take-undo controls accept synthesized X/Y inputs. | GBA input plus PlayStation/Dreamcast labels; no unavailable-pad hints. |
| Concert charts | Removing the selected book song correctly refreshes chart state. | Selection and removal through the real scene. |
| Spanish interfaces | Family care, helping trips, the shared-home greeting and Studio save/help flows use the existing Spanish language. Text is translated before formatting or animated dialog layout. | Actual localized scenes, full-length names, narrow screens and mapped buttons. |
| Studio work budget | Expert reuses unchanged note/page statistics in an aligned 48-byte slice of existing scratch. Edits, load, undo, redo and ownership changes invalidate it. | Matched ARM cold/steady/edit routes, maximum choir, full images and scratch return. |
| Hoof market | Visit a physical provisions market and choose a normal or bulk pantry basket. | Opening funds, capacity, both activities, preview/cancel and saved receipt. |
| Hoof work | The completed Park Lab offers an explicit paid shift. | Employment, needs, earned wages and return from the destination. |
| Hoof learning | Learn work skills from a more experienced housemate, capped by the tutor's current skill. | Present adults, cost, skill limits and saved wages. |
| Hoof personal recovery | Spend a meal on one resident while the other follows their ordinary needs-first routine. | Actual food, health, energy and both activities. |
| Hoof shared outing | Spend a day at the park together, with reciprocal activity records. | Presence, needs, cancellation and one-day commitment. |
| Hoof navigation | Extra home plans sit behind More; existing Together, Pantry and Work choices retain their order. Market and lab actions open at their destinations. | Mapped controls, stale confirmations, held input, cold resaves and independent receipts. |
| Dreamcast saves | Detect media changes around every block operation and reject stale metadata or success. Deferred settings stay bound to their original card. | Discovery, lock and I/O replacement, reused Maple pointers and unchanged replacement-card bytes. |
| Dreamcast startup | Removing the only VMU during scanning cannot dereference a missing device or combine two cards' summaries. | Every mount-read removal position, reconnection and sanitizers. |
| PlayStation memory | Studio-only song-extension helpers can share its overlay; cross-group code and mutable state remain resident. | Full-disc measurements, relocation/callback rules and the unchanged 72 KiB stack-reserve gate. |

The paired PS1 placement experiment recovered **4,384 resident bytes** with
the same 135,168-byte shared overlay slot. That comparison isolates placement
on the preceding source; the integrated game's final ledger also includes
all gameplay changes. It is not an FPS measurement.

Player instructions are in [Household play](HOUSEHOLD_PLAY.md),
[Studio](STUDIO.md), [Creator](CREATOR.md) and
[Hoof's field-study guide](../sequel/slice/README.md). The new Hoof activities
reuse the existing 512-byte journal and existing action IDs.

The [controlled measurements and limits](benchmarks/boregotchi-hoof-broad-2026-12-09.md)
record the Expert screen's 20-to-30 drawn-FPS improvement, complete-image
parity, PS1 placement comparison and VMU regression evidence.

## Required gates

| Target | Required evidence |
| --- | --- |
| Shared/native | Unit tests, actual scenes at 240x160 and 320x240, journey budgets, ASan/UBSan, generated-file freshness and 500-resident save imports. |
| GBA | Both cartridges, unchanged ROM/RAM/stack guards, full-scene sprite and terrain checks, ARM pixel/ABI guards, ordinary movement, creator/Studio controls and Hoof controller/save/recovery journeys. |
| PlayStation | Complete original disc and overlays, 72 KiB stack reserve, sprite continuity, creator controls and Hoof controller/card/restart journeys. |
| PlayStation 2 | Both EE builds and compact discs, visible original-game controller response, Hoof field/save/restart and household controller/card journeys. |
| Dreamcast | Both self-booting discs, KallistiOS/host checks, original creator/family/storage coverage and Hoof controller/VMU/restart journeys. |
| Delivery | Exact tested source on main, both games on all four consoles, source IDs, artifact hashes and a complete package. |

Uninstrumented timing and instrumented diagnostics are separate evidence.
A faster helper does not establish a faster whole scene. Complete images,
the minimum 120x80 GBA 3D view, old-save handling, story locks and all existing
memory gates remain requirements.

## Objectives still active

- **Steady 30 drawn FPS throughout.** Combat, cathedral, Graveyard, Sugar Rush
  Sewers, busy homes, creator, Talk, Studio and Concert need their own measured
  windows. Heavy 3D scenes still miss the target; preserve their full content
  and resolution while improving them.
- **Long playthroughs and physical consoles.** Finite emulator journeys do not
  establish every campaign or festival route, nor hardware timing, audio or
  storage behavior.
- **Save and loading latency.** Preserve recovery and foreign-save protection
  while reducing stalls. Dreamcast's interrupted-write orphan-allocation case
  remains open; media-replacement guards do not solve it.
- **Deeper households.** Continue the family, relationship, creator and pet
  roadmaps. Two-neighbour shared homes and bounded helping trips do not
  complete the larger household editor or every autonomous event.
- **Hoof beyond the opening field study.** The new market, work and home plans
  are playable bounded activities. Full careers, shops, pets, interiors and
  subsequent authored chapters remain larger milestones.
- **Story, music and translation.** Preserve existing stories and songs while
  improving Studio/Concert and extending authored content. Continue the
  established translation backlog. Hoof's authored text is currently English.

## Earlier verified work and measurements

These dated records do not substitute for the next candidate's results.

| Record | Main subject |
| --- | --- |
| [December 9 households](benchmarks/boregotchi-hoof-household-2026-12-09.md) | Correct gift recipient, household notebook and cached Hoof VMU reads. |
| [December 9 clarity](benchmarks/boregotchi-hoof-clarity-2026-12-09.md) | Creator prompts, skill/wage previews and terminal-wall measurement. |
| [December 9 previews](benchmarks/boregotchi-hoof-preview-2026-12-09.md) | Presence-aware homes, private previews and independent Dreamcast host gate. |
| [December 9 work/save](benchmarks/boregotchi-hoof-work-save-2026-12-09.md) | Saved work practice, first-save writes and rejected renderer experiments. |
| [December 8 pantry/rendering](benchmarks/boregotchi-hoof-pantry-rendering-2026-12-08.md) | Shopping, viewport-edge residents and GBA memory. |
| [December 8 care/rendering](benchmarks/boregotchi-hoof-care-rendering-2026-12-08.md) | Creator undo chords, shared recovery and Library rectangle timing. |
| [December 8 follow-up](benchmarks/boregotchi-hoof-followup-2026-12-08.md) | VBlank publication, Library paragraphs and manual-save feedback. |
| [December 8 full-scene benchmark](benchmarks/gba-full-scene-2026-12-08.md) | Full-scene baseline, timing and image constraints. |

Earlier plans remain in [ROADMAP](../ROADMAP.md), [Status](STATUS.md),
[family/free-will roadmap](../FAMILY_FREEWILL_ROADMAP.md) and the
[held-work roadmap](design/HELD_OFF_ROADMAP.md).
