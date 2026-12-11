# Sprite visibility, facing and GBA rendering

Scope: BOREagotchi TIME! in HELLVILE PARK and Universe's Hoof in this
repository, including GBA, PlayStation, PlayStation 2 and Dreamcast.
The reported regression is visible in the original game's Chapter 1
fountain plaza: residents and props disappear under load, and a character
can continue walking with an old facing image.

## Rendering contracts

Frame cost must not decide whether an on-screen resident or prop exists.
The GBA's former workload governor did exactly that. It is removed;
viewport rejection now considers both a sprite and its shadow before
excluding a billboard. The remaining billboards keep stable feet-Y order
and the existing interleaving with raised ground.

A returned body must be a complete image of the requested resident and
current look/status. When a new pose is still being composed, the cache
prefers an already completed pose in the requested direction. It can show
the previous direction while a genuinely new facing finishes, but it must
not expose the hidden drawing buffer or return another resident's pixels.

The controlled character is requested before background residents. Its
new direction takes priority over hidden background work. Ordinary GBA
body jobs have a four-tick composition deadline even when the platform
refuses voluntary work. A change in walking phase keeps the useful
direction job alive; another turn retires an obsolete unfinished direction.
New NPC directions take priority over stride refinements, preventing a
stable list order from repeatedly serving only its earliest residents.
The single job slot still serializes different residents' new facings.

Portraits and figures have a separate, existing request grace period.
Unrequested jobs are reaped before body stand-ins can return indefinitely.
The player's new facing can preempt them immediately, including on the
synchronous non-GBA ports. Ordinary requests preserve the portrait's
12-tick grace and then complete the body job.

Deferred overworld and credits lists borrow their body images with
`bodyspr_batch_begin()` / `bodyspr_batch_end()`. The borrow ends after
`plat_overworld()` has consumed the list. Both soft and hard cache claims
protect borrowed images; a hidden portrait job may be discarded to free
space for a visible body. This fixes the 48-block ports' overwritten-image
case when a busy figure and 42 deferred bodies share the cache. The public
batch contract supports 48 distinct body images.

Hoof prepares both residents' four facings and four walking phases at
startup. Its ordinary walking does not use the original game's lazy body
cache. Shared painter output and each port's own drawing path still need
regression coverage.

## Follow-up: animation clock and camera continuity

The overworld NPC pose, demon hover and marker/bubble animation now use
the map clock, just like the terrain and props. A dialogue that holds the
map no longer advances those phases invisibly. The broad prop and actor
prefilter follows the same offset and shake as the actual rendered camera,
including the narrower GBA free-stroll region. A failed bubble append
(no image or exhausted billboard capacity) cannot change a previously
submitted sprite's scale. These changes retain the existing visibility,
body-cache, resolution and save-layout constraints; exact-source console
and screenshot checks remain required.

## Follow-up: stride changes, reverse facings and parade continuity

Walk/run now integrate a single four-frame stride phase at the original
five/three tick rates; switching speed no longer reinterprets previous
steps. Exact opposite horizontal poses can be mirrored from complete cached
pixels without waiting for a new composition job, retaining immutable
borrowed images. A visible hard request retires its own unfinished prefetch.
Parade participants use the visible-body policy; only upcoming offscreen
ranks may defer. PS2 and wide native views have larger body pools while GBA,
PS1 and Dreamcast keep their existing sizes. Overworld collection preserves
actors and important markers ahead of lower-priority scenery if the fixed
list fills, and the flat 320-pixel PS2/native view gets its own broad bounds.
No save changes. The extra cold-cache composition cost and exact-source
console timing/visual regressions remain to be measured.

## Follow-up: fractional GBA billboard scaling

The GBA's overworld now rounds 8.8 billboard dimensions at 0.25x to 4x
like the native/PS2 renderer. Visibility, feet placement and contact
shadows use those same dimensions. Whole-number scales retain the
existing optimized Mode 4 and hardware OBJ paths; fractional effects
use exact nearest-neighbour Mode 4 or canvas rendering, respecting
later raised terrain, transparency, mirrored texels and lighting.
The new rare-path samplers live in ROM rather than the IWRAM overlay.
The linked-cartridge bounds and pixel fixtures exercise edge clipping
and fractional scales without weakening the existing integer checks.
Exact-source console validation and frame costs remain to be measured.

