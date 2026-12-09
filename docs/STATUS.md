# Status: playable builds and remaining work

## December 9, 2026: household presence and home-plan previews

Travelling residents no longer count as present for an automatic shared-home
encounter or the hourly together-at-home social benefit. Existing household
membership and deliberate advice remain available, and ordinary behavior
resumes after the travellers return.

Hoof's Home Together, Pantry and Work menus now offer **SELECT: Preview**
(**Y** on Dreamcast). The preview uses the actual selected day plan and each
resident's current needs. It shows their expected activities and needs,
plus the resulting food and funds. A, B or the preview button returns to
the same choice; confirming afterward is a separate press. START saves the
current live day. Refused plans and cancellation have their own preview.
No new checkpoint fields or random rerolls are introduced.

The complete Dreamcast host target now runs in an independent CI job. This
addresses the previous main Core job's timeout without dropping checks or
raising either job's 30-minute limit. Native verification and the exact-source
console gates are recorded separately in the
[continuation validation](benchmarks/boregotchi-hoof-preview-2026-12-09.md).

## December 9, 2026: work practice and first-save overhead

Hoof's new Home Work page lets the employed active adult study the shelter
receipts for six opening funds and one real day. It raises their existing
work skill by up to ten without paying them a wage that day. The preview
shows the actual wage: Riley's initial 20-to-30 skill change keeps a wage
of nine, while Jules's 30-to-40 change raises it to ten. Other household
members still follow their needs and routine. The earned controller route
checks the later paid workday, manual saving, cold boots and the previous
cartridge's ability to preserve and use the trained skill in the unchanged
512-byte checkpoint.

Dreamcast first saves remove one redundant directory-block write while
retaining complete read-back verification. Existing-save replacement keeps
its temporary-copy transaction. New write-cut, corrupted-readback and
card-pull cases check that a first save is absent or complete and that
unrelated files remain intact. The existing allocation-table orphan case
and long save stalls remain tracked.

The GBA upscale regression now exercises additional uniform-word colors
and mixed boundaries. Its proposed fast path was rejected after ordinary
scene work stayed effectively flat and a peak frame worsened. A PS1 fog
shortcut likewise showed no useful full-scene gain and was left out.
[Measurements and validation scope](benchmarks/boregotchi-hoof-work-save-2026-12-09.md)
separate component evidence from the final combined four-port CI gate.
The [objective ledger](PORT_OBJECTIVES.md) retains steady 30 drawn FPS,
complete campaigns, hardware, loading/storage, household depth, music and
translation as active work.

## December 8, 2026: pantry choices and PS1 viewport-edge visibility

After the relief receipt, Hoof's Home Together has a separate Pantry page:
buy two food for twelve opening funds, or cancel. The active adult spends
the day shopping, while the housemate follows their actual needs and work.
The result reports both activities and the resulting food/funds, and keeps
manual-save feedback accurate. The earlier cartridge can load and resave
this existing Shop activity in the unchanged 512-byte checkpoint.
[Pantry captures and local verification](media/hoof-pantry/README.md)

The original PS1 renderer uses all four projected corners for a billboard's
viewport bounds. A pitched resident remains visible when only the lower
edge reaches the screen. Production-path host coverage passes 20,468 cases;
the same fixture catches 436 falsely rejected tiles with the old renderer.
Separate full-disc body and first-person routes preserve the existing
scene, directions, body identities and Normal/Near ranges. This is a
visibility correction, without a claimed whole-scene FPS improvement.

GBA wall-texture misses avoid a redundant helper and outdoor risers reuse
their projected edge, recovering 56 fast-memory bytes with 6,208 bytes of
stack reserve. Whole-scene FPS remains effectively flat. Exact full-frame
and ARM regression coverage is retained. Kernel timing, scene timing and memory are kept
separate in the [new benchmark](benchmarks/boregotchi-hoof-pantry-rendering-2026-12-08.md).
All four console workflows remain required on the proposed source; their
results belong to the associated integration pull request. Dreamcast Hoof
artifacts now retain raw VMU checkpoints and their decoded state as well as
screenshots. The [objective ledger](PORT_OBJECTIVES.md) keeps the steady
30 FPS, complete campaigns, hardware, storage, household, music and
translation work active.

## December 8, 2026: creator chords, household recovery and Library drawing

