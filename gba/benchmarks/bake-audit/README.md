# Diagnostic bake audit

These files instrument a **copy of the host libmgba harness only**. Both input game ROMs remain byte-for-byte
identical to the ordinary timing pair. No game source, game counters, emulated RAM allocation or image detail changes.
All files may be copied together to a diagnostic-only directory on the measurement branch.

## Run in the measurement job

The same native compiler and libmgba development package used by `make -C gba harness` are required.

```sh
python3 PATH_TO_AUDIT/make_harness.py --repo "$GITHUB_WORKSPACE" --output "$RUNNER_TEMP/studio-bake-audit-host"
python3 PATH_TO_AUDIT/run_pair.py \
  --harness "$RUNNER_TEMP/studio-bake-audit-host/harness" \
  --before-rom BASELINE/doomogachi.gba --before-nm BASELINE/doomogachi.nm \
  --after-rom CANDIDATE/doomogachi.gba --after-nm CANDIDATE/doomogachi.nm \
  --output AUDIT_RESULTS
```

Use the matching ordinary game ROM/nm files from the completed isolated pair. `run_pair.py` passes the explicit
memo size (0 before, 48 after) and gives each diagnostic run a 180-second process limit. The script uses `draw-all`
and exact input ticks; no diagnostic FPS result should be used as performance evidence. Upload `AUDIT_RESULTS/`
and the generated host `layout.json`/`build-command.json` with the existing ordinary performance artifact.

## What the observer checks

The helper resolves the exact `st_bake`, `bake_st`, `ss_owner`, `ss_size` and `ss_gen` symbols in each ROM. Missing
symbols fail the audit. During each enabled interval it steps the original ARM instructions, watches each observed
`st_bake` entry and its saved return address, then reads the completed return value and cache metadata.

Every retained cache entry is checked on both entry and return: nonzero dimensions, four-byte pixel alignment,
contiguous complete image storage, no overlap, no image beyond `top` or the pool, at most 40 entries, and a `top`
equal to the sum of aligned complete images. The actual claimed size must match the checked layout. Its layout
probe compiles the shared structs under the GBA platform define on the host: `DoomoSong` is 864 bytes and `StEasy`
is 1,376 bytes. Neither struct contains host pointers. The image/entry metadata uses the explicit 32-bit ARM layout.
The expected total claim is 12,228 bytes in both variants; the pixel pool is 9,824 -> 9,776 bytes.

Host-only counters distinguish hits, newly allocated images, pool resets and uncached returns, recording the
high-water byte/entry count and maximum complete image size. The scratch-reclaim interval must observe Studio
acquiring scratch after Concert. A window with no calls, no checked images, an unmatched return, or no observed
reclaim fails closed. No production counters or debug strings are linked into either ROM.

The mailbox can reach a requested tick while a draw call is still in flight. At an interval's end the observer
finishes only calls whose entries it already saw, with unchanged input and a one-million-instruction guard. Their
returns receive the same metadata checks; a missing return still fails. The JSON records `closing_instructions`
explicitly. Run 48451052648 exposed this observer boundary: baseline completed 160 calls, while the candidate
had completed 160 with a 161st still in flight. All observed bounds, allocations, fallback and reset checks were
clean. Run 48452381553 showed the unmatched record did not complete even while the mailbox stayed held: it was
an extra entry observation, rather than a running allocation. The observer now identifies a call by entry SP and
return address. It requires the checked Thumb PUSH-with-LR prologue in both unchanged ROMs. A second sample of
the same SP/LR/arguments at that instruction is counted as `entry_reprobes`, because executing PUSH would have
changed SP. This handles CPU events serviced before the probed instruction executes without dropping a distinct
call. Returns must restore the recorded SP. Both genuine unmatched returns and changed prologues still fail closed.

The observer also matches the emulator's actual instruction order: mGBA 0.10.3 `ARMRun()` processes pending
CPU events before choosing and executing its instruction. The observer services those pending events before
reading PC, so an IRQ redirection cannot be mistaken for execution of the pre-event instruction.
Primary source: https://github.com/mgba-emu/mgba/blob/0.10.3/src/arm/arm.c (`ARMRun`);
https://github.com/mgba-emu/mgba/blob/0.10.3/src/gba/core.c (`_GBACoreStep`).

The four windows are `choir_cold`, `choir_steady`, `scratch_reclaim` and `choir_after_concert`. The first and third
include the actual transition. Each steady window observes 12 fully drawn ticks. The score is Park United!, filling
all 16 GBA choir seats. The initial route visits Expert first so it exercises the memo's shared bake block.

`comparison.json` records both variants and each window's differences. `review_required` is true if the candidate
adds an uncached return or pool reset; such a difference is reported instead of silently ignored. Any metadata or
observation failure terminates the run with a nonzero status. Complete framebuffer parity and ordinary timing
remain the responsibility of the already completed 122-frame/six-shot uninstrumented pair.

## Local verification completed

`make_harness.py --prepare-only` generated the harness and probed the 864/1,376-byte layout successfully. Python
syntax checks passed. `test_observer.c` compiled with `-Wall -Wextra -Werror` and verified an allocation classification,
one hit, an event redirecting execution before the sampled instruction, a same-frame entry sampled twice,
a pending return completed at the interval boundary, and intentional rejection of a corrupted image pointer. The native translation of the exact input route
passed scene expectations with 746 prompt bars, zero too wide and zero naming an unavailable button. All five
required symbols exist in both downloaded ordinary ARM nm files.

The local environment has no libmgba development headers, so the full host adapter build and actual ARM tracing
must run in the measurement environment. This limitation does not affect the completed ordinary ARM timing pair.
