# BOREagotchi and Universe's Hoof: objectives

This ledger covers **BOREagotchi TIME! in HELLVILE PARK** and **Universe's
Hoof** in this repository. Both games target Game Boy Advance, PlayStation,
PlayStation 2 and Dreamcast. Native checks exercise their shared models,
images, input and save formats.

## December 11, 2026: rendering continuity and console recovery

The [integrated CI on a2983c3](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48865168086) passed GBA and Dreamcast host tests, including all 300,884 GBA range comparisons. Native results were 2,094 passed and one failed: an older dashboard fixture still expected an accepted trip to accrue neglect. The PS1 collector passed 521 checks, but the full disc had 73,328 B below the stack top, still 400 B under the 73,728 B gate.

| Area | Follow-up | Verification |
| --- | --- | --- |
| PS1 resident memory | Let the previously reviewed synchronous island road, patch, walker and glint callbacks live in their island overlay. Keep the remaining held callbacks, memory gate and content. | Full disc ledger, relocation checks and island journey. |
| GBA animated materials | Resolve the VRAM, EWRAM and lazy texture sources at the same current view time. | Animated combat maps, cache transitions, replay and pixel checks. |
| GBA billboard clipping | Read a packed checkpoint's depth and window in one aligned word rather than separate loads. Preserve far-to-near retirement, equal-depth order and empty-ray behavior. | 360,000 extracted host C parity samples passed under UBSan; integrated ARM timing and pixels still required. |
| Creator | Keep empty filter previews on the original choice, reuse the existing catalog index for captions and clamp the scroll to its final page. | Search, empty filter, clear, confirm, cancel and undo history. |
| Household | Strongly bonded mixed town/created households can enjoy friendly social events; do not invent relationship edges for compact IDs. | Actual mood, relationship count, travel/care rules and existing story gates. |
| Household screen tests | Seed neglect at home before dispatch, and verify its preservation while away. | Refused at-home interaction and unchanged care/neglect counters. |

The six heavy GBA windows on a2983c3 remain 20.3–22.3 drawn FPS; do not confuse the roughly 30 Hz logic rate with drawn frames. No new FPS gain, final PS1 reserve or all-console pass is claimed for this follow-up before exact-source CI.

## December 11, 2026: follow-up validation and repair

The next integrated build (`f6eea624`, [CI](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48856871179)) passed GBA and Dreamcast host checks. Its PS1 collector passed 521 checks across 311 frames; the full game disc linked but had 73,200 B below the stack top, 528 B short of the 73,728 B plan gate. Native unit results were 2,092 passed and one failed (the species test selected the wrong kind of picker).

| Area | Follow-up |
| --- | --- |
| PS1 RAM | Allow workshop-only weld helpers to join their checked scene overlay; all resident/cross-group reachability remains guarded. The 72 KiB plan gate is unchanged. |
| Species picker | Drive the actual graphical grid in the regression, including full draft restoration and cancellation. |
| GBA range checks | Conservative whole-unit integer bounds, exact wide fallback near the edge; a dedicated GBA-mode sanitizer fixture compares over 300,000 cases with exact squares. |
| Household care | Do not add at-home neglect or decay bond for a dispatched helping-trip member; normal care resumes at home. |
| Creator unlocks | Refresh retained lock badges, the filtered catalog and its preview when unlock progress changes. |

The GBA heavy-window baseline on `f6eea624` was 21.2/20.3 FPS (Graveyard first/third), 21.8/20.7 (Sewers) and 22.3/22.3 (Cathedral); main stack capacity was 6,304 B. No newly measured FPS or PS1 reserve recovery is claimed until the follow-up source completes CI.

## December 11, 2026: remaining priorities

On `a4b8568c`, the native suite, sanitizer/cross-compile checks,
GBA ROM and mGBA suite, PS2 EE workflow and Dreamcast host/console
workflows succeeded. The PS1 isolated collector test did not link:
its actor-slot-limit fixture needed updating for the new shared
collector bound. The follow-up restores that fixture and adds sparse
dormant/awakened actor checks; the final disc still requires its own CI.

GBA ordinary-window drawn FPS from that exact source's CI:

| Scene | First person | Third person |
| --- | ---: | ---: |
| Graveyard | 21.2 | 20.3 |
| Sugar Rush Sewers | 21.8 | 20.9 |
| Bone Cathedral | 22.3 | 22.3 |

Roster scrolling and page navigation each reached 30.0 FPS;
reverse scrolling measured 29.3. These figures are not measurements
of the later changes below. See [GBA CI job](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48841856422/job/150212893382).