## Follow-up: combat sprite depth and contact

The native/PS2 reference raycasters and Dreamcast bound oversized
near-camera impact sprites to half the view in each dimension, preserving
aspect ratio, projected centre and real wall-occlusion depth. Ordinary
actors and projectile sizes are unchanged. Reference sprites now respect
the raycaster's selected level distance, rather than remaining visible
past the geometry. Combat shadows on native, PS2, PS1 and Dreamcast
use the actual floor or animated lift below the actor, not the airborne
body. The reference renderer also clips the shadow row to the viewport.
Dreamcast can draw that contact even if the body is outside the viewport.
On GBA, signed floor height conversion avoids left-shifting negative
values. The lazy body cache can also reverse a complete horizontal pose
at a stride boundary, even if only the previous stride is cached. The
mirrored result retains its actual stride key, and normal composition
can refine it. The eight-resident regression refuses voluntary slices.
Exact-source rendering and timing tests remain required.

## Follow-up: live effects and critical fighter poses

Combat's actual effect actors now carry BB_EFFECT on every platform,
not only GBA. This connects the reference/PS2 and Dreamcast size caps to
the live game; PS1 also bounds transient impact art about its centre.
Physical fragments, projectiles and ordinary actors do not receive the
impact flag. The GBA's fighter cache now allows stand-ins only between
the four walk/run strides. Firing, rolling and hurt/death poses use their
complete requested images immediately; an old critical pose cannot stand
in for movement. Jobs from a superseded camera facing, weapon or critical
transition are retired. Regression fixtures exercise the live combat
billboard list and the actual GBA cache policy with voluntary work refused.
The PS1 third-person model also integrates movement by map logic ticks,
not by the number of submitted draws. Repeated draws do not advance its
limbs; short gaps use average per-tick displacement, and clock wraps and
teleports have explicit regression coverage. When its camera is too close
for the solid model, the existing translucent billboard path is available
instead of an unconditional omission.
Full cartridge/disc rendering and frame costs remain to be verified.

## Follow-up: PS1 model poses and GBA cache allocation

The existing 3D plush model now deforms around its ground root for
crouching and uses a compact, rotating tuck through the twelve-tick
dodge-roll interval. The upper head/accessory geometry is preserved
during crouching; roll travel determines facing when movement is known.
Arm/leg poses brace during damage instead of continuing to run. Roll
lighting rotates with the model. If the entire model submits no polygons,
the existing billboard path can provide the character instead. Same-tick
teleports reset the motion integrator instead of retaining stale velocity.
The GBA one-block chibi allocator now selects its first free block or
oldest eligible victim directly, preserving the original pins, grace
period, tie order and multi-block policy. Host pose/motion regressions
cover the local geometry contract; exact-source visual and FPS checks
remain necessary.

## Follow-up: spare-cache turn preparation

A completed, unpaused GBA overworld draw may queue the controlled
character's missing front/back and horizontal facing. Actual composition
only begins through the idle-slice callback, and only while at least four
cache blocks are free. A canonical ROM pose needs no speculative work.
One prepared horizontal direction also supplies its opposite via exact
mirroring. The request expires when the draw is not renewed; foreground
cache misses, portrait/fighter work and changed residents take precedence.
A matching visible request can promote the existing partial job to the
usual four-tick deadline. Optional work never escalates a clobbered
canvas into forced foreground slices, and still obeys all cache pins.
The GBA-branch regressions check first-draw direction, cancellation,
promotion and spare-capacity protection under a restricted slice budget.

Unscaled GBA props and demons now use the same early screen-envelope
test as procedural bodies, including shadow-only intersections and
raised terrain. A cheap horizontal rejection precedes the terrain
lookup. Fully clipped scenery no longer consumes billboard-list capacity;
marker/emote bounds and the actual renderer remain independent. Q4
billboard coordinates convert to Q16 without shifting signed negative
remainders. The linked-cartridge fixture checks varied image dimensions
against both the early predicate and final renderer. Exact cartridge
timing remains to be measured.

## Follow-up: exact covered-ray wall rejection