The GBA creator consumes handled undo/redo chords so either release order
keeps the current editor row and draft. The independent SELECT turntable,
section navigation, review and cancellation paths remain usable. Its
section tip uses the correct translated controller prompt, including
Dreamcast START+Y.

Hoof adds **Rest and eat (2 food)** after the relief receipt: both present
adults spend a real day recovering instead of working. It records existing
REST history and needs in the unchanged 512-byte checkpoint. A previous
cartridge can read and resave the care day. The result shows Full / Health /
Rest and accurate manual-save feedback. [Care screenshots](media/hoof-home-care/README.md)

An exact GBA narrow-rectangle optimization improves the two long Library
windows from 24.1 to 25.7 and 22.0 to 22.7 drawn FPS. All 9,600 independent
ARM cases pass in both games; 648 Library and 5,890 combat replay frames
remain identical with publication inside VBlank. Difficult 3D FPS stays
effectively flat and the shelf peak remains over budget. The original's
main-stack reserve is 6,152 bytes, above the unchanged 6,144-byte minimum.

Local combined validation passes 2,005 native tests, 258 scripts and 24
journeys. Hoof passes 58 GBA controller processes, 38 named timing windows
at 30.0–30.2 drawn FPS and 242 unchanged captures. PS1/PS2/Dreamcast care
journeys verify physical saved state and cold-boot live resaves in the
source-specific console workflows. The [continuation benchmark](benchmarks/boregotchi-hoof-care-rendering-2026-12-08.md)
separates local results, console integration gates and remaining limits;
the [objective ledger](PORT_OBJECTIVES.md) keeps all larger goals active.

## December 8, 2026: display timing, Library and save feedback

A GBA VBlank timing fix prevents an otherwise correct image from shifting
when an interrupt leaves frame publication too late. All 5,890 combat replay
frames match the corrected reference, with publication markers in VBlank.
The wall kernel also reuses exact magnified samples on spans of four to seven
rows, passing 8,192 independent ARM cases. It recovers eight IWRAM bytes;
the original's main-stack reserve is 6,184 bytes against the unchanged
6,144-byte minimum. Whole-scene 3D performance remains effectively flat.

The original game's GBA Library lobby retains its unchanged paragraph while
the books, Quillby, dust, glint and progress bar remain animated. Two longer
paired windows improve from 23.1 to 24.1 and 20.9 to 22.0 drawn FPS. Peak
work stays above budget, and the steady 30 FPS goal remains open.
The complete-image checks pass: 648 GBA frames against the publication-corrected reference
and 13,440 native cache-on/off comparisons across both resolutions, all
fonts and the two currently ready languages. PS1, PS2 and Dreamcast keep
their existing Library drawing path.

Hoof's Home Together screen now shows the result of pressing START to save.
Confirming a new day clears the previous save confirmation. The real
controller/journal regression passes 1,428 checks, including failure paths,
held buttons and unchanged card bytes. The checkpoint remains 512 bytes.
[Saved-plan and unsaved-day screenshots](media/hoof-home-save/README.md)

The full local native run passes 2,001 tests, 256 scripted runs and 24
controller journeys, normally and under ASan/UBSan. Hoof's Dreamcast host-adapter target passes all 13
fresh-process routes with zero dropped primitives in its reported frames;
PS2 host presentation and memory-card checks pass. Console builds and
emulator routes use their own source-specific integration workflow results.
The [follow-up benchmark](benchmarks/boregotchi-hoof-followup-2026-12-08.md)
also records the rejected Talk experiments. The broader work remains in
the [objective ledger](PORT_OBJECTIVES.md).

## December 8, 2026: lighting, creation and shared homes

This continuation covers the original **BOREagotchi TIME! in HELLVILE PARK**
and **Universe's Hoof**, across GBA, PlayStation, PlayStation 2 and Dreamcast.
The [current objective ledger](PORT_OBJECTIVES.md) keeps the remaining
performance, content, household and port work together.

The original now uses uniform night and atmosphere colours, with refreshed
common-demon proportions. Manual creation becomes available after Chapter 1,
Welcome Home; the creator review page and shortcuts clarify the final choice.
Established neighbours can decide to share a home after meeting, and the
player can encourage them or ask them to wait. Both residents' gifts and home
visits remain associated with their original recipients. The integration
also fixes duplicate controlled residents in a shared room, refuses a gift
before consuming it when the room is full, and keeps shared pairs together
when importing an oversized family graph into a 500-resident build.

