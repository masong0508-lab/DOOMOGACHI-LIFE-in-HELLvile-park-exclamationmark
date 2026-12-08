# BOREagotchi and Universe's Hoof: current objectives

This ledger covers **BOREagotchi TIME! in HELLVILE PARK** and **Universe's
Hoof** in this repository. The existing console targets are Game Boy
Advance, PlayStation, PlayStation 2 and Dreamcast. The native implementation
provides shared-model, image and input regression checks.

## Work carried forward on December 8, 2026

| Objective | Work in this pass | Completion standard |
| --- | --- | --- |
| Complete, coherent scenes | Keep all visible residents and props, current-camera Hoof views, stable depth order and safe sprite-cache ownership. Remove duplicate representations of a controlled shared-home resident. | Actual renderer checks, ordinary controller routes and no missing-scene shortcuts. |
| Readable lighting and consistent art | Apply uniform night/atmosphere colour instead of whole-screen stippling. Refine the selected common demons while preserving their states and grounding. | Generated assets match their source; terrain, transparency and sprite checks retain their independent pixel and memory guards. |
| Creation screens and story progression | Keep the resident review page and navigation shortcuts. Gate new manual residents/household members on Chapter 1, Welcome Home; preserve editing, play-as and existing saves. | Exercise every entry point, final confirmation, cancellation, legacy-story catch-up and save/restart. |
| Neighbours' autonomous households | Let established adult neighbours form a shared home after a real encounter, with encouragement or a saved request to wait. Keep gifts and visits associated with the correct residents. | No daily rerolls from reopening or reloading; no duplicate actors; membership survives supported save imports. |
| Hoof household content | Home Together offers supper, the usual routine or cancellation after the relief order. The kitchen return and both residents' activities persist through the existing checkpoint. | Controller and cold-boot checks on each console; reading or cancelling cannot spend a day or repeat a reward. |
| Rendering performance | Measure the cost of uniform GBA tile lighting and ordinary movement separately. Keep the complete scene and the 120x80 minimum 3D image. | Report actual work and drawn FPS; a faster helper alone does not establish a whole-scene FPS gain. |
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

The December 8 integration review is [PR 21](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/pull/21).
Its CI, Dreamcast, PS2 and Hoof checks report their own exact source commits
and artifacts. Passing one console does not close another console's gate.

## Objectives that remain active

- **Steady 30 drawn FPS throughout.** Keep measuring combat, the cathedral,
  Graveyard, Sugar Rush Sewers, busy homes, creator, Talk, Studio and Concert
  windows. The previous verified cathedral result was about 21.6 FPS in first
  person and 22.3 FPS in third person. Preserve the complete image and the
  120x80 floor while improving it. See the
  [full-scene benchmark](benchmarks/gba-full-scene-2026-12-08.md).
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
  prompts, with all text fitting its available space.
- **Story, music and translation.** Preserve the existing story and songs,
  continue the Studio/Concert usability and performance work, extend Hoof
  beyond the opening field study, and track the established translation
  backlog. This pass does not finish those larger content goals.

Detailed earlier work remains in [ROADMAP](../ROADMAP.md),
[Status](STATUS.md), [family/free-will roadmap](../FAMILY_FREEWILL_ROADMAP.md)
and the [held-work roadmap](design/HELD_OFF_ROADMAP.md). Older measurements
there are historical; use their dated evidence rather than treating them
as current results.