The GBA combat renderer now uses its existing eight-ray depth bins as a
fast proof of complete occlusion, then checks only the covered rays of
a partial boundary bin when the fast proof is inconclusive. A fully
hidden wide sprite no longer needs setup and raster submission merely
because a neighboring ray outside its padded projection is open.
An unknown/unbounded depth is never treated as proof of occlusion.
The original padded sprite and shadow extent, draw-distance setting,
actor simulation, resolution tiers, and texture art are unchanged.

Verification: the byte-identical baseline `r3d_bounds.h` and quality
harness were copied from `bef7357bedca0e0e8d56410c7869633e35b71bc8`
and built with host GCC, `-Wall -Wextra -Werror -fsanitize=undefined`.
Baseline existing harness: 60,118 checks, zero failures. The new
independent per-ray oracle and explicit edge-bin regressions produced
6 failures against the old implementation. After the targeted change,
60,126 checks passed, zero failures. This is a geometry/policy test,
not an emulator benchmark; actual frame time and pixel parity must
still be verified by the cartridge CI.

The preceding GBA CI run 48808570242 recorded 56,796 visibility cases
and 59,536 pixel-rendering cases with no failures. Its 24 moving combat
routes all exceeded the interim 20 drawn FPS / 29 logic TPS floor;
only two reached 29.5 drawn FPS. Third-person Graveyard and Sewers
were 20.8 FPS, Cathedral 22.3/22.4 first/third person, Bone Capital
27.5/25.2. This pass targets unnecessary combat sprite work; it does
not claim to have reached sustained 30 FPS.

## Follow-up: roster scrolling versus settled portrait focus

The measured GBA continuous roster profile was 19.5 drawn FPS at
39.2 ms average CPU work per frame, despite 29.9 logic ticks per second.
The direction auto-repeat advances after its initial delay every three
ticks, while the existing focused portrait scheduler has a twelve-tick
deadline. Rapid navigation used that focused deadline for transient
selections, repeatedly superseding partially composed busts.

Held directional navigation in the roster and citizen picker now
requests the complete cached portrait of the current resident, look,
status and expression, if present. On a cache miss the existing shared
pool/job can prepare that selection in idle slices only; the draw uses
the existing neutral placeholder until the real bust is ready. It does
not run the procedural painter in the active frame or requeue abandoned
portrait prefetch work. Releasing navigation or opening the same
resident promotes matching partial work to the normal focus deadline.
Other portrait callers and non-GBA renderers retain their policies.
No resident data, roster filters/sort, navigation repeat cadence,
portrait dimensions, cache storage or save layout changes.

The GBA host-policy fixtures exercise held scrolling with a cached face,
zero foreground slices, superseding an old focus, promotion after release,
and expiry when the roster stops drawing. The existing seed-locked
`make -C gba profile-roster-scroll` measures cold card, continuous
scroll, settled face and resident-screen entry against the same route.
The new revision requires these tests and real emulator profiling;
the 19.5 FPS figure is the pre-change measurement, not a new result.

## Follow-up: roster redraw efficiency

The roster/picker now skips the background fills and decorations under
the opaque central strip of the resident card in addition to the list.
Visible animated decorations, window corners and drop shadows retain
their original drawing. At 240x160 the additional strip is 87x113
(9,831 pixels, before the four shared seam rows). PS1's existing
one-hole implementation still uses only the first strip.
A skipped GBA draw exits before UI formatting and portrait requests,
without skipping cursor updates or the island simulation. Job labels
are sent directly to the existing marquee without redundant formatting.
A native framebuffer comparison exercises both backgrounds at 240x160
and 320x240, across styles, skins and 48 decoration phases. The original
seed-locked roster profile windows are preserved; new reverse-scroll
and page-jump windows extend it. The 30 FPS objective is unchanged;
the actual new frame times require CI profiling.

## Follow-up: verified 30 FPS roster and allocation search

CI run 48814411605 recorded 30.0 drawn FPS for continuous DOWN scrolling
and page navigation, 28.9 reverse scrolling, 28.3 cold card, 29.6
settled roster, 29.8 settled after page jumps and 30.0 resident detail.
The prior 19.5 FPS / 39.2 ms scrolling baseline fell to 30.4 ms average
work at 30 FPS. Opening the resident was measured at 50.2 ms.
All applicable workflows for this baseline completed successfully.

