# Shared-home gifts, the household notebook and VMU metadata

Base: main `2b7485118f0186ed7d222fc8bf146f7877644dcb`.
Scope: original BOREagotchi and Universe's Hoof on GBA, PlayStation,
PlayStation 2 and Dreamcast.

## Gifts follow the selected resident

Both members of a shared household resolve to one room address. The visit
previously reused that address as the gift recipient, so choosing the second
resident's door could give the first resident the gift and friendship gain.
The real scene/input regression reproduced this at both 240x160 and 320x240.

The visit now retains the chosen person in an unused existing scene slot.
Their wishes, gifts, thanks, conversation and reactions use that identity;
the canonical address still generates the shared room. The other resident
uses the existing cohabitant position. Absence and the player avatar keep
their existing attendance rules. No saved field, scene field or allocation
is added.

The catalog and placement bar name the recipient using the existing
translated Gift label. The short shared-home greeting fits instead of
repeating two full names already shown by the HUD. This greeting retains
the English fallback in other languages. The focused shared-home suite
passes 30 tests, including both entrances, cancellation, an absent recipient,
correct ownership and friendship, save/reload and the story creation lock.

## Read the current household from the notebook

Left opens a household page from any notebook page, and returns to the case
file from that page. Existing collection, work-order, relief, Studio, close
and manual-save controls remain available. Both live residents show Full,
Social, Rest, Health, Skill, Wage and their last household-day activity.
Active, Present and Away identify their current presence. An unemployed
resident has no wage; before the first household day the activity reads
No day yet. Studied describes the model's existing RESEARCH activity,
including work practice. Wage uses the same `8 + skill / 20` rule as work.

This is a live-state view. It neither simulates the next day nor changes
the active actor, resources, journal or saved bytes. Home-plan previews
remain the separate way to inspect a proposed day. Full uint32 day values
fit in the overview; compact case-file and menu counters use the existing
99999+ display bound. The relief page now names its actual Right destination,
Case, instead of suggesting it would reopen Relief.

The real controller regression passes 19,387 checks with each of the
default, PlayStation and Dreamcast prompt sets. It includes maximum values,
an away/unemployed housemate, held-button edges, existing shortcuts and
byte-identical live state and save banks after reading the page. The full
native Hoof suite also passes. Native layout captures use the actual font,
palette and resident art; those captures do not substitute for console
emulator validation.

The four console journeys visit the new page and return to the case file.
GBA, PlayStation and Dreamcast compare complete images across cold reloads;
the existing PS2 helper compares its central gameplay sample, with full
captures retained for review. The GBA journey adds a household-page cadence
window under the unchanged 29 FPS / 29 TPS gate.

Older cartridges intentionally lack the new eleven-character < Household
hint. Only that hint's exact 66x8 text cells, x8..73 and y16..23, are masked
in the two old/new GBA notebook comparisons. Every other pixel and all
physical save-state comparisons retain their previous checks. The helper
itself rejects edits outside those cells, including day and body counters.

## Reuse VMU metadata with lifecycle invalidation

Hoof's Dreamcast console opts in after installing Maple attach/detach
callbacks. Other callers remain uncached by default. The existing mounted
volume is reused only for the same device and I/O callbacks. Interrupt
callbacks only increment an epoch; checkpoint code invalidates on epoch
or device changes, and block operations check the epoch before and after
I/O. An epoch change while obtaining the filesystem lock aborts that
operation. Missing media, mount errors and failed or invalid checkpoints
also discard cached metadata.

Both bank files are still read and validated by application ID, size,
CRC and payload. Only the inactive bank is replaced. All three written
blocks are read back, and the live generation advances only after success.
The original game's VMU adapter is not changed.

| Focused fixture | Uncached | Warm metadata cache |
|---|---:|---:|
| Save metadata reads | 15 | 0 |
| Save bank and readback reads | 9 | 9 |
| Save writes | 7 | 7 |
| Load reads | 21 | 6 |

The final host fault suite passes 7,312 checks with normal, UBSan and
ASan/UBSan builds. It covers each mount, bank-read, write and readback
failure, corrupted readback, media changes during operations, same-pointer
reinsertion, different devices, foreign saves, opt-out, previous-bank and
original-game sentinel preservation. Cached and uncached 128 KiB card
images must match completely. Local LeakSanitizer is disabled under ptrace;
address/undefined-behavior checks and the CI configuration remain active.

A separate measurement branch compares three fresh baseline/candidate
Dreamcast save runs from the identical earned checkpoint, with the same
compiler, emulator, old UI and controller script. The release evidence
records its actual save-tick work, whole-card and image comparisons.
Block counts and emulated save-tick work are not physical-VMU latency.
Existing interrupted-write orphan allocations remain unresolved.

## Continuing objectives

No GBA renderer change is included. The retained Graveyard and Sewers
profiles did not support another small boundary shortcut as a meaningful
scene FPS improvement. The full 120x80 minimum, steady 30 drawn FPS goal,
existing memory and save gates, physical-console validation, larger
households and remaining Hoof campaign work remain on the
[objective ledger](../PORT_OBJECTIVES.md). The release manifest and
verification report identify the exact combined source and console results.
