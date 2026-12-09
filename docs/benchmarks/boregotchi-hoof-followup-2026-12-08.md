# GBA display timing, Library rendering and Hoof save feedback — December 8, 2026

This continuation starts from main
`c749ca31959e85e4efc6a9a66bcde6a7ae750618`. It covers the original
**BOREagotchi TIME! in HELLVILE PARK** and **Universe's Hoof**. The
[objective ledger](../PORT_OBJECTIVES.md) retains the GBA, PS1, PS2 and
Dreamcast requirements and the larger content goals.
[Machine-readable measurements and artifact identities](boregotchi-hoof-followup-2026-12-08.json)

## Publish complete GBA frames during VBlank

The exact-image investigation exposed an existing display-timing defect.
A VBlank wait could return after a long interrupt, when the screen had
already begun scanning the next picture. The unchanged-palette path
reserved zero additional scanlines, so the later safety loop did not run
before publishing the page, affine registers and OAM.

At the known shifted image, tick 5363, the baseline and candidate had
identical complete 96 KiB VRAM, both palette banks, OAM and renderer state.
The baseline's completed-publication marker was on visible scanline 3;
the candidate's was inside VBlank. The composed screen still differed.
The fix reserves **four scanlines** for ordinary register/OAM publication,
so the existing actual-scanline check always runs. Palette changes retain
their **eight-scanline** reserve. The main loop, governor, quality settings
and simulation are unchanged.

The new optional `--require-vblank-flips` harness guard observes the actual
completed-publication marker during a hashed replay. It rejects scanlines
outside 160–227 and rejects a requested check with no hashed frames. The
untouched baseline fails at tick 601, on visible scanline 0. Both corrected
comparison builds pass all **5,890 frames**, with markers on lines 161–225.

The continuous replay uses explicit `draw-all on` across scene commands.
This preserves one draw per logic tick and prevents the deliberately
VBlank-driven loading fade from starting between hash windows. Default
harness behavior is unchanged. Deterministic replay is separate from normal
performance measurement.

Against the untouched baseline, the publication-only fix changes exactly
the known shifted composite image in this replay. Its hash changes from
`8f5516ff` to `557371ff`. To isolate the wall optimization, both comparison
builds receive this same publication fix; all **5,890 complete images in
255 windows** then match exactly. CI runs the same replay with publication
and minimum-resolution guards on its own proposed-source build.

## Short magnified wall spans

The ARM wall renderer now uses its existing exact texel/shade reuse path for
eligible spans of four to seven rows. A shorter dispatch also saves eight
code bytes. Texture coordinates, fractional carries, shading, wall sides,
scene geometry and drawing distance retain their existing behavior.

| Newly eligible sampled spans | Reference mean cycles | Candidate mean cycles | Mean saving |
| --- | ---: | ---: | ---: |
| Shared texel lanes, 520 cases | 299.438 | 283.169 | 5.433% |
| Split texel lanes, 288 cases | 350.858 | 321.010 | 8.507% |

These are sampled class averages. Some fractional-boundary cases take up
to 27 or 30 extra cycles. Every other sampled path saves one dispatch cycle.
The independent scalar oracle passes **8,192 full-page, source, context,
counter, memory-guard and ABI cases**; the existing **3,520 flat-renderer
cases** pass as well. A deliberately missing wall-store instruction fails
the oracle even when the damaged ROM is compared with itself.

All 24 ordinary movement windows retain their existing 20 drawn FPS,
29 logic TPS and 120×80 minimum-image gates. The measured route removes
only `profile ` commands from the existing census, so profiling does not
advance the animation phases of later windows. It does not use draw-all.

| Matched publication-fixed comparison | Reference | Wall candidate |
| --- | ---: | ---: |
| Pooled mean CPU work | 33.5672 ms | 33.5453 ms |
| Pooled drawn FPS | 25.2712 | 25.2824 |
| Sewers/Graveyard/Cathedral pooled drawn FPS | 21.7658 | 21.7519 |