Hoof's **Home Together** conversation follows the relief order. Supper and
the usual routine each spend one household day; cancelling spends nothing.
The result updates both residents and the household's resources. **Press START
to save** the day to the existing checkpoint. See the
[household play guide](HOUSEHOLD_PLAY.md) for the rules and controls.

Local shared-code validation passes **1,998 tests**, **256 scripted runs**
and **24 controller journeys** at both native screen sizes, including a repeat
under ASan/UBSan. Generated assets are current. A further **52 focused
500-resident checks** pass under ASan/UBSan at `-O1`, covering shared homes,
resident selection and save migration. The exact final GBA
cartridges pass boot, creator, home and save checks; Hoof passes its
full **54-process** controller/save journey. Both unchanged cartridge memory
gates pass. The benchmark report distinguishes the earlier full-suite run
from the final affected checks and records both cartridge hashes.

The initial PS1 disc linked but missed its 73,728-byte stack-reserve gate.
Moving one synchronous island drawing callback and its private helpers into
the existing island overlay recovers **3,136 resident bytes**. The local
linked reserve rises from **72,096 to 75,232 bytes**, without enlarging the
overlay slot, changing drawing code or removing content. All 37 PS1 build-tool
tests and complete-disc checks pass locally. The console workflow adds the
existing island movement/menu journey to exercise this placement in an
emulator. [Memory comparison and validation scope](benchmarks/ps1-island-residency-2026-12-08.md)

The GBA uniform tile path uses **8.25–11.03% fewer cycles** for the four
eligible lighting combinations, with **1,008 identical complete replay
frames**. Ordinary movement work is effectively unchanged: +0.000913% pooled
CPU cycles, with two extra vblanks across the measured route. This is a
kernel improvement, not evidence of a whole-scene FPS gain. Cathedral remains
about **21.6/22.3 drawn FPS** in the recorded first/third-person windows;
steady 30 FPS throughout is still open. Image size, visible actors, geometry
and camera behavior are preserved. [Measurements and limits](benchmarks/gba-uniform-tile-2026-12-08.md)

The all-port integration is [PR 21](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/pull/21).
Its **CI, Dreamcast, PS2 and Hoof** workflow results identify their exact source
and artifacts. PS2 now also exercises Home Together through actual controller
input and memory-card files, including cancellation, held confirmation,
routine equivalence and a cold-boot resave. A controller script being present
is not itself proof that its console run passed; use those source-specific
checks for the port results. Finite emulator routes do not finish physical
hardware testing, full campaigns, the broader household editor or translations.

## December 6, 2026

This status covers BOREagotchi TIME! and Universe’s Hoof, with separate
builds and evidence for their console ports. The November snapshot below is historical; its Dreamcast
"draws nothing" and early performance statements do not describe the current
ports.

The original game's latest content pass preserves Hattie's ghost at the
festival and stages the Empty Parade consistently from the Mayor's speech
through the credits. The full parade, secret-ending priority, saved
lost-soul state and populated free visits are covered by native scene tests.
The follow-up optimization pass rebuilds both games for all four consoles.
In matched default GBA builds, Chapter 4's park improves from 23.7 to 27.5
drawn FPS, with mean work falling from 36.3 to 33.8 ms and maximum work from
47.5 to 37.7 ms. Logic remains approximately 30 ticks/s. Hoof's isolated
ground optimization saves 0.607% of pooled GBA work while all twenty walking
windows remain at 30.0 FPS. The original's steady 30 drawn FPS target remains
open. [Measurements, provenance and limits](benchmarks/boreagotchi-optimization-2026-12-06.md)

