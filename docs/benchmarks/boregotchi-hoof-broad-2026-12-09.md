# Broad household, Studio and Hoof pass — December 9, 2026

## Scope

This pass changes the original household and music interfaces, adds five
bounded Hoof activities, hardens the original Dreamcast VMU adapter, and
recovers PlayStation memory. It keeps the existing story creation lock,
resident IDs, song formats, Hoof's 512-byte journal, complete scenes and
the minimum 120x80 GBA 3D view.

The [objective ledger](../PORT_OBJECTIVES.md) describes the player outcomes.
The package verification records the final integrated source and console
gates. The measurements below identify their separate controlled sources.

## GBA Studio: a full-screen improvement

The Expert page counted arrangement notes and encoded its book page on every
draw even when nothing changed. It now keeps the same readout in an aligned
48-byte slice of existing scene scratch. The GBA bake pool gives up those
48 bytes; Play state and the large undo before-image keep their own storage.
The total scratch claim and memory gates remain unchanged. Edits, undo,
redo, loads, tab/view changes and scratch reclamation invalidate the memo.

The [paired workflow](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48449647172)
built the complete cartridges with one compiler and emulator at measurement
commit `3b80bab1128134b8a6385f2ee3845f7a52cfd154`, tree
`7a44caaa58831039510ad54332e127431d2a94aa`.
Its baseline differs only in `studio.c`, `studio_int.h` and `studio_adv.c`,
replacing the memo with the preceding calculation. Both variants already
contain the same new controls, session protections and other game changes.
A complete tracked-file hash ledger and the three override sources are in
the artifact. Unchanged gitlinks are recorded separately.

These are ordinary game-ROM measurements, distinct from the deterministic
image replay:

| GBA window | Before drawn FPS | After drawn FPS | Before mean work | After mean work | After peak work |
| --- | ---: | ---: | ---: | ---: | ---: |
| Expert steady | 20.0 | 30.0 | 35.8 ms | 20.4 ms | 22.2 ms |
| Expert steady after a real edit | 20.0 | 30.0 | 35.9 ms | 20.5 ms | 21.1 ms |
| Full 16-singer choir, steady | 30.0 | 30.0 | 29.2 ms | 29.2 ms | 30.5 ms |
| Full choir after Concert returns scratch | 30.0 | 30.0 | 29.1 ms | 29.1 ms | 30.1 ms |

Both Expert steady windows improve drawn FPS by 50% and reduce average work
by about 43%. Logic remains at 30 ticks per second in these four windows.
The short cold-entry peak remains 40.2 ms, and the edit-window peak is
39.6 ms; these short transitions do not establish steady 30 FPS everywhere.

All **122 deterministic frames** match at the same ticks, and all **six
complete 240x160 screenshots** have identical RGBA pixels. This includes
Expert before/after editing, the full choir, and the return from Concert.
The real-ROM route confirms the Concert and Studio transitions. No cropped
oracle, reduced choir or reduced image resolution is used.

A later label-only correction shortens the narrow note-grid explanation and
removes a literal A from the selected-row explanation. The memo algorithm
is unchanged. Those two revised labels are checked in the final integrated
CI route; the earlier 122-frame equality claim refers to the controlled pair
above, before that intentional wording change.

The ordinary cartridges have the same **6,224-byte main-stack reserve**
against the existing 6,144-byte floor and **2,756 free EWRAM bytes**. The
deterministic variants are measured separately and are not shipping ROMs.

The required CI Studio gate now retains all eight windows and complete
image observations, and requires at least 29 drawn FPS and 29 logic TPS in
each of the four steady windows. Cold timings remain visible separately.
The direct bake-capacity diagnostic is retained with the release evidence;
it must not be used as the ordinary timing result.

## PlayStation: keep room for the larger pass

A [full-disc placement comparison](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48447670315)
used the same pinned SDK, compiler, boot movie, flags and preceding game
source. Only the relocation planner's eligible shared objects varied.
Measurement commit: `d4567c1090de75ce6bed55cd3a83011fb3254419`.

| Placement variant | Headroom below stack top | Change |
| --- | ---: | ---: |
| Baseline | 74,192 bytes | — |
| Song-extension helpers eligible for Studio overlay | 78,576 bytes | +4,384 bytes |
| Song and song-extension helpers | 78,576 bytes | +4,384 bytes |
| Family group alternative | 76,464 bytes | +2,272 bytes |

The narrow song-extension option was chosen. Cross-group dependencies remain
resident under the existing relocation rules; mutable data is never moved
into overlays. The shared slot remains **135,168 bytes**, resident BSS stays
unchanged, and the full boot movie remains required. The integrated game's
final ledger includes the new family/Studio code too; 78,576 bytes is the
isolated placement result, not a promise about the larger final build.
The 73,728-byte reserve gate is unchanged.

## Dreamcast VMU media handling

The original-game adapter now binds an I/O transaction to the media epoch
and checks it before and after physical block operations. Discovery and
filesystem-lock replacement are covered, including a new device that reuses
the same Maple address. A changed epoch invalidates cached volume/header
state and prevents a stale success from updating it.

Queued settings bind to the card and epoch that accepted the write. A
replacement discards that old queue rather than applying it to another card.
Removing the only card during the initial multi-file scan now discards the
summary before accessing a missing device.

The focused fixture compiles the production adapter and VMS implementation
with two complete simulated 128 KiB cards. It checks full replacement-card
bytes, old/new checkpoint recovery, cached headers, deferred settings and
all 15 boot mount-read removal positions with reconnection. Before the fix,
the replacement matrix reproduced 50 failing checks. The corrected adapter
passes 4,281 checks plus 750 boot-removal checks. Different check counts
reflect the old code continuing I/O after failure; cases were not removed.

ASan and UBSan pass locally. Local LeakSanitizer cannot run under ptrace,
so its original failure is retained and the local rerun disables only leak
detection. CI sanitizer defaults are unchanged. These are storage-correctness
checks, not physical-VMU timing claims. The existing interrupted-write
orphan-allocation case remains open.

## Hoof and household verification

The new Hoof plans have transactional refusal, presence, employment, need,
resource, preview and stale-command checks. Independent receipt checks
compare actual saved states with explicit expected outcomes; CRC-valid
wrong rewards, needs, presence, partners and history are rejected.
The station check preserves exact routes where required and independently
enforces the real 40-unit interaction radius for timed PS2 movement.

Original-family tests cover actual presence and live age, actionable care,
paged helper selection, confirmation, cancellation, recall, saved trips and
membership normalization. Studio checks exercise real menu actions, complete
song/arrangement state, losing and reclaiming scratch, synthesized GBA chords
and controller-specific help. The final integrated native and console runs
are the authority for the complete release, beyond these focused checks.

## Limits still in view

This closes the measured Expert steady-screen bottleneck, not the difficult
GBA combat/Graveyard/Sewers FPS objective. The full campaign, broader Hoof
careers/shops/pets/interiors, physical-console validation and remaining save
latency goals remain active. PS2 continues to be experimental.