GBA multi-block portrait/figure/fighter allocation now skips repeated
checks of the same contiguous owner and candidate windows that cannot
beat the best LRU cost. The first-fit tie rule, soft grace period, pinned
body and busy job protections, and existing pool size are unchanged.
The one-block fast path stays as before; other ports keep the existing
search. The production search header and test were compiled in an
isolated host harness with GCC -Wall -Wextra -Werror and UBSan:
480,000 randomized equivalence comparisons and six fixed cases passed.
The full console integration still requires its own CI build and timing.

The previously informational roster profiling route now enforces
29 drawn FPS for continuous scrolling, page navigation and resident
detail, 28 for reverse and settled windows, 27 for cold card, and
29 logic TPS for every measured window. These are regression floors,
not a redefinition of the 30 FPS goal. The command
`make -C gba profile-roster-scroll ROSTER_FPS_FLAGS=` enables the gates;
the default developer profile remains report-only. CI propagates the
actual command exit status rather than masking failures with grep.

## Follow-up: reduce portrait-card layer overdraw and obsolete focus work

The GBA/native free-play portrait frame draws the rounded outline only
where the next opaque layer will not cover it, and skips the central
upper-fill rectangle overwritten by the lower band. Corners, checker
seam, decorative hearts, image dimensions and palette remain unchanged.
PS1, Dreamcast and PS2 retain the original painter. A normal 54x62 frame
avoids 3,658 redundant pixel writes (2,808 outline and 850 inner fill).
An isolated C harness with clipped pixel primitives and UBSan compared
3,500 varying/clipped layouts (134,400,000 framebuffer byte comparisons)
with zero mismatches. A native integration test compares the real UI
painter across 90 scale/style/position combinations; CI must run it.

A focus request now retires a mismatched previous focused job even when
the requested portrait is already cached. Previously, the exact-hit path
skipped standin(), so the abandoned job's forced slices could continue
on a cached selection. Matching work and unrelated dialogue/creator
jobs retain their policies. The GBA host-policy regression checks that
returning to a cached resident does not finish obsolete foreground
slices under the restricted timing fixture.

Roster CI summaries now include vblank-gap histograms alongside FPS,
logic throughput and transition latency; the raw profiler command log
is uploaded too. Do not infer a new FPS result from the fill-work
reduction. The verified preceding baseline remains 30.0 FPS down/page,
28.9 reverse, 28.3 cold, 29.6 settled and 30.0 resident detail.

## Follow-up: allocate scrolling portraits only when idle work is granted

A cold scrolling selection now queues its resident/expression for that
drawn tick rather than claiming seven portrait-cache blocks inside the
foreground frame. Cached matching portraits still return immediately.
The idle scheduler can inspect the setup slice class without reserving
memory; only its subsequent run callback may claim blocks and compose.
Repeated cost polling or a rejected idle budget cannot evict a cached
face. Moving past an uncached selection replaces the request, and a
different scene/expired tick or resident invalidation discards it.
Matching partially rendered jobs retain the existing promotion policy;
dialogue and creator jobs keep their existing priority.

Tests added to the real GBA-branch host fixture cover a nearly full
70-of-72-block pool, repeated cost polling without claims, latest-only
admission and expiry. An isolated C policy harness with test doubles
for look resolution, the allocator and painter reproduced two failures
against the previous source (foreground allocation and active job).
The final policy fragments, checked against the committed source,
passed 22,023 checks with GCC -Wall -Wextra -Werror and UBSan.
This does not establish full cartridge integration or a new FPS result;
the console regression and timing runs remain required.

## Follow-up: roster filter continuity and apartment browsing

Rebuilding the roster/picker now clamps the selected index and scroll
offset before any draw, including a filter change or keyboard callback.
A still-matching resident retains selection; an empty result resets the
view. The problem tag builds its existing temporary membership bitset
from the live problem queue in one pass, like the relationship filters,
instead of probing that queue for every resident. No saved cache or
resident data changes. Picker confirmation checks live eligibility and
refuses a stale selection rather than silently choosing someone else.
Native menu regressions exercise deep scrolling, district filtering,
empty results, live problem updates and eligibility changes while open.

The apartment facade calculates the exact inclusive visible floor
interval instead of checking all 50 floors every drawn frame. The
original floor painter order, edge padding, scrolling motion and all
window contents are preserved. Skipped frames bypass facade rendering
and portrait requests, without bypassing apartment simulation or input.