| Game / port | Verified scope |
| --- | --- |
| Original shared core | All 1,934 native unit tests pass, plus scripts and journeys, including festival outcomes and saved lost-soul state. Generated files, language tables and slider scripts are current. Deferred appearance preparation preserves 4,716 request records and 3,329 slice events. |
| Original GBA | Full GBA target passes, including bakery/home and Chapter 4; park clears the new 26 FPS regression floor. Actual ARM tests cover 144 terrain cases and 480 copy/guard/ABI cases. The ROM stays within unchanged RAM/stack guards, with 6,208 bytes main-stack headroom. |
| Original PS1 | Fresh disc retains the intro and all 25 overlays; post-link memory/CPU/disc checks pass with 78,624 bytes stack headroom. Actual disc boot, intro, controller and memory-card save/load pass. Full campaign and PS1 festival replay remain open. |
| Hoof GBA | Current combined cartridge passes seven relief/reload processes and seven measured walks at 30.0 FPS. The isolated optimization matches 790 moving frame hashes and 17 screenshots. The earlier fifty-process route suite remains recorded in the [content-pass report](benchmarks/hoof-relief-validation-2026-12-06.json). |
| Hoof PS1 | Fresh disc completes the twelve-boot field/rehearsal/card-corruption/peg-watch/song journey, with measured walks at 30 FPS. The seven additional PS1 relief boots belong to the earlier [content-pass report](benchmarks/hoof-ps1-port-validation-2026-12-06.json). |
| PS2 | Source `f14170a8` passes all six workflow jobs, including controller progression on the original shipping ISO against its idle control, and Hoof controller/cold-boot save checks. Artifact hashes match the tested downloads. [Run](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/47726704380) |
| Dreamcast | Both fresh self-booting discs build and pass ELF checks. Original bakery/inventory/save assertions pass across two Flycast boots with valid VMU records. Hoof passes six boots through both witnesses, relief delivery, the single payment, saved epilogue and no-VMU guest play. The earlier host VMU/mailbox coverage is recorded separately in the [content-pass report](benchmarks/dreamcast-port-validation-2026-12-06.json). |

Current source hashes, artifact hashes and detailed checks are in the
[optimization validation record](benchmarks/boreagotchi-optimization-2026-12-06.json).
The combined GBA's faster body preparation changes when complete sprite
facings become ready in some replay frames; review found no missing or
partial characters, or changed terrain. Complete combined frame identity is
not claimed. The remote PS1 emulator bootstrap can still fail before boot
when its pinned upstream archive is unavailable; the local disc checks use
the retained, checksum-verified archive.

Open work includes physical-console verification, the original GBA's remaining
30 FPS gaps, the extended Hoof campaign, and the existing translation backlog.
New English festival branches have Spanish translations; this does not finish
the older untranslated or stale story rows.

## Historical November 6, 2026 snapshot

A read of the repo plus native runs: `make -C core test` on this tree finished with 0 failures (861 tests;
160 scripted playthroughs, 19 press journeys at 240x160 and 320x240), `make -C core story-check` and `check-gen` clean, and the native runner links
69 scenes, none of them a weak placeholder. **PS1 and Dreamcast were not built or run
here** (no MIPS/SH4 toolchains, no emulator); their statements below come from the docs. **GBA was** (2026-11-06 evening update: a sandbox with apt built the
ROM and ran mGBA): the invaded map measures 14.9 drawn fps / 29.8 logic ticks/s, work avg 56.8 ms, max 76.5 ms, sprites ~40% of the frame
(`docs/INVADED_SPEED.md`); the next steps are exact sprite-table and setup savings, then the spike frames.

The same lists, with the order to take the open items and what needs the owner, are in `ROADMAP.md` "Refresh 2026-11-06" (that section is the one kept current).

## Customization P1.M2 (portrait deep fields), 2026-11-05

- **Built:** 13 wave-2 face/head painters + 6 halo styles (`DF_PUPIL`, `DF_SCLERA`, `DF_BLUSH2`, `DF_GLASSES2`, `DF_EAR_FOLD`, `DF_HOOD_HEAD`,
  `DF_LASH`, `DF_LID`, `DF_LINER`, `DF_BAGS`, `DF_FRECKLE`, `DF_MOLE`, `DF_SCAR2`), unit suite 828/828.
- **Playable:** none of it yet. Only tests set deep values; no creator row, save field or Look Book entry reaches them, so
  portraits in play are unchanged.
- **List appends:** B76 halos +6 painted (appended after the live count, not selectable yet). 12 lists to go: F01, F07,
  F25, F29, F35, F47, H01, H13, E01, B66, B79, O25.
- **Left:** the other 12 list appends, flipping lists live (needs P6 premades), art review and contact
  sheets, then M3 (`DF_MAKEUP`, `DF_FACEPAINT`, `DF_AURA2`, A28 expressions, aura/halo), P0's real deep-field set, `live_p1.txt`,
  the mGBA bench and P2-P6. Details: `docs/PORTRAIT.md`, `ROADMAP.md` "Customization P1.M2 status".

## Done (on the branch, core-tested)