| Area | Source change | Verification focus |
| --- | --- | --- |
| PS1 collector | Model the live actor high-water bound in the fixture. | Sparse actor slots, dormant-to-awake visibility, stable order and legacy transcript. |
| Combat | Bound read-only targeting scans, skip out-of-reach melee roots, use bounded 32-bit target-size arithmetic. | Existing weapon journeys, stable target selection and exact distance boundaries. |
| GBA billboard setup | Resolve a common map cell for shadow placement and lighting once. | Existing pixel/quality gates, animated doors and lifts, fullbright effects, measured complete-scene timing. |
| Household | Clear stale disaster warnings on member departure and omit travelling residents from random local warnings. | Pool ID reuse, story danger and ordinary trips. |
| Household social events | Close present housemates can spend friendly time together instead of arguing, with mood and actual town relationship/social gains. | Free will, weak and strong bonds, compact pool members and real relationships. |
| Creator | Returning to the original species or cancelling restores the committed customized species traits. Back takes precedence in list and swatch pickers. | Complete draft bytes and undo history through real controller input. |

No new save fields, resolution cuts or removed combat content. The
follow-up source requires its own native and all-console CI, memory
gates, and matched combat timing before any speed claim.

## December 10, 2026

| Area | Player-facing change | Checks |
| --- | --- | --- |
| Life-sim clock | Preserve partial in-game minutes and fractional resident scheduling credit when changing Day length or Sim speed. No save layout change. | Regression for both directions and all twenty settings; exact-source console verification required. |
| Family menus | Back dismisses optional choices, including free will, without committing the highlighted action. Household and memorial lists support page jumps. | Held and simultaneous buttons, queued mandatory dialog, active trip and selection bounds. |
| Adopt a pet | After Welcome Home, preview the six species before naming a companion. | Cancel, choose and save each species, retain old identities. |
| Companion care | Age appears next to the name. The menu shows food and bond levels plus the Uplift threshold. Group play grants the pet its play benefit once. | Both screen sizes, maximum name, hunger, mood and bond changes. |
| Shared meals | Show diners and stock before spending any food. | Inventory counts and too few servings. |
| Autonomous help | Another capable adult can care for the initially selected helper when that person needs attention. | Two adults can both receive care without extra random draws. |
| Free will | See the current setting and confirm before disabling it would end a helping trip. | Back, default No and deliberate recall. |
| Story time | Add eight new tales, bringing the total to sixteen across two audiences. | One-page fit and rotation without repeats. |
| Spanish | Translate creation, adoption, pet care, family activities, remembrance and the sixteen stories. | Formatted values, controller icons, live adoption, menu and story captures. |
| Hoof Market Kitchen | Order one bowl, share two or stock shelves for food. The shelter covers two bowls if the pantry is empty and funds are below nine. | Both actors, exact funds and food, exhausted households, previews, saves and cancellation. |
| Hoof Park Lab | Catalog samples, map trails or lead a census. Each resident advances individually, with the next job available at skill 40 and 80. | All skill values, upper bounds, eligibility, pay and household routines. |
| Hoof career notebook | The household page shows each employed resident's Park Lab rank after the relief receipt is filed. | Rank thresholds, unemployed residents, and a GBA controller journey from earned practice through a paid survey and a cold restart. |
| Hoof navigation | Switch pages at the market and lab after filing relief. The first page at each destination is unchanged. | Controller mappings, held input, location checks and 512-byte checkpoint reloads. |
| Dreamcast storage | Retry a matching save to recover intact, exclusively owned chains stranded by a power cut on a standard VMU. The original game also checks ownership before replacement and deletion. | Interruption and stale metadata tests, card removal, foreign files and interrupted recovery. |
| GBA renderer | Use one frame-local column record, skip redundant indoor window copies and reuse walker registers. See the [paired measurements](benchmarks/companions-dec10.md). | Compare both full cartridges on unchanged routes and deterministic replays. Retain the 120x80 minimum and 6 KiB stack gate. |

See [Household play](HOUSEHOLD_PLAY.md), [Hoof's field guide](../sequel/slice/README.md)
and [Dreamcast saves](../dc/README.md) for controls and limits.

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
| Concert charts | Ask before removing a single song from Hit Parade. | Confirmation and cancellation through the real scene. |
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
the GBA 3D view painted at 240x160 (never enlarged), old-save handling, story locks and all existing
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
  while reducing stalls. Dreamcast recovery intentionally leaves damaged,
  shared and unidentified allocations alone.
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