Isolated GCC -Wall -Wextra -Werror / UBSan checks: the exact committed
floor-span header matched the exhaustive legacy predicate on 43,225,450
floor comparisons across 864,509 layout/scroll combinations. A standalone
copy of the viewport clamp passed 2,306,304 boundary cases. Native
scene integration, console builds and FPS measurements remain to be
verified by CI; these checks are not new emulator performance figures.

## GBA drawing optimizations

Odd clipped edges previously sent an otherwise ordinary unscaled sprite
through a full per-pixel gather. The direct row path now keeps the C source
pointer on a valid texel and lets the ARM word reader mask its leading
lookaround. Scaled and translucent cases retain their supported paths and
independent pixel checks. Canonical mirrored art has the exact optional
path below.

The original palette's level 15 is an identity map. A full-screen,
unscaled, unflipped sprite with no translucency, night filter or view tint
can use the existing transparent image blitter without colour lookups.
The identity test also checks the palette table's identity, so another
palette does not accidentally enter this path.

`core/tools/artgen.c` additionally generates `core/gen/art_rows.c` from
the unchanged sprite pixels. This GBA-only metadata contains an index per
frame and two bytes per row: its first nonzero column and exclusive right
edge, with an opaque-row flag. The fast path can bulk-copy a fully opaque
row while retaining transparent holes in other rows. The original artwork,
dimensions and image UIDs remain unchanged. Current metadata describes
6,029 rows in 194 frames and occupies 12,448 ROM bytes, with no persistent
RAM allocation. Future frames that exceed the packed format use a sentinel
and retain the normal renderer.

The Mode 4 terrain, ordering, sprite setup and row helpers share a new
`OVL_OW` group in the existing IWRAM overlay slot. The ROM mode dispatcher
loads the group before entering it. No overlay code replaces itself.
The linker continues to enforce the main-stack reserve and the separate
tile/OBJ scratch reservation; the slot's maximum size does not increase.
Portrait contour finishing can use spare OW code space while this group
is already loaded. Other scenes use the identical ROM finishing algorithm,
without switching a live caller's overlay or reducing the main stack.

Static props can also use exact precoloured ROM pixels. The generator
`gba/tools/sprite_shades.c` applies the original colormap, then uniform night
colour, then uniform scene tint. The SHD3 bank uses the strength-specific
ROM maps from `palette_tint_blend`; its new magic rejects stale SHD2 banks
whose pixels contain the former screen-space Bayer pattern. It deduplicates
identical buffers across the sixteen origin-alignment entries. All four Y
phases now share pixels; X phases retain aligned row padding. The rows
have explicit zero padding so source and destination agree modulo four;
opaque spans can then copy aligned words without a per-pixel shuffle.
The padding never changes the image dimensions or reaches the picture.
Coverage includes ordinary day/night clock
states, invaded red pulses, Hellvile purple, and additional purple fog
states for the heavily repeated trees and lamps. Impling and Puff Demon
frames also cover the measured level-14 invasion pulses. The current canonical
pixels, dimensions and row bounds remain the source. Unsupported states, custom maps
and dynamic bodies retain the ordinary mapped renderer. Lookup checks the
canonical frame pointer, exact palette identities and linked blob bounds.
No persistent RAM cache is added.

The optional MIR1 tail holds unlit mirrored pixels and row
bounds for all 194 canonical frames. Its lookup validates the exact image
object, bank length, index and payload bounds. The temporary reversed image
uses the existing mapped spans, so custom colour maps, screen-space Bayer
phases and transparency retain their original behavior. Unsupported modes,
mutable images and missing or invalid metadata keep the generic flipped
renderer. The bank and row bounds are regenerated whenever the canonical
sprite art changes; no old dimensions or payload offsets are reused.

Composed sprite colour tables now persist across night/tint density changes
when the active class mask and map pointers still match. Each way retains
its own colormap key. The class byte occupies existing structure padding,
and pixel classes are still recomputed every frame.

Normal overworld lighting uses one spatial class. A strength-specific map
applies uniformly at 0 or 16 coverage, while the original night/tint strengths
remain in terrain, world-tile and OBJ cache keys. Thus dusk and the invasion
pulse change colour without leaving a dot grid across moving characters.
The generic raster still supports custom Bayer maps and checker transparency;
those are separate contracts exercised by its low-level tests. Native and PS2
use the same uniform palette maps inside the world viewport. PS1 and Dreamcast
already blend the world smoothly and retain their hardware colour paths.
The procedural `ENGINE_TEST=1 NOCORE=1` bring-up cartridge explicitly keeps
its original Bayer diagnostic and RAM fallback palette; shipping cartridges
require the generated uniform tables and cannot silently substitute them.