Whole-scene performance is effectively flat. The six priority windows
produce the same 567 drawn frames, with one extra candidate video interval
and different work-sample counts. The kernel savings do not establish a
whole-scene gain or steady 30 FPS. The ordinary firing tour also retains
all 24 gates. Full per-window measurements for the untouched baseline,
renderer-only build and both publication-fixed builds are in the JSON report.

The final combined cartridge also passes all 24 gates. Against untouched
main, its pooled drawn rate is 25.3289 → 25.2824 FPS; the six priority windows
remain exactly 21.7519 FPS. The final replay matches all 5,890 corrected
reference images. These results include the Library change and distinguish
the intentional publication correction from a claimed 3D speed increase.

The original's largest IWRAM overlay falls from 11,096 to **11,088 bytes**,
increasing the reserved main stack from 6,176 to **6,184 bytes**. The minimum
remains 6,144 bytes; EWRAM free space remains **2,756 bytes**. Hoof retains
its **6,916-byte** main-stack reserve and **112,028 bytes** of free EWRAM.

## Library: reuse unchanged paragraph pixels

The original game's GBA Library lobby now retains its unchanged paragraph
using the existing panel entry. The window glint, heading, books, Quillby,
dust and progress bar keep drawing normally. The key includes the translated
paragraph, ink, language, glyph page and existing UI options. The rectangle
includes the shadowed font's extra pixel. Text too tall to fit above the
animated bar follows the original drawing path.

No persistent state or panel entry is added. PS1, PS2 and Dreamcast retain
their existing drawing path; their adapters do not provide this caching
benefit. The native implementation exercises the GBA panel contract.

### Ordinary GBA timing

Both cartridges use Arm GNU 13.2.Rel1, libmGBA 0.10.5, the same fresh-save
setup and controller script. These are normal cartridge measurements.
Deterministic draw-all builds are used only for the separate image check.

| Window | Logic ticks | Drawn FPS before → after | Mean work before → after | Maximum work before → after |
| --- | ---: | ---: | ---: | ---: |
| Existing lobby window | 130 | 23.9 → 25.2 | 36.8 → 35.7 ms | 47.0 → 45.9 ms |
| Existing shelf-selection window | 30 | 23.4 → 23.6 | 37.4 → 37.4 ms | 47.0 → 45.9 ms |
| Longer lobby window | 600 | 23.1 → 24.1 | 37.8 → 36.9 ms | 49.9 → 50.2 ms |
| Longer shelf-selection window | 600 | 20.9 → 22.0 | 40.1 → 39.4 ms | 50.9 → 50.4 ms |

These are the final combined cartridge results against untouched main.
Short-window boundaries differ: the shelf window spans 59 → 61 video
refreshes. The two longer windows both retain 30.0 logic ticks per second
and improve their drawn rates. The lobby maximum rises slightly; the shelf
maximum falls. Rebuilding a changed paragraph still costs work, and the
Library remains above the 33.3 ms budget in these windows. The steady
30 drawn FPS objective remains open.

The longer route is
[`library_lobby_speed.txt`](../../gba/harness/scripts/library_lobby_speed.txt).
The short windows come from the unchanged beginning of
`gba/harness/scripts/speed2_library.txt`. The JSON also preserves the earlier
paragraph-only experiment, before the publication fix: 24.2/22.4 FPS in its
longer windows. Those are isolated measurements, not the final cartridge's
24.1/22.0 results.

### Image and cache validation

[`library_lobby_parity.txt`](../../gba/harness/scripts/library_lobby_parity.txt)
matches all **648 complete GBA frames** against the publication-fixed
reference. The earlier paragraph-only build also matches the untouched
baseline on those frames. Every
held and released controller tick is included, across all eight books,
Bestiary list/detail views and the return to the animated lobby.

The new native regression compares **13,440 complete frames** with the
cache disabled and enabled: both 240×160 and 320×240, all three font styles,
and English/Spanish, the two currently ready languages. It exercises locked
book advice, changing paragraphs, dynamic language/font switches, day/night,
Quillby's living/possessed/soul-lost/dead states, and return from an actual
Field Guide detail page. Each configuration retains the paragraph in 1,071
frames, including 18 with stale wing-detail state; no panel rule is broken.
Removing the paragraph text from the key makes the test fail at the first
book switch, with 1,079/1,185 differing pixels at the two resolutions.

