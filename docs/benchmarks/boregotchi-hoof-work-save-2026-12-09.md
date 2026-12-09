# Household work and save overhead — December 9, 2026

This continuation covers **original BOREagotchi TIME! in HELLVILE PARK** and
**Universe's Hoof** on GBA, PlayStation, PlayStation 2 and Dreamcast. Its
starting main is `36b703a82063505f066f627a065c88b3083c0da2`, the verified
PR24 tree `c7e1980712365b3f95eefe5af66b03e47f417796`.

The retained changes add Hoof work practice, remove a redundant Dreamcast
first-save directory write, and strengthen the independent GBA upscale
oracle. The GBA and PS1 renderer experiments below were rejected after
whole-scene measurements. Their synthetic benefits are not shipping FPS
improvements. The [machine-readable record](boregotchi-hoof-work-save-2026-12-09.json)
identifies component sources, artifacts and local measurements. Final
combined CI runs, their source tree and retained artifact hashes belong to
the integration pull request; an isolated component result does not replace
that exact-source gate.

## Hoof: practice for a later workday

After filing the relief receipt, open Home Together and use Left/Right to
reach **Home Work**. The existing four home choices and Pantry page remain.
Practice costs six opening funds and one real household day. The active
resident must be present, an adult and employed, with health at least 35,
fullness at least 45 and energy at least 45 after ordinary daily costs.
Skill already at 100, insufficient funds or unmet needs refuse the plan
without changing the household or campaign.

Accepted practice uses the existing Study/Research activity, spends twelve
additional energy and increases the existing work skill by up to ten,
capped at 100. It earns no wage that day and grants no institutional research
credit. The remaining residents follow their actual needs and existing
routine. Wages remain `8 + work_skill / 20` using integer division: Riley's
initial 20-to-30 practice keeps a wage of nine; Jules's 30-to-40 practice
raises it to ten. The page previews both the actual skill and wage changes.

The controller journey branches from its earned completed-relief home
checkpoint. It preserves the original care/pantry journey and does not
patch needs, employment, money or story flags to force a successful lesson.
The observed founder outcomes are:

| State | Day | Funds | Food | Riley | Jules |
| --- | ---: | ---: | ---: | --- | --- |
| Filed relief, before practice | 0 | 80 | 6 | Skill 20; rested | Skill 30; rested |
| Jules practices | 1 | 83 | 8 | Works for 9; energy 57 | Pays 6; skill 40; energy 63 |
| Following real routine | 2 | 102 | 8 | Works for 9; energy 29 | Works for 10; energy 35 |

The existing day-one kitchen return explains the two extra portions.
Later days depend on actual needs; opening the routine is not a promise
that every resident will be able to work. Reading, cancellation, held input,
simultaneous navigation/confirmation and stale plans cannot repeat a day,
fee or skill gain. The result clears the older save notice; START explicitly
saves the new live state.