Raised top faces are grouped during the existing front-face traversal when
texture, light and lift match. Every run resolves its source after any
intervening cache allocation; contact lines and sprite ordering remain
unchanged. A small OW-overlay ARM helper builds top tiles from exactly the
same texture samples and map composition. Fronts, absent textures and other
overlay modes keep their scalar builder. These changes add no persistent
RAM. The [December 8 benchmark](benchmarks/gba-full-scene-2026-12-08.md)
records the measured gains and the remaining 30-FPS gaps.

Procedural NPC bodies are checked against the final GBA camera before
requesting a cache image. This includes scripted camera motion, shake,
fractional negative positions, hop height and the ground shadow. Only
completely clipped bodies are excluded; their quest markers and emotes
are still collected independently, and all NPC simulation continues.
The controlled character still receives the first image request.

Canonical roster residents and the six default/hero presets have an exact
ROM pose bank generated by the unchanged procedural body painter. It
contains 16,096 poses (four directions and four phases for 1,006 records)
in a 4,302,952-byte independently compressed BDY1 asset. The lookup requires
the exact genes, species and status, the original palette, the normal
slider range, and no deep-look override run. Every altered or unsupported
appearance keeps the live procedural path. A valid pose decodes into the
ordinary protected cache entry, with its normal UID and batch lifetime.
The decoder bounds every source read, destination write and back-reference;
a failed decode drops the unpublished entry and falls back to the painter.
The pose bank adds no persistent RAM, and is excluded from Hoof and the
engine-test cartridges. The 32 MiB cartridge capacity check remains active.

The two standing poses used by the credits crowd also have exact raw
copies at uniform light levels 12 and 14. `gba/tools/body_pose_shades.c`
derives all 4,024 images from BDY1 and the original colormap; its BPS1 bank
occupies 1,641,832 ROM bytes, including row bounds. The complete decoded
cache allocation carries a pose hint in existing structure padding. The
hint is cleared on allocation, drop and reset, and is accepted only for
the original complete image with matching owner, status, dimensions and
pose. Copied images, stale UIDs and unfinished jobs cannot borrow it.
Only a full-screen, unscaled, unmirrored, opaque draw with the original
palette and these exact lighting states can use the raw span path. All
other appearances, poses and effects keep the ordinary mapped renderer.
Linked ROM validation uses one byte of state; there is no new image buffer.

The credits' first large heading uses the existing shared image pool for
the same transparent text pixels. It is baked after the world consumes
the borrowed body list, with the translated text and UI options in its
key. A clipped, oversized, multiline or intercepted heading, or a full
pool, keeps the original rectangle path. Transparent pixels preserve the
moving crowd underneath. Both existing credits speed gates now pass with
the complete crowd: 28.7 FPS in the first heading window and 24.9 FPS later.
The earlier workload governor had passed by dropping most of that crowd;
neither sprite omissions nor lower speed gates are used here.

The terrain cache now searches a second pair of entries after a primary
miss. This prevents the repeated water/static-face collision observed in
the night park, while preserving the existing capacity, keys, generation
stamps and the half-cache restriction used by scene scratch.
Mode 4 cache hits and VRAM-source selection run in the existing OW code
slot; misses retain the original builder and eviction decision. Repeated
ground runs also copy at either halfword alignment, reading each source
row once instead of redispatching every tile when the camera moves by two
pixels. The complete source pattern and clipped edge pixels are unchanged.
The shadow/contact loop similarly computes its row bounds and pair count
once and preserves odd-edge neighbours with halfword writes. Independent
ARM measurements show 17.8% fewer cycles for the original shadow maps over
the tested rectangle matrix, with identical framebuffer output.

The ordinary 16-pixel terrain copier uses halfword DMA when its destination
is two bytes past word alignment. Clipped even-width terrain strips use a
separate small OW helper, with the same 16-byte source stride and 240-byte
screen stride. A ROM chooser admits only aligned, nonempty strips narrower
than a tile while the OW group is already loaded; all other layouts keep
the existing blitter. The DMA transfers are immediate and non-overlapping.
This removes repeated row setup at viewport and raised-ground edges without
changing clipping or reserving additional scratch space.