- **Life sim core:** hour-by-hour fast-forward, an edge pass that never skips an edge, best-friend / nemesis hysteresis (lifesim core 2, `core/tests/test_sim_core.c`; one 9 h skip costs about 7x the old single pass on the host, once per night's sleep, so re-measure it on the GBA); family table and pool members (F1), family screen, add-member wizard, care-all (F2), house occupancy (F3), ageing, births and
  family events (F4), pets with needs, old age and the uplift (F5, finished by patch `doomo-lifesim1-pet-uplift-nov05i`), loss, memorials and
  flowers (F6), free will, bonds and moods (F7/F8), helpers and away trips (F9), disasters and story danger hooks (F10), life events (LS3/LS4),
  household tiers and New Game+ (S-HOUSE), play-as and New life (PA1-PA9), profile guests (MP0 core), endings and romance routes (E1-E4, E12).
- **Build and content:** settings core and options redesign (U0, U2), Continue-first title and quick saves (U6, U3), first-boot language picker and
  Mature gate (U5, E11), content-pack format and readers (E2, E7), mature disc/ROM adapters for GBA, PS1, Dreamcast (E8-E10, host-tested only),
  script chapters 1-4 + epilogue and side quests (W1-W14), 8 language engine, house (H-series), GBA speed work (G1-G7).
- **Customization:** gene codec, 13 wave-2 face/head painters and 6 halos (P0.M0a, P1.M2a-e), none selectable yet.

## Playable now (core, native runner)

| Area | What works |
|---|---|
| Title + Free Play | title, New Island (empty / 1000-citizen Classic), island hub, apartments, roster, care, shop, news, options, save/load |
| Creator | species, body, presets, age and Hellvile looks |
| Life sim | needs, social, rent, Boreagotchi pet + Boredex, exorcism, dreams, family dashboard + add-member wizard, births, ageing, pets (they grow old, and after the story you can uplift a close pet into a talking, playable housemate), loss + memorial, New life, 16 household events, New Game+ |
| Shooter | Hell Breach levels (first / third person), arena modes, welding workshop |
| Story | chapters 1-4 + epilogue, cutscenes, quest log, about 109 live side quests, ending engine with routes and secret endings |
| House | Live / Build / Photo, HomeMart, Black Market, Hold the Door |
| Extras | 7 Fun Fair minigames, Concert Hall, Music Studio, Library, fishing, cooking, 8 languages (Spanish furthest) |

## Left to do

**Life sim core (the open parts, in order)**
1. (Part 2, per-avatar pockets, is done: `docs/PLAYAS.md` section 9.)
2. Part 3: New life from the title screen and in a fresh world (today it is the character switcher, on a finished island only).
3. Part 4 (picker scene done 2026-11-05): typed guest names, renaming, the Free mode gate and the co-op hero characters done; still open: co-op hero content and local multiplayer (MP1), the story house unlock decision (S-HOUSE needs a definition).
4. Smaller: pets' own look when uplifted, baby outfits, a baby body shape, elder stoop, a graveyard scene for the household (the Remembered page serves), the hand-written disaster scripts (need your tone check).

**Everything else**
1. **Verify on the consoles (biggest gap).** Much recent GBA/PS1 work is "written without a compiler" or "not run on PCSX-Redux": the PS1 harness re-run,
   the U1p config file, J6/J7 on the disc, the GBA press latch and hub B shortcut (`docs/HARDWARE_CHECK.md`), family UI on console screens.
2. **Dreamcast.** Skeleton only (draws nothing). Needs DC3-DC9 and the Flycast approval.
3. **GBA speed.** Island hub ~7.5 fps, town hall 6.5, combat 10-12, pet 10, concert 13, title 12-14 (G3, G8-G12).
4. **Features not built.** Mature pack art (loaders exist; PS1 has no stills), multiplayer (MP1), deep customization (P0-P6, M2 list appends, M3),
   console music backends + TAPE scratches, Ninth Cloud map and Breach/Arena story variants, Feast scene (S186).
5. **Script and languages.** W9-W12, W15 (approved, unwritten), W16; re-translate rewritten text (L8); pt-BR, fr, de, it, nl, pl untranslated;
   Chinese and Japanese need a new font path.
6. **Housekeeping.** The saved branches (G3, G9, G11, H7, L4, W6, W7, ...) are not in the repo. README "Status" still says the game build is a developer launcher.

Sources: ROADMAP.md, docs/PS1_LIFESIM.md, docs/HARDWARE_CHECK.md, docs/NEXT_SESSION_PROMPT.md, show/DEFERRED.md.