See the [unscaled cartridge captures](../media/hoof-home-work/README.md) and
[player guide](../../sequel/slice/README.md#practice-for-a-later-workday).

### Local feature verification

- All fifteen portable prototype suites and eleven slice suites pass
  UBSan. All eleven slice suites also pass ASan/UBSan with PlayStation
  button labels. Independent root review rebuilt and repeated the latter.
- The work suite has 617 checks covering both founders, wage thresholds,
  near-cap gains, later wages, opening funds, eligibility, needs, stale plans,
  cancellation and checkpoint preservation. The real controller/journal
  suite has 5,132 checks including prompt bounds and save feedback.
- The GBA cartridge passes 73 emulator processes: 67 in the complete new
  journey and six prior-cartridge compatibility processes. Forty-two named
  finite timing windows measure 30.0–30.3 drawn FPS and logic ticks/s. These
  named windows exclude startup/transition intervals and do not establish
  universal steady 30 FPS.
- Sixteen plausible wrong saves with repaired nested CRCs fail the
  independent work-state checker. They cover free/double fees, practice-day
  wages, missing/repeated skill gain, energy, events, later wages and credits.
- All 31 shared physical flash images match the prior PR24 journey. Of
  256 shared screenshots, 245 match exactly; eleven differ only in the
  Home Together header's `Pantry` to `Plans` wording, within
  `[124, 8, 153, 16)`.

The previous cartridge loads and resaves the actual skill-40 checkpoint.
It then earns the ten-fund wage in its own existing routine, and the new
cartridge loads and resaves that result. The checkpoint remains 512 bytes,
with unchanged HFS1/HFX1–HFX5 layouts, saved activity IDs and reserved bytes.
A new transient slice command selects practice; it introduces no new saved
command or activity ID.

The local feature ROM SHA-256 is
`5ac7bb16b0eaf0f8ebfee477d6d1156bf4eddd21440c30232092ea75ef9ab1ec`;
the earlier reader is
`70c5d9f2dcada71d117d660f19b2154fdc24e5df8fc537e670212d200f1be3ab`.
Matched local builds add 1,496 ROM-content bytes without changing the
25,116 IWRAM or 150,116 EWRAM bytes. The observed stack high-water mark is
2,776 bytes. Source and binary provenance accompany the decoded checkpoints
in the measurement record.

All four adapters include the new practice, cold-live-resave and later-wage
routes. GBA, PS1 and Dreamcast branch from saves earned by their existing
journeys. PS2 begins its household branch at the unchanged, previously
captured `hoof_home_plans.hfs` fixture, SHA-256
`0b374e9817b544f38b3aeb6812a1e0c4bf6a8371148ff137a7ba4a006fa08e21`;
its new actions use real mapped controller input and physical card files.
This is a documented household checkpoint route, not a new end-to-end
PS2 relief playthrough.

## Dreamcast: one less write on the first save

The first-save path previously wrote a temporary filename, read back the
complete file, then wrote another directory block to rename it even though
there was no older save to protect. The new path commits every data block
and the allocation table, publishes the final filename, then performs the
same full read-back comparison. Failed verification removes the new file
when the card is still available. The existing loader already accepts a
complete lone temporary save, so first-save interruption still leaves
either no published save or the complete new save.

Existing-save replacement still writes and verifies a temporary copy before
removing the old copy and renaming the new one. The existing full-card
in-place fallback and recovery logic are unchanged. A pull between allocation
table and directory commit can still orphan allocated blocks; this preexisting
limitation is explicit in the tests and remains open.

Host verification passes 131,132 VMU checks. New first-save cases cover
10-, 27- and 57-block files, every one of 103 write-cut positions, all 94
corrupted-readback positions and all 94 readback-pull positions. Every saved
data block is read back. An unrelated file's payload, directory entry and
allocation are checked throughout. The existing replacement fixture retains
62 writes and 63 interruption positions, with the same 60-old/3-new recovery
split. A deliberate mutant that omits first-save read-back fails 474 checks.
ASan/UBSan and two-process persistence pass; generated host card images and
icons remain byte-identical to the baseline.
These modeled cuts occur between block operations. Physical interruption
inside a Maple block write still requires device-level verification.

Final matched emulator timing and artifacts are recorded in the integration
pull request alongside the exact-source CI results.
The platform's logged `write` phase starts before icon/VMS construction and
the card progress screen, so it is a **save-adapter phase**, not an isolated
raw VMU I/O timer. The whole SAVELOAD tick is measured separately. First-save
results do not describe overwrite latency, loading-screen animation does
not establish simulation throughput, and this bounded change does not remove
the multi-second saving stall.

## GBA: retain coverage, reject the fast path

The independent ARM upscale oracle grows from 710 to 1,420 cases. New
images have a different repeated color in each source word, plus a broken
byte in each possible word position and solid groups around that boundary.
The immutable source and scalar nearest-neighbor reference check every
byte of the 96 KiB VRAM region, both framebuffer pages, their gaps and OBJ
memory, alongside stack and callee-register guards.

An experimental prefix predicate used this pattern to accelerate individually
uniform words without retrying in every textured group. Its full-size
solid-word fixture improved 911,736 to 674,136 cycles, but ordinary scene
work did not materially improve:

| Ordinary pool | Baseline drawn FPS | Rejected candidate | Mean work before / after |
| --- | ---: | ---: | ---: |
| All 24 first/third-person windows | 25.263158 | 25.305600 | 33.545264 / 33.544158 ms |
| Graveyard, Sewers and Cathedral, six windows | 21.727447 | 21.751918 | 39.277758 / 39.328799 ms |

Factory first-person peak work rose from 54.7 to 61.4 ms. The candidate was
rejected. Restored production is byte-identical to the baseline ROM
`52985b3a9a44338b322a456cf89514caee70de453135bc808faea1176872113a`.
It retains 6,208 main-stack bytes against the 6,144-byte gate and 2,756 free
EWRAM bytes. The complete scene and minimum 120x80 image remain intact.
The expanded oracle passes on baseline, candidate and restored production;
a wrong-word-copy mutant fails at case 790. Full deterministic scene replay
was not performed for the rejected candidate and no such parity claim is made.

[Per-scene results, method and negative control](../../gba/harness/benchmarks/upscale_prefix_20261209.md)
record the ordinary census separately from the helper timings.

## PS1: reject a color shortcut without a scene gain

A fresh full original disc, including Talk and the required intro, was
profiled using the existing combat inputs and four 240-frame windows.
Polygon emission was a material hotspot. A bounded experiment skipped two
color multiplies only when the fog factor mathematically truncates every
eight-bit color channel to zero. It still emitted the same polygons.

An independent scalar channel/lookup oracle passes 256,188 checks; an
overly broad factor cutoff fails 882. The existing billboard fixture also
passes 20,468 cases and 179,904 checks. All four full-disc scene captures
match the baseline exactly, but finite drawn rates do not improve:

| Profiled combat window | Baseline FPS | Rejected candidate FPS |
| --- | ---: | ---: |
| Balanced, third person | 27.27 | 27.22 |
| Balanced, first person | 30.00 | 30.00 |
| Smooth, third person | 27.27 | 27.22 |
| Maximum, third person | 26.23 | 26.23 |

The experiment and its temporary fixture were left out of production.
The baseline executable SHA-256 is
`da868c0bca2c4a45c191fb1191ea3dc54e1f13acec309ab2b698eedb0c1c0678`.
These matched runs use local MIPS GCC 14.2, pinned PSn00bSDK and official
PCSX-Redux 516 with OpenBIOS and SDL offscreen/EGL. Profiling windows are
not interchangeable with ordinary first-person or CI windows, and neither
the helper checks nor the four screenshots establish a complete campaign.

## Integration and continuing work

All four console workflows must validate the final combined tree before
merge, including the original games' existing native, memory, rendering,
input, save, disc and audio gates as well as Hoof's new household routes.
Dreamcast's existing wildcard artifact paths retain the new raw VMU stages,
decoded work state and home-day logs for independent checking.

Local sanitizer runs disable LeakSanitizer because this host is traced;
address and undefined-behavior checks remain enabled, and CI does not use
that local workaround. No gate, timeout, memory limit, actor, geometry,
camera or draw distance is relaxed. The [objective ledger](../PORT_OBJECTIVES.md)
keeps steady 30 drawn FPS, long saves/loading, full controller campaigns,
physical-console verification, creator/household depth, Studio/Concert,
story and translation active. Hoof's authored text remains English only;
this small practice choice does not complete careers, schooling, shops,
pets, interiors or institutional research progression.