Petal/confetti waves and firework positions use exact integer tables.
The wave helper preserves the original signed remainder, angle truncation
and negative rounding over the complete 32-bit clock range. The GBA-only
firework table stores all 602 age/spark combinations in 2,408 ROM bytes;
launch frames and unsupported ages keep the original calculation. Every
particle, spark, trail, colour and random-number update is preserved.

Performance measurements include overlay loads, normal timing policy,
complete scenery and actual presented-frame gaps. Removing the governor
by itself is insufficient: the complete scene must also be optimized.

The shared NPC update reuses its crowd pointer and lazily reads common
night/dialogue inputs once per update. Nothing persists into the next
update, so a conversation or clock transition takes effect immediately.
Equivalent byte-phase arithmetic avoids slow divisions for demon motion.
The simulation also skips pure trait reads in branches whose result does
not depend on them. Before/after traces cover all fields of 40 actors for
1,200 updates on each of the plaza, invaded and park maps; movement,
facings, timers, emotes and RNG order are identical.
Authored job titles also have a generated 1,000-byte venue table, checked
against the original classifier for every title. Renamed/replaced records
retain the string scan. The original cache warmup and per-tick lookup budget
remain in effect, preserving each resident's activity timing and RNG order.

Toast geometry measures its text once per request. Its vertical overlap
test uses the complete drawn bounds instead of a six-pixel extra margin
that crossed the clear gap below the HUD. This allows the unchanged clock
and objective panels to retain their pixels during a notification. The
horizontal placement cushion remains, and multiline input retains a
conservative vertical bound. Whole-animation pixel comparisons cover
themes, fonts, languages, button icons, scrolling and entrance/exit frames.

The objective and clock panels compact their overlapping captured drawing
rectangles into a disjoint union before retaining them. The final source
pixels are copied once, and the existing animated hole is cut out as before.
The bounded union never increases the rectangle count; complex captures
fall back to their original records. Capture does more work once, while
unchanged HUD frames copy fewer pixels. Actual-cartridge comparisons cover
both framebuffer pages, both x alignments, clipped panel placements and
unchanged pixels outside the panel.

The animated objective star also has a guarded rectangle shortcut. Panel
bookkeeping proves that its entire hole cannot touch the body of any other
shown panel. Only a complete rectangle inside that hole can bypass C
damage tracking. Capturing, restoring or suspending a panel disables the
shortcut, as does the beginning of a new frame. This adds sixteen bytes
of persistent state and keeps the ordinary Mode 4 clipping/fill routine.
It does not skip drawing or weaken overlap tracking outside the proven hole.

## First-person ports

PlayStation retains the selected Normal or Near distance (18 or 12 cells),
with explicit level caps. Prior frame cost no longer changes that horizon.
The production selector, DDA and sprite visibility path have a 768-case
host regression, including fullbright bodies just inside the selected
boundary. A read-only emulator observer also checks complete character
images in RAM, their exact VRAM texels and the submitted textured polygons.

Dreamcast retains its selected/manual/level distance and builds the current
camera view on every drawn tick. The former workload distance cuts,
repeated stale views and backdrop-only branch are removed. Every visible
billboard source uploads immediately, including new character facings.
Optional lighting copies keep their existing bounded warmup and complete
source-image fallback. Fog, projection, ray preferences, depth order and
resource limits remain as specified by each setting.

## Reproducing the checks

```sh
make -C core -j8 test
make -C core runner
python3 core/tools/tests/body_continuity.py \
  --native-build core/build --out core/build/body-continuity
make -C core check-gen
make -C gba -j2 rom harness
make -C gba test-ow-visibility
make -C gba test-ow-ground
make -C gba test-ow-body-bounds
make -C gba test-body-poses
make -C gba test-ow-sprite-pixels
make -C gba test-ow-tile-lighting test-r3d-flat
make -C gba test-ow
```