## Hoof: truthful Home Together save feedback

Home Together previously accepted START and saved, but its own footer hid
the shared success/failure notice. The footer now displays the result on
both the plan and completed-day screens. Confirming a new day clears the
previous save confirmation, because that new day has not been saved yet.
The existing journal, controller edge detection and manual-save behavior
are unchanged. No checkpoint bytes, fields or new message strings are added.

The controller regression drives the real game and two-bank journal using
the existing console checkpoint fixture. Its **1,428 checks** cover both
plans/results, successful saves, unavailable and foreign media, held START,
notice expiry, cancellation, unchanged card bytes on failure and no automatic
save when a day begins. Text bounds are checked at the 240×160 logical
surface and its centered PS1 placement. The PlayStation prompt variant also
runs under ASan/UBSan in CI.

Five focused ordinary GBA processes verify saving a plan, confirming an
unsaved supper, saving supper, saving a routine and reading the saved result
after a cold restart. [Actual cartridge screenshots](../media/hoof-home-save/README.md)
show the saved plan and the new unsaved day. This is additional focused
coverage; each console retains its full existing controller/storage journey.

## Talk investigation: no production shortcut accepted

Three bounded opaque-panel experiments were tested on the unchanged real
house/Talk route. The 90-tick dialogue results were:

| Variant | Drawn FPS | Mean work | Maximum work | Drawn / video frames |
| --- | ---: | ---: | ---: | ---: |
| Main baseline | 27.5 | 32.1 ms | 45.9 ms | 82 / 179 |
| Opaque declaration only | 27.2 | 32.7 ms | 45.9 ms | 81 / 179 |
| Validated solid capture, C and assembly routing | 27.5 | 32.5 ms | 43.9 ms | 82 / 179 |
| Validated solid capture, assembly routing only | 26.7 | 32.2 ms | 45.3 ms | 80 / 180 |

The final candidate fails the existing 27.0 FPS gate. All experimental Talk
production changes were removed. An independent **408-case** regression of
the existing dialogue-row opacity contract is retained: seventeen style/skin
combinations, both resolutions, portrait/narration widths, opening-screen
clipping and two opposite backdrop colors. Talk's steady 30 FPS objective
remains active.

The final combined cartridge retains **30.0 FPS** in the Talk menu and
**27.5 FPS** in sustained dialogue, passing the original 29.5/27.0 FPS
regression gates. Dialogue mean work remains 32.1 ms; its measured maximum
is 46.0 ms versus the baseline's 45.9 ms. The short reply-startup window
remains 23.1 FPS and is recorded separately.

## Reproduction and scope

The full native integration passes **2,001 tests, 256 scripted runs and 24
controller journeys**, both normally and under ASan/UBSan. Generated files
are current. The local container requires `ASAN_OPTIONS=detect_leaks=0`
because LeakSanitizer cannot run under its tracer; address and undefined
behavior checks remain enabled. CI uses its ordinary sanitizer settings.

Build an ordinary cartridge with `make -C gba rom` and run the speed script
through `gba/build/harness`, using that cartridge's symbol file and a fresh
save. Build `make -C gba PSLICE_DET=1 rom` separately for image comparison;
run the parity script on both baseline and candidate, then compare the logs
with `python3 gba/tools/speedtable.py --compare BASE.log NEW.log`.

Shared-code acceptance includes the full native suite, ASan/UBSan, generated
file freshness and all cross-compilers. Console acceptance requires the exact
proposed source in the CI, Dreamcast, PS2 and Hoof workflows. Their artifacts
record their source revisions. Local timings and finite emulator routes do
not establish physical-console results or a complete campaign playthrough.

The broader household editor, save/loading latency, Studio/Concert work,
translations and Hoof's extended campaign remain on the objective ledger.