The standalone continuity runner recompiles the real portrait sources
with `DOOMO_PLATFORM_GBA`, while preserving the reused native town ABI
with 1,000 resident slots. It denies voluntary slices and supplies no idle
pumping. It verifies direction progress with changing stride phases,
player/background contention, eight residents in stable list order,
orphaned portrait jobs, batch capacity and cache identity after the entire
deferred list has been assembled. These are scheduling/identity checks,
not emulated CPU timing measurements.

`gba/harness/test_ow_sprite_pixels.c` calls the cartridge's actual ARM
renderer. It compares the framebuffer with an independent scalar oracle
and a separate cartridge, checks source/framebuffer/stack guards, and
validates generated row metadata against the actual ROM pixels. Its
arguments are `BASE.gba BASE.nm NEW.gba NEW.nm`; both symbol files must
match their cartridges. The candidate's actual mapped entry is tested at
every baked state/frame/phase, including clipped origins. The lookup must
return the exact expected ROM pixels before the draw is compared. The
current coverage is 47,818 sprite cases and 102,696 guarded ARM calls, plus
625 portrait finishing pixel/id comparisons across all five overlay groups.
Compile the same file with the ARM compiler and
`-DPORTRAIT_FINISH_ABI_ONLY=1` to verify its private canvas offsets.

For a self-contained CI run the same cartridge can be supplied in both
positions: the baseline instance calls the general resident sprite path,
and the candidate instance calls the optimized helpers. The independent
scalar mapper remains a separate expected result. Historical-ROM
comparisons additionally establish that existing artwork did not change.

The terrain fixture also checks 240 committed full-page baseline hashes,
so a same-ROM invocation cannot accept a deterministic top-grouping bug
merely because both inputs reproduce it. The new tile-lighting and flat-span
tests execute actual ARM code against independent scalar pixel oracles,
with overlay, source/destination and register/stack checks.

The body-pose oracle executes all 16,096 poses through the real cartridge
painter and lookup/decoder, comparing 6,180,864 pixels. Its same-ROM mode
forces the reference through the procedural painter using an explicit zero
override of a non-chibi field; it does not compare the ROM asset to itself.
Eligibility checks include edited genes, species and age, non-alive states,
custom palette/slider settings and deep runs. Separate checks cover damaged
streams, entry reuse, UIDs and retained images under cache pressure.
It also checks every precoloured standing image and its actual ARM span
draw, palette/lighting fallbacks, malformed headers, the complete world
dispatcher, and pose metadata through reset, eviction and UID wrap.
Credits checks compare original text with cached text over patterned
backgrounds, then exercise language/options, pool pressure, transparent
gaps and retained body identities. Separate English/Spanish scene runs
compare 240 complete frames before and after the title optimization.

The early body-bounds oracle checks 54,992 geometry cases, including
negative fractions and shadows without a visible body, followed by actual
camera and marker/emote cases. The ground oracle compares 144 complete
terrain views and 928 guarded repeated-tile calls across both destination
alignments, EWRAM/VRAM sources, all row heights and viewport-sized runs.
It also checks 96 ordinary tile copies and 1,344 clipped-strip cases across
ROM/EWRAM/VRAM sources, all seven even strip widths and all sixteen row
heights, with complete source/framebuffer/ABI guards.
It also compares 5,820 shadow rectangles with an independent scalar mapper
and an older cartridge, including odd edges, original/custom colormaps,
palette zero, an unaligned map, and complete framebuffer/LUT/stack guards.

`gba/harness/test_ow_visibility.c` varies the prior workload and verifies
that complete-scene pixels do not change with that workload. Its separate
depth-order and offscreen controls ensure that true clipping still works.
The movement script `gba/harness/scripts/sprite_movement.txt` uses ordinary
timing through day/night plaza, invaded map and Chapter 4 park. Scene
assertions prevent an accidental nest encounter from substituting a fast
combat view for the intended overworld measurement.

For review video, the harness's `--record-rgb FILE` writes every mGBA
scanout as 240x160 RGB24, including repeated refreshes. The rate is exactly
`16777216/280896` Hz. Recording does not force the game to draw or alter
its timing. A normal timing route should accompany the video; `sync on`,
`vhash-seq` and `PSLICE_DET=1` are useful pixel tools but do not prove normal
gameplay pacing.

Before a release, record the tested source, cartridge/disc hashes,
complete-scene drawn FPS and frame gaps, turn/visibility results and the
finite route coverage for each port. A build result alone is not a
gameplay or physical-hardware validation.
